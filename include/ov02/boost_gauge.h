/* header_harvest: hand-maintained (the boost gauges of boost_gauge.c, read by the battle files and data_vpad). */
#ifndef INCLUDE_OV02_BOOST_GAUGE_H
#define INCLUDE_OV02_BOOST_GAUGE_H

#include "shared.h"
#include "ov02/robo.h"
#include "ov02/unit_tbl.h"

struct BoostGauge {
    signed char maxStock;               /* +0x00 */
    signed char stock;                  /* +0x01 */
    signed char progress;               /* +0x02 */
    unsigned char unk_03;
};

extern struct BoostGauge gBoostGaugeTable[2];

struct BoostGauge *boostGaugeAt(s32 index);
struct BoostGauge *boostGaugeGet(BattleUnit *unit);
void boostGaugeAddStock(struct BoostGauge *gauge, int amount);

void boostGaugeTableInit(void);
void boostGaugeSave(void);
void boostGaugeUpdateMax(s32 side);
void boostGaugeAddStockCurrent(BattleUnit *unit, s32 amount);
void boostGaugeAddProgressCurrent(BattleUnit *unit, s32 amount);
void calcEp(BattleUnit *unit, s32 amount);
s32 calcHp(BattleUnit *unit, s32 amount);
s32 unitIsAtQuarter(BattleUnit *unit);

#endif /* INCLUDE_OV02_BOOST_GAUGE_H */
