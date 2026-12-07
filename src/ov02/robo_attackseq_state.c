/*
 * OV02 original TU 78: 0x00aa7890..0x00aab628 (43 functions)
 */
#include "common.h"
#include "quadword.h"
#include "main/assert_fail.h"
#include "ov02/robo_param.h"
#include "ov02/calc_hit.h"
#include "ov02/battle_data_records.h"
#include "ov02/movescript.h"
#include "ov02/robo.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_menu.h"
#include "ov02/robo_res.h"
#include "ov02/sound_effect.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_battle.h"
#include "ov02/battle_text.h"
#include "main/sefEffectRuntime.h"
#include "main/xgl_matrix_stack.h"
#include "main/xgl_pad.h"
#include "ov02/kaogura.h"
#include "ov02/robo_order.h"
#include "main/runtime.h"

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/battleMode.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);
void scSampleEnableSet();
extern const char gRoboSourceFile[];

const char gRoboSourceFile[32] = "robo_attackseq_state.euc.c";

void roboRecordShowActors(void);

/* Moves actor to its home position at its current height and the unit in the slot of actor->targetSlot to that unit's
 * own home position, then submits the queued command (type 0). */
void roboCommandSubmitFromHome(BattleActor *actor) {
    extern void roboCommandSubmit();
    RoboCommandInfo commandInfo;
    Vector4 position;
    BattleActor *otherActor;
    s32 techNumber;
    CombatCommand *tech;
    s32 queueAtStart;

    otherActor = (BattleActor *) roboBattleUnitGet(actor->targetSlot, gRoboSourceFile, 0x88);
    techNumber = queueGetTechNumber(actor, queueGetCurrent(actor));
    queueAtStart = queueIsAtStart(actor);
    tech = roboTechGet(techNumber);
    QuadwordCopy(&position, &actor->homePosition);
    position.y = actor->position.y;
    battleActorSetPosition(actor, &position);
    battleActorSetPosition(otherActor, &otherActor->homePosition);
    queueGetCommandInfo(actor, queueGetCurrent(actor), &commandInfo);
    queueAdvance(actor);
    roboCommandSubmit(0, actor, otherActor, tech, commandInfo.name, 0, 0, queueAtStart, 1);
    scSampleEnableSet();
    roboRecordShowActors();
}

/* The two words ahead of the pending command, cleared together. The do/while is a codegen device: written as plain
 * statements (or as a static inline function) the scheduler lets the restore of ra move ahead of the stores:
 * roboAttackSeqBeginEvasion differs by 3 words and roboAttackSeqBeginCounter by 4. */
#define ROBO_ATTACK_SEQ_CLEAR_PENDING(seq) \
    do { \
        (seq)->pendingCount = 0; \
        (seq)->pendingHandle = 0; \
    } while (0)

/* Submits the queued command of commandUnit as kind 1: its current queue entry is looked up, advanced and sent to
 * roboCommandSubmit with the unit handle of the unit at its unitIndex. */
void roboCommandSubmitQueued(BattleActor *commandUnit) {
    extern void roboCommandSubmit();
    RoboCommandInfo commandInfo;
    s32 techNumber;
    CombatCommand *tech;
    s32 queueAtStart;
    void *unitHandle;
    s32 queueIndex;
    s32 queueIndexAgain;

    unitHandle = roboBattleUnitGet(commandUnit->targetSlot, gRoboSourceFile, 0xA7);
    queueIndex = queueGetCurrent(commandUnit);
    techNumber = queueGetTechNumber(commandUnit, queueIndex);
    queueAtStart = queueIsAtStart(commandUnit);
    tech = roboTechGet(techNumber);
    queueIndexAgain = queueGetCurrent(commandUnit);
    queueGetCommandInfo(commandUnit, queueIndexAgain, &commandInfo);
    queueAdvance(commandUnit);
    roboCommandSubmit(1, commandUnit, unitHandle, tech, commandInfo.name, 0, 0, queueAtStart, 0);
    scSampleEnableSet();
    roboRecordShowActors();
}

s32 roboKeySpecialTechGet(BattleActor *, s32);

/* Submits the action of paramIndex (kind 2) through its action entry; a missing entry is an assert. */
void roboCommandSubmitLookup(BattleActor *commandUnit, s32 paramIndex) {
    extern s32 roboCommandSubmit(s32, void *, s32, s32, char *, s32, s32, s32, s32);
    char *submitExtra;
    void *unitHandle;
    s32 keyRecord;
    void *actionHandle;

    unitHandle = roboBattleUnitGet(commandUnit->targetSlot, gRoboSourceFile, 0xBC);
    keyRecord = roboKeySpecialTechGet(commandUnit, paramIndex);
    submitExtra = battleSpecialEntryTextGet(keyRecord, 0);
    actionHandle = battleSpecialEntryGet(keyRecord);
    if (actionHandle == 0) {
        assertFailed("pSpec", gRoboSourceFile, 0xC1);
    }
    queueAdvance(commandUnit);
    roboCommandSubmit(2, commandUnit, unitHandle, actionHandle, submitExtra, 0, keyRecord, 0, 0);
}

/* Submits the battle slot of commandTargetIndex (kind 3); a missing slot is an assert. */
void roboCommandSubmitSlot(BattleActor *commandUnit) {
    extern s32 roboCommandSubmit(s32, void *, s32, void *, char *, s32, s32, s32, s32);
    CombatCommand *battleSlot;
    char *submitExtra;
    void *unitHandle;

    unitHandle = roboBattleUnitGet(commandUnit->secondarySlot, gRoboSourceFile, 0xCB);
    battleSlot = battleItemRecordGet(commandUnit->commandTargetIndex);
    submitExtra = battleItemRecordTextGet(commandUnit->commandTargetIndex, 0);
    if (battleSlot == 0) {
        assertFailed("pItem", gRoboSourceFile, 0xCF);
    }
    queueAdvance(commandUnit);
    roboCommandSubmit(3, commandUnit, unitHandle, battleSlot, submitExtra, commandUnit->commandTargetIndex, 0, 0, 0);
    roboRecordShowActors();
}

/* Handler that does nothing. */
void roboEmptyCallback(void) {
}

/* Status callback that reports no status. */
s32 roboStatusNone(void) {
    return 0;
}

#include "main/xc_decode.h"

/* Starts a new command record in the session's attacker table: the count and the target count are cleared, the
 * command enters as the first attacker (the index is the count read back and incremented), and the attacker's
 * fields are written from the arguments and the actor's unit. */
void combatSessionBeginCommand(BattleActor *actor, CombatCommand *tech, s32 commandId) {
    CombatSession *session;
    Combatant *attacker;

    session = battleRecordBlockGet();
    session->count = 0;
    session->targetCount = 0;
    attacker = &session->attackers[session->count++];
    attacker->commandId = commandId;
    attacker->command = tech;
    attacker->unit = (BattleUnit *) actor->battleUnit;
}

/* Appends the actor's battle unit to the record block's actor list unless it is already there, and points the unit's
 * stats at the block's first entry. */
void roboRecordAddActor(BattleActor *actor) {
    CombatSession *recordBlock;
    Combatant *mainEntry;
    BattleStats *battleStats;
    CombatTarget *actorSlot;
    s32 i;

    recordBlock = battleRecordBlockGet();
    mainEntry = recordBlock->attackers;
    roboBattleActorFindByUnit(mainEntry->unit);
    for (i = 0; i < recordBlock->targetCount; i++) {
        if (recordBlock->targets[i].unit == actor->battleUnit) {
            return;
        }
    }
    battleStats = actor->battleUnit->stats;
    actorSlot = &recordBlock->targets[recordBlock->targetCount++];
    battleStats->mainEntryLink = (int) mainEntry->command;
    actorSlot->unit = actor->battleUnit;
    actorSlot->accumulated = 0;
    battleStats->mainEntryUnit = (int) mainEntry->unit;
}

/* 1 when the target of the session evades the attack (the evasion roll). */
s32 roboSessionTargetEvades(void) {
    CombatSession *battleRecordBlock;
    battleRecordBlock = battleRecordBlockGet();
    return combatSessionTargetEvades(battleRecordBlock) != 0;
}

/* 1 when the target of the session can counter (the counter roll). */
s32 roboSessionCanCounter(void) {
    CombatSession *battleRecordBlock;
    battleRecordBlock = battleRecordBlockGet();
    return combatSessionCanCounter(battleRecordBlock) != 0;
}

void roboAttackSeqBeginEvasion(void);

/* Clears the 0x10 bytes at +0x230 of every record actor that has a unit handle, hands the record entries and each actor
 * slot to battleUnitSetValueByKind, and posts the next record state once the primary one is ready. */
void roboRecordApplyActors(void) {
    CombatSession *recordBlock;
    Combatant *entries;
    BattleActor *actor;
    s32 i;

    roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    /* Held in a local from here: recordBlock->attackers at the call differs by 15 words. */
    entries = recordBlock->attackers;
    for (i = 0; i < recordBlock->targetCount; i++) {
        actor = roboBattleActorFindByUnit(recordBlock->targets[i].unit);
        if (battleActorHasUnitHandle(actor) != 0) {
            memset(actor->unk_230, 0, sizeof(actor->unk_230));
        }
    }
    for (i = 0; i < recordBlock->targetCount; i++) {
        battleUnitSetValueByKind(entries, &recordBlock->targets[i]);
    }
    if (roboSessionTargetEvades() != 0) {
        roboAttackSeqBeginEvasion();
    }
}

/* CombatCommand.flags bit: no combination attack roll or step for this tech. */
#define ROBO_TECH_FLAG_NO_COMBINATION 0x08
/* String table entries announcing one and two further attackers of a combination attack. */
#define ROBO_COMBINATION_TEXT_ONE 0x3D
#define ROBO_COMBINATION_TEXT_TWO 0x3E

void roboAttackSeqSaveStats(void);
void roboAttackSeqSelectState(s32, s32, const char *, s32);

/* Once the queue of the target is used up, rolls the chance of a combination attack (the original calls the attack count
 * nAttackerNum and the attack done nAttackerCurrent). A won roll announces one or two further attackers;
 * while some remain, the units' saved stats are overridden before the first and state 5 is selected. */
void roboAttackSeqUpdateCombination(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;
    BattleActor *battleActor;
    s32 exhausted;
    s32 chance;
    s32 i;
    unsigned short roll;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    exhausted = queueIsExhausted(attackSeq->leadAttacker);
    if (recordBlock->phase != 0 || exhausted == 0) {
        return;
    }
    /* Two ifs: one `||` condition merges the two byte loads into one halfword test (4 words shorter). */
    if (attackSeq->tech->kind != 0) {
        return;
    }
    if ((attackSeq->tech->flags & ROBO_TECH_FLAG_NO_COMBINATION) != 0) {
        return;
    }
    if (attackSeq->combinationState == 0) {
        roll = xglSRand() % 100;
        roboCombinationChanceGet(attackSeq->attackActor, &chance);
        if (roll < chance && attackSeq->attackerCount >= 2) {
            /* The call is written in both branches: with the text index in a local and one call after them 10 words
             * differ. */
            if (ROBO_ACTOR_STATS(attackSeq->attackActor)->activeMode > 0 && attackSeq->attackerCount == 3) {
                attackSeq->combinationState = 2;
                attackSeq->combinationAttackersGranted = 2;
                battleEntryStartDefault(stringTableEntryGet(ROBO_COMBINATION_TEXT_TWO));
            } else {
                attackSeq->combinationState = 2;
                attackSeq->combinationAttackersGranted = 1;
                battleEntryStartDefault(stringTableEntryGet(ROBO_COMBINATION_TEXT_ONE));
            }
        } else {
            attackSeq->combinationState = 1;
            attackSeq->startDelayFrames = 10;
        }
    }
    if (attackSeq->combinationState == 2) {
        if (attackSeq->attackerCurrent < attackSeq->combinationAttackersGranted) {
            if (attackSeq->attackerCurrent == 0) {
                roboAttackSeqSaveStats();
                for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
                    battleActor = roboBattleUnitGet(i, gRoboSourceFile, 0x1E3);
                    if (battleActorHasUnitHandle(battleActor) != 0) {
                        if (i >= 0 && i < ROBO_BATTLE_PLAYER_COUNT) {
                            ROBO_ACTOR_STATS(battleActor)->hitRate = 99;
                        } else {
                            ROBO_ACTOR_STATS(battleActor)->evadeRate = 0;
                        }
                    }
                }
            }
            roboAttackSeqSelectState(5, 0, gRoboSourceFile, 0x1F2);
        } else {
            attackSeq->startDelayFrames = 10;
        }
    }
}

/* Gap below which two actors are near. */
#define ROBO_NEAR_DISTANCE 30.0f
/* Frames the idle counter runs before the start buttons (circle, cross) are polled. */
#define ROBO_IDLE_INPUT_FRAMES 0x14
/* roboActorsHaveHeightGap: the low actor must be below ROBO_GROUND_HEIGHT, and the high actor at least
 * ROBO_ABOVE_HEIGHT above it. */
#define ROBO_GROUND_HEIGHT 4.0f
#define ROBO_ABOVE_HEIGHT 10.0f

s32 roboActorsHaveHeightGap(BattleActor *lowActor, BattleActor *highActor) {
    if (roboMapIsAirField(roboBattleStateBlockGet()) != 0) {
        return 0;
    }
    if (lowActor->position.y >= ROBO_GROUND_HEIGHT) {
        return 0;
    }
    if (highActor->position.y - lowActor->position.y < ROBO_ABOVE_HEIGHT) {
        return 0;
    }
    return 1;
}

/* Starts the evasion script of the target: marks the target script pending and the session phase 3. */
void roboAttackSeqBeginEvasion(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;
    s32 slotFlags;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    slotFlags = recordBlock->targets[0].kindWord;
    attackSeq->targetScriptPending = 1;
    recordBlock->phase = 3;
    recordBlock->targets[0].kindWord = slotFlags & 0xFF00;
    attackSeq->combinationState = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 category);

void roboAttackSeqApplyParams(void) {
    RoboAttackSeq *attackSeq;
    BattleActor *requestTarget;
    s32 category;

    attackSeq = roboAttackSeqGetState();
    requestTarget = attackSeq->requestTarget;
    category = moveScriptCategoryGet(attackSeq->categoryBit);
    roboAttackSeqStartMoveScript(requestTarget, category);
}

/* Starts a new command record in the session's attacker table: the count and the target count are cleared, the * command enters as the first attacker (the index is the count read back and incremented), and the attacker's * fields are written from the arguments and the actor's unit. */
void combatSessionBeginCommand(BattleActor *actor, CombatCommand *tech, s32 commandId);
void roboBattleClearMode(void);
void roboAttackSeqSetupFlags(BattleActor *firstActor, BattleActor *secondActor, CombatCommand *slotCommand);
/* Places the actors of the attack at the start of the sequence, in the frame of the attack matrix (turned half a circle when the * attacker is an enemy). The class flags of the running tech select the layout: the targets at their home positions, or the * attacker and the request target facing each other (the distance between them follows the unit percents and, without * fixedDistance, the move distance). */
void roboAttackSeqPlaceActors(s32 fixedDistance);

/* Starts the queued attack with the roles exchanged: the request target becomes the attack actor and the previous
 * attack actor the new request target; both are reset and sent the attack start, and the battle entry is started with
 * actionFlags. */
static inline void roboAttackSeqStartSwapped(s32 actionFlags) {
    RoboAttackSeq *attackSeq;
    BattleActor *requestTarget;
    BattleActor *previousActor;
    s32 commandId;
    s32 techNumber;
    CombatCommand *tech;
    RoboCommandInfo commandInfo;

    attackSeq = roboAttackSeqGetState();
    commandId = roboCommandWeaponFirstGet(attackSeq->requestTarget);
    techNumber = queueGetTechNumber(attackSeq->requestTarget, commandId);
    tech = roboTechGet(techNumber);
    requestTarget = attackSeq->requestTarget;
    previousActor = attackSeq->attackActor;
    roboBattleClearMode();
    combatSessionBeginCommand(requestTarget, tech, 0);
    roboRecordAddActor(previousActor);
    battleActorStateReset(requestTarget, &previousActor->position);
    battleActorStateReset(previousActor, &requestTarget->position);
    roboRecordApplyActors();
    queueGetCommandInfo(requestTarget, commandId, &commandInfo);
    attackSeq->attackActor = requestTarget;
    attackSeq->tech = tech;
    attackSeq->attackName = commandInfo.name;
    attackSeq->requestTarget = previousActor;
    attackSeq->unk_20 = 0;
    attackSeq->moveDistance = 0.0f;
    battleActorStateSet(requestTarget, 1, 0, 0);
    battleActorStateSet(previousActor, 1, 0, 0);
    roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
    roboAttackSeqPlaceActors(1);
    seStartDefaultVoice(0x23);
    battleEntryStartWithMode(commandInfo.name, attackSeq->attackActor, actionFlags);
}

void roboAttackSeqStartSwappedFlagsOne(void) {
    roboAttackSeqStartSwapped(1);
}

/* Starts the counter: marks the attack start pending and the session phase 2. */
void roboAttackSeqBeginCounter(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    recordBlock->phase = 2;
    attackSeq->combinationState = 1;
    attackSeq->attackStartPending = 1;
    ROBO_ATTACK_SEQ_CLEAR_PENDING(attackSeq);
}

void roboAttackSeqStartSwappedFlagsTwo(void) {
    roboAttackSeqStartSwapped(2);
}

void sefRequestInitAttached(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);
s32 roboKeyEntryValue(BattleActor *actor, CombatCommand *tech);

/* Spawns the effect of an attack from actor to target: the request takes both motion actors, the attack's effect
 * group, the actor's members and the target's percent. targetSlot->kindWord (+0x10) selects the request flags. */
void roboAttackSpawnEffect(BattleActor *actor, BattleActor *targetActor, CombatCommand *tech, CombatTarget *targetSlot) {
    SefSpawnRequest spawnRequest;

    if (targetActor == 0) {
        assertFailed("pDefender", gRoboSourceFile, 0x29F);
    }
    sefRequestInitAttached(&spawnRequest);
    spawnRequest.sourceActor = actor->battleUnit != 0 ? (s32) actor->battleUnit->motionActor : 0;
    spawnRequest.target = targetActor->battleUnit != 0 ? (s32) targetActor->battleUnit->motionActor : 0;
    spawnRequest.effectKey = (roboKeyEntryValue(actor, tech) << 0xC) | tech->eventId;
    spawnRequest.children[0] = (s32) actor->members[0];
    spawnRequest.children[1] = (s32) actor->members[1];
    spawnRequest.children[2] = (s32) actor->members[3];
    spawnRequest.spawnCounter = ROBO_ACTOR_STATS(targetActor)->percent / 2;
    if ((targetSlot->kindWord & 0xFF) == 0) {
        spawnRequest.unk_3A &= 0xFF00;
    } else {
        /* Plain form: spawnRequest.unk_3A & 0xFF00 written into both unk_3A stores; the original keeps that value in one
         * register, so the masked high byte is a named local (the plain form differed by 3 words). */
        unsigned short upper = spawnRequest.unk_3A & 0xFF00;
        spawnRequest.unk_3A = upper | 1;
        spawnRequest.unk_3C = (spawnRequest.unk_3C & 0xF000) | (tech->element & 0xFFFE);
        if (((targetSlot->kindWord >> 8) & 2) != 0) {
            spawnRequest.unk_3A = upper | 0x201;
        }
    }
    targetActor->unk_230[1] = sefSpawnEffectFromRequest(&spawnRequest);
}

const char gRoboAttackSeqTecAssertText[16] = "pAS->pTec";

const char gRoboAttackSeqZeroText[8] = "0";

/* JP: %s 未対応アトリビュート pDef->hitAtr 0x%X
 * EN: %s: unsupported attribute pDef->hitAtr 0x%X */
const char gRoboAttackSeqUnsupportedAtrFormat[48] = "%s \xcc" "\xa4" "\xc2" "\xd0" "\xb1" "\xfe" "\xa5" "\xa2" "\xa5" "\xc8" "\xa5" "\xea" "\xa5" "\xd3" "\xa5" "\xe5" "\xa1" "\xbc" "\xa5" "\xc8" " pDef->hitAtr 0x%X";

/* JP: %s スーパーノックバック scale:%f
 * EN: %s: super knockback scale:%f */
const char gRoboAttackSeqSuperKnockbackFormat[40] = "%s \xa5" "\xb9" "\xa1" "\xbc" "\xa5" "\xd1" "\xa1" "\xbc" "\xa5" "\xce" "\xa5" "\xc3" "\xa5" "\xaf" "\xa5" "\xd0" "\xa5" "\xc3" "\xa5" "\xaf" " scale:%f";

const char gRoboAttackSeqThinkName[8] = "think";

/* JP: %s ノックバック禁止技 scale:%f
 * EN: %s: knockback-prohibited move scale:%f */
const char gRoboAttackSeqNoKnockbackFormat[32] = "%s \xa5" "\xce" "\xa5" "\xc3" "\xa5" "\xaf" "\xa5" "\xd0" "\xa5" "\xc3" "\xa5" "\xaf" "\xb6" "\xd8" "\xbb" "\xdf" "\xb5" "\xbb" " scale:%f";

const f32 gRoboLookKeys[3][2] = {
    { 0.0f, 0.0f },
    { 5.0f, 3.5f },
    { 10.0f, 5.0f },
};

const f32 gRoboAttackSeqOffsetVector[4] = {
    0.0f, 0.0f, -40.0f, 1.0f,
};

const char gRoboAttackSeqAttackerCountAssertText[48] = "pAS->nAttackerCurrent + 1 < pAS->nAttackerNum";

void roboAttackSeqDamageHit(BattleActor *actor, BattleActor *other, BattleActor *partner, Combatant *attackerRecord, CombatTarget *target);
s32 actorOwnerHandleRelease(BattleActor *actor, s32 result, s32 mode, s32 flag);
void battleActorPostEndEvent(BattleActor *actor);
void requestOwnerMode1(BattleActor *actor);

/* Applies one target's hit of the running attack: counts it on the actor and on the attack (both clamped to 999), plays the
 * voices of the tech's element bits, dispatches on the hit kind (1 runs roboAttackSeqDamageHit, 2 releases the owner) and asks for
 * owner mode 1 when the target's stats match the tech's stat mask. */
void roboAttackSeqApplyHit(BattleActor *actor, CombatTarget *tgt) {
    RoboAttackSeq *attackSeq;
    CombatSession *session;
    Combatant *firstAttacker;
    BattleActor *attacker;
    BattleActor *target;

    attackSeq = roboAttackSeqGetState();
    session = battleRecordBlockGet();
    firstAttacker = &session->attackers[0];
    attacker = attackSeq->attackActor;
    target = attackSeq->leadAttacker;
    if ((tgt->kindWord >> 8) & 2) {
        actor->unk_240 = 1;
    } else {
        actor->unk_240 += 1;
        if (actor->unk_240 >= 1000) {
            actor->unk_240 = 999;
        }
        attackSeq->pendingCount += 1;
        if (attackSeq->pendingCount >= 1000) {
            attackSeq->pendingCount = 999;
        }
    }
    tgt->unit->stats->unk_D8 = actor->unk_240;
    battleUnitSetValueByKindSecondary(firstAttacker, tgt);
    if (attackSeq->tech == 0) {
        assertFailed(gRoboAttackSeqTecAssertText, gRoboSourceFile, 0x2E1);
    }
    if (attackSeq->tech->actionKind == 8) {
        battleActorPostEndEvent(actor);
    }
    if (attackSeq->tech->element & 2) {
        seStartDefaultVoice(0x2C);
    }
    if (attackSeq->tech->element & 4) {
        seStartDefaultVoice(0x2D);
    }
    if (attackSeq->tech->element & 8) {
        seStartDefaultVoice(0x2E);
    }
    if (attackSeq->tech->element & 0x10) {
        seStartDefaultVoice(0x2F);
    }
    switch (tgt->kindWord & 0xFF) {
    case 1:
        roboAttackSeqDamageHit(actor, attacker, target, firstAttacker, tgt);
        break;
    case 2:
        if ((tgt->kindWord >> 8) & 1) {
            actorOwnerHandleRelease(actor, tgt->result, 2, 1);
        } else if ((tgt->kindWord >> 8) & 2) {
            actorOwnerHandleRelease(actor, tgt->result, 4, 1);
        } else {
            actorOwnerHandleRelease(actor, tgt->result, 0, 1);
        }
        publishEntryRecords();
        break;
    default:
        assertWarnFormatted(gRoboAttackSeqZeroText, gRoboSourceFile, 0x301, gRoboAttackSeqUnsupportedAtrFormat,
                      actor->name, tgt->kindWord & 0xFF);
        break;
    }
    if (tgt->unit->stats->unk_24 & attackSeq->tech->statMask) {
        requestOwnerMode1(actor);
    }
}

float xglWrapAngleSigned(float angle);
s32 sefActorFlagsGet(struct XenoActor *);
void roboParamAddAnimaPoints(BattleActor *, s32, s32);
s32 roboUnitTblIndexFind(BattleActor *);
void roboTargetStartVectorRows(BattleActor *, BattleActor *, f32);
s32 roboSessionCanCounter(void);
void battleActorDamageNumberSubmit(BattleActor *, s32, s32, s32, s32, s32, s32);
void roboScriptEnqueueRequest(const char *, s32, BattleActor *, s32, s32);

/* Reacts to a hit of kind 1 on actor: adds the damage to the attack's pending total, gives the partner anima points when both
 * actors are on the same side, starts the actor's hit state (chosen by the kind bits and by whether other is within a quarter
 * turn of it), then prints the message and starts the other actor's vector rows. */
void roboAttackSeqDamageHit(BattleActor *actor, BattleActor *other, BattleActor *partner, Combatant *attackerRecord,
                   CombatTarget *target) {
    RoboAttackSeq *attackSeq;
    struct XenoActor *motionActor;
    s32 kindHitModeTwo;
    s32 kindHitModeFour;
    s32 superKnockback;
    s32 techNoKnockback;
    s32 partnerIsPlayer;
    s32 animaAmount;
    s32 hitMode;
    s32 isWithinQuarterTurn;
    s32 otherTableRow;
    f32 knockbackScale;

    attackSeq = roboAttackSeqGetState();
    kindHitModeFour = (target->kindWord >> 9) & 1;
    kindHitModeTwo = (target->kindWord >> 8) & 1;
    motionActor = 0;
    if (actor->battleUnit != 0) {
        motionActor = actor->battleUnit->motionActor;
    }
    superKnockback = (u32) (((u64) sefActorFlagsGet(motionActor) << 0x20) >> 0x26) & 1;
    techNoKnockback = (attackSeq->tech->moveFlags & 0x80) != 0;
    attackSeq->pendingHandle += target->result;
    partnerIsPlayer = roboCurrentIsPlayer(partner);
    if (partnerIsPlayer == roboCurrentIsPlayer(other)) {
        animaAmount = target->result < 0 ? -target->result : target->result;
        roboParamAddAnimaPoints(partner, animaAmount, attackSeq->combinationState == 2);
    }
    hitMode = 0;
    if (kindHitModeTwo) {
        hitMode = 2;
    } else if (kindHitModeFour) {
        hitMode = 4;
    }
    battleActorDamageNumberSubmit(actor, hitMode, attackSeq->pendingHandle, actor->unk_240, *(s32 *) attackSeq->unmodeled_48,
                  target->result, target->unk_1C);
    *(s32 *) attackSeq->unmodeled_48 = 1;
    publishEntryRecords();
    if ((u8) target->kindWord == 1) {
        isWithinQuarterTurn = 1;
        if (other != 0 &&
            !(__builtin_fabsf(xglWrapAngleSigned(other->rotation.y - actor->rotation.y)) >= 1.5707964f)) {
            isWithinQuarterTurn = 0;
        }
        if (kindHitModeFour) {
            battleActorStateSet(actor, 4, 0, 0);
            battleActorSoundStart(actor, 2);
        } else if (isWithinQuarterTurn) {
            if (!kindHitModeTwo && !superKnockback) {
                battleActorStateSet(actor, 29, 0, 0);
                battleActorSoundStart(actor, 4);
            } else {
                battleActorStateSet(actor, 30, 0, 0);
                battleActorSoundStart(actor, 5);
                seStartDefaultVoice(43);
            }
        } else {
            battleActorStateSet(actor, 31, 0, 0);
            battleActorSoundStart(actor, 5);
        }
        if (superKnockback) {
            knockbackScale = 4.0f;
            debugLogSourcePosition(gRoboSourceFile, 849, gRoboAttackSeqSuperKnockbackFormat, other->name,
                          knockbackScale);
        } else {
            if (kindHitModeFour && actor->unk_230[0] != 0) {
                knockbackScale = 0.5f;
            } else if (kindHitModeTwo && actor->unk_230[0] != 0) {
                knockbackScale = 1.5f;
            } else {
                knockbackScale = 1.0f;
            }
        }
        if (actor->unk_230[0] != 0) {
            otherTableRow = roboUnitTblIndexFind(other);
            roboScriptEnqueueRequest(gRoboAttackSeqThinkName, 2, actor, otherTableRow, (s32) attackSeq->tech);
        }
        if (techNoKnockback != 0) {
            debugLogSourcePosition(gRoboSourceFile, 866, gRoboAttackSeqNoKnockbackFormat, other->name, knockbackScale);
        } else {
            roboTargetStartVectorRows(other, actor, knockbackScale);
        }
        if (roboSessionCanCounter() != 0) {
            roboAttackSeqBeginCounter();
        }
    }
}

/* Three (time, value) key pairs handed to vectorRowsInit. */
extern const f32 gRoboLookKeys[3][2];

/* Starts the vector rows of target along the attacker-to-target look direction and turns target to the reverse of it,
 * flipped back when it already faces within a quarter turn of it. */
void roboTargetStartVectorRows(BattleActor *attacker, BattleActor *targetActor, f32 scale) {
    Vector4 look;
    Vector4 rotation;

    xglVectorLookRotation(&look, &attacker->position, &targetActor->position);
    vectorRowsInit(&targetActor->vectorRows, gRoboLookKeys, 3, &look, scale);
    rotation.x = 0.0f;
    rotation.y = look.y + PI_F;
    rotation.z = 0.0f;
    rotation.w = 1.0f;
    if (__builtin_fabsf(xglWrapAngleSigned(targetActor->targetRotation.y - look.y)) < HALF_PI_F) {
        rotation.y += PI_F;
    }
    battleActorSetRotation(targetActor, &rotation);
}

s32 roboEffectsCleanup(s32);

void roboBattleClearMode(void) {
    roboEffectsCleanup(0);
}

float xglPointLengthXZ(Vector4 *from, Vector4 *to);

/* Returns whether the gap between the two actors, less both radii (percent / 100), is below ROBO_NEAR_DISTANCE. */
s32 roboActorsAreNear(BattleActor *firstActor, BattleActor *secondActor) {
    f32 distance;

    distance = xglPointLengthXZ(&firstActor->position, &secondActor->position);
    return distance
        - (ROBO_ACTOR_STATS(firstActor)->percent / 100.0f
           + ROBO_ACTOR_STATS(secondActor)->percent / 100.0f)
        < ROBO_NEAR_DISTANCE;
}

void roboAttackSeqResetPending(void) {
    RoboAttackSeq *attackSeq;

    attackSeq = roboAttackSeqGetState();
    queueClearCommands(attackSeq->leadAttacker);
    attackSeq->pendingCount = 0;
    attackSeq->pendingHandle = 0;
}

/* Places the actors of the attack at the start of the sequence, in the frame of the attack matrix (turned half a circle for an
 * enemy attacker). The class flags of the running tech choose the layout: the targets at their home positions, or the attacker
 * and the request target facing each other at a distance from the unit percents (the move distance without fixedDistance). */
void roboAttackSeqPlaceActors(s32 fixedDistance) {
    RoboAttackSeq *attackSeq;
    CombatSession *session;
    Matrix4 matrix;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    session = battleRecordBlockGet();
    xglMatrixStackUnit();
    if (roboCurrentIsEnemy(attackSeq->attackActor) != 0) {
        xglMatrixStackRotY(PI_F);
    }
    xglMatrixStackSave(matrix);
    if ((attackSeq->tech->flags & 8) != 0) {
        if ((attackSeq->tech->flags & 1) != 0) {
            f32 height = attackSeq->attackActor->position.y;
            if (attackSeq->tech->kind == 4) {
                height = 30.0f;
            }
            for (i = 0; i < session->targetCount; i++) {
                BattleActor *actor = roboBattleActorFindByUnit(session->targets[i].unit);
                DoublewordVector4 position = {{actor->homePosition.x, height, actor->homePosition.z, 1.0f}};
                DoublewordVector4 rotation = {{0.0f, actor->homeRotation.vector.y, 0.0f, 1.0f}};
                battleActorSetPosition(actor, &position.vector);
                battleActorSetRotation(actor, &rotation.vector);
            }
        } else if ((attackSeq->tech->flags & 2) != 0) {
            DoublewordVector4 position = {{0.0f, attackSeq->attackActor->position.y, 40.0f, 1.0f}};
            DoublewordVector4 rotation = {{0.0f, attackSeq->attackActor->homeRotation.vector.y, 0.0f, 1.0f}};
            if (attackSeq->tech->kind == 4) {
                position.vector.y = 30.0f;
            }
            xglVectorMulMat(&position.vector, matrix, &position.vector);
            battleActorSetPosition(attackSeq->attackActor, &position.vector);
            battleActorSetRotation(attackSeq->attackActor, &rotation.vector);
            for (i = 0; i < session->targetCount; i++) {
                BattleActor *actor = roboBattleActorFindByUnit(session->targets[i].unit);
                DoublewordVector4 targetPosition = {
                    {actor->homePosition.x, position.vector.y, actor->homePosition.z, 1.0f}};
                DoublewordVector4 targetRotation = {{0.0f, actor->homeRotation.vector.y, 0.0f, 1.0f}};
                battleActorSetPosition(actor, &targetPosition.vector);
                battleActorSetRotation(actor, &targetRotation.vector);
            }
        }
    } else if ((attackSeq->tech->flags & 4) != 0) {
        for (i = 0; i < session->targetCount; i++) {
            BattleActor *actor = roboBattleActorFindByUnit(session->targets[i].unit);
            DoublewordVector4 position = {{actor->position.x, actor->position.y, actor->position.z, 1.0f}};
            DoublewordVector4 rotation = {{0.0f, actor->homeRotation.vector.y, 0.0f, 1.0f}};
            if (attackSeq->tech->kind == 4) {
                actor->position.y = 30.0f;
            }
            xglVectorMulMat(&position.vector, matrix, &position.vector);
            battleActorSetPosition(actor, &position.vector);
            battleActorSetRotation(actor, &rotation.vector);
        }
    } else if ((attackSeq->tech->flags & 1) != 0) {
        for (i = 0; i < session->targetCount; i++) {
            BattleActor *actor = roboBattleActorFindByUnit(session->targets[i].unit);
            DoublewordVector4 position = {{actor->position.x, actor->position.y, actor->position.z, 1.0f}};
            DoublewordVector4 rotation = {{0.0f, actor->homeRotation.vector.y, 0.0f, 1.0f}};
            if (attackSeq->tech->kind == 4) {
                actor->position.y = 30.0f;
            }
            xglVectorMulMat(&position.vector, matrix, &position.vector);
            battleActorSetPosition(actor, &position.vector);
            battleActorSetRotation(actor, &rotation.vector);
        }
    } else if ((attackSeq->tech->flags & 2) != 0) {
        DoublewordVector4 attackerPosition = {{0.0f, attackSeq->attackActor->position.y, 0.0f, 1.0f}};
        DoublewordVector4 attackerRotation = {
            {0.0f, attackSeq->attackActor->homeRotation.vector.y, 0.0f, 1.0f}};
        DoublewordVector4 requestPosition = {{0.0f, attackSeq->requestTarget->position.y, 0.0f, 1.0f}};
        DoublewordVector4 requestRotation = {
            {0.0f, attackSeq->requestTarget->homeRotation.vector.y, 0.0f, 1.0f}};
        f32 distance;

        if (fixedDistance != 0) {
            distance = attackSeq->attackActor->distanceMargin +
                       ROBO_ACTOR_STATS(attackSeq->requestTarget)->percent / 100.0f;
            attackerPosition.vector.y = requestPosition.vector.y;
        } else {
            distance = ROBO_ACTOR_STATS(attackSeq->attackActor)->percent / 100.0f + attackSeq->moveDistance +
                       ROBO_ACTOR_STATS(attackSeq->requestTarget)->percent / 100.0f;
        }
        attackerPosition.vector.z = distance * 0.5f;
        requestPosition.vector.z = -distance * 0.5f;
        if (attackSeq->tech->kind == 4) {
            requestPosition.vector.y = 30.0f;
            attackerPosition.vector.y = 30.0f;
        }
        xglVectorMulMat(&attackerPosition.vector, matrix, &attackerPosition.vector);
        battleActorSetPosition(attackSeq->attackActor, &attackerPosition.vector);
        battleActorSetRotation(attackSeq->attackActor, &attackerRotation.vector);
        xglVectorMulMat(&requestPosition.vector, matrix, &requestPosition.vector);
        battleActorSetPosition(attackSeq->requestTarget, &requestPosition.vector);
        battleActorSetRotation(attackSeq->requestTarget, &requestRotation.vector);
    }
    attackSeq->keyRangeResetRequested = 1;
}

s32 roboActorTableRelease(void) {
    CombatSession *actorTable;
    BattleActor *mainActor;
    CombatTarget *actorSlot;
    BattleActor *actor;
    BattleUnitSide *slotUnit;
    s32 loopCount;
    s32 actorCount;

    loopCount = 0;
    actorTable = battleRecordBlockGet();
    mainActor = roboBattleActorFindByUnit(actorTable->attackers[0].unit);
    battleActorStateSet(mainActor, 1, 0, 0);
    battleActorRequestSlotState(mainActor);
    actorCount = actorTable->targetCount;
    if (actorCount > 0) {
        actorSlot = actorTable->targets;
        do {
            slotUnit = actorSlot->unit;
            actorSlot += 1;
            loopCount += 1;
            actor = roboBattleActorFindByUnit(slotUnit);
            battleActorStateSet(actor, 1, 0, 0);
            battleActorRequestSlotState(actor);
            actorCount = actorTable->targetCount;
            actorCount = loopCount < actorCount;
        } while (actorCount != 0);
    }
    return actorCount;
}

/* Only fetches the attack sequence block and does nothing with it; it deactivates nothing. */
void roboAttackSeqPoll(void) {
    roboAttackSeqGetState();
}

s32 xglCdReadQueuedCount(s32);
void roboSoftResetAllowClear(void);
void roboSoftResetAllowSet(void);
void battleCameraShotSet(s32 mode, BattleActor *actor, BattleActor *other, const char *file, s32 line);
void battleActorFinishEntry(BattleActor *actor);
void roboParamApplyId(BattleActor *actor, s32 id);
void battleActorHandleCommand(BattleActor *actor, CombatCommand *command);

/* Plays one battle-record attack (idleFrames 0 to 30): at 0 it loads the entry's data files and sets the actors up, at 10 and 20
 * it waits for the queued CD reads and the sound, at 30 it finishes the entry, applies the command to the attacker, spawns the
 * effect on every target with a handle and selects state 4. */
void roboAttackSeqPlayActionEntry(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *session;
    CombatCommand *actionEntry;
    CombatTarget *targetWalker;
    CombatTarget *targetCursor;
    BattleActor *actor;
    s32 dma[5];
    s32 dmaAddress;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    session = battleRecordBlockGet();
    actionEntry = battleSpecialEntryGet(*(s32 *) attackSeq->unmodeled_74);
    if (attackSeq->idleFrames == 0) {
        dmaAddress = *(s32 *) attackSeq->unmodeled_74;
        xcBlockClear((XcLoadCommand *) dma);
        dmaAddress = dmaAddress + 0x30100AC;
        dma[1] = dmaAddress;
        dma[2] = 0x980000;
        dma[0] = 0;
        dma[3] = 0;
        dma[4] = 0;
        xcLoadFile((XcLoadCommand *) dma);
        if (actionEntry->templateId != 0) {
            dmaAddress = weaponModelFileKeyGet(actionEntry->templateId);
            xcBlockClear((XcLoadCommand *) dma);
            dma[1] = dmaAddress;
            dma[2] = 0xA19000;
            dma[0] = 0;
            dma[3] = 0;
            dma[4] = 0;
            xcLoadFile((XcLoadCommand *) dma);
        }
        roboSoftResetAllowClear();
        roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
        roboRecordShowActors();
        roboAttackSeqPlaceActors(0);
        if (battleActorIsStateActive(attackSeq->attackActor) == 0) {
            battleActorStateSet(attackSeq->attackActor, 1, 0, 0);
        }
        battleCameraShotSet(15, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 1183);
        attackSeq->idleFrames = 10;
    }
    if (attackSeq->idleFrames == 10) {
        if (xglCdReadQueuedCount(0) == 0) {
            battleActorAttachActionPayload(attackSeq->attackActor, *(s32 *) attackSeq->unmodeled_74);
            attackSeq->idleFrames = 20;
        }
    }
    if (attackSeq->idleFrames == 20) {
        if (seReleaseIfReady() != 0) {
            attackSeq->idleFrames = 30;
        }
    }
    if (attackSeq->idleFrames != 30) {
        return;
    }
    roboSoftResetAllowSet();
    battleActorFinishEntry(attackSeq->attackActor);
    publishEntryRecords();
    battleEntryStartWithMode(attackSeq->attackName, attackSeq->attackActor, 0);
    roboParamApplyId(attackSeq->attackActor, *(s32 *) attackSeq->unmodeled_74);
    battleActorHandleCommand(attackSeq->attackActor, attackSeq->tech);
    if (actionEntry->templateId != 0) {
        roboActorMountWeapon(attackSeq->attackActor, 3);
    }
    attackSeq->startRequested = 0;
    battleActorStateSet(attackSeq->attackActor, 27, 0, 0);
    battleActorRequestSlotState(attackSeq->attackActor);
    i = 0;
    if (session->targetCount > 0) {
        targetWalker = session->targets;
        targetCursor = session->targets;
        do {
            actor = roboBattleActorFindByUnit(targetCursor->unit);
            if (battleActorHasUnitHandle(actor) != 0) {
                battleActorStateSet(actor, 1, 0, 0);
                battleActorRequestSlotState(actor);
                roboAttackSpawnEffect(attackSeq->attackActor, actor, attackSeq->tech, targetWalker);
            }
            targetWalker++;
            targetCursor++;
            i++;
        } while (i < session->targetCount);
    }
    roboAttackSeqSelectState(4, 0, gRoboSourceFile, 1262);
}

s32 xglCdReadQueuedCount(s32);
s32 seReleaseIfReady(void);
void roboExtEffectPayloadLoad(void);
void roboSoftResetAllowSet();
s32 battleActorIsStateActive(BattleActor *actor);

/* Second start stage of the attack (idleFrames 0 to 30): at 0 it announces the attack and loads the attacker's action model,
 * at 10 and 20 it waits for the queued CD reads and the sound, at 30 it sets up the flags, spawns the effects on the targets
 * with a handle and selects state 6 for a command of kind 3 with id 26, else state 4. */
void roboAttackSeqStartEffects(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *combatSession;
    Combatant *firstAttacker;
    BattleActor *targetActor;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    battleItemRecordGet(attackSeq->attackActor->commandTargetIndex);
    if (attackSeq->idleFrames == 0) {
        battleCameraShotSet(0x13, attackSeq->attackActor,
                      roboBattleUnitGet(attackSeq->attackActor->secondarySlot, gRoboSourceFile, 0x4FB),
                      gRoboSourceFile, 0x4FB);
        battleEntryStartWithMode(attackSeq->attackName, attackSeq->attackActor, 0);
        battleActorStateSet(attackSeq->attackActor, 5, 0, 0);
        actionModelLoad(4, attackSeq->attackActor->commandTargetIndex);
        roboSoftResetAllowClear();
        attackSeq->idleFrames = 10;
    }
    if (attackSeq->idleFrames == 10) {
        if (xglCdReadQueuedCount(0) == 0) {
            roboExtEffectPayloadLoad();
            attackSeq->idleFrames = 20;
        }
    }
    if (attackSeq->idleFrames == 20) {
        if (seReleaseIfReady() != 0) {
            attackSeq->idleFrames = 30;
        }
    }
    if (attackSeq->idleFrames == 30 && battleActorIsStateActive(attackSeq->attackActor) != 0) {
        combatSession = battleRecordBlockGet();
        roboSoftResetAllowSet();
        roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
        roboAttackSeqPlaceActors(0);
        if (attackSeq->tech->flags & 8) {
            battleCameraShotSet(0x15, attackSeq->attackActor,
                          roboBattleUnitGet(attackSeq->attackActor->secondarySlot, gRoboSourceFile, 0x527),
                          gRoboSourceFile, 0x527);
        } else {
            battleCameraShotSet(0x14, attackSeq->attackActor,
                          roboBattleUnitGet(attackSeq->attackActor->secondarySlot, gRoboSourceFile, 0x529),
                          gRoboSourceFile, 0x529);
        }
        attackSeq->startRequested = 0;
        battleActorHandleCommand(attackSeq->attackActor, attackSeq->tech);
        for (i = 0; i < combatSession->targetCount; i++) {
            targetActor = roboBattleActorFindByUnit(combatSession->targets[i].unit);
            if (battleActorHasUnitHandle(targetActor) != 0) {
                roboAttackSpawnEffect(attackSeq->attackActor, targetActor, attackSeq->tech,
                                      &combatSession->targets[i]);
            }
        }
        firstAttacker = &combatSession->attackers[0];
        if (firstAttacker->command->kind == 3 && firstAttacker->commandId == 26) {
            roboAttackSeqSelectState(6, 0, gRoboSourceFile, 0x53E);
        } else {
            roboAttackSeqSelectState(4, 0, gRoboSourceFile, 0x540);
        }
    }
}

#include "vu0_macro.h"

void roboAttackSeqStartAttackerScript(void);
void moveScriptEndAttack(MoveScriptPlayer *pPl);
s32 moveScriptIsAttackEndDue(MoveScriptPlayer *pPl);
s32 filterCutInIdle(void);
void roboFaceCutInStart(s32, s32);
s32 faceCutInIsFinished(s32 soundSlotNumber, s32 timerLimit);

/* Drives the attack's motion stages (idleFrames 0 to 0x32, then the swapped stages 0x64 to 0x12C): it starts the attacker's
 * move script, waits for the motion and the script end, and at 0x32 sets the attacker's state from the tech's code, applies the
 * command, spawns the effects on the targets and selects state 4 (or starts the next round). */
void roboAttackSeqUpdateMotion(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *combatSession;
    BattleActor *targetActor;
    s32 motionPhase;
    CombatTarget *targetCursor;
    s32 i;
    s32 attackFlags;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->idleFrames == 0) {
        roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
        battleEntryStartWithMode(attackSeq->attackName, attackSeq->attackActor, 0);
        if ((attackSeq->tech->flags & 0xD) != 0) {
            attackSeq->idleFrames = 0x32;
            roboAttackSeqPlaceActors(0);
            roboActorTableRelease();
        } else {
            roboAttackSeqPlaceActors(attackSeq->attackFlags & 0x4);
            attackFlags = attackSeq->attackFlags;
            if ((attackFlags & 0x1) == 0) {
                if ((attackFlags & 0x4) != 0) {
                    attackSeq->idleFrames = 0x32;
                } else {
                    if (attackSeq->moveSelectBit3 != 0) {
                        battleCameraShotSet(0x6, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile,
                                      0x56E);
                    } else {
                        battleCameraShotSet(0x4, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile,
                                      0x571);
                    }
                    if (attackSeq->unk_20 != 0) {
                        battleActorStateSet(attackSeq->attackActor, 0x6, 0, 0);
                        battleActorRequestSlotState(attackSeq->attackActor);
                        attackSeq->idleFrames = 0x9;
                    } else {
                        roboActorTableRelease();
                        roboAttackSeqStartAttackerScript();
                        attackSeq->idleFrames = 0xB;
                    }
                }
            } else {
                if ((attackFlags & 0x4) != 0) {
                    battleCameraShotSet(0x3, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile,
                                  0x586);
                } else if (attackSeq->moveSelectBit3 != 0) {
                    battleCameraShotSet(0x5, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile,
                                  0x589);
                } else {
                    battleCameraShotSet(0x2, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile,
                                  0x58C);
                }
                battleActorStateSet(attackSeq->attackActor, 0x1, 0, 0);
                battleActorRequestSlotState(attackSeq->attackActor);
                roboActorTableRelease();
                roboAttackSeqStartAttackerScript();
                attackSeq->idleFrames = 0xB;
            }
        }
    }
    if (attackSeq->idleFrames == 0x9) {
        if (attackSeq->attackActor->motionEnded != 0) {
            roboAttackSeqStartAttackerScript();
            attackSeq->idleFrames = 0xB;
        }
    }
    if (attackSeq->idleFrames == 0xB) {
        if (moveScriptIsAttackEndDue(&attackSeq->attackActor->moveScript)) {
            moveScriptEndAttack(&attackSeq->attackActor->moveScript);
            attackSeq->idleFrames = 0x32;
        }
    }
    if (attackSeq->idleFrames == 0x64) {
        roboAttackSeqStartSwappedFlagsTwo();
        battleCameraShotSet(0x9, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 0x5B7);
        attackSeq->idleFrames = 0x12C;
    }
    if (attackSeq->idleFrames == 0xC8) {
        roboAttackSeqStartSwappedFlagsOne();
        battleCameraShotSet(0x9, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 0x5C1);
        attackSeq->idleFrames = 0x12C;
    }
    if (attackSeq->idleFrames == 0x12C) {
        if (filterCutInIdle()) {
            attackSeq->idleFrames = 0x32;
        }
    }
    if (attackSeq->idleFrames != 0x32) {
        return;
    }
    combatSession = battleRecordBlockGet();
    attackSeq->startRequested = 0;
    if ((attackSeq->tech->flags & 0x8) != 0) {
        battleCameraShotSet(0xB, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 0x5D9);
        battleActorStateSet(attackSeq->attackActor, attackSeq->tech->code, 0, 0);
    } else if ((attackSeq->attackFlags & 0x1) == 0) {
        battleCameraShotSet(0x9, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 0x5E4);
        battleActorStateSet(attackSeq->attackActor, attackSeq->tech->code - 7, 0, 0);
        battleActorRequestSlotState(attackSeq->requestTarget);
    } else {
        motionPhase = attackSeq->tech->code;
        attackSeq->attackActor->facesScriptTarget = 1;
        if (roboActorsHaveHeightGap(attackSeq->attackActor, attackSeq->requestTarget)) {
            battleCameraShotSet(0x8, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 0x5F6);
        }
        battleActorStateSet(attackSeq->attackActor, motionPhase, 0, 0);
    }
    i = 0;
    battleActorHandleCommand(attackSeq->attackActor, attackSeq->tech);
    if (combatSession->targetCount > 0) {
        targetCursor = combatSession->targets;
        for (; i < combatSession->targetCount; i++) {
            targetActor = roboBattleActorFindByUnit(targetCursor->unit);
            if (battleActorHasUnitHandle(targetActor)) {
                roboAttackSpawnEffect(attackSeq->attackActor, targetActor, attackSeq->tech, &combatSession->targets[i]);
            }
            targetCursor++;
        }
    }
    if (attackSeq->attackerCurrent > 0) {
        roboAttackSeqStart(((BattleActor **) &attackSeq->categoryBit)[attackSeq->attackerCurrent]);
    }
    roboAttackSeqSelectState(0x4, 0, gRoboSourceFile, 0x611);
}

void roboAttackSeqApplyHit(BattleActor *actor, CombatTarget *tgt);
s32 roboAttackSeqIsStartReady(void);
void roboAttackSeqSetState(BattleActor *, s32);

/* Runs the target stages of the attack: idleFrames 0 waits for the request target's script, 5 for its move script to end, and
 * 10 starts each target's move script, combination attack or dead sequence, then waits for the start and selects state 3 or 0. */
void roboAttackSeqUpdateTargets(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *record;
    BattleActor *attackActor;
    BattleActor *targetActor;
    BattleActor *requestTargetActor;
    BattleStats *unitBattleStats;
    u64 attackerMotionFlags;
    u64 targetMotionFlags;
    u64 requestMotionFlags;
    s32 i;
    s32 suspended;
    s32 exhausted;
    s32 category;
    s32 enabled;
    s32 targetHp;
    struct XenoActor *actorMotion;

    attackSeq = roboAttackSeqGetState();
    attackActor = attackSeq->attackActor;
    actorMotion = 0;
    if (attackActor->battleUnit != 0) {
        actorMotion = attackActor->battleUnit->motionActor;
    }
    attackerMotionFlags = (u32) sefActorFlagsGet(actorMotion);
    suspended = 0;
    record = battleRecordBlockGet();
    exhausted = queueIsExhausted(attackSeq->leadAttacker);

    if (attackSeq->idleFrames == 0) {
        if (attackSeq->targetScriptPending != 0) {
            requestMotionFlags = (u32) sefActorFlagsGet(attackSeq->requestTarget->battleUnit != 0
                                                            ? attackSeq->requestTarget->battleUnit->motionActor
                                                            : 0);
            if ((requestMotionFlags & 0x40000000) != 0) {
                attackSeq->targetScriptPending = 0;
                roboAttackSeqResetPending();
                roboAttackSeqApplyParams();
                attackSeq->idleFrames = 5;
            }
        } else {
            attackSeq->idleFrames = 10;
        }
    }
    if (attackSeq->idleFrames == 5) {
        requestTargetActor = attackSeq->requestTarget;
        if (moveScriptIsEnable(&requestTargetActor->moveScript) != 0) {
            if (moveScriptIsFinished(&requestTargetActor->moveScript) != 0) {
                filterCutInStart();
                roboAttackSeqSelectState(3, 200, gRoboSourceFile, 0x63e);
            }
        }
    }
    if (attackSeq->idleFrames == 10) {
        if ((attackerMotionFlags & 2) != 0) {
            attackSeq->startRequested = 1;
        }
        for (i = 0; i < record->targetCount; i++) {
            struct XenoActor *targetMotion;
            targetActor = roboBattleActorFindByUnit(record->targets[i].unit);
            if (battleActorHasUnitHandle(targetActor) == 0) {
                continue;
            }
            targetMotion = 0;
            if (targetActor->battleUnit != 0) {
                targetMotion = targetActor->battleUnit->motionActor;
            }
            targetMotionFlags = (u32) sefActorFlagsGet(targetMotion);
            if ((targetMotionFlags & 0x20000000) != 0) {
                soundSlotAlternateStart();
            }
            enabled = moveScriptIsEnable(&targetActor->moveScript);
            if (enabled != 0 && moveScriptIsFinished(&targetActor->moveScript) == 0) {
                suspended = 1;
                continue;
            }
            if (enabled == 0) {
                if ((targetMotionFlags & 0x40000000) != 0) {
                    if ((attackSeq->tech->flags & 8) != 0) {
                        roboAttackSeqStartMoveScript(targetActor, 9);
                    } else {
                        category = moveScriptCategoryGet(attackSeq->categoryBit);
                        roboAttackSeqStartMoveScript(targetActor, category);
                        attackSeq->combinationState = 1;
                    }
                    requestOwnerMode4(targetActor);
                    roboAttackSeqResetPending();
                    continue;
                }
                if ((s32) (targetMotionFlags & 1) == 0) {
                    continue;
                }
                roboAttackSeqApplyHit(targetActor, &record->targets[i]);
                if (targetActor->unk_230[0] != 0) {
                    unitBattleStats = 0;
                    if (targetActor->battleUnit != 0) {
                        unitBattleStats = targetActor->battleUnit->stats;
                    }
                    targetHp = unitBattleStats->hp;
                    if (targetHp == 0) {
                        if (attackSeq->tech->kind == 4) {
                            notifyOwnerHandle(targetActor);
                        }
                        attackSeq->attackStartPending = 0;
                        roboDeadseqStart(targetActor);
                        if (exhausted == 0) {
                            if (roboAttackSeqRetargetPlayer(attackSeq->leadAttacker) == 0) {
                                roboAttackSeqResetPending();
                            }
                        }
                    } else {
                        roboAttackSeqUpdateCombination();
                    }
                }
            }
        }
        if (attackSeq->attackStartPending != 0) {
            if (attackSeq->startRequested != 0) {
                attackSeq->attackStartPending = 0;
                roboAttackSeqResetPending();
                filterCutInStart();
                roboAttackSeqSelectState(3, 100, gRoboSourceFile, 0x6a2);
                return;
            }
        } else if (suspended == 0) {
            if (attackSeq->startRequested != 0 && attackSeq->startDelayFrames > 0) {
                attackSeq->startDelayFrames = attackSeq->startDelayFrames - 1;
            }
            if (roboAttackSeqIsStartReady() != 0) {
                roboAttackSeqSetState(attackSeq->leadAttacker, attackSeq->tech->kind != 0);
                roboAttackSeqSelectState(0, 0, gRoboSourceFile, 0x6b7);
                return;
            }
        }
    }
}

s32 roboAttackSeqIsStartReady(void) {
    RoboAttackSeq *attackSeq;
    attackSeq = roboAttackSeqGetState();
    if (attackSeq->startRequested != 0 && attackSeq->startDelayFrames <= 0 && faceCutInsAllFree() != 0) {
        return 1;
    }
    return 0;
}

s32 padPressedAll(PadRecord *, s32);
void analysisPanelSetEnable(s32);

/* The analysis state of the attack sequence (as_state_analyze): waits for the start motion and some idle frames, then for a Circle or Cross press that requests the start, then selects state 1. */
void roboAttackSeqUpdateAnalyze(void) {
    PadRecord *padPort;
    s32 idleFrame;
    struct XenoActor *motionActor;
    RoboAttackSeq *attackSeq;
    BattleUnitSide *attackUnit;

    attackSeq = roboAttackSeqGetState();
    idleFrame = attackSeq->idleFrames;
    if (idleFrame == 0) {
        attackUnit = attackSeq->attackActor->battleUnit;
        motionActor = 0;
        if (attackUnit != 0) {
            motionActor = attackUnit->motionActor;
        }
        if (sefActorFlagsGet(motionActor) & 2) {
            analysisPanelSetEnable(1);
            attackSeq->idleFrames += 1;
        }
    } else if (idleFrame < ROBO_IDLE_INPUT_FRAMES) {
        attackSeq->idleFrames = idleFrame + 1;
    } else {
        padPort = padGetPortData(0);
        if ((padPressedAll(padPort, PAD_CIRCLE) != 0) || (padPressedAll(padPort, PAD_CROSS) != 0)) {
            attackSeq->startRequested = 1;
        }
    }
    if (attackSeq->startRequested == 0) {
        return;
    }
    analysisPanelSetEnable(0);
    roboAttackSeqSetState(attackSeq->leadAttacker, 1);
    roboAttackSeqSelectState(0, 0, gRoboSourceFile, 0x6E4);
}

/* Starts the next round of the attack (idleFrames 10 once the sound slot is free): the round's attacker takes over the attack,
 * is placed at pi/3 from the previous attacker's facing and turned to face the request target, then its attack starts (message 13
 * when the tech has flag 0x20, else 12). */
void roboAttackSeqStartNextRound(void) {
    RoboAttackSeq *attackSeq;
    int *idleFrames;
    s32 randomFlag;
    BattleActor *roundActor;
    BattleActor *previousAttacker;
    BattleStats *attackerBattleStats;
    BattleStats *requestTargetBattleStats;
    DoublewordVector4 rotation;
    DoublewordVector4 startPosition;
    DoublewordVector4 attackOffset;
    float flankAngle;
    float homogeneousW;
    float distance;
    float selfRate;
    float otherRate;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->idleFrames == 0) {
        /* kept: the pointer spelling of idleFrames; the typed field access compiles differently. */
        idleFrames = &attackSeq->idleFrames;
        randomFlag = xglSRand() & 1;
        roboFaceCutInStart(((BattleActor **) idleFrames)[attackSeq->attackerCurrent + 21], randomFlag);
        *idleFrames = 10;
    }
    if (attackSeq->idleFrames != 10) {
        return;
    }
    if (faceCutInIsFinished(0, 20) == 0) {
        return;
    }
    flankAngle = 1.0471976f;
    attackOffset.words[0] = ((DoublewordVector4 *) gRoboAttackSeqOffsetVector)->words[0];
    attackOffset.words[1] = ((DoublewordVector4 *) gRoboAttackSeqOffsetVector)->words[1];
    if (attackSeq->attackerCurrent + 1 >= attackSeq->attackerCount) {
        assertFailed(gRoboAttackSeqAttackerCountAssertText, gRoboSourceFile, 1789);
    }
    previousAttacker = attackSeq->attackActor;
    /* kept: the doubleword view of homePosition; a plain Vector4 store compiles differently. */
    ((DoublewordVector4 *) &previousAttacker->homePosition)->vector.y = previousAttacker->position.y;
    attackSeq->attackerCurrent++;
    roundActor = ((BattleActor **) &attackSeq->unmodeled_60)[attackSeq->attackerCurrent - 1];
    attackSeq->attackActor = roundActor;
    attackSeq->tech = roboTechGet(
        queueGetTechNumber(attackSeq->attackActor, roboCommandWeaponFirstGet(roundActor)));
    combatSessionBeginCommand(attackSeq->attackActor, attackSeq->tech, 0);
    roboRecordAddActor(attackSeq->requestTarget);
    battleActorStateReset(attackSeq->attackActor, &attackSeq->requestTarget->position);
    battleActorStateReset(attackSeq->requestTarget, &attackSeq->attackActor->position);
    roboRecordApplyActors();
    attackSeq->moveSelectBit1 = 1;
    roboAttackSeqSetupFlags(attackSeq->attackActor, attackSeq->requestTarget, attackSeq->tech);
    xglVectorLookRotation(&rotation.vector, &attackSeq->attackActor->position,
                          &attackSeq->requestTarget->position);
    if (xglWrapAngleSigned(rotation.vector.y) < 0.0f) {
        flankAngle = -flankAngle;
    }
    xglMatrixStackUnit();
    xglMatrixStackRotY(rotation.vector.y + flankAngle);
    xglMatrixStackMulVector(&attackOffset.vector, &attackOffset.vector);
    Vu0AddVectorXYZ(&startPosition.vector, &attackSeq->attackActor->position, &attackOffset.vector);
    homogeneousW = 1.0f;
    startPosition.vector.w = homogeneousW;
    xglVectorLookRotation(&rotation.vector, &startPosition.vector, &attackSeq->requestTarget->position);
    rotation.vector.z = 0.0f;
    rotation.vector.x = 0.0f;
    rotation.vector.w = homogeneousW;
    distance = xglPointLengthXZ(&startPosition.vector, &attackSeq->requestTarget->position);
    attackerBattleStats = attackSeq->attackActor->battleUnit != 0 ? attackSeq->attackActor->battleUnit->stats : 0;
    selfRate = (float) attackerBattleStats->percent / 100.0f;
    requestTargetBattleStats = attackSeq->requestTarget->battleUnit != 0 ? attackSeq->requestTarget->battleUnit->stats : 0;
    otherRate = (float) requestTargetBattleStats->percent / 100.0f;
    attackSeq->moveDistance = distance - (selfRate + otherRate);
    battleActorSetPosition(attackSeq->attackActor, &startPosition.vector);
    battleActorSetRotation(attackSeq->attackActor, &rotation.vector);
    battleActorApplyModeFlags(attackSeq->attackActor, 3);
    attackSeq->attackActor->alpha = 0.0f;
    battleActorStateSet(attackSeq->attackActor, 1, 0, 0);
    battleActorRequestSlotState(attackSeq->attackActor);
    roboAttackSeqStartAttackerScript();
    if (attackSeq->tech->flags & 0x20) {
        battleCameraShotSet(13, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 1849);
    } else {
        battleCameraShotSet(12, attackSeq->attackActor, attackSeq->requestTarget, gRoboSourceFile, 1851);
    }
    roboAttackSeqSelectState(3, 11, gRoboSourceFile, 1854);
}

/* The states of the attack sequence, indexed by stateIndex. */
/* Selects the handler of stateIndex, falling back to entry 0; file and line are unused. The entries are copied member
 * by member: a struct assignment compiles to unaligned doubleword moves (46 words instead of 39). */
void roboAttackSeqSelectState(s32 stateIndex, s32 idleFrameValue, const char *file, s32 line) {
    extern RoboAttackSeqHandler gRoboAttackSeqStates[ROBO_ATTACK_SEQ_STATE_COUNT];
    RoboAttackSeq *attackSeq;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    roboEmptyCallback();
    attackSeq->idleFrames = idleFrameValue;
    attackSeq->handler.callback = gRoboAttackSeqStates[0].callback;
    attackSeq->handler.name = gRoboAttackSeqStates[0].name;
    for (i = 1; i < ROBO_ATTACK_SEQ_STATE_COUNT; i++) {
        if (gRoboAttackSeqStates[i].callback == gRoboAttackSeqStates[stateIndex].callback) {
            attackSeq->handler.callback = gRoboAttackSeqStates[i].callback;
            attackSeq->handler.name = gRoboAttackSeqStates[i].name;
            break;
        }
    }
}

s32 roboTechEnCost(BattleActor *actor, CombatCommand *tech);
void battleEpAddClamped(BattleActor *actor, s32 delta);
void roboParamAddDelay(BattleActor *actor, s32 gauge);
void roboRecordAddActor(BattleActor *actor);
void roboRecordApplyActors(void);
void roboFacingOffsetSet(void *state, BattleActor *actor, BattleActor *target);
void roboFacingOffsetClear(void *state);
extern const char gRoboAttackSeqTrgInfoFormat[];

/* Submits a queued command to the attack sequence: stores the attack kind, name, tech and actors, builds the attacker list (the
 * actor, then up to three player units), subtracts the attacker's EP cost, adds its gauge, records the targets chosen by the tech's
 * flags and selects the attack state by the tech's kind (0 -> 3, 3 -> 2, 4 -> 1). */
void roboCommandSubmit(s32 attackKind, BattleActor *actor, BattleActor *target, CombatCommand *tech,
                       const char *name, s32 commandId, s32 actionEntryNumber, s32 queueAtStart, s32 moveSelectBit3) {
    RoboAttackSeq *attackSeq;
    s32 enemyFlag;
    CombatSession *recordBlock;
    s32 i;
    s32 attackerSlot;
    s32 isPlayer;
    BattleActor *slotActor;
    BattleActor **attackerList;
    s32 *attackerCount;
    s32 *playerAttackerCount;

    attackSeq = roboAttackSeqGetState();
    enemyFlag = roboCurrentIsEnemy(actor);
    recordBlock = battleRecordBlockGet();
    attackSeq->unk_1C = attackKind;
    attackSeq->attackPhase = 1;
    isPlayer = roboCurrentIsPlayer(actor);
    attackSeq->unk_20 = queueAtStart;
    *(s32 *) attackSeq->unmodeled_74 = actionEntryNumber;
    attackSeq->combinationState = isPlayer == 0;
    /* kept: the pointer store orders startDelayFrames ahead of recordBlock->phase (one alias set). */
    *(void **) &attackSeq->startDelayFrames = 0;
    attackSeq->attackName = name;
    attackSeq->moveSelectBit3 = moveSelectBit3;
    *(void **) &recordBlock->phase = 0;
    attackSeq->startRequested = 0;
    attackSeq->attackActor = actor;
    attackSeq->requestTarget = target;
    attackSeq->tech = tech;
    attackSeq->moveSelectBit1 = 0;
    vectorRowsZero(&target->vectorRows);
    roboBattleClearMode();
    attackSeq->attackerCurrent = 0;
    attackSeq->attackerCount = 0;
    attackerList = (BattleActor **) &attackSeq->idleFrames;
    attackerCount = &attackSeq->attackerCount;
    attackerSlot = *attackerCount;
    attackerList[20 + attackerSlot] = attackSeq->attackActor;
    /* kept: the store-back gives attackerList a second reference, which decides its register. */
    {
        BattleActor *firstAttacker = attackerList[20];
        attackerList[20] = firstAttacker;
    }
    *attackerCount = attackerSlot + 1;
    if (roboCurrentIsPlayer(attackSeq->attackActor) != 0) {
        for (i = 0; i < ROBO_BATTLE_PLAYER_COUNT; i++) {
            slotActor = roboBattleUnitGet(i, gRoboSourceFile, 1949);
            if (attackSeq->attackerCount >= 3) {
                break;
            }
            if (attackSeq->attackActor != slotActor && battleActorHasUnitHandle(slotActor) != 0) {
                playerAttackerCount = &attackSeq->attackerCount;
                attackerList[20 + *playerAttackerCount] = slotActor;
                *playerAttackerCount += 1;
            }
        }
    }
    battleEpAddClamped(attackSeq->attackActor, -roboTechEnCost(attackSeq->attackActor, attackSeq->tech));
    roboParamAddDelay(attackSeq->attackActor, attackSeq->tech->unk_0E & 0xf);
    publishEntryRecords();
    combatSessionBeginCommand(actor, tech, commandId);
    if ((tech->flagsHalfword & 0xa) == 0xa) {
        for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
            slotActor = roboBattleUnitGet(i, gRoboSourceFile, 1972);
            if (battleActorHasUnitHandle(slotActor) != 0 && enemyFlag != roboCurrentIsEnemy(slotActor)) {
                roboRecordAddActor(slotActor);
            }
        }
    } else if ((tech->flags & 0x8) != 0 && (tech->flags & 0x1) != 0) {
        for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
            slotActor = roboBattleUnitGet(i, gRoboSourceFile, 1982);
            if (battleActorHasUnitHandle(slotActor) != 0 && enemyFlag == roboCurrentIsEnemy(slotActor)) {
                roboRecordAddActor(slotActor);
            }
        }
    } else if ((tech->flags & 0x2) != 0 || (tech->flags & 0x1) != 0) {
        roboRecordAddActor(target);
    } else if ((tech->flags & 0x4) != 0) {
        roboRecordAddActor(actor);
    } else {
        assertFailedWithFormat(gRoboAttackSeqZeroText, gRoboSourceFile, 2002, gRoboAttackSeqTrgInfoFormat,
                      tech->flags);
    }
    roboRecordApplyActors();
    if (tech->kind == 0) {
        if ((tech->flags & 0x2) != 0) {
            roboFacingOffsetSet(roboBattleStateBlockGet(), actor, target);
        } else {
            roboFacingOffsetClear(roboBattleStateBlockGet());
        }
        roboAttackSeqSelectState(3, 0, gRoboSourceFile, 2017);
    } else if (tech->kind == 3) {
        roboFacingOffsetClear(roboBattleStateBlockGet());
        roboAttackSeqSelectState(2, 0, gRoboSourceFile, 2023);
    } else if (tech->kind == 4) {
        roboFacingOffsetClear(roboBattleStateBlockGet());
        roboAttackSeqSelectState(1, 0, gRoboSourceFile, 2029);
    }
}

void roboRecordShowActors(void) {
    RoboAttackSeq *attackSeq;
    CombatSession *recordBlock;
    BattleActor *mainActor;
    BattleActor *actor;
    s32 i;

    attackSeq = roboAttackSeqGetState();
    recordBlock = battleRecordBlockGet();
    mainActor = roboBattleActorFindByUnit(recordBlock->attackers[0].unit);
    for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
        actor = roboBattleUnitGet(i, gRoboSourceFile, 0x7FC);
        if (battleActorHasUnitHandle(actor) != 0) {
            battleActorHide(actor);
        }
    }
    battleActorApplyModeFlags(mainActor, 3);
    battleActorStateReset(mainActor, &attackSeq->requestTarget->position);
    for (i = 0; i < recordBlock->targetCount; i++) {
        actor = roboBattleActorFindByUnit(recordBlock->targets[i].unit);
        battleActorApplyModeFlags(actor, 3);
        battleActorStateReset(actor, &mainActor->position);
    }
}

void roboAttackSeqPoll(void);
void roboAttackSeqPlayActionEntry(void);
void roboAttackSeqStartEffects(void);
void roboAttackSeqUpdateMotion(void);
void roboAttackSeqUpdateTargets(void);
void roboAttackSeqStartNextRound(void);
void roboAttackSeqUpdateAnalyze(void);
extern const char gRoboAttackSeqStateDeactiveName[];
extern const char gRoboAttackSeqStateSpecialLoadingName[];
extern const char gRoboAttackSeqStateItemLoadingName[];
extern const char gRoboAttackSeqStateAttackStartName[];
extern const char gRoboAttackSeqStateAttackHitName[];
extern const char gRoboAttackSeqStateCombinationStartName[];
extern const char gRoboAttackSeqStateAnalyzeName[];

const RoboAttackSeqHandler gRoboAttackSeqStates[ROBO_ATTACK_SEQ_STATE_COUNT] = {
    { roboAttackSeqPoll, gRoboAttackSeqStateDeactiveName },
    { roboAttackSeqPlayActionEntry, gRoboAttackSeqStateSpecialLoadingName },
    { roboAttackSeqStartEffects, gRoboAttackSeqStateItemLoadingName },
    { roboAttackSeqUpdateMotion, gRoboAttackSeqStateAttackStartName },
    { roboAttackSeqUpdateTargets, gRoboAttackSeqStateAttackHitName },
    { roboAttackSeqStartNextRound, gRoboAttackSeqStateCombinationStartName },
    { roboAttackSeqUpdateAnalyze, gRoboAttackSeqStateAnalyzeName },
};

const char gRoboAttackSeqStateAnalyzeName[24] = "as_state_analyze";

const char gRoboAttackSeqStateCombinationStartName[32] = "as_state_combination_start";

const char gRoboAttackSeqStateAttackHitName[24] = "as_state_attack_hit";

const char gRoboAttackSeqStateAttackStartName[24] = "as_state_attack_start";

const char gRoboAttackSeqStateItemLoadingName[24] = "as_state_item_loading";

const char gRoboAttackSeqStateSpecialLoadingName[32] = "as_state_special_loading";

const char gRoboAttackSeqStateDeactiveName[24] = "as_state_deactive";

const char gRoboAttackSeqTrgInfoFormat[16] = "trgInfo 0x%X";

/* Starts the attack actor's move script towards the request target, over the attack's move distance plus the actor's
 * stats percent / 100 less its distanceMargin; a failed start is reported with the assert printer. */
void roboAttackSeqStartAttackerScript(void) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam moveParam;
    s32 selectFlags;
    s32 oddUnit;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed("pAS->pAttacker", gRoboSourceFile, 0x817);
    }
    if (attackSeq->requestTarget == 0) {
        assertFailed("pAS->pDefender", gRoboSourceFile, 0x818);
    }
    battleActorStateReset(attackSeq->attackActor, &attackSeq->requestTarget->position);
    /* The separate oddUnit local is a codegen device: selectFlags = (roboSpecialFlagsGet() & 1) != 0 loads
     * moveSelectBit1 and moveSelectBit3 later (6 words differ). */
    oddUnit = roboSpecialFlagsGet() & 1;
    selectFlags = oddUnit != 0;
    if (attackSeq->moveSelectBit1 != 0) {
        selectFlags |= MVS_SELECT_BIT_1;
    }
    if (attackSeq->moveSelectBit3 != 0) {
        selectFlags |= MVS_SELECT_BIT_3;
    }
    /* The category and distance are written as arguments: with both in locals 9 words differ. */
    moveScriptParamInit(&moveParam, moveScriptCategoryGet(attackSeq->attackFlags), selectFlags,
                        &attackSeq->attackActor->position, &attackSeq->requestTarget->position,
                        ROBO_ACTOR_STATS(attackSeq->attackActor)->percent / 100.0f + attackSeq->moveDistance
                            - attackSeq->attackActor->distanceMargin);
    if (moveScriptStart(&attackSeq->attackActor->moveScript, &moveParam) == 0) {
        /* JP: bSuccess攻撃行動の検索に失敗 %s cate:%d flag:0x%X
         * EN: bSuccess: attack action search failed %s cate:%d flag:0x%X */
        assertFailedWithFormat("bSuccess", gRoboSourceFile, 0x830, "\271\266\267\342\271\324\306\260\244\316\270\241\272\367\244\313\274\272\307\324 %s cate:%d flag:0x%X",
                      attackSeq->attackName, moveParam.category, attackSeq->attackFlags);
    }
}

/* Builds the move script parameters for the attack on targetActor (from the target's position to the attacking
 * actor's) and starts the target's move script; a failed start is reported with the assert printer. */
void roboAttackSeqStartMoveScript(BattleActor *targetActor, s32 category) {
    RoboAttackSeq *attackSeq;
    MoveScriptParam moveParam;

    attackSeq = roboAttackSeqGetState();
    if (attackSeq->attackActor == 0) {
        assertFailed("pAS->pAttacker", gRoboSourceFile, 0x83B);
    }
    if (targetActor == 0) {
        assertFailed("pDefender", gRoboSourceFile, 0x83C);
    }
    battleActorStateReset(targetActor, &attackSeq->attackActor->position);
    moveScriptParamInit(&moveParam, category, roboSpecialFlagsGet() & 1, &targetActor->position,
                    &attackSeq->attackActor->position, attackSeq->moveDistance);
    if (moveScriptStart(&targetActor->moveScript, &moveParam) == 0) {
        /* JP: bSuccess回避行動の検索に失敗 %s cate:%d flag:0x%X
         * EN: bSuccess: evasion action search failed %s cate:%d flag:0x%X */
        assertWarnFormatted("bSuccess", gRoboSourceFile, 0x850, "\262\363\310\362\271\324\306\260\244\316\270\241\272\367\244\313\274\272\307\324 %s cate:%d flag:0x%X", attackSeq->attackName, moveParam.category,
                      attackSeq->categoryBit);
    }
}

void roboAttackSeqStart(BattleActor *targetActor) {
    if (targetActor == 0) {
        assertFailed("pOld", gRoboSourceFile, 0x856);
    }
    battleActorReset(targetActor);
    battleActorStateReset(targetActor, 0);
}

/* Sets up the attack flags from the two actors (range, which is higher) and the slot record, and from them the move distance: 0 for a near attack with the shot flag (REFRESH_ON_DONE), or near and level without it, else ROBO_ATTACK_MOVE_DISTANCE. categoryBit gets 3 or 2.
 * The early returns are a codegen device: one combined condition with an if/else around the distance differs by 13
 * words. */
void roboAttackSeqSetupFlags(BattleActor *firstActor, BattleActor *secondActor, CombatCommand *slotCommand) {
    RoboAttackSeq *attackSeq;
    s32 attackFlags;
    s32 categoryBit;

    attackSeq = roboAttackSeqGetState();
    attackFlags = roboActorsAreNear(firstActor, secondActor) != 0 ? ROBO_ATTACK_FLAG_NEAR : 0;
    categoryBit = 2;
    switch (moveScriptDiffHeightGet(secondActor->position.y - firstActor->position.y)) {
    case MVS_DIFFHEIGHT_DOWN:
        attackFlags |= ROBO_ATTACK_FLAG_TARGET_BELOW;
        break;
    case MVS_DIFFHEIGHT_UP:
        attackFlags |= ROBO_ATTACK_FLAG_TARGET_ABOVE;
        break;
    }
    if ((slotCommand->flags & BATTLE_SLOT_SHOT) != 0) {
        attackFlags |= ROBO_ATTACK_FLAG_SHOT;
        categoryBit = 3;
    }
    attackSeq->categoryBit = categoryBit;
    attackSeq->attackFlags = attackFlags;
    if ((attackFlags & ROBO_ATTACK_FLAG_SHOT) != 0) {
        if ((attackFlags & ROBO_ATTACK_FLAG_NEAR) != 0) {
            attackSeq->moveDistance = 0.0f;
            return;
        }
    } else if ((attackFlags & (ROBO_ATTACK_FLAG_NEAR | ROBO_ATTACK_FLAG_TARGET_ABOVE | ROBO_ATTACK_FLAG_TARGET_BELOW)) == ROBO_ATTACK_FLAG_NEAR) {
        attackSeq->moveDistance = 0.0f;
        return;
    }
    attackSeq->moveDistance = ROBO_ATTACK_MOVE_DISTANCE;
}

/* JP: 自分より遅い敵を発見
 * EN: Found an enemy slower than self */
const char gRoboAttackSeqSlowerEnemyFoundText[24] = "\xbc" "\xab" "\xca" "\xac" "\xa4" "\xe8" "\xa4" "\xea" "\xc3" "\xd9" "\xa4" "\xa4" "\xc5" "\xa8" "\xa4" "\xf2" "\xc8" "\xaf" "\xb8" "\xab" "";

/* JP: 自分より遅い敵がいないので若い順に決定
 * EN: No enemy slower than self, so chosen in youngest-first order */
const char gRoboAttackSeqYoungestOrderText[40] = "\xbc" "\xab" "\xca" "\xac" "\xa4" "\xe8" "\xa4" "\xea" "\xc3" "\xd9" "\xa4" "\xa4" "\xc5" "\xa8" "\xa4" "\xac" "\xa4" "\xa4" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xce" "\xa4" "\xc7" "\xbc" "\xe3" "\xa4" "\xa4" "\xbd" "\xe7" "\xa4" "\xcb" "\xb7" "\xe8" "\xc4" "\xea" "";

/* JP: %s 攻撃対象変更 next:%d
 * EN: %s attack target changed, next:%d */
const char gRoboAttackSeqTargetChangeFormat[24] = "%s \xb9" "\xb6" "\xb7" "\xe2" "\xc2" "\xd0" "\xbe" "\xdd" "\xca" "\xd1" "\xb9" "\xb9" " next:%d";

s32 roboOrderEntryFindByKey(s32 key);
void battleActorSideSlotRange(BattleActor *actor, s32 advance, s32 *sideFirstSlot, s32 *sideEndSlot);

/* Picks a new target for a player actor whose target is gone: the first living enemy from its order slot on (the slower-enemy
 * message), else the first living unit of its side's slot range (the youngest-order message). It stores the unit index in the
 * actor and returns 1, or returns 0 when the actor is not a player or no target is found. */
s32 roboAttackSeqRetargetPlayer(BattleActor *actor) {
    s32 unitAtOrderSlot[ROBO_BATTLE_UNIT_COUNT];
    s32 sideFirstSlot;
    s32 sideEndSlot;
    s32 actorOrderSlot;
    s32 retargetUnit;
    s32 i;
    BattleActor *slotActor;
    BattleStats *unitBattleStats;

    if (roboCurrentIsPlayer(actor) != 0) {
        actorOrderSlot = roboOrderEntryFindByKey(roboBattleUnitSlot(actor));
        battleActorSideSlotRange(actor, 1, &sideFirstSlot, &sideEndSlot);
        retargetUnit = -1;
        for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
            unitAtOrderSlot[i] = -1;
        }
        i = ROBO_BATTLE_PLAYER_COUNT;
        while (i < ROBO_BATTLE_UNIT_COUNT) {
            slotActor = (BattleActor *) roboBattleUnitGet(i, gRoboSourceFile, 2211);
            if (battleActorHasUnitHandle(slotActor) != 0) {
                unitBattleStats = 0;
                if (slotActor->battleUnit != 0) {
                    unitBattleStats = slotActor->battleUnit->stats;
                }
                if (unitBattleStats->hp > 0) {
                    unitAtOrderSlot[roboOrderEntryFindByKey(roboBattleUnitSlot(slotActor))] = i;
                }
            }
            i++;
        }
        for (i = actorOrderSlot; i < ROBO_BATTLE_UNIT_COUNT; i++) {
            if (unitAtOrderSlot[i] != -1) {
                debugLogSourcePosition(gRoboSourceFile, 2228, gRoboAttackSeqSlowerEnemyFoundText);
                retargetUnit = unitAtOrderSlot[i];
                break;
            }
        }
        if (retargetUnit == -1) {
            i = sideFirstSlot;
            while (i < sideEndSlot) {
                slotActor = (BattleActor *) roboBattleUnitGet(i, gRoboSourceFile, 2238);
                if (battleActorHasUnitHandle(slotActor) != 0) {
                    unitBattleStats = slotActor->battleUnit != 0 ? slotActor->battleUnit->stats : 0;
                    if (unitBattleStats->hp > 0) {
                        retargetUnit = i;
                        debugLogSourcePosition(gRoboSourceFile, 2241, gRoboAttackSeqYoungestOrderText);
                        break;
                    }
                }
                i++;
            }
        }
        if (retargetUnit != -1) {
            actor->unk_270 = retargetUnit;
            actor->unk_26C = 1;
            debugLogSourcePosition(gRoboSourceFile, 2252, gRoboAttackSeqTargetChangeFormat, actor->name,
                          retargetUnit);
            return 1;
        }
    }
    return 0;
}
