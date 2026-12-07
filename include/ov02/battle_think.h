/* header_harvest: hand-maintained (the functions of ov02/battle_think). */
#ifndef INCLUDE_OV02_BATTLE_THINK_H
#define INCLUDE_OV02_BATTLE_THINK_H

#include "ov02/calc_hit.h"

#include "ov02/unit_tbl.h"
#include "ov02/robo.h"
#include "shared.h"

void sbLastResultClear(void);
s32 sbLastResultGet(void);
void unitThinkStart(BattleUnit *unit);
void unitThinkBoost(BattleUnit *unit);
s32 unitParaFieldGet(s32 unitIndex, s32 fieldId);
void unitParaFieldSet(s32 index, s32 field, s32 value);
s32 boostGaugeGetField(s32 gaugeIndex, s32 gaugeFieldId);
void boostGaugeSetField(s32 gaugeIndex, s32 gaugeFieldId, s32 gaugeByteValue);
void unitThinkEnemy(BattleUnit *unit);
void thinkSendEnd(BattleUnit *unit);

/* An event of a unit that the script is told about: 1 its turn, 2 a hit, 4 its turn in the order. */
typedef struct ScriptEvent {
    BattleUnit *unit;                   /* +0x00 */
    BattleUnit *attacker;               /* +0x04: event 2 */
    CombatCommand *command;             /* +0x08: event 2 */
    s32 commandId;                      /* +0x0C: event 2 */
} ScriptEvent;

void unitScriptEventSend(s32 kind, ScriptEvent *event);
s32 combatCommandFieldSelect(CombatCommand *command, s32 field);
void sbThreadPostValue(s32 postedValue, s32 unused);
void thinkDispatch(BattleUnit *unit, BattleCommand *record);
s32 unitCommandUsable(BattleUnit *unit, BattleCommand *record);

#endif /* INCLUDE_OV02_BATTLE_THINK_H */
