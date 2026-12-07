/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_XENO_ACTOR_MOTION_H
#define INCLUDE_MAIN_XENO_ACTOR_MOTION_H

/* Motion calls of main/xenoActor and main/TiMRPackage for ov02. Not in main/xenoActor.h: main/Gtest and main/tu079
 * declare some of these with other types (Gtest uses a XenoActorSetMode result), which their code depends on. */

#include "main/TiMRPackage.h"
#include "main/xenoActor.h"

int XenoActorRebuildBuffers(XenoActor *actor);
void XenoActorSetBlendFrames(XenoActor *actor, float channelValue);
void XenoActorRequestLocalBlend(XenoActor *actor);
void XenoActorSetMode(XenoActor *actor, int motionSlot);
void XenoActorSetModeInSlot(XenoActor *actor, unsigned int motionTableIndex, int motionSlot);
int XenoActorGetSlotRange(XenoActor *actor, int motionSlot, unsigned int motionRangeIndex, int *motionRangeStart,
                          int *motionRangeEnd);
void tiMRStateSetPosition(TiMRState *motionState, float position);

#endif
