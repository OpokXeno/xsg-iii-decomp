/* header_harvest: hand-maintained (the functions of ov02/battle_model_load). */
#ifndef INCLUDE_OV02_BATTLE_MODEL_LOAD_H
#define INCLUDE_OV02_BATTLE_MODEL_LOAD_H

#include "shared.h"
#include "ov02/battleMapRecord.h"
#include "ov02/unit_tbl.h"

struct SbImageHeader;

void sbScriptImageInit(void);
void battleModelBlocksAlloc(void);
s32 mapModelKeyMake(s32 battleHandleIndex);
void actionDispatchDefault(s32 kind, s32 value);
void unitModelLoad(s32 kind, s32 value);
void unitModelPreload(s32 actionKind, s32 actionValue);
s32 unitMotionFileKeyGet(s32 kind);
s32 weaponModelFileKeyGet(s32 id);
void actionModelLoad(s32 kind, s32 value);
s32 handleMakeType06(s32 battleHandleIndex);
void battleDataSectionsLoad(void);
s32 battleMapModelBind(struct BattleMapRecord *monster);
struct SbImageHeader *sbScriptImageGet(void);
s32 unitModelBind(BattleUnit *unit, s32 key);
s32 unitBodyFileKeyGet(s32 kind);
s32 actionModelBind(BattleUnit *unit, s32 kind, s32 id);

#endif /* INCLUDE_OV02_BATTLE_MODEL_LOAD_H */
