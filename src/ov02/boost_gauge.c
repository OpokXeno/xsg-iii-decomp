/*
 * Battle Boost gauges (side 0 and side 1), HP and EP clamping, and the quarter-HP check.
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/item_pool_bonus.h"
#include "ov02/calc_hit.h"
#include "ov02/boost_gauge.h"
#include "ov02/robo.h"

/* Boost gauge limits: the stock a gauge starts with, the stock count at which it is clamped, and the progress per stock. */
#define BOOST_STOCK_BASE 3
#define BOOST_STOCK_LIMIT 10
#define BOOST_PROGRESS_PER_STOCK 100
/* Divisor of the max HP that counts as "at a quarter of HP". */
#define QUARTER_HP_DIVISOR 4
/* Gauges kept in gBoostGaugeTable, one per side. */
#define BOOST_GAUGE_COUNT 2

extern s32 gSavedBoostStock;
extern s32 gSavedBoostProgress;
void *memset(void *destination, int value, unsigned int count);

/* Clears both gauges, restores the saved stock and progress of gauge 0 and clears the battle record block. */
void boostGaugeTableInit(void)
{
    memset(gBoostGaugeTable, 0, sizeof(gBoostGaugeTable));
    gBoostGaugeTable[0].maxStock = BOOST_STOCK_BASE;
    gBoostGaugeTable[1].maxStock = BOOST_STOCK_BASE;
    gBoostGaugeTable[0].stock = gSavedBoostStock;
    gBoostGaugeTable[0].progress = gSavedBoostProgress;
    battleRecordBlockClear();
}

/* Saves the stock and progress of gauge 0 for the next table init. */
void boostGaugeSave(void)
{
    gSavedBoostStock = gBoostGaugeTable[0].stock;
    gSavedBoostProgress = gBoostGaugeTable[0].progress;
}

/* Units whose lookup key is below BATTLE_UNIT_COUNT use gauge 0, the others gauge 1. */
struct BoostGauge *boostGaugeGet(BattleUnit *battleUnit)
{
    if (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT) {
        return &gBoostGaugeTable[0];
    }
    return &gBoostGaugeTable[1];
}

void boostGaugeAddProgress(struct BoostGauge *gauge, int amount);

struct BoostGauge *boostGaugeAt(s32 gaugeIndex) {
    return &gBoostGaugeTable[gaugeIndex];
}

/*
 * Recomputes the max stock of a side: the base plus the pool bonus of each of its units,
 * clamped to [0, BOOST_STOCK_LIMIT - 1]. A stock at or above the new max is set to the max.
 */
void boostGaugeUpdateMax(s32 side)
{
    BattleUnit **sideUnits;
    s32 stockBonus;
    s32 sideUnitCount;
    s32 i;

    if ((u32) side >= BOOST_GAUGE_COUNT) {
        return;
    }
    gBoostGaugeTable[side].maxStock = BOOST_STOCK_BASE;
    sideUnitCount = unitTblGet(side, &sideUnits);
    for (i = 0; i < sideUnitCount; i++) {
        /* kept: pool bonus id 0xF, its role is not proven */
        if (sideUnits[i] != 0 && unitPoolBonusGet(sideUnits[i], 0xF, 1, &stockBonus) != 0) {
            gBoostGaugeTable[side].maxStock += stockBonus;
            if (gBoostGaugeTable[side].maxStock < 0) {
                gBoostGaugeTable[side].maxStock = 0;
            } else if (gBoostGaugeTable[side].maxStock >= BOOST_STOCK_LIMIT) {
                gBoostGaugeTable[side].maxStock = BOOST_STOCK_LIMIT - 1;
            }
        }
    }
    if (gBoostGaugeTable[side].stock >= gBoostGaugeTable[side].maxStock) {
        gBoostGaugeTable[side].stock = gBoostGaugeTable[side].maxStock;
        gBoostGaugeTable[side].progress = 0;
    }
}

void boostGaugeAddStockCurrent(BattleUnit *battleUnit, s32 amount) {
    struct BoostGauge *gauge;
    gauge = boostGaugeGet(battleUnit);
    boostGaugeAddStock(gauge, amount);
}

/*
 * Adds stock, clamped to [0, maxStock]. The progress is cleared unless the gauge is still
 * below its max after a gain, or still below 100 after a loss.
 */
void boostGaugeAddStock(struct BoostGauge *gauge, int amount)
{
    int newStock = gauge->stock + amount;
    int progressKept;

    if (newStock < 0) {
        newStock = 0;
    } else if (gauge->maxStock < newStock) {
        newStock = gauge->maxStock;
    }
    gauge->stock = newStock;
    if (amount > 0) {
        progressKept = gauge->stock < gauge->maxStock;
    } else {
        progressKept = gauge->progress < BOOST_PROGRESS_PER_STOCK;
    }
    if (!progressKept) {
        gauge->progress = 0;
    }
}

void boostGaugeAddProgressCurrent(BattleUnit *battleUnit, s32 amount) {
    struct BoostGauge *gauge;
    gauge = boostGaugeGet(battleUnit);
    boostGaugeAddProgress(gauge, amount);
}

/*
 * Adds progress. Each full BOOST_PROGRESS_PER_STOCK gives one stock. The progress stays 0
 * while the gauge is at its max stock.
 */
void boostGaugeAddProgress(struct BoostGauge *gauge, int amount)
{
    int nextProgress;

    nextProgress = gauge->progress + amount;
    if (nextProgress < 0) {
        nextProgress = 0;
    } else if (nextProgress >= BOOST_PROGRESS_PER_STOCK) {
        boostGaugeAddStock(gauge, 1);
        nextProgress -= BOOST_PROGRESS_PER_STOCK;
    }
    if (gauge->stock >= gauge->maxStock) {
        nextProgress = 0;
    }
    gauge->progress = nextProgress;
}

/* Adds to the HP of a battleUnit, clamped to [0, maxHp]. Returns nonzero when HP is left. */
s32 calcHp(BattleUnit *battleUnit, s32 amount)
{
    s32 newHp = battleUnit->stats->hp + amount;

    if (newHp < 0) {
        newHp = 0;
    } else if (battleUnit->stats->maxHp < newHp) {
        newHp = battleUnit->stats->maxHp;
    }
    battleUnit->stats->hp = newHp;
    return newHp != 0;
}

/* Adds to the EP of a battleUnit, clamped to [0, maxEp]. */
void calcEp(BattleUnit *battleUnit, s32 amount)
{
    s32 newEp = battleUnit->stats->ep + amount;

    if (newEp < 0) {
        newEp = 0;
    } else if (battleUnit->stats->maxEp < newEp) {
        newEp = battleUnit->stats->maxEp;
    }
    battleUnit->stats->ep = newEp;
}

/* Returns 1 when a targetable battleUnit with HP left has at most a quarter of its max HP. */
s32 unitIsAtQuarter(BattleUnit *battleUnit)
{
    if (!(battleUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) && battleUnit->stats->hp != 0
        && battleUnit->stats->maxHp / QUARTER_HP_DIVISOR >= battleUnit->stats->hp) {
        return 1;
    }
    return 0;
}

/* .bss: the two boost gauges (gauge 1 is the entry at 0x00ABCD14), then the 8 bytes after them. */
struct BoostGauge gBoostGaugeTable[2];
u8 gBoostGaugeTail[8];
