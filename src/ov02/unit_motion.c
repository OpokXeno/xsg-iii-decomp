/*
 * OV02 original TU 24: 0x00a8ac10..0x00a8b2d0 (11 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "ov02/unit_tbl.h"
#include "main/xenoActor.h"
#include "ov02/unit_motion.h"
#include "ov02/boost_gauge.h"

s32 XenoActorSetBlendFrames(struct XenoActor *, f32);

void XenoActorResetSolverBodies(struct XenoActor *actor);
s32 XenoActorSetSolverPasses(struct XenoActor *, s32);

void tiMRStateSetPosition(void *, s16, f32);

/* Rebuilds and resets the unit's motion actor. Unless targetingFlags has bit 0x1000 (kept: not named in gameLoopRuntime.h), it is
 * placed on the first motion key at tblSlot / 8 of the key range. */
void unitResetMotion(BattleUnit *battleUnit)
{
    extern int XenoActorRebuildBuffers(XenoActor *actor);
    extern void XenoActorSetMode(XenoActor *actor, int motionSlot);
    struct XenoActor *actor;
    struct TiOffsetEntry *curve;
    s16 tblSlot;
    float startFrame;

    actor = battleUnit->motionActor;
    XenoActorRebuildBuffers(actor);
    XenoActorSetBlendFrames(actor, 0.0f);
    XenoActorSetMode(actor, 0);
    XenoActorResetSolverBodies(actor);
    if (!(battleUnit->targetingFlags & 0x1000)) {
        XenoActorSetSolverPasses(battleUnit->motionActor, 0x14);
        tblSlot = battleUnit->stats->tblSlot;
        curve = actor->motionKeys[0];
        startFrame = curve->rangeMin + (float) tblSlot * ((curve->rangeMax - curve->rangeMin) * 0.125f);
        actor->frame = startFrame;
        tiMRStateSetPosition(&actor->stateFlags, tblSlot, startFrame);
    }
}

/* Returns the current motion slot of the unit's actor plus one (the motGet native advances the actor key with it). */
s32 unitActorKeyNext(BattleUnit *battleUnit) {
    return battleUnit->motionActor->currentMotionSlot + 1;
}

void XenoActorSetMode(XenoActor *actor, int motionSlot);
int XenoActorRebuildBuffers(XenoActor *actor);

/* Rebuilds the buffers of one actor, clears its channel value and sets its mode to slot 0. */
void unitResetActor(struct XenoActor *actor) {
    extern s32 XenoActorSetBlendFrames(struct XenoActor *, f32);
    XenoActorRebuildBuffers(actor);
    XenoActorSetBlendFrames(actor, 0.0f);
    XenoActorSetMode(actor, 0);
}

/* Starts motion phase 'phase' (0 does nothing) on the unit's actor and on each child with a motion table. Phases
 * 1..3, 37 clear the actor's reset flag 2; the other phases set it. Kept: the phase ranges and the 8.0f channel value. */
void unitSetMotionPhase(BattleUnit *battleUnit, s32 motionPhase)
{
    extern void XenoActorRequestLocalBlend(XenoActor *actor);
    extern s32 XenoActorSetBlendFrames(struct XenoActor *, f32);
    struct XenoActor *actor;
    f32 channelValue;
    s32 childIndex;

    if (motionPhase == 0) {
        return;
    }
    actor = battleUnit->motionActor;
    if (actor->currentMotionTable == 0 && actor->currentMotionSlot == motionPhase - 1) {
        if ((u32) (motionPhase - 12) >= 3 && (u32) (motionPhase - 21) >= 7) {
            return;
        }
    }
    if ((motionPhase >= 1 && motionPhase <= 3) || motionPhase == 37) {
        actor->resetFlags &= ~2;
    } else {
        actor->resetFlags |= 2;
    }
    if (actor->currentMotionTable == 0 && unitActorKeyNext(battleUnit) != 6 && !(unitActorKeyNext(battleUnit) >= 21 && unitActorKeyNext(battleUnit) < 28) && motionPhase != 10 && motionPhase != 11
        && (unitActorKeyNext(battleUnit) == 2 || unitActorKeyNext(battleUnit) == 3 || unitActorKeyNext(battleUnit) == 18 || motionPhase == 2 || motionPhase == 3)) {
        channelValue = 8.0f;
    } else {
        channelValue = 0.0f;
    }
    XenoActorSetBlendFrames(actor, channelValue);
    XenoActorRequestLocalBlend(actor);
    XenoActorSetMode(actor, motionPhase - 1);
    for (childIndex = 0; childIndex < UNIT_CHILD_ACTOR_COUNT; childIndex++) {
        actor = battleUnit->children[childIndex];
        if (actor != 0 && actor->rsrc[XAct_Rsrc_XAP] != 0) {
            actor->resetFlags |= 2;
            XenoActorSetBlendFrames(actor, 0.0f);
            XenoActorRequestLocalBlend(actor);
            XenoActorSetMode(actor, motionPhase - 1);
        }
    }
}

void XenoActorSetFaceBlendFrames(struct XenoActor *actor, float scale);
void XenoActorRequestLocalBlendB(struct XenoActor *actor);
int XenoActorSetFaceMode(struct XenoActor *actor, int arg);

/* Sets the unit's actor up for the phase: unless its flag word has bit 0x200, it is set to scale 7.0 and
 * updated, then the phase call returns the XenoActorSetFaceMode result. */
int unitSetupPhaseActor(BattleUnit *battleUnit, int selector)
{
    struct XenoActor *actor;

    actor = battleUnit->motionActor;
    if ((actor->resetFlags & 0x200) == 0) {
        XenoActorSetFaceBlendFrames(actor, 7.0f);
        XenoActorRequestLocalBlendB(actor);
    }
    return XenoActorSetFaceMode(actor, selector);
}

/* Sets the unit and its child actors to mode slot 1: the unit to slot 0, child i to slot i + 1. */
void unitStartDeadMotion(BattleUnit *battleUnit) {
    extern void XenoActorRequestLocalBlend(XenoActor *actor);
    extern void XenoActorSetModeInSlot(XenoActor *actor, u32 motionTableIndex, int motionSlot);
    struct XenoActor *actor;
    s32 childIndex;

    actor = battleUnit->motionActor;
    actor->resetFlags |= 2;
    XenoActorRequestLocalBlend(actor);
    XenoActorSetModeInSlot(actor, 1, 0);
    for (childIndex = 0; childIndex < UNIT_CHILD_ACTOR_COUNT; childIndex++) {
        actor = battleUnit->children[childIndex];
        if ((actor != 0) && (actor->rsrc[XAct_Rsrc_5] != 0)) {
            if (childIndex == 3) {
                actor->drawFlags &= ~ACTOR_STATE_HIDDEN;
            }
            actor->resetFlags |= 2;
            XenoActorSetModeInSlot(actor, 1, childIndex + 1);
        }
    }
}

/* Clears the XAct_Rsrc_5 and XAct_Rsrc_XAP_Ext2 counters of the unit's actor and the XAct_Rsrc_5 counter of each child. */
void unitClearSlotCounters(BattleUnit *battleUnit) {
    s32 childIndex;
    struct XenoActor **childSlot;
    struct XenoActor *actor;
    struct XenoActor *slotActor;

    actor = battleUnit->motionActor;
    childSlot = battleUnit->children;
    actor->rsrc[XAct_Rsrc_5] = 0;             /* +0x518 */
    actor->rsrc[XAct_Rsrc_XAP_Ext2] = 0;             /* +0x51C */
    for (childIndex = 0; childIndex < UNIT_CHILD_ACTOR_COUNT; childIndex++) {
        slotActor = *childSlot;
        childSlot += 1;
        if (slotActor != 0) {
            slotActor->rsrc[XAct_Rsrc_5] = 0; /* +0x518 */
        }
    }
}

void XenoActorRequestLocalBlend(XenoActor *actor);
void XenoActorSetModeInSlot(XenoActor *actor, u32 motionTableIndex, int motionSlot);

/* When the actor has an XAct_Rsrc_XAP_Ext2 entry, sets its reset flag 2 and sets mode table 2 at slot slotNumber - 1. */
void unitSetSlotMode(BattleUnit *battleUnit, s32 slotNumber) {
    extern s32 XenoActorSetBlendFrames(struct XenoActor *, f32);
    s32 updatedResetFlags;
    struct XenoActor *actor;

    actor = battleUnit->motionActor;
    if (actor->rsrc[XAct_Rsrc_XAP_Ext2] != 0) {
        updatedResetFlags = actor->resetFlags | 2;
        actor->resetFlags = updatedResetFlags;
        XenoActorSetBlendFrames(actor, 0.0f);
        XenoActorRequestLocalBlend(actor);
        XenoActorSetModeInSlot(actor, 2, slotNumber - 1);
    }
}

/* Returns whether the unit's motion actor is done (XenoActorIsDone). */
s32 unitIsActorDone(BattleUnit *battleUnit) {
    return XenoActorIsDone(battleUnit->motionActor);
}

/* Chooses the motion phase of a living unit: broken -> phase 3 with selector 5; at quarter hp -> phase 2 with selector 5;
 * otherwise phase 1 with selector 0. A dead unit gets phase 0x13 when its motion key is in 0x1C..0x25 (kept). */
void unitRefreshPhase(BattleUnit *battleUnit)
{
    s32 lookupKey;
    s32 motionPhase;
    s32 selector;

    if (battleUnit->stats->hp == 0) {
        if ((u32) (unitActorKeyNext(battleUnit) - 0x1C) < 0xA) {
            unitSetMotionPhase(battleUnit, 0x13);
        }
        return;
    }
    lookupKey = battleUnit->stats->lookupKey;
    if (unitIsBroken(battleUnit) != 0) {
        motionPhase = 3;
        selector = 5;
    } else if (unitIsAtQuarter(battleUnit) != 0 && (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT || (u32) (lookupKey - 0x98) < 0x23)) {
        motionPhase = 2;
        selector = 5;
    } else {
        motionPhase = 1;
        selector = 0;
    }
    unitSetMotionPhase(battleUnit, motionPhase);
    unitSetupPhaseActor(battleUnit, selector);
}

/* Starts the motion of a command. A nonzero slot in the command (unk_1F) selects a slot mode. Otherwise mode 0, 1 or 2
 * picks the motion phase and the sound slot, and the flag picks the second variant. */
void unitSetModeMotion(BattleUnit *battleUnit, CombatCommand *command, s32 motionMode, s32 useSecondKind)
{
    s32 motionPhase;
    s32 soundSlot;

    if (command != 0) {
        s8 slotNumber;

        slotNumber = (s8) command->unk_1F;
        if (slotNumber != 0) {
            unitSetSlotMode(battleUnit, slotNumber);
            return;
        }
    }

    switch (motionMode) {
    case 0:
        motionPhase = 0xC;
        soundSlot = 4;
        break;
    case 1:
        motionPhase = (useSecondKind == 0) ? 0xD : 0xE;
        soundSlot = 5;
        break;
    case 2:
        if (useSecondKind == 0) {
            motionPhase = 0xF;
            soundSlot = 6;
        } else {
            motionPhase = 0x10;
            soundSlot = 7;
        }
        break;
    default:
        motionPhase = 1;
        soundSlot = 4;
        break;
    }
    unitSetMotionPhase(battleUnit, motionPhase);
    unitSoundSlotStart(battleUnit, soundSlot);
}
