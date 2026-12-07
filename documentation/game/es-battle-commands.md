# E.S. battle commands

An E.S. battle is the second kind of battle in Xenosaga Episode III. The party fights in its E.S. (the large humanoid machines Asher, Reuben, Zebulun and Dinah) instead of on foot, and the battle runs in its own code inside the battle overlay `OV02`. [E.S. battles](es-battle.md) describes the frame, the turn order, the actors and their parameters. This page follows what happens once an E.S. has its turn: the menus the player uses to choose commands, the command queue that holds them, the thinking that fills the queue for enemies and for allies on an automatic strategy, the attack sequence that plays a command out (moves, hits, evasions, counters and combination attacks), the battle scripts with their `robo` natives, and the face pictures and voice lines of the E.S. pilots.

All of this code carries the prefix `robo` (robot), and the original file names survive in its assert texts: `robo_attackseq.euc.c`, `robo_attackseq_state.euc.c`, `robo_cmd.euc.c`, `robo_menu.euc.c`, `robo_think.euc.c`, `robo_script.euc.c` and `robo_kaogura.euc.c` (*kao* is Japanese for face, *gura* is short for graphics). The `robo` code serves the E.S. battle only. The main executable enters it when bit 0x1 of the thread flags of the script machine is set (`battleRequestRun` in `src/main/sb_vm.c` then calls `roboBattleStateReset`, `roboBattleStartup`, `roboBattleMainLoop` and `battleShutdown` instead of the character battle), and the character battle has its own command code, described on [Battle](battle.md) and [Battle engine](battle-engine.md).

[← Back to the overview](../README.md)

## Files

The headers `include/ov02/robo.h` (the battle actor), `include/ov02/robo_attackseq.h`, `include/ov02/robo_cmd.h`, `include/ov02/robo_menu.h` and `include/ov02/robo_script.h` hold the shared types of these files. `include/ov02/calc_hit.h` holds the session record and the command record that the attack sequence fills, and `include/main/battle_stats.h` the statistics of a unit.

| File | Contents |
| --- | --- |
| `src/ov02/robo_cmd.c` | The command queue of a battle actor: reset, push, pop, advance, the cost check, the command information (name, cost, affordable), the execution of the current command and its hand-over to the battle flow |
| `src/ov02/robo_attackseq.c` | The attack sequence block `gRoboAttackSeq`: its per-frame update, the end of an attack, the saved hit and evade rates of the combination attack, the reset of the effect key ranges |
| `src/ov02/robo_attackseq_state.c` | The seven states of the attack sequence (`as_state_deactive` to `as_state_analyze`), the submission of a command (`roboCommandSubmit`), placing the actors, the move scripts of attacker and target, hits, knockback, evasions, counters, combination attacks and retargeting |
| `src/ov02/robo_menu.c` | The battle menus of the E.S.: the source table, the eight menu handlers (top menu, weapons, Anima, specials, items, item target, strategy), the menu texts, target selection by direction, and the publication of the unit panels to the HUD |
| `src/ov02/robo_think.c` | The thinking of enemy E.S. and of allies on an automatic strategy: target modes, healing items, Anima decisions, weapon choice. It also holds the table of the `robo` script natives and its registration |
| `src/ov02/robo_script.c` | The battle script image of the E.S. battle, the requests the code sends to its threads (`think`, `mainLoop`), and most of the `robo` natives |
| `src/ov02/robo_unit_natives.c` | Eight more `robo` natives: menu control, voice window origin, map rotation, the current order unit, the manual test, the unit alpha |
| `src/ov02/robo_kaogura.c` | The face pictures and voice lines of the four party E.S.: the picture table, the line table, the lines of combination attacks, defeats and strategy changes, and the variants that change with the progress of the story |

## Where the command code sits

The E.S. battle runs as one script thread with its own loop, `roboBattleMainLoop` in `src/ov02/robo_battle.c` (see [E.S. battles](es-battle.md)). Each frame, while the battle is not paused, the loop calls these steps in this order. Steps in bold belong to this page.

1. `faceCutInsUpdate` animates the face cut-ins ([Battle engine: Face cut-ins](battle-engine.md#face-cut-ins)).
2. `battleActorApplyEntryFlags` and `battleActorRunCallback` run for the 13 battle actors.
3. `roboBattleFlowStep` (`src/ov02/robo_state.c`) runs the current flow state. Inside it, **`roboScriptRunThreads`** runs the battle script threads, **`battleSourceCallbacksRun`** runs the open battle menu, **`battleMessageUpdateFlags`** reads the buttons that advance a voice window, and in the input state **`queueExecuteCurrent`** executes the command queue of the current unit.
4. **`roboAttackSeqUpdate`** advances the attack sequence and every move script.
5. `roboActorSteerTowardTarget` turns every actor, the battle state block is transformed and `XenoActorDoit` updates the models.
6. **`roboAttackSeqResetKeyRanges`** resets the effect key ranges when the actors were placed again.
7. `sefFrameUpdate` updates the effects, `battleCameraShotUpdate` runs the battle camera shot (see [The camera modes](#the-camera-modes)), and **`entryCancelCurrent`** steps the E.S. HUD (`mainFrameUpdate`).

```mermaid
flowchart TD
    L["roboBattleMainLoop<br/>one lap per frame"] --> F["roboBattleFlowStep<br/>flow state of the turn"]
    F --> S["roboScriptRunThreads<br/>battle script threads"]
    F --> M["battleSourceCallbacksRun<br/>open battle menu"]
    F --> Q["queueExecuteCurrent<br/>command queue of the current unit"]
    Q --> A["roboCommandSubmit*<br/>starts the attack sequence"]
    L --> U["roboAttackSeqUpdate<br/>move scripts and as_state_*"]
    L --> K["roboAttackSeqResetKeyRanges"]
    L --> C["battleCameraShotUpdate<br/>camera shot"]
    L --> H["entryCancelCurrent<br/>E.S. HUD frame"]
```

A turn starts in `roboBattleTurnBegin` (`src/ov02/robo_battle.c`). It clears the attack sequence (`roboAttackSeqClear`), tears down the menu entry of the last turn (`entryTeardown`), resets every actor for the turn, begins the entry of the unit at the cursor of the turn order, sends the request `think` with mode 4 to the battle script, opens the menu or the thinking for the unit with `roboActorStartEntry`, and sets flow state 0, the input state. From there the turn takes one of two paths. A unit that the player controls gets the battle menu, and the menu fills its command queue. Any other unit is handed to the battle script with the request `think` mode 1, and the script or the built-in thinking fills its queue. Either way the queue is then marked for execution, and `queueExecuteCurrent` turns its entries into attacks one by one.

```mermaid
sequenceDiagram
    participant T as roboBattleTurnBegin
    participant E as roboActorStartEntry
    participant Me as battle menu
    participant Sc as battle script / robo_think
    participant Q as command queue
    participant AS as attack sequence
    T->>Sc: request "think", mode 4
    T->>E: current unit
    alt the player controls the unit
        E->>Me: handler 1, the top menu
        Me->>Q: queuePush / queueRestartWithValue
    else automatic unit
        E->>Sc: request "think", mode 1
        Sc->>Q: addCmd / roboThinkActor
    end
    Q->>Q: queueAssertNotEmptyAndFlag (execRequested = 1)
    loop each queued command
        Q->>AS: queueExecuteCurrent, roboCommandSubmit
        AS->>AS: as_state_* until the attack ends
    end
```

## The command ids

Every entry of a command queue is a small number, the command id. The same numbers are the values of the rows in the battle menus, so a menu row hands its value straight to the queue. The assert text `eCmd < RCMD_NUM` in `src/ov02/robo_menu.c` checks the ids against a limit of 24 (`ENTRY_TEMPLATE_COUNT`, 0x18). The ids below 19 are commands that can stand in a queue. The ids 19 to 23 are rows of the top menu that open a submenu and never reach a queue.

The meaning of each id is read from what `queueExecuteCurrent` does with it and from the camera shot and flow state it selects. The camera names come from the debug camera table (see [The camera modes](#the-camera-modes)) and the flow state names from `gRoboBattleFlowStateTable` in `src/ov02/robo_state.c`.

| Id | Command | Execution in `queueExecuteCurrent` | Next flow state |
| --- | --- | --- | --- |
| 0 | None | `queueGetCurrent` returns 0 past the end of the queue. Executing it asserts | |
| 1 | Pass | `queueSkipCurrent` | 5, `state_motion_stand_next` |
| 2, 3 | Not used | They fall into the assert `無効なコマンドをプッシュするのは禁止` ("pushing an invalid command is forbidden") | |
| 4 | Escape | `queueCommitEscape`: camera 27 (`ESCAPE`) | 12, `state_player_escape` |
| 5 | Charge | `queueCommitCharge`: sound 0x25, camera 22 (`CHARGE`), effect event 0x13, motion state 3 | 6, `state_charge_next` |
| 6 to 11 | Weapon attacks | `queueRunQueuedAttack`, or `roboCommandSubmitFromHome` after a retarget | 2, `state_attack_wait` |
| 12, 13, 14 | Anima level 1, 2, 3 | `queueCommitWithMode` with the level: camera 22, sound 0x24, `roboActorModeStart` | 3, `state_motion_stand_wait` |
| 15, 16, 17 | Special attack 1, 2, 3 | `queueRunLookupAttack` with the index 0, 1 or 2 | 2 |
| 18 | Item | `queueRunItemAttack`: takes one item out of the inventory and submits it | 2 |
| 19 | Attack row | Opens the weapon menu | |
| 20 | Item row | Opens the item menu | |
| 21 | Anima row | Opens the Anima menu | |
| 22 | Special row | Opens the special attack menu | |
| 23 | Strategy row | Opens the strategy menu | |

Escape and Charge are named from their camera shots and flow states. Command 5 selects the shot `CHARGE` and the flow state `state_charge_next`, and command 4 selects the shot `ESCAPE` and the flow state `state_player_escape`. The flow state of a charge, `roboBattleFlowChargeNext` in `src/ov02/robo_state.c`, waits for the motion of the E.S. to signal a hit. It then restores hit points by `roboParamGetScaledValue` (the maximum HP times 15 percent plus the skill bonus 13/2, over 100), counts the charge in the battle counters, and calls `battleEpAddClamped` with minus the maximum EN. With the skill bonus 13/4 it also clears the status rows of the unit. Command 1 is pushed by no code in the battle overlay, so only a battle script can queue it (with the native `addCmd`).

The weapon commands 6 to 11 mean different things for the two sides. A party E.S. (battle key below 0x12) has three of them. Command 6 is the weapon in `BattleStats.weapons[1]` and command 7 the weapon in `weapons[0]` (the table `queueSlotValueIndices`, `{1, 0, 2, 0}`, maps the command to the weapon slot). Command 8 is the E.S.'s own technique, which needs no weapon. The weapon menu of a party E.S. lists only these three. An enemy has no weapon records and uses the commands 6 to 11 as its first six techniques.

```mermaid
flowchart LR
    Q["queueGetCurrent<br/>command id"] --> W{"6 to 11?"}
    W -- yes --> R{"retarget pending?<br/>unk_26C"}
    R -- no --> P["queueRunQueuedAttack<br/>roboCommandSubmitQueued"]
    R -- yes --> H["wait for the old target's<br/>death sequence, then<br/>roboCommandSubmitFromHome"]
    W -- no --> S{"switch"}
    S -- 5 --> C["Charge<br/>flow 6"]
    S -- "12..14" --> A["Anima level 1..3<br/>flow 3"]
    S -- "15..17" --> SP["special attack<br/>roboCommandSubmitLookup"]
    S -- 18 --> I["item<br/>roboCommandSubmitSlot"]
    S -- 1 --> K["pass<br/>flow 5"]
    S -- 4 --> E["Escape<br/>flow 12"]
    S -- other --> X["assert"]
```

## The command queue

Each battle actor (`BattleActor`, 0x2F0 bytes, see [E.S. battles](es-battle.md)) carries its own command queue. The queue is a fixed array of 20 command ids with a count and a read index, followed by the target and argument words that the commands need. The asserts name it `pRobo->Cmd` with the members `nNum` and `aCmd`, and the flag `bExecRequest`.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x260 | `s32` | `commandCount` | Number of queued commands (`Cmd.nNum`), 0 to 20 |
| +0x264 | `s32` | `commandIndex` | Index of the command that runs next |
| +0x268 | `s32` | `execRequested` | `bExecRequest`. Set when the queue is complete and may run. While it is set, `queuePush` refuses new commands |
| +0x26C | `s32` | `unk_26C` | Set when the target of the remaining weapon attacks died and a new target was chosen (see [Retargeting](#retargeting)) |
| +0x270 | `s32` | `unk_270` | The new target slot that goes with `unk_26C`, -1 when none |
| +0x274 | `s32[20]` | `commands` | The command ids (`Cmd.aCmd`) |
| +0x2C4 | `s32` | `commandTargetIndex` | The item of an item command (set by `queueSetPair`) |
| +0x2C8 | `s32` | `secondarySlot` | The target slot of an item command |
| +0x2CC | `s32` | `linkedIndex` | The top menu row the cursor was on, remembered for the next turn |
| +0x2D0 | `s32` | `selectedCommandIndex` | The item the cursor was on in the item menu, remembered for the next turn |
| +0x2D4 | `s32` | `commandArgA` | A remembered target, -1 when none |
| +0x2D8 | `s32` | `commandArgB` | A second remembered target, -1 when none |

The target of every weapon or special attack is not in the queue. It is the actor field `unitIndex` (+0xE4), the battle slot (0 to 12) of the unit the E.S. faces. The menus and the thinking set it before the queue runs, and all queued attacks of one turn go to the same target.

```text
BattleActor +0x260  command queue (0x7C bytes, cleared by queueReset)
+0x260  commandCount ----+
+0x264  commandIndex     |  commands[commandIndex] runs next
+0x268  execRequested    |
+0x26C  unk_26C  (retarget pending)
+0x270  unk_270  (new target slot)
+0x274  commands[0] .. commands[19]   20 x s32
+0x2C4  commandTargetIndex  (item)
+0x2C8  secondarySlot       (item target)
+0x2CC  linkedIndex         (last top menu row)
+0x2D0  selectedCommandIndex
+0x2D4  commandArgA = -1
+0x2D8  commandArgB = -1
```

The queue functions in `src/ov02/robo_cmd.c` are short:

| Function | What it does |
| --- | --- |
| `queueReset` | Clears the 0x7C bytes from `commandCount` on, sets `commandArgA` and `commandArgB` to -1, then calls `queueClearCommands` |
| `queueClearCommands` | Sets the count, the index, `execRequested` and the retarget flag to 0 and the retarget slot to -1 |
| `queuePush` | Appends a command (see below) |
| `queuePop` | Removes the last command, if any |
| `queueRestartWithValue` | Clears the queue, pushes one command and marks the queue for execution. The menus use it for every command that stands alone (Charge, Escape, Anima, special, item) |
| `queueAssertNotEmptyAndFlag` | Sets `execRequested`. An empty queue only prints the debug line `コマンドが空なのに終了させようとしています` ("trying to finish although the commands are empty") |
| `queueGetCurrent` | The command at `commandIndex`, or 0 past the end |
| `queueAdvance` | Moves `commandIndex` one step on, up to the count |
| `queueIsEmpty`, `queueIsAtStart`, `queueIsExhausted` | Count is 0, index is 0 with a non-empty queue, index has reached the count |
| `queueSetPair` | Stores the item and its target for command 18 |

`queuePush` checks four things before it appends. A full queue (20 commands) asserts with `%s コマンド追加限界 %d` ("command add limit"). A queue that is already marked for execution ignores the push and prints `すでにbExecRequestが来ています。入力をスキップしました` ("bExecRequest has already come, the input was skipped"). A weapon command for which the unit has no technique is skipped with `対応する技を持っていません` ("has no matching technique"). A weapon command the unit cannot pay for is skipped with `エネルギーが足りません` ("not enough energy"). Only weapon commands are checked for technique and cost. All other commands are appended as they are.

```mermaid
flowchart TD
    P["queuePush(unit, id)"] --> F{"commandCount >= 20?"}
    F -- yes --> FA["assert: command add limit"]
    F -- no --> E{"execRequested?"}
    E -- yes --> EL["log, skip"]
    E -- no --> W{"id in 6..11?"}
    W -- no --> AP["commands[count++] = id"]
    W -- yes --> I["queueGetCommandInfo"]
    I --> T{"hasTech?"}
    T -- no --> TL["log: no matching technique, skip"]
    T -- yes --> C{"affordable?"}
    C -- no --> CL["log: not enough energy, skip"]
    C -- yes --> AP
```

### Techniques and their cost

A weapon command becomes an attack through a technique number. `queueGetTechNumber` finds it in three ways. For a party E.S. (battle key below `ROBO_COMMAND_INDEX_LIMIT`, 0x12) and the commands 6 and 7 (`queueIsValidSlot` accepts command ids below 8), the weapon in the slot (`queueGetSlotValue`) is looked up in the weapon templates (`battleWeaponEntryGet`, asserting `pWpnData`), and the technique is the weapon's `techNumber` minus one. For command 8 (`queueIsSlotEightCommand`) the technique is the last of the seven normal techniques (index 6). The commands 9 to 11 have no technique for a party E.S. For an enemy the technique is the command id minus 6. In every case the index selects an entry of the unit's normal technique row, `roboKeyTableEntryGet` (the key table entry of its battle key, asserting `pNorm`), which holds seven techniques (`ROBO_NORMAL_TECH_COUNT`). The entry is the number of a combat command record (`roboTechGet`, `battleCommandEntryGet`), the `CombatCommand` described on [Battle engine](battle-engine.md).

EN is the energy of an E.S., the counterpart of the EP of the characters (the stat block keeps it in the same fields, `ep` and `maxEp`, see [E.S. battle](es-battle.md)). The EN cost of a technique is `roboTechEnCost` in `src/ov02/robo_param.c`. It reads the byte at +0x12 of the combat command (named `rollBias` in `BattleStats`, whose layout the function uses for the command) and multiplies it by a factor of the attacker's current Anima level, then divides by 10. The factors are words 0, 2, 4 and 6 of `gRoboTableBlock`.

| Anima level (`activeMode`) | Factor | Cost of a technique with base 30 |
| --- | --- | --- |
| 0 | 100 | 300 |
| 1 | 80 | 240 |
| 2 | 75 | 225 |
| 3 | 75 | 225 |

An active Anima therefore lowers the EN cost of every technique by 20 or 25 percent.

`queueGetCommandInfo` fills a `RoboCommandInfo` (0x14 bytes) for one command. The menus show it, the thinking reads it and `queuePush` checks it.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s32` | `hasTech` | 1 when the command has a technique |
| +0x04 | `s32` | `affordable` | 1 when the unit's EN covers the cost of every queued command plus this one |
| +0x08 | `s32` | `cost` | The EN cost of this command alone |
| +0x0C | `const char *` | `name` | The first menu text |
| +0x10 | `const char *` | `secondText` | The second menu text |

The cost check adds the cost of every command already in the queue. A unit can therefore queue weapon attacks until its EN is spent, and each new row of the weapon menu turns grey once the rest of the EN no longer covers it. The texts start as `"dummy"` and `"orz"`. A weapon slot uses the weapon's name (`battleWeaponEntryTextGet`) and the technique's text. Command 8 uses a name from the string table that depends on the battle key: string 98 for key 13 (Asher), 99 for key 15 (Dinah), 100 for key 14 (Zebulun) and 101 for key 16 (Reuben). An enemy technique uses the two texts of its combat command.

The EN itself is refilled each turn. The actor entry at the start of a turn (`battleActorBeginEntry` in `src/ov02/robo.c`) adds the maximum EN before the menus open, so the cost check works against a full bar every turn.

## Executing a command

`queueExecuteCurrent` runs once per frame for the unit at the cursor of the turn order, while the battle flow is in its input state. It does nothing until `execRequested` is set. When the read index has reached the count it clears the flag and stops. A marked queue with no command asserts with the unit's name. Otherwise it reads the current command and hands it to its handler.

Each handler leaves the flow state for the step that follows. The weapon, special and item handlers submit an attack to the attack sequence and set flow state 2, `state_attack_wait`, which waits for the sequence to finish. The sequence advances the queue itself when the attack ends (`roboAttackSeqSetState`). The handlers of Charge, Anima, Escape and pass advance the queue at once with `queueAdvance` and set their own flow state.

| Handler | Command | Steps |
| --- | --- | --- |
| `queueRunQueuedAttack` | 6 to 11 | `roboCommandSubmitQueued`, flow state 2 |
| `queueRunLookupAttack` | 15 to 17 | `roboCommandSubmitLookup` with the special index, flow state 2 |
| `queueRunItemAttack` | 18 | `battleInventoryTakeOne(1, item)`, `roboCommandSubmitSlot`, flow state 2 |
| `queueCommitWithMode` | 12 to 14 | Camera 22 aimed at the target, sound 0x24, `roboActorModeStart(level)`, the HUD panels are refreshed, flow state 3, advance |
| `queueCommitCharge` | 5 | Sound 0x25, camera 22, dispatch mode 1, effect event 0x13 (category `ROBO_EFFECT_CATEGORY`, 0x136), motion state 3, flow state 6, advance |
| `queueCommitEscape` | 4 | Camera 27, dispatch mode 1, flow state 12, advance |
| `queueSkipCurrent` | 1 | Flow state 5, advance |

`roboActorModeStart` (in `src/ov02/robo_param.c`) starts the Anima. It sets `activeMode` to the level, sets the counter `modeWaitCount` from `gRoboModeInitialTable` (2, 2 and 3 for the levels 1, 2 and 3), sets `modeActive`, resets both status rows, plays the Anima effect (event 0x14) and spends the cost of the Anima from the Anima points unless the actor flag 0x40000 is set. [E.S. battles](es-battle.md) describes the Anima points and their gain.

The four submit functions in `src/ov02/robo_attackseq_state.c` prepare the call to `roboCommandSubmit`, the entry into the attack sequence.

| Function | Kind | Source of the technique | Target |
| --- | --- | --- | --- |
| `roboCommandSubmitFromHome` | 0 | The current weapon command (`queueGetTechNumber`) | The unit at `unitIndex`, with "next target" set (`moveSelectBit3` = 1) |
| `roboCommandSubmitQueued` | 1 | The current weapon command | The unit at `unitIndex` |
| `roboCommandSubmitLookup` | 2 | Special attack `index` of the key record (`roboKeySpecialTechGet`) as an action entry (`battleSpecialEntryGet`, asserting `pSpec`) | The unit at `unitIndex` |
| `roboCommandSubmitSlot` | 3 | The item record `battleItemRecordGet(commandTargetIndex)` (asserting `pItem`) | The unit in `secondarySlot` |

The kind is stored in the attack sequence (`unk_1C`) and read again by the script native `damageKind` (see [Battle scripts](#battle-scripts)). The weapon submits pass `queueAtStart` (`queueIsAtStart`), which is 1 for the first command of a turn. The first attack of a turn then plays the approach of the attacker, and the later attacks start where the attacker already stands.

```mermaid
sequenceDiagram
    participant F as roboBattleFlowStep
    participant Q as queueExecuteCurrent
    participant S as roboCommandSubmit
    participant AS as attack sequence
    participant RS as roboAttackSeqSetState
    F->>Q: input state, current unit
    Q->>S: weapon / special / item
    Q->>F: flow state 2 (attack_wait)
    S->>AS: attackPhase = 1, state 1, 2 or 3
    loop every frame
        AS->>AS: roboAttackSeqUpdate
    end
    AS->>RS: attack finished
    RS->>Q: queueAdvance
    alt queue exhausted or the target died
        RS->>F: attackPhase 3, flow state 8 (attack_final_next)
    else more commands
        RS->>F: attackPhase 2, back to the input state
        F->>Q: next command
    end
```

## The attack sequence

An attack in the E.S. battle is played by one global block, `gRoboAttackSeq` (`RoboAttackSeq`, 0xE8 bytes, declared in `include/ov02/robo_attackseq.h`). Only one attack runs at a time. The block holds the attacker, the target, the technique, the stage of the current state, the attackers of a combination attack and the rates saved while the combination runs. The asserts of `src/ov02/robo_attackseq.c` call the block `pAS` and give some original member names: `pAS->StateFunc`, `pAS->pAttacker`, `pAS->pDefender`, `pAS->pTec`, `pAS->nAttackerCurrent` and `pAS->nAttackerNum`.

The outcome of the attack (who is hit, for how much, whether a hit is critical or guarded) is computed by the same session record as in the character battle. `battleRecordBlockGet` returns the `CombatSession` of `include/ov02/calc_hit.h`, and `battleActorHandleCommand` fills it when the attacker strikes. [Battle engine: Action sessions](battle-engine.md#action-sessions) and [Battle: The outcome of a command](battle.md#the-outcome-of-a-command) describe the record and its rolls. The attack sequence decides how the result is shown: where the E.S. stand, how they move, which camera shot runs, how the targets react and which reaction or combination follows.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `s32` | `attackPhase` | 0 idle, 1 a state callback runs, 2 the attack ended and more commands wait, 3 the attack ended and the turn is over |
| +0x04 | `RoboAttackSeqHandler` | `handler` | The current state: `{callback, name}` (`pAS->StateFunc`) |
| +0x0C | `s32` | `idleFrames` | The stage counter of the current state. Each state uses its own stage numbers |
| +0x10 | `CombatCommand *` | `tech` | The technique, item or special attack being played (`pAS->pTec`) |
| +0x14 | `const char *` | `attackName` | The name shown in the skill name banner |
| +0x18 | `s32` | `combinationState` | Combination state: 0 not decided, 1 no combination, 2 combination granted |
| +0x1C | `s32` | `unk_1C` | The submit kind 0 to 3 (home, queued, special, item) |
| +0x20 | `s32` | `unk_20` | 1 for the first command of a turn (`queueAtStart`) |
| +0x24 | `s32` | `startRequested` | Set when the attacker's motion signals its end (bit 2) |
| +0x28 | `s32` | `startDelayFrames` | Frames to wait before the next command, 10 after a refused combination |
| +0x2C | `s32` | `targetScriptPending` | Set while an evasion waits for the target's motion |
| +0x30 | `s32` | `attackStartPending` | Set while a counter waits for the attacker's motion |
| +0x34 | `s32` | `keyRangeResetRequested` | Set by `roboAttackSeqPlaceActors` so that the main loop resets the effect key ranges |
| +0x38 | `s32` | `moveSelectBit3` | "Next target": the attacker already stands at the field after a retarget |
| +0x3C | `s32` | `moveSelectBit1` | Set during the rounds of a combination attack |
| +0x40 | `s32` | `pendingHandle` | The damage total of the attack, shown by the damage display |
| +0x44 | `s32` | `pendingCount` | The number of hits of the attack, at most 999 |
| +0x48 | `s32` | (unmodelled) | A flag passed to the damage display, set to 1 after the first hit |
| +0x4C | `BattleActor *` | `attackActor` | The E.S. that strikes now (`pAS->pAttacker`). It changes during combinations and counters |
| +0x50 | `s32` | `attackFlags` | The `ROBO_ATTACK_FLAG_*` bits of the current strike |
| +0x54 | `BattleActor *` | `requestTarget` | The E.S. that is struck (`pAS->pDefender`) |
| +0x58 | `s32` | `categoryBit` | The move script category of the target's reaction, 2 for a blow and 3 for a shot |
| +0x5C | `BattleActor *[3]` | `leadAttacker` and two unmodelled words | The attackers of the turn. Entry 0 is the E.S. whose turn it is, entries 1 and 2 are the partners of a combination |
| +0x68 | `s32` | `attackerCurrent` | Combination rounds played (`nAttackerCurrent`) |
| +0x6C | `s32` | `attackerCount` | Number of attackers in the list, 1 to 3 (`nAttackerNum`) |
| +0x70 | `s32` | `combinationAttackersGranted` | Combination rounds granted, 1 or 2 |
| +0x74 | `s32` | (unmodelled) | The action entry number of a special attack |
| +0x78 | `f32` | `moveDistance` | Extra distance the attacker covers, 0 or 80 (`ROBO_ATTACK_MOVE_DISTANCE`) |
| +0x7C | `s32` | `hasSavedStats` | Set while `savedStats` holds rates to restore |
| +0x80 | `{s32, s32}[13]` | `savedStats` | The evade rate and hit rate of every unit, saved during a combination |

The field `leadAttacker` at +0x5C holds the first attacker. It is the unit whose queue the sequence advances, whose turn ends, and who receives the Anima points of the attack. `attackerCount` is the attacker count (`nAttackerNum` in the assert). The "bonus" in `roboCombinationChanceGet` is the combination attack.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Running: roboCommandSubmit<br/>attackPhase = 1
    Running --> Running: as_state_* callbacks
    Running --> MoreCommands: roboAttackSeqSetState<br/>queue not exhausted
    Running --> TurnOver: roboAttackSeqSetState<br/>queue exhausted or turn forced over
    MoreCommands --> Running: next command submitted
    TurnOver --> Idle: flow state 8, roboAttackSeqEnd
    MoreCommands: attackPhase = 2
    TurnOver: attackPhase = 3
    Idle: attackPhase = 0
    Running: attackPhase = 1
```

### Submitting an attack

`roboCommandSubmit(kind, actor, target, tech, name, commandId, actionEntry, queueAtStart, moveSelectBit3)` starts an attack. It runs these steps:

1. Store the kind, `queueAtStart`, the action entry, the name, the technique, both actors and the "next target" flag. Set `attackPhase` to 1. Clear the delay, the session phase, the combination round counter and the attacker count.
2. Set `combinationState` to 1 when the attacker is not a party E.S., so that enemies never get a combination attack.
3. Build the attacker list. The attacker comes first. For a party E.S. every other living party E.S. follows, up to three attackers in all.
4. Subtract the EN cost (`roboTechEnCost`) and add the low four bits of the technique's `unk_0E` to the attacker's `gauge` (clamped to 100, `ROBO_DELAY_MAX`). The gauge starts at 1 every turn and feeds the turn order score `roboParamRollScore` of [E.S. battles](es-battle.md).
5. Refresh the HUD panels and start the session record (`combatSessionBeginCommand`: the attacker becomes attacker 0 of the session with its command and command id).
6. Add the targets to the session by the technique's target flags (table below), then apply them (`roboRecordApplyActors`). This step clears the hit words of each target and rolls the evasion (see [Evasions and counters](#evasions-and-counters)).
7. Select the first state by the technique's `kind`: kind 0 (weapon) goes to state 3, kind 3 (item) to state 2, kind 4 (special) to state 1. A kind 0 technique with flag 2 also turns the battle stage to face the pair (`roboFacingOffsetSet`).

| Technique flags | Targets added |
| --- | --- |
| `flagsHalfword & 0xA == 0xA` | Every living unit of the other side |
| 8 and 1 | Every living unit of the attacker's side |
| 2 or 1 | The target alone |
| 4 | The attacker itself |
| None of these | Assert `trgInfo 0x%X` |

The flags are the target flags of the combat command (`flags` at +6 of `CombatCommand`). Read together with the code of the item target menu, bit 2 marks a technique for the other side, bit 1 one for the own side, bit 8 one for a whole side and bit 4 one for the user.

```mermaid
flowchart TD
    S["roboCommandSubmit"] --> P{"attacker is a party E.S.?"}
    P -- no --> N["combinationState = 1<br/>(no combination)"]
    P -- yes --> L["attacker list:<br/>attacker + up to 2 partners"]
    N --> C["EN -= cost, gauge += unk_0E & 0xF"]
    L --> C
    C --> R["combatSessionBeginCommand<br/>add targets by flags"]
    R --> E{"evasion rolled?<br/>combatSessionTargetEvades"}
    E -- yes --> EV["roboAttackSeqBeginEvasion<br/>session phase 3"]
    E -- no --> K
    EV --> K{"tech kind"}
    K -- 0 --> S3["state 3<br/>as_state_attack_start"]
    K -- 3 --> S2["state 2<br/>as_state_item_loading"]
    K -- 4 --> S1["state 1<br/>as_state_special_loading"]
```

### The per-frame update

`roboAttackSeqUpdate` runs every frame from the main loop, whether an attack runs or not. It first updates the move script of each of the 13 actors (`battleActorUpdateMoveScript`). While `attackPhase` is 1 it calls the current state callback (an assert names `pAS->StateFunc` when it is missing). Then it calls `battleCaptionBoxShow` with a flag that is set when the first attacker is a party E.S. under automatic control. The function name points at an entry, but the body only forwards the flag to `planeRingSetFlag2000`, which shows or hides the caption box of the E.S. HUD (see [Battle HUD: The E.S. front end](battle-hud.md#the-es-front-end)). Last it advances the move script of every actor (`battleActorAdvanceMoveScript`).

Later in the frame `roboAttackSeqResetKeyRanges` resets the effect key range of each actor's motion (`scWaterCrossingReset`) when the actors were placed again during the frame. `roboAttackSeqIsActive` answers whether a state callback runs. `roboAttackSeqGetState` returns the block and `roboAttackSeqClear` clears it at the start of every turn.

### The seven states

The states are the table `gRoboAttackSeqStates` in `src/ov02/robo_attackseq_state.c`, seven pairs of a callback and a name (`ROBO_ATTACK_SEQ_STATE_COUNT`). The names are the original state names. `roboAttackSeqSelectState(index, stage, file, line)` sets the stage counter and copies the entry whose callback equals that of entry `index`, with entry 0 as the fallback. The file and line are only debugging arguments.

| Index | Name | Callback | Played for |
| --- | --- | --- | --- |
| 0 | `as_state_deactive` | `roboAttackSeqPoll` | Nothing runs. The callback only reads the block |
| 1 | `as_state_special_loading` | `roboAttackSeqPlayActionEntry` | A special attack: load its motion and textures, then strike |
| 2 | `as_state_item_loading` | `roboAttackSeqStartEffects` | An item: load the item model, then use it |
| 3 | `as_state_attack_start` | `roboAttackSeqUpdateMotion` | A weapon attack or counter: place, approach and strike |
| 4 | `as_state_attack_hit` | `roboAttackSeqUpdateTargets` | The hits land: reactions, damage, deaths, follow-ups |
| 5 | `as_state_combination_start` | `roboAttackSeqStartNextRound` | The next attacker of a combination joins in |
| 6 | `as_state_analyze` | `roboAttackSeqUpdateAnalyze` | The analyze item shows its data until a button is pressed |

```mermaid
stateDiagram-v2
    direction LR
    s1: 1 special_loading
    s2: 2 item_loading
    s3: 3 attack_start
    s4: 4 attack_hit
    s5: 5 combination_start
    s6: 6 analyze
    s0: 0 deactive
    [*] --> s3: weapon
    [*] --> s2: item
    [*] --> s1: special
    s1 --> s4
    s2 --> s4
    s2 --> s6: item 26
    s3 --> s4
    s4 --> s3: evasion or counter<br/>(stage 200 / 100)
    s4 --> s5: combination granted
    s5 --> s3: stage 11
    s4 --> s0: attack over
    s6 --> s0: button pressed
```

### Placing the actors

Every strike starts by measuring the two E.S. `roboAttackSeqSetupFlags(attacker, target, tech)` sets the attack flags and the move distance.

| Flag | Value | Set when |
| --- | --- | --- |
| `ROBO_ATTACK_FLAG_SHOT` | 0x01 | The technique has flag 0x20 (`BATTLE_SLOT_SHOT`). This is a shot, a ranged attack, and the move category becomes 3 |
| `ROBO_ATTACK_FLAG_NEAR` | 0x04 | `roboActorsAreNear`: the distance in the XZ plane, less the radius of both E.S., is below 30 |
| `ROBO_ATTACK_FLAG_TARGET_ABOVE` | 0x08 | `moveScriptDiffHeightGet` of the height difference is `MVS_DIFFHEIGHT_UP` |
| `ROBO_ATTACK_FLAG_TARGET_BELOW` | 0x10 | It is `MVS_DIFFHEIGHT_DOWN` |

The radius of an E.S. is its `BattleStats.percent` divided by 100. Flag 0x01 (`ROBO_ATTACK_FLAG_SHOT`) and `BATTLE_SLOT_SHOT` mark a shot: every use in these files picks the shot camera, the shot motion state or the shot reaction for them. The move distance is 0 for a shot at a near target and for a blow at a near target at the same height. Every other strike gets 80, so the attacker runs or flies in before it strikes.

`roboAttackSeqPlaceActors(fixedDistance)` then puts the E.S. in place for the camera. It works in a frame that is turned half a circle when the attacker is an enemy, so both sides attack along the same axis.

| Technique | Layout |
| --- | --- |
| Flag 8 and flag 1 (a whole own side) | Every target at its home position and home facing, at the attacker's height (or 30 for kind 4) |
| Flag 8 and flag 2 (a whole other side) | The attacker at (0, its height, 40) of the frame, every target at its home position at that height |
| Flag 4 (self) or flag 1 (own side) | Every target at its current position, turned to its home facing |
| Flag 2 (one target of the other side) | The attacker and the target face each other on the Z axis of the frame, at plus and minus half of a distance |

For the facing layout the distance is the radius of the attacker plus the move distance plus the radius of the target. When `fixedDistance` is set (a near blow or a counter) it is the attacker's `distanceMargin` (15) plus the target's radius, and the attacker takes the target's height. A technique of kind 4 lifts the actors to the height 30, which suggests an attack in the air. The placement asks for a reset of the effect key ranges.

```text
 frame of the attack (turned by pi for an enemy attacker)

        +z
         ^
         |   attacker  (0, y, +d/2)
         |      |
         |      |  d = rA + moveDistance + rT
         |      v
  -------+--------------> x
         |
         |   target    (0, y, -d/2)
```

`roboActorsHaveHeightGap(low, high)` is true when the stage is not in its modes 1 or 2 (`roboMapIsAirField`), the low E.S. stands below the height 4 and the high one is at least 10 above it. It selects the camera for a shot from the ground at a target in the air.

### The approach and the strike

State 3, `roboAttackSeqUpdateMotion`, plays a weapon attack. Its stage counter runs through these values:

| Stage | What happens |
| --- | --- |
| 0 | Set up the flags and show the skill name banner (`battleEntryStartWithMode`). A technique with flags 0xD (own side, self or a whole side) needs no approach and goes to stage 0x32 at once. Otherwise place the actors and choose the camera and the approach (table below) |
| 9 | Wait for the start motion (state 6) of a blow to end, then start the attacker's move script and go to stage 0xB |
| 0xB | Wait until the move script says the strike is due (`moveScriptIsAttackEndDue`), end the approach and go to stage 0x32 |
| 0x32 | Strike (below) |
| 0x64 | Start a counter with the roles exchanged (`roboAttackSeqStartSwappedFlagsTwo`), camera 9, go to 0x12C |
| 0xC8 | Start a counter after an evasion (`roboAttackSeqStartSwappedFlagsOne`), camera 9, go to 0x12C |
| 0x12C | Wait until the slot state is inactive (`filterCutInIdle`), then go to 0x32 |

At stage 0 the approach depends on the kind of strike:

| Strike | Near | After a retarget | Otherwise |
| --- | --- | --- | --- |
| Shot (flag 0x01) | Camera 3 `NEAR_MOVE` | Camera 5 `NEXTTARGET_SHOT` | Camera 2 `FAR_MOVE` |
| Blow | Straight to the strike | Camera 6 `NEXTTARGET_BLOW` | Camera 4 `STEPIN` |

A shot sets the attacker's motion state 1 and starts its move script to the firing point. A blow that is the first command of the turn first plays the start motion (state 6) and waits at stage 9. A later blow starts the move script at once. The move script (`roboAttackSeqStartAttackerScript`) gets the category of the attack flags (`moveScriptCategoryGet`), the select bits (bit 0 for an odd current order unit, `MVS_SELECT_BIT_1` during a combination, `MVS_SELECT_BIT_3` after a retarget), the two positions and the distance radius plus move distance minus `distanceMargin`. When no move script fits, it asserts `攻撃行動の検索に失敗` ("search for the attack action failed"). [Battle engine: Move scripts](battle-engine.md#move-scripts) describes the move script player.

At stage 0x32 the attacker strikes:

1. A technique for a whole side (flag 8) selects camera 11 `ALL_START` and sets the attacker's motion state to the technique's `code`.
2. A blow selects camera 9 `BLOW_START` and the motion state `code - 7`, and asks the target for its slot state.
3. A shot makes the attacker face the target. With a height gap it selects camera 8 `UP_SHOT_START`. The motion state is `code`.
4. `battleActorHandleCommand` computes the session (hits, damage, criticals).
5. `roboAttackSpawnEffect` spawns the effect of the technique on every living target.
6. In a combination round the previous attacker is reset (`roboAttackSeqStart`).
7. The sequence goes to state 4.

```mermaid
flowchart TD
    A["stage 0<br/>flags, name banner"] --> B{"flags & 0xD?"}
    B -- yes --> X["stage 0x32"]
    B -- no --> SH{"shot?"}
    SH -- yes --> SC["camera 3 / 5 / 2<br/>motion 1, move script"]
    SC --> W["stage 0xB<br/>wait for the strike point"]
    SH -- no --> NE{"near?"}
    NE -- yes --> X
    NE -- no --> BC["camera 6 / 4"]
    BC --> FI{"first command of the turn?"}
    FI -- yes --> M6["motion 6, stage 9<br/>wait for the motion"]
    M6 --> MS["move script"]
    FI -- no --> MS
    MS --> W
    W --> X
    X --> ST["camera 11 / 9 / 8<br/>motion from tech code<br/>battleActorHandleCommand<br/>effects"]
    ST --> S4["state 4, as_state_attack_hit"]
```

The effect of a strike is spawned by `roboAttackSpawnEffect`. The request takes the motion actors of attacker and target, the group id `(roboKeyEntryValue << 12) | eventId` (the key value of the attacker for the technique and the event id at +0x1A of the command), the members 0, 1 and 3 of the attacker (its child models), and a spawn counter of half the target's radius value. A target that is not hit (kind 0) gets no hit flag. A hit gets the flag 1, the element bits of the technique and, for a guarded hit, the flag 0x200. The handle of the effect is kept in the target's `unk_230[1]`. [sef](../libraries/sef.md) describes the effect system.

### Hits

State 4, `roboAttackSeqUpdateTargets`, waits for the motions to report their hits. The motions of the E.S. raise flags that `sefActorFlagsGet` reads every frame:

| Motion flag | Raised by | Meaning here |
| --- | --- | --- |
| 1 | A target | The hit lands now |
| 2 | The attacker | The attack motion is over (`startRequested`) |
| 0x20000000 | A target | Play the alternate face cut-in (`soundSlotAlternateStart`) |
| 0x40000000 | A target | The target dodges now |
| Bit 38 | A target | Super knockback |

Stage 0 waits for a pending evasion (see the next section). Stage 10 is the normal stage. For each target of the session it checks the flags:

1. A target whose move script is still running keeps the stage open.
2. A target that raises 0x40000000 starts its evasive move script. A technique for a whole side uses category 9, any other the category of the strike. The combination is refused for this attack, the target's owner mode 4 is requested, and the rest of the attacker's queue is cleared (`roboAttackSeqResetPending`).
3. A target that raises flag 1 takes the hit (`roboAttackSeqApplyHit`). When the hit marked the target (`unk_230[0]`) and its HP is 0, its death sequence starts (`roboDeadseqStart`). For a special attack the HUD owner of the target is told first. When the attacker still has commands, it looks for a new target (see [Retargeting](#retargeting)). When the marked target lives, the combination roll runs (`roboAttackSeqUpdateCombination`).

When all targets are done the stage looks at the attacker. A pending counter starts as soon as the attacker's motion is over. Otherwise, once the attacker's motion is over, the start delay has run out and all face cut-ins are free (`roboAttackSeqIsStartReady`), the attack ends with `roboAttackSeqSetState`. Any technique that is not a weapon (items and specials) forces the end of the turn.

`roboAttackSeqApplyHit` applies one hit to one target:

1. Count the hit. The target's hit counter `unk_240` goes up by one (at most 999) and the attack's hit count `pendingCount` too. A guarded hit (flag 0x200 of the target's `kindWord`) sets the counter back to 1 and is not counted. The counter is copied to `unk_D8` of the target's stats.
2. Apply the session result to the unit (`battleUnitSetValueByKindSecondary`).
3. An `actionKind` of 8 posts the end event of the target (`battleActorPostEndEvent`).
4. Play a sound for each element bit of the technique: 0x2 plays 0x2C, 0x4 plays 0x2D, 0x8 plays 0x2E and 0x10 plays 0x2F.
5. By the kind in the low byte of `kindWord`: kind 1 is damage (`roboAttackSeqDamageHit`). Kind 2 is a recovery, shown with `actorOwnerHandleRelease` in the style 2 (critical), 4 (guarded) or 0, followed by a refresh of the HUD. Any other kind prints `未対応アトリビュート pDef->hitAtr 0x%X` ("unsupported attribute").
6. When the target's stats word at +0x24 shares a bit with the technique's `statMask`, request owner mode 1 of the target.

The flags of the high byte of `kindWord` are 0x100 for a critical hit and 0x200 for a guarded hit, as on [Battle: The outcome of a command](battle.md#the-outcome-of-a-command).

`roboAttackSeqDamageHit` shows the damage and moves the target:

1. Add the damage to the attack's total (`pendingHandle`).
2. When the striking E.S. is on the side of the first attacker, give the first attacker Anima points equal to the damage (`roboParamAddAnimaPoints`, see [E.S. battles](es-battle.md)). Damage dealt by a counter gives no points.
3. Send the damage number to the HUD (`battleActorDamageNumberSubmit`) with the style 2 for a critical hit, 4 for a guarded hit and 0 otherwise, the running total and the hit counter.
4. Choose the reaction motion and its sound (table below).
5. Choose the knockback scale.
6. When the hit marked the target, send the request `think` with mode 2 to the battle script, with the attacker's table row and the technique. The script can react to the hit.
7. Push the target back with `roboTargetStartVectorRows`, unless the technique has `moveFlags` bit 0x80. Then only the debug line `ノックバック禁止技` ("move that forbids knockback") is printed.
8. Roll the counter (`combatSessionCanCounter`, see the next section).

| Hit | Target faces | Motion state | Unit sound | Extra |
| --- | --- | --- | --- | --- |
| Guarded (0x200) | Any | 4 | 2 | |
| Normal | The attacker (more than a quarter turn apart) | 29 | 4 | |
| Critical (0x100) or super knockback | The attacker | 30 | 5 | Sound 43 |
| Any other | Away from the attacker | 31 | 5 | |

| Case | Knockback scale |
| --- | --- |
| Super knockback (motion flag bit 38) | 4.0, with the debug line `スーパーノックバック` |
| Guarded hit on a marked target | 0.5 |
| Critical hit on a marked target | 1.5 |
| Otherwise | 1.0 |

The push is a short vector track. `roboTargetStartVectorRows` takes the look direction from the attacker to the target and starts the target's vector rows with the keys `gRoboLookKeys` ({0, 0}, {5, 3.5}, {10, 5}) times the scale. Read as (time, distance) pairs, the target slides back 5 units in 10 frames at scale 1. It turns the target to face the attacker, unless it already faces within a quarter turn of that direction.

```mermaid
flowchart TD
    H["motion flag 1 on a target"] --> AH["roboAttackSeqApplyHit"]
    AH --> CNT["count hit, element sounds"]
    CNT --> K{"kind"}
    K -- 1 --> DH["roboAttackSeqDamageHit"]
    K -- 2 --> HE["recovery number"]
    DH --> AP["Anima points to the first attacker"]
    AP --> NUM["damage number, total, hit count"]
    NUM --> RE["reaction motion 4 / 29 / 30 / 31"]
    RE --> KB["knockback x4 / 0.5 / 1.5 / 1"]
    KB --> CO{"counter rolled?"}
    CO -- yes --> CS["roboAttackSeqBeginCounter<br/>session phase 2"]
    AH --> DEAD{"marked and HP 0?"}
    DEAD -- yes --> DS["roboDeadseqStart, retarget"]
    DEAD -- no --> BO["roboAttackSeqUpdateCombination"]
```

### Evasions and counters

The E.S. battle uses two of the three reactions of the character battle, the evade reaction and the counter. Their rolls are the functions of `src/ov02/calc_hit.c` described on [Battle: Reactions](battle.md#reactions). The attack sequence plays them.

The evasion is rolled when the targets are applied. `roboSessionTargetEvades` calls `combatSessionTargetEvades`. When it succeeds, `roboAttackSeqBeginEvasion` sets the session phase to 3, clears the kind of the first target (the hit misses), refuses the combination and marks the evasion as pending. The attacker strikes as usual. In state 4, stage 0 waits until the target's motion raises 0x40000000. Then the attacker's remaining queue is cleared and the target starts its evasive move script (`roboAttackSeqApplyParams`, `roboAttackSeqStartMoveScript`, which asserts `回避行動の検索に失敗`, "search for the evasion action failed"). Stage 5 waits for that move script to end, and the sequence goes to state 3 at stage 0xC8, where the counter starts.

The counter is rolled after each damage hit. `roboSessionCanCounter` calls `combatSessionCanCounter`. When it succeeds, `roboAttackSeqBeginCounter` sets the session phase to 2, refuses the combination and marks the counter as pending. After the hits, as soon as the attacker's motion is over, the attacker's remaining queue is cleared and the sequence goes to state 3 at stage 0x64.

Both counters run through `roboAttackSeqStartSwapped`. The target becomes the attacker and the attacker the target. The new attacker strikes with its first weapon command (`roboCommandWeaponFirstGet`, command 6). The function starts a new session with the old attacker as the target, resets both E.S. to face each other, places them at the fixed distance, plays sound 0x23 and shows the name of the counter weapon. The counter is a blow from close range with camera 9 `BLOW_START`. A counter ends the turn of the E.S. that was attacked first, because its queue was cleared.

```mermaid
sequenceDiagram
    participant A as attacker
    participant AS as attack sequence
    participant T as target
    Note over AS: submit: combatSessionTargetEvades
    alt evasion
        AS->>AS: phase 3, hit cleared, no combination
        A->>T: strike (misses)
        T-->>AS: motion flag 0x40000000
        AS->>T: evasive move script (stage 5)
        AS->>AS: state 3, stage 0xC8
    else hit
        A->>T: strike, damage
        AS->>AS: combatSessionCanCounter
        AS->>AS: phase 2, wait for attacker motion end
        AS->>AS: state 3, stage 0x64
    end
    AS->>T: roles exchanged, first weapon
    T->>A: counter blow, camera 9
```

### Retargeting

A queue can hold several weapon attacks on one target. When the target dies while the attacker still has commands, `roboAttackSeqRetargetPlayer` picks a new one for a party E.S.:

1. List the living enemies by their place in the turn order.
2. Take the first living enemy whose place comes after the attacker's own place. The debug line says `自分より遅い敵を発見` ("found an enemy slower than myself").
3. When there is none, take the first living unit of the enemy slot range. The debug line says `自分より遅い敵がいないので若い順に決定` ("no enemy slower than myself, so decided in ascending order").
4. Store the new target in `unk_270`, set `unk_26C` and print `攻撃対象変更` ("attack target changed").

When no target is found, or the attacker is an enemy, the rest of the queue is cleared. The next weapon command then waits in `queueExecuteCurrent` until the death sequence of the old target is over (`roboDeadseqIsDone`), moves the new target into `unitIndex` and submits the attack with `roboCommandSubmitFromHome`. That submit sets the "next target" bit, which selects the `NEXTTARGET_SHOT` and `NEXTTARGET_BLOW` shots and the move script variant for a second approach.

### The combination attack

A combination attack is a follow-up strike by the other party E.S. on the same target after the last weapon attack of a turn. The code calls it the bonus. The camera shots `COMBINATION_BLOW_START` and `COMBINATION_SHOT_START`, the voice lines `<name>_cmb1` and `<name>_cmb2` of the face pictures, and the state name `as_state_combination_start` give the real name.

`roboAttackSeqUpdateCombination` runs after every hit that leaves the target alive. It does nothing unless the session phase is 0 (no evasion or counter), the first attacker's queue is exhausted (this was its last command), the technique is a weapon technique (kind 0) and the technique is not for a whole side (no flag 8, `ROBO_TECH_FLAG_NO_COMBINATION`). The roll is made once per attack, while `combinationState` is 0:

1. Roll `xglSRand() % 100` and compute the chance with `roboCombinationChanceGet` (`src/ov02/robo_param.c`).
2. The combination happens when the roll is below the chance and there are at least two attackers.
3. With three attackers and an active Anima on the first attacker, two rounds are granted and the banner shows string 0x3E. Otherwise one round is granted and the banner shows string 0x3D.
4. A lost roll sets `combinationState` to 1 and a start delay of 10 frames.

The chance is 0 for an enemy. For a party E.S. it is the sum of two parts. The first is `gRoboModeChanceBonus` of the Anima level of every living party E.S.: 0, 10, 20 or 30 points for the levels 0 to 3. The second is the sum of `unk_10` of every technique in the first attacker's queue of this turn. A turn of many attacks with weapons that carry a combination value therefore raises the chance, and so do active Animas on the whole party.

While rounds remain, the first round saves the hit and evade rates of every unit (`roboAttackSeqSaveStats`), sets the hit rate of every party E.S. to 99 and the evade rate of every enemy to 0, and selects state 5. `roboAttackSeqEnd` restores the rates (`roboAttackSeqRestoreStats`). A combination strike therefore hits almost surely. When all granted rounds are played, the start delay of 10 frames lets the last strike settle.

State 5, `roboAttackSeqStartNextRound`, brings in the next partner:

1. At stage 0 the partner's face cut-in plays its line `_cmb1` or `_cmb2` at random (`roboFaceCutInStart(partner, rand & 1)`, see [Face pictures and voices](#face-pictures-and-voices)), and the stage becomes 10.
2. At stage 10 it waits for face slot 0 (`faceCutInIsFinished(0, 20)`).
3. It checks `pAS->nAttackerCurrent + 1 < pAS->nAttackerNum`, fixes the previous attacker's home height and counts the round.
4. The partner becomes the attacker with its first weapon command, and a new session starts against the same target.
5. The partner is placed 40 units from its own position along the offset `gRoboAttackSeqOffsetVector` (0, 0, -40), turned by its look angle to the target plus or minus pi/3 (60 degrees, the sign follows the look angle). It faces the target, and its move distance is the gap less both radii.
6. It fades in (mode flags 3, `ratio` 0), takes motion state 1, and its move script starts.
7. Camera 13 `COMBINATION_SHOT_START` for a shot technique (flag 0x20), else 12 `COMBINATION_BLOW_START`. The sequence goes to state 3 at stage 0xB, so the partner flies in and strikes.

```mermaid
flowchart TD
    H["hit, target alive"] --> C1{"phase 0, last command,<br/>weapon, not a whole side?"}
    C1 -- no --> E["no roll"]
    C1 -- yes --> R{"combinationState == 0?"}
    R -- yes --> ROLL{"rand%100 < chance<br/>and attackers >= 2?"}
    ROLL -- no --> NO["combinationState 1, delay 10"]
    ROLL -- yes --> TWO{"3 attackers and<br/>Anima active?"}
    TWO -- yes --> G2["2 rounds, string 0x3E"]
    TWO -- no --> G1["1 round, string 0x3D"]
    G2 --> RD
    G1 --> RD
    R -- no --> RD{"combinationState 2 and<br/>rounds left?"}
    RD -- yes --> SV["first round: save rates,<br/>party hit 99, enemy evade 0"]
    SV --> S5["state 5: partner joins<br/>cmb voice, camera 12/13"]
    RD -- no --> DL["delay 10"]
```

### Special attacks

A special attack (commands 15 to 17) is a technique of the E.S.'s key record. It is played by state 1, `roboAttackSeqPlayActionEntry`, which loads its own data:

1. Stage 0 loads the file with the key `0x030100AC + entry` to the address 0x980000. The keys `0x0301xxxx` are the battle motion packs (`pac\bat\`, see [Files and resources](../architecture/files-and-resources.md)). When the action entry has a `templateId`, a second file (`weaponModelFileKeyGet(templateId)`) is loaded to 0xA19000. The stage clears the flag `battleEnded` of the battle table (`roboSoftResetAllowClear`), places the actors, sets the attacker's motion state 1 when it is idle and selects camera 15 `SPECIAL`.
2. Stage 10 waits until no CD read is queued and attaches the loaded payload to the attacker (`battleActorAttachActionPayload`).
3. Stage 20 waits until the sound banks are ready (`seReleaseIfReady`).
4. Stage 30 sets `battleEnded` again (`roboSoftResetAllowSet`), finishes the entry, refreshes the HUD, shows the name banner, counts the use of the special for the E.S.'s key (`roboParamApplyId`, which also clears `modeActive`), computes the session, mounts the weapon model 3 when a template was loaded, sets motion state 27, sets every target to motion state 1, spawns the effects and goes to state 4.

The special menu offers a special only while the Anima of its level runs. `roboModeIsActive(actor, level)` requires `modeActive`, an `activeMode` equal to the level and a non-zero key record entry for it. Because `roboParamApplyId` clears `modeActive`, an E.S. can use one special per Anima.

### Items and analysis

An item command (18) is played by state 2, `roboAttackSeqStartEffects`:

1. Stage 0 selects camera 19 `ITEM_USE` on the item's target, shows the item name, sets the user's motion state 5 and loads the item model (`actionModelLoad(4, item)`). It also clears `battleEnded`.
2. Stages 10 and 20 wait for the CD and for the sound banks, as for a special.
3. Stage 30 waits for the user's motion, places the actors, selects camera 21 `ITEM_USE_TARGET_ALL` for an item for a whole side or 20 `ITEM_USE_TARGET` otherwise, computes the session and spawns the effects.
4. Item 26 (`commandId` 26 with command kind 3) goes to state 6. Every other item goes to state 4.

Item 26 is the analysis item. Its target menu uses the camera `ITEM_ANALYZE_SELECT` instead of `ITEM_TARGET_SELECT`, and its state 6, `roboAttackSeqUpdateAnalyze`, holds the screen. Stage 0 waits until the user's motion raises flag 2 and enables the cursor of the message window (`analysisPanelSetEnable(1)`). The stage then counts 0x14 frames (`ROBO_IDLE_INPUT_FRAMES`), and after that each frame checks pad 0 for circle or cross. On a press the cursor is hidden and the turn ends (`roboAttackSeqSetState` with the flag set). What the analysis displays is the target panel `gAnalysisPanelBlock` of the battle HUD, which `analysisPanelSetEnable(1)` fades in: the name, the gauges, the element icons and three item entries of the target unit (see [The Database and the Segment File: The target panel](database-and-segment-file.md#the-target-panel)).

### The end of an attack

`roboAttackSeqSetState(leadAttacker, flag)` closes one command. When the lead attacker's queue is exhausted, or `flag` is set, `attackPhase` becomes 3 and the battle flow goes to state 8, `state_attack_final_next`. Otherwise `attackPhase` becomes 2 and the next command of the queue is submitted from the input state.

`roboAttackSeqEnd` is called by the flow when the attack is over. It clears `attackPhase`, clamps the attacker's height to the ground (`moveScriptClampHeight`) and makes it its home height, resets the attacker, restores the saved rates, and for every target clamps its height (unless the actor flag 0x8 is set), makes it the home height, applies the final stat changes of the session (`calcStatAtk`) and resets it. Last it clears the sample flags (`scSampleEnableClear`) and the session record (`battleRecordBlockClear`).

### Unused code

`roboAttackSeqUpdateMoveVectors` has no caller. It reads the start and end of the attacker's move script, takes the difference in the XZ plane scaled to a length of 30 (a vector subtraction on the vector unit), builds a base vector at the end point with the height 0.1, adds the offset, and raises both vectors by 10 six times. Nothing is stored. It also copies the tables `gRoboAttackSeqFullWeights` (four times 128) and `gRoboAttackSeqMaskTable` (20 words of 0 or 128) into its frame without reading them. The shape suggests a debug drawing of the approach path.

## The camera modes

Every step of an E.S. attack and every menu selects a camera shot with `battleCameraShotSet(mode, first, second, file, line)` in `src/ov02/battle_camera_shot.c`. The function stores the mode and the table rows of the two E.S. in `gBattleArmedTrigger` and starts the shot that belongs to the mode. The shots are played by functions of `src/main/battleCamShot.c` (`camShotSetupPair`, `camShotPlayRandomLine` and others), which drive the battle camera director described in [Battle engine: The battle camera director](battle-engine.md#the-battle-camera-director). The file and line arguments are only for debugging.

The names of the modes are in the debug camera tool, `gCameraModeNames` in `src/ov02/debug_camera.c` (see [Debug tools](debug-tools.md)). They match every use in the E.S. code.

| Mode | Name | Selected by |
| --- | --- | --- |
| 0 | `NOCTRL` | Nobody in these files |
| 1 | `MENU` | `roboActorStartEntry`, `startActorEntry` and a target change in `roboTargetSelectByPad`: the view of the acting E.S. and its target while the top menu is open |
| 2 | `FAR_MOVE` | A shot at a distant target |
| 3 | `NEAR_MOVE` | A shot at a near target |
| 4 | `STEPIN` | The approach of a blow |
| 5 | `NEXTTARGET_SHOT` | A shot after a retarget |
| 6 | `NEXTTARGET_BLOW` | A blow after a retarget |
| 7 | `SHOT_START` | Nobody in `OV02` |
| 8 | `UP_SHOT_START` | A shot from the ground at a target in the air |
| 9 | `BLOW_START` | The strike of a blow and every counter |
| 10 | `DIRECT_SHOT_START` | Nobody in `OV02` |
| 11 | `ALL_START` | A technique for a whole side |
| 12 | `COMBINATION_BLOW_START` | A combination round with a blow |
| 13 | `COMBINATION_SHOT_START` | A combination round with a shot |
| 14 | `ANIMA` | The Anima menu opens |
| 15 | `SPECIAL` | The special menu, the strategy menu and the play of a special attack |
| 16 | `ITEM_SELECT` | The item menu opens |
| 17 | `ITEM_TARGET_SELECT` | The target of an item is chosen |
| 18 | `ITEM_ANALYZE_SELECT` | The target of the analysis item (26) is chosen |
| 19 | `ITEM_USE` | An item is taken out |
| 20 | `ITEM_USE_TARGET` | An item for one unit takes effect |
| 21 | `ITEM_USE_TARGET_ALL` | An item for a whole side takes effect |
| 22 | `CHARGE` | Charge and the start of an Anima |
| 23 | `PC_DEAD` | The defeat of a party E.S. (`src/ov02/robo_deadseq.c`) |
| 24 | `START` | The start of the battle (`src/ov02/robo_state.c`) |
| 25 | `WIN` | A won battle |
| 26 | `LOSE` | A lost battle |
| 27 | `ESCAPE` | Escape |

`battleCameraShotReset` puts camera 0 in state 4 at (0, 2, 6) with a field of view of 50 degrees (0.8726647 radians) and enters the battle mode one at the start of a battle. [Cameras](cameras.md) describes the camera system under the shots.

```mermaid
flowchart LR
    M["menus"] -->|"1, 14, 15, 16, 17, 18"| T["battleCameraShotSet"]
    Q["queueExecuteCurrent"] -->|"22, 27"| T
    AS["attack sequence"] -->|"2..6, 8, 9, 11..13, 15, 19..21"| T
    F["robo_state, robo_deadseq"] -->|"23..26"| T
    T --> S["shot function of<br/>src/main/battleCamShot.c"]
    S --> D["battle camera director<br/>battleCameraShotUpdate each frame"]
```

## The battle menus

The E.S. battle has its own menus, written in `src/ov02/robo_menu.c` (`robo_menu.euc.c` in its asserts). They build lists of text records and hand them to the E.S. front end of the HUD, which draws them (see [Battle HUD: The E.S. front end](battle-hud.md#the-es-front-end) and [Battle HUD: The command lists](battle-hud.md#the-command-lists)). The menus read the pad and push commands into the queue of the acting E.S.

### The source table

All menu state lives in `gBattleSourceTable` (`BattleSourceTable`, in the `.bss` of the file).

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `BattleActor *` | `currentActor` | The E.S. whose turn it is |
| +0x04 | `s32` | `entryEnabled` | Set while the turn's entry runs |
| +0x08 | `s32` | `actorSettled` | Set when the E.S. is under the player's control and the menu is open |
| +0x0C | `s32` | `actorEntryStarted` | Set once the player returned to the top menu from a submenu. The top menu then keeps the cursor on the row it came from |
| +0x10 | `BattleSourceCallbacks *` | `callbacks` | The open menu, a row of `gEntryHandlerTable` |
| +0x14 | `s32` | `textRecordIndex` | The row of the Anima entry in the top menu, -1 when there is none |
| +0x18 | `BattleSourceRecord *[11]` | `activeSourceRecords` | The units of the turn order lane |
| +0x44 | `s32[11]` | `activeSourceIds` | Their face ids |
| +0x70 | `s32` | `activeRecordCount` | Number of entries in the lane, at most 11 (assert `pInput->nFaceNum < NUM_OF(pInput->anFaceList)`) |
| +0x74 | `s32` | `actionStarted` | Set when the top menu opened |
| +0x78 | `s32` | `currentActionKind` | The item chosen in the item menu |
| +0x7C | `s32` | `currentActiveIndex` | The target of that item |
| +0x80 | `BattleEntryInfo` | `entryInfo` | The EN box of the HUD: EN, maximum EN, the queued commands with name and cost, the command under the cursor |

The asserts name the input block `pInput` with the members `pMenuState` and `anFaceList`, and the menu builder `pConstructor` with `aMenu` and `nNum`.

`battleSourceTableInit` clears the table, selects the empty menu 0 and enters the E.S. HUD (`sceneEnter`). `battleSourceTableInitWithCallback` clears it and the main callback hook for the end of the battle.

### Opening the menus of a turn

`roboActorStartEntry(actor)` is called once per turn for the acting E.S. It stores the actor, enables the entry, sets the HUD publish mask, sets the target panel to mode 2 and the party panels to mode 0, and shows the turn panel (`esHudSetDamageNumbersLayer`). Then it tests `roboActorIsManual`, which is true when the E.S. is on manual control (its strategy `unk_8E` is 3) or is the active leader (`active`).

For a manual E.S. it sets `actorSettled`, closes the A list, starts the HUD sequence and restores the target. The target is the remembered command target (`unitGetCommandUnitIndex`), and when that unit is gone the first opponent. It selects camera 1 `MENU` on the pair and opens menu 1, the top menu.

For any other E.S. it sends the request `think` with mode 1 to the battle script and selects the empty menu 0. The script decides the commands (see [Battle scripts](#battle-scripts) and [Thinking](#thinking)).

```mermaid
flowchart TD
    S["roboActorStartEntry(actor)"] --> P["publish mask, panel modes,<br/>turn panel"]
    P --> M{"roboActorIsManual?<br/>strategy 3 or active leader"}
    M -- yes --> T["restore target<br/>camera 1 MENU"]
    T --> H1["menu 1: top menu"]
    M -- no --> TH["request think, mode 1"]
    TH --> H0["menu 0: nothing"]
```

### The handler table

`gEntryHandlerTable` holds the menus. It is declared as 12 rows of two function pointers, but `battleEntryHandlerSelect(index)` reads it as rows of three words (`index * 3`), so it is 8 menus with three callbacks each: an open function, a per-frame function (`onActorEnter`) and a pad function (`onActorSecond`).

| Menu | Open | Per frame | Pad | Purpose |
| --- | --- | --- | --- | --- |
| 0 | none | none | `entryHookNoop` | No menu. Used while the script thinks and between turns |
| 1 | `battleActionMenuOpen` | `battleActionTextRecordUpdate` | `roboTargetSelectByPad` | The top menu with the target cursor |
| 2 | `battleCommandMenuBuild` | none | `battleCommandMenuPadStep` | The weapon menu |
| 3 | `battleAnimaMenuOpen` | none | `battleRestartMenuPadStep` | The Anima menu |
| 4 | `battleSpecialMenuOpen` | none | `battleQueueRestartPadStep` | The special attack menu |
| 5 | `battleItemMenuOpen` | none | `battleActionKindPadStep` | The item menu |
| 6 | `entryPublishCurrent` | none | `battleActionTargetPadStep` | The target of an item |
| 7 | `battleStrategyMenuBuild` | none | `battleStrategyPadStep` | The strategy of the allies |

`battleEntryHandlerSelect` stores the row in `callbacks` and calls its open function with the current actor. `battleResetToSlot(menu)` plays sound 4, closes the B list and selects the menu. `startActorEntry` returns to the top menu: it sets `actorEntryStarted`, prepares the A list, selects camera 1 and opens menu 1. `battleSourceEntryEnd` closes everything: it resets the panel modes, prepares the A list, hides the B list, the ring cursor, the reticles, the texts and the panels, clears the actor and the flags and selects menu 0.

`battleSourceCallbacksRun(pad)` runs the open menu once per frame from the input state of the battle flow. It returns at once when the entry is disabled, when there is no current actor or when the actor is not under manual control. Otherwise it calls the per-frame function, asserts that the pad function exists, and calls the pad function only when the queue is not yet marked for execution, the sound banks are ready (`seReleaseIfReady`), no face cut-in plays (`faceCutInsAllFree`) and the HUD is ready (`mainGetStatusB`).

`battleMenuIsOpen` is true while the entry is enabled under manual control. The script native `menuCtrl` calls `battleMenuCommandRun(actor, mode)`, which plays the menu commands for a tutorial script: mode 0 returns to the top menu with sound 8, and the modes 1, 2 and 3 open the weapon, Anima and special menus with sound 2. Without an open menu it prints `メニューが開いていないのに、メニュー操作をしようとしました` ("tried to operate the menu although no menu is open").

```mermaid
stateDiagram-v2
    [*] --> Top: roboActorStartEntry (manual)
    Top --> Weapons: row 19
    Top --> Anima: row 21
    Top --> Special: row 22
    Top --> Items: row 20
    Top --> Strategy: row 23
    Top --> [*]: row 5 Charge / row 4 Escape
    Weapons --> Weapons: circle pushes a weapon
    Weapons --> [*]: R1, or no EN left
    Weapons --> Top: cross on an empty queue
    Anima --> [*]: circle (command 12..14)
    Anima --> Top: cross
    Special --> [*]: circle (command 15..17)
    Special --> Top: cross
    Items --> Target: circle
    Items --> Top: cross
    Target --> [*]: circle (command 18)
    Target --> Items: cross
    Strategy --> Top: circle or cross
    Top: menu 1 top
    Weapons: menu 2 weapons
    Anima: menu 3 Anima
    Special: menu 4 specials
    Items: menu 5 items
    Target: menu 6 item target
    Strategy: menu 7 strategy
```

The buttons are read with the masks of `include/main/xgl_pad.h`: 0x20 `PAD_CIRCLE` confirms, 0x40 `PAD_CROSS` cancels, 0x8 `PAD_R1` ends the weapon input, 0x1000 `PAD_UP` and 0x4000 `PAD_DOWN` move in a list, and 0x8000 `PAD_LEFT` and 0x2000 `PAD_RIGHT` move the target cursor or the columns of a wide list. The repeat bits 0x80 and 0x20 of the pad's `groupRepeated` pass the steps 6 and 5 to the list, which move a long list by pages.

The menu sounds are played with `seStartDefaultVoice`:

| Sound | When |
| --- | --- |
| 1 | The cursor moved |
| 2 | A choice was accepted |
| 3 | A choice was refused (a disabled row, an empty item) |
| 4 | A submenu opens |
| 5 | The commands are complete and the menu closes |
| 8 | Back to the previous menu |
| 0x26 | A weapon was added to the queue |

### Menu texts

The menus fill two record tables of the HUD, `gEntryRecordTableA` for the top menu and `gEntryRecordTableB` for the submenus. Each is a `BattleTextRecordTable` of 64 records (`BATTLE_TEXT_RECORD_COUNT`) and a count at +0x600, 0x608 bytes in all.

| Offset | Type | Name | Meaning |
| --- | --- | --- | --- |
| +0x00 | `const char *` | `firstText` | The name of the row |
| +0x04 | `const char *` | `secondText` | The help text of the row |
| +0x08 | `s32` | `thirdValue` | A number shown in the row: a cost, a level or a count |
| +0x0C | | (unmodelled) | |
| +0x10 | `s32` | `usesFlagValue` | 1 when the row is enabled |
| +0x14 | `s32` | `selectedValue` | The value the row gives when chosen, the command id. 0 for a disabled row |

The count word at +0x600 doubles as a state tag, and the word at +0x604 as the list kind, which the code reaches through the `EntryActor` view of the table (`textRecordCount` and `textListKind`). `setActorState(table, kind)` clears the tag and sets the kind. `battleTextRecordAppend` adds a row (assert `pConstructor->nNum < (int)NUM_OF(pConstructor->aMenu)`), and `battleEntryStateFlush` hands the table to the HUD: with kind 0 to the A list (`packAppendCallsModeA`), with any other kind to the B list (`packAppendCallsModeB`) followed by `packSetModeAndArm(kind)`.

| List kind | Menu | HUD layout |
| --- | --- | --- |
| 0 | Top menu (A list) | The A list |
| 1 | Weapons | 1 |
| 2 | Items | 2 |
| 5 | Anima | 8 |
| 6 | Specials | 9 |
| 7 | Strategy (through `mainSelectEntry`) | 10 |

The rows of the top menu and of the Anima menu come from the template table `gEntryTemplateTable`, rows of three words (two string table indices and the command id). It is declared with 21 rows, but `battleTextRecordAppendTemplate` accepts 24 (`eCmd < RCMD_NUM`) and the rows 21, 22 and 23 are read from `gEntryFrameTable`, the nine words that follow it. Together they are one table of 24 rows, one per command id.

| Row | Strings | Command |
| --- | --- | --- |
| 4 | 32, 33 | Escape |
| 5 | 34, 35 | Charge |
| 12 | 25, 26 | Anima level 1 |
| 13 | 27, 28 | Anima level 2 |
| 14 | 29, 30 | Anima level 3 |
| 19 | 15, 16 | Attack |
| 20 | 17, 18 | Item |
| 21 | 19, 20 | Anima |
| 22 | 21, 22 | Special |
| 23 | 23, 24 | Strategy |

The other rows have the string index -1 and are never shown. The strings come from `stringTableEntryGet`, the battle string table. The E.S. names of the techniques and items come from the battle data instead.

### The top menu

`battleActionMenuOpen(actor)` builds the top menu:

1. Publish the unit panels and the panel of the target, highlight the target in the turn order lane, play sound 4 and show the list, the ring cursor and the text lines of the HUD.
2. Turn the E.S. to its target and request its slot state.
3. Append row 19, Attack, always enabled.
4. When the E.S. has an Anima (`modeNumber` > 0): while an Anima runs, append row 22, Special, enabled when a special of the running level is ready. Otherwise append row 21, Anima, enabled when some level can start (`roboParamCanStartMode` for 1, 2 or 3), and remember its row in `textRecordIndex`.
5. Append row 20, Item, enabled when some ready slot holds an item (`battleAnyItemReady`).
6. Append row 5, Charge, always enabled.
7. Append row 4, Escape, enabled when `battleActorIsSelectable` allows it.
8. Hand the list to the HUD and place the cursor. The remembered row (`unitGetLinkedIndex`) gives the cursor row: the Anima or Special row is row 1, Item is row 1 or 2 and Charge row 2 or 3 depending on whether the Anima row exists. Any other value gives row 0.

`unitGetLinkedIndex` returns the remembered row only when the cursor memory is on (`roboCursorMemoryOn`, true while `gSaveImage.cursorMemoryOff` is 0) or when the player came back from a submenu. Otherwise it returns 19, the Attack row. That byte is the cursor memory option: the options page of the main menu toggles it as option 3, and the debug battle menu of `src/ov02/test.c` edits it under the title "Cursor memory" with "On" as 0. The save code also reaches it under the label `gCursorMemoryOff` (`0x004B3786`, byte 0x46 of the block at `0x004B3740`).

`battleActionTextRecordUpdate` runs every frame while the top menu is open. It rewrites the Anima row with strings 19 and 20, or with string 31 as the help text while the Anima points are fixed (`roboParamPointsAreFixed`: battle key 13, Asher, while the save state index is 0xBC to 0xBF), and updates its enabled state.

`roboTargetSelectByPad` is the pad function of the top menu. Cross moves the cursor to the first row. The repeat bits and up and down move the cursor. Left and right move the target among the opponents (`battleTargetPickByDirection` with the directions 3 and 4), and a new target selects camera 1 again, plays sound 1 and publishes the panels. Every frame it shows the reticles, sets the owner mode 0 on the target's HUD owner and stores the row under the cursor as the remembered row. On circle the row decides:

| Row | Action |
| --- | --- |
| 19 Attack | Sound 2, open menu 2 |
| 20 Item | Sound 2, open menu 5 |
| 21 Anima | Sound 2, open menu 3 |
| 22 Special | Sound 2, open menu 4 |
| 23 Strategy | Sound 2, open menu 7 |
| 5 Charge | Sounds 2 and 5, queue command 5 and close |
| 4 Escape | Sounds 2 and 5, queue command 4 and close |
| A disabled row (value 0) | Sound 3 |

No code of the game appends row 23. The only writes to the top menu list `gEntryRecordTableA` are the six appends of `battleActionMenuOpen` above, and `battleResetToSlot(7)` is called only from the circle case of row 23. The Strategy row has its template, its strings and its handler, but it never appears in the top menu, so the strategy menu (menu 7, list kind 7) cannot be opened in the game.

### The weapon menu

`battleCommandMenuBuild` lists the weapon commands 6 to 8 for a party E.S. and 6 to 11 for an enemy (the enemy case is only reached through a script). Each command with a technique becomes a row with its weapon name, its technique text, its cost and its command id. It is enabled when it is affordable together with the commands already queued.

`battleCommandMenuPadStep` handles the pad. Up and down move the cursor. Every frame the EN box of the HUD is refilled (`battleEntryInfoFromActor`): it shows the EN, the maximum EN, every queued command with its name and cost, and the command under the cursor. The target keeps owner mode 0.

1. Circle on a disabled row plays sound 3. Circle on an enabled row plays sounds 2 and 0x26 and pushes the command. When no weapon is affordable any more, the queue is marked for execution, sound 5 plays and the menu closes. Otherwise the menu is rebuilt.
2. R1 (0x8) with a non-empty queue plays sound 5, closes the menu and marks the queue for execution.
3. Cross plays sound 8. With commands in the queue it pops the last one and rebuilds the menu. With an empty queue it refills the EN box from the unit and returns to the top menu.

So the player fills the turn with weapon attacks until the EN runs out, or ends the turn early with R1.

```mermaid
flowchart TD
    O["menu 2 open<br/>rows 6..8"] --> P{"button"}
    P -- circle, disabled --> B3["sound 3"]
    P -- circle, enabled --> PU["sounds 2, 0x26<br/>queuePush"]
    PU --> A{"any weapon<br/>still affordable?"}
    A -- no --> RUN["mark queue, sound 5,<br/>close menus"]
    A -- yes --> O
    P -- R1 --> NE{"queue empty?"}
    NE -- no --> RUN
    P -- cross --> E{"queue empty?"}
    E -- no --> POP["sound 8, queuePop"]
    POP --> O
    E -- yes --> TOP["sound 8, back to the top menu"]
```

### The Anima menu

`battleAnimaMenuOpen` selects camera 14 `ANIMA`, sets dispatch mode 1 and requests the slot state of the E.S., then appends the rows 12, 13 and 14 for the Anima levels the E.S. has (`modeNumber` at least 1, 2 and 3). Each row is enabled when `roboParamCanStartMode` allows that level. The pad function `battleRestartMenuPadStep` moves with up and down, accepts a row value from 12 to 14 on circle (sounds 2 and 5, `queueRestartWithValue`, close) and returns to the top menu on cross.

`roboParamCanStartMode` (`src/ov02/robo_param.c`) allows a level when the points are not fixed, no Anima runs and the current Anima points reach the cost of the level (`roboModeCostGet`, 100, 200 and 300 points for the levels 1, 2 and 3 in `gRoboModeCostTable`).

### The special attack menu

`battleSpecialMenuOpen` selects camera 15 `SPECIAL`. It asserts that the Anima level is between 0 and 3 (`0 <= RPARAM(pCurrent)->animaLv && RPARAM(pCurrent)->animaLv < 4`, which also gives the original name of `activeMode`). A party E.S. (battle key below 0x12) has three specials and any other unit one. For each special that the key record holds (`roboKeySpecialTechGet(actor, i)`), the menu appends a row with the two texts of the action entry, its level (`specialAttackLevelGet`) and the command `15 + i`. The row is enabled when `roboModeIsActive(actor, i + 1)`, so only the special of the running Anima level can be chosen. The cursor starts on that row (`activeMode - 1`). The pad function `battleQueueRestartPadStep` queues the row value on circle, refuses an empty value with sound 3 and returns on cross.

### The item menu and the item target

`battleItemMenuOpen` selects camera 16 `ITEM_SELECT` and lists the ready slots 1 to 0x40 that hold at least one item (`itemReadyCountGet`). Each row has the item's two texts, the count and the slot number. The cursor starts on the item chosen last time (`unitGetCommandIndex`). The HUD shows the list, the ring cursor and the texts and hides the panels and the reticles.

`battleActionKindPadStep` moves the cursor with up, down, left, right and the page bits, and returns to the top menu on cross. The row under the cursor is stored as `currentActionKind` and remembered for the next turn. Circle on an empty row plays sound 3. Circle on an item plays sound 2, takes the stored target of the item (`unitGetCommandTarget`, see [E.S. battles](es-battle.md)) as `currentActiveIndex`, hides the list and opens menu 6.

`entryPublishCurrent` opens the target menu. It selects camera 18 `ITEM_ANALYZE_SELECT` for item 26 and camera 17 `ITEM_TARGET_SELECT` for any other item, hides the panels for an item with the party flag, publishes the panels, sets the stat value of the HUD for the item and target (`battleUnitSetStatValue`), highlights the target in the lane and shows the reticles.

`battleActionTargetPadStep` moves the target. The range comes from `gEntryKindTable`, four rows of (first slot, end slot, owner mode), chosen by the side of the user and by bit 1 of the item's flags:

| User | Item flag 1 | Range | Owner mode |
| --- | --- | --- | --- |
| Party | Set | Slots 0 to 3 | 2 |
| Party | Clear | Slots 4 to 12 | 1 |
| Enemy | Set | Slots 4 to 12 | 1 |
| Enemy | Clear | Slots 0 to 3 | 2 |

An item for a whole side (flag 8) sets the owner mode of every living unit of the range, so all of them are marked. An item for one unit moves the target with left and right inside the side chosen by flag 2 (`battleActorSideSlotRange`), refreshes the panels when the target changed and marks the target with owner mode 0 (other side) or 2 (own side). Cross goes back to the item menu with sound 8. Circle plays sound 2, queues command 18 alone, stores the item and the target with `queueSetPair`, plays sound 5 and closes the menus.

### The strategy menu

The strategy menu sets how the two other party E.S. act when the player does not control them. `battleStrategyMenuBuild` selects camera 15, checks the Anima level, and finds the two E.S. with `roboBattleFirstTwoFind` (the first two party E.S. that are not the active leader, in `src/ov02/robo_kaogura.c`). It builds `gEntryStateTable` (0x48 bytes) for the HUD's settings panel:

| Word | Contents |
| --- | --- |
| 0, 1 | The names (`messageParam`) of the first and the second E.S. |
| 2 to 5 | Labels of the four strategies: strings 0x2B, 0x2C, 0x2D, 0x2E |
| 6 to 9 | Their help texts: strings 0x2F, 0x30, 0x31, 0x32 |
| 10 to 13 | The strategy values 0, 1, 2, 3 |
| 14, 15 | The current row of each E.S. (its `unk_8E` found among the values) |
| 16, 17 | The rows chosen in the panel |

`mainSelectEntry` hands the table to the HUD and `packSetModeAndArm(7)` opens layout 10. The pad function `battleStrategyPadStep` moves with the four directions. Circle writes the chosen values into `unk_8E` of both E.S. (debug line `作戦設定 %d:%d %d%d`, "strategy setting"), plays the strategy lines of the two pilots (`roboStrategyLinesPlay`, see [Face pictures and voices](#face-pictures-and-voices)) and returns to the top menu. Cross returns without a change.

The value 3 is manual control. `roboActorIsManual` treats an E.S. with `unk_8E` equal to 3 like the leader, so its turns open the menus. The values 0 to 2 are automatic strategies, each a row of `gRoboThinkWeightRows` (see [Thinking](#thinking)). The names of the strategies come from the string table.

### Target selection by direction

`battleTargetPickByDirection(direction, start, first, end, fallback)` moves a target cursor among the slots `first` to `end - 1`.

1. Direction 0 returns the fallback.
2. The directions 5 and 6 step forward or back through the range with wrap-around and return the next slot that holds a unit.
3. The directions 1 to 4 project the current unit and every other unit of the range to the screen (`xglRotTransPersScreen`). Direction 1 measures upward, 2 downward, 3 leftward and 4 rightward distance. Units at the same screen coordinate are skipped. At most 10 other units fit (assert `nNum <= (int)NUM_OF(aInfo)`). The candidates are sorted by the distance (`qsort` with `entryCompareKey`), and the first one with a distance of 0 or more is taken, else the first one. A single candidate is taken at once.

The menus only use the directions 3 and 4, so the cursor moves to the nearest unit on screen to the left or to the right.

### Panels and other HUD output

The menus also keep the HUD up to date:

| Function | What it sends |
| --- | --- |
| `publishEntryRecords` | For each party slot 0 to 3 with a unit, a 0x40-byte `UnitSnapshot` as panel record `row + 1` (`sceneSlotRecordApply`), then the enemy counter (flag 0x8) with the number of enemies left (`roboRemainingEnemiesGet`) |
| `publishEntryRecord(slot)` | The snapshot of one unit as record 5, the target panel |
| `battleUnitSnapshotFill` | Fills the snapshot: name, HP, maximum HP, EN, maximum EN, Anima points and the cost of the highest level (both 0 without an Anima), the running level, the battle key, `active`, the stats word +0x24, the masks of both status rows and five resistances (the first one is shown as 2 while status 0x1000 of row 1 is set) |
| `battleEntryInfoFromOwner`, `battleEntryInfoFromActor` | The EN box (`esEnGaugeSetup`) |
| `battleActiveRecordsRebuild` | The turn order lane from the robo order list, at most 11 faces |
| `battleSourceMarkUnitSlots(slot)` | Highlights every face of the unit in the lane |
| `battleActorDamageNumberSubmit` | A damage or recovery number at the motion actor (`damageNumberSubmitPlain` or `damageNumberSubmitTeal`) in the style 0, 2 or 4, then the hit count and damage total of the attack (`hitReadoutSetTotal`) |
| `actorSetOwnerMode(actor, mode)` | The reticle mode of the unit (`esReticlePoint`). Mode 0 also sets the target panel to mode 3 when `roboParamSumMatching(0xB, 2)` holds, else 2 |
| `requestOwnerMode1`, `requestOwnerMode4` | A marker of mode 1 or 4 on the unit, once per attack (`ownerModeRequest`) |
| `battleMessageUpdateFlags` | While a message window is open, START, circle or cross advance its text (`battleMessageAdvance`). Holding L1 or L2 sets the party panels to their second display mode |

The `EntryActor` struct of this file is a second view of `BattleActor` with `owner` at +0xA0 and `entryId` at +0xE4 (`unitIndex`), and with `mode4Requested` and `mode1Requested` at +0x238 and +0x23C (`unk_230[2]` and `unk_230[3]`). Its fields at +0x600 and +0x604 lie beyond the 0x2F0 bytes of an actor and are really the count and kind words of a record table, which is how `setActorState` and `battleEntryStateFlush` use them.

## Thinking

An E.S. that the player does not control gets its commands from the battle script and from the built-in thinking of `src/ov02/robo_think.c` (`robo_think.euc.c` in its asserts). At the start of its turn, `roboActorStartEntry` sends the request `think` with mode 1. The script thread can queue commands itself with the native `addCmd` and close the queue with `terminateCmd`. It can also call the `bat` native `thinkG` (`batThinkG`), whose `unitThinkStart` in `src/ov02/battle_think.c` sees the E.S. flag (bit 0x1 of `gBattleRequest.threadFlags`) and calls `roboThinkForUnit` instead of the character battle's thinking. `roboThinkForUnit` (`src/ov02/robo_script.c`) finds the battle actor of the unit and runs `roboThinkActor`. When no actor has the unit, it prints `インスタンス取得に失敗しました` ("failed to get the instance") and returns nothing.

`roboThinkActor` rolls a number from 0 to 9 first, then follows one of two plans. Every step of both plans acts only while the queue is still empty, so the first step that queues something decides the turn. At the end the queue must hold a command, or the assert `!RoboCmdIsEmpty(pRobo)` fires with `BIC:%s 何も出来ないのはおかしいぞ` ("being unable to do anything is strange").

```mermaid
flowchart TD
    T["roboThinkActor<br/>roll = rand % 10"] --> E{"enemy?"}
    E -- yes --> TD["think data of the battle key<br/>(battleEnemyFlagsGet)"]
    TD --> CL["target mode from class A or B<br/>by the roll"]
    CL --> AN1["Anima or special<br/>chance 50"]
    AN1 --> W1["weapon commands<br/>mode 0 or 1"]
    E -- no --> ROW["strategy row<br/>gRoboThinkWeightRows[unk_8E]"]
    ROW --> TM["target mode by the roll"]
    TM --> TEAM["team in danger?<br/>items 23 / 24"]
    TEAM --> ONE["most endangered ally?<br/>items 21..24 or Charge"]
    ONE --> ST["ally with a status?<br/>item 25 or Charge"]
    ST --> AN2["Anima or special<br/>chance by level gap"]
    AN2 --> W2["attack roll by<br/>gRoboAttackPercentTable"]
    W1 --> END["queue must not be empty"]
    W2 --> END
```

### Enemies

An enemy reads one short word of think data for its battle key (`battleEnemyFlagsGet`, asserting `pThinkData` with `pThinkData取得に失敗`, "failed to get pThinkData"). The low four bits equal to 1 select the weapon mode 1, any other value mode 0. The bits 0xF0 select the target table:

| Roll | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `gRoboStateClassA` (bits 0xF0 clear) | HPMAX | HPMAX | HPMAX | HPMAX | HPMAX | HPMAX | HPMAX | RANDOM | RANDOM | RANDOM |
| `gRoboStateClassB` (bits 0xF0 set) | HPMAX | HPMAX | RANDOM | RANDOM | RANDOM | HPMIN | HPMIN | RANDOM | RANDOM | RANDOM |

The enemy then may start or use its Anima with a chance of 50 percent (`roboThinkAnimaOrSpecial`, below) and fills the queue with weapon commands (`roboQueueWeaponCommands`).

`roboQueueWeaponCommands(actor, mode)` repeats a round until no weapon is affordable. A round lists the affordable commands among the first three weapon commands (6, 7 and 8). It walks the list and rolls `rand % 100` against a weight for each place: 50 for the first, 40 for the second, 30 for the third, and 100 for the last place of the list. The first roll under its weight picks the place. Mode 0 takes the command at that place counted from the start of the list, mode 1 counted from the end. Each pick is logged with `cmd:%d %s cost:%d/%d rnd:%d` and pushed. Because the cost check includes the queued commands, the enemy attacks as often as its EN allows. `roboQueueRandomWeapon` is a simpler variant with equal chances that nothing in these files calls.

### Allies

An ally on an automatic strategy uses the row `gRoboThinkWeightRows[unk_8E]` of its strategy. A row has three control words and a `RoboThinkTable`: eight floats that form four (x, y) keys of a danger curve, and ten target modes. The struct splits the ten modes into `targetModes[5]` and `targetModesTail[5]`, but the roll indexes `targetModes[roll]` with rolls up to 9, so the ten words are one table.

| Strategy | Words 0, 1, 2 | Danger curve (HP lost % to danger %) | Target modes for the rolls 0 to 9 |
| --- | --- | --- | --- |
| 0 | 1, 1, 20 | (0, 0) (30, 20) (60, 60) (100, 100) | LEADER x5, HPMIN, HPMIN, LAST, RANDOM, RANDOM |
| 1 | 1, 0, 0 | (0, 0) (30, 0) (60, 40) (100, 80) | LEADER x8, RANDOM, RANDOM |
| 2 | 0, 1, 60 | (0, 0) (30, 30) (60, 75) (100, 100) | LEADER x4, LAST, LAST, LAST, RANDOM, RANDOM, RANDOM |
| 3 | 1, 1, 0 | (0, 0) (30, 20) (60, 75) (100, 100) | RANDOM x10 |

Word 1 allows a Charge when the ally itself is the most endangered and has no healing item. Word 2 is the chance in percent of curing a status. Word 0 is read by no code in these files. Strategy 3 is manual control, whose turns normally open the menus, so its row only matters when the thinking runs for a manual E.S. anyway.

The plan of an ally runs these steps in order:

1. Pick the target with the target mode of the roll.
2. `roboThinkPartyHeal` checks the whole party. For every party E.S. it reads the danger value of the curve at its lost HP (`roboUnitDangerPercent`, `scalarKeysInterpolate` at `100 - hp * 100 / maxHp`). When at least two of them have a danger of 31 or more, it rolls against their average danger (debug line `全体 危険度:%d％ HP:%d％`, "overall danger"). On a hit it uses the first item it owns of `{23, 24}` when the average HP percent is at least 45 to 54 (45 plus a roll of 0 to 9), else of `{24, 23}`. The item targets the ally itself.
3. `roboThinkHealMostEndangered` finds the party E.S. with the highest danger (at least 16) and logs `%s 危険度:%d％ HP:%d/%d(%d％)`. On a roll under that danger it uses the first owned item of `{21, 22, 23, 24}` on that E.S. when its HP percent is at least 45 to 54, else of `{22, 24, 21, 23}`. When nothing was queued, the endangered E.S. is the ally itself and word 1 is set, it queues Charge.
4. `roboThinkCureStatus` finds the first party E.S. that has one of the statuses 8, 16, 32, 64, 128 or 256 of status row 0. On a roll under word 2 it uses item 25 on it. When that E.S. is the ally itself and the ally has the skill bonus 13/4, it queues Charge instead, which with that bonus clears its statuses (see [The command ids](#the-command-ids)).
5. `roboThinkAnimaOrSpecial` decides the Anima with the chance of `roboLevelDeltaChance`: 0 when the target's experience level is below the ally's (debug line `アニマを使うまでもない`, "no need to use the Anima"), 20 for a gap of 0 to 4 levels, 30 for 5 to 9 and 40 for 10 or more.
6. `roboQueueAttackRoll` fills the queue with weapon attacks.

An item is used through `roboUnitApplyFirstOwned`. It walks its list and takes the first item that the unit may use (`unitItemUsable`) and that is in stock (`battleItemCountGet`). The item and the target slot go to `queueSetPair` and the queue restarts with command 18. The item data holds the meaning of the item numbers 21 to 25. Their use here suggests healing items for one E.S. (21, 22), for the party (23, 24) and a status cure (25).

```mermaid
flowchart LR
    HP["hp * 100 / maxHp"] --> LOST["100 - percent<br/>HP lost"]
    LOST --> CURVE["scalarKeysInterpolate<br/>four keys of the strategy"]
    CURVE --> D["danger %"]
    D --> R{"rand % 100 < danger?"}
    R -- yes --> I["healing item<br/>order by HP >= 45..54"]
    R -- no --> N["next step"]
```

### Anima decisions

`roboThinkAnimaOrSpecial(actor, chance)` decides the Anima for both sides. It acts only on an empty queue and only for an E.S. that has an Anima (`modeNumber` not 0).

1. When no Anima runs and the highest level can start (`roboParamCanStartMode(actor, modeNumber)`), a roll under the chance restarts the queue with the command `modeNumber + 11` (12 to 14), the highest Anima level.
2. When an Anima runs and its special is ready (`roboModeIsActive(actor, activeMode)`), the queue restarts with the command `activeMode + 14` (15 to 17), the special of the running level. No roll is made, so a thinking E.S. always uses its special when it can.

### The attack roll

`roboQueueAttackRoll` fills the queue of an ally. It reads one of four rows of `gRoboAttackPercentTable`, chosen by the strategy and the weapons: the row index is 2 for strategy 1 and 0 otherwise, plus 1 when weapon command 7 has no technique (assert `nFlag < NUM_OF(s_aAttackPer)`).

| Row | Strategy | Command 7 | Thresholds | Command 6 | Command 7 | Command 8 |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | 0, 2, 3 | Present | 50, 80, 100 | 50 % | 30 % | 20 % |
| 1 | 0, 2, 3 | Missing | 80, 100, 0 | 80 % | 20 % | |
| 2 | 1 | Present | 60, 95, 100 | 60 % | 35 % | 5 % |
| 3 | 1 | Missing | 85, 100, 0 | 85 % | 15 % | |

Each round rolls `rand % 100` and takes the first command whose threshold is above the roll. An affordable pick is pushed and the round repeats. An unaffordable pick falls back to a random affordable command of the three, and the loop ends when none is affordable. With command 7 missing, its 20 or 15 percent always fall back to a random pick, which makes the remaining weapons share them.

### Target modes

`roboSelectTargetByMode(actor, mode)` sets the actor's target `unitIndex`. The names are the debug lines `==== thinkTarget:... ====`.

| Mode | Name | Choice |
| --- | --- | --- |
| 0 | HPMAX | The opponent with the most HP (`roboPickTargetByRank` with the list sorted by `roboPairStatDelta`) |
| 1 | HPMIN | The opponent with the least HP |
| 2 | RANDOM | A random opponent (`roboPickRandomTarget`) |
| 3 | LEADER | The target of the first active unit of the own side, the leader (`roboPickActiveTarget`) |
| 4 | LAST | Keep the current target |

The lists come from `roboCollectSideTargets`, which collects the slots of the own side (`roboCollectOwnSide`) or the other side (`roboCollectOtherSide`) that hold a unit, up to 13. These two functions start no command. An empty list asserts `0 < nCount`. A target that stays -1 asserts `pRobo->nTarget != -1` with `多分、勝敗がついてるのに思考を実行しようとしました` ("probably tried to think although the battle is already decided").

### Debug output

`roboDebugLog(file, line, format, ...)` formats its message and prints it between the ANSI escapes `ESC[1;37m ESC[42m` and `ESC[40m ESC[m`, white on green, without the source position. The thinking logs every decision with it.

`gRoboStateNames` in the same file lists nine names (`DISABLE`, `START`, `DEADSEQ_WAIT`, `NEEDLE_WAIT`, `WINNER`, `RESERVER_CREATE`, `RESERVER_LOAD`, `TURNSTART`, `DUMMY`) and a terminating 0. No code reads the table. `roboNoOp` is an empty function, called only by the native `dispTecList`.

## Battle scripts

An E.S. battle runs a script image like a normal battle, and the code talks to it through named threads. The image is in native buffer 1 (`roboScriptLoadImage` returns `sbNativeBufferGet(1)`). [Script VM: The E.S. battle](../scripting/sb-vm.md#the-es-battle) describes how it is linked, started, run and released.

| Function | What it does |
| --- | --- |
| `roboScriptStart` | Links the imports of the image (assert `bSuccess` on failure), starts it and runs its threads once |
| `roboScriptRunThreads` | Runs the threads, once per frame from the flow step |
| `roboScriptReleaseThreads` | Releases the threads of the image at the end of the battle |
| `roboScriptEnqueueRequest(name, mode, actor, extraByte, extraWord)` | Sends a request to the thread named `name` (`sbThreadEnqueueByName`) |
| `roboScriptWeaponCommandFlags(slot, index, hasTech, affordable)` | The technique and cost flags of weapon command `6 + index` of a unit, for script queries. A missing unit prints `uno:%d インスタンス取得に失敗しました` |

A request is four words. Word 0 is the mode, word 2 the table row of the actor (0 without one). In mode 2 the extra byte is packed above the row in word 2 and the extra word goes to word 3. Word 1 is not set.

| Mode | Thread | Sent by | Extra data |
| --- | --- | --- | --- |
| 1 | `think` | `roboActorStartEntry`: an automatic E.S. must decide its commands | |
| 2 | `think` | `roboAttackSeqDamageHit`: the E.S. was hit | Byte: the attacker's table row. Word: the technique |
| 3 | `mainLoop` | `roboBattleStartup`: the battle starts (`gRoboBattleMainLoopName`) | |
| 4 | `think` | `roboBattleTurnBegin`: a turn starts | |
| 5 | `think` | The death sequence (`src/ov02/robo_deadseq.c`) | |

```mermaid
sequenceDiagram
    participant B as robo_battle.c
    participant M as robo_menu.c
    participant AS as attack sequence
    participant D as robo_deadseq.c
    participant S as script threads
    B->>S: mainLoop, mode 3 (battle start)
    B->>S: think, mode 4 (turn start)
    M->>S: think, mode 1 (automatic unit decides)
    S-->>M: addCmd, terminateCmd, thinkG
    AS->>S: think, mode 2 (unit hit, attacker, technique)
    D->>S: think, mode 5 (death)
```

### The robo natives

The scripts reach the E.S. battle through the 31 natives of the owner `robo`. The table `gRoboNativeMethods` (32 entries with the terminating one) is in `src/ov02/robo_think.c` and is registered by `sbRegisterNativeOwner` under the name `"robo"`. The place set-up of the field calls that function by its address (`gameSetupSceneNatives` in `src/main/gameScene.c`, right after the registration of the `bat` owner), so every place script has the `robo` natives. The battle test entry `battleBenchInit` in `src/ov02/test.c` calls it as well. The functions are in `src/ov02/robo_script.c` and `src/ov02/robo_unit_natives.c`, plus `roboScriptNativeDamageKind` in `src/ov02/robo_think.c`. [Script natives: The robo module](../scripting/natives.md#the-robo-module) lists them one by one. Grouped by purpose they are:

| Purpose | Natives |
| --- | --- |
| Commands | `addCmd` (push a command id), `terminateCmd` (mark the queue for execution), `dispTecList` (empty) |
| Targets | `setTarget` (by unit), `setTargetBIC` (by battle key), `search` (pick by a mode), `searchBIC` (find by battle key), `getInstance` (battle slot of a unit), `checkLeader` (first living active party E.S.) |
| Anima | `checkAnima` (`roboParamCanStartMode`), `checkSpecial` (`roboModeIsActive`), `addAnimaPoint` (add -300 to 300 points while no Anima runs) |
| Unit state | `flagOn` (OR into `actorFlags`), `isManual` (`roboActorIsManual`), `setAlpha` (`ratio` and `ratioShadow` from a percent), `specialFlag` (current unit of the turn order), `damageKind` (kind of the current attack) |
| Events | `eventStart`, `eventEnd` (wait for the movie script), `mapRotXY` (stage rotation in hundredths of a degree) |
| Face cut-ins | `kaoOpen` (picture, line, flags), `kaoOpen2` (picture and a keyed caption), `kaoWait` (until all cut-ins are done) |
| Messages | `msgOpen`, `msgWait`, `msgClose`, `dispSkillName` (the name banner) |
| Tutorial | `menuCtrl` (`battleMenuCommandRun`), `tutorial` (saved thread slot), `showCursor`, `hideCursor` |

Several native names differ from the C functions behind them: `isManual` calls `roboScriptNativeIsManual`, `specialFlag` calls `roboScriptNativeSpecialFlag` and `damageKind` calls `roboScriptNativeDamageKind`.

`damageKind` returns `roboAttackSeqKindGet` (`src/ov02/battle_camera_shot.c`), the kind of the current attack:

| Result | Attack |
| --- | --- |
| 0 | A weapon attack without a combination, or a special attack of a weapon technique (kind 0) |
| 1 | Another special attack |
| 2 | A weapon attack with a combination of one round |
| 3 | A weapon attack with a combination of two rounds |
| -1 | An item, or no attack |

The native `search` picks one living unit of the party slots 0 to 3, or of the enemy slots 4 to 12 when argument 1 is 1. The comparators sort in ascending order, so "first" is the lowest value.

| Mode | Result |
| --- | --- |
| 0 | A random unit |
| 1, 2 | Lowest and highest HP (`roboActorCompareHp` compares `hp`) |
| 3, 4 | Lowest and highest running Anima level |
| 5, 6 | Lowest and highest `rollBias` |
| 7 | The unit with the highest `rollBias` that does not have status 256 of row 0, or a random one |
| 8, 9 | Lowest and highest hit rate |
| 10 | The second highest hit rate, or the only unit |
| 11, 12 | Lowest and highest physical attack |
| 13 | The second highest physical attack, or the only unit |
| 14 to 17 | The unit with the highest HP that does not have status 16, 32, 256 or 128 of row 0, or a random one |

A failed search prints `検索に失敗 group:%d type:%d` ("search failed") and returns -1. The comparator `roboActorCompareHp` sorts by hit points.

The tutorial natives work with the menus. `menuCtrl` opens the menus as described in [The handler table](#the-handler-table). `showCursor` sets the origin of the message window cursor to (x, y) (`pointerRingSetOrigin`) and selects cursor 1, and `hideCursor` selects cursor 0. `tutorial` returns the current thread slot while the slot is saved (`BATTLE_REQUEST_SLOT_SAVED`), else -1. `mapRotXY` converts its two arguments from hundredths of a degree to radians (divide by 100, then by 180, times pi) and sets the rotation of the battle state block (`roboMapSetAngles`).

## Face pictures and voices

During an E.S. battle the pilots appear in face cut-ins: a picture slides in, the pilot speaks a line and a caption shows the words. The cut-ins themselves are played by `src/ov02/kaogura.c` (see [Battle engine: Face cut-ins](battle-engine.md#face-cut-ins)), which loads the picture `bat\bat_face\<name>.jpg`, plays the voice `bat_voice\<name>` and shows the caption `mov/<lang>/bat/<name>.txt`. `src/ov02/robo_kaogura.c` (`robo_kaogura.euc.c`) holds the tables of the E.S. battle that name those pictures and lines.

### The picture table

`gRoboKaoguraEntryTable` has 22 entries of a name and a float. The float is passed to `faceCutInJpegLoad`, which stores it in `unk_84` of the cut-in record (`faceCutInStart` first writes 80 there and then calls `faceCutInJpegLoad` with the float of the table). Nothing in the game reads `unk_84` back, so the float has no effect. `roboNameEntryGet(i)` returns entries 1 to 21.

| Index | Name | Float | Index | Name | Float |
| --- | --- | --- | --- | --- | --- |
| 0 | `dummy` | 84 | 11 | `dinah_b` | 81 |
| 1 | `asher` | 80 | 12 | `dinah_b_dead` | 84 |
| 2 | `asher_dead` | 80 | 13 | `dinah_f` | 81 |
| 3 | `reuben` | 84 | 14 | `dinah_f_dead` | 84 |
| 4 | `reuben_dead` | 84 | 15 | `eve00` | 80 |
| 5 | `zebulun` | 80 | 16 | `eve01` | 80 |
| 6 | `zebulun_dead` | 80 | 17 | `eve02` | 80 |
| 7 | `dinah` | 81 | 18 | `eve03` | 80 |
| 8 | `dinah_dead` | 84 | 19 | `eve04` | 80 |
| 9 | `dinah_r` | 81 | 20 | `eve05` | 80 |
| 10 | `dinah_r_dead` | 84 | 21 | `eve06` | 80 |

Each party E.S. has a normal picture and a `_dead` picture for its defeat. Dinah has four pairs. The `eve` pictures are not named by any table of these files, so only scripts use them (through `kaoOpen`).

### The line table

`gRoboKaoguraNamePtrTable` has 36 entries, the names of voice and caption files. `roboNameListGet(i)` returns entries 1 to 34.

| Index | Lines |
| --- | --- |
| 0 | `dummy` |
| 1 to 5 | `asher_cmb1`, `asher_cmb2`, `asher_dead1`, `asher_dead2`, `asher_ope` |
| 6 to 10 | `reuben_cmb1` ... `reuben_ope` |
| 11 to 15 | `zebulun_cmb1` ... `zebulun_ope` |
| 16 to 20 | `dinah1_cmb1` ... `dinah1_ope` |
| 21 to 25 | `dinah2_cmb1` ... `dinah2_ope` |
| 26 to 31 | `ope2_din1_ash`, `ope2_zeb_ash`, `ope2_reu_ash`, `ope2_zeb_din1`, `ope2_reu_din1`, `ope2_reu_zeb` |
| 32 to 34 | `ope2_din2_ash`, `ope2_din2_zeb`, `ope2_din2_reu` |
| 35 | 0, the end of the table |

The suffixes match the callers. `cmb1` and `cmb2` are the two combination lines, `dead1` and `dead2` the two defeat lines, `ope` the line of a strategy change for one E.S., and `ope2_<a>_<b>` a strategy change for two. Dinah has two sets, `dinah1` and `dinah2`.

### Which line plays

The battle key of a party E.S. selects its row in `gRoboKaoguraIndexMap` and its four slots in `gRoboScriptSlotTable` (row `(battleKey - 13) * 4 + slot`):

| Battle key | E.S. | Pair index | Picture | `ope` line | Slot 0 (cmb1) | Slot 1 (cmb2) | Slot 2 (dead1) | Slot 3 (dead2) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 13 | Asher | 0 | 1 | 5 | 1, 1 | 1, 2 | 2, 3 | 2, 4 |
| 14 | Zebulun | 2 | 5 | 15 | 5, 11 | 5, 12 | 6, 13 | 6, 14 |
| 15 | Dinah | 1 | 7 | 20 | 7, 16 | 7, 17 | 8, 18 | 8, 19 |
| 16 | Reuben | 3 | 3 | 10 | 3, 6 | 3, 7 | 4, 8 | 4, 9 |

A slot is a pair of a picture index and a line index. `roboFaceCutInStart(actor, slot)` plays it on cut-in record 0 with the flags 2. The combination plays slot 0 or 1 at random for the joining partner. The defeat of a party E.S. plays slot 2 or 3 at random (`roboDeadseqUpdatePlayer` in `src/ov02/robo_deadseq.c`, with camera 23 `PC_DEAD`).

The strategy menu plays `roboStrategyLinesPlay(first, second)` for the two E.S. it changed. With one E.S. it plays that E.S.'s picture and `ope` line on record 0. With two it plays both pictures (record 0 with flags 2, record 1 with flags 1, so the two faces take both sides) and the shared caption `gRoboKaoguraPairCodes[a][b]` of the two pair indices:

|  | Asher | Dinah | Zebulun | Reuben |
| --- | --- | --- | --- | --- |
| Asher | | 26 | 27 | 28 |
| Dinah | 26 | | 29 | 30 |
| Zebulun | 27 | 29 | | 31 |
| Reuben | 28 | 30 | 31 | |

```mermaid
flowchart TD
    C["combination round"] -->|"slot rand & 1"| SS["roboFaceCutInStart"]
    DE["defeat of a party E.S."] -->|"slot 2 + rand & 1"| SS
    SS --> T["gRoboScriptSlotTable<br/>(key - 13) * 4 + slot"]
    ST["strategy change"] --> PS["roboStrategyLinesPlay"]
    PS --> IM["gRoboKaoguraIndexMap<br/>picture, ope line, pair index"]
    PS --> PC["gRoboKaoguraPairCodes"]
    T --> A2["roboFacePictureGet<br/>picture by progress"]
    T --> A3["roboVoiceLineGet<br/>line by progress"]
    IM --> A2
    IM --> A3
    PC --> A3
    A2 --> K["faceCutInStart<br/>kaogura.c"]
    A3 --> K
```

### Variants by story progress

Every picture and line index passes through two resolvers before it is used. Both read `storyProgressTierGet`, a tier of the story progress from 0 to 3.

`roboFacePictureGet` resolves a picture with `roboFacePictureIndexResolve` (assert `(0 <= nMode) && (nMode < 4)`). Only Dinah's pictures change:

| Picture | Tier 0 | Tier 1 | Tier 2 | Tier 3 |
| --- | --- | --- | --- | --- |
| 7 `dinah` | 7 `dinah` | 9 `dinah_r` | 11 `dinah_b` | 9 `dinah_r` |
| 8 `dinah_dead` | 8 | 10 `dinah_r_dead` | 12 `dinah_b_dead` | 10 `dinah_r_dead` |

`roboVoiceLineGet` resolves a line with `roboVoiceLineIndexResolve`, which uses the tier divided by 2 (assert `(0 <= nMode) && (nMode < 2)`). In the tiers 2 and 3 the lines 16 to 20 (`dinah1_*`) become 21 to 25 (`dinah2_*`), and the pair lines 26, 29 and 30 with `din1` become 32, 33 and 34 with `din2`. Dinah therefore has a different voice in the later part of the story. The pictures `dinah_f` and `dinah_f_dead` are not reached through these tables.

The natives `kaoOpen` and `kaoOpen2` use the same resolvers, so a script names the base picture and line and gets the variant of the current progress.

`roboBattleFirstTwoFind` (used by the strategy menu) and `roboScriptBufferClear` (clears 0x44 bytes) are also in this file.

## Limits and constants

| Constant | Value | Where |
| --- | --- | --- |
| Battle units | 13 (4 party slots, 9 enemy slots) | `ROBO_BATTLE_UNIT_COUNT` |
| Commands in a queue | 20 | `BattleActor.commands` |
| Command ids | 24 (`RCMD_NUM`) | `ENTRY_TEMPLATE_COUNT` |
| Weapon commands | 6 to 11, three of them for a party E.S. | `ROBO_COMMAND_WEAPON_FIRST`, `ROBO_COMMAND_WEAPON_COUNT` |
| Normal techniques per key | 7 | `ROBO_NORMAL_TECH_COUNT` |
| Attack sequence states | 7 | `ROBO_ATTACK_SEQ_STATE_COUNT` |
| Attackers in a combination | 3 | `roboCommandSubmit` |
| Hit counter | 999 | `roboAttackSeqApplyHit` |
| Near distance | 30 | `ROBO_NEAR_DISTANCE` |
| Approach distance | 80 | `ROBO_ATTACK_MOVE_DISTANCE` |
| Ground and air heights | 4 and 10 | `ROBO_GROUND_HEIGHT`, `ROBO_ABOVE_HEIGHT` |
| Height of a kind 4 attack | 30 | `roboAttackSeqPlaceActors` |
| Combination flank | 40 units at pi/3 | `gRoboAttackSeqOffsetVector` |
| Combination rates | Hit 99, evade 0 | `roboAttackSeqUpdateCombination` |
| Delay after a strike | 10 frames | `startDelayFrames` |
| Analysis input delay | 0x14 frames | `ROBO_IDLE_INPUT_FRAMES` |
| Gauge maximum | 100 | `ROBO_DELAY_MAX` |
| Menu rows per table | 64 | `BATTLE_TEXT_RECORD_COUNT` |
| Faces in the turn lane | 11 | `BATTLE_SOURCE_ACTIVE_MAX` |
| Ready item slots | 1 to 0x40 | `battleItemMenuOpen` |
| Anima point change by script | -300 to 300 | `roboScriptNativeAddPoints` |
| Robo natives | 31 | `gRoboNativeMethods` |
| Face pictures | 22 | `gRoboKaoguraEntryTable` |
| Voice lines | 35 and an end mark | `gRoboKaoguraNamePtrTable` |
