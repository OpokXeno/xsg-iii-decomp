/*
 * The two stat pools of a battle (BattleStats of the playable units and of the enemies), their load from the party
 * records, the E.S. stat combination of two pilots and the copy of the results back to the party records.
 */
#include "common.h"
#include "ov02/exp_record.h"
#include "ov02/battle_data_records.h"
#include "ov02/calc.h"
#include "main/battle_shared.h"
#include "ov02/robo.h"
#include "ov02/battle_unit_equip.h"
#include "ov02/battle_unit_steps.h"

void battleEntryApplyKeyFixup(BattleStats *combinedStats, int primaryKey, int secondaryKey);
void *memset(void *destination, int value, unsigned int count);

/* Keys below BATTLE_UNIT_COUNT live in pool A (10 entries); the others in pool B (5 entries). */
#define BATTLE_POOL_A_COUNT 10
#define BATTLE_POOL_B_COUNT 5

void battleEntryNoop(void) {

}

BattleStats * battleEntrySlot(int key) {
    if (key >= BATTLE_UNIT_COUNT) {
        return 0;
    }
    return gBattleKeySlots + (key - 1);
}

/* The record battleStartEquipmentGet returns: three weapon keys, then the armor, accessories, frame, generator and cpu keys. */
typedef struct BattleRecord14 {
    u16 weapons[3];     /* +0x00 */
    u16 armor;          /* +0x06 */
    u16 accessories[3]; /* +0x08 */
    u16 frame;          /* +0x0E */
    u16 generator;      /* +0x10 */
    u16 cpu;            /* +0x12 */
} BattleRecord14;

u8 *battleStartEquipmentGet(s32 entryNumber);

/* kept: one unaligned member; the alignment 1 of the struct gives lwl/lwr. */
typedef struct ExpWord {
    UnalignedU32 expValue;
} ExpWord;

/* Loads the battle stats of keys 1..17: each slot is set up by battleEntryLoadBase, the experience record takes the
 * form's exp value and growth halves, the slot takes the equip keys, and each weapon key is resolved to its template joint. */
void battleEntriesLoadFromRecords(void) {
    BattleStats *battleUnitStats;
    ExpRecord *expRecord;
    u16 *formHalves;
    BattleRecord14 *equipKeys;
    s32 key;
    s32 i;
    u16 weaponKey;
    s16 weaponKeySigned;

    for (key = 1; key < 18; key++) {
        battleUnitStats = battleEntrySlot(key);
        battleGrowthEntryGet(key);
        expRecord = expRecordGet(key);
        battleEntryLoadBase(battleUnitStats, key);
        expRecord->expToNext = ((ExpWord *) battleExpNeededGet(battleUnitStats->expLevel))->expValue;
        formHalves = (u16 *) battleGrowthEntryGet(key);
        for (i = 0; i < 11; i++) {
            /* kept: formHalves[i] compiles differently from this byte-offset read. */
            expRecord->growth[i] = *(u16 *) ((u8 *) formHalves + (i << 1));
        }
        equipKeys = (BattleRecord14 *) battleStartEquipmentGet(key);
        for (i = 0; i < 3; i++) {
            weaponKey = equipKeys->weapons[i];
            battleUnitStats->weapons[i] = weaponKey;
            weaponKeySigned = (s16) weaponKey;
            if (weaponKeySigned != 0) {
                battleUnitStats->joints[i] = battleWeaponEntryGet(weaponKeySigned)->joint;
            }
        }
        battleUnitStats->weapons[3] = 0;
        battleUnitStats->armor = equipKeys->armor;
        for (i = 0; i < 3; i++) {
            battleUnitStats->accessories[i] = equipKeys->accessories[i];
        }
        battleUnitStats->frame = equipKeys->frame;
        battleUnitStats->generator = equipKeys->generator;
        battleUnitStats->cpu = equipKeys->cpu;
        battleUnitStats->unk_8E = 3;
    }
}

/* Bytes of the character record batUnitRecordGet returns: the head of a pool entry, which the code reads as the unit's
 * BattleStats. */
#define BATTLE_BASE_RECORD_BYTES 0x38
/* BattleStats.motionFlags bit that sets mode number 1 (BattleStats.modeNumber) in the new entry. */
#define BATTLE_BASE_FLAG_MODE_ONE 0x20

/* Rebuilds a pool entry from the base record of the key. */
void battleEntryLoadBase(BattleStats *poolRow, s32 key) {
    memset(poolRow, 0, sizeof(BattleStats));
    /* The builtin: plain memcpy is emitted as a call here (35 words differ). */
    __builtin_memcpy(poolRow, batUnitRecordGet(key), BATTLE_BASE_RECORD_BYTES);
    poolRow->lookupKey = key;
    poolRow->hp = poolRow->maxHp;
    poolRow->ep = poolRow->maxEp;
    if (poolRow->motionFlags & BATTLE_BASE_FLAG_MODE_ONE) {
        poolRow->modeNumber = 1;
    }
}

void unitSideInitEntry(BattleUnit *owner, s32 key) {
    BattleStats *ownerEntry;
    BattleStats *keySlot;

    ownerEntry = owner->stats;
    if (key < BATTLE_UNIT_COUNT) {
        keySlot = battleEntrySlot(key);
        battleEntryCopy(keySlot, ownerEntry);
    } else {
        battleEntryLoadBase(ownerEntry, key);
    }
    battleUnitApplyEquipment(owner);
    unitApplyEquippedItems(owner);
}

extern BattleStats gBattlePoolA[];
extern BattleStats gBattlePoolB[];

/* Clears both pools. */
void battleEntryClearPools(void) {
    memset(gBattlePoolA, 0, BATTLE_POOL_A_COUNT * sizeof(BattleStats));
    memset(gBattlePoolB, 0, BATTLE_POOL_B_COUNT * sizeof(BattleStats));
}

BattleStats *battleEntryFindByKey(int key)
{
    int candidateIndex;

    for (candidateIndex = 0; candidateIndex < BATTLE_POOL_A_COUNT; candidateIndex++) {
        if (gBattlePoolA[candidateIndex].lookupKey == key) {
            return &gBattlePoolA[candidateIndex];
        }
    }
    return 0;
}

/* Attaches key to the first free entry of the pool it selects; keys below BATTLE_UNIT_COUNT first reuse the entry that
 * already holds them. */
BattleStats *battleEntryAcquire(void *unused, int key)
{
    BattleStats *acquiredEntry;
    int candidateIndex;

    acquiredEntry = 0;
    if (key < BATTLE_UNIT_COUNT) {
        acquiredEntry = battleEntryFindByKey(key);
        if (acquiredEntry != 0) {
            return acquiredEntry;
        }
        for (candidateIndex = 0; candidateIndex < BATTLE_POOL_A_COUNT; candidateIndex++) {
            if (gBattlePoolA[candidateIndex].lookupKey == 0) {
                gBattlePoolA[candidateIndex].lookupKey = key;
                acquiredEntry = &gBattlePoolA[candidateIndex];
                break;
            }
        }
    } else {
        for (candidateIndex = 0; candidateIndex < BATTLE_POOL_B_COUNT; candidateIndex++) {
            if (gBattlePoolB[candidateIndex].lookupKey == 0) {
                gBattlePoolB[candidateIndex].lookupKey = key;
                acquiredEntry = &gBattlePoolB[candidateIndex];
                break;
            }
        }
    }
    return acquiredEntry;
}

/* Clears the key of the owner's pool entry; returns 1 when the owner has one, else 0. */
int battleEntryRelease(BattleUnit *owner)
{
    BattleStats *ownerPoolEntry;

    ownerPoolEntry = owner->stats;
    if (ownerPoolEntry != 0) {
        ownerPoolEntry->lookupKey = 0;
        return 1;
    }
    return 0;
}

/* Copies a pool entry and applies the per-key fix-up of keys 13..16. */
void battleEntryCopy(BattleStats *keySlot, BattleStats *ownerPoolEntry)
{
    *ownerPoolEntry = *keySlot;
    switch (ownerPoolEntry->lookupKey) {
    case 13:
        battleEntryApplyKeyFixup(ownerPoolEntry, 7, 6);
        return;
    case 14:
        battleEntryApplyKeyFixup(ownerPoolEntry, 3, 4);
        return;
    case 15:
        battleEntryApplyKeyFixup(ownerPoolEntry, 5, 1);
        return;
    case 16:
        battleEntryApplyKeyFixup(ownerPoolEntry, 2, 0);
        break;
    }
}

/* Combines the stats of primaryKey and secondaryKey (primaryKey twice, halved, when secondaryKey is 0) into entry. The
 * attack and defence stats are clamped to 0..999, the hit, evade, roll and crit rates to 0..99. Then the flags that
 * primaryKey's exp record has and whose pool entry has an odd physAttack are set in entry's exp record. */
void battleEntryApplyKeyFixup(BattleStats *combinedStats, int primaryKey, int secondaryKey) {
    BattleStats *primarySlot;
    BattleStats *secondarySlot;
    BattleStats *primarySlotAgain;
    ExpRecord *expRecord;
    s32 combinedRate;
    s32 expFlagId;

    if (secondaryKey != 0) {
        primarySlot = battleEntrySlot(primaryKey);
        secondarySlot = battleEntrySlot(secondaryKey);
        combinedStats->physAttack = combinedStats->physAttack + (primarySlot->physAttack + secondarySlot->physAttack);
        primarySlot = battleEntrySlot(primaryKey);
        secondarySlot = battleEntrySlot(secondaryKey);
        combinedStats->magAttack = combinedStats->magAttack + (primarySlot->magAttack + secondarySlot->magAttack);
        primarySlot = battleEntrySlot(primaryKey);
        secondarySlot = battleEntrySlot(secondaryKey);
        combinedStats->physDefence = combinedStats->physDefence + (primarySlot->physDefence + secondarySlot->physDefence);
        primarySlot = battleEntrySlot(primaryKey);
        secondarySlot = battleEntrySlot(secondaryKey);
        combinedStats->magDefence = combinedStats->magDefence + (primarySlot->magDefence + secondarySlot->magDefence);
    } else {
        primarySlot = battleEntrySlot(primaryKey);
        primarySlotAgain = battleEntrySlot(primaryKey);
        combinedStats->physAttack = combinedStats->physAttack + (primarySlot->physAttack + primarySlotAgain->physAttack / 2);
        primarySlot = battleEntrySlot(primaryKey);
        primarySlotAgain = battleEntrySlot(primaryKey);
        combinedStats->magAttack = combinedStats->magAttack + (primarySlot->magAttack + primarySlotAgain->magAttack / 2);
        primarySlot = battleEntrySlot(primaryKey);
        primarySlotAgain = battleEntrySlot(primaryKey);
        combinedStats->physDefence = combinedStats->physDefence + (primarySlot->physDefence + primarySlotAgain->physDefence / 2);
        primarySlot = battleEntrySlot(primaryKey);
        primarySlotAgain = battleEntrySlot(primaryKey);
        combinedStats->magDefence = combinedStats->magDefence + (primarySlot->magDefence + primarySlotAgain->magDefence / 2);
    }

    if (combinedStats->physAttack < 0) {
        combinedStats->physAttack = 0;
    } else if (combinedStats->physAttack >= 1000) {
        combinedStats->physAttack = 999;
    }
    if (combinedStats->magAttack < 0) {
        combinedStats->magAttack = 0;
    } else if (combinedStats->magAttack >= 1000) {
        combinedStats->magAttack = 999;
    }
    if (combinedStats->physDefence < 0) {
        combinedStats->physDefence = 0;
    } else if (combinedStats->physDefence >= 1000) {
        combinedStats->physDefence = 999;
    }
    if (combinedStats->magDefence < 0) {
        combinedStats->magDefence = 0;
    } else if (combinedStats->magDefence >= 1000) {
        combinedStats->magDefence = 999;
    }

    primarySlot = battleEntrySlot(primaryKey);
    combinedRate = combinedStats->hitRate + primarySlot->hitRate;
    if (combinedRate < 0) {
        combinedRate = 0;
    } else if (combinedRate >= 100) {
        combinedRate = 99;
    }
    combinedStats->hitRate = combinedRate;
    primarySlot = battleEntrySlot(primaryKey);
    combinedRate = combinedStats->evadeRate + primarySlot->evadeRate;
    if (combinedRate < 0) {
        combinedRate = 0;
    } else if (combinedRate >= 100) {
        combinedRate = 99;
    }
    combinedStats->evadeRate = combinedRate;
    primarySlot = battleEntrySlot(primaryKey);
    combinedRate = combinedStats->speed + primarySlot->speed;
    if (combinedRate < 0) {
        combinedRate = 0;
    } else if (combinedRate >= 100) {
        combinedRate = 99;
    }
    combinedStats->speed = combinedRate;
    primarySlot = battleEntrySlot(primaryKey);
    combinedRate = combinedStats->critRate + primarySlot->critRate;
    if (combinedRate < 0) {
        combinedRate = 0;
    } else if (combinedRate >= 100) {
        combinedRate = 99;
    }
    combinedStats->critRate = combinedRate;

    expRecord = expRecordGet(combinedStats->lookupKey);
    memset((u8 *) expRecord + BATTLE_BASE_RECORD_BYTES, 0, 15);
    for (expFlagId = 1; expFlagId < 120; expFlagId++) {
        if (skillIsLearned(primaryKey, expFlagId) != 0) {
            if (((u16) ((BattleStats *) battleSkillEntryGet(expFlagId))->physAttack & 1) != 0) {
                skillLearn(combinedStats->lookupKey, expFlagId);
            }
        }
    }

    primarySlot = battleEntrySlot(primaryKey);
    combinedStats->expLevel = primarySlot->expLevel;
}

/* Attaches the pool entry of every key from 1 to 17 to a local owner and copies it. */
void calcPara2Org(void)
{
    BattleUnit owner;
    BattleStats *foundEntry;
    int key;

    for (key = 1; key < BATTLE_UNIT_COUNT; key++) {
        foundEntry = battleEntryFindByKey(key);
        if (foundEntry != 0) {
            owner.stats = foundEntry;
            calcPara2OrgSub(&owner);
        }
    }
}

/* Copies the owner's pool entry into the entry allocated for its key; zero HP becomes 1. */
void calcPara2OrgSub(BattleUnit *owner)
{
    BattleStats *ownerPoolEntry;
    BattleStats *keySlotEntry;
    int hp;

    ownerPoolEntry = owner->stats;
    keySlotEntry = battleEntrySlot(ownerPoolEntry->lookupKey);
    hp = ownerPoolEntry->hp;
    keySlotEntry->hp = hp;
    if (hp == 0) {
        keySlotEntry->hp = 1;
    }
    keySlotEntry->ep = ownerPoolEntry->ep;
    keySlotEntry->killCount = ownerPoolEntry->killCount;
    keySlotEntry->unk_8E = ownerPoolEntry->unk_8E;
    keySlotEntry->currentPoints = ownerPoolEntry->currentPoints;
}

/* The two unit records and the pool entry each one owns. */
extern BattleUnit gUnitSideRecords[];
extern BattleStats gUnitSideEntries[];

/* Builds unit record `sideIndex` for the key, caps a key slot's amounts by the new entry's caps, and returns the record. */
BattleUnit *unitSideSetup(s32 unitId, s32 sideIndex) {
    BattleStats *ownerEntry = &gUnitSideEntries[sideIndex];

    gUnitSideRecords[sideIndex].stats = ownerEntry;
    if (unitId < BATTLE_UNIT_COUNT) {
        battleEntryCopy(battleEntrySlot(unitId), ownerEntry);
        battleUnitApplyEquipment(&gUnitSideRecords[sideIndex]);
        unitApplyEquippedItems(&gUnitSideRecords[sideIndex]);
        {
            /* The locals: reading through gUnitSideRecords[sideIndex].stats without the owner local differs (41 words);
             * with owner but no capEntry local, 12 words differ. */
            BattleUnit *owner = &gUnitSideRecords[sideIndex];
            BattleStats *keySlot = battleEntrySlot(unitId);
            BattleStats *capEntry = owner->stats;

            if (capEntry->maxHp < keySlot->hp) {
                keySlot->hp = capEntry->maxHp;
            }
            if (capEntry->maxEp < keySlot->ep) {
                keySlot->ep = capEntry->maxEp;
            }
        }
    } else {
        battleEntryLoadBase(ownerEntry, unitId);
        unitApplyEquippedItems(&gUnitSideRecords[sideIndex]);
    }
    return &gUnitSideRecords[sideIndex];
}

BattleUnit *unitSideGet(s32 unitId) {
    return unitSideSetup(unitId, 0);
}

BattleUnit *unitSideTouch(s32 unitId) {
    return unitSideSetup(unitId, 1);
}

/* .bss: the uninitialized data of this file, in address order (pool A holds 10 entries, pool B 5). */
BattleStats gBattlePoolA[BATTLE_POOL_A_COUNT];
BattleStats gBattlePoolB[BATTLE_POOL_B_COUNT];
BattleUnit gUnitSideRecords[2];
BattleStats gUnitSideEntries[2];
