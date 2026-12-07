/*
 * Battle special actions of the commands with moveFlags bit 1: Steal (ethers 0x3E and 0x3F) with its message, the special
 * sequences 0x41 to 0x44 and the request prompts (battle overlay).
 */
#include "common.h"
#include "main/xgl_pad.h"
#include "ov02/unit_cmd.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_special_action.h"
#include "ov02/actionSession.h"
#include "ov02/battle_model_load.h"
#include "ov02/battle_turn_order.h"
#include "ov02/scene_layout_text.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_sef.h"
#include "ov02/battle_text.h"
#include "ov02/battleMapRecord.h"
#include "ov02/battle_data_records.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/unit_motion.h"
#include "ov02/battle_action_state.h"

/* Frames that step 0 of the special action counts before its sequence starts. */
#define SPECIAL_ACTION_WAIT_FRAMES 0x10

/* Step counter of the special action (gDropActionStep) and frames counted in step 0 (gDropActionFrames). */
static int gDropActionStep;

static int gDropActionFrames;

/* Arms the request prompt of a special action: command kinds 2 (command 0x40) and 3 (command 0x1A). */
void battleSpecialActionArm(Combatant *combatant) {
    CombatSession *session;
    int *dropTargetHandle;
    int commandKind;

    session = battleRecordBlockGet();
    commandKind = combatant->command->kind;
    gDropActionStep = 0;
    gDropActionFrames = 0;
    dropTargetHandle = (int *) &session->targets[0].unit;
    switch (commandKind) {
    case 2:
        if (combatant->commandId == 0x40) {
            return battleSpecialActionPromptArm(*dropTargetHandle);
        }
        break;
    case 3:
        if (combatant->commandId == 0x1A) {
            battleSpecialActionPromptArm(*dropTargetHandle);
        }
        break;
    }
}

/* Clears the resource counters of the actor that the special action uses. */
void actorResourcesReset(XenoActor *actor) {
    actor->rsrc[11] = 0;
    actor->rsrc[4] = 0;
    actor->rsrc[9] = 0;
    actor->rsrc[0] = 0;
    actor->rsrc[1] = 0;
    actor->rsrc[2] = 0;
}

extern s32 gSpecialActionFirstScratchpadCommand[];

extern s32 gSpecialActionSecondScratchpadCommand[];

void filterGlobalFadeInStart(s32 *params);

void filterGlobalFadeAwayStart(s32 *params);

s32 slotGlobalFadeFramesLeft(void);

void sefReleaseGroupMatches(XenoActor *actor, s32 group);

void XenoActorReleaseChild(XenoActor *actor, XenoActor *child);

int xglCdReadQueuedCount(int mode);

void actorSuppressFogThisFrame(void);

void sefReleaseUnflaggedRecords(void);

void XenoActorSetFaceBlendFrames(XenoActor *actor, float value);

void XenoActorRequestLocalBlendB(XenoActor *actor);

void XenoActorSetFaceMode(XenoActor *actor, s32 selector);

/*
 * Runs one frame of the special action of the attacker: Steal (ethers 0x3E, 0x3F) rolls the theft and waits for its
 * message; the special actions 0x41 to 0x44 run steps 0-11 (scratchpad commands, SEF release, unit model rebind).
 * Returns 1 when the action is over, 0 while it still runs.
 */
s32 battleSpecialActionUpdate(Combatant *attacker)
{
    BattleUnitCommand queuedCommand;
    CombatSession *session;
    CombatTarget *dropTarget;
    XenoActor *actor;
    s32 i;

    session = battleRecordBlockGet();
    dropTarget = &session->targets[0];
    switch (attacker->command->kind) {
    case 2:
        switch (attacker->commandId) {
        case 0x3E:
        case 0x3F:
            if (gDropActionStep == 0) {
                if (actionActorHasSefFlagOne(attacker, dropTarget) != 0) {
                    battleUnitTrySteal(dropTarget->unit, (attacker->commandId == 0x3E) ? 0x32 : 0x4B);
                    gDropActionStep++;
                }
            } else {
                if (battleStealMessageDone() != 0) {
                    sceneLayoutTextClearNow();
                    return 1;
                }
            }
            break;
        case 0x41:
        case 0x42:
        case 0x43:
        case 0x44:
            switch (gDropActionStep) {
            case 0:
                if (gDropActionFrames >= SPECIAL_ACTION_WAIT_FRAMES) {
                    gDropActionStep++;
                }
                gDropActionFrames++;
                break;
            case 1:
                filterGlobalFadeInStart(gSpecialActionFirstScratchpadCommand);
                gDropActionStep++;
                break;
            case 3:
                attacker->unit->targetingFlags |= 0x1000;
                sefReleaseGroupMatches(attacker->unit->motionActor, (ROBO_EFFECT_CATEGORY << 12) | 0x12);
                unitSendAttackSefs(attacker->unit);
                unitSetDrawFlagTree(attacker->unit);
                attacker->unit->motionActor->resetFlags |= 0x2000;
                for (i = 0; i < 4; i++) {
                    if (attacker->unit->children[i] != 0) {
                        XenoActorReleaseChild(attacker->unit->motionActor, attacker->unit->children[i]);
                    }
                }
                actorResourcesReset(attacker->unit->motionActor);
                actionDispatchDefault(statCodeFromIndex(attacker->commandId), attacker->unit->stats->tblSlot);
                gDropActionStep++;
                /* fall through */
            case 4:
                if (xglCdReadQueuedCount(3) != 0) {
                    return 0;
                }
                gDropActionStep++;
                filterGlobalFadeAwayStart(gSpecialActionFirstScratchpadCommand);
                /* fall through */
            case 5:
                unitModelBind(attacker->unit, statCodeFromIndex(attacker->commandId));
                actor = attacker->unit->motionActor;
                actor->resetFlags &= ~0x2000;
                actor->resetFlags |= 2;
                actor->drawFlags |= 0x80000000;
                unitClearDrawFlagTree(attacker->unit);
                unitSetChildFlags(attacker->unit);
                battleActionBlockStart(session);
                gDropActionStep++;
                /* fall through */
            case 6:
                actorSuppressFogThisFrame();
                actionApplyHits(attacker);
                if (actionSefReady(attacker) == 0) {
                    break;
                }
                gDropActionStep++;
                filterGlobalFadeInStart(gSpecialActionSecondScratchpadCommand);
                return 0;
            case 2:
            case 7:
                if (slotGlobalFadeFramesLeft() > 0) {
                    return 0;
                }
                gDropActionStep++;
                break;
            case 8:
                sefReleaseUnflaggedRecords();
                unitSendAttackSefs(attacker->unit);
                unitSetDrawFlagTree(attacker->unit);
                attacker->unit->motionActor->resetFlags |= 0x2000;
                actorResourcesReset(attacker->unit->motionActor);
                actionDispatchDefault(attacker->unit->stats->lookupKey, attacker->unit->stats->tblSlot);
                gDropActionStep++;
                /* fall through */
            case 9:
                if (xglCdReadQueuedCount(3) != 0) {
                    return 0;
                }
                gDropActionStep++;
                filterGlobalFadeAwayStart(gSpecialActionSecondScratchpadCommand);
                return 0;
            case 10:
                unitModelBind(attacker->unit, attacker->unit->stats->lookupKey);
                actor = attacker->unit->motionActor;
                actor->resetFlags &= ~0x2000;
                actor->resetFlags &= ~2;
                actor->drawFlags &= 0x7FFFFFFF;
                XenoActorSetFaceBlendFrames(actor, 0.0f);
                XenoActorRequestLocalBlendB(actor);
                XenoActorSetFaceMode(actor, 0);
                attacker->unit->targetingFlags &= ~0x1000;
                gDropActionStep++;
                break;
            case 11:
                battleUnitRefreshActionCode(attacker->unit);
                unitClearDrawFlagTree(attacker->unit);
                unitRefreshPhase(attacker->unit);
                return 1;
            }
            break;
        case 0x40:
            return battleSpecialActionPromptConsume();
        }
        break;
    case 3:
        if (attacker->commandId == 0x1A) {
            return battleSpecialActionPromptConsume();
        }
        break;
    case 1:
        switch (attacker->commandId) {
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x29:
            if (unitIsActorDone(attacker->unit) != 0) {
                queuedCommand.command = 0x17;
                unitCommandQueuePush(attacker->unit, &queuedCommand);
                return 1;
            }
            break;
        }
        break;
    }
    return 0;
}

s32 analysisPanelSetEnable(s32);

/* Turns the voice cursor on for the request prompt of a special action. The handle is not used. */
void battleSpecialActionPromptArm(int dropTargetHandle) {
    analysisPanelSetEnable(1);
}

/* Waits for a confirm button; turns the voice cursor off and returns 1 when one is pressed. */
s32 battleSpecialActionPromptConsume(void) {
    if (!(dataVPadReadButtons(1) & (PAD_CIRCLE | PAD_CROSS))) {
        return 0;
    }
    analysisPanelSetEnable(0);
    return 1;
}

/* BattleUnit.targetingFlags bit: the unit has already been robbed (each enemy can be stolen from once). */
#define UNIT_FLAG_ROBBED 0x20

char *strcpy(char *destination, const char *source);
char *strcat(char *destination, const char *source);
static char battleDropMessage[128];
static int gDropMessageFrames;

/*
 * Steal: the steal item of the enemy (firstCategory and firstId of its drop record) goes into the inventory when the roll
 * of percent succeeds and the unit was not robbed before; then the message of the result is shown (strings 36 to 39).
 */
void battleUnitTrySteal(BattleUnit *battleUnit, int percent)
{
    DropRecord *dropRecord;
    char *recordName;
    int category;
    int itemId;

    dropRecord = battleDropRecordGet(battleUnit->stats->lookupKey);
    category = dropRecord->firstCategory;
    itemId = dropRecord->firstId;
    if (category == 0 || (battleUnit->targetingFlags & UNIT_FLAG_ROBBED) != 0) {
        category = 0;
    }
    if (category == 0) {
        strcpy(battleDropMessage, stringTableGet(39));
    } else if (battleRollPercent(percent) != 0) {
        battleUnit->targetingFlags |= UNIT_FLAG_ROBBED;
        battleInventoryAddOne(category, itemId);
        strcpy(battleDropMessage, stringTableGet(36));
        recordName = battleRecordNameByKind(category, itemId);
        strcat(battleDropMessage, recordName);
        strcat(battleDropMessage, stringTableGet(37));
    } else {
        strcpy(battleDropMessage, stringTableGet(38));
    }
    sceneLayoutTextShow(battleDropMessage);
    gDropMessageFrames = 0;
}

/* Frame counter of the steal message: done when a confirm button is pressed or after 0x3D calls. */
s32 battleStealMessageDone(void) {
    s32 buttons;
    s32 frames;

    buttons = dataVPadReadButtons(1) & (PAD_CIRCLE | PAD_CROSS);
    frames = ++gDropMessageFrames;
    if (buttons || frames >= 0x3D) {
        return 1;
    }
    return 0;
}

/* Sets the 0x2000 reset flag of the motion actor and dispatches the action of the unit. */
void battleUnitSetResetFlagAndDispatch(BattleUnit *battleUnit, s32 actionSlot) {
    s32 actorResetFlags;
    struct XenoActor *actor;
    struct BattleStats *battleStats;

    unitSetDrawFlagTree(battleUnit);
    actor = battleUnit->motionActor;
    battleStats = battleUnit->stats;
    actorResetFlags = actor->resetFlags | 0x2000;
    actor->resetFlags = actorResetFlags;
    actionDispatchDefault(actionSlot, battleStats->tblSlot);
}

/* .data: the scratchpad command words of the special sequences 0x41 to 0x44 (gSpecialActionFirstScratchpadCommand, gSpecialActionSecondScratchpadCommand). */
s32 gSpecialActionFirstScratchpadCommand[6] = {
    6, 0, 0, 0, 128, 0
};
s32 gSpecialActionSecondScratchpadCommand[6] = {
    4, 0, 0, 0, 128, 0
};

/* .bss: the uninitialized data of this file, in address order. */
static int gDropActionStep;
static int gDropActionFrames;
static char battleDropMessage[128];
static int gDropMessageFrames;
