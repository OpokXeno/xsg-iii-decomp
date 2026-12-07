#include "common.h"
#include "main/undulateFlags.h"
#include "main/find_native_method.h"

typedef int s32;


/* Native with an empty body: the script call has no effect. */
void sbNativeIgnoredCall(void) {
}

s32 VM_PLUGIN_CNT_GET();
s32 vmArgGet(s32 vm, s32 argIndex);
s32 sbSlotJumpRequest(s32 vm, s32 jumpCode);
void elevatorSetActive(s32 elevatorIndex, s32 bitIsSet);
s32 elevatorFindById();

/* Native "elvActive": sets bit 0 (active) of the flags of the elevator of argument 1 to argument 2; needs exactly 2 arguments. Returns 1, or 0 after a jump request for a bad argument count or elevatorIndex. */
s32 elevatorActiveSetNative(s32 vm) {
    s32 elevatorIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    elevatorIndex = elevatorFindById(vmArgGet(vm, 1));
    if (elevatorIndex == -1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    elevatorSetActive(elevatorIndex, vmArgGet(vm, 2));
    return 1;
}

void elevatorSetExitOpen(s32 elevatorIndex, s32 bitIsSet);

/* Native "elvNoOut": sets bit 1 (no exit) of the flags of the elevator of argument 1 to argument 2; needs exactly 2 arguments. Returns 1, or 0 after a jump request for a bad argument count or elevatorIndex. */
s32 elevatorNoExitSetNative(s32 vm) {
    s32 elevatorIndex;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    elevatorIndex = elevatorFindById(vmArgGet(vm, 1));
    if (elevatorIndex == -1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    elevatorSetExitOpen(elevatorIndex, vmArgGet(vm, 2));
    return 1;
}

s32 elevatorStartMove();
s32 vmArgTagGet();

/* Argument block of elevatorMoveStartNative, passed to elevatorStartMove as a whole. */
struct VmArgRecord {
    /* 0x00 */ s32 hasVmArgSecond;
    /* 0x04 */ s32 vmArgSecond;
    /* 0x08 */ s32 hasVmArgThird;
    /* 0x0C */ s32 vmArgThird;
    /* 0x10 */ s32 hasVmArgFourth;
    /* 0x14 */ s32 vmArgFourth;
    /* 0x18 */ s32 vmArgFifth;
    /* 0x1C */ s32 slotId;
};

/* Native "elvMove": starts a move of the elevator (argument 1 is its id) to x, y, z (arguments 2-4, hundredths,
   each optional: an omitted one keeps the present coordinate, present only when its tag (vmArgTagGet) is set) in
   argument 5 frames. Needs exactly 5 arguments. */
s32 elevatorMoveStartNative(s32 vm) {
    struct VmArgRecord startCallArgs;
    s32 slotId;
    s32 slotNumber;

    /* kept: the comma form orders the elevatorIndex lookup inside the guard; the split form is NOTSTRICT. */
    if ((VM_PLUGIN_CNT_GET(vm) != 5) || (slotId = vmArgGet(vm, 1), slotNumber = elevatorFindById(slotId), (slotNumber == -1))) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    if (vmArgTagGet(vm, 2) != 0) {
        startCallArgs.hasVmArgSecond = 1;
        startCallArgs.vmArgSecond = vmArgGet(vm, 2);
    } else {
        startCallArgs.hasVmArgSecond = 0;
        startCallArgs.vmArgSecond = 0;
    }
    if (vmArgTagGet(vm, 3) != 0) {
        startCallArgs.hasVmArgThird = 1;
        startCallArgs.vmArgThird = vmArgGet(vm, 3);
    } else {
        startCallArgs.hasVmArgThird = 0;
        startCallArgs.vmArgThird = 0;
    }
    if (vmArgTagGet(vm, 4) != 0) {
        startCallArgs.hasVmArgFourth = 1;
        startCallArgs.vmArgFourth = vmArgGet(vm, 4);
    } else {
        startCallArgs.hasVmArgFourth = 0;
        startCallArgs.vmArgFourth = 0;
    }
    startCallArgs.vmArgFifth = vmArgGet(vm, 5);
    startCallArgs.slotId = slotId;
    elevatorStartMove(slotNumber, &startCallArgs.hasVmArgSecond);
    return 1;
}

void elevatorSetBox(s32 elevatorIndex, s32 *boxWords);

/* Native "elvSetBox": passes arguments 2 and 3 as boxWords to elevatorSetBox for the elevator of argument 1; needs exactly 3 arguments. */
s32 elevatorBoxSetNative(s32 vm) {
    s32 elevatorIndex;
    s32 boxWords[2];

    if (VM_PLUGIN_CNT_GET(vm) != 3) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    elevatorIndex = elevatorFindById(vmArgGet(vm, 1));
    if (elevatorIndex == -1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    boxWords[0] = vmArgGet(vm, 2);
    boxWords[1] = vmArgGet(vm, 3);
    elevatorSetBox(elevatorIndex, boxWords);
    return 1;
}

void slopeSetSpeedMode(s32 vectorIndex, s32 *callArgs);

/* Native "slopeSet": sets undulate point (argument 1, 1-based) from three arguments through slopeSetSpeedMode; needs exactly 4 arguments. */
s32 undulateVectorSetInScaleNative(s32 vm) {
    s32 vectorIndex;
    s32 scriptVectorNumber;
    s32 callArgs[3];

    if (VM_PLUGIN_CNT_GET(vm) != 4) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptVectorNumber = vmArgGet(vm, 1);
    if ((unsigned int) (scriptVectorNumber - 1) >= 16) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    vectorIndex = scriptVectorNumber - 1;
    /* kept: this copy decides the argument register of the call below */
    scriptVectorNumber = vectorIndex;
    callArgs[0] = vmArgGet(vm, 2);
    callArgs[1] = vmArgGet(vm, 3);
    callArgs[2] = vmArgGet(vm, 4);
    slopeSetSpeedMode(scriptVectorNumber, callArgs);
    return 1;
}

void slopeSetConstantMode(s32 vectorIndex, s32 *callArgs);

/* Native "slopeSpeed": sets undulate point (argument 1, 1-based) from three arguments through slopeSetConstantMode; needs exactly 4 arguments. */
s32 undulateVectorSetPointScaleNative(s32 vm) {
    s32 vectorIndex;
    s32 scriptVectorNumber;
    s32 callArgs[3];

    if (VM_PLUGIN_CNT_GET(vm) != 4) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptVectorNumber = vmArgGet(vm, 1);
    if ((unsigned int) (scriptVectorNumber - 1) >= 16) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    vectorIndex = scriptVectorNumber - 1;
    /* kept: this copy decides the argument register of the call below */
    scriptVectorNumber = vectorIndex;
    callArgs[0] = vmArgGet(vm, 2);
    callArgs[1] = vmArgGet(vm, 3);
    callArgs[2] = vmArgGet(vm, 4);
    slopeSetConstantMode(scriptVectorNumber, callArgs);
    return 1;
}

void slopeSetStreamActors(s32 vectorIndex, s32 enabled);

/* Native "slopeoff": enables or disables undulate point (argument 1, 1-based) with argument 2; needs exactly 2 arguments. */
s32 undulateVectorEnableNative(s32 vm) {
    s32 vectorIndex;
    s32 scriptVectorNumber;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptVectorNumber = vmArgGet(vm, 1);
    if ((unsigned int) (scriptVectorNumber - 1) >= 16) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    vectorIndex = scriptVectorNumber - 1;
    /* kept: this copy decides the argument register of the call below */
    scriptVectorNumber = vectorIndex;
    slopeSetStreamActors(scriptVectorNumber, vmArgGet(vm, 2));
    return 1;
}

void keepOffSet(s32 flagNumber, s32 flagBits);

/* Native "keepoff": sets undulate flag (argument 1, 1-based, up to 32) to the low byte of argument 2; needs exactly 2 arguments. */
s32 undulateFlagSetNative(s32 vm) {
    s32 flagNumber;
    s32 flagBits;
    s32 scriptFlagNumber;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptFlagNumber = vmArgGet(vm, 1);
    flagBits = (unsigned char) vmArgGet(vm, 2);
    flagNumber = scriptFlagNumber - 1;
    if ((unsigned int) flagNumber >= 32) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    keepOffSet(flagNumber, flagBits);
    return 1;
}

/* Native "camxid": sets or clears bit argument 1 - 1 of the 32-bit flag mask (cameraAreaMaskSetBit) according to the low byte of
   argument 2; needs exactly 2 arguments. */
s32 undulateMaskBitSetNative(s32 vm) {
    s32 flagNumber;
    s32 flagBits;
    s32 scriptFlagNumber;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    scriptFlagNumber = vmArgGet(vm, 1);
    flagBits = (unsigned char) vmArgGet(vm, 2);
    flagNumber = scriptFlagNumber - 1;
    if ((unsigned int) flagNumber >= 32) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    cameraAreaMaskSetBit(flagNumber, flagBits);
    return 1;
}

s32 mapSoundAreaSelect(s32);

/* Native "seid": binds the static collision object to the record of group 0x700 with the keep id of argument 1
   (mapSoundAreaSelect); needs exactly 1 argument. */
s32 staticCollisionBindNative(s32 vm) {
    s32 mapGroupId;

    if (VM_PLUGIN_CNT_GET() != 1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    mapGroupId = vmArgGet(vm, 1);
    mapSoundAreaSelect(mapGroupId);
    return 1;
}


typedef char *va_list;

#define va_start(args, last) ((args) = (va_list)__builtin_next_arg(last) - (8 - __builtin_args_info(2)) * 8)

typedef unsigned char u8;

extern SbNativeMethod idNativeTable[];
extern char gIdModuleName[];
s32 sbNativeOwnerAdd(const char *name, void *methods);

/* Registers the id module native table idNativeTable (elevators and undulate data of the collision mesh) under the module name
   gIdModuleName with sbNativeOwnerAdd. */
void sbRegisterIdNatives(void) {
    sbNativeOwnerAdd(gIdModuleName, idNativeTable);
}

s32 storyProgressGet(void);

/* Story progress tier (not part of the id module): from the story progress number 0 below 116, 1 from 116, 2 from 347 up
   to 375, 3 from 376. */
s32 storyProgressTierGet(void) {
    s32 storyProgress = storyProgressGet();
    s32 progressTier = 0;

    if (storyProgress >= 116) {
        progressTier = 1;
        if (storyProgress >= 347) {
            progressTier = storyProgress < 376 ? 2 : 3;
        }
    }
    return progressTier;
}

void battleBenchMainLoop(void);
s32 printf(const char *format, ...);

/* Debug helper (not part of the id module): prints the "KomatsuTest" banner, then runs the test hook battleBenchMainLoop. */
void debugPrintTestBanner(void) {
    printf("KomatsuTest\n");
    battleBenchMainLoop();
}

extern char gDebugNewline[];
s32 vsprintf(char *str, const char *format, va_list args);

/* Debug helper (not part of the id module): formats a message with vsprintf into a 256-byte buffer, prints it, then prints
   the newline gDebugNewline. */
void debugPrintf(const char *format, ...) {
    va_list formatArgs;
    u8 messageBuffer[0x100];
    va_start(formatArgs, format);

    vsprintf(messageBuffer, format, formatArgs);
    printf(messageBuffer);
    printf(gDebugNewline);
}

s32 elevatorActiveSetNative();
s32 elevatorNoExitSetNative();
s32 elevatorMoveStartNative(s32 vm);
s32 elevatorBoxSetNative();
s32 undulateVectorSetInScaleNative();
s32 undulateVectorSetPointScaleNative();
s32 undulateVectorEnableNative();
s32 undulateFlagSetNative();
s32 undulateMaskBitSetNative();
s32 staticCollisionBindNative(s32 vm);
extern char gNameElvActiveText[];
extern char gNameElvNoOutText[];
extern char gNameElvMoveText[];
extern char gNameElvSetBoxText[];
extern char gNameSlopeSetText[];
extern char gNameSlopeSpeedText[];
extern char gNameSlopeoffText[];
extern char gNameKeepoffText[];
extern char gNameCamxidText[];
extern char gNameSeidText[];

SbNativeMethod idNativeTable[11] = {
    { gNameElvActiveText, elevatorActiveSetNative, 0 },
    { gNameElvNoOutText, elevatorNoExitSetNative, 0 },
    { gNameElvMoveText, elevatorMoveStartNative, 0 },
    { gNameElvSetBoxText, elevatorBoxSetNative, 0 },
    { gNameSlopeSetText, undulateVectorSetInScaleNative, 0 },
    { gNameSlopeSpeedText, undulateVectorSetPointScaleNative, 0 },
    { gNameSlopeoffText, undulateVectorEnableNative, 0 },
    { gNameKeepoffText, undulateFlagSetNative, 0 },
    { gNameCamxidText, undulateMaskBitSetNative, 0 },
    { gNameSeidText, staticCollisionBindNative, 0 },
    { 0, 0, 0 },
};

char gDebugNewline[4] = "\n";
