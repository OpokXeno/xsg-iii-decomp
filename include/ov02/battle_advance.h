/* header_harvest: hand-maintained (the state block of the battle turn loop, read by several battle files and data_vpad). */
#ifndef INCLUDE_OV02_BATTLE_ADVANCE_H
#define INCLUDE_OV02_BATTLE_ADVANCE_H

#include "shared.h"
#include "ov02/calc_hit.h"
#include "ov02/robo.h"
#include "ov02/unit_tbl.h"

typedef struct AdvanceBlock {
    s32 advanceStatus;                  /* +0x00 */
    s32 roundCount;      /* +0x04: rounds; advanceNextUnit adds one when the turn order is done */
    s32 pending;                        /* +0x08 */
    s32 memoryCodeEventScreenDraw;                   /* +0x0C */
    s32 step;                           /* +0x10: the step machine state */
    s32 scriptWaitStep;  /* +0x14: step of advanceScriptWait (0 send event, 1 wait result, 2 done) */
    s32 entryKind;                      /* +0x18: selects the command (1..9) */
    s32 entryIndex;                     /* +0x1C */
    CombatCommand *entry;               /* +0x20: the selected entry */
    BattleUnit *target;                 /* +0x24 */
    BattleUnit *turnEndUnit;                 /* +0x28: the unit whose turn ends (unitStatTurn) */
    BattleUnit *pickedTarget;           /* +0x2C: the target the command menu picked */
    s32 releaseSide;                    /* +0x30: set when a side runs away: 1 the party (status 3, escaped), 2 the enemies (status 4, fled) */
    BattleUnit *lastEndedUnit;  /* +0x34: the unit whose entry ended last (advanceQueueResultMotion) */
    s32 blockEntryNumber;               /* +0x38: the picked formation entry (formationPickEntry) */
} AdvanceBlock;

AdvanceBlock *advanceBlockGet(void);

void advanceInit(void);
void advanceStepPending(void);
void advanceNextUnit(void);
s32 advanceTargetReady(void);
void advanceRunCurrentEntry(s32 advanceArg);
void contextQueueEnd(BattleUnit *entry);
void advanceEntryEnd(BattleUnit *entry);
s32 advanceScriptWait(BattleUnit *unit);
s32 advanceMenuUpdate(BattleUnit *entry);
s32 advanceBoostInput(void);
void advanceReset(BattleUnit *entry);
void advanceMainMenuUpdate(BattleUnit *entry);
void advanceEntryKindSet9(BattleUnit *entry);
void advanceEntryKindSet1(BattleUnit *entry);
void advanceEntryKindSet2(BattleUnit *entry);
void advanceEntryKindSet3(BattleUnit *entry);
void advanceEntryKindSet5(BattleUnit *entry);
void advanceEntryKindSet4(BattleUnit *entry);
void advanceEntryKindSet6(BattleUnit *entry);
void advanceEntryKindSet7(BattleUnit *entry);
void advanceEntryKindSet8(BattleUnit *entry);
void contextAdvanceState(void);
void contextStartAdvance(void);
s32 contextPollAdvance(void);
s32 contextFinishAdvance(void);
s32 advanceIsFinished(void);
void advanceCheckResult(void);
void advanceQueueResultMotion(void);
s32 advanceStatusGet(void);
void unitBoostApply(BattleUnit *levelOwner, s32 vpadBindMode);
s32 advanceUpdate(void);

#endif /* INCLUDE_OV02_BATTLE_ADVANCE_H */
