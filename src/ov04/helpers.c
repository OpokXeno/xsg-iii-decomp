/*
 * OV04 original TU 11: 0x00a9a8d8..0x00a9a9d0 (4 functions)
 */
#include "common.h"
#include "ov04/minigame_main.h"
#include "ov04/helpers.h"

extern s32 gScratchpadSendValue;
s32 filterGlobalFadeAwayStart(s32 *);

/* Screen fade from black: stores the 16-bit value (the fade length in frames) in gScratchpadSendValue and sends it
   with scratchpad command 23, mode 0. Callers: screenCountdownTick (value 20) and the round set-up of minigameMainLoop (value 60). */
void screenFadeFromBlack(s16 scratchpadValue) {
    gScratchpadSendValue = scratchpadValue;
    filterGlobalFadeAwayStart(&gScratchpadSendValue);
}

s32 filterGlobalFadeInStart(s32 *);

/* Screen fade to black: stores the 16-bit value (the fade length in frames) in gScratchpadSendValue and sends it with
   scratchpad command 23, mode 1. Caller: screenExitUpdate (value 22). */
void screenFadeToBlack(s16 scratchpadValue) {
    gScratchpadSendValue = scratchpadValue;
    filterGlobalFadeInStart(&gScratchpadSendValue);
}

/* Scales the red, green and blue bytes of a packed colour (red in the low byte) by scale; the top byte is kept. */
unsigned int colorScaleChannels(unsigned int color, float scale)
{
    s16 red;
    s16 green;
    s16 blue;

    green = (s32) ((color & 0xFF00) >> 8) * scale;
    red = (s32) (color & 0xFF) * scale;
    blue = (s32) ((color >> 16) & 0xFF) * scale;
    return ((blue << 16) + (green << 8) + red) | (color & 0xFF000000);
}

/* The font resource: gLoadedResources[1], the second file the loading screen reads. */
void *fontResourceGet(void) {
    return gLoadedResources[1];
}
