/*
 * OV02 original TU 39: 0x00a8dee8..0x00a8e120 (9 functions): script natives of the "bat" module for the face phase, the enemy formation entry, parts, the letterbox and the motion phase
 */
#include "common.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/kaogura.h"
#include "ov02/battle_advance.h"
#include "ov02/unit_motion.h"

struct SbThread;
struct BattleUnit;
int vmArgGet(struct SbThread *thread, int argIndex);

/* Script native faceSet: sets up the face actor phase of unit argument 1 with argument 2 through unitSetupPhaseActor. */
int batFaceSet(struct SbThread *call)
{
    BattleUnit *battleUnit;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    unitSetupPhaseActor(battleUnit, vmArgGet(call, 2));
    return 1;
}

/* Script native eneSet: returns the number of the enemy formation entry that formationPickEntry chose for the battle. */
s32 batEneSet(void) {
    return advanceBlockGet()->blockEntryNumber;
}

struct XenoActor;


int vmStringGet(struct SbThread *thread, int value);
void XenoActorHidePart(struct XenoActor *actor, int value);

/* Script native partsHide: hides the part named by argument 2 of unit argument 1. */
int partsHide(struct SbThread *call)
{
    BattleUnit *battleUnit;
    struct XenoActor *actor;
    int partName;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    actor = battleUnit->motionActor;
    partName = vmStringGet(call, vmArgGet(call, 2));
    XenoActorHidePart(actor, partName);
    return 1;
}

void XenoActorShowPart(struct XenoActor *actor, int value);

/* Script native partsShow: shows the part named by argument 2 of unit argument 1. */
int partsShow(struct SbThread *call)
{
    BattleUnit *battleUnit;
    struct XenoActor *actor;
    int partName;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    actor = battleUnit->motionActor;
    partName = vmStringGet(call, vmArgGet(call, 2));
    XenoActorShowPart(actor, partName);
    return 1;
}

s32 sceneMaskSet(s32);
/* Script native cinemaOn: clears the scene mask and switches the letterbox band on (letterboxOn). Nothing is suspended. */
s32 batCinemaOn(void) {
    sceneMaskSet(0);
    letterboxOn();
    return 1;
}

/* Script native cinemaOff: switches the letterbox band off (letterboxOff) and sets the scene mask. */
s32 batCinemaOff(void) {
    letterboxOff();
    sceneMaskSet(1);
    return 1;
}

/* Script native motSet: sets the motion phase of unit argument 1 to argument 2. */
s32 batMotSet(struct SbThread *call) {
    BattleUnit *battleUnit;
    int battleUnitIndex;
    int battleUnitMode;

    battleUnitIndex = vmArgGet(call, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    battleUnitMode = vmArgGet(call, 2);
    unitSetMotionPhase(battleUnit, battleUnitMode);
    return 1;
}

/* Script native motGet: advances the actor key of unit argument 1 (unitActorKeyNext); the value reaches the script (declared void, value left in the return register). */
void batMotGet(struct SbThread *call) {
    int battleUnitIndex;
    BattleUnit *battleUnit;
    battleUnitIndex = vmArgGet(call, 1);
    battleUnit = unitTblEntryGet(battleUnitIndex);
    unitActorKeyNext(battleUnit);
}

/* Script native liveGet: the live count of the side of argument 1 (unitLiveNumGet); the value reaches the script (declared void, value left in the return register). */
void batLiveGet(struct SbThread *call) {
    int battleUnitIndex;
    battleUnitIndex = vmArgGet(call, 1);
    unitLiveNumGet(battleUnitIndex);
}
