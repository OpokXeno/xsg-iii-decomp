/* header_harvest: hand-maintained (the functions of ov02/battleFogLight). */
#ifndef INCLUDE_OV02_BATTLEFOGLIGHT_H
#define INCLUDE_OV02_BATTLEFOGLIGHT_H

#include "main/xenoActor.h"
#include "shared.h"

void monsActorSetFog(DoublewordVector4 *pos, DoublewordVector4 *dir);
void unitTblBodySetFog(DoublewordVector4 *pos, DoublewordVector4 *dir);
void batFogGet(DoublewordVector4 **pos, DoublewordVector4 **dir);
XenoLight *lightBlockGet(void);

#endif /* INCLUDE_OV02_BATTLEFOGLIGHT_H */
