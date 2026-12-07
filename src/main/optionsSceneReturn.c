#include "common.h"
#include "shared.h"
#include "main/xgl_cd.h"
#include "main/mcSaveImage.h"
#include "main/partyRoster.h"
#include "main/xglCdReadQueue.h"
#include "main/gameLoop.h"
#include "main/optionsSceneReturn.h"
#include "main/rg_dispmodel.h"
#include "main/xc_decode.h"
#include "main/xgl_font.h"

/* Number of entries of gLanguageChoices (the language choices) that xglMcLanguageCycle cycles the language option
   (option3E) through. */
#define LANGUAGE_CHOICE_COUNT 5
/* snapshotFlags bit 1: the taken snapshot holds both rosters (scriptPartySnapshotSave sets it). */
#define SAVE_SNAPSHOT_ALL_ROSTERS 2

static u8 gLanguageChoices[8];
extern u8 gMenuAtlasBuffer[];
extern u8 gFieldEffectPackage[];
extern u8 gSceneMode0File[];
extern u8 gSystemMessageTable[];

void soundDriverSetStreamMode(s32 streamEnable);
RgDispModel *RgDispModelFindByKey(s32 key);
void clearSaveWordTable(void);
void placeChangeRequest(s16 slotId, s16 slotIndex);
void placeChangeToPosition(s16 slotId, DoublewordVector4 *position);
void sefResetSceneEffects(void);

s32 stubReturnZeroPrimary(void) {
    return 0;
}

s32 stubReturnZeroSecondary(void) {
    return 0;
}

/* Sets the options of the save image to their defaults (soundMode, subtitlesOn and cursorMemoryOff 1;
   vibrationOff, language and messageSkip 0), switches sound streaming on and clears the
   gLanguageChoices language table.
   kept: the table is cleared through a cursor that walks down from the last entry; a gLanguageChoices[i] = 0 loop
   compiles to a different loop. */
void xglMcOptionsReset(void) {
    s32 i;
    u8 *tableEntry;

    gSaveImage.soundMode = 1;
    gSaveImage.subtitlesOn = 1;
    gSaveImage.cursorMemoryOff = 1;
    gSaveImage.vibrationOff = 0;
    gSaveImage.language = 0;
    gSaveImage.messageSkip = 0;
    soundDriverSetStreamMode(1);
    tableEntry = gLanguageChoices;
    tableEntry += LANGUAGE_CHOICE_COUNT - 1;
    for (i = LANGUAGE_CHOICE_COUNT - 1; i >= 0; i--) {
        *tableEntry = 0;
        tableEntry--;
    }
}

/* Steps the language option (gSaveImage.language) to the neighbouring gLanguageChoices value in direction (+1 or -1, wrapping),
   then selects font 1 and reloads the font, the two scene mode files and the buffer arena from disc, which depend on
   the language, and waits for the reads. */
void xglMcLanguageCycle(s32 direction) {
    s32 currentLanguage;
    s32 tableIndex;
    s32 i;
    XcLoadCommand command;

    tableIndex = 0;
    currentLanguage = gSaveImage.language;
    for (i = 0; i < LANGUAGE_CHOICE_COUNT; i++) {
        if (gLanguageChoices[i] == currentLanguage) {
            tableIndex = i;
            break;
        }
    }
    /* kept: the modulo is a separate statement; the single expression tableIndex = (tableIndex + direction + 5) % 5 is
       allocated to other registers. */
    tableIndex += direction + LANGUAGE_CHOICE_COUNT;
    tableIndex %= LANGUAGE_CHOICE_COUNT;
    gSaveImage.language = gLanguageChoices[tableIndex];

    xglFontLoad(1, 0);

    xcBlockClear(&command);
    command.channel = 2;
    command.key = 0x09000001;
    command.buffer = gMenuAtlasBuffer;
    xcLoadFile(&command);
    command.key = 0x04000002;
    command.buffer = gFieldEffectPackage;
    xcLoadFile(&command);
    command.key = 0x04000001;
    command.buffer = gSceneMode0File;
    xcLoadFile(&command);
    command.key = 0x09000004;
    command.buffer = gSystemMessageTable;
    xcLoadFile(&command);
    xglCdWaitQueueDrain(3, 1, 0);
}

void xglClockRead(XglClock *clock);

unsigned int xglClockDayTime2UInt(XglClock *clock_time);


int xglClockLastDayTime = 0;

/* Enters a temporary scene with a way back, unless one already runs: refreshes roster 0 of a taken roster snapshot,
   stores the position of display model 0, the value slot and the current roster in sceneReturn, selects roster 1
   when selectSecondRoster is set, clears the save word table and requests value slot (slotId, slotIndex). */
void sceneEnterWithReturn(s32 slotId, s32 slotIndex, s32 selectSecondRoster) {
    RgDispModel *model;

    if (GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN) {
        return;
    }
    if (gSaveGameHeader.snapshotFlags != 0) {
        gSaveGameHeader.roster.rosters[0] = gBattleRosterTable.rosterPair.rosters[0];
    }
    model = RgDispModelFindByKey(0);
    gSaveImage.sceneReturn.position.vector = model->position;
    gSaveImage.sceneReturn.placeNumber = GAME_LOOP_BLOCK->placeNumber;
    gSaveImage.sceneReturn.rosterIndex = battleCurrentRosterIndexGet();
    if (selectSecondRoster) {
        battleCurrentRosterIndexSet(1);
    }
    GAME_LOOP_BLOCK->loopFlags |= LOOP_FLAG_SCENE_RETURN;
    clearSaveWordTable();
    placeChangeRequest(slotId, slotIndex);
}

/* Leaves the temporary scene sceneEnterWithReturn entered: puts a taken roster snapshot back (both rosters when
   snapshotFlags bit 1 is set, else roster 0) and drops it, then restores the roster and the value slot position
   saved in sceneReturn and resets the scene effects. */
void sceneReturnRestore(void) {
    if (!(GAME_LOOP_BLOCK->loopFlags & LOOP_FLAG_SCENE_RETURN)) {
        return;
    }
    if (gSaveGameHeader.snapshotFlags != 0) {
        if (gSaveGameHeader.snapshotFlags & SAVE_SNAPSHOT_ALL_ROSTERS) {
            gBattleRosterTable.rosterPair = gSaveGameHeader.roster;
        } else {
            gBattleRosterTable.rosterPair.rosters[0] = gSaveGameHeader.roster.rosters[0];
        }
        gSaveGameHeader.snapshotFlags = 0;
    }
    GAME_LOOP_BLOCK->loopFlags &= ~LOOP_FLAG_SCENE_RETURN;
    battleCurrentRosterIndexSet(gSaveImage.sceneReturn.rosterIndex);
    placeChangeToPosition(gSaveImage.sceneReturn.placeNumber, &gSaveImage.sceneReturn.position);
    sefResetSceneEffects();
}

/* Reads the console clock and stores its day time in xglClockLastDayTime. */
void xglClockSampleDayTime(void) {
    XglClock clock_time;

    xglClockRead(&clock_time);
    xglClockLastDayTime = xglClockDayTime2UInt(&clock_time);
}

/* Moves gSaveGameHeader.startTime and xglClockLastDayTime forward by the time elapsed since the last sample, so
   that time does not count as play time. */
void xglClockShiftStartTime(void) {
    XglClock clock_time;
    unsigned int now;
    int elapsed;

    xglClockRead(&clock_time);
    now = xglClockDayTime2UInt(&clock_time);
    elapsed = now - xglClockLastDayTime;
    gSaveGameHeader.startTime += elapsed;
    xglClockLastDayTime += elapsed;
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
static u8 gLanguageChoices[8];
