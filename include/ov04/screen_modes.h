/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_SCREEN_MODES_H
#define INCLUDE_OV04_SCREEN_MODES_H

#include "shared.h"

/* Functions of ov04/screen_modes.c that other OV04 files call. */
void titleScreenOpen(void);
void mainMenuOpen(void);
void screenCountdownStart(s16 countdownTicks);

void characterSelectOpen(void);
void screenModeClear(void);
void screenTitleDelayTick(void);
void screenExitUpdate(void);
void screenCountdownTick(void);
void titleScreenUpdate(void);
void mainMenuUpdate(void);
void helpMenuUpdate(void);
void characterSelectUpdate(void);

#endif
