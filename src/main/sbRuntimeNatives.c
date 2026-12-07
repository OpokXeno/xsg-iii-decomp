#include "common.h"
#include "shared.h"
#include "main/sb_vm.h"
#include "main/xenoActor.h"
#include "main/xgl_pad.h"
#include "main/gameLoopRuntime.h"

/* Messages in a thread's queue (sbQueueReset: first 0, last 0xF). */
#define SB_QUEUE_LAST 0xF

int sbSlotJumpRequest();

struct SbThread;

int VM_PLUGIN_CNT_GET(struct SbThread *thread);

int vmArgGet(struct SbThread *thread, int vmArgPosition);

int scriptGetItem(SbThread *thread);

extern const char gSpaceSceneNames[7][16];
extern const char gRuntimeNameSetNumber[16];

extern PadRecord PadData[];

/* Script native "padRead": argument 1 picks the pad 0 state: 0 held, 1 pressed, 2 repeated (other keys read 0). Needs exactly one argument. */
int scriptPadRead(SbThread *thread) {
    int key;
    int autoSelectFlags;

    autoSelectFlags = 0;
    if (VM_PLUGIN_CNT_GET(thread) != 1) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    key = vmArgGet(thread, 1);
    switch (key) {
    case 0:
        autoSelectFlags = PadData[0].held;
        break;
    case 1:
        autoSelectFlags = PadData[0].pressed;
        break;
    case 2:
        autoSelectFlags = PadData[0].repeated;
        break;
    }
    return autoSelectFlags;
}

/* Script native "analogRead": argument 1 picks analog axis 0 to 3 of pad 0 (0 for other keys). Needs exactly one argument. */
int scriptAnalogRead(SbThread *thread) {
    int key;
    int axisValue;

    axisValue = 0;
    if (VM_PLUGIN_CNT_GET(thread) != 1) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    key = vmArgGet(thread, 1);
    switch (key) {
    case 0:
        axisValue = PadData[0].axis[0];
        break;
    case 1:
        axisValue = PadData[0].axis[1];
        break;
    case 2:
        axisValue = PadData[0].axis[2];
        break;
    case 3:
        axisValue = PadData[0].axis[3];
        break;
    }
    return axisValue;
}

typedef signed char s8;

typedef int s32;

/* The part of the game loop runtime these natives use. */
typedef struct GameLoopRuntime {
    u8 unmodeled_000[0x10];
    s16 nextSceneNumber;   /* +0x010: the two values scriptNextMapSet stores (setNextMap) */
    s16 nextEntryIndex;    /* +0x012 */
    u8 unmodeled_014[0x1E8 - 0x14];
    float loopScaleFirst;  /* +0x1E8 */
    float loopScaleSecond; /* +0x1EC */
    s32 partHideFlags;     /* +0x1F0 */
} GameLoopRuntime;

extern GameLoopRuntime gGameLoopRuntimeStorage[];

s32 vmArgTagIsZero(SbThread *thread, s32 vmArgPosition);

/* Script native "setNextMap": takes one or two arguments (else a slot jump). Stores the scene number (argument 1) and the
 * entry index (argument 2, -1 when absent) in gGameLoopRuntimeStorage for the later "jumpToNext" (scriptNextMapJump). */
s32 scriptNextMapSet(SbThread *thread)
{
    s16 firstVmArg;
    s16 secondVmArg;
    s16 storedSecondVmArg;

    if ((VM_PLUGIN_CNT_GET(thread) <= 0) || (VM_PLUGIN_CNT_GET(thread) >= 3)) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    firstVmArg = vmArgGet(thread, 1);
    if (vmArgTagIsZero(thread, 2) == 0) {
        secondVmArg = vmArgGet(thread, 2);
        storedSecondVmArg = secondVmArg;
    } else {
        storedSecondVmArg = -1;
    }
    gGameLoopRuntimeStorage->nextSceneNumber = firstVmArg;
    gGameLoopRuntimeStorage->nextEntryIndex = storedSecondVmArg;
    return 1;
}

s32 placeChangeRequest(s16 first, s16 second);

/* Script native "jumpToNext": when the stored scene number is positive, requests the change of place to it with the stored
 * entry index (placeChangeRequest) and returns 1; otherwise returns 0. */
s32 scriptNextMapJump(void)
{
    GameLoopRuntime *deferredCall;
    s16 secondVmArg;

    deferredCall = gGameLoopRuntimeStorage;
    secondVmArg = deferredCall->nextEntryIndex;
    if (((deferredCall->nextSceneNumber) > 0) == 0U) {
        return 0;
    }
    placeChangeRequest(deferredCall->nextSceneNumber, secondVmArg);
    return 1;
}

/* Script native "getItem": two arguments, the category and the item id; returns the item's inventory count. */
int scriptGetItem(SbThread *thread)
{
    int category;
    int itemId;

    if (VM_PLUGIN_CNT_GET(thread) != 2) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    category = vmArgGet(thread, 1);
    itemId = vmArgGet(thread, 2);
    return itemCountGet(category, itemId);
}

s32 pickupNameGet(s32 groupId, s32 entryId);

s32 pickupModelClassGet(s32 groupId, s32 entryId);

s32 pickupLabelGet(s32 entryIndex);

void itemNotice(s32 label, s32 itemName, s32 amount);

void moneyNotice(s32 label, s32 amount);

void seVoiceStartDefault(unsigned int handle);

/* Script native "setItem": three or four arguments (group, entry, score bias, optional voice flag; else a slot jump). Adds the bias to the item count of group/entry, updates the indexed tables and, unless argument 4 is zero, starts voice 12 (group 10 builds the money notice through moneyNotice, others the item notice through itemNotice). Returns the status from itemCountSet. */
s32 scriptSetItem(SbThread *thread) {
    s32 groupId;
    s32 entryId;
    s32 scoreBias;
    s32 groupStatus;
    s32 playsVoice;
    s32 itemCount;
    s32 itemName;
    s32 entryTally;
    s32 itemLabel;

    if ((VM_PLUGIN_CNT_GET(thread) < 3) || (VM_PLUGIN_CNT_GET(thread) >= 5)) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    groupId = vmArgGet(thread, 1);
    entryId = vmArgGet(thread, 2);
    scoreBias = vmArgGet(thread, 3);
    if (vmArgTagIsZero(thread, 4) == 0) {
        playsVoice = vmArgGet(thread, 4) != 0;
    } else {
        playsVoice = 1;
    }
    itemCount = itemCountGet(groupId, entryId);
    groupStatus = itemCountSet(groupId, entryId, itemCount + scoreBias);
    itemName = pickupNameGet(groupId, entryId);
    entryTally = pickupModelClassGet(groupId, entryId);
    itemLabel = pickupLabelGet(entryTally);
    if (playsVoice != 0) {
        if (groupId == 10) {
            moneyNotice(itemLabel, scoreBias);
        } else {
            itemNotice(itemLabel, itemName, scoreBias);
        }
        seVoiceStartDefault(12);
    }
    return groupStatus;
}

s32 partyCostumeSet(s32, s32);

/* Script native "kisekae": two arguments (slot, value; else a slot jump). Stores the value in game over slot value `slot`
 * (partyCostumeSet, characterResourceTable.c) and returns 1 when it accepts the slot. Nothing in it tests maths; the name
 * scriptKisekae is a leftover. */
s32 scriptKisekae(SbThread *thread) {
    s32 firstVmArg;
    int secondVmArg;

    if (VM_PLUGIN_CNT_GET(thread) != 2) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    firstVmArg = vmArgGet(thread, 1);
    secondVmArg = vmArgGet(thread, 2);
    return partyCostumeSet(firstVmArg, secondVmArg) != 0;
}

/* The 0x210-byte display model record RgDispModelFindByKey returns; only storedValue at +0x210 is modeled. */
typedef struct RgDispModelRecord {
    unsigned char unmodeled_00[0x210];
    s32 storedValue; /* +0x210 */
} RgDispModelRecord;

RgDispModelRecord *RgDispModelFindByKey();

/* Script native "chgTarget": one argument. Stores it at +0x210 of the record of key 0 (the owner model) when it names an existing display model; returns 0 otherwise. */
s32 scriptDispModelValueStore(SbThread *thread) {
    RgDispModelRecord *dispModelRecord;
    s32 recordedValue;

    dispModelRecord = RgDispModelFindByKey(0);
    if (VM_PLUGIN_CNT_GET(thread) != 1) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    recordedValue = vmArgGet(thread, 1);
    if (RgDispModelFindByKey(recordedValue) == 0) {
        return 0;
    }
    dispModelRecord->storedValue = recordedValue;
    return 1;
}

void trapSetStart(f32 x, f32 y, f32 z);

/* Argument vmArgPosition as a percentage: its integer value times 0.01. */
static inline f32 argScaled(SbThread *thread, int vmArgPosition) {
    return (f32) vmArgGet(thread, vmArgPosition) * 0.01f;
}

/* Script native "setTrap": three arguments (else a slot jump), each scaled by 0.01 (argScaled), passed to trapSetStart as the aim point. Returns 1. */
s32 scriptSetTrap(SbThread *thread) {
    f32 x;
    f32 y;
    f32 z;

    if (VM_PLUGIN_CNT_GET(thread) != 3) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    x = argScaled(thread, 1);
    y = argScaled(thread, 2);
    z = argScaled(thread, 3);
    trapSetStart(x, y, z);
    return 1;
}

s32 trapShootAim();

/* Script native "shootTrap": aims the spawner at the first kind-0x10000 model (trapShootAim). Returns 1. */
s32 vmShootTrap(void) {
    trapShootAim();
    return 1;
}

s32 trapClearAll(void);

/* Script native "clearTrap": flags the kind-0x10000 models whose handler is trapStageStun (trapClearAll). Returns 1. */
s32 vmClearTrap(void) {
    trapClearAll();
    return 1;
}

s32 minigameRun();

/* Script native "minigame": resets the scene overlays (minigameRun). Returns 1. */
s32 vmMinigame(void) {
    minigameRun();
    return 1;
}

s32 vmArgGetOrDefault();

s32 intermissionScreenRun();

extern short gPendingIntermission[];

/* Script native "setIntermis": argument 1 (default 0) is stored as the number of the pending intermission picture (gPendingIntermission); a nonzero argument 2 (default 0) shows the intermission screen now (intermissionScreenRun). Returns 1. */
s32 scriptIntermisSet(s32 thread) {
    s32 storedHalfword;
    s32 applyImmediately;

    storedHalfword = vmArgGetOrDefault(thread, 1, 0);
    applyImmediately = vmArgGetOrDefault(thread, 2, 0);
    gPendingIntermission[0] = storedHalfword;
    if (applyImmediately != 0) {
        intermissionScreenRun();
    }
    return 1;
}

s32 vmArgGet();

s32 vmArgTagIsZero();

s32 padVibrationSmallStart();

void Vibration_Set_Strong(unsigned char startValue, unsigned char endValue, int framesTotal);

void Vibration_Stop(void);

/* Script native "vibration": pad value, duration, start strength (default 255) and end strength (default 0). When the pad value or the duration is nonzero it latches the pad value and starts Vibration_Set_Strong; otherwise it stops the vibration. Returns 1. */
s32 sbNativeVibrationStart(s32 thread) {
    s32 latchedPadValue;
    s32 durationFrames;
    s32 startStrength;
    s32 endStrength;

    if (vmArgTagIsZero(thread, 1) == 0) {
        latchedPadValue = vmArgGet(thread, 1);
    } else {
        latchedPadValue = 0;
    }
    if (vmArgTagIsZero(thread, 2) == 0) {
        durationFrames = vmArgGet(thread, 2);
    } else {
        durationFrames = 0;
    }
    if (vmArgTagIsZero(thread, 3) == 0) {
        startStrength = vmArgGet(thread, 3);
    } else {
        startStrength = 255;
    }
    if (vmArgTagIsZero(thread, 4) == 0) {
        endStrength = vmArgGet(thread, 4);
    } else {
        endStrength = 0;
    }
    if ((latchedPadValue | durationFrames) != 0) {
        padVibrationSmallStart(latchedPadValue);
        Vibration_Set_Strong(startStrength, endStrength, durationFrames);
    } else {
        Vibration_Stop();
    }
    return 1;
}

void gameAbortRequest(void);

/* Script native "abort": sets loop flag bit 26 (gameAbortRequest: the game loop soft reset bit), which ends the intermission
 * screen at once. Returns 1. */
s32 scriptAbort(void) {
    gameAbortRequest();
    return 1;
}

/* Script native "exist": returns 1 when a display model with the key of argument 1 exists (RgDispModelFindByKey), else 0. */
s32 scriptExist(s32 thread) {
    s32 stateSourceId;
    stateSourceId = vmArgGet(thread, 1);
    return RgDispModelFindByKey(stateSourceId) != 0;
}

s32 VM_PLUGIN_CNT_GET();

s32 sbSlotJumpRequest();

/* Script native "shadowRange": two arguments, the first and second loop scale in percent, stored as floats in the loop runtime. Needs exactly two arguments. */
s32 scriptShadowRange(s32 thread) {
    s32 loopScaleFirstPercent;
    s32 loopScaleSecondPercent;

    if (VM_PLUGIN_CNT_GET(thread) != 2) {
        sbSlotJumpRequest(thread, 2);
        return 0;
    }
    loopScaleFirstPercent = vmArgGet(thread, 1);
    loopScaleSecondPercent = vmArgGet(thread, 2);
    gGameLoopRuntimeStorage->loopScaleSecond = (float) loopScaleSecondPercent / 100.0f;
    gGameLoopRuntimeStorage->loopScaleFirst = (float) loopScaleFirstPercent / 100.0f;
    return 1;
}

typedef struct ActorOwnerBlock {
    unsigned char unmodeled_000[0x830];
    XenoActor *actor;
} ActorOwnerBlock;

typedef struct HidePartNames {
    const char *names[8];
} HidePartNames;

const HidePartNames gActorHidePartNames[] = {
    { gSpaceSceneNames[0], gSpaceSceneNames[1], gSpaceSceneNames[2], gSpaceSceneNames[3], gSpaceSceneNames[4], gSpaceSceneNames[5], gSpaceSceneNames[6], 0 },
};

ActorOwnerBlock *stateBlockGet(void);

s32 XenoActorHidePart(XenoActor *actor, const char *partName);

void XenoActorSetFadeDistanceScale(float scale);

/* Script native "setKonishi": seven optional arguments (default 0). Arguments 1 to 5 set bits 0x1 to 0x10 of partHideFlags; argument 6 is a scale in percent passed to XenoActorSetFadeDistanceScale; a nonzero argument 7 hides every part named in gActorHidePartNames on the state block actor. Returns 1. */
s32 sbNativeActorPartsHide(s32 thread) {
    s32 hideFirst;
    s32 hideSecond;
    s32 hideThird;
    s32 hideFourth;
    s32 hideFifth;
    s32 modelScalePercent;
    s32 hideNamedParts;
    HidePartNames partNames;
    ActorOwnerBlock *ownerBlock;
    s32 i;

    if (vmArgTagIsZero(thread, 1) == 0) {
        hideFirst = vmArgGet(thread, 1);
    } else {
        hideFirst = 0;
    }
    if (vmArgTagIsZero(thread, 2) == 0) {
        hideSecond = vmArgGet(thread, 2);
    } else {
        hideSecond = 0;
    }
    if (vmArgTagIsZero(thread, 3) == 0) {
        hideThird = vmArgGet(thread, 3);
    } else {
        hideThird = 0;
    }
    if (vmArgTagIsZero(thread, 4) == 0) {
        hideFourth = vmArgGet(thread, 4);
    } else {
        hideFourth = 0;
    }
    if (vmArgTagIsZero(thread, 5) == 0) {
        hideFifth = vmArgGet(thread, 5);
    } else {
        hideFifth = 0;
    }
    if (vmArgTagIsZero(thread, 6) == 0) {
        modelScalePercent = vmArgGet(thread, 6);
    } else {
        modelScalePercent = 0;
    }
    if (vmArgTagIsZero(thread, 7) == 0) {
        hideNamedParts = vmArgGet(thread, 7);
    } else {
        hideNamedParts = 0;
    }

    if (hideFirst != 0) {
        gGameLoopRuntimeStorage->partHideFlags |= 0x1;
    }
    if (hideSecond != 0) {
        gGameLoopRuntimeStorage->partHideFlags |= 0x2;
    }
    if (hideThird != 0) {
        gGameLoopRuntimeStorage->partHideFlags |= 0x4;
    }
    if (hideFourth != 0) {
        gGameLoopRuntimeStorage->partHideFlags |= 0x8;
    }
    if (hideFifth != 0) {
        gGameLoopRuntimeStorage->partHideFlags |= 0x10;
    }
    if (modelScalePercent != 0) {
        XenoActorSetFadeDistanceScale((float) modelScalePercent * 0.01f);
    }
    if (hideNamedParts != 0) {
        partNames = gActorHidePartNames[0];
        ownerBlock = stateBlockGet();
        for (i = 0; partNames.names[i] != 0; i++) {
            XenoActorHidePart(ownerBlock->actor, partNames.names[i]);
        }
    }
    return 1;
}

typedef struct RgDispModel {
    unsigned char unk_00[0x24];
    s32 actorId;
} RgDispModel;

RgDispModel *RgDispModelNextByKind();

s32 XenoActorSetSolverPasses();

/* Script native "dynamaki": argument 1 is a timeout in frames (default 30), set on every kind-7 display model that has an actor id (XenoActorSetSolverPasses). Returns 1. */
s32 sbNativeModelsTimeoutSet(s32 thread) {
    RgDispModel *model;
    s32 timeoutFrames;

    model = 0;
    if (vmArgTagIsZero(thread, 1) == 0) {
        timeoutFrames = vmArgGet(thread, 1);
    } else {
        timeoutFrames = 30;
    }
    for (;;) {
        model = RgDispModelNextByKind(7, model);
        if (model == 0) {
            break;
        }
        if (model->actorId != 0) {
            XenoActorSetSolverPasses(model->actorId, timeoutFrames);
        }
    }
    return 1;
}

s32 warningEffectRelease();

s32 warningOffFramesSet();

/* Script native "warningOff": argument 1 (default 0) is the pending count. Releases the scene effect handle (warningEffectRelease), then sets the pending count when it is positive. Returns 1. */
s32 scriptWarningOff(s32 thread) {
    s32 pendingCount;

    if (vmArgTagIsZero(thread, 1) == 0) {
        pendingCount = vmArgGet(thread, 1);
    } else {
        pendingCount = 0;
    }
    warningEffectRelease();
    if (pendingCount > 0) {
        warningOffFramesSet(pendingCount);
    }
    return 1;
}

typedef struct RuntimeNativeMethod {
    const char *name;
    int (*func)();
    s32 minimumArguments;
} RuntimeNativeMethod;

s32 slotCreateBySelector();
s32 scriptJumpPos();
s32 sbNativeAlwaysSucceed();
s32 scriptMoviePlay();
s32 sbNativeCdUpdateMaxByte();
s32 scriptProgressGet();
s32 scriptEventPlay();
s32 sbNativeNoop();
s32 scriptJumpLocator();
s32 scriptFlagSet();
s32 scriptProgressSet();
s32 scriptEventHandlerSet();
s32 scriptFlagGet();
s32 scriptMapPreload();
s32 scriptMapJump();
s32 scriptDoorClose();
s32 scriptDoorOpen();
s32 scriptEncountBoss();
s32 scriptEncount();
s32 scriptFogOverrideSet();
s32 scriptSysParamGet();
s32 scriptMovingActorCreate();
s32 scriptSysParamSet();
s32 scriptColorFilterSet();
s32 scriptDoorFlagBitsSet();
s32 scriptDoorParamSet();
s32 scriptSlotPlace();
s32 scriptPlayerSpeedSet();
s32 scriptMapColorSet();
s32 scriptMapAlphaInvertSet();
s32 scriptFadeColorSet();
s32 scriptBattleMapSet();

RuntimeNativeMethod gSbRuntimeNativeTable[] = {
    { gRuntimeNameSetNumber, slotCreateBySelector, 2 },
    { "setPos", scriptSlotPlace, 1 },
    { "setLocator", scriptMovingActorCreate, 8 },
    { "setPcSpeed", scriptPlayerSpeedSet, 1 },
    { "setFog", scriptFogOverrideSet, 8 },
    { "setColorFilter", scriptColorFilterSet, 1 },
    { "setMapAlphaInvert", scriptMapAlphaInvertSet, 1 },
    { "setMapColor", scriptMapColorSet, 3 },
    { "setFadeColor", scriptFadeColorSet, 3 },
    { "setBattleMap", scriptBattleMapSet, 1 },
    { "setDoorAttr", scriptDoorFlagBitsSet, 3 },
    { "setDoorParam", scriptDoorParamSet, 2 },
    { "openDoor", scriptDoorOpen, 1 },
    { "closeDoor", scriptDoorClose, 1 },
    { "loadEnemy", sbNativeNoop, 1 },
    { "encount", scriptEncount, 1 },
    { "encountBoss", scriptEncountBoss, 1 },
    { "message", scriptEventHandlerSet, 2 },
    { "jumpPos", scriptJumpPos, 3 },
    { "jumpLocator", scriptJumpLocator, 1 },
    { "mapPreload", scriptMapPreload, 1 },
    { "mapJump", scriptMapJump, 1 },
    { "getSceneFlag", scriptProgressGet, 0 },
    { "setSceneFlag", scriptProgressSet, 1 },
    { "getFlag", scriptFlagGet, 1 },
    { "setFlag", scriptFlagSet, 2 },
    { "getSysParam", scriptSysParamGet, 1 },
    { "setSysParam", scriptSysParamSet, 2 },
    { "event", scriptEventPlay, 1 },
    { "openingNarr", sbNativeAlwaysSucceed, 0 },
    { "mpeg2", scriptMoviePlay, 1 },
    { "padRead", scriptPadRead, 1 },
    { "analogRead", scriptAnalogRead, 1 },
    { "setNextMap", scriptNextMapSet, 1 },
    { "jumpToNext", scriptNextMapJump, 0 },
    { "getItem", scriptGetItem, 2 },
    { "setItem", scriptSetItem, 3 },
    { "kisekae", scriptKisekae, 2 },
    { "chgTarget", scriptDispModelValueStore, 1 },
    { "setTrap", scriptSetTrap, 3 },
    { "shootTrap", vmShootTrap, 0 },
    { "clearTrap", vmClearTrap, 0 },
    { "minigame", vmMinigame, 0 },
    { "setIntermis", scriptIntermisSet, 1 },
    { "vibration", sbNativeVibrationStart, 0 },
    { "abort", scriptAbort, 0 },
    { "exist", scriptExist, 0 },
    { "shadowRange", scriptShadowRange, 2 },
    { "setKonishi", sbNativeActorPartsHide, 0 },
    { "dynamaki", sbNativeModelsTimeoutSet, 0 },
    { "warningOff", scriptWarningOff, 0 },
    { "waitRead", sbNativeCdUpdateMaxByte, 0 },
    { 0, 0, 0 },
};

const char gRuntimeNameSetNumber[16] = "setNumber";
