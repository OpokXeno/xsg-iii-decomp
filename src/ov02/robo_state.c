/*
 * Original TU 95: 0x00ab4ab8..0x00ab6298 (28 functions)
 */
#include "common.h"
#include "main/assert_fail.h"
#include "main/xgl_pad.h"
#include "ov02/kaogura.h"
#include "ov02/robo.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_state.h"
#include "ov02/robo_attackseq.h"

typedef signed char s8;

typedef int s32;

typedef unsigned char u8;

typedef struct RoboBattleFlowState {
    s32 stateFrames;           /* 0x00 */
    s32 isStartState;          /* 0x04 */
    s32 isStartStateCopy;      /* 0x08 */
    const void *enterCallback; /* 0x0C */
    const void *leaveCallback; /* 0x10 */
    s32 flowPhase;             /* 0x14 */
    s32 flowSlots[3];          /* 0x18 */
    s32 active;                /* 0x24 */
    u8 unk_28[0x88];
} RoboBattleFlowState;

static RoboBattleFlowState gRoboBattleFlowState;

const s32 gRoboBonusLevelThresholds[4] = { 80, 95, 100, 0 };

const char gRoboBattleFlowSourceFile[24] = "robo_state.euc.c";

const char gRoboBonusLevelAssertMessage[24] = "1 <= nBonusLevel";

const char gRoboAnimaBonusFormat[24] = "%s ANIMA BONUS point:%d";

/* JP: 演出スキップ
 * EN: Effect skip */
const char gRoboEffectSkipText[16] = "\261\351\275\320\245\271\245\255\245\303\245\327";

/* Clears the battle flow block, activates it and sets the state to 0. */
void roboBattleFlowInit(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    extern void *memset(void *dest, s32 value, s32 size);

    memset(&gRoboBattleFlowState, 0, sizeof(RoboBattleFlowState));
    gRoboBattleFlowState.active = 1;
    roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x78);
    gRoboBattleFlowState.flowPhase = 0;
}

#include "ov02/robo_res.h"
#include "quadword.h"
#include "main/battle_shared.h"

/* Flow step: runs the enter callback, dispatches on the flow phase, then runs the leave callback and the
 * per-unit update for the flow. */
void roboBattleFlowStep(s32 voiceFlags) {
    extern s32 roboFlowPhaseGet(void);
    extern void roboBattleFlowResetSlots(void);
    extern void roboBattleFlowDeadWaitStart(void);
    extern void roboBattleFlowDeadWaitTick(void);
    extern void roboBattleFlowSelectEndState(void);
    extern void roboBattleFlowReserveUnits(void);
    extern void roboBattleFlowFinishAllUnits(void);
    extern s32 roboOrderAdvanceDefault(void);
    extern void roboBattleFlowEndTurnUnits(void);
    extern void roboBattleTurnBegin(void);
    extern void roboScriptRunThreads(void);
    extern void battleSourceCallbacksRun(void *slot);
    extern void battleMessageUpdateFlags(s32 flags);
    extern s32 roboOrderCursorKey(void);
    extern void queueExecuteCurrent(BattleActor * unit);
    extern void *roboBattleUnitGet(u32 unitId, const char *file, s32 line);
    RoboBattleFlowState *flow = &gRoboBattleFlowState;

    ((void (*)(void *)) flow->enterCallback)(flow);
    if (roboFlowPhaseGet() == 1) {
        roboBattleFlowResetSlots();
    }
    if (roboFlowPhaseGet() == 2) {
        roboBattleFlowDeadWaitStart();
    }
    if (roboFlowPhaseGet() == 3) {
        roboBattleFlowDeadWaitTick();
    }
    if (roboFlowPhaseGet() == 4) {
        roboBattleFlowSelectEndState();
    }
    ((void (*)(void *)) flow->leaveCallback)(flow);
    if (roboFlowPhaseGet() == 5) {
        roboBattleFlowReserveUnits();
    }
    if (roboFlowPhaseGet() == 6) {
        roboBattleFlowFinishAllUnits();
    }
    if (roboFlowPhaseGet() == 7) {
        if (flow->isStartState != 0) {
            if (roboOrderAdvanceDefault() != 0) {
                roboBattleFlowEndTurnUnits();
            }
            flow->flowPhase = 0;
            roboBattleTurnBegin();
        }
    }
    roboScriptRunThreads();
    if (roboFlowPhaseGet() == 0) {
        if (flow->isStartState != 0 && flow->active != 0) {
            battleSourceCallbacksRun(voiceFlags);
        } else {
            battleSourceCallbacksRun(flow->unk_28 + 8);
        }
    }
    battleMessageUpdateFlags(voiceFlags);
    if (flow->isStartStateCopy != 0) {
        queueExecuteCurrent(roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleFlowSourceFile, 193));
    }
}

/* Resets the music slots 0 and 1 and the sound playback when resetSound is set and leaves input inactive; otherwise
 * arms camera mode 1 for the current unit and makes the flow active, which enables pad input. */
void roboBattleFlowSetInputActive(s32 resetSound) {
    extern s32 roboOrderCursorKey();
    extern void *roboBattleUnitGet(u32 unitId, const char *file, s32 line);
    extern void faceCutInRelease(s32 slot);
    extern void faceCutInsReset(void);
    extern void battleCameraShotSet(s32 mode, BattleActor * actor, BattleActor * target, const char *file, s32 line);
    RoboBattleFlowState *flow = &gRoboBattleFlowState;
    BattleActor *actor;
    s32 unitId;

    unitId = roboOrderCursorKey();
    actor = roboBattleUnitGet(unitId, gRoboBattleFlowSourceFile, 201);
    if (resetSound != 0) {
        faceCutInRelease(0);
        faceCutInRelease(1);
        faceCutInsReset();
        flow->active = 0;
    } else {
        battleCameraShotSet(1, actor, roboBattleUnitGet(actor->targetSlot, gRoboBattleFlowSourceFile, 215),
                      gRoboBattleFlowSourceFile, 215);
        flow->active = 1;
    }
}

/* Does nothing. */
void roboBattleFlowStubEnter(void) {

}

/* Battle phase step 4D98: phase 0 releases the sound, phase 15 spends the Anima bonus of the units, then the phase counts up
 * (phase 20 on a skip request, phase 50 turns the battle begin, every call adds one). */
void roboBattleFlowAnimaBonusStep(s32 *flowStep) {
    extern unsigned short xglSRand(void);
    extern s32 roboStartModeGet(void);
    extern void roboBattleTurnBegin(void);
    extern void esBonusBannerShow(s32 bonusLevel);
    extern int roboParamCanStartMode(BattleActor * actor, s32 startActionMode);
    extern s32 roboModeCostGet(BattleActor * actor, s32 startActionMode);
    extern void roboParamAdjustCurrent(BattleActor * actor, s32 delta);
    extern void seReleaseIfReady(void);
    extern void publishEntryRecordsAndSync(void);
    extern s32 battleActorHasUnitHandle(BattleActor * actor);
    extern void *roboBattleUnitGet(u32 unitId, const char *file, s32 line);
    extern void battleCameraShotSet(s32 startActionMode, BattleActor * actor, BattleActor * targetActor, const char *file, s32 line);
    extern s32 roboBattleFlowSkipRequested(void);
    BattleActor *actor;
    BattleActor *targetActor;
    BattleUnit *battle;
    unsigned short roll;
    s32 maxModeNumber;
    s32 bonusLevel;
    s32 startActionMode;
    s32 cost;
    u32 secondaryCounter;
    s32 i;

    if (*flowStep == 0) {
        battleCameraShotSet(24, 0, 0, gRoboBattleFlowSourceFile, 232);
        seReleaseIfReady();
    }
    if (*flowStep == 15) {
        if ((gBattleRequest.battleFlags & 8) != 0) {
            maxModeNumber = 0;
            for (i = 0; i < 4; i++) {
                actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 245);
                if (battleActorHasUnitHandle(actor) != 0) {
                    battle = actor->battleUnit;
                    if (maxModeNumber < (battle != 0 ? battle->stats : 0)->modeNumber) {
                        maxModeNumber = (battle != 0 ? battle->stats : 0)->modeNumber;
                    }
                }
            }
            if (maxModeNumber > 0) {
                roll = xglSRand() % 100;
                bonusLevel = 1;
                if (roll >= gRoboBonusLevelThresholds[0]) {
                    bonusLevel = roll < gRoboBonusLevelThresholds[1] ? 2 : 3;
                }
                if (maxModeNumber < bonusLevel) {
                    bonusLevel = maxModeNumber;
                }
                if (bonusLevel <= 0) {
                    assertFailed(gRoboBonusLevelAssertMessage, gRoboBattleFlowSourceFile, 263);
                }
                esBonusBannerShow(bonusLevel);
                for (i = 0; i < 4; i++) {
                    targetActor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 269);
                    if (battleActorHasUnitHandle(targetActor) != 0) {
                        startActionMode = 3;
                        if (!roboParamCanStartMode(targetActor, 3)) {
                            startActionMode = 2;
                            if (!roboParamCanStartMode(targetActor, 2)) {
                                startActionMode = roboParamCanStartMode(targetActor, 1) != 0;
                            }
                        }
                        cost = roboModeCostGet(targetActor, (startActionMode + bonusLevel) < 4 ? (startActionMode + bonusLevel) : 3);
                        cost -= roboModeCostGet(targetActor, startActionMode);
                        debugLogSourcePosition(gRoboBattleFlowSourceFile, 286, gRoboAnimaBonusFormat,
                                      targetActor->name, cost);
                        roboParamAdjustCurrent(targetActor, cost);
                    }
                }
            }
        }
        secondaryCounter = roboStartModeGet();
        switch (secondaryCounter) {
        case 3:
            battleEntryStartDefault(stringTableEntryGet(58));
            break;
        case 1:
            battleEntryStartDefault(stringTableEntryGet(59));
            break;
        case 2:
            battleEntryStartDefault(stringTableEntryGet(60));
            break;
        }
        publishEntryRecordsAndSync();
    }
    if (*flowStep < 50) {
        if (*flowStep >= 20) {
            if (roboBattleFlowSkipRequested() != 0) {
                debugLogSourcePosition(gRoboBattleFlowSourceFile, 315, gRoboEffectSkipText);
                *flowStep = 50;
            }
        }
    } else {
        roboBattleTurnBegin();
    }
    (*flowStep)++;
}

s32 roboAttackSeqIsActive();

/* Sets the state to 0 while no attack sequence is active. */
void roboBattleFlowTraceAttackIdle(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    if (roboAttackSeqIsActive() == 0) {
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x14D);
    }
}

#include "ov02/robo_battle.h"

s32 roboOrderCursorKey();
s32 battleActorIsStateActive(BattleActor *actor);
s32 roboActorStartEntry(BattleActor *currentBattleUnit);

/* Finishes the current unit: clears its commands, runs roboActorStartEntry and sets the state to 0. */
void roboBattleFlowFinishUnit(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    BattleActor *currentBattleUnit;
    s32 currentUnitId;

    currentUnitId = roboOrderCursorKey();
    currentBattleUnit = roboBattleUnitGet(currentUnitId, gRoboBattleFlowSourceFile, 0x155);
    if (battleActorHasUnitHandle(currentBattleUnit) == 0) {
        assertFailed("RoboIsEnable(pRobo)", gRoboBattleFlowSourceFile, 0x157);
    }
    if (battleActorIsStateActive(currentBattleUnit) == 0) {
        return;
    }
    queueClearCommands(currentBattleUnit);
    roboActorStartEntry(currentBattleUnit);
    roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x15F);
}

/* Does nothing. */
void roboBattleFlowStubLeave(void) {

}

void roboBattleFlowAnimaBonusStep(s32 *phase);
void roboBattleFlowChargeNext(void);
void roboBattleFlowPlayerWin(s32 *phase);
void roboBattleFlowPlayerLose(s32 *phase);
void roboBattleFlowPlayerEscape(s32 *phase);
void roboBattleFlowSetScriptIfActive(void);
void roboBattleFlowSetScriptOnIdle(void);
void roboBattleFlowRunSeqSetScript(void);
void roboBattleFlowSetScriptOnFlag(void);
extern const char gRoboStateNameInput[];
extern const char gRoboStateNameBattleStart[];
extern const char gRoboStateNameAttackWait[];
extern const char gRoboStateNameMotionStandWait[];
extern const char gRoboStateNameWait[];
extern const char gRoboStateNameMotionStandNext[];
extern const char gRoboStateNameChargeNext[];
extern const char gRoboStateNameFadeCompleteNext[];
extern const char gRoboStateNameAttackFinalNext[];
extern const char gRoboStateNameKaoguraCompleteNext[];
extern const char gRoboStateNamePlayerWin[];
extern const char gRoboStateNamePlayerLose[];
extern const char gRoboStateNamePlayerEscape[];

/* JP: イベントにつなぐため演出スキップ
 * EN: Effect skip to connect to the next event */
const char gRoboEventEffectSkipText[40] = "\245\244\245\331\245\363\245\310\244\313\244\304\244\312\244\260\244\277\244\341\261\351\275\320\245\271\245\255\245\303\245\327";

/* JP: ユーザー入力による演出スキップ
 * EN: Effect skip by user input */
const char gRoboUserEffectSkipText[32] = "\245\346\241\274\245\266\241\274\306\376\316\317\244\313\244\350\244\353\261\351\275\320\245\271\245\255\245\303\245\327";

const float gRoboFlowEscapeKeys[4] = { 0.0f, 0.0f, 50.0f, -75.0f };

const float gRoboFlowAdvanceKeys[4] = { 0.0f, 0.0f, 75.0f, 75.0f };

const void *const gRoboBattleFlowStateTable[40] = {
    roboBattleFlowStubEnter, roboBattleFlowStubLeave, gRoboStateNameInput,
    roboBattleFlowAnimaBonusStep, roboBattleFlowStubLeave, gRoboStateNameBattleStart,
    roboBattleFlowTraceAttackIdle, roboBattleFlowStubLeave, gRoboStateNameAttackWait,
    roboBattleFlowFinishUnit, roboBattleFlowStubLeave, gRoboStateNameMotionStandWait,
    roboBattleFlowStubLeave, roboBattleFlowStubLeave, gRoboStateNameWait,
    roboBattleFlowSetScriptIfActive, roboBattleFlowStubLeave, gRoboStateNameMotionStandNext,
    roboBattleFlowChargeNext, roboBattleFlowStubLeave, gRoboStateNameChargeNext,
    roboBattleFlowSetScriptOnIdle, roboBattleFlowStubLeave, gRoboStateNameFadeCompleteNext,
    roboBattleFlowRunSeqSetScript, roboBattleFlowStubLeave, gRoboStateNameAttackFinalNext,
    roboBattleFlowSetScriptOnFlag, roboBattleFlowStubLeave, gRoboStateNameKaoguraCompleteNext,
    roboBattleFlowStubLeave, roboBattleFlowPlayerWin, gRoboStateNamePlayerWin,
    roboBattleFlowStubLeave, roboBattleFlowPlayerLose, gRoboStateNamePlayerLose,
    roboBattleFlowStubLeave, roboBattleFlowPlayerEscape, gRoboStateNamePlayerEscape,
    0
};

const char gRoboStateNamePlayerEscape[24] = "state_player_escape";

const char gRoboStateNamePlayerLose[24] = "state_player_lose";

const char gRoboStateNamePlayerWin[24] = "state_player_win";

const char gRoboStateNameKaoguraCompleteNext[32] = "state_kaogura_complete_next";

const char gRoboStateNameAttackFinalNext[24] = "state_attack_final_next";

const char gRoboStateNameFadeCompleteNext[32] = "state_fade_complete_next";

const char gRoboStateNameChargeNext[24] = "state_charge_next";

const char gRoboStateNameMotionStandNext[24] = "state_motion_stand_next";

const char gRoboStateNameWait[16] = "state_wait";

const char gRoboStateNameMotionStandWait[24] = "state_motion_stand_wait";

const char gRoboStateNameAttackWait[24] = "state_attack_wait";

const char gRoboStateNameBattleStart[24] = "state_battle_start";

const char gRoboStateNameInput[16] = "state_input";

const char gRoboStateAssertMessage[24] = "eState < RSTATE_NUM";

/* JP: 全員行動終了。リスト更新
 * EN: All units have finished acting. Updating the list. */
const char gRoboAllUnitsDoneText[32] = "\301\264\260\367\271\324\306\260\275\252\316\273\241\243\245\352\245\271\245\310\271\271\277\267";

const char gRoboReserveRequestFormat[16] = "reserver req %d";

extern s32 gRoboFlowPhase;

/* Sets the flow phase to 1 and the flow state to 0 while the current unit's state is active. */
void roboBattleFlowSetScriptIfActive(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);
    BattleActor *currentBattleUnit;
    s32 currentUnitId;

    currentUnitId = roboOrderCursorKey();
    currentBattleUnit = roboBattleUnitGet(currentUnitId, gRoboBattleFlowSourceFile, 0x16D);
    if (battleActorHasUnitHandle(currentBattleUnit) == 0) {
        assertFailed("RoboIsEnable(pRobo)", gRoboBattleFlowSourceFile, 0x16F);
    }
    if (battleActorIsStateActive(currentBattleUnit) != 0) {
        gRoboFlowPhase = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x173);
    }
}

/* Charge step: when the unit's effect flags (not motion flags) have bit 1, it pays the charge (EN to 0, HP restored,
 * statuses cleared); with bit 2 it clears flag 0x20000, sets the flow phase to 1 and returns to flow state 0. */
void roboBattleFlowChargeNext(void) {
    extern s32 roboOrderCursorKey(void);
    extern long long sefActorFlagsGet(struct XenoActor * actor);
    extern s32 roboParamGetScaledValue(BattleActor * actor);
    extern void actorOwnerHandleRelease(BattleActor * actor, s32 scaledValue, s32 zero, s32 one);
    extern void counterBlockIncrementCharge(void);
    extern void battleEpAddClamped(BattleActor * actor, s32 delta);
    extern void battleHpAddClamped(BattleActor * actor, s32 delta);
    extern void battleActorPostResetEvents(BattleActor * actor);
    extern s32 gRoboFlowPhase;
    BattleActor *actor;
    BattleStats *battleStats;
    s32 poolBonus;
    u64 effectFlags;
    s32 scaledValue;

    actor = roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleFlowSourceFile, 379);
    effectFlags =
        ((u64) (sefActorFlagsGet(actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0) << 0x20)) >> 0x20;
    if (effectFlags & 1) {
        if ((actor->actorFlags & 0x20000) == 0) {
            scaledValue = roboParamGetScaledValue(actor);
            actorOwnerHandleRelease(actor, scaledValue, 0, 1);
            counterBlockIncrementCharge();
            actor->battleUnit->targetingFlags |= 0x2000;
            battleStats = actor->battleUnit != 0 ? actor->battleUnit->stats : 0;
            battleEpAddClamped(actor, -battleStats->maxEp);
            battleHpAddClamped(actor, scaledValue);
            if (unitPoolBonusGet(actor->battleUnit, 13, 4, &poolBonus) != 0) {
                calcStatReset(actor->battleUnit, 0, -1);
                calcStatReset(actor->battleUnit, 1, -1);
                battleActorPostResetEvents(actor);
            }
            publishEntryRecords();
        }
    }
    if (effectFlags & 2) {
        actor->actorFlags &= ~0x20000;
        gRoboFlowPhase = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 421);
    }
}

s32 entryQueueHasItems();

/* Sets the flow phase to 1 and the flow state to 0 when the entry queue is empty. */
void roboBattleFlowSetScriptOnIdle(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    if (entryQueueHasItems() == 0) {
        gRoboFlowPhase = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x1AF);
    }
}

/* Ends the attack sequence, sets the movie script state to 1 and the flow state to 0. */
void roboBattleFlowRunSeqSetScript(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    roboAttackSeqEnd();
    gRoboFlowPhase = 1;
    roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x1BA);
}

/* Sets the flow phase to 1 and the flow state to 0 when no sound slot is busy. */
void roboBattleFlowSetScriptOnFlag(void) {
    extern void roboBattleFlowSetState(s32 level, const char *file, s32 line);

    if (faceCutInsAllFree() != 0) {
        gRoboFlowPhase = 1;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x1C3);
    }
}

/* Battle phase step: the first phase either asserts on the flag word or sets up the units; the later phases skip,
 * flush the entry queue or resume once the phase reaches 60, and every call counts the phase up. */
void roboBattleFlowPlayerWin(s32 *flowStep) {
    extern s32 roboBattleFlowSkipRequested(void);
    extern void roboEffectsCleanup(s32 active);
    extern void entryDrainThenTeardown(void);
    extern s32 roboOrderCursorKey(void);
    extern void *roboBattleUnitGet(u32 unitId, const char *file, s32 line);
    extern int roboCurrentIsPlayer(BattleActor * actor);
    extern s32 battleActorHasUnitHandle(BattleActor * actor);
    extern void battleCameraShotSet(s32 mode, BattleActor * actor, BattleActor * target, const char *file, s32 line);
    extern void battleActorSetPosition(BattleActor * actor, const Vector4 *src);
    extern void battleActorFaceHome(BattleActor * actor, s32 mode);
    extern void battleActorHide(BattleActor * actor);
    extern void battleActorApplyModeFlags(BattleActor * actor, s32 actionFlags);
    extern void battleActorStateSet(BattleActor * actor, s32 state, const char *file, s32 line);
    extern void entryQueueFlushDefault(void);
    extern void roboResumeRequest(s32 request);
    BattleActor *actor;
    Vector4 pos;
    s32 i;

    if (*flowStep == 0) {
        if ((gBattleRequest.battleFlags & 4) != 0) {
            debugLogSourcePosition(gRoboBattleFlowSourceFile, 463, gRoboEventEffectSkipText);
            *flowStep = 60;
        } else {
            roboEffectsCleanup(1);
            actor = 0;
            entryDrainThenTeardown();
            if (roboOrderCursorKey() != -1) {
                actor = roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleFlowSourceFile, 473);
                if (roboCurrentIsPlayer(actor) == 0) {
                    actor = 0;
                }
            }
            if (actor == 0) {
                for (i = 0; i < 13; i++) {
                    actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 482);
                    if (battleActorHasUnitHandle(actor) != 0) {
                        break;
                    }
                }
            }
            battleCameraShotSet(25, actor, 0, gRoboBattleFlowSourceFile, 489);
            for (i = 0; i < 4; i++) {
                actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 493);
                if (battleActorHasUnitHandle(actor) != 0) {
                    QuadwordCopy(&pos, &actor->homePosition);
                    pos.y = 0.0f;
                    battleActorStateReset(actor, 0);
                    battleActorSetPosition(actor, &pos);
                    battleActorFaceHome(actor, 1);
                    battleActorHide(actor);
                    battleActorApplyModeFlags(actor, 0);
                    battleActorStateSet(actor, 1, 0, 0);
                }
            }
        }
    } else if (*flowStep >= 30) {
        if (*flowStep < 40) {
            if (roboBattleFlowSkipRequested() != 0) {
                debugLogSourcePosition(gRoboBattleFlowSourceFile, 520, gRoboUserEffectSkipText);
                *flowStep = 60;
            }
        } else if (*flowStep < 60) {
            if (*flowStep == 50) {
                entryQueueFlushDefault();
            }
        } else {
            roboResumeRequest(1);
            roboBattleFlowSetState(4, gRoboBattleFlowSourceFile, 532);
        }
    }
    (*flowStep)++;
}

/* Battle phase step: the first phase activates the flow, drains the entries, picks the target and resets the units;
 * later phases count up to 60 and then resume and set state 4. */
void roboBattleFlowPlayerLose(s32 *flowStep) {
    extern void roboEffectsCleanup(s32 active);
    extern void entryDrainThenTeardown(void);
    extern s32 roboOrderCursorKey(void);
    extern void *roboBattleUnitGet(u32 unitId, const char *file, s32 line);
    extern s32 roboCurrentIsEnemy(BattleActor * actor);
    extern s32 battleActorHasUnitHandle(BattleActor * actor);
    extern void battleCameraShotSet(s32 mode, BattleActor * actor, BattleActor * target, const char *file, s32 line);
    extern void battleActorSetPosition(BattleActor * actor, const Vector4 *src);
    extern void battleActorFaceHome(BattleActor * actor, s32 mode);
    extern void battleActorHide(BattleActor * actor);
    extern void battleActorApplyModeFlags(BattleActor * actor, s32 actionFlags);
    extern void battleActorStateSet(BattleActor * actor, s32 state, const char *file, s32 line);
    extern void roboResumeRequest(s32 request);
    BattleActor *actor;
    Vector4 pos;
    s32 i;

    if (*flowStep == 0) {
        roboEffectsCleanup(1);
        actor = 0;
        entryDrainThenTeardown();
        if (roboOrderCursorKey() != -1) {
            actor = roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleFlowSourceFile, 551);
            if (roboCurrentIsEnemy(actor) == 0) {
                actor = 0;
            }
        }
        if (actor == 0) {
            for (i = 0; i < 13; i++) {
                actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 560);
                if (battleActorHasUnitHandle(actor) != 0) {
                    break;
                }
            }
        }
        battleCameraShotSet(26, actor, 0, gRoboBattleFlowSourceFile, 567);
        for (i = 4; i < 13; i++) {
            actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 571);
            if (battleActorHasUnitHandle(actor) != 0) {
                QuadwordCopy(&pos, &actor->homePosition);
                pos.y = 0.0f;
                battleActorStateReset(actor, 0);
                battleActorSetPosition(actor, &pos);
                battleActorFaceHome(actor, 1);
                battleActorHide(actor);
                battleActorApplyModeFlags(actor, 0);
                battleActorStateSet(actor, 1, 0, 0);
            }
        }
        (*flowStep)++;
    } else if (*flowStep < 60) {
        padGetPortData(0);
        (*flowStep)++;
    } else {
        roboResumeRequest(2);
        roboBattleFlowSetState(4, gRoboBattleFlowSourceFile, 598);
    }
}

/* Phase 0 drains the entry queue and starts the default entry, then sets up the four battle units; later phases step
 * the phase counter up to 30, then resume and set state 4. */
void roboBattleFlowPlayerEscape(s32 *flowStep) {
    extern void entryDrainThenTeardown(void);
    extern void roboResumeRequest(s32 request);
    BattleActor *actor;
    Vector4 homeCopy;
    s32 i;

    if (*flowStep == 0) {
        entryDrainThenTeardown();
        battleEntryStartDefault(stringTableEntryGet(40));
        for (i = 0; i < 4; i++) {
            actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 618);
            if (battleActorHasUnitHandle(actor) != 0) {
                battleActorApplyPendingHalfTurn(actor);
                QuadwordCopy(&homeCopy, &actor->homeRotation.vector);
                vectorRowsInit(&actor->vectorRows, gRoboFlowEscapeKeys, 2, &homeCopy, 1.0f);
                battleActorFaceHome(actor, 1);
                battleActorStateSet(actor, 34, 0, 0);
            }
        }
        *flowStep = 1;
    } else if (*flowStep < 30) {
        *flowStep = *flowStep + 1;
    } else {
        roboResumeRequest(3);
        roboBattleFlowSetState(4, gRoboBattleFlowSourceFile, 638);
    }
}

/* Pushes the party 75 units forward and resumes action 4: phase 0 gathers the four battle units, each unit with a
 * handle gets its pending half turn applied, its vector rows initialized and its dispatch mode set. Later phases step the phase counter up to 21, then resume and set state 4. */
void roboBattleFlowPlayerAdvance(s32 *flowStep) {
    extern void roboResumeRequest(s32 request);
    BattleActor *actor;
    Vector4 homeCopy;
    s32 i;

    if (*flowStep == 0) {
        for (i = 0; i < 4; i++) {
            actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 655);
            if (battleActorHasUnitHandle(actor) != 0) {
                battleActorApplyPendingHalfTurn(actor);
                QuadwordCopy(&homeCopy, &actor->homeRotation.vector);
                vectorRowsInit(&actor->vectorRows, gRoboFlowAdvanceKeys, 2, &homeCopy, 1.0f);
                battleActorFaceHome(actor, 1);
            }
        }
        *flowStep = 1;
    } else if (*flowStep < 21) {
        *flowStep = *flowStep + 1;
    } else {
        roboResumeRequest(4);
        roboBattleFlowSetState(4, gRoboBattleFlowSourceFile, 674);
    }
}

/* Sets the flow state: stores the table row of level (enter and leave callbacks) and clears the counter. The two
 * flags are set only for level 0. */
void roboBattleFlowSetState(s32 level, const char *file, s32 line) {
    RoboBattleFlowState *flow = &gRoboBattleFlowState;

    if ((unsigned int) level >= 13) {
        assertFailed(gRoboStateAssertMessage, gRoboBattleFlowSourceFile, 711);
    }
    flow->stateFrames = 0;
    flow->enterCallback = gRoboBattleFlowStateTable[level * 3];
    /* kept: the parenthesized [1] of the table row decides the emitted load (level * 3 + 1 is not STRICT). */
    flow->leaveCallback = (&gRoboBattleFlowStateTable[level * 3])[1];
    if (level == 0) {
        flow->isStartState = 1;
        flow->isStartStateCopy = 1;
    } else {
        flow->isStartState = 0;
        flow->isStartStateCopy = 0;
    }
}

/* Clears the 0x8000 flag of each battle unit, applies its pending half turn, then ends the turn. */
void roboBattleFlowEndTurnUnits(void) {
    extern void battleActiveRecordsRebuild(void);
    extern void roboUnitTableSerialBump(void);
    s32 i;
    BattleActor *actor;

    debugLogSourcePosition(gRoboBattleFlowSourceFile, 0x2E1, gRoboAllUnitsDoneText);
    for (i = 0; i < 13; i++) {
        actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 0x2E4);
        if (battleActorHasUnitHandle(actor) != 0) {
            actor->actorFlags &= ~0x8000;
            battleActorApplyPendingHalfTurn(actor);
        }
    }
    battleActiveRecordsRebuild();
    roboUnitTableSerialBump();
}

s32 padPressedAll(PadRecord *padPortData, s32 mask);

/* 1 when circle, cross, select or start is pressed on pad 0 (the skip buttons), else 0. */
s32 roboBattleFlowSkipRequested(void) {
    PadRecord *padPortData;
    s32 skipRequested;

    padPortData = padGetPortData(0);
    if ((padPressedAll(padPortData, PAD_CIRCLE) != 0) || (padPressedAll(padPortData, PAD_CROSS) != 0) || (padPressedAll(padPortData, PAD_SELECT) != 0) || (skipRequested = padPressedAll(padPortData, PAD_START), (skipRequested != 0))) {
        skipRequested = 1;
    }
    return skipRequested;
}

/* Clears the three flow slots and sets the flow phase to 2. */
void roboBattleFlowResetSlots(void) {
    extern void *memset(void *dest, s32 value, s32 size);
    RoboBattleFlowState *flow = &gRoboBattleFlowState;

    memset(flow->flowSlots, 0, sizeof(flow->flowSlots));
    flow->flowPhase = 2;
}

/* The battle flow block from +0x14 on, for the dead-seq wait of roboBattleFlowDeadSeqWait. */
typedef struct RoboBattleDeadWait {
    unsigned char unmodeled_00[0x14];
    s32 flowPhase;
    s32 waitPhase;
    BattleActor *waitActor;
    float waitTimer;
} RoboBattleDeadWait;

/* Starts the dead sequence wait for the current unit when no dead sequence is in progress. */
void roboBattleFlowDeadWaitStart(void) {
    extern s32 roboOrderCursorKey(void);
    extern s32 roboDeadseqNoneInProgress(void);
    extern s32 battleActorCountdownCheck(BattleActor * actor);
    extern void battleActorEndAction(BattleActor * actor);
    RoboBattleDeadWait *wait;
    BattleActor *actor;

    wait = (RoboBattleDeadWait *) &gRoboBattleFlowState;
    if (roboDeadseqNoneInProgress() != 0) {
        actor = roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleFlowSourceFile, 0x31D);
        if (roboOrderCursorKey() != -1) {
            battleActorEndAction(roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleFlowSourceFile, 0x321));
        }
        if (battleActorCountdownCheck(actor) != 0) {
            wait->waitPhase = 1;
            wait->waitActor = actor;
            wait->waitTimer = 50.0f;
            wait->flowPhase = 3;
        } else {
            gRoboBattleFlowState.flowPhase = 4;
        }
    }
}

/* Runs the dead-seq wait of the battle flow block: the timer shrinks by the camera scale, then the dead sequence starts. */
void roboBattleFlowDeadWaitTick(void) {
    extern float xglCameraGetFrameStep(void);
    extern s32 roboDeadseqNoneInProgress(void);
    extern void roboDeadseqStart(BattleActor * actor);
    RoboBattleDeadWait *wait;
    BattleActor *actor;
    float scale;
    float timer;

    wait = (RoboBattleDeadWait *) &gRoboBattleFlowState;
    if (wait->waitPhase == 1) {
        scale = xglCameraGetFrameStep();
        timer = wait->waitTimer - scale;
        wait->waitTimer = timer;
        if (timer <= 0.0f) {
            actor = wait->waitActor;
            if (ROBO_ACTOR_STATS(actor)->hp == 0) {
                roboDeadseqStart(actor);
            }
            wait->waitPhase = 2;
        }
    }
    if (wait->waitPhase == 2) {
        if (roboDeadseqNoneInProgress() != 0) {
            gRoboBattleFlowState.flowPhase = 4;
        }
    }
}

/* Starts the dead-seq wait for the units that have no pending record; the flagged units pick the next flow state. */
void roboBattleFlowSelectEndState(void) {
    extern void battleActorRetireDeadSeq(BattleActor * actor);
    extern void *roboBattleUnitGet(u32 battleSlotIndex, const char *callerFile, s32 callerLine);
    extern s32 gRoboFlowPhase;
    s32 i;
    s32 flaggedFront;
    s32 flaggedBack;
    BattleActor *actor;

    flaggedFront = 0;
    flaggedBack = 0;
    for (i = 0; i < 13; i++) {
        battleActorRetireDeadSeq(roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 0x359));
    }
    for (i = 0; i < 13; i++) {
        actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 0x35D);
        if ((*(u64 *) &actor->name & 0x40100000000ULL) == 0x100000000ULL) {
            if (i < 4) {
                flaggedFront = 1;
            } else {
                flaggedBack = 1;
            }
        }
    }
    if (flaggedFront == 0) {
        gRoboFlowPhase = 8;
        roboBattleFlowSetState(11, gRoboBattleFlowSourceFile, 0x371);
    } else if (flaggedBack == 0) {
        gRoboFlowPhase = 8;
        roboBattleFlowSetState(10, gRoboBattleFlowSourceFile, 0x37A);
    } else {
        gRoboFlowPhase = 5;
        roboBattleFlowSetState(0, gRoboBattleFlowSourceFile, 0x383);
    }
}

/* The battle unit's motion actor, at +0x2B4 of the BattleUnit the actor points to. */
typedef struct RoboBattleUnitMotion {
    unsigned char unmodeled_00[0x2B4];
    void *motionActor;
} RoboBattleUnitMotion;

/* Sorts the battle units with a motion actor into the front and back counters, then records the flagged units. */
void roboBattleFlowReserveUnits(void) {
    extern void roboSoftResetAllowClear(void);
    extern void battleSourceIdListClear(void);
    extern void *roboBattleUnitGet(u32 battleSlotIndex, const char *callerFile, s32 callerLine);
    extern void roboActorBindGameOverEntry(BattleActor * actor);
    extern void appendEntryRecord(void *record);
    extern void flushRecordList(void);
    extern void debugLogSourcePosition(const char *file, s32 line, const char *format, ...);
    extern const char gRoboReserveRequestFormat[];
    extern s32 gRoboFlowPhase;
    s32 i;
    s32 battleSlot;
    s32 remainingFront;
    s32 remainingBack;
    BattleActor *actor;

    roboSoftResetAllowClear();
    remainingFront = 3;
    remainingBack = 5;
    for (i = 0; i < 13; i++) {
        BattleActor *scanned;

        scanned = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 915);
        if (scanned != 0 && scanned->battleUnit != 0 &&
            ((RoboBattleUnitMotion *) scanned->battleUnit)->motionActor != 0) {
            if (i < 4) {
                remainingFront--;
            } else {
                remainingBack--;
            }
        }
    }
    battleSourceIdListClear();
    i = 0;
    for (;;) {
        if (i >= 4) {
            break;
        }
        actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 931);
        battleSlot = i;
        i++;
        if (remainingFront <= 0) {
            break;
        }
        if ((*(unsigned long long *) &actor->name & 0x40300000000ULL) == 0x100000000ULL) {
            remainingFront--;
            debugLogSourcePosition(gRoboBattleFlowSourceFile, 938, gRoboReserveRequestFormat, battleSlot);
            roboActorBindGameOverEntry(actor);
            appendEntryRecord(actor);
        }
    }
    i = 4;
    while (i < 13) {
        actor = roboBattleUnitGet(i, gRoboBattleFlowSourceFile, 948);
        battleSlot = i;
        i++;
        if (remainingBack <= 0) {
            break;
        }
        if ((*(unsigned long long *) &actor->name & 0x40300000000ULL) == 0x100000000ULL) {
            remainingBack--;
            debugLogSourcePosition(gRoboBattleFlowSourceFile, 955, gRoboReserveRequestFormat, battleSlot);
            roboActorBindGameOverEntry(actor);
            appendEntryRecord(actor);
        }
    }
    flushRecordList();
    gRoboFlowPhase = 6;
}

void roboSoftResetAllowSet();
s32 RgDispModelIsBusy();

/* Once the display model is idle, reserves every battle unit, marks the battle ended and sets the flow
 * phase to 7 (kept: the state value is the original's). */
void roboBattleFlowFinishAllUnits(void) {
    s32 unitId;
    BattleActor *battleUnit;

    if (RgDispModelIsBusy() == 0) {
        for (unitId = 0; unitId < ROBO_BATTLE_UNIT_COUNT; unitId++) {
            battleUnit = roboBattleUnitGet(unitId, gRoboBattleFlowSourceFile, 0x3D2);
            roboBattleReserveReplace(battleUnit);
        }
        roboSoftResetAllowSet();
        gRoboFlowPhase = 7;
    }
}

/* The flow phase: the after-action phase of the flow record. */
s32 roboFlowPhaseGet(void) {
    return gRoboFlowPhase;
}

s32 roboFlowPhaseGet(void);

/* 1 when the flow phase is 0 (no after-action phase is running). */
s32 roboFlowPhaseIsIdle(void) {
    return roboFlowPhaseGet() == 0;
}
