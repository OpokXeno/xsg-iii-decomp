/* header_harvest: hand-maintained (owner header of the Database screen controller; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_DATABASESCREEN_H
#define INCLUDE_MAIN_DATABASESCREEN_H

/* Functions of the Database screen controller used by other TUs. */

#include "shared.h"

s32 databaseTopChoiceShown(void);
void databaseNoop(void);
void databaseScreenInit(void);
void databaseScreenFrame(void);
void databaseScreenDraw(void);
void databaseScreenShutdown(void);
s32 databaseExitRequested(void);

#endif /* INCLUDE_MAIN_DATABASESCREEN_H */
