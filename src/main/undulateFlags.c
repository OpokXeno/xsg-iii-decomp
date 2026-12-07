#include "common.h"

typedef unsigned char u8;

typedef int s32;

typedef unsigned int u32;

extern unsigned char gKeepOffFlags[];

/* Sets all 32 keep-off flags (gKeepOffFlags) to 1, walking backwards from the last flag byte. */
void keepOffSetAll(void)
{
    s32 i;
    u8 *flagCursor;

    if (gKeepOffFlags)
    {
        flagCursor = &gKeepOffFlags[0x1F];
    }
    else
    {
        flagCursor = &gKeepOffFlags[0x1F];
    }
    for (i = 0; i < 32; i++)
    {
        *flagCursor = 1;
        flagCursor -= 1;
    }
}

/* Native keepoff: stores flagLevel in keep-off flag flagNumber; numbers of 32 or more are ignored. */
void keepOffSet(u32 flagNumber, s32 flagLevel) {
    if (flagNumber < 0x20U) {
        gKeepOffFlags[flagNumber] = flagLevel;
    }
}

extern s32 gCameraAreaMask;

/* Switches on every bit of the camera area mask gCameraAreaMask. */
void cameraAreaMaskSetAll(void) {
    gCameraAreaMask = -1;
}

/* Native camxid: sets or clears bit `index` of the 32-bit camera area mask gCameraAreaMask, read by undulateMaskTestBit.
 * kept: the one-member struct view gives the store its own alias set; the plain global does not. */
/* kept: the plain global gCameraAreaMask (no view) is NOTSTRICT; the one-word view decides the emitted order. */
typedef struct {
    s32 bits;
} MaskWord;

void cameraAreaMaskSetBit(u32 bitIndex, s32 bitValue) {
    if (bitIndex < 0x20U) {
        if (bitValue != 0) {
            ((MaskWord *) &gCameraAreaMask)->bits |= 1 << bitIndex;
        } else {
            ((MaskWord *) &gCameraAreaMask)->bits &= ~(1 << bitIndex);
        }
    }
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
unsigned char gKeepOffFlags[32];
