/*
 * Battle effect (SEF, the visual effect system) requests of the battle units and the stat effects; no sound is played here. Original TU 11,
 * 0x00a852d8..0x00a859a0 (12 functions).
 */
#include "common.h"
#include "main/sefEffectRuntime.h"
#include "main/battle_shared.h"
#include "ov02/robo.h"
#include "ov02/item_pool_bonus.h"
#include "ov02/battle_sef.h"
#include "ov02/calc_hit.h"
#include "shared.h"

struct XenoActor;

/* A SEF group id is category << SEF_GROUP_SHIFT | event; the category is the upper nibble. */
#define SEF_GROUP_SHIFT 12
#define SEF_GROUP_CATEGORY_MASK 0xF000
/* The event of a unit's own effect group, spawned and released with its attack code. */
#define SEF_EVENT_BASE 8
/* The number of stat effects and of the words that name them (gStatSefWords holds one word per stat effect). */
#define STAT_SEF_COUNT 0xC
/* The number of status bits read per list (byBit[0] for the bad statuses, byBit[1] for the good ones). */
#define STAT_BIT_COUNT 0x20

/* An empty callback. */
void battleNoOpCallback(void) {
}

/* The base of a command's effect group: 0 for kind 2, 0xC8 for kind 3, the sequence index offset by 0x32 (or 0x64
 * for an entry above BATTLE_UNIT_COUNT) for kind 4, and the unit's sequence index for every other kind. */
s32 commandSefBaseGet(BattleUnit *battleUnit, CombatCommand *command) {
    BattleStats *stats;
    s32 sefBase;

    sefBase = 0;
    switch (command->kind) {
    case 2:
        break;
    case 3:
        sefBase = 0xC8;
        break;
    case 4:
        stats = battleUnit->stats;
        if (stats->lookupKey < BATTLE_UNIT_COUNT) {
            sefBase = stats->sequenceIndex + 0x32;
        } else {
            sefBase = stats->sequenceIndex + 0x64;
        }
        break;
    default:
        sefBase = battleUnit->stats->sequenceIndex;
        break;
    }
    return sefBase;
}

/* The attack code of the attack flags: bit 2 gives 0xF, else bit 4 gives 0x10, bit 8 gives 0x11, bit 0x10 gives 0x12,
 * and no bit gives 0. */
s32 battleAttackCodeFromFlags(s32 attackFlags) {
    s32 attackCode;

    attackCode = 0xF;
    if (!(attackFlags & 2)) {
        attackCode = 0x10;
        if (!(attackFlags & 4)) {
            attackCode = 0x11;
            if (!(attackFlags & 8)) {
                attackCode = !(attackFlags & 0x10) ? 0 : 0x12;
            }
        }
    }
    return attackCode;
}

void sefRequestInitAttached(SefSpawnRequest *sefRequest);

s32 sefSpawnEffectFromRequest(SefSpawnRequest *sefRequest);

/* The actors are stored as pointers here: with the int members the stores of combatSessionSpawnSef and unitSpawnSef move. */
#define REQUEST_ACTOR(member) (*(struct XenoActor **) &sefRequest.member)

/* Spawns the SEF of a command for the attacker and for each target: the group id is the command's category and
 * event. For a target kind of 1 the command's element goes into the target's request word 0x3C. */
void combatSessionSpawnSef(CombatSession *session)
{
    SefSpawnRequest sefRequest;
    Combatant *attacker = &session->attackers[0];
    CombatCommand *command;
    BattleUnit *unit;
    s32 category;
    s32 eventId;
    s32 i;

    command = attacker->command;
    category = commandSefBaseGet(attacker->unit, command);
    eventId = command->eventId;
    if (eventId == 0) {
        return;
    }
    sefRequestInitAttached(&sefRequest);
    unit = attacker->unit;
    REQUEST_ACTOR(sourceActor) = unit->motionActor;
    sefRequest.unk_18 = unit->stats->motionFlags & 0x300;
    REQUEST_ACTOR(children[0]) = unit->children[0];
    sefRequest.effectKey = (category << SEF_GROUP_SHIFT) | eventId;
    session->unk_428 = (category << SEF_GROUP_SHIFT) | eventId;
    REQUEST_ACTOR(children[1]) = unit->children[1];
    REQUEST_ACTOR(children[2]) = unit->children[3];
    for (i = 0; i < session->targetCount; i++) {
        CombatTarget *target = &session->targets[i];
        BattleUnit *targetUnit = target->unit;
        u16 targetKind = target->kindWord;

        sefRequest.unk_3A = targetKind;
        sefRequest.spawnCounter = targetUnit->stats->percent;
        REQUEST_ACTOR(target) = targetUnit->motionActor;
        sefRequest.unk_1C = targetUnit->stats->motionFlags & 0x300;
        sefRequest.unk_20 = targetUnit->stats->lookupKey;
        if ((targetKind & 0xFF) == 1) {
            sefRequest.unk_3C &= SEF_GROUP_CATEGORY_MASK;
            sefRequest.unk_3C |= command->element;
        }
        sefSpawnEffectFromRequest(&sefRequest);
    }
}

/* Spawns one SEF of a unit: the group id is category and event, the actor and target are the unit's motion actor. */
void unitSpawnSef(BattleUnit *battleUnit, s32 category, s32 event) {
    SefSpawnRequest sefRequest;

    sefRequestInitAttached(&sefRequest);
    sefRequest.effectKey = (category << SEF_GROUP_SHIFT) | event;
    REQUEST_ACTOR(sourceActor) = battleUnit->motionActor;
    REQUEST_ACTOR(target) = battleUnit->motionActor;
    REQUEST_ACTOR(children[0]) = battleUnit->children[0];
    REQUEST_ACTOR(children[1]) = battleUnit->children[1];
    REQUEST_ACTOR(children[2]) = battleUnit->children[3];
    sefSpawnEffectFromRequest(&sefRequest);
}

s32 sefReleaseGroupMatches(struct XenoActor *, s32);

/* Releases the SEFs of a unit with the given category and event. */
void unitReleaseSef(BattleUnit *battleUnit, s32 category, s32 event) {
    sefReleaseGroupMatches(battleUnit->motionActor, (category << SEF_GROUP_SHIFT) | event);
}

extern s32 gStatSefWords[];

/* The index of a stat effect word in gStatSefWords, -1 when the word is not one of them. */
s32 statSefIndexOf(s32 wordValue) {
    s32 i;

    for (i = 0; i < STAT_SEF_COUNT; i++) {
        if (gStatSefWords[i] == wordValue) {
            return i;
        }
    }
    return -1;
}

/* The word of a stat effect, indexed by its position. */
s32 battleWordTableGet(s32 battleWordIndex) {
    return gStatSefWords[battleWordIndex];
}

static s32 gStatSefCounts[12];

extern s32 gStatBadSefCodes[];

extern s32 gStatGoodSefCodes[];

void *memset(void *destination, int value, unsigned int count);

s32 sefGroupHasMatch(struct XenoActor *, s32);

/* Counts the stat effects of the unit's bad and good status bits, then spawns the effect of every stat that has a
 * count and releases the effect of every stat that has none. */
void unitUpdateStatSefs(BattleUnit *battleUnit)
{
    s32 i;
    s32 index;
    s32 event;

    memset(gStatSefCounts, 0, STAT_SEF_COUNT * sizeof(s32));
    for (i = 0; i < STAT_BIT_COUNT; i++) {
        if (battleUnit->stats->byBit[0][i] != 0) {
            if (gStatBadSefCodes[i] != 0) {
                index = statSefIndexOf(gStatBadSefCodes[i]);
                if (index >= 0) {
                    gStatSefCounts[index]++;
                }
            }
        }
    }
    for (i = 0; i < STAT_BIT_COUNT; i++) {
        if (battleUnit->stats->byBit[1][i] != 0) {
            if (gStatGoodSefCodes[i] != 0) {
                index = statSefIndexOf(gStatGoodSefCodes[i]);
                if (index >= 0) {
                    gStatSefCounts[index]++;
                }
            }
        }
    }
    for (i = 0; i < STAT_SEF_COUNT; i++) {
        event = battleWordTableGet(i);
        if (gStatSefCounts[i] > 0) {
            if (sefGroupHasMatch(battleUnit->motionActor, (ROBO_EFFECT_CATEGORY << SEF_GROUP_SHIFT) | event) == 0) {
                unitSpawnSef(battleUnit, ROBO_EFFECT_CATEGORY, event);
            }
        } else {
            if (sefGroupHasMatch(battleUnit->motionActor, (ROBO_EFFECT_CATEGORY << SEF_GROUP_SHIFT) | event) != 0) {
                unitReleaseSef(battleUnit, ROBO_EFFECT_CATEGORY, event);
            }
        }
    }
}

/* Respawns the unit's base action effect and, when its pool bonus gives an attack code, the code's effect. */
void battleUnitRefreshActionCode(BattleUnit *battleUnit) {
    s32 actionFlags;
    s32 actionCode;

    unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, SEF_EVENT_BASE);
    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
        }
    }
}

/* Releases the unit's base action effect, the attack code's effect and every stat effect. */
void unitSendAttackSefs(BattleUnit *battleUnit) {
    s32 actionFlags;
    s32 actionCode;
    s32 i;

    unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, SEF_EVENT_BASE);
    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
        }
    }
    i = 0;
    /* kept: a for loop over the same calls is NOTSTRICT (the do/while shape decides the codegen) */
    do {
        unitReleaseSef(battleUnit, ROBO_EFFECT_CATEGORY, battleWordTableGet(i));
        i++;
    } while (i < STAT_SEF_COUNT);
}

void sefRunGroupEffectFrames(struct XenoActor *actor, s32 groupKey, float frames, float frameStep);

/* Restarts the unit's base action effect and runs it with frames 120.0f and step 20.0f; the attack code's effect
 * gets the same treatment. */
void unitRestartAttackSefs(BattleUnit *battleUnit) {
    s32 actionFlags;
    s32 actionCode;

    unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, SEF_EVENT_BASE);
    unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, SEF_EVENT_BASE);
    sefRunGroupEffectFrames(battleUnit->motionActor,
        (battleUnit->stats->sequenceIndex << SEF_GROUP_SHIFT) | SEF_EVENT_BASE, 120.0f, 20.0f);

    if (unitPoolBonusGet(battleUnit, 3, 1, &actionFlags) != 0) {
        actionCode = battleAttackCodeFromFlags(actionFlags);
        if (actionCode != 0) {
            actionCode |= battleUnit->stats->sequenceIndex << SEF_GROUP_SHIFT;
            unitReleaseSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
            unitSpawnSef(battleUnit, battleUnit->stats->sequenceIndex, actionCode);
            sefRunGroupEffectFrames(battleUnit->motionActor,
                (battleUnit->stats->sequenceIndex << SEF_GROUP_SHIFT) | actionCode, 120.0f, 20.0f);
        }
    }
}

/* Stat effect words, the counts they are matched against and the bad and good status codes. */
s32 gStatSefWords[12] = {
    10, 11, 12, 22, 23, 24, 25, 26,
    27, 28, 29, 30
};
s32 gStatBadSefCodes[32] = {
    22, 23, 24, 28, 28, 28, 28, 28,
    28, 10, 11, 12, 25, 28, 26, 27,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};
s32 gStatGoodSefCodes[32] = {
    0, 0, 0, 0, 0, 29, 29, 29,
    29, 30, 30, 30, 30, 30, 30, 30,
    30, 30, 30, 30, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};
