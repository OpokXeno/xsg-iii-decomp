/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_BATTLEMAPRECORD_H
#define INCLUDE_OV02_BATTLEMAPRECORD_H

/* The battle map record type shared by the battle overlay (offsets measured with the compiler). */

#include "shared.h"
#include "main/xenoActor.h"

/* The battle map record (the model of the battle map), declared here and defined below. */
typedef struct BattleMapRecord BattleMapRecord;

/*
 * One battle map record (it is not a monster). The flags word uses BATTLE_SLOT_* (battle_slot.h). battleMapRecordInit stores its argument in the word at
 * +0x10, clears the words at +0x4, +0x8 and +0xC, and calls battleMapAllocActor, which stores the new actor at +0x14. The
 * update and draw callbacks sit at +0x4 and +0x8, so those words have two views (a union where both are used).
 */
struct BattleMapRecord {
    int flags;
    union {
        int (*update)(struct BattleMapRecord *slot); /* +0x4: update sweep */
        void (*callback)(void);               /* +0x4: battleMapRecordInit stores the empty callback */
    };
    union {
        int (*draw)(struct BattleMapRecord *slot);   /* +0x8: draw sweep */
        unsigned int initWord08;              /* +0x8: battleMapRecordInit clears it */
    };
    unsigned int initWord0C; /* +0xC: battleMapRecordInit clears it */
    void *initArgument; /* +0x10: battleMapRecordInit stores its argument */
    struct XenoActor *actor; /* +0x14: the actor the record drives (battleMapAllocActor stores it) */
};


void battleSceneFrameCountReset(void);
void battleSceneLoop(void);
s32 battleSoftResetPressed(void);
s32 battleSceneSkipFrameHook(void);
s32 battleSceneFrameCountGet(void);
void battleMapReset(void);
void battleMapColorApply(void);
s32 battleMapNumberGet(void);
int rnd(int upperBound);
int battleRollPercent(int percent);
struct BattleMapRecord *battleMapRecordCreate(void *initArgument);
int battleMapRelease(struct BattleMapRecord *mapRecord);
int battleMapActiveGet(struct BattleMapRecord ***activeSlotsOut);
void battleMapColorStore(DoublewordVector4 *color);
void battleMapHideActor(struct BattleMapRecord *monster);
void battleMapShowActor(struct BattleMapRecord *monster);

#endif
