/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_MINIGAME_MAIN_H
#define INCLUDE_OV04_MINIGAME_MAIN_H

#include "shared.h"

/* The OV04 text table: entry n is the string at gTextData + gTextOffsets[n]. */
extern int *gTextOffsets;
extern unsigned char *gTextData;
/* The default position of each entry; below -1022 there is none (-2048: centred). */
extern s16 *gTextDefaultX;
extern s16 *gTextDefaultY;
#define TEXT_ENTRY(entry) ((char *) (gTextData + gTextOffsets[entry]))

extern s16 *gTextAlignments; /* 1 right-aligned text, 2 right and up, 3 up (messageShowEntry) */

/* The files the loading screen reads, in the order of gResourcePaths: the text table, the font, the World.Dat table (stage groups),
   then a model and a texture for each board cell kind. */
#define RESOURCE_COUNT 107
#define RESOURCE_MODEL(kind) (3 + (kind) * 2)
#define RESOURCE_TEXTURE(kind) (4 + (kind) * 2)
extern void *gLoadedResources[RESOURCE_COUNT];
extern const char *gResourcePaths[RESOURCE_COUNT];

/* Functions of ov04/minigame_main.c that other OV04 files call. */
int messageShow(char *text, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                  Vector4 *screen, f32 scale, signed char flag, int color);
void messageSlotsReset(s16 selection);
void messageLogAdd(char *text);
void messageCloseKind(s16 kind);
int messageShowEntry(s16 entry, s16 kind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                     Vector4 *screen, f32 scale, signed char flag, int color);
void messageLogAddEntry(s16 entryId);
s16 messageFindKind(s16 kind);
void messageLogDefaultsSet(void);

void messageLogInit(void);

void soundBankLoad(int bank, s16 fileNumber, signed char loaded);
void minigameMainLoop(void);
void loadingScreenRun(void);
void boardPlayUpdate(void);
void messageTableUpdate(void);
void messageLogUpdate(void);
void messageTableClear(void);

/* Constants of ov04/minigame_main.c. */
#define TEXT_ALIGNMENTS_OFFSET 0x400 /* the text table (gTextOffsets) is read at these word offsets */
#define TEXT_DEFAULT_X_OFFSET 0x600
#define TEXT_DEFAULT_Y_OFFSET 0x800
#define TEXT_DATA_OFFSET 0xA00
#define TEXT_DEFAULT_LIMIT -1022 /* a default x or y below this means the entry has none */
#define TEXT_DEFAULT_CENTRED -2048 /* a default x of this centres the message */
#define TEXT_ALIGN_RIGHT 1 /* gTextAlignments: the message ends at x */
#define TEXT_ALIGN_BOTTOM_RIGHT 2 /* ends at x and at y */
#define TEXT_ALIGN_BOTTOM 3 /* ends at y */

#endif
