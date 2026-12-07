#include "common.h"
#include "main/messageRuntime.h"
#include "main/sefEffectRuntime.h"

typedef int s32;

typedef short s16;

void doorMotionFinish(s32 object);

/* Script native behind openDoor: starts the entry motion of a display model slot and of its pair (the slot at index 6); a nonzero second argument finishes the motion instead. */
s32 scriptDoorOpen(s32 scriptThread) {
    s32 slotKindSelector;
    s32 slotOptionFlag;
    s32 *dispModelSlot;
    if (VM_PLUGIN_CNT_GET(scriptThread) <= 0) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    slotKindSelector = vmArgGet(scriptThread, 1);
    slotOptionFlag = vmArgTagIsZero(scriptThread, 2) != 0 ? 0 : vmArgGet(scriptThread, 2);
    dispModelSlot = RgDispModelFindByKey(slotKindSelector);
    if (dispModelSlot == 0) {
        return 0;
    }
    if (slotOptionFlag != 0) {
        doorMotionFinish((s32) dispModelSlot);
        doorMotionFinish(dispModelSlot[6]);
    } else {
        doorMotionStart(dispModelSlot, 0, 1);
        doorMotionStart((s32 *) dispModelSlot[6], 0, 0);
    }
    return 1;
}

s32 *RgDispModelFindByKey(s32 slotKindSelector);

s32 doorMotionStart(s32 *dispModelSlot, s32 a, s32 b);

/* Script native behind closeDoor: starts the entry motion of a display model slot with arguments (1, 1) and of its pair (the slot at index 6) with (1, 0). */
s32 scriptDoorClose(s32 scriptThread) {
    s32 *dispModelSlot;
    if (VM_PLUGIN_CNT_GET(scriptThread) != 1) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    dispModelSlot = RgDispModelFindByKey(vmArgGet(scriptThread, 1));
    if (dispModelSlot == 0) {
        return 0;
    }
    doorMotionStart(dispModelSlot, 1, 1);
    doorMotionStart((s32 *) dispModelSlot[6], 1, 0);
    return 1;
}

/* Script native behind loadEnemy: does nothing and returns 0. */
s32 sbNativeNoop(void) {
    return 0;
}

s32 VM_PLUGIN_CNT_GET();

s32 sbSlotJumpRequest();

s32 vmArgGet();

void gameIdFileLoad(s32 value, s32 mode);

s32 vmArgTagIsZero(s32 scriptThread, s32 argIndex);

void battleRequestSet(s32 effectIndex, s32 effectPrimaryArg, s32 effectSecondaryArg, s32 effectTertiaryArg, s32 effectOption);

/* Script native behind encount: requests a battle. Stores the scripted battle parameters (battleRequestSet, index 0) from
   argument 1 with the option from argument 2 (1 when its tag is empty). */
s32 scriptEncount(s32 scriptThread) {
    s32 effectPrimaryArg;
    s32 effectOption;
    s32 argTwoTagIsZero;
    if (VM_PLUGIN_CNT_GET(scriptThread) <= 0 || VM_PLUGIN_CNT_GET(scriptThread) >= 3) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    effectPrimaryArg = vmArgGet(scriptThread, 1);
    argTwoTagIsZero = vmArgTagIsZero(scriptThread, 2);
    effectOption = argTwoTagIsZero == 0 ? vmArgGet(scriptThread, 2) : 1;
    battleRequestSet(0, effectPrimaryArg, 0, 0, effectOption);
    return 1;
}

/* Script native behind encountBoss: requests a boss battle. Stores the scripted battle parameters (battleRequestSet) with
   an index from 1 to 3 chosen by the nonzero arguments 2 and 3; argument 4 is the final option (1 when its tag is empty). */
s32 scriptEncountBoss(s32 scriptThread) {
    s32 effectIndex;
    s32 effectPrimaryArg;
    s32 effectSecondaryArg;
    s32 effectTertiaryArg;
    s32 effectFinalArg;
    if (VM_PLUGIN_CNT_GET(scriptThread) <= 0 || VM_PLUGIN_CNT_GET(scriptThread) >= 5) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    effectPrimaryArg = vmArgGet(scriptThread, 1);
    effectIndex = 1;
    effectTertiaryArg = 0;
    effectSecondaryArg = 0;
    effectFinalArg = vmArgTagIsZero(scriptThread, 4) != 0 ? 1 : vmArgGet(scriptThread, 4);
    if (vmArgTagIsZero(scriptThread, 2) == 0) {
        effectSecondaryArg = vmArgGet(scriptThread, 2);
        if (effectSecondaryArg != 0) {
            effectIndex = 2;
            if (vmArgTagIsZero(scriptThread, 3) == 0) {
                effectTertiaryArg = vmArgGet(scriptThread, 3);
                if (effectTertiaryArg != 0) {
                    effectIndex = 3;
                }
            }
        }
    }
    battleRequestSet(effectIndex, effectPrimaryArg, effectSecondaryArg, effectTertiaryArg, effectFinalArg);
    return 1;
}

s32 sbEventHandlerSet(s32 index, s32 value);

/* Script native behind message: stores argument 2 as the place script handler entry position of the event kind given by
   argument 1 (sbEventHandlerSet). */
s32 scriptEventHandlerSet(s32 scriptThread) {
    s32 nativeSlotIndex;
    s32 nativeSlotValue;

    if (VM_PLUGIN_CNT_GET() != 2) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    nativeSlotIndex = vmArgGet(scriptThread, 1);
    nativeSlotValue = vmArgGet(scriptThread, 2);
    sbEventHandlerSet(nativeSlotIndex, nativeSlotValue);
    return 1;
}

s32 jumpPointAdd(s32 effectPrimaryArg, s32 effectSecondaryArg, s32 effectTertiaryArg, AlignedVector4 *offset);

/* Script native behind jumpPos (3 to 6 arguments): passes arguments 1 to 3 to jumpPointAdd with an offset vector from arguments 4 to 6 (scaled by 0.01), or with NULL when argument 4 is empty. The offset starts as a copy of vf0. */
s32 scriptJumpPos(s32 scriptThread) {
    s16 effectPrimaryArg;
    s16 effectSecondaryArg;
    s16 effectTertiaryArg;
    AlignedVector4 modelPositionOffset;
    if (VM_PLUGIN_CNT_GET(scriptThread) < 3 || VM_PLUGIN_CNT_GET(scriptThread) >= 7) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    __asm__ __volatile__("sqc2 vf0, 0(%0)" : : "r"(&modelPositionOffset) : "memory");
    effectPrimaryArg = vmArgGet(scriptThread, 1);
    effectSecondaryArg = vmArgGet(scriptThread, 2);
    effectTertiaryArg = vmArgGet(scriptThread, 3);
    if (vmArgTagIsZero(scriptThread, 4) != 0) {
        return jumpPointAdd(effectPrimaryArg, effectSecondaryArg, effectTertiaryArg, 0);
    }
    modelPositionOffset.x = vmArgGet(scriptThread, 4) * 0.01f;
    modelPositionOffset.y = vmArgGet(scriptThread, 5) * 0.01f;
    modelPositionOffset.z = vmArgGet(scriptThread, 6) * 0.01f;
    return jumpPointAdd(effectPrimaryArg, effectSecondaryArg, effectTertiaryArg, &modelPositionOffset);
}

s32 markerPositionGet(s32 *request, s16 value);

s32 mapUnitSetPosition(s32 *object, s32 *request);

s32 XenoActorSetSolverPasses(s32 handle, s32 timeout);

/* Script native behind jumpLocator: builds a marker position from argument 1, moves the slot 0 object there, then sets the first word of its subobject (the word at index 9) to 0x1E. */
s32 scriptJumpLocator(s32 scriptThread)
{
  s32 markerPosition[4];
  s32 queuedRequestValue;
  s32 subobjectHandle;
  s32 *positionObject;
  if (VM_PLUGIN_CNT_GET(scriptThread) != 1)
  {
    sbSlotJumpRequest(scriptThread, 2);
    return 0;
  }
  positionObject = RgDispModelFindByKey(0);
  if (positionObject != 0)
  {
    queuedRequestValue = vmArgGet(scriptThread, 1);
    markerPositionGet(&markerPosition[0], queuedRequestValue);
    mapUnitSetPosition(positionObject, &markerPosition[0]);
    subobjectHandle = positionObject[9];
    if (subobjectHandle != 0)
    {
      XenoActorSetSolverPasses(subobjectHandle, 0x1E);
    }
  }
  return 1;
}

/* Script native behind mapPreload: for a nonnegative argument sets game flag 0x400000 and requests the CD record of that id (gameIdFileLoad); otherwise clears the flag. */
s32 scriptMapPreload(s32 scriptThread) {
    s16 cameraValue;
    if (VM_PLUGIN_CNT_GET() != 1) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    cameraValue = vmArgGet(scriptThread, 1);
    if (cameraValue >= 0) {
        gGameLoopRuntimeStorage.flags |= 0x400000;
        gameIdFileLoad(cameraValue, 1);
    } else {
        gGameLoopRuntimeStorage.flags &= 0xffbfffff;
    }
    return 1;
}

void placeChangeRequest(s32 effectPrimaryArg, s32 effectSecondaryArg);

/* Script native behind mapJump: requests the change of place to the positive argument 1, with argument 2 (-1 when its tag is
   empty) as the entry index. */
s32 scriptMapJump(s32 scriptThread) {
    s16 changeValue;
    s16 changeOption;
    if (VM_PLUGIN_CNT_GET(scriptThread) <= 0 || VM_PLUGIN_CNT_GET(scriptThread) >= 4) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    changeValue = vmArgGet(scriptThread, 1);
    changeOption = vmArgTagIsZero(scriptThread, 2) != 0 ? -1 : vmArgGet(scriptThread, 2);
    if (changeValue <= 0) {
        return 0;
    }
    placeChangeRequest(changeValue, changeOption);
    return 1;
}

s32 storyProgressGet(s32 slot, s32 mode);

/* Script native behind getSceneFlag: takes no argument and returns the story progress number (storyProgressGet). */
s32 scriptProgressGet(s32 scriptThread) {
    if (VM_PLUGIN_CNT_GET() != 0) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    return storyProgressGet(scriptThread, 2);
}

s32 storyProgressSet(s32 value);

/* Script native behind setSceneFlag: stores argument 1 as the story progress number (storyProgressSet). */
s32 scriptProgressSet(s32 scriptThread) {
    s32 storedValue;
    if (VM_PLUGIN_CNT_GET() >= 2) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    storedValue = vmArgGet(scriptThread, 1);
    return storyProgressSet(storedValue);
}

s32 bitmapTestBit(s32 bit);

s32 saveFlagByteGet(s32 index);

/* Index bit that selects the save flag bytes (saveFlagByteGet and saveFlagByteSet) instead of the bitmap. */
#define SCRIPT_BIT_SAVE_FLAG 0x1000

/* Script native behind getFlag: returns the flag of argument 1 from the save flag bytes when SCRIPT_BIT_SAVE_FLAG is set in the index, from the bitmap otherwise. */
s32 scriptFlagGet(s32 scriptThread)
{
  s32 bitIndex;
  int *flagSelectRef;
  int flagSelect;
  if (VM_PLUGIN_CNT_GET() >= 2)
  {
    sbSlotJumpRequest(scriptThread, 2);
    return 0;
  }
  bitIndex = vmArgGet(scriptThread, 1);
  /* kept: the flagSelectRef alias decides the emitted test; a direct test does not match. */
  flagSelectRef = &flagSelect;
  flagSelect = bitIndex & SCRIPT_BIT_SAVE_FLAG;
  if (*flagSelectRef)
  {
    return saveFlagByteGet(bitIndex);
  }
  return bitmapTestBit(bitIndex);
}

s32 bitmapSetBit(s32 bit, s32 value);

s32 saveFlagByteSet(s32 index, s32 value);

/* Script native behind setFlag: stores argument 2 as the flag of argument 1, in the save flag bytes when SCRIPT_BIT_SAVE_FLAG is set in the index, in the bitmap otherwise. */
s32 scriptFlagSet(s32 scriptThread)
{
  s32 bitIndex;
  s32 bitValue;
  s32 *bitValueRef;
  s32 bitValueCopy;
  if (VM_PLUGIN_CNT_GET() >= 3)
  {
    sbSlotJumpRequest(scriptThread, 2);
    return 0;
  }
  bitIndex = vmArgGet(scriptThread, 1);
  bitValue = vmArgGet(scriptThread, 2);
  /* kept: the bitValueRef alias decides the emitted copy; a direct copy does not match. */
  bitValueRef = &bitValue;
  bitValueCopy = *bitValueRef;
  if (bitIndex & SCRIPT_BIT_SAVE_FLAG)
  {
    return saveFlagByteSet(bitIndex, bitValueCopy);
  }
  return bitmapSetBit(bitIndex, bitValue);
}

extern s16 gSaveTags[];

extern s16 gSysParamWordA[];

extern s16 gSysParamWordB[];


/* Script native behind getSysParam: returns the system parameter of argument 1: the save tag (0), the counters gSysParamWordA and gSysParamWordB (1 and 2), bit 21 of the game flags (3), or whether the boot mode is 2 (4). */
s32 scriptSysParamGet(s32 scriptThread) {
    if (VM_PLUGIN_CNT_GET() != 1) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    switch (vmArgGet(scriptThread, 1)) {
    case 0:
        return gSaveTags[0];
    case 1:
        return gSysParamWordA[0];
    case 2:
        return gSysParamWordB[0];
    case 3:
        return (gGameLoopRuntimeStorage.flags >> 21) & 1;
    case 4:
        return gGameBootMode == 2;
    default:
        return 0;
    }
}

/* Names of the seven entries of the scene table: space0000 to space0006. */
const char gSpaceSceneNames[7][16] = {
    "space0000",
    "space0001",
    "space0002",
    "space0003",
    "space0004",
    "space0005",
    "space0006"
};

/* Script native behind setSysParam: sets or clears game flag 0x20 (kind 0, which also sets or clears 0x100000 of display model slot 0), 0x40000 (kind 1) or 0x80000 (kind 2). */
s32 scriptSysParamSet(s32 scriptThread) {
    s32 *dispModelSlot;
    s32 flagToggleKind;
    s32 flagToggleOn;
    dispModelSlot = RgDispModelFindByKey(0);
    if (VM_PLUGIN_CNT_GET(scriptThread) != 2) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    flagToggleKind = vmArgGet(scriptThread, 1);
    flagToggleOn = vmArgGet(scriptThread, 2);
    switch (flagToggleKind) {
    case 0:
        if (flagToggleOn != 0) {
            gGameLoopRuntimeStorage.flags |= 0x20;
            if (dispModelSlot != 0) {
                dispModelSlot[0] |= 0x100000;
            }
        } else {
            gGameLoopRuntimeStorage.flags &= 0xffffffdf;
            if (dispModelSlot != 0) {
                dispModelSlot[0] &= 0xffefffff;
            }
        }
        break;
    case 1:
        if (flagToggleOn != 0) {
            gGameLoopRuntimeStorage.flags |= 0x40000;
        } else {
            gGameLoopRuntimeStorage.flags &= 0xfffbffff;
        }
        break;
    case 2:
        if (flagToggleOn != 0) {
            gGameLoopRuntimeStorage.flags |= 0x80000;
        } else {
            gGameLoopRuntimeStorage.flags &= 0xfff7ffff;
        }
        break;
    default:
        return 0;
    }
    return 1;
}

s32 eventViewerRunEvent();

s32 xevAddModeBits();

s32 vmArgTagGet();

s32 vmStringGet();

/* Script native behind event: for a type-2 tag in argument 1, looks up the keyed entry text, calls xevAddModeBits(1) and runs the event; returns 0 when the tag is not type 2. */
s32 scriptEventPlay(s32 scriptThread) {
    s32 keyedEntryKey;
    s32 keyedEntryText;

    if (VM_PLUGIN_CNT_GET(scriptThread) >= 2) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    if (!((vmArgTagGet(scriptThread, 1) & 0xFF) == 2)) {
        return 0;
    }
    keyedEntryKey = vmArgGet(scriptThread, 1);
    keyedEntryText = vmStringGet(scriptThread, keyedEntryKey);
    xevAddModeBits(1);
    eventViewerRunEvent(keyedEntryText);
    return 1;
}

/* Script native behind openingNarr: does nothing and returns 1. */
s32 sbNativeAlwaysSucceed(void) {
    return 1;
}

s32 moviePlayWithCaptions();

/* Script native behind mpeg2: for a type-2 tag in argument 1, looks up the keyed entry text and plays it as a movie with moviePlayWithCaptions; returns 0 when the tag is not type 2. */
s32 scriptMoviePlay(s32 scriptThread) {
    s32 keyedEntryKey;
    s32 keyedEntryText;

    if (VM_PLUGIN_CNT_GET(scriptThread) >= 2) {
        sbSlotJumpRequest(scriptThread, 2);
        return 0;
    }
    if (!((vmArgTagGet(scriptThread, 1) & 0xFF) == 2)) {
        return 0;
    }
    keyedEntryKey = vmArgGet(scriptThread, 1);
    keyedEntryText = vmStringGet(scriptThread, keyedEntryKey);
    moviePlayWithCaptions(keyedEntryText);
    return 1;
}

s16 gSaveTags[] = { 0 };
s16 gSysParamWordA[] = { 0 };
s16 gSysParamWordB[14] = { 0 };
void *gRgSceneRoot[54] = { 0 };
