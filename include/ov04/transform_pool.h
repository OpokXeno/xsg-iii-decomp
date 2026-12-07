/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_TRANSFORM_POOL_H
#define INCLUDE_OV04_TRANSFORM_POOL_H

#include "shared.h"

/* Functions of ov04/transform_pool.c that other OV04 files call. */
void actorTableStartFaceEntry(s16 actorIndex, s16 actorSelector);
void transformSlotSetup(s16 slot, s16 kind, const Vector4 *position, f32 scale);
void transformParticleSpawn(s16 kind, Vector4 *position, f32 x, f32 y, f32 z, f32 scale);
void actorTableStartBodyMotion(s16 actorIndex, s16 actorSelector, f32 channelValue);

void stageTextTemplatesInit(void);

/* The texts stageTextTemplatesInit builds from entries 0x376..0x379 of the text table, and where their digits start. */
extern char gBoardStatusText[];
extern char gBoardCursorText[];
extern char gBestTimesText[];                    /* the best times of a stage */
extern char gBestScoresText[];                    /* the best scores of a stage */
extern s16 gBestTimesDigitOffsets[5][3];
extern s16 gBestScoresDigitOffsets[5];
extern s16 gBoardStatusDigitOffsets[6];
extern s16 gBoardCursorDigitOffsets[3];
void placedRecordsDraw(void);
void transformPoolInit(void);

/* Constants of ov04/transform_pool.c. */
#define BEST_TIMES_DIGIT_COUNT (5 * 3)
#define BEST_SCORES_DIGIT_COUNT 5
#define BOARD_STATUS_DIGIT_COUNT 6
#define BOARD_CURSOR_DIGIT_COUNT 3

#endif
