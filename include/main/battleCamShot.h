/* header_harvest: hand-maintained (the camera shot functions of the battle camera director, main/battleText). */
#ifndef INCLUDE_MAIN_BATTLECAMSHOT_H
#define INCLUDE_MAIN_BATTLECAMSHOT_H

#include "shared.h"

void camShotSubmitSlotPairByLevel(s32 actorSlotA, s32 actorSlotB);
void camShotSubmitIndexEntry(s32 actorSlotA, s32 actorSlotB);
void camShotSubmitIndexOrRandomEntry(s32 actorSlotA, s32 actorSlotB);
void camShotSubmitScoredEntry(s32 actorSlotA, s32 actorSlotB);
void camShotSubmitTierA(s32 actorSlot);
void camShotSubmitTierB(s32 actorSlot);
void camShotSubmitTierAWithFallback(s32 actorSlot);
void camShotSubmitTierBWithFallback(s32 actorSlot);
void battleCameraSetupSpecialMove(void);

#endif /* INCLUDE_MAIN_BATTLECAMSHOT_H */
