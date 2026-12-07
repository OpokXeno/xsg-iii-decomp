/*
 * Growth records of the party: one ExpRecord per character key (experience, skill points, learned ethers, tech attacks,
 * skills and special attacks), the level ups and their stat growth, and a few damage helpers of the battle slots.
 */
#include "common.h"
#include "ov02/battle_data_records.h"
#include "ov02/item_pool_bonus.h"
#include "ov02/exp_record.h"
#include "ov02/battle_inventory.h"
#include "ov02/battleMapRecord.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "main/battle_shared.h"
#include "ov02/boost_gauge.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/battle_unit_slots.h"
#include "ov02/calc.h"

void *memset(void *destination, int value, unsigned int count);

/* The growth stats: each is an index of ExpRecord.growth, applied by growthApply to the BattleStats field named here. */
enum GrowthStat {
    GROWTH_PHYS_ATTACK,
    GROWTH_PHYS_DEFENCE,
    GROWTH_MAG_ATTACK,
    GROWTH_MAG_DEFENCE,
    GROWTH_HIT_RATE,
    GROWTH_EVADE_RATE,
    GROWTH_ROLL_BIAS,
    GROWTH_CRIT_RATE,
    GROWTH_MAX_BREAK,
    GROWTH_MAX_HP,
    GROWTH_MAX_EP
};

/* Fills every growth record: clears them, then each character learns the ethers of its entryNumbers and the special attack
 * of its fallbackValue. */
void expRecordsInit(void)
{
    BattleStats *unitRecord;
    unsigned char *kinds;
    unsigned char *fallbackKey;
    int entriesLeft;
    int i;

    memset(&gExpRecords, 0, BATTLE_UNIT_COUNT * EXP_RECORD_SIZE);
    i = 1;
    do {
        entriesLeft = 4;
        unitRecord = batUnitRecordGet(i);
        kinds = unitRecord->entryNumbers;
        do {
            if (*kinds != 0) {
                etherLearn(i, *kinds);
            }
            entriesLeft--;
            kinds++;
        } while (entriesLeft >= 0);
        fallbackKey = &unitRecord->fallbackValue;
        if (*fallbackKey != 0) {
            specialAttackLearn(i, *fallbackKey);
        }
        i++;
    } while (i < BATTLE_UNIT_COUNT);
}

/* Returns the EXP_RECORD_SIZE-byte record recordNumber (1-based) of gExpRecords, or null when recordNumber is out of range. */
ExpRecord *expRecordGet(s32 recordNumber) {
    if (!(recordNumber < BATTLE_UNIT_COUNT)) {
        return 0;
    }
    return &gExpRecords[recordNumber - 1];
}

/* Learns ether flagNumber (1-based, 1..EXP_ETHER_BITS; slotFlags) in record recordNumber; returns 1 when set, 0 when out of range. */
s32 etherLearn(s32 recordNumber, s32 flagNumber)
{
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int) flagNumber >= EXP_ETHER_BITS) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0; /* kept: this store decides the emitted order; the code does not match without it */
    expRecordGet(recordNumber)->learnedEthers[flagBitPosition / 8] |= 1 << (flagBitPosition % 8);
    return 1;
}

/* Tests whether ether flagNumber is learned in record recordNumber. A recordNumber of BATTLE_UNIT_COUNT or more looks flagNumber up in
 * the entry numbers of that battle unit instead; 0 when out of range or clear. */
s32 etherIsLearned(s32 recordNumber, s32 flagNumber)
{
    s32 flagBitPosition;
    s32 i;

    flagBitPosition = flagNumber - 1;
    if ((unsigned int) flagBitPosition >= EXP_ETHER_BITS) {
        return 0;
    }
    if (recordNumber >= BATTLE_UNIT_COUNT) {
        for (i = 0; i < UNIT_RECORD_ENTRY_COUNT; i++) {
            if (batUnitRecordGet(recordNumber)->entryNumbers[i] == flagNumber) {
                return 1;
            }
        }
        return 0;
    }
    /* kept: reusing flagNumber for the bit position decides the emitted order; the code does not match without it */
    flagNumber = flagBitPosition;
    return ((unsigned int) expRecordGet(recordNumber)->learnedEthers[flagNumber / 8] >> (flagNumber % 8)) & 1;
}

/* Learns skill flagNumber (1-based, 1..EXP_SKILL_BITS; flagBits) in record recordNumber: returns 1 when set, 0 when it is out of range. */
s32 skillLearn(s32 recordNumber, s32 flagNumber)
{
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int) flagNumber >= EXP_SKILL_BITS) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0; /* kept: this store decides the emitted order; the code does not match without it */
    expRecordGet(recordNumber)->learnedSkills[flagBitPosition / 8] |= 1 << (flagBitPosition % 8);
    return 1;
}

/* Tests whether skill flagNumber (1-based, 1..EXP_SKILL_BITS) is learned in record recordNumber: returns 1 when it is, 0 when it is clear or out of range. */
s32 skillIsLearned(s32 recordNumber, s32 flagNumber)
{
    ExpRecord *expRecord;
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int)flagNumber >= EXP_SKILL_BITS) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0; /* kept: this store decides the emitted order; the code does not match without it */
    expRecord = expRecordGet(recordNumber);
    return ((unsigned int)expRecord->learnedSkills[flagBitPosition / 8] >> (flagBitPosition % 8)) & 1;
}

/* Forgets skill flagNumber (1-based, 1..EXP_SKILL_BITS) of record recordNumber: returns 1 when the flag was in range, 0 when
 * it was not. Sibling of skillIsLearned, which tests instead of clearing. */
s32 skillForget(s32 recordNumber, s32 flagNumber)
{
    ExpRecord *expRecord;
    s32 flagBitPosition;

    flagNumber = flagNumber - 1;
    if ((unsigned int)flagNumber >= EXP_SKILL_BITS) {
        return 0;
    }
    flagBitPosition = flagNumber;
    flagNumber = 0; /* kept: this store decides the emitted order; the code does not match without it */
    expRecord = expRecordGet(recordNumber);
    expRecord->learnedSkills[flagBitPosition / 8] &= ~(1 << (flagBitPosition % 8));
    return 1;
}

/* Learns tech attack flagNumber (1-based, 1..EXP_ITEM_FLAG_BITS; itemFlags) in record recordNumber when the character's mask and the
 * action mask of the tech attack share a bit; returns 1 when set, 0 when out of range or no bit is shared. */
s32 techAttackLearn(s32 recordNumber, s32 flagNumber)
{
    ExpRecord *expRecord;
    s32 flagBitPosition;
    u16 unitMask;
    u16 itemMask;

    flagBitPosition = flagNumber - 1;
    if ((unsigned int)flagBitPosition >= EXP_ITEM_FLAG_BITS) {
        return 0;
    }
    unitMask = battleCharacterMaskGet(recordNumber);
    itemMask = battleArtsEntryGet(flagNumber)->actionMask;
    unitMask = unitMask & itemMask;
    if (!unitMask) {
        return 0;
    }
    /* kept: reusing flagNumber for the bit position decides the emitted order; the code does not match without it */
    flagNumber = flagBitPosition;
    expRecord = expRecordGet(recordNumber);
    expRecord->learnedTechAttacks[flagNumber / 8] |= 1 << (flagNumber % 8);
    return 1;
}

/* Tests whether tech attack slotNumber (1-based, 1..EXP_ITEM_FLAG_BITS) is learned in record recordNumber, when the
 * character's mask allows it; 0 when out of range, masked off or clear. */
s32 techAttackIsLearned(s32 recordNumber, s32 slotNumber)
{
    s32 masked;
    s32 flagBitPosition;

    masked = 0;
    flagBitPosition = slotNumber - 1;
    if ((unsigned int)flagBitPosition >= EXP_ITEM_FLAG_BITS) {
        return masked;
    }
    masked = battleCharacterMaskGet(recordNumber);
    masked &= battleArtsEntryGet(slotNumber)->actionMask;
    if (!masked) {
        return 0;
    }
    /* kept: reusing slotNumber for the bit position decides the emitted order; the code does not match without it */
    slotNumber = flagBitPosition;
    return (((unsigned int)expRecordGet(recordNumber)->learnedTechAttacks[slotNumber / 8]) >> (slotNumber % 8)) & 1;
}

/* Learns special attack ownerSlot (actionKeys) in record recordNumber when the character's mask and the action mask of the
 * attack share a bit. Returns 1 when it is there or was put in a free entry, 0 otherwise. */
s32 specialAttackLearn(s32 recordNumber, s32 ownerSlot)
{
    s32 i;
    u16 unitMask;
    u16 actionMask;

    if ((u32) (ownerSlot - 1) >= 0x36) {
        return 0;
    }
    unitMask = battleCharacterMaskGet(recordNumber);
    actionMask = battleSpecialEntryGet(ownerSlot)->actionMask;
    unitMask = unitMask & actionMask;
    if (!unitMask) {
        return 0;
    }
    for (i = 0; i < EXP_RECORD_ACTION_KEYS; i++) {
        if (expRecordGet(recordNumber)->specialAttacks[i] == ownerSlot) {
            return 1;
        }
    }
    for (i = 0; i < EXP_RECORD_ACTION_KEYS; i++) {
        if (expRecordGet(recordNumber)->specialAttacks[i] == 0) {
            expRecordGet(recordNumber)->specialAttacks[i] = ownerSlot;
            return 1;
        }
    }
    return 0;
}

/* Returns 1 when special attack ownerSlot is one of the actionKeys of record recordNumber and its action mask is in the unit's word, 0
 * otherwise. A recordNumber of BATTLE_UNIT_COUNT or more tests the fallback value of that battle unit instead. */
s32 specialAttackIsLearned(s32 recordNumber, s32 ownerSlot)
{
    s32 unitMask;
    s32 keyIndex;

    if ((u32) (ownerSlot - 1) >= 0x36) {
        return 0;
    }
    if (recordNumber >= BATTLE_UNIT_COUNT) {
        /* A loop of one pass: the plain test does not match. */
        for (keyIndex = 0; keyIndex < 1; keyIndex++) {
            if (batUnitRecordGet(recordNumber)->fallbackValue == ownerSlot) {
                return 1;
            }
        }
        return 0;
    }
    unitMask = battleCharacterMaskGet(recordNumber);
    if (!(unitMask & battleSpecialEntryGet(ownerSlot)->actionMask)) {
        return 0;
    }
    for (keyIndex = 0; keyIndex < EXP_RECORD_ACTION_KEYS; keyIndex++) {
        if (expRecordGet(recordNumber)->specialAttacks[keyIndex] == ownerSlot) {
            return 1;
        }
    }
    return 0;
}

/* Returns the use count of action key key in record recordNumber, 0 when the key is not there or the record is out of range. */
short specialAttackUseCountGet(s32 recordNumber, s32 key)
{
    s32 i;

    if ((unsigned int) (key - 1) >= 0x36) {
        return 0;
    }
    if (recordNumber >= BATTLE_UNIT_COUNT) {
        return 0;
    }
    for (i = 0; i < EXP_RECORD_ACTION_KEYS; i++) {
        if (expRecordGet(recordNumber)->specialAttacks[i] == key) {
            return expRecordGet(recordNumber)->actionCounts[i].sv;
        }
    }
    return 0;
}

/* Adds one use to action key key of record recordNumber, clamping its count to 0..ACTION_COUNT_MAX. */
void specialAttackUseCountIncrement(s32 recordNumber, s32 key)
{
    s32 i;

    if ((unsigned int)(key - 1) >= 0x36) {
        return;
    }
    if (recordNumber >= BATTLE_UNIT_COUNT) {
        return;
    }
    for (i = 0; i < EXP_RECORD_ACTION_KEYS; i++) {
        if (expRecordGet(recordNumber)->specialAttacks[i] == key) {
            expRecordGet(recordNumber)->actionCounts[i].up += 1;
            if (expRecordGet(recordNumber)->actionCounts[i].sv < 0) {
                expRecordGet(recordNumber)->actionCounts[i].sv = 0;
            } else if (expRecordGet(recordNumber)->actionCounts[i].sv > ACTION_COUNT_MAX) {
                expRecordGet(recordNumber)->actionCounts[i].sv = ACTION_COUNT_MAX;
            } else {
                /* kept: the original calls expRecordGet here too and drops the result */
                expRecordGet(recordNumber);
            }
        }
    }
}

/* Level for a tally (the use count of a special attack, or the kill counter of a battle slot): the thresholds are 6, 15, 27, ...
 * (each step grows by 3 more). Returns the number of thresholds reached, minus one. */
s32 levelFromTally(s32 tally)
{
    s32 threshold;
    s32 thresholdStep;
    s32 level;

    threshold = 6;
    level = 2;
    if (tally >= threshold)
    {
        thresholdStep = 6;
        do
        {
            thresholdStep += 3;
            threshold += thresholdStep;
            level += 1;
        }
        while (tally >= threshold);
    }
    return level - 1;
}

/* The level of special attack key: the level of its use count (specialAttackUseCountGet), clamped to 1..BATTLE_LEVEL_MAX. */
s32 specialAttackLevelGet(s32 recordNumber, s32 key)
{
    s32 level;
    s32 useCount;

    useCount = specialAttackUseCountGet(recordNumber, key);
    level = levelFromTally(useCount);
    if (level <= 0)
    {
        level = 1;
    }
    else if (level > BATTLE_LEVEL_MAX)
    {
        level = BATTLE_LEVEL_MAX;
    }
    return level;
}

/* The level of battle slot slotNumber from its kill counter (BattleStats.killCount, a counter used for special attack
 * levels, not the skill points of the record), clamped to 1..BATTLE_LEVEL_MAX. */
s32 slotLevelGet(s32 slotNumber)
{
    s32 level;

    level = levelFromTally(battleEntrySlot(slotNumber)->killCount);
    if (level <= 0)
    {
        level = 1;
    }
    else if (level > BATTLE_LEVEL_MAX)
    {
        level = BATTLE_LEVEL_MAX;
    }
    return level;
}

/* Adds gain to the experience of record key and levels its battle entry up while the points to the next level are used up.
 * Returns the number of levels gained; 0 when the entry is at EXP_LEVEL_LIMIT or no level was reached. */
s32 expAdd(s32 key, s32 gain)
{
    s32 levelsGained;
    s32 level;
    s32 expStep;
    s32 newPoints;
    s32 newExpToNext;
    ExpRecord *expRecord;
    BattleStats *battleEntry;

    levelsGained = 0;
    expRecord = expRecordGet(key);
    battleEntry = battleEntrySlot(key);
    if (battleEntry->expLevel >= EXP_LEVEL_LIMIT) {
        return 0;
    }
    newPoints = expRecord->exp + gain;
    newExpToNext = expRecord->expToNext - gain;
    expRecord->exp = newPoints;
    expRecord->expToNext = newExpToNext;
    if (newExpToNext > 0) {
        return 0;
    }
    do {
        level = (u8) battleEntry->expLevel;
        levelsGained++;
        level++;
        battleEntry->expLevel = level;
        expStep = ((PackedExpWord *)battleExpNeededGet((signed char)level))->expForLevel;
        expRecord->expToNext = expRecord->expToNext + expStep;
        growthApply(key);
        /* kept: the original calls unitGetValueById here and drops the result */
        unitGetValueById(key);
    } while (expRecord->expToNext <= 0);
    return levelsGained;
}

/* Moves each growth stat of record key toward its form target (level 100) by a rounded share of the gap that depends on
 * expLevel, then clamps the battle entry's stat to its range. */
void growthApply(s32 key)
{
    PartyGrowthEntry *form;
    ExpRecord *expRecord;
    BattleStats *battleEntry;
    s32 delta;
    s32 targetGrowth;
    s32 appliedGrowth;
    s32 newGrowth;
    s32 cap;
    s32 newStat;
    s32 growthIndex;

    form = battleGrowthEntryGet(key);
    expRecord = expRecordGet(key);
    battleEntry = battleEntrySlot(key);
    for (growthIndex = 0; growthIndex < EXP_RECORD_GROWTH_COUNT; growthIndex++) {
        targetGrowth = form->growth.target[growthIndex];
        appliedGrowth = expRecord->growth[growthIndex];
        newGrowth = (100 * (targetGrowth - appliedGrowth) / (100 - battleEntry->expLevel) + 25) / 50 + appliedGrowth;
        expRecord->growth[growthIndex] = newGrowth;
        delta = newGrowth - appliedGrowth;
        switch (growthIndex) {
        case GROWTH_PHYS_ATTACK:
            battleEntry->physAttack += delta;
            if (battleEntry->physAttack < 0) {
                battleEntry->physAttack = 0;
            } else if (battleEntry->physAttack > STAT_MAX) {
                battleEntry->physAttack = STAT_MAX;
            }
            break;
        case GROWTH_PHYS_DEFENCE:
            battleEntry->physDefence += delta;
            if (battleEntry->physDefence < 0) {
                battleEntry->physDefence = 0;
            } else if (battleEntry->physDefence > STAT_MAX) {
                battleEntry->physDefence = STAT_MAX;
            }
            break;
        case GROWTH_MAG_ATTACK:
            battleEntry->magAttack += delta;
            if (battleEntry->magAttack < 0) {
                battleEntry->magAttack = 0;
            } else if (battleEntry->magAttack > STAT_MAX) {
                battleEntry->magAttack = STAT_MAX;
            }
            break;
        case GROWTH_MAG_DEFENCE:
            battleEntry->magDefence += delta;
            if (battleEntry->magDefence < 0) {
                battleEntry->magDefence = 0;
            } else if (battleEntry->magDefence > STAT_MAX) {
                battleEntry->magDefence = STAT_MAX;
            }
            break;
        case GROWTH_HIT_RATE:
            newStat = battleEntry->hitRate + delta;
            if (newStat < 0) {
                newStat = 0;
            } else if (newStat > PERCENT_MAX) {
                newStat = PERCENT_MAX;
            }
            battleEntry->hitRate = newStat;
            break;
        case GROWTH_EVADE_RATE:
            newStat = battleEntry->evadeRate + delta;
            if (newStat < 0) {
                newStat = 0;
            } else if (newStat > PERCENT_MAX) {
                newStat = PERCENT_MAX;
            }
            battleEntry->evadeRate = newStat;
            break;
        case GROWTH_ROLL_BIAS:
            newStat = battleEntry->speed + delta;
            if (newStat < 0) {
                newStat = 0;
            } else if (newStat > PERCENT_MAX) {
                newStat = PERCENT_MAX;
            }
            battleEntry->speed = newStat;
            break;
        case GROWTH_MAX_HP:
            battleEntry->maxHp += delta;
            /* HP cap by lookupKey tier: below 13, below BATTLE_UNIT_COUNT, and the rest */
            if (battleEntry->lookupKey < 13) {
                cap = 9999;
            } else if (battleEntry->lookupKey < BATTLE_UNIT_COUNT) {
                cap = 99999;
            } else {
                cap = 999999;
            }
            if (battleEntry->maxHp < 0) {
                battleEntry->maxHp = 0;
            } else if (battleEntry->maxHp > cap) {
                battleEntry->maxHp = cap;
            }
            break;
        case GROWTH_MAX_EP:
            battleEntry->maxEp += delta;
            if (battleEntry->maxEp < 0) {
                battleEntry->maxEp = 0;
            } else if (battleEntry->maxEp > STAT_MAX) {
                battleEntry->maxEp = STAT_MAX;
            }
            break;
        case GROWTH_CRIT_RATE:
            newStat = battleEntry->critRate + delta;
            if (newStat < 0) {
                newStat = 0;
            } else if (newStat > PERCENT_MAX) {
                newStat = PERCENT_MAX;
            }
            battleEntry->critRate = newStat;
            break;
        case GROWTH_MAX_BREAK:
            battleEntry->maxBreak += delta;
            if (battleEntry->maxBreak < 0) {
                battleEntry->maxBreak = 0;
            } else if (battleEntry->maxBreak > STAT_MAX) {
                battleEntry->maxBreak = STAT_MAX;
            }
            break;
        }
    }
}

/* Applies the learn table entry of character key (1-based, below 13) at level groupNumber: its kind picks what is learned
 * (an ether, a tech attack, a special attack or a skill). Returns the group entry, or 0 when key or group is out of range or the kind is
 * unknown. */
LearnGroupEntry *groupEntryApply(s32 key, s32 groupNumber)
{
    LearnGroup *entryGroup;

    if (key != 0 && key < 13) {
        entryGroup = battleLevelLearnEntryGet(groupNumber);
        if (entryGroup != 0) {
            switch (entryGroup->entries[key - 1].kind) {
            case GROUP_KIND_ETHER:
                etherLearn(key, entryGroup->entries[key - 1].id);
                break;
            case GROUP_KIND_TECH_ATTACK:
                techAttackLearn(key, entryGroup->entries[key - 1].id);
                break;
            case GROUP_KIND_SPECIAL_ATTACK:
                specialAttackLearn(key, entryGroup->entries[key - 1].id);
                break;
            case GROUP_KIND_SKILL:
                skillLearn(key, entryGroup->entries[key - 1].id);
                break;
            default:
                return 0;
            }
        } else {
            return 0;
        }
    } else {
        return 0;
    }
    return &entryGroup->entries[key - 1];
}

/* Adds pointsDelta to the skill points (expPoints) of record recordNumber and clamps them to 0..EXP_POINTS_MAX. */
void skillPointsAdd(s32 recordNumber, s32 pointsDelta) {
    s32 skillPoints;
    ExpRecord *expRecord;

    expRecord = expRecordGet(recordNumber);
    skillPoints = expRecord->skillPoints + pointsDelta;
    expRecord->skillPoints = skillPoints;
    if (skillPoints < 0) {
        expRecord->skillPoints = 0;
        return;
    }
    if (skillPoints > EXP_POINTS_MAX) {
        expRecord->skillPoints = EXP_POINTS_MAX;
    }
}

/* The record class of battle slot slotNumber from its class flags: 0x802 when bit 4 is set; otherwise 2 when bit 1 is set,
 * 4 when bit 2 is set, and 6 or 0xB for bit 8 set or clear. */
s32 battleGetRecordClass(BattleUnit *battleUnit, BattleUnit *targetUnit, s32 slotNumber)
{
    s32 recordClass;
    u8 classFlags;

    classFlags = battleItemRecordGet(slotNumber)->classFlags;
    recordClass = 0x802;
    if (!(classFlags & 4))
    {
        recordClass = 2;
        if (!(classFlags & 1))
        {
            recordClass = 4;
            if (!(classFlags & 2))
            {
                recordClass = (classFlags & 8) ? (6) : (0xB);
            }
        }
    }
    return recordClass;
}

/* The amount of battle slot slotNumber for effect kind: a quarter of statBits times max HP (kind 1 or 4) or max EP (kind 2),
 * raised by the pool bonus of the unit; for kind 0x10 the low nibble of statBits, scaled by 25 or 5 when bit 0x1000 or
 * 0x2000 is set; for kind 0x20 statBits itself. */
s32 battleSlotAmountGet(BattleUnit *attacker, BattleUnit *targetUnit, s32 slotNumber, s32 effectKind)
{
    s32 statBits;
    s32 slotAmount = 0;
    s32 bonus;

    /* kept: the original calls battleItemRecordGet here and drops the slotAmount */
    battleItemRecordGet(slotNumber);
    statBits = battleItemRecordGet(slotNumber)->statBits;
    if (effectKind & 5) {
        slotAmount = targetUnit->stats->maxHp * statBits / 4;
        if (unitPoolBonusGet(targetUnit, 0xC, 2, &bonus) != 0) {
            slotAmount += slotAmount * bonus / 100;
        }
    } else if (effectKind & 2) {
        slotAmount = targetUnit->stats->maxEp * statBits / 4;
        if (unitPoolBonusGet(targetUnit, 0xC, 2, &bonus) != 0) {
            slotAmount += slotAmount * bonus / 100;
        }
    } else if (effectKind & 0x10) {
        slotAmount = statBits & 0xF;
        if (statBits & 0x1000) {
            slotAmount *= 0x19;
        } else if (statBits & 0x2000) {
            slotAmount *= 5;
        }
    } else if (effectKind & 0x20) {
        slotAmount = statBits;
    }
    return slotAmount;
}

#define CLAMP_FIELD(field, low, high) ((field) < (low) ? ((field) = (low)) : (field) > (high) ? ((field) = (high)) : (field))

/* Applies battle slot slotNumber of the attacker to unit: HP and EP changes, a stat reset, the stat changes of its statBits
 * (SLOT_STAT_*), experience points, and a roll by its chance that sets the stats of the slot's row. */
void battleSlotApply(BattleUnit *attacker, BattleUnit *targetUnit, s32 slotNumber)
{
    CombatCommand *command;
    BattleStats *battleEntry;
    u8 classFlags;
    s32 bits;
    s32 amount;
    s32 newStat;
    s32 cap;

    command = battleItemRecordGet(slotNumber);
    classFlags = command->classFlags;
    if ((classFlags & 1) || (classFlags & 4)) {
        calcHp(targetUnit, battleSlotAmountGet(attacker, targetUnit, slotNumber, 1));
    }
    if (classFlags & 2) {
        calcEp(targetUnit, battleSlotAmountGet(attacker, targetUnit, slotNumber, 2));
    }
    if (classFlags & 8) {
        calcStatReset(targetUnit, command->statRow, command->statMask);
    }
    if (classFlags & 0x10) {
        bits = battleItemRecordGet(slotNumber)->statBits;
        battleEntry = battleEntrySlot(targetUnit->stats->lookupKey);
        amount = battleSlotAmountGet(attacker, targetUnit, slotNumber, 0x10);
        if (bits & SLOT_STAT_PHYS_ATTACK) {
            battleEntry->physAttack += amount;
            CLAMP_FIELD(battleEntry->physAttack, 0, STAT_MAX);
        }
        if (bits & SLOT_STAT_PHYS_DEFENCE) {
            battleEntry->physDefence += amount;
            CLAMP_FIELD(battleEntry->physDefence, 0, STAT_MAX);
        }
        if (bits & SLOT_STAT_HIT_RATE) {
            newStat = battleEntry->hitRate + amount;
            CLAMP_FIELD(newStat, 0, PERCENT_MAX);
            battleEntry->hitRate = newStat;
        }
        if (bits & SLOT_STAT_EVADE_RATE) {
            newStat = battleEntry->evadeRate + amount;
            CLAMP_FIELD(newStat, 0, PERCENT_MAX);
            battleEntry->evadeRate = newStat;
        }
        if (bits & SLOT_STAT_MAG_ATTACK) {
            battleEntry->magAttack += amount;
            CLAMP_FIELD(battleEntry->magAttack, 0, STAT_MAX);
        }
        if (bits & SLOT_STAT_MAG_DEFENCE) {
            battleEntry->magDefence += amount;
            CLAMP_FIELD(battleEntry->magDefence, 0, STAT_MAX);
        }
        if (bits & SLOT_STAT_AGILITY) {
            newStat = battleEntry->speed + amount;
            CLAMP_FIELD(newStat, 1, PERCENT_MAX);
            battleEntry->speed = newStat;
        }
        if (bits & SLOT_STAT_LUCK) {
            newStat = battleEntry->critRate + amount;
            CLAMP_FIELD(newStat, 1, PERCENT_MAX);
            battleEntry->critRate = newStat;
        }
        if (bits & SLOT_STAT_MAX_HP) {
            battleEntry->maxHp += amount;
            /* HP cap by lookupKey tier: below 13, below BATTLE_UNIT_COUNT, and the rest */
            if (battleEntry->lookupKey < 13) {
                cap = 9999;
            } else if (battleEntry->lookupKey < BATTLE_UNIT_COUNT) {
                cap = 99999;
            } else {
                cap = 999999;
            }
            CLAMP_FIELD(battleEntry->maxHp, 0, cap);
        }
        if (bits & SLOT_STAT_MAX_EP) {
            battleEntry->maxEp += amount;
            CLAMP_FIELD(battleEntry->maxEp, 0, STAT_MAX);
        }
        if (bits & SLOT_STAT_GAUGE_PERCENT) {
            battleEntry->gaugePercent += amount;
            CLAMP_FIELD(battleEntry->gaugePercent, 0, 100);
        }
    }
    if (classFlags & 0x20) {
        amount = battleSlotAmountGet(attacker, targetUnit, slotNumber, 0x20);
        expRecordGet(targetUnit->stats->lookupKey)->skillPoints += amount;
        CLAMP_FIELD(expRecordGet(targetUnit->stats->lookupKey)->skillPoints, 0, EXP_POINTS_MAX);
    }
    if (classFlags & 0x40) {
        if (battleRollPercent(command->chance) != 0) {
            calcStatSet(targetUnit, command->statRow, command->statMask);
        }
    }
}
