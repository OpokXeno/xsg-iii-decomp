/*
 * OV02 original TU 72: 0x00aa4a50..0x00aa52f8 (14 functions)
 */
#include "common.h"
#include "ov02/robo.h"
#include "ov02/battle_drops.h"
#include "ov02/kmisc.h"
#include "ov02/kaogura.h"
#include "ov02/robo_deadseq.h"
#include "ov02/robo_script.h"
#include "ov02/robo_param.h"
#include "ov02/robo_menu.h"
#include "ov02/sound_effect.h"
#include "main/battleCamShotLists.h"

#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"
/* Enemy death sequence timer thresholds: the voice and effect at 15, the last motion and the finish at 50. */
#define ROBO_DEADSEQ_ENEMY_EFFECT_TIME 15.0f
#define ROBO_DEADSEQ_ENEMY_FINISH_TIME 50.0f

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/battleMode.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);
void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex);

/* Sets the actor's callback to entry 0 of gRoboDeadseqCallbacks (the table of defeat callbacks). */
void roboDeadseqSetFirstMotion(BattleActor *robo) {
    roboDeadseqSetMotion(robo, 0);
}

/* Starts the death sequence: motion 3 when the unit's stats have bit 0x80, else motion 1 for a battle key below 0x12,
 * else motion 2; then the unit rolls its drops. */
void roboDeadseqStart(BattleActor *robo)
{
    BattleUnitSide *unitSide;
    BattleStats *actorStats;

    roboActorModeEnd(robo);
    unitSide = robo->battleUnit;
    robo->sequencePhase = ROBO_DEADSEQ_PHASE_STARTED;
    actorStats = 0;
    if (unitSide != 0) {
        actorStats = unitSide->stats;
    }
    if (actorStats->motionFlags & 0x80) {
        roboDeadseqSetMotion(robo, 3);
        /* kept: the empty do/while is a codegen spacer; without it STRICT fails (the store to deadSeqState moves). */
        do { } while (0);
    } else if (robo->battleKey < 0x12U) {
        roboDeadseqSetMotion(robo, 1);
    } else {
        roboDeadseqSetMotion(robo, 2);
    }
    unitRollDrops(robo->battleUnit);
    robo->deadSeqState = 0;
    robo->deadSeqTimer = 0;
}

/* True while the death sequence is phase 1 to 3. */
s32 roboDeadseqIsActive(BattleActor *robo) {
    return robo->sequencePhase - 1 < 3U;
}

/* True when the death sequence is done (phase 3). */
s32 roboDeadseqIsDone(BattleActor *robo) {
    return robo->sequencePhase == ROBO_DEADSEQ_PHASE_DONE;
}

/* Puts the actor back to phase 0 (idle). */
void roboDeadseqReset(BattleActor *robo) {
    robo->sequencePhase = 0;
}

s32 roboRemainingEnemiesGet();
s32 roboRemainingEnemiesSet(s32);
s32 roboOrderClearKey(s32);
void publishEntryRecords(void);

/* Releases the actor's battle slot: an enemy leaves the remaining count, then its order key is cleared and its source
 * record released. */
void roboDeadseqReleaseSlot(BattleActor *robo) {
    s32 enemyCount;
    s32 orderKey;
    if (roboCurrentIsEnemy(robo) != 0) {
        enemyCount = roboRemainingEnemiesGet();
        roboRemainingEnemiesSet(enemyCount - 1);
    }
    orderKey = roboBattleUnitSlot(robo);
    roboOrderClearKey(orderKey);
    battleSourceRecordRelease((BattleSourceRecord *) robo);
    publishEntryRecords();
}

extern const char gRoboDeadseqThinkName[];
extern const char gRoboDeadseqSourceFile[];
s32 battleCameraShotSet(s32, void *, void *, const char *, s32);
s32 sefEffectIsAlive(s32 effectHandle);
s32 xglWithinTolerance(float value, float reference, float tolerance);
void roboFaceCutInStart(BattleActor *actor, s32 motionIndex);
void roboDeadseqFinish(BattleActor *robo);

/* The death sequence of a player, a state machine: deadSeqState is the state (0 start, 1 wait, 2 motion watch).
 * deadSeqTimer is the sequence timer, advanced by the camera default scale every call. */
void roboDeadseqUpdatePlayer(BattleActor *robo)
{
    if (robo->deadSeqState == 0) {
        if (sefEffectIsAlive(robo->unk_230[1]) == 0) {
            roboScriptEnqueueRequest(gRoboDeadseqThinkName, 5, robo, 0, 0);
            battleActorSoundStart(robo, 8);
            robo->sequencePhase = 2;
            if (faceCutInsAllFree() != 0) {
                battleCameraShotSet(0x17, robo, roboBattleUnitGet(robo->targetSlot, gRoboDeadseqSourceFile, 0x81),
                              gRoboDeadseqSourceFile, 0x81);
                battleActorApplyPendingHalfTurn(robo);
                battleActorFaceHome(robo, 1);
                battleActorRequestSlotState(robo);
                roboFaceCutInStart(robo, (xglSRand() & 1) + 2);
            }
            robo->deadSeqState = 1;
        }
    } else if (robo->deadSeqState == 1) {
        if (faceCutInsAllFree() != 0) {
            battleActorReset(robo);
            roboDeadseqReleaseSlot(robo);
            robo->deadSeqState = 2;
        }
    } else if (robo->deadSeqState == 2) {
        if (xglWithinTolerance(robo->targetAlpha, robo->alpha, 0.05f) != 0) {
            roboDeadseqSetMotion(robo, 4);
            roboDeadseqFinish(robo);
        }
    }
    robo->deadSeqTimer += xglCameraGetFrameStep();
}

/* The death sequence of an enemy, by BattleActor.deadSeqState: start the think script, after 15 time units play the voice
 * and effect for the unit's motion flags and release its slot, after 50 set the last motion and finish. */
void roboDeadseqUpdateEnemy(BattleActor *robo)
{
    if (robo->deadSeqState == 0) {
        robo->sequencePhase = ROBO_DEADSEQ_PHASE_RUNNING;
        roboScriptEnqueueRequest(gRoboDeadseqThinkName, 5, robo, 0, 0);
        robo->deadSeqState = 1;
    } else if (robo->deadSeqState == 1) {
        if (robo->deadSeqTimer >= ROBO_DEADSEQ_ENEMY_EFFECT_TIME) {
            roboBattleUnitSlot(robo);
            if (ROBO_ACTOR_STATS(robo)->motionFlags & 0x01) {
                seStartDefaultVoice(0x2A);
                battleActorSpawnEvent(robo, robo, ROBO_EFFECT_CATEGORY, 0x0E);
            } else if (ROBO_ACTOR_STATS(robo)->motionFlags & 0x02) {
                seStartDefaultVoice(0x29);
                battleActorSpawnEvent(robo, robo, ROBO_EFFECT_CATEGORY, 0x0D);
            } else {
                seStartDefaultVoice(0x28);
                battleActorSpawnEvent(robo, robo, ROBO_EFFECT_CATEGORY, 0x0F);
            }
            vectorRowsZero(&robo->vectorRows);
            battleActorReset(robo);
            camShotIdle();
            roboDeadseqReleaseSlot(robo);
            robo->deadSeqState = 2;
        }
    } else if (robo->deadSeqState == 2) {
        if (robo->deadSeqTimer >= ROBO_DEADSEQ_ENEMY_FINISH_TIME) {
            roboDeadseqSetMotion(robo, 4);
            roboDeadseqFinish(robo);
            robo->deadSeqState = 3;
        }
    }
    robo->deadSeqTimer += xglCameraGetFrameStep();
}

extern const char gRoboDeadseqSkipFormat[48];
extern const float gRoboDeadseqKeyAFPosition[4];
extern const AlignedVector4 gDefaultSpringOffset;
/* Prototypes of the callees of roboDeadseqUpdateUnit that no header of this TU declares (declared from their asm). */
s32 roboKeyEntryValue(BattleActor *robo, s32 mode);
void roboFacingOffsetClear(void *state);
s32 entryStopWait(s32 mode);
void entryTeardown(void);
void roboEffectsCleanup(s32 active);
s32 roboAttackSeqIsStartReady(void);
s32 roboDeadseqAnyMotionFlagged(void);

/* Death sequence update of a unit (motion callback 3 of gRoboDeadseqCallbacks). State 0 starts the sequence, or skips it to
 * state 2 while another unit is in the 0x80 death; state 1 waits for the motion to end and releases the slot; state 2
 * holds. The timer advances on every update that does not return. */
void roboDeadseqUpdateUnit(BattleActor *robo) {
    AlignedVector4 fixedPosition;
    BattleActor *otherRobo;
    DoublewordAlignedVector4 *motionPosition;
    s32 battleSlotIndex;
    s32 currentState = robo->deadSeqState;
    s32 nextState;
    const DoublewordVector4 *fixedPositionTable;
    u64 positionLowWord;
    u64 positionHighWord;

    if (currentState == 0) {
        if (roboAttackSeqIsStartReady() == 0) {
            return;
        }
        if (sefEffectIsAlive(robo->unk_230[1]) != 0) {
            return;
        }
        if (roboDeadseqAnyMotionFlagged() != 0) {
            debugLogSourcePosition(gRoboDeadseqSourceFile, 0xEF, gRoboDeadseqSkipFormat, robo->name);
            roboDeadseqReleaseSlot(robo);
            roboDeadseqSetMotion(robo, 4);
            roboDeadseqFinish(robo);
            robo->deadSeqState = 2;
            return;
        }
        robo->sequencePhase = 2;
        roboEffectsCleanup(0);
        entryTeardown();
        letterboxOn();
        entryStopWait(0);
        battleActorFaceHome(robo, 1);
        if (robo->battleKey == 0xAF) {
            /* battleKey 0xAF: the position is set from gRoboDeadseqKeyAFPosition. */
            fixedPositionTable = (const DoublewordVector4 *) gRoboDeadseqKeyAFPosition;
            positionLowWord = fixedPositionTable->words[0];
            positionHighWord = fixedPositionTable->words[1];
            robo->actorFlags |= 8;
            ((u64 *) &fixedPosition)[0] = positionLowWord;
            ((u64 *) &fixedPosition)[1] = positionHighWord;
            battleActorSetPosition(robo, &fixedPosition);
            battleActorSetRotation(robo, &gDefaultSpringOffset);
            roboFacingOffsetClear(roboBattleStateBlockGet());
            motionPosition = &(robo->battleUnit != 0 ? robo->battleUnit->motionActor : 0)->position;
            motionPosition->x = fixedPosition.x;
            motionPosition->y = fixedPosition.y;
            motionPosition->z = fixedPosition.z;
        }
        for (battleSlotIndex = 0; battleSlotIndex < ROBO_BATTLE_UNIT_COUNT; battleSlotIndex++) {
            otherRobo = roboBattleUnitGet(battleSlotIndex, gRoboDeadseqSourceFile, 0x125);
            if (battleActorHasUnitHandle(otherRobo) != 0 && robo != otherRobo) {
                battleActorReset(otherRobo);
            }
        }
        roboScriptEnqueueRequest(gRoboDeadseqThinkName, 5, robo, 0, 0);
        if (xglWithinTolerance(robo->targetAlpha, 0.0f, 0.1f) != 0) {
            battleActorApplyModeFlags(robo, 3);
        }
        vectorRowsZero(&robo->vectorRows);
        battleActorSpawnEvent(robo, 0, roboKeyEntryValue(robo, 0), 10);
        battleActorSoundStart(robo, 8);
        battleActorStateSet(robo, 32, 0, 0);
        nextState = 1;
    } else if (currentState == 1 && robo->motionEnded != 0 && faceCutInsAllFree() != 0) {
        roboDeadseqReleaseSlot(robo);
        entryStopWait(1);
        letterboxOff();
        roboDeadseqSetMotion(robo, 4);
        roboDeadseqFinish(robo);
        nextState = 2;
    } else {
        robo->deadSeqTimer += xglCameraGetFrameStep();
        return;
    }
    robo->deadSeqState = nextState;
    robo->deadSeqTimer += xglCameraGetFrameStep();
}

/* Does nothing. */
void roboDeadseqNoop(void) {

}

/* Sets phase 3 (done) and flags the actor for removal (ROBO_ACTOR_FLAG_DEAD_SEQ_DONE). */
void roboDeadseqFinish(BattleActor *robo) {
    robo->sequencePhase = ROBO_DEADSEQ_PHASE_DONE;
    robo->actorFlags |= ROBO_ACTOR_FLAG_DEAD_SEQ_DONE;
}

/* True when no unit with a handle is in death sequence phase 1 or 2. */
s32 roboDeadseqNoneInProgress(void) {
    s32 battleSlotIndex;
    s32 noneInProgress;
    BattleActor *robo;

    noneInProgress = 1;
    for (battleSlotIndex = 0; battleSlotIndex < ROBO_BATTLE_UNIT_COUNT; battleSlotIndex++) {
        robo = roboBattleUnitGet(battleSlotIndex, gRoboDeadseqSourceFile, 0x173);
        if (battleActorHasUnitHandle(robo) != 0 && (u32) (robo->sequencePhase - ROBO_DEADSEQ_PHASE_STARTED) < 2) {
            noneInProgress = 0;
            break;
        }
    }
    return noneInProgress;
}

/* True when a unit with a handle is in phase 2 and its stats have motion flag 0x80. Called by roboDeadseqUpdateUnit to skip a second special death. */
s32 roboDeadseqAnyMotionFlagged(void) {
    s32 battleSlotIndex;
    s32 found;
    BattleActor *robo;
    BattleStats *actorStats;

    found = 0;
    for (battleSlotIndex = 0; battleSlotIndex < ROBO_BATTLE_UNIT_COUNT; battleSlotIndex++) {
        robo = roboBattleUnitGet(battleSlotIndex, gRoboDeadseqSourceFile, 0x185);
        if (battleActorHasUnitHandle(robo) != 0 && robo->sequencePhase == ROBO_DEADSEQ_PHASE_RUNNING) {
            actorStats = ROBO_ACTOR_STATS(robo);
            if (actorStats->motionFlags & 0x80) {
                found = 1;
                break;
            }
        }
    }
    return found;
}

extern void (* const gRoboDeadseqCallbacks[])(BattleActor *);

/* Sets the actor's callback to the motion gRoboDeadseqCallbacks[motionIndex]. */
void roboDeadseqSetMotion(BattleActor *robo, s32 motionIndex) {
    void (*callback)(BattleActor *);

    callback = gRoboDeadseqCallbacks[motionIndex];
    robo->callback = callback;
}

/* The death sequence update of a unit (the motion callback 3 of gRoboDeadseqCallbacks): deadSeqState 0 starts the sequence, * 1 waits for the motion to end and releases the slot, 2 holds; the timer advances on every update that does not return. */ void roboDeadseqUpdateUnit(BattleActor *robo);

const char gRoboDeadseqThinkName[8] = "think";

const char gRoboDeadseqSourceFile[24] = "robo_deadseq.euc.c";

/* JP: 同時発生のため特殊死亡をスキップ %s
 * EN: Skipping the special death because of a simultaneous occurrence %s */
const char gRoboDeadseqSkipFormat[48] = "\xc6" "\xb1" "\xbb" "\xfe" "\xc8" "\xaf" "\xc0" "\xb8" "\xa4" "\xce" "\xa4" "\xbf" "\xa4" "\xe1" "\xc6" "\xc3" "\xbc" "\xec" "\xbb" "\xe0" "\xcb" "\xb4" "\xa4" "\xf2" "\xa5" "\xb9" "\xa5" "\xad" "\xa5" "\xc3" "\xa5" "\xd7" " %s";

const float gRoboDeadseqKeyAFPosition[4] = {
    0.0f, -15.0f, -90.0f, 0.0f
};

void (* const gRoboDeadseqCallbacks[8])(BattleActor *) = {
    roboDeadseqReset,
    roboDeadseqUpdatePlayer,
    roboDeadseqUpdateEnemy,
    roboDeadseqUpdateUnit,
    roboDeadseqNoop
};
