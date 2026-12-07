#include "common.h"
#include "ov02/battleMapRecords.h"
#include "ov02/unit_side_table.h"
#include "ov02/batNativesMapLook.h"
#include "ov02/scene_load.h"
#include "ov02/battleMapRecord.h"
#include "shared.h"
#include "main/gameLoop.h"
#include "main/control_entry.h"

unsigned short xglSRand(void);
#include "main/undulate.h"
#include "main/xenoActor.h"
#include "main/xgl_2.h"

struct XenoActor;

struct XenoActor *XenoActorAlloc(void);

struct BattleMapRecord;

/*
 * gBattleMapActive is the one-entry table of battle map record (BattleMapRecord) pointers and gBattleMapActiveCount its count:
 * battleMapActiveInsert fills the entry and bumps the count, battleMapActiveRemove clears it and drops the count.
 */
static struct BattleMapRecord * gBattleMapActive;
static int gBattleMapActiveCount;
struct BattleMapRecord *battleMapRecordInit(void *initArgument);
void monsSlotEmptyUpdate(void);
int battleMapActiveInsert(struct BattleMapRecord *mapRecord);

static s32 gBattleSceneFrameCount;

void battleSceneFrameCountReset(void) {
    gBattleSceneFrameCount = 0;
}

static s32 gBattleSceneLoopState;
void pxySetFieldMode(s32 enabled);
void pxyEnableFlag8(void);
void sbRunThreads(void);
void slotSetAllPaused(s32 enabled);
void XenoActorDoit(void);
void sefFrameUpdate(void);
void battleCameraUpdate(void);
void XenoActorDisp(void);
void sceneFrameUpdate(void);

/* The battle scene loop: runs the per-frame updates until the soft reset is pressed or battleSceneIsDone says the
 * scene is over. Each frame that runs counts into gBattleSceneFrameCount. */
void battleSceneLoop(void)
{
    gBattleSceneLoopState = 0;
    while (battleSoftResetPressed() == 0) {
        pxySetFieldMode(1);
        pxyEnableFlag8();
        battleMapColorApply();
        if (battleSceneSkipFrameHook() == 0) {
            sbRunThreads();
            battleRunUpdateAll();
            slotSetAllPaused(0);
            XenoActorDoit();
            sefFrameUpdate();
            battleCameraUpdate();
            XenoActorDisp();
            sceneFrameUpdate();
            if (battleSceneIsDone() != 0) {
                break;
            }
            gBattleSceneFrameCount++;
        }
        xglSleep();
    }
}

#include "main/pad_data.h"

/* 1 when START is pressed and every bit of PAD_SOFT_RESET_HELD is held (this also sets gSoftResetPressed and the
 * gameAbortRequest flag); 0 otherwise. */
extern s32 gSoftResetPressed;
s32 battleSoftResetPressed(void)
{
    s32 mask;

    if (PadData[0].pressed & PAD_START) {
        mask = PAD_SOFT_RESET_HELD;
        if ((PadData[0].directionHeld & mask) == mask) {
            gameAbortRequest();
            gSoftResetPressed = 1;
            return 1;
        }
    }
    return 0;
}

/* Always returns 0, so battleSceneLoop runs its frame updates on every pass (a null frame-skip hook). */
s32 battleSceneSkipFrameHook(void) {
    return 0;
}

s32 battleSceneFrameCountGet(void) {
    return gBattleSceneFrameCount;
}

static DoublewordVector4 gBattleMapColor;

/* Resets the map colour to white (1.0 in all four components) and empties the active map record table. */
void battleMapReset(void)
{
    gBattleMapColor.vector.x = gBattleMapColor.vector.y = gBattleMapColor.vector.z = gBattleMapColor.vector.w = 1.0f;
    gBattleMapActive = 0;
    gBattleMapActiveCount = 0;
}

/* Stores the two doublewords of color as the map colour (the mapColor native). */
void battleMapColorStore(DoublewordVector4 *color) {
    gBattleMapColor.words[0] = color->words[0];
    gBattleMapColor.words[1] = color->words[1];
}

void pxySetColorScale(void *);

/* Applies the map colour as the colour scale of the draw path. */
void battleMapColorApply(void) {
    pxySetColorScale(&gBattleMapColor);
}

/*
 * battleMapRecordCreate: makes a new battle map record (BattleMapRecord, the model of the battle map, not a monster) with
 * battleMapRecordInit and inserts it with battleMapActiveInsert. Returns the record, or 0
 * when battleMapRecordInit fails. Callers: battleStreamOpen, battleStepOpenHandles.
 */
struct BattleMapRecord *battleMapRecordCreate(void *initArgument) {
    struct BattleMapRecord *mapRecord;

    mapRecord = battleMapRecordInit(initArgument);
    if (mapRecord != 0) {
        battleMapActiveInsert(mapRecord);
    }
    return mapRecord;
}

void battleMapAllocActor(struct BattleMapRecord *mapRecord);

/* Claims a free map record, stores initArgument and clears its callback and init words, then allocates its actor.
 * Returns 0 when no record is free. */
struct BattleMapRecord *battleMapRecordInit(void *initArgument)
{
    struct BattleMapRecord *mapRecord;

    mapRecord = (BattleMapRecord *) battleMapRecordClaim();
    if (mapRecord == 0) {
        return mapRecord;
    }
    mapRecord->initArgument = initArgument;
    mapRecord->callback = 0;
    mapRecord->initWord08 = 0;
    mapRecord->initWord0C = 0;
    battleMapAllocActor(mapRecord);
    return mapRecord;
}

struct XenoActor *XenoActorAlloc(void);

/* Allocates the actor of a map record (the model of the battle map), starts it hidden, puts it at the origin and sets its rotation.y from
 * batMapAngleGet. */
void battleMapAllocActor(struct BattleMapRecord *mapRecord)
{
    struct XenoActor *actor = XenoActorAlloc();

    mapRecord->actor = actor;
    actor->drawFlags |= ACTOR_STATE_HIDDEN;
    actor->position.x = actor->position.y = actor->position.z = 0.0f;
    actor->rotation.y = batMapAngleGet();
}

void XenoActorRelease(struct XenoActor *actor);
int battleMapActiveRemove(struct BattleMapRecord *slot);

/* Releases the record's slot and its actor, then removes the record from the active table (returns that result). */
int battleMapRelease(struct BattleMapRecord *mapRecord)
{
    battleMapRecordRelease();
    XenoActorRelease(mapRecord->actor);
    return battleMapActiveRemove(mapRecord);
}

/* Clears ACTOR_STATE_HIDDEN in the actor's draw flags. */
void battleMapShowActor(struct BattleMapRecord *mapRecord) {
    struct XenoActor *actor;

    actor = mapRecord->actor;
    actor->drawFlags &= ~ACTOR_STATE_HIDDEN;
}

/* Sets ACTOR_STATE_HIDDEN in the actor's draw flags. */
void battleMapHideActor(struct BattleMapRecord *mapRecord) {
    struct XenoActor *actor;

    actor = mapRecord->actor;
    actor->drawFlags |= ACTOR_STATE_HIDDEN;
}

/* gBattleMapNumber: the map number of the battle, set and read by battleMapNumberSet and battleMapNumberGet; battleMapRecordCreate(battleMapNumberGet()) creates the map record with it. */
extern s32 gBattleMapNumber;

void battleMapNumberSet(s32 newMapNumber) {
    gBattleMapNumber = newMapNumber;
}

s32 battleMapNumberGet(void) {
    return gBattleMapNumber;
}

/* Stores the address of gBattleMapActive in activeSlotsOut and returns 1. */
int battleMapActiveGet(struct BattleMapRecord ***activeSlotsOut)
{
    *activeSlotsOut = &gBattleMapActive;
    return 1;
}

/* Stores the map record in the active table when its entry is free; returns 1 when it did, 0 when the entry is taken. */
int battleMapActiveInsert(struct BattleMapRecord *mapRecord)
{
    /* kept: the pointer locals decide the emitted order (the direct global form is NOTSTRICT). */
    struct BattleMapRecord **activeSlot = &gBattleMapActive;
    int *activeSlotCount = &gBattleMapActiveCount;

    if (*activeSlot == 0) {
        *activeSlot = mapRecord;
        *activeSlotCount = *activeSlotCount + 1;
        return 1;
    }
    return 0;
}

/* Empties the active table entry when it holds the map record; returns 1 when it did, 0 otherwise. */
int battleMapActiveRemove(struct BattleMapRecord *mapRecord)
{
    struct BattleMapRecord **activeSlot = &gBattleMapActive;
    int *activeSlotCount = &gBattleMapActiveCount;

    if (*activeSlot == mapRecord) {
        *activeSlot = 0;
        *activeSlotCount = *activeSlotCount - 1;
        return 1;
    }
    return 0;
}

/* rnd: uniform integer in 0..upperBound. The same name and signature are extern in the other battle-overlay TUs and in X1. */
int rnd(int upperBound)
{
    return xglSRand() % (upperBound + 1);
}

/* battleRollPercent: 1 with probability percent/100 (rnd(99) + 1 is 1..100). */
int battleRollPercent(int percent)
{
    if (percent < rnd(99) + 1) {
        return 0;
    }
    return 1;
}

/* .data: gBattleMapNumber (the map number), the only initialized object of this file. */
s32 gBattleMapNumber = 1;

/* .bss: the uninitialized data of this file, in address order. */
static s32 gBattleSceneFrameCount;
static s32 gBattleSceneLoopState;
static struct BattleMapRecord * gBattleMapActive;
static int gBattleMapActiveCount;
static DoublewordVector4 gBattleMapColor;
