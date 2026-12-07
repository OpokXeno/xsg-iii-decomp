/*
 * Battle unit command steps: vanish, start and wait, and the fade-out of a unit's actors.
 */
#include "common.h"
#include "shared.h"
#include "main/saveScreen.h"
#include "main/xenoActor.h"
#include "ov02/unit_tbl.h"
#include "ov02/unit_cmd_vanish.h"
#include "ov02/battle_task.h"
#include "ov02/battleMapRecords.h"
#include "ov02/actionSession.h"
#include "ov02/unit_motion.h"
#include "ov02/battle_turn_order.h"
#include "ov02/battle_sef.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/unit_cmd.h"
#include "ov02/kaogura.h"

/* Unprototyped: the original call passes no argument (a0 is stale), while data_vpad.h declares the function with the
 * unit. */
void vpadUnitPanelClear();

/* Frames the command waits before it finishes. */
#define UNIT_CMD_END_WAIT_FRAMES 0x5B
/* Frames unitCmdStartCode7 waits before it refreshes the phase. */
#define UNIT_CMD_START_WAIT_FRAMES 0x18
/* Fade progress per frame: 1/15 as a single-precision word (0x3D888889). */
#define FADE_DEFAULT_STEP (1.0f / 15.0f)

/* First step: sets up the shadow fields of the unit's actor and plays voice 0x31. After UNIT_CMD_END_WAIT_FRAMES it
 * finishes the command and leaves the unit hidden and untargetable. */
s32 unitCmdVanish(BattleUnit *battleUnit)
{
    XenoActor *actor;

    switch (battleUnit->commandQueue.commandSteps) {
    case 0:
        actor = battleUnit->motionActor;
        /* In field order (sweepPhase through shadowValue3) these stores differ by 2 words. */
        actor->drawFlags |= 0x800;
        actor->resetFlags |= 0x1;
        actor->clipValue = 0.5f;
        actor->sweepActive = 3;
        actor->sweepSpeed = 1.0f;
        actor->clipValue3 = 1.0f;
        actor->sweepPhase = 0.0f;
        actor->moveState = 2;
        unitSetChildFlags(battleUnit);
        unitSendAttackSefs(battleUnit);
        battleUnit->motionActor->shadowKind = 0;
        seVoiceStartDefaultCall(0x31);
        battleUnit->commandQueue.commandSteps += 1;
        break;
    case 1:
        if (battleUnit->commandQueue.commandWaitFrames < UNIT_CMD_END_WAIT_FRAMES) {
            break;
        }
        vpadUnitPanelClear();
        boostGridRemove(battleUnit);
        calcStatReset(battleUnit, 0, -1);
        calcStatReset(battleUnit, 1, -1);
        battleUnit->stats->breakAmount = 0;
        unitSetDrawFlagTree(battleUnit);
        /* 0x4000 is set with the untargetable bit; its meaning is not known yet. */
        battleUnit->targetingFlags =
            (battleUnit->targetingFlags | BATTLE_UNIT_UNTARGETABLE | 0x4000)
            & ~BATTLE_UNIT_COMMAND_ACTIVE;
        return 1;
    }
    return 0;
}

/* Returns 1 when the waited frames of the unit command have reached command->code, 0 while still below. */
s32 counterReachesLimit(BattleUnit *battleUnit, BattleUnitCommand *command)
{
    if (battleUnit->commandQueue.commandWaitFrames < command->code) {
        return 0;
    }
    return 1;
}

/* Unit command 26: 1 when the running action session can end (actionSessionTryEnd). */
s32 unitCmdSessionTryEnd(void)
{
    return actionSessionTryEnd() != 0;
}

/* Starts the command once (unitSetMotionPhase with 7, sets targetingFlags bit 0x2000), then refreshes the phase and reports
 * done once the count has reached UNIT_CMD_START_WAIT_FRAMES. */
s32 unitCmdStartCode7(BattleUnit *battleUnit)
{
    if (battleUnit->commandQueue.commandSteps == 0) {
        unitSetMotionPhase(battleUnit, 7);
        battleUnit->targetingFlags |= 0x2000;
        battleUnit->commandQueue.commandSteps += 1;
    } else if (battleUnit->commandQueue.commandWaitFrames >= UNIT_CMD_START_WAIT_FRAMES) {
        unitRefreshPhase(battleUnit);
        return 1;
    }
    return 0;
}

/* Unit command 28: asks whether every face cut-in record is free (faceCutInsAllFree). Declared void, but the value of the call is left in the return register and the command reads it. */
void unitCmdFaceCutInsFree(void)
{
    faceCutInsAllFree();
}

void unitFadeOutStep(struct FadeTask *task);

struct FadeTask *unitFadeOutStart(BattleUnit *battleUnit)
{
    struct FadeTask *task;
    struct XenoActor *actor;
    int childIndex;

    task = battleTaskClaim();
    if (task == 0) {
        return task;
    }
    task->progress = 1.0f;
    task->step = FADE_DEFAULT_STEP;
    task->unit = battleUnit;
    task->update = unitFadeOutStep;
    actor = battleUnit->motionActor;
    task->draw = 0;
    actor->drawFlags |= ACTOR_STATE_FADING;
    actor->alpha = task->progress;
    for (childIndex = 0; childIndex < UNIT_CHILD_ACTOR_COUNT; childIndex++) {
        if (battleUnit->children[childIndex] != 0) {
            battleUnit->children[childIndex]->drawFlags |= ACTOR_STATE_FADING;
            battleUnit->children[childIndex]->alpha = task->progress;
        }
    }
    battleUnit->fade = task;
    return task;
}

/*
 * unitFadeOutStep (fade-out step): progress falls by step. At 0.0 or below the
 * unit's actor and every child actor go to alpha 0, the task is released and
 * unit->fade is cleared. Otherwise the progress is written as alpha to the
 * unit's actor and to each child actor.
 */
void unitFadeOutStep(struct FadeTask *task)
{
    struct BattleUnit *battleUnit;
    float progress;
    int childIndex;

    battleUnit = task->unit;
    progress = task->progress - task->step;
    task->progress = progress;
    if (progress <= 0.0f) {
        battleUnit->motionActor->alpha = 0.0f;
        for (childIndex = 0; childIndex < UNIT_CHILD_ACTOR_COUNT; childIndex++) {
            if (battleUnit->children[childIndex] != 0) {
                battleUnit->children[childIndex]->alpha = 0.0f;
            }
        }
        battleTaskRelease(task);
        battleUnit->fade = 0;
        return;
    }
    battleUnit->motionActor->alpha = progress;
    for (childIndex = 0; childIndex < UNIT_CHILD_ACTOR_COUNT; childIndex++) {
        if (battleUnit->children[childIndex] != 0) {
            battleUnit->children[childIndex]->alpha = task->progress;
        }
    }
}
