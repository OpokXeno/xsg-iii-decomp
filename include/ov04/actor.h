/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_ACTOR_H
#define INCLUDE_OV04_ACTOR_H

#include "ov04/screen_mode_control.h"
#include "main/xgl_2.h"
#include "ov04/board.h"

/* Functions of ov04/actor.c that other OV04 files call. */
void actorTableReset(void);
void actorTableQueryPosition(s16 actorIndex, EntryCoord *cell, f32 deltaX, f32 deltaY, f32 deltaZ);
void actorTableRemoveRange(s16 first, s16 last);
int actorTableSpawn(s16 character, signed char playSound);
void actorTablePushOut(s16 actorIndex);
void actorTableHurryLongestSpawn(void);
s16 actorTableCountActive(void);
void boardProjectToScreen(const Vector4 *query, ScreenVector4 *position);

void actorTableStartAppear(s16 actorIndex);

void actorTableEnterGoal(s16 actorIndex, EntryCoord *cell);

s32 actorTableStepSpawn(s16 actorIndex);
f32 liftBottomAtPoint(Vector4 *point, s16 liftIndex);
s32 actorTableStepMotion(s16 actorIndex);
void actorTableStartCharacterSwap(s16 actorIndex);
void actorTablePushOutAll(void);
void boardCellAtPosition(TransformPosition *position, EntryCoord *cell);
/* Empty debug-drawing hooks (lines, points, markers); the retail build draws nothing. */
void debugDrawPoints(TransformPosition *points, TransformPosition *end, s32 count);
void debugDrawMarker(TransformPosition *point, s32 kind, f32 scale);
void debugDrawLine(TransformPosition *startPosition, TransformPosition *endPosition, s32 tickInterval);

f32 actorTableStandHeight(s16 actorIndex, s16 standIndex);
void debugDrawReset(void);
s32 stageCheckGameOver(void);
void boardCameraUpdate(void);


/* The header of the first file of an actor (0x20 bytes; not sure of its fields). */
typedef struct ActorFileHeaderA {
    int words[8];
} ActorFileHeaderA;

/* The header of the second file of an actor (0x18 bytes; not sure of its fields). */
typedef struct ActorFileHeaderB {
    int words[6];
} ActorFileHeaderB;

/* The two resource files of an actor: their file numbers, loaded data and payload headers (with a copy of each). */
typedef struct ActorFileSet {
    int fileNumberA;               /* 0x00 */
    int fileNumberB;               /* 0x04 */
    void *dataA;                   /* 0x08 */
    void *dataB;                   /* 0x0C */
    ActorFileHeaderA *headerA;     /* 0x10 */
    ActorFileHeaderA headerACopy;  /* 0x14 */
    ActorFileHeaderB *headerB;     /* 0x34 */
    ActorFileHeaderB headerBCopy;  /* 0x38 */
} ActorFileSet;

extern ActorFileSet *gActorFiles;
void actorFilesLoad(s16 index, int fileA, int fileB, signed char preloaded);

void actorTableRemoveEntry(s16 actorIndex);
void actorTableCreateEntry(s16 actorIndex, s16 character);

#endif
