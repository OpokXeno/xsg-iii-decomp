/*
 * OV02 original TU 44: 0x00a8fb00..0x00a914d0 (36 functions)
 *
 * The action session engine. Despite the "mons" names it works on every unit: the primary command queue, the secondary step queue,
 * session start and end, hits and reactions (battle-engine.md "Action sessions").
 */
#include "common.h"
#include "main/sceneStateLayout.h"
#include "main/battle_shared.h"
#include "ov02/command_queue.h"
#include "ov02/unit_cmd.h"
#include "ov02/battle_data_records.h"
#include "ov02/actionSession.h"
#include "ov02/battle_turn_order.h"
#include "ov02/battle_sef.h"
#include "ov02/combat_session_place.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/boost_gauge.h"
#include "ov02/battle_advance.h"
#include "ov02/calc_hit.h"
#include "main/partyRoster.h"
#include "ov02/unit_tbl.h"
#include "ov02/robo.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_target.h"
#include "ov02/battle_think.h"
#include "ov02/unit_motion.h"
#include "ov02/unit_target_submit.h"
#include "ov02/battleMapRecord.h"
#include "ov02/scene_layout_text.h"
#include "ov02/battle_text.h"
#include "ov02/command_usable.h"
#include "ov02/battle_action_state.h"

/* Outcome code of a target that missed (CombatTarget.outcome, set by actionSessionSetMisses). */
#define SESSION_OUTCOME_MISS 0xC

extern ActionQueuedCommand actionCommandSlots[];
extern ActionStep actionStepCommandPool[];
static CommandQueue actionCommandQueueCursor;
static BattleCommand actionCommandQueueStorage[0x40];
static CommandQueue actionStepCommandQueueCursor;
static BattleCommand actionStepCommandQueueStorage[0x30];
void *memset(void *destination, int value, unsigned int count);
/* Clears the primary and secondary action queues (cursors, slots and storage) and initialises both cursors. */
void actionCommandQueuesInit(void) {
    memset(&actionCommandQueueCursor, 0, 0x20);
    memset(&actionCommandQueueStorage, 0, 0x500);
    memset(&actionCommandSlots, 0, 0x600);
    commandQueueInit(&actionCommandQueueCursor, &actionCommandQueueStorage, 0x40);
    memset(&actionStepCommandQueueCursor, 0, 0x20);
    memset(&actionStepCommandQueueStorage, 0, 0x3C0);
    memset(&actionStepCommandPool, 0, 0x540);
    commandQueueInit(&actionStepCommandQueueCursor, &actionStepCommandQueueStorage, 0x30);
}

/* Appends a command to the primary action queue and stores it in the slot at the queue's limit. */
void actionCommandPush(CommandQueue *cursor, ActionQueuedCommand *commandData) {
    commandQueuePush(cursor, 0);
    actionCommandSlots[cursor->limit] = *commandData;
}

/* Returns the primary queue slot at the cursor, or 0 when the queue has no next entry. */
ActionQueuedCommand *actionCommandSlotFor(CommandQueue *cursor) {
    ActionQueuedCommand *commandSlot;

    commandSlot = commandQueueNext(cursor);
    if (commandSlot != 0) {
        commandSlot = &actionCommandSlots[cursor->cursor];
    }
    return commandSlot;
}

/* Pops the next primary queue entry and returns its slot, or 0 when none is queued. */
ActionQueuedCommand *actionCommandPop(CommandQueue *cursor) {
    ActionQueuedCommand *commandSlot;

    commandSlot = commandQueueNext(cursor);
    if (commandSlot == 0) {
        return 0;
    }
    return &actionCommandSlots[cursor->cursor++];
}

/* Appends a step to the secondary action queue and stores it in the slot at the queue's limit. */
void actionStepCommandPush(CommandQueue *queue, ActionStep *secondaryStep) {
    commandQueuePush(queue, 0);
    actionStepCommandPool[queue->limit] = *secondaryStep;
}

/* Returns the secondary queue slot at the cursor, or 0 when the queue has no next entry. */
ActionStep *actionStepEntryFor(CommandQueue *cursor) {
    ActionStep *secondaryCommandSlot;

    secondaryCommandSlot = commandQueueNext(cursor);
    if (secondaryCommandSlot != 0) {
        secondaryCommandSlot = &actionStepCommandPool[cursor->cursor];
    }
    return secondaryCommandSlot;
}

/* Pops the next secondary step and returns its slot, or 0 when none is queued. */
ActionStep *actionStepCommandPop(CommandQueue *cursor) {
    if (commandQueueNext(cursor) == 0) {
        return 0;
    }
    return &actionStepCommandPool[cursor->cursor++];
}

void actionCommandQueueAdd(BattleUnit *battleUnit, BattleCommand *command) {
    ActionQueuedCommand queued;

    /* Stored as an int: a pointer store changes the order of the copy. */
    *(s32 *) &queued.unit = (s32) battleUnit;
    queued.command = *command;
    actionCommandPush(&actionCommandQueueCursor, &queued);
}

/* Returns 1 when the primary action queue has no next entry. */
s32 actionCommandQueueEmpty(void) {
    return actionCommandSlotFor(&actionCommandQueueCursor) == 0;
}

s32 battleCameraSuspend(s32);

/* Runs the next primary queued command by its kind. Kinds 3 to 5 queue their secondary steps before the session
 * starts; kind 3 first checks the stat and the record slot. Kinds 6, 9 and 7 queue secondary steps, kind 7 for
 * every live unit. Returns 0 when the queue was empty, 1 otherwise. */
s32 actionCommandQueueRun(void)
{
    ActionStepArgs actionArgs;
    BattleUnitCommand unitCommand;
    ActionSwapArgs swapArgs;
    BattleUnit *unitList[4];
    BattleUnit **unitTable;
    ActionQueuedCommand *queued;
    s32 unitCount;
    s32 i;
    BattleUnit *battleUnit;

    queued = actionCommandPop(&actionCommandQueueCursor);
    if (queued == 0) {
        return 0;
    }
    battleUnit = queued->unit;
    if (!(battleUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
        switch (queued->command.kind) {
        case 3:
        case 4:
        case 5:
            if (queued->command.kind == 3) {
                if (calcStatGet(queued->unit, 0, 0x400) != 0) {
                    sceneLayoutTextShow(stringTableGet(0x3F));
                    unitCommand.command = 0x14;
                    unitCommandQueuePush(queued->unit, &unitCommand);
                    break;
                }
                if (unitEtherUsable(queued->unit, queued->command.argument) == 0) {
                    sceneLayoutTextShow(stringTableGet(0x40));
                    unitCommand.command = 0x14;
                    unitCommandQueuePush(queued->unit, &unitCommand);
                    break;
                }
            }
            actionArgs.kind = queued->command.kind;
            actionArgs.id = queued->command.argument;
            actionArgs.unit = (s32) queued->unit;
            actionStepAddCommand(0xB, &actionArgs);
            actionStepAddCommand(0xA, 0);
            actionStepAddCommand(0xC, &actionArgs);
            actionStepAddCommand(0xD, 0);
            battleUnit = queued->unit;
            /* fall through */
        case 1:
        case 2:
            actionSessionStart(battleUnit, &queued->command);
            break;
        case 6:
            actionStepAddRequest(queued->unit, &queued->command);
            unitList[0] = queued->unit;
            actionStepAddCommand(2, unitList);
            swapArgs.entryId = queued->command.argument;
            swapArgs.slot = queued->unit->stats->tblSlot;
            swapArgs.x = queued->unit->stats->targetX;
            swapArgs.z = queued->unit->stats->targetZ;
            actionStepAddVector(8, &swapArgs);
            actionStepAddCommand(0xA, 0);
            actionStepAddVector(9, &swapArgs);
            actionStepAddCommand(0xD, 0);
            actionStepAddVector(0xE, &swapArgs);
            unitCommand.command = 0xA;
            actionStepAddRequest(queued->unit, (BattleCommand *) &unitCommand);
            actionStepAddVector(0xF, &swapArgs);
            actionLinkActorToTarget(swapArgs.entryId, queued->unit->stats->lookupKey);
            battleCameraSuspend(1);
            break;
        case 9:
            actionStepAddRequest(queued->unit, &queued->command);
            actionStepAddCommand(6, 0);
            actionStepAddCommand(5, 0);
            actionStepAddCommand(7, 0);
            actionStepAddCommand(4, 0);
            break;
        case 7:
            unitCount = unitTblGet(queued->unit->stats->lookupKey >= BATTLE_UNIT_COUNT, &unitTable);
            for (i = 0; i < unitCount; i++) {
                if (unitTable[i] != 0 && !(unitTable[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
                    actionStepAddRequest(unitTable[i], &queued->command);
                }
            }
            battleTextSceneEnd();
            sceneLayoutTextShow(stringTableGet(0xD));
            break;
        default:
            actionStepAddRequest(queued->unit, &queued->command);
            break;
        }
    }
    return 1;
}

/* Swaps the roster entries of an actor and its target when both ids resolve to a roster index. */
void actionLinkActorToTarget(s32 actorEntryId, s32 targetActorHandle) {
    s32 actorSlotIndex;
    s32 targetActorSlotIndex;

    actorSlotIndex = battleRosterEntryIdIndexGet(actorEntryId);
    targetActorSlotIndex = battleRosterEntryIdIndexGet(targetActorHandle);
    if ((actorSlotIndex != -1) && (targetActorSlotIndex != -1)) {
        battleRosterEntrySwap(actorSlotIndex, targetActorSlotIndex, 0);
    }
}

void filterCutInStart(void);

/* Clears the session send-command state, starts voice call 0x23 and sets the pending flag. */
void actionSessionBegin(void) {
    filterCutInStart();
    seVoiceStartDefaultCall(0x23);
    battleCameraSuspend(1);
}

s32 filterCutInCapturing(void);
s32 filterCutInIdle(void);

/* Ends the session when no slot is active and some slot is inactive: clears the pending flag and returns 1. */
s32 actionSessionTryEnd(void) {
    if ((filterCutInCapturing() == 0) && (filterCutInIdle() != 0)) {
        battleCameraSuspend(0);
        return 1;
    }
    return 0;
}

/* Starts a session for one queued command: records the attacker in the current session record, queues its
 * unit command for kinds 1 to 4, then sets the outcomes or the misses of the targets. */
void actionSessionStart(BattleUnit *battleUnit, BattleCommand *queuedCommand)
{
    BattleUnit *unitList[4];
    BattleUnitCommand unitCommand;
    CombatSession *session;
    Combatant *attacker;

    session = battleRecordBlockGet();
    unitList[0] = battleUnit;
    actionStepAddCommand(2, unitList);
    session->phase = 0;
    attacker = &session->attackers[session->count++];
    attacker->unit = battleUnit;
    attacker->commandKind = queuedCommand->kind;
    attacker->commandId = queuedCommand->argument;
    attacker->command = (CombatCommand *) queuedCommand->command;
/* Picks the targets of an attacker's step through combatSessionPickTargets. */
    if (actionSessionStep(attacker, (BattleUnit *) queuedCommand->target) == 0) {
        return;
    }
    switch (queuedCommand->kind) {
    case 1:
        if (!(attacker->command->flags & 0x20)) {
            unitCommand.command = 0x16;
            unitCommandQueuePush(battleUnit, &unitCommand);
        }
        break;
    case 2:
        unitCommand.command = 0x13;
        unitCommandQueuePush(battleUnit, &unitCommand);
        unitCamShotTargetSecondary(battleUnit);
        break;
    case 3:
        unitCommand.command = 0x14;
        unitCommand.code = queuedCommand->argument;
        unitCommandQueuePush(battleUnit, &unitCommand);
        unitCamShotTargetLatched(battleUnit);
        break;
    case 4:
        unitCommand.command = 0x15;
        unitCommand.code = queuedCommand->argument;
        unitCommand.arg.wait = queuedCommand->target;
        unitCommandQueuePush(battleUnit, &unitCommand);
        unitCamShotTargetLatchedSecond(battleUnit);
        break;
    }
    actionStepAddRequest(battleUnit, queuedCommand);
    if (combatSessionTargetEvades(session) != 0) {
        session->unk_42C = 1;
        actionSessionSetMisses();
    } else {
        actionSessionSetOutcomes();
    }
    actionStepAddCommand(3, 0);
    unitPayCommandCost(battleUnit, queuedCommand);
}

/* Applies the first attacker to every target of the current session record. */
void actionSessionSetOutcomes(void)
{
    CombatSession *session;
    Combatant *attacker;
    s32 i;

    i = 0;
    session = battleRecordBlockGet();
    attacker = session->attackers;
    for (; i < session->targetCount; i++) {
        battleUnitSetValueByKind(attacker, &session->targets[i]);
    }
}

/* Marks every target of the current session record as a miss (SESSION_OUTCOME_MISS) and clears its kind word. */
void actionSessionSetMisses(void) {
    CombatSession *session;
    CombatTarget *target;
    s32 missOutcome;
    s32 i;

    session = battleRecordBlockGet();
    i = 0;
    if (session->targetCount > 0) {
        missOutcome = SESSION_OUTCOME_MISS;
        target = session->targets;
        do {
            target->kindWord = 0;
            target->flags = (u8) target->flags;
            target->outcome = missOutcome;
            i++;
            target++;
        } while (i < session->targetCount);
    }
}

s32 actionSessionStep(Combatant *attacker, BattleUnit *target) {
    return combatSessionPickTargets(attacker, target);
}

void objectApplyLinkedValue(s32 handle, s32 value);

void objectApplyLinkedFlag(s32 handle, s32 flag);

/* Saves the motion position and facing of every attacker and target of the session record. A unit found in no record
 * gets its actor tree hidden (unitSetDrawFlagTree). */
void actionSessionSavePositions(void)
{
    BattleUnit **unitTable[1];
    CombatSession *session;
    DoublewordVector4 *savedPosition;
    s32 unitCount;
    s32 found;
    s32 i;
    s32 j;

    session = battleRecordBlockGet();
    objectApplyLinkedValue(-1, 0);
    objectApplyLinkedFlag(-1, 0);
    unitCount = unitTblGet(2, unitTable);
    for (i = 0; i < unitCount; i++) {
        if (unitTable[0][i] != 0) {
            found = 0;
            for (j = 0; j < session->count; j++) {
                if (unitTable[0][i] == session->attackers[j].unit) {
                    XenoActor *actor;

                    found = 1;
                    savedPosition = &session->attackers[j].position;
                    actor = unitTable[0][i]->motionActor;
                    savedPosition->words[0] = ((DoublewordVector4 *) &actor->position)->words[0];
                    savedPosition->words[1] = ((DoublewordVector4 *) &actor->position)->words[1];
                    session->attackers[j].facing = unitTable[0][i]->motionActor->rotation.y;
                    unitTable[0][i]->stats->lastDamage = 0;
                    break;
                }
            }
            for (j = 0; j < session->targetCount; j++) {
                session->targets[j].unit->motionActor->rsrc[6] = session->attackers[0].unit->motionActor->rsrc[4];
                if (unitTable[0][i] == session->targets[j].unit) {
                    XenoActor *actor;

                    found = 1;
                    savedPosition = &session->targets[j].position;
                    actor = unitTable[0][i]->motionActor;
                    savedPosition->words[0] = ((DoublewordVector4 *) &actor->position)->words[0];
                    savedPosition->words[1] = ((DoublewordVector4 *) &actor->position)->words[1];
                    session->targets[j].facing = unitTable[0][i]->motionActor->rotation.y;
                    break;
                }
            }
            if (found == 0) {
                unitSetDrawFlagTree(unitTable[0][i]);
            }
        }
    }
}

/* A target entry seen from a pointer that starts at the session: the loop steps that pointer, not one into targets. */
typedef struct SessionTargetSlot {
    u8 unk_000[0x1A0];
    CombatTarget target;           /* +0x1A0 */
} SessionTargetSlot;

void XenoActorSetSolverPasses(struct XenoActor *actor, s32 word);

void hudDamageMarkersSetVisible(s32 value);

void sefReleaseUnflaggedRecords(void);

/* Ends the session: writes the saved positions and facings back, resets the attackers' commands, applies the boost gain
 * to each target, snaps the units to their targets and releases the session records and sounds. */
void actionSessionEnd(void)
{
    BattleUnitCommand unitCommand;
    ScriptEvent scriptEvent;
    BattleUnitCommand targetCommand;
    BattleUnit **unitTable[1];
    CombatSession *session;
    Combatant *attacker;
    CommandQueue *queue;
    s32 *nextWord;
    s32 boostBefore;
    s32 unitCount;
    s32 i;
    s32 k;

    session = battleRecordBlockGet();
    for (i = 0; i < session->count; i++) {
        BattleUnit *battleUnit;
        XenoActor *actor;
        DoublewordVector4 *savedPosition;

        battleUnit = session->attackers[i].unit;
        savedPosition = &session->attackers[i].position;
        actor = battleUnit->motionActor;
        ((DoublewordVector4 *) &actor->position)->words[0] = savedPosition->words[0];
        ((DoublewordVector4 *) &actor->position)->words[1] = savedPosition->words[1];
        battleUnit->motionActor->rotation.y = session->attackers[i].facing;
        unitCommandQueueReset(battleUnit);
        unitCommand.command = 8;
        unitCommandQueuePush(battleUnit, &unitCommand);
        battleUnit->targetingFlags &= ~0x80;
        unitClearSlotCounters(battleUnit);
        actionDetachActor(battleUnit);
        soundSlotReleaseCurrent();
        XenoActorSetSolverPasses(battleUnit->motionActor, 0x14);
    }
    for (i = 0; i < session->targetCount; i++) {
        BattleUnit *battleUnit;
        XenoActor *actor;
        SessionTargetSlot *targetSlot;

        targetSlot = (SessionTargetSlot *) ((u8 *) session + i * sizeof(CombatTarget));
        battleUnit = targetSlot->target.unit;
        actor = battleUnit->motionActor;
        ((DoublewordVector4 *) &actor->position)->words[0] = targetSlot->target.position.words[0];
        ((DoublewordVector4 *) &actor->position)->words[1] = targetSlot->target.position.words[1];
        ((DoublewordVector4 *) &battleUnit->motionActor->rotation)->vector.y = targetSlot->target.facing;
        boostBefore = boostGaugeGet(session->attackers[0].unit)->stock;
        attacker = &session->attackers[0];
        calcBoostGain(attacker, &targetSlot->target);
        if (boostBefore < boostGaugeGet(attacker->unit)->stock) {
            seVoiceStartDefaultCall((boostGaugeGet(attacker->unit)->stock >= boostGaugeGet(attacker->unit)->maxStock) ? 0x22 : 0x21);
        }
        queue = &battleUnit->commandQueue;
        nextWord = commandQueueNext(queue);
        if (nextWord != 0 && *nextWord == 0xC) {
            queue->commandWaitFrames = 0;
            queue->commandSteps = 0;
            commandQueueAdvance(queue);
        }
        targetCommand.command = 8;
        unitCommandQueuePush(battleUnit, &targetCommand);
        XenoActorSetSolverPasses(battleUnit->motionActor, 0x14);
        battleUnit->targetingFlags &= ~0x300;
        unitClearSlotCounters(battleUnit);
        unitRestartAttackSefs(battleUnit);
        if ((targetSlot->target.kindWord & 0xFF) != 0) {
            scriptEvent.unit = battleUnit;
            scriptEvent.command = session->attackers[0].command;
            scriptEvent.attacker = session->attackers[0].unit;
            scriptEvent.commandId = session->attackers[0].commandId;
            unitScriptEventSend(2, &scriptEvent);
        }
    }
    unitCount = unitTblGet(2, unitTable);
    for (k = 0; k < unitCount; k++) {
        if (unitTable[0][k] != 0) {
            unitSnapActorToTarget(unitTable[0][k]);
            if ((unitTable[0][k]->targetingFlags & BATTLE_UNIT_HIDDEN) && !(unitTable[0][k]->targetingFlags & 0x4000)) {
                unitClearDrawFlagTree(unitTable[0][k]);
            }
        }
    }
    hudDamageMarkersSetVisible(0);
    labelSlotsReset();
    sefReleaseUnflaggedRecords();
    objectApplyLinkedValue(-1, 1);
    objectApplyLinkedFlag(-1, 1);
}

/* Turns every unit flagged BATTLE_UNIT_FACING_AWAY round to face front once the turn order is done: PI_F for a
 * lookup key below BATTLE_UNIT_COUNT, 0 otherwise. */
void battleUnitsFaceFront(void)
{
    BattleUnit **unitTable[1];
    s32 unitCount;
    s32 i;
    f32 angle;

    if (battleTurnOrderIsDone() != 0 && advanceBlockGet()->roundCount == 0) {
        unitCount = unitTblGet(2, unitTable);
        for (i = 0; i < unitCount; i++) {
            if (unitTable[0][i] != 0 && (unitTable[0][i]->targetingFlags & BATTLE_UNIT_FACING_AWAY) != 0) {
                if (unitTable[0][i]->stats->lookupKey < BATTLE_UNIT_COUNT) {
                    angle = PI_F;
                } else {
                    angle = 0.0f;
                }
                unitSetFacing(unitTable[0][i], angle);
                unitTable[0][i]->targetingFlags &= ~BATTLE_UNIT_FACING_AWAY;
            }
        }
    }
}

void damageNumberShow(struct XenoActor *actor, s32 value, s32 style);

void damageNumberShowLevel(struct XenoActor *actor, s32 value, s32 style, s32 level);

void comboTotalSet(s32 value, s32 hits, s32 negative);

/* Absolute value of a hit amount. */
static inline s32 hitAbs(s32 amount)
{
    if (amount < 0) {
        return -amount;
    }
    return amount;
}

/* Applies every target of the session to the attacker: the sef flags, the hit state and the block submit of the
 * target's kind (kinds 1 to 10, grouped as in the switch), tallying the session total and the hit count. */
void actionApplyHits(Combatant *attacker)
{
    CombatSession *session;
    CombatTarget *target;
    s32 style;
    s32 level;
    s32 negative;
    s32 targetKind;
    s32 i;

    session = battleRecordBlockGet();
    actionApplyActorFlags(attacker);
    for (i = 0; i < session->targetCount; i++) {
        target = &session->targets[i];
        actionApplySefFlags(attacker, target);
/* Returns 1 when the target's actor has sef flag bit 1. */
        if (actionActorHasSefFlagOne(attacker, target) == 0) {
            continue;
        }
        if ((target->kindWord & 0xFF) == 0) {
            if (target->unit->targetingFlags & 0x100) {
                continue;
            }
            target->unit->targetingFlags |= 0x100;
        }
        battleUnitSetValueByKindSecondary(attacker, target);
/* Returns 1 when the target's actor has sef flag 0x10000000. */
        if (actionActorSefFlagBit28(attacker, target) != 0) {
            calcHitStateStep(attacker, target);
        }
        actionQueueReaction(attacker, target);
        level = 1;
        damageMarkerAdd(target->unit->motionActor, combatHitStateGet(attacker, target));
        style = ((target->kindWord >> 8) & 1) << 1;
        if ((target->kindWord >> 8) & 0x10) {
            style |= 1;
        }
        if ((target->kindWord >> 8) & 2) {
            style |= 4;
        }
        switch (target->kindWord & 0xFF) {
        case 1:
        case 3:
        case 9:
            if (target->result >= 0) {
                damageNumberShow(target->unit->motionActor, target->result, style);
            } else {
                damageNumberShowLevel(target->unit->motionActor, -target->result, style, 1);
            }
            session->total += target->result;
            session->hits++;
            attacker->unit->stats->lastDamage = session->total;
            negative = 0;
            if (session->total < 0) {
                negative = 1;
            }
            comboTotalSet(hitAbs(session->total), session->hits, negative);
            hudDamageMarkersSetVisible(1);
            if (actionActorSefFlagBit28(attacker, target) != 0 && attacker->unit->stats->lookupKey < BATTLE_UNIT_COUNT &&
                target->unit->stats->hp == 0 && attacker->command->kind == 4) {
                labelSlotBind(target->unit->motionActor);
            }
            break;
        case 2:
        case 4:
        case 10:
            style &= ~1;
            if ((target->kindWord & 0xFF) == 10 && unitIsBroken(target->unit) != 0) {
                break;
            }
            targetKind = target->kindWord & 0xFF;
            if (targetKind == 4) {
                level = 2;
            } else if (targetKind == 10) {
                level = 3;
            }
            damageNumberShowLevel(target->unit->motionActor, hitAbs(target->result), style, level);
            if ((target->altResult >= 0) ? (target->altResult > 0) : (-target->altResult > 0)) {
                damageNumberShowLevel(target->unit->motionActor, hitAbs(target->altResult), style, 2);
            }
            hudDamageMarkersSetVisible(1);
            break;
        case 7:
        case 8:
            level = ((target->kindWord & 0xFF) == 8) ? 5 : 4;
            damageNumberShow(target->unit->motionActor, hitAbs(target->result), style);
            damageNumberShowLevel(attacker->unit->motionActor, target->altResult, 0, level);
            session->total += target->result;
            session->hits++;
            attacker->unit->stats->lastDamage = session->total;
            comboTotalSet(hitAbs(session->total), session->hits, 0);
            hudDamageMarkersSetVisible(1);
            break;
        case 5:
        case 6:
            hudDamageMarkersSetVisible(1);
            break;
        case 0:
            hudDamageMarkersSetVisible(1);
            break;
        }
    }
}

/* Returns the hit state of a target against an attacker: 4 when the target's kind word is 0, 1 when the attacker's
 * action kind is 4 and the target's stat mask bit is set, 0 otherwise. */
s32 combatHitStateGet(Combatant *attacker, CombatTarget *target) {
    CombatCommand *attackCommand;
    s32 mask;
    s32 hitState;

    hitState = 0;
    if ((u8) target->kindWord == 0) {
        hitState = 4;
    } else {
        attackCommand = attacker->command;
        if (attackCommand->handlerKind != 2 && attackCommand->actionKind == 4) {
            mask = attackCommand->statMask;
            if (mask != 0 && attackCommand->statRow == 0) {
                hitState = (target->unit->stats->unk_24 & mask) != 0;
            }
        }
    }
    return hitState;
}

/* Command kinds 0xB and 0xD carry a payload word; the other queued kinds do not. */
void actionQueueReaction(Combatant *attacker, CombatTarget *target) {
    BattleUnitCommand reaction;
    CommandQueue *queue;
    BattleUnitCommand *pending;

    if ((u32)(unitActorKeyNext(target->unit) - 0x1C) < 0xA) {
        return;
    }
    reaction.command = target->outcome;
    if (attacker != 0) {
        reaction.state = (s32) attacker->command;
        reaction.code = (s32) attacker->unit;
    } else {
        reaction.state = 0;
        reaction.code = 0;
    }
    switch (target->outcome) {
    case 0xB:
    case 0xD:
        reaction.faceTarget = (BattleUnit *) target->flags;
        break;
    case 0xC:
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
        break;
    }
    queue = &target->unit->commandQueue;
    pending = commandQueueNext(queue);
    if ((pending != 0) && ((pending->command == 0xB) || (pending->command == 0xD))
        && ((target->outcome == 0xB) || (target->outcome == 0xD))) {
        queue->commandWaitFrames = 0;
        queue->commandSteps = 0;
        commandQueueAdvance(queue);
    }
    target->unit->targetingFlags |= BATTLE_UNIT_COMMAND_ACTIVE;
    unitCommandQueuePush(target->unit, &reaction);
}

/* Applies the sef actor flags of the attacker's actor: plays the named sound (0x20), shows (0x80) or hides (0x100) it. */
void actionApplyActorFlags(Combatant *attacker) {
    extern int sefActorFlagsGet(int entryId);
    struct BattleMapRecord **activeSlots;
    s32 actorFlags;

    battleMapActiveGet(&activeSlots);
    actorFlags = sefActorFlagsGet((s32) attacker->unit->motionActor);
    if (actorFlags & 0x20) {
        unitSoundPlayNamed(attacker->unit, attacker->command);
    }
    if (actorFlags & 0x80) {
        battleMapShowActor(activeSlots[0]);
    }
    if (actorFlags & 0x100) {
        battleMapHideActor(activeSlots[0]);
    }
}

/* Applies the sef actor flags of a target: an alternate sound slot start (0x20000000), a single reaction per target
 * (BATTLE_SLOT_SINGLE_REACTION) and the reset flags (0x10 sets, 0x08 clears). */
void actionApplySefFlags(Combatant *attacker, CombatTarget *target) {
    extern s32 sefActorFlagsGet(s32);
    s32 actorFlags;

    actorFlags = sefActorFlagsGet((s32) target->unit->motionActor);
    if (actorFlags & 0x20000000) {
        soundSlotAlternateStart();
    }
    if (attacker->command->flags & BATTLE_SLOT_SINGLE_REACTION) {
        if (!(target->unit->targetingFlags & 0x200)) {
            actionQueueReaction(attacker, target);
            target->unit->targetingFlags |= 0x200;
        }
    }
    if (actorFlags & 0x10) {
        target->unit->motionActor->resetFlags |= 1;
    }
    if (actorFlags & 8) {
        target->unit->motionActor->resetFlags &= ~1;
    }
}

s32 actionActorHasSefFlagOne(Combatant *attacker, CombatTarget *target)
{
    extern s32 sefActorFlagsGet(s32);

    if ((sefActorFlagsGet((s32) target->unit->motionActor) & 1) != 0) {
        return 1;
    }
    return 0;
}

s32 sefGroupHasMatch(s32 groupKey, s32 ownerKey);
/* Returns 1 when the attacker's actor has sef flag 0x08000000, or when no sef group matches its session key. */
s32 actionSefReady(Combatant *attacker) {
    extern int sefActorFlagsGet(int entryId);
    s32 sefFlagBits;
    CombatSession *session;

    sefFlagBits = sefActorFlagsGet((s32) attacker->unit->motionActor) & 0x08000000;
    if (sefFlagBits != 0) {
        return 1;
    }
    session = battleRecordBlockGet();
    return sefGroupHasMatch((s32) attacker->unit->motionActor, session->unk_428) == 0;
}

s32 actionActorSefFlagBit28(Combatant *attacker, CombatTarget *target)
{
    extern s32 sefActorFlagsGet(s32);

    if ((sefActorFlagsGet((s32) target->unit->motionActor) & 0x10000000) != 0) {
        return 1;
    }
    return 0;
}

XenoActor *XenoActorAlloc(void);

/* Attaches the template actor of an action entry, when it has one, to child slot 3 and records its weapon and joint. */
void actionAttachActor(BattleUnit *battleUnit, s32 spawnId) {
    s32 templateId;

    templateId = battleSpecialEntryGet(spawnId)->templateId;
    if (templateId != 0) {
        battleUnit->children[3] = XenoActorAlloc();
        battleUnit->stats->weapons[3] = templateId;
        battleUnit->stats->joints[3] = battleWeaponEntryGet(templateId)->joint;
    }
}

void XenoActorRelease(XenoActor *actor);

/* Releases the child actor in slot 3 and clears its weapon slot. */
void actionDetachActor(BattleUnit *battleUnit) {
    XenoActor *actor;

    actor = battleUnit->children[3];
    if (actor != 0) {
        XenoActorRelease(actor);
        battleUnit->children[3] = 0;
        battleUnit->stats->weapons[3] = 0;
    }
}

/* Queues a step 1 request (unit and command) on the secondary queue. */
void actionStepAddRequest(BattleUnit *battleUnit, BattleCommand *command) {
    ActionStep secondaryStep;

    secondaryStep.step = 1;
    secondaryStep.queued.unit = battleUnit;
    secondaryStep.queued.command = *command;
    actionStepCommandPush(&actionStepCommandQueueCursor, &secondaryStep);
}

/* Queues a secondary step with the vector of args copied in, when args is not null. */
void actionStepAddCommand(s32 stepNumber, const void *stepVector) {
    ActionStep secondaryStep;

    secondaryStep.step = stepNumber;
    if (stepVector != 0) {
        secondaryStep.args = *(const Vector4 *) stepVector;
    }
    actionStepCommandPush(&actionStepCommandQueueCursor, &secondaryStep);
}

/* Queues a secondary step with a vector argument, copied the same way as actionStepAddCommand. */
void actionStepAddVector(s32 stepNumber, const void *stepVector) {
    ActionStep secondaryStep;

    secondaryStep.step = stepNumber;
    if (stepVector != 0) {
        secondaryStep.args = *(const Vector4 *) stepVector;
    }
    actionStepCommandPush(&actionStepCommandQueueCursor, &secondaryStep);
}

typedef s32 (*ActionStepHandler)(CommandQueue *, ActionStep *);

extern ActionStepHandler gActionSecondarySteps[];

/* Runs the secondary queue: each step calls its gActionSecondarySteps function and the run waits when that function
 * is not done. A step kind of 0x10 or more ends the run. */
s32 actionStepQueueRun(void) {
    CommandQueue *queue;
    ActionStep *queuedStep;
    s32 stepKind;

    queue = &actionStepCommandQueueCursor;
    while ((queuedStep = actionStepEntryFor(queue)) != 0) {
        stepKind = queuedStep->step;
        if (stepKind >= 0x10) {
            return 0;
        }
        if (gActionSecondarySteps[stepKind](queue, queuedStep) == 0) {
            queue->commandWaitFrames++;
            return 1;
        }
        queue->commandWaitFrames = 0;
        queue->commandSteps = 0;
        actionStepCommandPop(queue);
    }
    return 0;
}

/* Step readiness callback that is always ready. */
s32 actionStepAlwaysReady(void) {
    return 1;
}

/* Step 1 callback: pushes the queued unit command of the step to its unit. */
s32 actionStepUnitCommand(CommandQueue *queue, ActionStep *step) {
    unitCommandQueuePush(step->queued.unit, (BattleUnitCommand *) &step->queued.command);
    return 1;
}

s32 battleTargetUnitStep(CommandQueue *queue, ActionStep *monsStep);
s32 actionStateStep(CommandQueue *queue);
s32 battleReviveQueueTryClose(void);
s32 battleExecDead(void);
s32 battleTurnEndUpdate(void);
int battleReviveQueueWait(void);
s32 unitStepModelLoad(CommandQueue *queue, ActionStep *monsStep);
s32 unitPlaceAt(CommandQueue *queue, ActionStep *monsStep);
s32 unitStepWaitDisc(void);
s32 unitStepActionModelLoad(CommandQueue *queue, ActionStep *monsStep);
s32 unitStepActionModelBind(CommandQueue *queue, ActionStep *monsStep);
s32 unitStepWaitVoiceBanks(void);
s32 unitActionInitFromTable(CommandQueue *queue, ActionStep *monsStep);
s32 menuWepSpPanelSetUnits(void);

/* Step table of the secondary queue, indexed by ActionStep.step (0 to 0xF). */
ActionStepHandler gActionSecondarySteps[0x10] = {
    actionStepAlwaysReady,
    actionStepUnitCommand,
    battleTargetUnitStep,
    actionStateStep,
    battleReviveQueueTryClose,
    battleExecDead,
    battleTurnEndUpdate,
    battleReviveQueueWait,
    unitStepModelLoad,
    unitPlaceAt,
    unitStepWaitDisc,
    unitStepActionModelLoad,
    unitStepActionModelBind,
    unitStepWaitVoiceBanks,
    unitActionInitFromTable,
    menuWepSpPanelSetUnits,
};

/* .bss: the uninitialized data of this file, in address order. */
static CommandQueue actionCommandQueueCursor;
static BattleCommand actionCommandQueueStorage[0x40];
ActionQueuedCommand actionCommandSlots[0x600 / sizeof(ActionQueuedCommand)];
static CommandQueue actionStepCommandQueueCursor;
static BattleCommand actionStepCommandQueueStorage[0x30];
ActionStep actionStepCommandPool[0x540 / sizeof(ActionStep)];
