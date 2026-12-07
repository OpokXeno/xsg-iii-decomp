/* header_harvest: hand-maintained (the functions of ov02/combat_session_place). */
#ifndef INCLUDE_OV02_COMBAT_SESSION_PLACE_H
#define INCLUDE_OV02_COMBAT_SESSION_PLACE_H

#include "ov02/calc_hit.h"
#include "shared.h"

void combatSessionPlaceAndStart(CombatSession *session);
void combatSessionPlaceUnits(CombatSession *actor, s32 placeLayout);
void combatSessionPlaceNear(CombatSession *actor);
void combatSessionPlaceFar(CombatSession *actor);
/* Ends the current battle text scene (calls camShotEnd). */
void battleTextSceneEnd(void);
void combatSessionStartEvent(CombatSession *state);

#endif /* INCLUDE_OV02_COMBAT_SESSION_PLACE_H */
