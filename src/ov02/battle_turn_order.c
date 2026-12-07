#include "common.h"
#include "ov02/battleStepStack.h"
#include "ov02/unit_tbl.h"
#include "ov02/battleMapRecord.h"
#include "main/battle_shared.h"
#include "ov02/boost_gauge.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/battle_turn_order.h"
#include "main/pad_data.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/calc_hit.h"

extern int padMode;
extern short padData;

/* The virtual pad word: 16 bits, of which the first 14 select a button through padConvTbl. */
#define VIRTUAL_PAD_MASK 0xFFFF
#define VIRTUAL_PAD_BIT_COUNT 14

/* Table size of gBattleUnitTable: the turn order holds up to 32 units (battleTablesReset clears all 32 words). */
#define BATTLE_TURN_TABLE_COUNT 32

/* Read kinds of dataVPadReadButtons and dataVPadReadTailWord: held, pressed and repeated states of the port 0 record. */
#define DATA_VPAD_READ_HELD 0
#define DATA_VPAD_READ_PRESSED 1
#define DATA_VPAD_READ_REPEATED 2

extern unsigned short padConvTbl[];

struct SaveStack;

/* battleStackSetSlot: writes value to slot of the current level; returns the cell's byte offset. */
int battleStackSetSlot(struct SaveStack *stack, int cellInLevel, int cellValue) {
    int cellIndex;
    int *slotCell;

    cellIndex = stack->count * SAVE_STACK_LEVEL_CELLS + cellInLevel;
    slotCell = &stack->cells[cellIndex];
    *slotCell = cellValue;
    return cellIndex * 4;
}

/* battleStackGetSlot: reads slot of the current level. */
int battleStackGetSlot(struct SaveStack *stack, int cellInLevel)
{
    int *slotCell = &stack->cells[stack->count * SAVE_STACK_LEVEL_CELLS + cellInLevel];
    return *slotCell;
}

extern BattleUnit *gBattleUnitTable[];
extern BattleUnit *gBoostCells[];

/* Zeroes the 32-word turn table gBattleUnitTable (walked from its last word down), the two rows of
 * two words of the Boost grid gBoostCells (each row written from its second word down), and the words
 * gBattleUnitCount and gBattleCounter. */
void battleTablesReset(void)
{
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    int rowStep;
    int column;
    int i;
    BattleUnit **cell;
    BattleUnit **rowCell;
    BattleUnit **rowBase;

    cell = gBattleUnitTable;
    cell += BATTLE_TURN_TABLE_COUNT - 1;
    for (i = 0; i < BATTLE_TURN_TABLE_COUNT; i++) {
        *cell = 0;
        cell -= 1;
    }

    i = 0;
    rowBase = gBoostCells;
    do {
        rowStep = 1;
        column = rowStep;
        rowCell = rowBase + 1;
        /* A goto: a plain loop over the two columns does not match. */
    loop_column:
        column -= 1;
        *rowCell = 0;
        rowCell -= 1;
        if (column >= 0) {
            goto loop_column;
        }
        i += rowStep;
        rowBase += 2;
    } while (i < 2);
    gBattleUnitCount = 0;
    gBattleCounter = 0;
}

/* Start mode of the battle from the thread block: 4 when bit 3 of the flags is set while the thread mode is zero
 * (a head start), 1 for thread mode 2 (only the party acts first), 2 for thread mode 3 (only the enemies act first) and
 * 0 otherwise. */
int battleStartModeGet(void)
{
    int threadMode;

    if (gBattleRequest.battleMode == 0) {
        if (gBattleRequest.battleFlags & 8)
            return 4;
    }
    threadMode = gBattleRequest.battleMode;
    if (threadMode == 2)
        return 1;
    if (threadMode == 3)
        return 2;
    return 0;
}

/* The wait count of a unit in the turn order (the lower, the sooner it acts): (100 - rollBias) * waitWeight + rnd(8) + 1,
 * where rollBias is the speed stat; then the statuses (row 0, mask 0x2000), (row 0, mask 0x100) and (row 1, mask 0x20)
 * of calcStatGet add or subtract half of it. */
int calcWct(BattleUnit *battleUnit)
{
    int derived;
    int adjust;

    adjust = 0;
    derived = (100 - battleUnit->stats->speed) * battleUnit->stats->waitWeight + rnd(8) + 1;
    if (calcStatGet(battleUnit, 0, 0x2000) != 0) {
        adjust = derived / 2;
    } else if (calcStatGet(battleUnit, 0, 0x100) != 0) {
        adjust = derived / 2;
    }
    if (calcStatGet(battleUnit, 1, 0x20) != 0) {
        adjust -= derived / 2;
    }
    return derived + adjust;
}

static s32 gBattleUnitCount;

static s32 gBattleCounter;

/* Starts the turn order from battleStartModeGet: the mode bits pick the sides that join, and a side that joins facing away gets BATTLE_UNIT_FACING_AWAY; then battleEmptyHook runs. */
void battleTurnOrderInit(void)
{
    BattleUnit **units[1];
    BattleUnit *sideUnit;
    s32 sideBits;
    s32 sideCount;
    s32 i;

    gBattleUnitCount = 0;
    gBattleCounter = 0;
    sideBits = battleStartModeGet();
    if (sideBits & 1) {
        battleTurnOrderAddSide(0);
        sideCount = unitTblGet(1, units);
        for (i = 0; i < sideCount; i++) {
            sideUnit = units[0][i];
            if (sideUnit != 0) {
                sideUnit->targetingFlags |= BATTLE_UNIT_FACING_AWAY;
            }
        }
    } else if (sideBits & 2) {
        battleTurnOrderAddSide(1);
        sideCount = unitTblGet(0, units);
        for (i = 0; i < sideCount; i++) {
            sideUnit = units[0][i];
            if (sideUnit != 0) {
                sideUnit->targetingFlags |= BATTLE_UNIT_FACING_AWAY;
            }
        }
    } else if (sideBits & 4) {
        battleTurnOrderAddSide(0);
        battleTurnOrderAddSide(1);
    } else if (sideBits & 8) {
        battleTurnOrderAddSide(1);
        battleTurnOrderAddSide(0);
    } else {
        battleTurnOrderAddSide(2);
    }
    battleEmptyHook();
}

/* Builds the turn order of a new round: zeroes the unit count and the turn counter, adds both sides (side 2) sorted by
 * wait count and runs battleEmptyHook. */
void battleTurnOrderNewRound(void) {
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    gBattleUnitCount = 0;
    gBattleCounter = 0;
    battleTurnOrderAddSide(2);
    battleEmptyHook();
}

/* Adds the targetable units of side to gBattleUnitTable (up to BATTLE_TURN_TABLE_COUNT), then sorts the entries added by this call by turnPriority. */
void battleTurnOrderAddSide(s32 side)
{
    BattleUnit **units[1];
    BattleUnit *sideUnit;
    s32 firstAdded;
    s32 sideCount;
    s32 i;
    s32 j;

    firstAdded = gBattleUnitCount;
    sideCount = unitTblGet(side, units);
    for (i = 0; i < sideCount; i++) {
        sideUnit = units[0][i];
        /* The single-pass loop keeps the original's register allocation. */
        if (sideUnit != 0 && !(sideUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) do {
            s32 priority = calcWct(sideUnit);
            units[0][i]->stats->turnPriority = priority;
            units[0][i]->stats->waitWeight = 1;
            if (gBattleUnitCount >= BATTLE_TURN_TABLE_COUNT) {
                return;
            }
            gBattleUnitTable[gBattleUnitCount++] = units[0][i];
        } while (0);
    }
    for (i = firstAdded; i < gBattleUnitCount - 1; i++) {
        for (j = i + 1; j < gBattleUnitCount; j++) {
            BattleUnit *a = gBattleUnitTable[i];
            BattleUnit *b = gBattleUnitTable[j];
            if (b->stats->turnPriority < a->stats->turnPriority) {
                gBattleUnitTable[i] = b;
                gBattleUnitTable[j] = a;
            }
        }
    }
}

/* Returns 1 when the round is over: no targetable unit is left in gBattleUnitTable[gBattleCounter..gBattleUnitCount)
 * (bit 0x8000 of targetingFlags marks an untargetable unit) and none waits in the Boost grid gBoostCells. */
int battleTurnOrderIsDone(void)
{
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    int i;
    int unitsLeft;
    int column;

    unitsLeft = 0;
    for (i = gBattleCounter; i < gBattleUnitCount; i++) {
        if (gBattleUnitTable[i] != 0 && !(gBattleUnitTable[i]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
            unitsLeft++;
        }
    }
    if (unitsLeft > 0) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        for (column = 0; column < 2; column++) {
            if (gBoostCells[i * 2 + column] != 0 && !(gBoostCells[i * 2 + column]->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) {
                return 0;
            }
        }
    }
    return 1;
}

/* Returns the next unit of the turn order, or 0 when none is left. A unit waiting in the Boost grid goes first and its
 * lane id (11 + row + 10 * column) is written to *cursor, else *cursor is 0. The unit gets bit 0x800 of targetingFlags while the cursor is not 0. */
BattleUnit *battleTurnOrderNext(s32 *cursor)
{
    BattleUnit *nextUnit = 0;
    s32 row;
    s32 column;

    *cursor = 0;
    do {
        for (row = 0; row < 2; row++) {
            for (column = 0; column < 2; column++) {
                if (gBoostCells[column * 2 + row] != 0) {
                    nextUnit = gBoostCells[column * 2 + row];
                    gBoostCells[column * 2 + row] = 0;
                    if (nextUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) {
                        nextUnit = 0;
                    } else {
                        *cursor = column * 10 + (row + 11);
                        battleTurnOrderInsert(nextUnit);
                        gBattleCounter++;
                        break;
                    }
                }
            }
            if (nextUnit != 0) break;
        }
        if (nextUnit == 0) {
            if (gBattleCounter >= gBattleUnitCount) {
                return 0;
            }
            nextUnit = gBattleUnitTable[gBattleCounter++];
        }
        if (nextUnit == 0 || (nextUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE)) nextUnit = 0;
    } while (nextUnit == 0);
    if (*cursor != 0) {
        nextUnit->targetingFlags |= 0x800;
    } else {
        nextUnit->targetingFlags &= ~0x800;
    }
    return nextUnit;
}

/* Inserts battleUnit at the turn counter, shifting the later entries up by one, when the table has room. */
void battleTurnOrderInsert(BattleUnit *battleUnit)
{
    extern int gBattleUnitCount;
    extern int gBattleCounter;
    int shiftIndex;

    if (gBattleUnitCount < BATTLE_TURN_TABLE_COUNT) {
        shiftIndex = gBattleUnitCount - 1;
        if (shiftIndex >= gBattleCounter) {
            do {
                gBattleUnitTable[shiftIndex + 1] = gBattleUnitTable[shiftIndex];
                shiftIndex -= 1;
            } while (shiftIndex >= gBattleCounter);
        }
        gBattleUnitTable[gBattleCounter] = battleUnit;
        gBattleUnitCount += 1;
    }
}

/* Removes battleUnit from the Boost grid gBoostCells (2 sides by 2 columns): every cell that holds it is cleared. */
void boostGridRemove(BattleUnit *battleUnit)
{
    int rowsPerPass;
    int columnsLeft;
    int clearedCount;
    BattleUnit **rowCellCursor;

    clearedCount = 0;
    do {
        for (columnsLeft = 0; columnsLeft < 2; columnsLeft++) {
            if (gBoostCells[columnsLeft * 2 + clearedCount] == battleUnit) {
                gBoostCells[columnsLeft * 2 + clearedCount] = 0;
            }
        }
        clearedCount++;
    } while (clearedCount < 2);
}

s32 scenePollStatus(void);

/* The Boost check: 1 when the unit can be given a Boost in boostColumn: no blocker flag, Boost not sealed (status 0x800),
 * the turn order lane not opening, the grid cell of its side and column empty; for column 1 also one stock left. */
s32 calcBoostChk(BattleUnit *battleUnit, s32 boostColumn)
{
    struct BoostGauge *gauge;
    int gridRow;

    if (battleUnit == 0 || (battleUnit->targetingFlags & BATTLE_UNIT_UNTARGETABLE) || unitIsBroken(battleUnit) != 0 || (battleUnit->targetingFlags & 0x1400) || calcStatGet(battleUnit, 0, 0x800) != 0 || scenePollStatus() != 0) {
        return 0;
    }
    gridRow = battleUnit->stats->lookupKey <= (BATTLE_UNIT_COUNT - 1);
    gridRow = gridRow == 0;
    if (gBoostCells[gridRow * 2 + boostColumn] != 0) {
        return 0;
    }
    gauge = boostGaugeGet(battleUnit);
    if (boostColumn == 1 && gauge->stock <= 0) {
        return 0;
    }
    return 1;
}

/* Stores battleUnit in the Boost grid gBoostCells: the row is its side (lookup key below BATTLE_UNIT_COUNT is the
 * party), the column is boostColumn (1 takes one stock). Returns that cell's byte offset. */
int boostGridStore(BattleUnit *battleUnit, int boostColumn)
{
    int cellIndex;
    int gridRow;

    if (boostColumn == 1) {
        boostGaugeAddStockCurrent(battleUnit, -1);
    }
    gridRow = battleUnit->stats->lookupKey <= (BATTLE_UNIT_COUNT - 1);
    gridRow = gridRow == 0;
    cellIndex = gridRow * 2 + boostColumn;
    gBoostCells[cellIndex] = battleUnit;
    return cellIndex * 4;
}

/* Battle unit pointer at index of the table at gBattleUnitTable (data_vpad.c reads the units with it). */
BattleUnit *battleUnitGet(int unitNumber)
{
    return gBattleUnitTable[unitNumber];
}

/* Unit waiting in the Boost grid cell (row = side, column = Boost column), or 0. */
BattleUnit *boostGridCellGet(int row, int column)
{
    return gBoostCells[row * 2 + column];
}

/* Turn counter minus one, never below zero. */
int battleCounterGetRemaining(void)
{
    extern int gBattleCounter;
    return gBattleCounter - (gBattleCounter > 0);
}

/* Unit count: the word gBattleUnitCount (data_vpad.c loops over it). */
int battleUnitCount(void)
{
    extern int gBattleUnitCount;
    return gBattleUnitCount;
}

/* Empty hook called by the turn order steps; it does nothing. */
void battleEmptyHook(void) {

}

/* Turns the virtual pad mode off (dataVPadModeSet 0). */
void battleVPadReset(void) {
    dataVPadModeSet(0);
}

/* Sets the pad mode and clears the virtual pad word padData. */
void dataVPadModeSet(int newPadMode)
{
    padMode = newPadMode;
    padData = 0;
}

void dataVPadSet(int virtualPad)
{
    unsigned short convertedPad = 0;
    int shift = 0;
    const unsigned short *convEntry = padConvTbl;
    virtualPad &= VIRTUAL_PAD_MASK;
    /* Original entry at 0x00A1D2A0 enters the body before testing the
     * loop count; keep the table pointer advance and 16-bit mask. */
    do {
        if ((virtualPad >> shift) & 1) {
            convertedPad |= *convEntry;
        }
        shift++;
        convEntry++;
    } while (shift < VIRTUAL_PAD_BIT_COUNT);
    padData = convertedPad;
}

/* Reads the pad word of the current mode: while padMode is zero, the directionHeld, directionPressed or
 * directionRepeated halfword of PadData[0] (kind 0, 1 or 2, DATA_VPAD_READ_*); otherwise the padData word. */
unsigned short dataVPadReadButtons(int buttonState)
{
    unsigned short padButtons;

    padButtons = 0;
    if (padMode == 0) {
        switch (buttonState) {
        case DATA_VPAD_READ_HELD:
            padButtons = PadData[0].directionHeld;
            break;
        case DATA_VPAD_READ_PRESSED:
            padButtons = PadData[0].directionPressed;
            break;
        case DATA_VPAD_READ_REPEATED:
            padButtons = PadData[0].directionRepeated;
            break;
        }
    } else {
        padButtons = padData;
    }
    return padButtons;
}

/* Reads the same pad word as dataVPadReadButtons for the button group of the PadData[0] record (kind as there). */
unsigned short dataVPadReadTailWord(int buttonState)
{
    unsigned short padButtons;

    padButtons = 0;
    if (padMode == 0) {
        switch (buttonState) {
        case DATA_VPAD_READ_HELD:
            padButtons = PadData[0].groupHeld;
            break;
        case DATA_VPAD_READ_PRESSED:
            padButtons = PadData[0].groupPressed;
            break;
        case DATA_VPAD_READ_REPEATED:
            padButtons = PadData[0].groupRepeated;
            break;
        }
    } else {
        padButtons = padData;
    }
    return padButtons;
}

/* .bss: the uninitialized data of this file, in address order. */
BattleUnit *gBattleUnitTable[BATTLE_TURN_TABLE_COUNT];
static s32 gBattleUnitCount;
static s32 gBattleCounter;
BattleUnit *gBoostCells[4];
int padMode;
short padData;
u64 gCaptionEntry[2];

/* .data: the virtual pad conversion table (16 entries; the first 14 buttons). */
unsigned short padConvTbl[16] = {
    0x1000, 0x4000, 0x8000, 0x2000, 0x0010, 0x0040, 0x0080, 0x0020,
    0x0004, 0x0001, 0x0008, 0x0002, 0x0800, 0x0100, 0x0000, 0x0000
};
