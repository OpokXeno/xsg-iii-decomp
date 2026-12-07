#include "common.h"
typedef signed char s8;
typedef unsigned char u8;
typedef int s32;
typedef float f32;
typedef unsigned int u32;
#include "main/njPlane.h"

static u8 gSineWavePhase;
static u8 gSineWaveFastValue;
static u8 gSineWaveMidValue;
static u8 gSineWaveSlowValue;

/* Clears the phase and the fast, mid and slow sine values. */
void sineWavesReset(void) {
    gSineWavePhase = 0;
    gSineWaveFastValue = 0;
    gSineWaveMidValue = 0;
    gSineWaveSlowValue = 0;
}

f32 xglSin(f32);

/* Advances the phase by one and recomputes the fast (x16, period 32), mid (x32, period 64)
 * and slow (x64, period 128) sine values from it. */
void sineWavesAdvance(void) {
    f32 angleStep;
    s32 advancedPhase;

    advancedPhase = gSineWavePhase + 1;
    angleStep = 3.14159274f;
    gSineWavePhase = advancedPhase;
    gSineWaveFastValue = (s32) (xglSin((advancedPhase & 0x1F) * angleStep * 0.0625f) * 16.0f) + 0x10;
    gSineWaveMidValue = (s32) (xglSin((gSineWavePhase & 0x3F) * angleStep * 0.03125f) * 32.0f) + 0x20;
    gSineWaveSlowValue = (s32) (xglSin((gSineWavePhase & 0x7F) * angleStep * 0.015625f) * 64.0f) + 0x40;
}

/* Returns the fast sine value (multiplier 16, period 32 phase steps). */
u8 sineWaveFastGet(void) {
    return gSineWaveFastValue;
}

/* Returns the mid sine value (multiplier 32, period 64 phase steps). */
u8 sineWaveMidGet(void) {
    return gSineWaveMidValue;
}

/* Returns the slow sine value (multiplier 64, period 128 phase steps). */
u8 sineWaveSlowGet(void) {
    return gSineWaveSlowValue;
}

/* Sets the phase only; the sine values change at the next sineWavesAdvance. */
void sineWavesSetPhase(s8 newPhase) {
    gSineWavePhase = newPhase;
}

extern s32 xglFontGetDepthIndex(void);
extern void xglFontSetDepthIndex(s32 index);
extern void xglFontBindAtlas(void);
extern void njPlaneInit(NjPlane *plane);
extern void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
extern void njPlaneSetMode(NjPlane *plane, s32 mode);
extern void njPlaneSetLevel(NjPlane *plane, f32 level);
extern void njPlaneDrawGlyph(NjPlane *plane, s32 arg1, s32 arg2);

/* Draws a plane at (x - 10, y) in mode 2, tinted 128 and faded by sineWaveSlowGet, through
 * njPlaneDrawGlyph with 0x8B. The colour index is restored afterwards. */
void planeSineFadeDraw(s32 x, s32 y) {
    struct {
        NjPlane plane;
        u8 unmodeled_80[0x40];
    } block;
    s32 savedColorIndex;

    savedColorIndex = xglFontGetDepthIndex();
    xglFontSetDepthIndex(0xFFFFF1);
    njPlaneInit(&block.plane);
    njPlaneSetOffset(&block.plane, (f32) (x - 10), (f32) y);
    njPlaneSetMode(&block.plane, 2);
    njPlaneSetTint(&block.plane, 128.0f, 128.0f, 128.0f);
    njPlaneSetLevel(&block.plane, (f32) ((s32) (((u32) sineWaveSlowGet() >> 1) & 0xFF) + 0x20));
    xglFontBindAtlas();
    njPlaneDrawGlyph(&block.plane, 0x8B, 0);
    xglFontSetDepthIndex(savedColorIndex);
}

/* Scale record: tableIndex picks its flags in gDatabaseEntryFlags (bit 1 enables it, bits 2/4/8 pick
 * which bitNValue field and mode it uses), state 9 marks emphasis. */
typedef struct ScaleRecord {
    u8 unmodeled_00[0x4];
    s32 tableIndex;
    u8 unmodeled_08[0x34];
    s32 bit2Value;
    s32 bit4Value;
    s32 bit8Value;
    u8 unmodeled_48[0x78];
    s32 state;
} ScaleRecord;

extern u8 gDatabaseEntryFlags[];
extern s32 storyProgressOrClearGet(void);
extern s32 databaseTextGet(s32 channel);
extern s32 xglFontGetAlphaScale(void);
extern void xglFontSetAlphaScale(s32 scale);
extern void fontQueueColorState(s32 state);
extern s32 xglFontDrawStringScaled(s32 x, s32 y, s32 handle, s32 size);

/* Draws one label of a scale record: the flag bit picks the mode and colour, bit2/4/8Value equal
 * to the master flag value (or 0x200) emphasise it, and state 9 always emphasises it. */
void scaleRecordDrawLabel(s32 x, s32 y, s32 unused, ScaleRecord *rec) {
    s32 colorIndex;
    s32 alphaScale;
    s32 mode;
    s32 emphasis;
    s32 masterFlagValue;
    s32 bitValue;
    s32 handle;
    s32 scaleFlagBits;

    mode = 0;
    emphasis = 0;
    colorIndex = xglFontGetDepthIndex();
    alphaScale = xglFontGetAlphaScale();
    scaleFlagBits = gDatabaseEntryFlags[rec->tableIndex];
    if ((scaleFlagBits & 1) == 0) {
        return;
    }
    if (scaleFlagBits & 8) {
        mode = 3;
        if (rec->bit8Value == 0x200 && rec->state != 9) {
            mode = 4;
        }
        masterFlagValue = storyProgressOrClearGet();
        bitValue = rec->bit8Value;
        if (bitValue == masterFlagValue || bitValue == 0x200) {
            emphasis = 1;
        }
    } else if (scaleFlagBits & 4) {
        mode = 2;
        if (rec->bit4Value == 0x200 && rec->state != 9) {
            mode = 4;
        }
        masterFlagValue = storyProgressOrClearGet();
        bitValue = rec->bit4Value;
        if (bitValue == masterFlagValue || bitValue == 0x200) {
            emphasis = 1;
        }
    } else if (scaleFlagBits & 2) {
        mode = 1;
        if (rec->bit2Value == 0x200 && rec->state != 9) {
            mode = 4;
        }
        masterFlagValue = storyProgressOrClearGet();
        bitValue = rec->bit2Value;
        if (bitValue == masterFlagValue || bitValue == 0x200) {
            emphasis = 1;
        }
    }
    if (rec->state == 9) {
        emphasis = 1;
    }

    xglFontSetDepthIndex(0xFFFFF1);
    xglFontBindAtlas();
    switch (mode) {
    case 1:
        xglFontSetAlphaScale((((u32) sineWaveSlowGet() >> 1) + 0x20) & 0xFF);
        fontQueueColorState(0x5A1E6A69);
        handle = databaseTextGet(0x23);
        xglFontDrawStringScaled(((x << 4) + 0x6EB8) & 0xFFF8, ((y << 4) + 0x7238) & 0xFFF8, handle, 0xE);
        break;
    case 2:
    case 3:
        xglFontSetAlphaScale((0x30 - ((u32) sineWaveSlowGet() >> 2)) & 0xFF);
        fontQueueColorState(0x5AFFFF00);
        handle = databaseTextGet(0x24);
        xglFontDrawStringScaled(((x << 4) + 0x6EB8) & 0xFFF8, ((y << 4) + 0x7238) & 0xFFF8, handle, 0xE);
        break;
    case 4:
        if (emphasis != 0) {
            xglFontSetAlphaScale((((u32) sineWaveSlowGet() >> 1) + 0x20) & 0xFF);
        } else {
            xglFontSetAlphaScale((((u32) sineWaveSlowGet() >> 2) + 0x10) & 0xFF);
        }
        fontQueueColorState(0x5A003680);
        handle = databaseTextGet(0x34);
        xglFontDrawStringScaled(((x << 4) + 0x6EB8) & 0xFFF8, ((y << 4) + 0x7238) & 0xFFF8, handle, 0xE);
        break;
    }
    xglFontSetDepthIndex(colorIndex);
    xglFontSetAlphaScale(alphaScale);
}
