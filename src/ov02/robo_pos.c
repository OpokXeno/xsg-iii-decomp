/*
 * Battle TU 87: 0x00ab0868..0x00ab12b8 (9 functions). The word shuffle and six hand-written functions still in asm.
 */
#include "common.h"
#include "quadword.h"
#include "ov02/robo.h"
#include "ov02/robo_battle.h"

typedef int s32;

typedef unsigned int u32;

extern const char gRoboPosListNumAssertMessage[16];
extern const char gRoboPosSourceFile[16];
void assertFailed(const char *, const char *, int);
s32 roboSpecialFlagsGet(void);
f32 roboPosActorHeight(BattleActor *actor);

/* Places count (below 5) actors in a row centred on x = 0 at depth z: each one gets the x of its running place, the
 * height of the current order flags and rotation rotY, turned by PI when it faces away. spread and scale size the gaps. */
void roboPosPlaceRow(BattleActor **actors, s32 count, f32 z, f32 spread, f32 scale, f32 rotY) {
    f32 xCursor;
    f32 widthShare;
    BattleActor *actor;
    BattleActor *measuredActor;
    s32 i;

    xCursor = (spread * scale) * (f32) (count - 1);
    if (count >= 5) {
        assertFailed(gRoboPosListNumAssertMessage, gRoboPosSourceFile, 104);
    }
    if (count == 0) {
        return;
    }
    for (i = 0; i < count; i++) {
        measuredActor = actors[i];
        widthShare = ((f32) ROBO_ACTOR_STATS(measuredActor)->percent / 100.0f) * scale;
        xCursor += widthShare + widthShare;
    }
    xCursor = -(xCursor * 0.5f);
    for (i = 0; i < count; i++) {
        actor = actors[i];
        {
            DoublewordAlignedVector4 position = {0.0f, roboPosActorHeight(actor), z, 1.0f};
            DoublewordAlignedVector4 rotation = {0.0f, rotY, 0.0f, 1.0f};
            xCursor += ((f32) ROBO_ACTOR_STATS(actor)->percent / 100.0f) * scale;
            position.x = xCursor;
            if ((roboSpecialFlagsGet() & 0x8) != 0) {
                position.y = 0.0f;
            }
            if ((roboSpecialFlagsGet() & 0x10) != 0) {
                position.y = 10.0f;
            }
            if ((roboSpecialFlagsGet() & 0x20) != 0) {
                position.y = 15.0f;
            }
            if ((roboSpecialFlagsGet() & 0x2) != 0) {
                position.y = 30.0f;
            }
            if ((actor->battleUnit->targetingFlags & BATTLE_UNIT_FACING_AWAY) != 0) {
                rotation.y = rotation.y + PI_F;
            }
            battleActorSetPosition(actor, &position);
            battleActorSetRotation(actor, &rotation);
        }
        xCursor += ((f32) ROBO_ACTOR_STATS(actor)->percent / 100.0f + spread) * scale;
    }
}

void roboPosPlaceRow(BattleActor **actors, s32 count, f32 z, f32 spread, f32 scale, f32 rotY);
extern const float gRoboPosHeights[4];
s32 xglSRand();
s32 roboPosRollHeight(const s32 *weights);

/* Rolls one of the four flying heights with the weights (a cumulative table, one xglSRand roll) and returns its
 * gRoboPosHeights value (a height, written to the unit's y).
 * kept: the byte-offset accesses decide the emitted addressing; weights[i] and cumulative[i] differ. */
s32 roboPosRollHeight(const s32 *weights) {
    s32 cumulative[4];
    s32 weightTotal;
    s32 randomWeight;
    s32 i;
    s32 byteOffset;

    weightTotal = 0;
    for (i = 0; i < 4; i++) {
        byteOffset = i * 4;
        weightTotal += *(const s32 *) ((const char *) weights + byteOffset);
        *(s32 *) ((char *) cumulative + byteOffset) = weightTotal;
    }
    randomWeight = xglSRand() % weightTotal;
    for (i = 0; i < 4; i++) {
        if (randomWeight < cumulative[i]) {
            return (s32) gRoboPosHeights[i];
        }
    }
    return 0;
}

extern const s32 gRoboPosHeightWeightsDefault[4];
extern const s32 gRoboPosHeightWeightsForced[4];
extern const s32 gRoboPosHeightWeightsKey13[4];
extern const s32 gRoboPosHeightWeightsKey14[4];
extern const s32 gRoboPosHeightWeightsKey15[4];
extern const s32 gRoboPosHeightWeightsKey16[4];

/* The flying height (as f32) rolled with the weight table of the actor: forced when motionFlags has 0x40, otherwise
 * the table of its battleKey (13..16) or the default table. */
f32 roboPosActorHeight(BattleActor *actor) {
    s32 battleKey;

    if ((ROBO_ACTOR_STATS(actor)->motionFlags & 0x40) != 0) {
        return roboPosRollHeight(gRoboPosHeightWeightsForced);
    }
    battleKey = actor->battleKey;
    if (battleKey == 13) {
        return roboPosRollHeight(gRoboPosHeightWeightsKey13);
    }
    if (battleKey == 14) {
        return roboPosRollHeight(gRoboPosHeightWeightsKey14);
    }
    if (battleKey == 15) {
        return roboPosRollHeight(gRoboPosHeightWeightsKey15);
    }
    if (battleKey == 16) {
        return roboPosRollHeight(gRoboPosHeightWeightsKey16);
    }
    return roboPosRollHeight(gRoboPosHeightWeightsDefault);
}

/* The enemy slot (4..12) whose x is nearest 0, ties broken by z; 4 when no enemy slot has a unit. */
s32 roboPosNearestEnemySlot(void) {
    f32 nearestAbsX;
    f32 nearestAbsZ;
    f32 absX;
    f32 absZ;
    s32 unitSlot;
    s32 nearestSlot;
    BattleActor *actor;

    nearestAbsX = 1000.0f;
    nearestAbsZ = 1000.0f;
    nearestSlot = 4;
    unitSlot = 4;
    do {
        actor = roboBattleUnitGet(unitSlot, gRoboPosSourceFile, 199);
        if (battleActorHasUnitHandle(actor) != 0) {
            absX = __builtin_fabsf(actor->position.x);
            absZ = __builtin_fabsf(actor->position.z);
            if ((absX < nearestAbsX) || ((absX == nearestAbsX) && (absZ < nearestAbsZ))) {
                nearestAbsX = absX;
                nearestAbsZ = absZ;
                nearestSlot = unitSlot;
            }
        }
        unitSlot = unitSlot + 1;
    } while (unitSlot < 13);
    return nearestSlot;
}

/* A placement record: the unit count and scale of the first group and of the second group (after the first). */
typedef struct RoboPosRecord {
    s32 firstCount;
    float firstScale;
    s32 secondCount;
    float secondScale;
} RoboPosRecord;

extern const RoboPosRecord gRoboPosRecordKindOne;
extern const RoboPosRecord gRoboPosRecordKindTwo;
extern const RoboPosRecord gRoboPosRecordSetA[3];
extern const RoboPosRecord gRoboPosRecordSetB[3];
extern const RoboPosRecord gRoboPosRecordSetC[3];
extern const char gRoboPosRecordIndexAssertMessage[24];

/* The placement record for unitCount units (1..5): kinds one and two are fixed, the three sets are picked by one xglSRand
 * roll each unless the current order unit has 0x40 (then the roll is skipped and index 0 is used). */
const RoboPosRecord *roboPosRecordFor(s32 unitCount) {
    u16 recordIndex;

    recordIndex = 0;
    if ((u32) (unitCount - 1) >= 5U) {
        assertFailed(gRoboPosRecordIndexAssertMessage, gRoboPosSourceFile, 221);
    }
    if (unitCount == 1) {
        return &gRoboPosRecordKindOne;
    }
    if (unitCount == 2) {
        if ((roboSpecialFlagsGet() & 0x40) == 0) {
            xglSRand();
        }
        return &gRoboPosRecordKindTwo;
    }
    if (unitCount == 3) {
        if ((roboSpecialFlagsGet() & 0x40) == 0) {
            recordIndex = xglSRand() % 3U;
        }
        return &gRoboPosRecordSetA[recordIndex];
    }
    if (unitCount == 4) {
        if ((roboSpecialFlagsGet() & 0x40) == 0) {
            recordIndex = xglSRand() % 3U;
        }
        return &gRoboPosRecordSetB[recordIndex];
    }
    if ((roboSpecialFlagsGet() & 0x40) == 0) {
        recordIndex = xglSRand() % 3U;
    }
    return &gRoboPosRecordSetC[recordIndex];
}

extern const float gRoboPosBaseDistance[6];
extern const char gRoboPosBaseDistanceAssertMessage[56];

/* Base gap between the units of a row of nNum (0..4) units, from gRoboPosBaseDistance, as s32. */
s32 roboPosBaseDistance(s32 unitCount) {
    if ((u32) unitCount >= 5U) {
        assertFailed(gRoboPosBaseDistanceAssertMessage, gRoboPosSourceFile, 247);
    }
    return (s32) gRoboPosBaseDistance[unitCount];
}

/* Swaps two words at random indices once for each of the shuffleWordCount words; does nothing for a count of 0 or less. */
void shuffleWordTable(s32 *shuffledWords, s32 shuffleWordCount) {
    s32 firstSwapIndex;
    s32 secondSwapIndex;
    s32 remaining;
    s32 swapWord;

    if (shuffleWordCount > 0) {
        remaining = shuffleWordCount;
        do {
            firstSwapIndex = xglSRand() % shuffleWordCount;
            remaining -= 1;
            secondSwapIndex = xglSRand() % shuffleWordCount;
            swapWord = shuffledWords[secondSwapIndex];
            shuffledWords[secondSwapIndex] = shuffledWords[firstSwapIndex];
            shuffledWords[firstSwapIndex] = swapWord;
        } while (remaining != 0);
    }
}

extern const char gRoboPosListBufferAssertMessage[24];

/* Collects the units of the battle slots firstSlot up to endSlot that have a handle into unitList (capacity
 * listCapacity), setting *listCount; returns 1 when at least one was found. */
s32 roboPosCollectUnits(s32 firstSlot, s32 endSlot, void **unitList, s32 listCapacity, s32 *listCount) {
    s32 battleSlot;
    void *unit;

    *listCount = 0;
    battleSlot = firstSlot;
    if (battleSlot < endSlot) {
        do {
            unit = roboBattleUnitGet(battleSlot, gRoboPosSourceFile, 273);
            battleSlot = battleSlot + 1;
            if ((u32) *listCount >= (u32) listCapacity) {
                assertFailed(gRoboPosListBufferAssertMessage, gRoboPosSourceFile, 275);
            }
            if (battleActorHasUnitHandle((BattleActor *) unit) != 0) {
                unitList[*listCount] = unit;
                *listCount = *listCount + 1;
            }
        } while (battleSlot < endSlot);
    }
    return *listCount != 0;
}

/* Lays out the battle: the party (slots 0..3) in a row at the front, the enemies (slots 4..12) by the record of their count,
 * then copies each unit's home position and rotation to its target. */
void roboPosLayoutBattle(void) {
    BattleActor *unitList[9];
    s32 unitListCount;
    s32 battleSlot;
    BattleActor *battleActor;
    const RoboPosRecord *distanceRecord;
    s32 unitIndexValue;

    if (roboPosCollectUnits(0, 4, (void **) unitList, 9, &unitListCount) != 0) {
        roboPosPlaceRow(unitList, unitListCount, 40.0f, roboPosBaseDistance(unitListCount), 1.0f, 3.14159265f);
    }
    if (roboPosCollectUnits(4, 13, (void **) unitList, 9, &unitListCount) != 0) {
        distanceRecord = roboPosRecordFor(unitListCount);
        if ((roboSpecialFlagsGet() & 0x40) == 0) {
            shuffleWordTable((s32 *) unitList, unitListCount);
        }
        roboPosPlaceRow(unitList, distanceRecord->firstCount, -40.0f, roboPosBaseDistance(distanceRecord->firstCount),
                      distanceRecord->firstScale, 0.0f);
        roboPosPlaceRow(&unitList[distanceRecord->firstCount], distanceRecord->secondCount, -60.0f,
                      roboPosBaseDistance(distanceRecord->secondCount), distanceRecord->secondScale, 0.0f);
    }
    for (battleSlot = 0; battleSlot < 13; battleSlot++) {
        battleActor = roboBattleUnitGet(battleSlot, gRoboPosSourceFile, 311);
        if (battleActorHasUnitHandle(battleActor) != 0) {
            unitIndexValue = 0;
            if (battleSlot < 4) {
                unitIndexValue = 4;
            }
            battleActor->targetSlot = unitIndexValue;
            QuadwordCopy(&battleActor->homePosition, &battleActor->targetPosition);
            QuadwordCopy(&battleActor->homeRotation, &battleActor->targetRotation);
        }
    }
}

const float gRoboPosHeights[4] = {
    0.0f, 8.0f, 16.0f, 24.0f
};

const s32 gRoboPosHeightWeightsDefault[4] = {
    30, 30, 25, 15
};

const s32 gRoboPosHeightWeightsForced[4] = {
    100, 0, 0, 0
};

const s32 gRoboPosHeightWeightsKey13[4] = {
    80, 20, 0, 0
};

const s32 gRoboPosHeightWeightsKey14[4] = {
    20, 40, 30, 10
};

const s32 gRoboPosHeightWeightsKey15[4] = {
    20, 30, 40, 10
};

const s32 gRoboPosHeightWeightsKey16[4] = {
    80, 20, 0, 0
};

const float gRoboPosBaseDistance[6] = {
    24.0f, 24.0f, 24.0f, 14.0f, 8.0f, 0.0f
};

const RoboPosRecord gRoboPosRecordKindOne =
    { 1, 1.0f, 0, 1.0f };

const RoboPosRecord gRoboPosRecordKindTwo =
    { 2, 1.0f, 0, 1.0f };

const RoboPosRecord gRoboPosRecordSetA[3] = {
    { 1, 1.0f, 2, 1.39999998f },
    { 2, 1.39999998f, 1, 1.0f },
    { 3, 1.0f, 0, 1.0f }
};

const RoboPosRecord gRoboPosRecordSetB[3] = {
    { 4, 1.0f, 0, 1.0f },
    { 2, 0.649999976f, 2, 1.85000002f },
    { 2, 1.85000002f, 2, 0.649999976f }
};

const RoboPosRecord gRoboPosRecordSetC[3] = {
    { 3, 1.5f, 2, 0.899999976f },
    { 2, 0.800000012f, 3, 1.5f },
    { 1, 1.0f, 4, 1.5f }
};

const char gRoboPosListNumAssertMessage[16] = "nListNum < 5";

const char gRoboPosSourceFile[16] = "robo_pos.euc.c";

const char gRoboPosRecordIndexAssertMessage[24] = "0 < nNum && nNum <= 5";

const char gRoboPosBaseDistanceAssertMessage[56] = "0 <= nNum && nNum < (int)NUM_OF(s_afBaseDistance)";

const char gRoboPosListBufferAssertMessage[24] = "*pnListNum < nBufSize";
