/* header_harvest: hand-maintained (the functions of ov02/battle_text). */
#ifndef INCLUDE_OV02_BATTLE_TEXT_H
#define INCLUDE_OV02_BATTLE_TEXT_H

#include "shared.h"

char *batUnitNameGet(s32 entryNumber);
char *battleSpecialEntryTextGet(s32 entryNumber, s32 field);
char *battleAccessoryEntryTextGet(s32 entryNumber, s32 field);
char *battleWeaponEntryTextGet(s32 entryNumber, s32 field);
char *battleArmorEntryTextGet(s32 entryNumber, s32 field);
char *battleEsFrameEntryTextGet(s32 entryNumber, s32 field);
char *battleEsGeneratorEntryTextGet(s32 entryNumber, s32 field);
char *battleEsCpuEntryTextGet(s32 entryNumber, s32 field);
char *battleEsDiskEntryTextGet(s32 entryNumber, s32 field);
char *battleCommandNameByKind(s32 kind, s32 entryNumber);
char *battleRecordNameByKind(s32 kind, s32 entryNumber);
char *battleChunkedEntryTextGet(s32 entryNumber, s32 field);
char *battleArtsEntryTextGet(s32 entryNumber, s32 field);

char *battleEtherEntryTextGet(s32 entryNumber, s32 field);
char *battleItemRecordTextGet(s32 entryNumber, s32 field);
char *battlePoolEntryTextGet(s32 entryNumber, s32 field);
char *battlePairEntryTextGet(s32 set, s32 entryNumber, s32 field);
char *battleKeyItemTextGet(s32 entryNumber, s32 field);
char *stringTableGet(s32 stringId);

#endif /* INCLUDE_OV02_BATTLE_TEXT_H */
