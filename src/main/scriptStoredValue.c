#include "common.h"
#include "main/soundCommand.h"

typedef int s32;

s32 xglCdSetReadDelay(s32);
s32 vmArgGetOrDefault(s32, s32, s32);

/* Script native runtime.waitRead: raises the disc reader's maximum byte limit to argument 1 (default 0x1E). */
s32 sbNativeCdUpdateMaxByte(s32 vm) {
    s32 cdByteCeiling;

    cdByteCeiling = vmArgGetOrDefault(vm, 1, 0x1E);
    xglCdSetReadDelay(cdByteCeiling);
    return 1;
}

extern s32 gScriptBgmNumber[];
s32 vmArgGet(s32 vm, s32 index);

/* Script native sound.setBGM: stores argument 1 (the music number) in gScriptBgmNumber and starts nothing. */
s32 scriptBgmSet(s32 vm) {
    s32 storedArg;

    storedArg = vmArgGet(vm, 1);
    gScriptBgmNumber[0] = storedArg;
    return 1;
}

s32 VM_PLUGIN_CNT_GET(s32 vm);
s32 vmArgTagIsZero(s32 vm, s32 index);
void sbSlotJumpRequest(s32 vm, s32 key);
/* Script native sound.changeBGM: needs at most 3 arguments (else requests a slot jump); stores arg 1 (the music number) in
   gScriptBgmNumber and starts it with musicQueuePlay (argument 3 the volume, default 0x7F; argument 2 used twice, default 2). */
s32 scriptBgmChange(s32 vm) {
    s32 storedArg;
    s32 secondVmArg;
    s32 thirdVmArg;

    if (VM_PLUGIN_CNT_GET(vm) >= 4) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    storedArg = vmArgGet(vm, 1);
    if (vmArgTagIsZero(vm, 2) == 0) {
        secondVmArg = vmArgGet(vm, 2);
    } else {
        secondVmArg = 2;
    }
    if (vmArgTagIsZero(vm, 3) == 0) {
        thirdVmArg = vmArgGet(vm, 3);
    } else {
        thirdVmArg = 0x7F;
    }
    gScriptBgmNumber[0] = storedArg;
    musicQueuePlay(storedArg, thirdVmArg, secondVmArg, secondVmArg);
    return 1;
}

s32 gScriptBgmNumber[5] = { 0 };
