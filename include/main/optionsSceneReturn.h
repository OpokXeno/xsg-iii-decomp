/* header_harvest: hand-maintained (owner header of main/xgl_cd_clock; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_OPTIONSSCENERETURN_H
#define INCLUDE_MAIN_OPTIONSSCENERETURN_H

/* Functions of main/xgl_cd_clock used by other TUs. */

#include "shared.h"

/* Sets the options of the save image (sound mode, subtitles, vibration, cursor memory, movie mode, language) to their
   defaults and switches sound streaming on. */
void xglMcOptionsReset(void);
/* Steps the language option (gSaveImage.language) to the next (direction 1) or previous (-1) language table value and reloads
   the font and scene files that depend on the language. */
void xglMcLanguageCycle(s32 direction);
/* Enters a temporary place and stores the way back in the save image (gSaveImage.sceneReturn). */
void sceneEnterWithReturn(s32 slotId, s32 slotIndex, s32 selectSecondRoster);
/* Leaves the temporary place sceneEnterWithReturn entered. */
void sceneReturnRestore(void);
/* Stores the clock's day time in xglClockLastDayTime. */
void xglClockSampleDayTime(void);
/* Moves gSaveGameHeader.startTime and xglClockLastDayTime forward by the time elapsed since the last sample. */
void xglClockShiftStartTime(void);

#endif /* INCLUDE_MAIN_OPTIONSSCENERETURN_H */
