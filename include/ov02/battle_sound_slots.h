/* header_harvest: hand-maintained (the functions of ov02/battle_sound_slots). */
#ifndef INCLUDE_OV02_BATTLE_SOUND_SLOTS_H
#define INCLUDE_OV02_BATTLE_SOUND_SLOTS_H

#include "ov02/unit_tbl.h"
#include "shared.h"
#include "ov02/calc_hit.h"

void soundSlotTableClear(void);
void soundSlotSystemReset(void);
void soundSlotHandleClear(s32 soundSlot);
void soundSlotSystemInit(void);
s32 soundSlotLoadNext(void);
s32 soundSlotLoadUpdate(void);
void soundSlotStateSet(void *currentValue);
void soundSlotReleaseCurrent(void);
void soundSlotLoadEvent(void *bank);
void soundSlotStopEvent(void);
void soundSlotVoiceStart(s32 soundSlot, s32 idOffset);
void soundSlotVoiceStop(s32 soundSlot, s32 idOffset);
void unitSoundSlotStart(BattleUnit *battleUnit, s32 number);
void soundSlotStartIfFlag(void);
void soundSlotStartPrimary(const char *fileNumber);
s32 soundSlotPrimaryActive(void);
void unitSoundPlayRandom(s32 soundKind);
void soundToggleReset(void);
s32 soundSlotAlternateStart(void);
void seVoiceStartDefaultCall(u32 voice);
void unitSoundPlay(BattleUnit *battleUnit, s32 soundKind);
void unitSoundPlayNamed(BattleUnit *battleUnit, CombatCommand *param);
s32 soundSlotCurrentBankReady(void);
void unitSoundSlotAssign(BattleUnit *battleUnit, void *bank);
void unitSoundSlotRelease(BattleUnit *battleUnit);
void unitSoundStartRecord(BattleUnit *battleUnit, CombatCommand *command);

#endif /* INCLUDE_OV02_BATTLE_SOUND_SLOTS_H */
