/*
 * OV02 original TU 76: 0x00aa6518..0x00aa7160 (25 functions)
 */
#include "common.h"
#include "main/partyRoster.h"
#include "ov02/robo.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/item_pool_bonus.h"
#include "ov02/exp_record.h"
#include "ov02/battle_counters.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_param.h"
#include "main/assert_fail.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"
#include "ov02/sound_effect.h"
#include "ov02/robo_cmd.h"
#include "main/runtime.h"

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/battleMode.h, and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

/* The actor key and the storyProgressGet range (first, one past the last) for which roboParamPointsAreFixed returns 1, so that
 * roboParamAdjustCurrent leaves the points alone. */
#define ROBO_FIXED_POINTS_KEY 0xD
#define ROBO_FIXED_POINTS_STATE_FIRST 0xBC
#define ROBO_FIXED_POINTS_STATE_END 0xC0

/* Unprototyped: roboParamAdjustCurrent passes a second argument that the definition does not take. */
s32 roboParamCurrentModeCost();

/* Adds delta to the actor's current points (BattleStats.currentPoints of its unit). A result below 0 becomes 0; a result
 * above the cost of the current mode becomes that cost. Nothing happens while roboParamPointsAreFixed. */
void roboParamAdjustCurrent(BattleActor *actor, s32 delta) {
    s32 modeCost;
    s32 clampedPoints;
    BattleUnitSide *actorUnit;
    BattleUnitSide *capUnit;
    BattleUnitSide *storeUnit;
    BattleStats *pointsStoreStats;
    BattleStats *pointsReadStats;
    BattleStats *pointsCheckStats;
    BattleStats *capCheckStats;
    BattleStats *pointsZeroStats;
    BattleStats *capStoreStats;

    if (roboParamPointsAreFixed(actor) == 0) {
        actorUnit = actor->battleUnit;
        pointsStoreStats = 0;
        if (actorUnit != 0) {
            pointsStoreStats = actorUnit->stats;
        }
        pointsReadStats = 0;
        if (actorUnit != 0) {
            pointsReadStats = actorUnit->stats;
        }
        pointsCheckStats = 0;
        pointsStoreStats->currentPoints = pointsReadStats->currentPoints + delta;
        if (actorUnit != 0) {
            pointsCheckStats = actorUnit->stats;
        }
        if (pointsCheckStats->currentPoints < 0) {
            pointsZeroStats = 0;
            if (actorUnit != 0) {
                pointsZeroStats = actorUnit->stats;
            }
            pointsZeroStats->currentPoints = 0;
            return;
        }
        modeCost = roboParamCurrentModeCost(actor, pointsStoreStats);
        capUnit = actor->battleUnit;
        capCheckStats = 0;
        if (capUnit != 0) {
            capCheckStats = capUnit->stats;
        }
        if (modeCost < capCheckStats->currentPoints) {
            clampedPoints = roboParamCurrentModeCost(actor);
            storeUnit = actor->battleUnit;
            capStoreStats = 0;
            if (storeUnit != 0) {
                capStoreStats = storeUnit->stats;
            }
            capStoreStats->currentPoints = clampedPoints;
        }
    }
}

s32 roboModeCostGet(BattleActor *unusedActor, s32 modeNumber);

/* The cost of the actor's current mode (BattleStats.modeNumber). */
s32 roboParamCurrentModeCost(BattleActor *actor)
{
    BattleStats *battleStats;

    battleStats = ROBO_ACTOR_STATS(actor);
    return roboModeCostGet(actor, battleStats->modeNumber);
}

/* .rodata: the robo tables, in address order. gRoboTableBlock is one block: word 0 is 100, gRoboModeInitialTable starts at
 * word 1 and gRoboModeCostTable (the cost of modes 0..3) at word 8. */
/* One 8-byte entry of the mode table gRoboModeInitialTable: the mode's frame count (BattleActor.modeWaitCount), then four
 * bytes read nowhere. */
typedef struct RoboModeInitial {
    s32 waitCount;                      /* +0x00 */
    s32 nextLevelPercent; /* EN cost percent of the next level (gRoboTableBlock at even words) */                         /* +0x04 */
} RoboModeInitial;

const s32 gRoboTableBlock[12] = { 100, 0, 80, 2, 75, 2, 75, 3, 0, 100, 200, 300 };

extern const RoboModeInitial gRoboModeInitialTable[];
extern s32 gRoboModeCostTable[];

const s32 gRoboAnimaPointBaseTable[6] = { 3, 1, 0, 0, 25, 0 };

/* The current points of one level (BattleStats.currentPoints / ROBO_POINTS_PER_LEVEL is the level). */
#define ROBO_POINTS_PER_LEVEL 100
/* Entries of gRoboAnimaPointBaseTable ("s_anAnimaPointBaseTable" in its range assert), the base points gained at each
 * level. */
#define ROBO_ANIMA_BASE_LEVEL_COUNT 4

/* Adds anima points for amount to the actor's current points: the base of its level plus amount scaled by the pool bonus
 * (unit pool kind 0xD, subkind 1), over the rate of its current points. When the level went up, plays voice 0x22
 * if the points now equal the mode cost, else 0x21. */
void roboParamAddAnimaPoints(BattleActor *actor, s32 amount) {
    s32 level;
    s32 levelRate;
    s32 levelBasePoints;
    s32 bonusScale;
    s32 poolBonus;
    s32 pointsBefore;
    s32 pointsDelta;

    roboModeCostGet(actor, 3); /* the result is not used */
    level = ROBO_ACTOR_STATS(actor)->currentPoints / ROBO_POINTS_PER_LEVEL;
    if (amount > 0 && ROBO_ACTOR_STATS(actor)->activeMode <= 0 && ROBO_ACTOR_STATS(actor)->modeNumber != 0) {
        if ((u32) level >= ROBO_ANIMA_BASE_LEVEL_COUNT) {
            assertFailed("0 <= nBaseLevel && nBaseLevel < (int)NUM_OF(s_anAnimaPointBaseTable)", "robo_param.euc.c", 0x57);
        }
        levelRate = ROBO_ACTOR_STATS(actor)->currentPoints * 2 / 3 + 100;
        levelBasePoints = gRoboAnimaPointBaseTable[level];
        bonusScale = 100;
        if (unitPoolBonusGet(actor->battleUnit, 0xD, 1, &poolBonus) != 0) {
            bonusScale = poolBonus + 100;
            /* JP: アニマブースト +%d％ scale:%d
             * EN: Anima boost +%d%% scale:%d */
            debugLogSourcePosition("robo_param.euc.c", 0x65, "\245\242\245\313\245\336\245\326\241\274\245\271\245\310 +%d\241\363 scale:%d", poolBonus, bonusScale);
        }
        /* A separate statement: with the sum written as the call argument, after the points read, 49 words differ. */
        pointsDelta = levelBasePoints + amount * bonusScale / levelRate / 100;
        pointsBefore = ROBO_ACTOR_STATS(actor)->currentPoints;
        roboParamAdjustCurrent(actor, pointsDelta);
        if (pointsBefore / ROBO_POINTS_PER_LEVEL < ROBO_ACTOR_STATS(actor)->currentPoints / ROBO_POINTS_PER_LEVEL) {
            if (ROBO_ACTOR_STATS(actor)->currentPoints == roboParamCurrentModeCost(actor)) {
                seStartDefaultVoice(0x22);
            } else {
                seStartDefaultVoice(0x21);
            }
        }
    }
}

/* Adds delta to the delay of the actor (BattleActor.delay, the delay of the last turn), which stays between 0 and ROBO_DELAY_MAX. */
void roboParamAddDelay(BattleActor *actor, s32 delta) {
    s32 delay;

    delay = actor->delay + delta;
    actor->delay = delay;
    if (delay < 0) {
        actor->delay = 0;
        return;
    }
    if (delay > ROBO_DELAY_MAX) {
        actor->delay = ROBO_DELAY_MAX;
    }
}

/* Looks up the key table entry of the actor's battle key (unitCommandListGet). */
s16 *roboKeyTableEntryGet(BattleActor *actor) {
    return unitCommandListGet(actor->battleKey);
}

/* Stat statNumber of the actor's key record (actionKeys); BattleStats.fallbackValue without a record. */
s16 roboKeySpecialTechGet(BattleActor *actor, s32 statNumber) {
    ExpRecord *keyRecord;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    keyRecord = expRecordGet(actor->battleKey);
    if (keyRecord != 0) {
        return keyRecord->specialAttacks[statNumber];
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    return battleStats->fallbackValue;
}

/* Count statNumber (actionCounts[].sv) of the actor's key record; 0 without a record. */
s16 roboKeyRecordSecondStat(BattleActor *actor, s32 statNumber) {
    ExpRecord *keyRecord;

    keyRecord = expRecordGet(actor->battleKey);
    if (keyRecord != 0) {
        return keyRecord->actionCounts[statNumber].sv;
    }
    return 0;
}

/* Looks up the technique record entryNumber (battleCommandEntryGet). */
CombatCommand *roboTechGet(s32 entryNumber) {
    return battleCommandEntryGet(entryNumber);
}

/* BattleStats.maxHp times the scale percentage: 15 plus the unit pool bonus (kind 0xD, subkind 2). */
s32 roboParamGetScaledValue(BattleActor *actor) {
    s32 bonus;
    s32 scale;
    BattleStats *battleStats;
    s32 scaled;
    BattleUnitSide *actorUnit;

    scale = 0xF;
    if (unitPoolBonusGet(actor->battleUnit, 0xD, 2, &bonus) != 0) {
        scale = bonus + 0xF;
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    scaled = battleStats->maxHp * scale;
    return scaled / 100;
}

/* The EN cost of a technique: its base cost (the byte at +0x12 of the record, typed here as BattleStats.speed) times
 * the percent of the running Anima level (gRoboTableBlock at activeMode * 2), over 10; 0 without a record. */
s32 roboTechEnCost(BattleActor *actor, BattleStats *techRecord) {
    if (techRecord != 0) {
        return techRecord->speed * gRoboTableBlock[ROBO_ACTOR_STATS(actor)->activeMode * 2] / 10;
    }
    return 0;
}

s32 storyProgressGet(void);

/* 1 when the actor has the fixed-points key and the save state index is in the fixed range (roboParamAdjustCurrent
 * then leaves the points alone); 0 otherwise. */
s32 roboParamPointsAreFixed(BattleActor *actor) {
    s32 saveIndex;

    saveIndex = storyProgressGet();
    if (actor->battleKey == ROBO_FIXED_POINTS_KEY && saveIndex >= ROBO_FIXED_POINTS_STATE_FIRST
        && saveIndex < ROBO_FIXED_POINTS_STATE_END) {
        return 1;
    }
    return 0;
}

/* 1 when the points are not fixed, no mode is active and the current points cover the cost of modeNumber. */
s32 roboParamCanStartMode(BattleActor *actor, s32 modeNumber) {
    BattleStats *battleStats;
    s32 cost;

    if (roboParamPointsAreFixed(actor) == 0) {
        battleStats = ROBO_ACTOR_STATS(actor);
        if (battleStats->activeMode == 0) {
            cost = roboModeCostGet(actor, modeNumber);
            battleStats = ROBO_ACTOR_STATS(actor);
            if (battleStats->currentPoints >= cost) {
                return 1;
            }
        }
    }
    return 0;
}

/* The cost of mode modeNumber from gRoboModeCostTable; unusedActor is not read. */
s32 roboModeCostGet(BattleActor *unusedActor, s32 modeNumber) {
    return gRoboModeCostTable[modeNumber];
}

/* Clears modeActive, counts the action id for the actor's key and adds it to the unit's battle counters. */
void roboParamApplyId(BattleActor *actor, s32 id) {
    CombatCommand *command;

    actor->modeActive = 0;
    specialAttackUseCountIncrement(actor->battleKey, id);
    command = battleSpecialEntryGet(id);
    battleCountersAddAction(actor->battleUnit, command, id);
}

/* 1 while the actor's mode is running, the unit's activeMode is mode and the key record has a value for mode - 1. */
s32 roboModeIsActive(BattleActor *actor, s32 mode) {
    if (actor->modeActive != 0
        && ROBO_ACTOR_STATS(actor)->activeMode > 0
        && ROBO_ACTOR_STATS(actor)->activeMode <= ROBO_MODE_COUNT
        && ROBO_ACTOR_STATS(actor)->activeMode == mode
        && roboKeySpecialTechGet(actor, mode - 1) != 0) {
        return 1;
    }
    return 0;
}

/* The turn order score: (100 - speed) * delay plus a roll from 1 to 9 (speed is typed here as BattleStats.speed, the
 * delay is the delay of the last turn). */
s32 roboParamRollScore(BattleActor *actor) {
    u32 random;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    random = xglSRand();
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    return ((0x64 - battleStats->speed) * actor->delay) + (random % 9U) + 1;
}

/* Sets BattleActor.isLeader (the leader flag); when set, selects the roster cursor for the actor's roster index. */
void roboParamSetActive(BattleActor *actor, s32 isActive) {
    s32 rosterIndex;

    if (isActive != 0) {
        actor->isLeader = 1;
        rosterIndex = battleRosterEntryIdIndexGet(actor->battleKey);
        battleRosterCursorSet(rosterIndex, 1);
        return;
    }
    actor->isLeader = 0;
}

/* Clears the mode wait count, the mode effect handle and modeActive, then the unit's activeMode. */
void roboActorModeClear(BattleActor *actor) {
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    memset(&actor->modeWaitCount, 0, 0xC); /* modeWaitCount, modeSefHandle and modeActive */
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    battleStats->activeMode = 0;
}

s32 battleActorPostResetEvents();

/* Starts mode modeNumber (1..ROBO_MODE_COUNT): sets the unit's activeMode, the mode wait count from the mode table and
 * the mode effect, spends the mode cost unless the actor's actorFlags has 0x40000, and sets the actor state 0x1C. */
void roboActorModeStart(BattleActor *actor, s32 modeNumber) {
    s32 waitCount;
    s32 actorSlot;
    u32 zeroBasedMode;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;
    s32 modeCost;
    s32 modeEffectHandle;

    zeroBasedMode = modeNumber - 1;
    if (zeroBasedMode >= ROBO_MODE_COUNT) {
        actorSlot = roboBattleUnitSlot(actor);
        assertFailedWithFormat("1 <= lv && lv <= 3", "robo_param.euc.c", 0x125, "%d %s lv:%d", actorSlot, actor->name, modeNumber);
    }
    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    battleStats->activeMode = modeNumber;
    waitCount = gRoboModeInitialTable[modeNumber].waitCount;
    actor->modeActive = 1;
    actor->modeWaitCount = waitCount;
    calcStatReset(actorUnit, 0, -1);
    calcStatReset(actor->battleUnit, 1, -1);
    battleActorPostResetEvents(actor);
    modeEffectHandle = battleActorSpawnEvent(actor, 0, ROBO_EFFECT_CATEGORY, 0x14);
    actor->modeSefHandle = modeEffectHandle;
    if (!(actor->actorFlags & 0x40000)) {
        modeCost = roboModeCostGet(actor, modeNumber);
        roboParamAdjustCurrent(actor, -modeCost);
    }
    battleActorStateSet(actor, 0x1C, 0, 0);
}

s32 sefEffectHandleRelease(s32);
void roboActorModeClear();

/* Ends the active mode (activeMode positive): releases its mode effect when there is one, then clears the mode. */
void roboActorModeEnd(BattleActor *actor) {
    s32 sefHandle;
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    if (battleStats->activeMode <= 0) {
        return;
    }
    sefHandle = actor->modeSefHandle;
    if (sefHandle != 0) {
        sefEffectHandleRelease(sefHandle);
    }
    roboActorModeClear(actor);
}

/* Releases the mode effect of the actor when its unit and motion actor exist, and clears modeSefHandle. */
void roboModeEffectRelease(BattleActor *actor) {
    s32 sefHandle;
    BattleUnitSide *actorUnit;

    actorUnit = actor->battleUnit;
    if ((actorUnit != 0) && (actorUnit->motionActor != 0)) {
        sefHandle = actor->modeSefHandle;
        if (sefHandle != 0) {
            sefEffectHandleRelease(sefHandle);
            actor->modeSefHandle = 0;
        }
    }
}

/* The robo key entry; only its kind byte (+0x07) is modeled. */
typedef struct RoboKeyEntry {
    unsigned char unk_00[7];
    signed char kind; /* +0x07 */
} RoboKeyEntry;

/* The value a robo key entry gives: the sequence index of the actor's unit (0 without a unit) by default, 200 for kind 3,
 * and for kind 4 that index plus 10 when the actor's battleKey is below 18 or plus 100 otherwise. */
s32 roboKeyEntryValue(BattleActor *actor, RoboKeyEntry *entry) {
    BattleStats *battleStats;
    BattleStats *unitStats;
    s32 keyValue;

    battleStats = 0;
    if (actor->battleUnit != 0) {
        battleStats = actor->battleUnit->stats;
    }
    keyValue = battleStats->sequenceIndex;
    if (entry != 0) {
        switch (entry->kind) {
        case 3:
            keyValue = 200;
            break;
        case 4:
            if ((u32) actor->battleKey < 18) {
                unitStats = 0;
                if (actor->battleUnit != 0) {
                    unitStats = actor->battleUnit->stats;
                }
                keyValue = unitStats->sequenceIndex + 10;
            } else {
                unitStats = 0;
                if (actor->battleUnit != 0) {
                    unitStats = actor->battleUnit->stats;
                }
                keyValue = unitStats->sequenceIndex + 100;
            }
            break;
        }
    }
    return keyValue;
}

/* 1 when the actor is manually controlled (the unit's unk_8E is 3) or is the leader (BattleActor.isLeader); 0 otherwise. */
s32 roboActorIsManual(BattleActor *actor)
{
    BattleUnitSide *actorUnit;
    BattleStats *battleStats;

    actorUnit = actor->battleUnit;
    battleStats = 0;
    if (actorUnit != 0) {
        battleStats = actorUnit->stats;
    }
    if (battleStats->unk_8E == 3 || actor->isLeader != 0) {
        return 1;
    }
    return 0;
}

/* Sums the unit pool bonus of kind bonusKind and subkind bonusSubKind over the player units. Returns 1 when any player
 * had one; stores the sum in *bonusTotal when bonusTotal is not null. */
s32 roboParamSumMatching(s32 bonusKind, s32 bonusSubKind, s32 *bonusTotal) {
    s32 bonus;
    s32 playerIndex;
    s32 visitedPlayers;
    s32 bonusSum;
    s32 anyMatch;
    BattleActor *actor;

    visitedPlayers = 0;
    bonusSum = 0;
    anyMatch = 0;
    do {
        playerIndex = visitedPlayers;
        visitedPlayers += 1;
        actor = roboBattleUnitGet(playerIndex, "robo_param.euc.c", 0x185);
        if ((battleActorHasUnitHandle(actor) != 0) && (unitPoolBonusGet(actor->battleUnit, bonusKind, bonusSubKind, &bonus) != 0)) {
            anyMatch = 1;
            bonusSum += bonus;
        }
    } while (visitedPlayers < ROBO_BATTLE_PLAYER_COUNT);
    if (bonusTotal != 0) {
        *bonusTotal = bonusSum;
    }
    return anyMatch;
}

/* The percent chance of a combination attack that roboAttackSeqUpdateCombination rolls against: the mode bonus of every player unit plus the chance
 * bonus of every queued tech; 0 unless the actor is the player's. */
const s32 gRoboModeChanceBonus[4] = { 0, 10, 20, 30 };

void roboCombinationChanceGet(BattleActor *actor, s32 *chance) {
    s32 modeBonusSum = 0;
    s32 techBonusSum = 0;
    s32 index;
    BattleActor *playerActor;
    CombatCommand *tech;

    if (roboCurrentIsPlayer(actor) == 0) {
        *chance = 0;
        return;
    }
    for (index = 0; index < ROBO_BATTLE_PLAYER_COUNT; index++) {
        playerActor = roboBattleUnitGet(index, "robo_param.euc.c", 0x1A3);
        if (battleActorHasUnitHandle(playerActor) != 0) {
            modeBonusSum += gRoboModeChanceBonus[ROBO_ACTOR_STATS(playerActor)->activeMode];
        }
    }
    for (index = 0; index < actor->commandCount; index++) {
        tech = roboTechGet(queueGetTechNumber(actor, actor->commands[index]));
        if (tech == 0) {
            assertFailed("pTec", "robo_param.euc.c", 0x1AE);
        }
        techBonusSum += tech->unk_10;
    }
    *chance = modeBonusSum + techBonusSum;
}
