/* header_harvest: hand-maintained (owner header of main/optionalBlocks; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_SKILLBOARDBACKGROUND_H
#define INCLUDE_MAIN_SKILLBOARDBACKGROUND_H

/* Skill board background (mnu\skillbg.bin): loaded-state test, empty hooks and the section locator, used by other files. */

#include "shared.h"

void skillBgFlushEmpty(void);
void skillBgClearEmpty(void);
s32 skillBgIsReady(void);
void skillBgLoadSections(void);

#endif /* INCLUDE_MAIN_SKILLBOARDBACKGROUND_H */
