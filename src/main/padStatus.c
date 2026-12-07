#include "common.h"

#include "main/xgl_pad.h"
#include "main/partyRoster.h"
#include "main/mainMenu.h"
#include "main/padStatus.h"
#include "main/optionsSceneReturn.h"


static u16 gStatusBitsLow;
static u16 gStatusBitsHigh;
static unsigned char gPadStatusMasks[16];

#define gPadStatus (*(MenuPadStatus *) gPadStatusMasks)

/* Resets the menu pad status words, sets the repeat of pad 0 and opens both status masks (all bits). */
void padStatusMasksClear(void) {
    xglPadSetRepeat(0, 0xf000, 8, 1);
    gPadStatus.held = 0;
    gPadStatus.pressed = 0;
    gPadStatus.repeated = 0;
    gStatusBitsHigh = -1;
    gPadStatus.previousPressed = 0;
    gStatusBitsLow = -1;
}

extern PadRecord PadData[];

/* Per-frame menu pad update: the previous frame's pressed bits move to previousPressed, then the direction bits of
 * PadData[0] and its group pressed and repeated words are masked into the menu pad status. */
void padStatusSampleGroups(void) {
    gPadStatus.previousPressed = gPadStatus.pressed;
    gPadStatus.held = PadData[0].directionHeld & gStatusBitsLow;
    gPadStatus.pressed = PadData[0].directionPressed & gStatusBitsLow;
    gPadStatus.repeated = PadData[0].directionRepeated & gStatusBitsLow;
    gPadStatus.stickPressed = PadData[0].groupPressed & gStatusBitsHigh;
    gPadStatus.stickRepeated = PadData[0].groupRepeated & gStatusBitsHigh;
}

/* Clears the status bits in the low and high masks (only their low 16 bits) from gStatusBitsLow and gStatusBitsHigh. */
void clearStatusBits(s32 clearLowBits, s32 clearHighBits)
{
    s32 lowKeepMask;
    s32 highKeepMask;

    lowKeepMask = ~(clearLowBits & 0xFFFF);
    highKeepMask = ~(clearHighBits & 0xFFFF);
    gStatusBitsLow &= lowKeepMask;
    gStatusBitsHigh &= highKeepMask;
}

/* ORs the low and high status bits into gStatusBitsLow and gStatusBitsHigh. */
void setStatusBits(s32 setLowBits, s32 setHighBits) {
    gStatusBitsLow |= setLowBits;
    gStatusBitsHigh |= setHighBits;
}

/* ORs the low bits into the direction words and the high bits into the group words. */
void padStatusSetBits(u16 lowBits, u16 highBits) {
    gPadStatus.held = lowBits | gPadStatus.held;
    gPadStatus.pressed = lowBits | gPadStatus.pressed;
    gPadStatus.repeated = lowBits | gPadStatus.repeated;
    gPadStatus.stickPressed = highBits | gPadStatus.stickPressed;
    gPadStatus.stickRepeated = highBits | gPadStatus.stickRepeated;
}

/* A clean CIRCLE press (menu confirm): 1 when the pressed bits are exactly PAD_CIRCLE (0x20) and no bit was pressed in the previous frame. */
s32 menuPadConfirmPressed(void)
{
    s32 isModeMatch;
    isModeMatch = 0;
    if (gPadStatus.pressed == PAD_CIRCLE)
    {
        isModeMatch = gPadStatus.previousPressed == 0;
    }
    return isModeMatch;
}

/* A clean CROSS press (menu cancel): 1 when the pressed bits are exactly PAD_CROSS (0x40) and no bit was pressed in the previous frame. */
s32 menuPadCancelPressed(void)
{
    s32 isModeMatch;
    isModeMatch = 0;
    if (gPadStatus.pressed == PAD_CROSS)
    {
        isModeMatch = gPadStatus.previousPressed == 0;
    }
    return isModeMatch;
}

/* Returns 1 when the soft-reset buttons (PAD_SOFT_RESET_HELD) are all held and START is pressed this frame. */
s32 menuPadSoftReset(void)
{
    s32 isSoftResetStartPressed;

    isSoftResetStartPressed = 0;
    if ((gPadStatus.held & PAD_SOFT_RESET_HELD) == PAD_SOFT_RESET_HELD)
    {
        isSoftResetStartPressed = (gPadStatus.pressed & PAD_START) != isSoftResetStartPressed;
    }
    return isSoftResetStartPressed;
}

void setSteppedValue(SteppedValue *stepped, s16 currentLevel, s16 targetLevel) {
    stepped->level = currentLevel;
    stepped->targetLevel = targetLevel;
}

/* Sets only the target level of a SteppedValue; stepValueTowardTarget moves the level toward it. */
void setSteppedTarget(SteppedValue *stepped, s16 targetLevel) {
    stepped->targetLevel = targetLevel;
}

extern u8 gVsyncsPerFrame;

/* Moves the level one step toward targetLevel per frame; the step is gVsyncsPerFrame in 1/16 units and the level
 * stops on the target. */
void stepValueTowardTarget(SteppedValue *stepped) {
    s32 currentLevel;
    s32 targetLevel;
    s32 stepAmount;
    s32 unsignedLevel;

    currentLevel = stepped->level;
    targetLevel = stepped->targetLevel;
    stepAmount = (gVsyncsPerFrame << 0x18) >> 0x14;
    unsignedLevel = (u16) stepped->level;
    if (currentLevel < targetLevel) {
        if ((targetLevel - currentLevel) >= stepAmount) {
            stepped->level = stepAmount + unsignedLevel;
            return;
        }
        stepped->level = stepped->targetLevel;
        return;
    }
    if (targetLevel < currentLevel) {
        if ((currentLevel - targetLevel) < stepAmount) {
            stepped->level = stepped->targetLevel;
            return;
        }
        stepped->level = unsignedLevel - stepAmount;
    }
}

/* gMenuTransitionFlag is the flag that says the final packet callback slots 7 and 10 of gRenderStateBlock are exchanged. */
extern s8 gMenuTransitionFlag;
extern unsigned char gRenderStateBlock[];

/* The two final packet callback slots (words at +0x38 and +0x44 of gRenderStateBlock) that the swap flag exchanges. */
typedef struct SwapWordBlock {
    unsigned char unk_00[0x38];
    s32 swapWordA;
    unsigned char unk_3C[0x44 - 0x3C];
    s32 swapWordB;
} SwapWordBlock;

#define gSwapWordBlock (*(SwapWordBlock *) gRenderStateBlock)

typedef struct ScratchpadPacket {
    unsigned char packet[8];
} ScratchpadPacket;

extern const unsigned char gSwapCommandTemplate[];
void filterCrossFadeStart();

/* kept: the one-byte struct store keeps the flag in its own alias set (a plain store of 1 schedules differently). */
typedef struct SwapFlag {
    s8 isSwapped;
} SwapFlag;

/* Begins a menu transition: sends screen command 0x0A with the argument, then exchanges the two callback slots and sets
 * the flag. Does nothing while the flag is already set. */
void menuTransitionBegin(s32 argument) {
    ScratchpadPacket command = *(ScratchpadPacket *) gSwapCommandTemplate;
    SwapWordBlock *swapBlock;
    SwapFlag swapped;
    s32 savedWordA;

    if (!gMenuTransitionFlag) {
        *(s32 *) command.packet = argument;
        filterCrossFadeStart(&command);
        swapBlock = &gSwapWordBlock;
        swapped.isSwapped = 1;
        *(SwapFlag *) &gMenuTransitionFlag = swapped;
        savedWordA = swapBlock->swapWordA;
        swapBlock->swapWordA = swapBlock->swapWordB;
        swapBlock->swapWordB = savedWordA;
    }
}

/* Ends the menu transition: if the flag is set, clears it and exchanges the two callback slots back. */
void menuTransitionEnd(void) {
    s32 savedWordA;
    s32 savedWordB;

    if (gMenuTransitionFlag != 0) {
        gMenuTransitionFlag = 0;
        savedWordA = gSwapWordBlock.swapWordA;
        savedWordB = gSwapWordBlock.swapWordB;
        gSwapWordBlock.swapWordB = savedWordA;
        gSwapWordBlock.swapWordA = savedWordB;
    }
}

extern s32 gFontEscapeBuffer;
void systemMessageTableDisable();

/* Points gFontEscapeBuffer and gFontNumberBuffer at the scratchpad (0x70000000 and 0x70000100), then resets the
 * buffer cursor, the scene, the new-game state and the memory-card options. Called from control_entry.c. */
void systemStateInit(void) {
    gFontEscapeBuffer = 0x70000000;
    gFontNumberBuffer = (char *) 0x70000100;
    systemMessageTableDisable();
    sceneReset();
    newGameStateReset();
    xglMcOptionsReset();
}

extern void (*gGameLoopCallbacks[])(void);

void completionFlagsReset(void);
void menuDrawListRun(void);
extern u32 gMenuPulseCounter;

/* Resets the 2D draw list of the menu screens, the menu pad status and the menu pulse counter, and installs
 * menuDrawListRun (which runs the draw list) as a render callback (slot 10 of gRenderStateBlock). */
void menuDrawListInit(void) {
    completionFlagsReset();
    padStatusMasksClear();
    gMenuPulseCounter = 0;
    gGameLoopCallbacks[0] = menuDrawListRun;
}

float xglSin(float);
extern u8 gMenuPulseFast;
extern u8 gMenuPulseMid;
extern u8 gMenuPulseSlow;
void pxySetFieldMode(int enabled);
void xglSleep(void);
void VibrationEngine(void);

/* One menu pulse step: the 16-bit counter moves on, and the three pulse bytes follow sine waves of 64, 128 and
 * 256 steps, each mapped to 0..128. MENU_PULSE_WAVE takes the counter mask and the angle scale of its wave. */
#define MENU_PULSE_WAVE(mask, scale) \
    ((int) (xglSin((gMenuPulseCounter & (mask)) * 3.14159265f * (scale)) * 64.0f) + 64)

#define MENU_PULSE_ADVANCE() \
    gMenuPulseCounter = (gMenuPulseCounter + 1) & 0xFFFF; \
    gMenuPulseFast = MENU_PULSE_WAVE(0x3F, 0.03125f); \
    gMenuPulseMid = MENU_PULSE_WAVE(0x7F, 0.015625f); \
    gMenuPulseSlow = MENU_PULSE_WAVE(0xFF, 0.0078125f)

/* Menu frame step: starts the header scan, sleeps, runs the vibration engine, updates the menu pad, then one pulse step. */
void menuFrameStep(void) {
    pxySetFieldMode(1);
    xglSleep();
    VibrationEngine();
    padStatusSampleGroups();
    MENU_PULSE_ADVANCE();
}

/* Returns the menu pad status record gPadStatus (see include/main/padStatus.h). */
MenuPadStatus *menuPadStatusGet(void) {
    return &gPadStatus;
}

/* Sets the menu pulse counter gMenuPulseCounter; the three pulse bytes are waves of it. */
void menuPulseCounterSet(s32 newStatusBits) {
    gMenuPulseCounter = newStatusBits;
}

/* One menu pulse step without the pad update (same statements as menuFrameStep after padStatusSampleGroups). */
void menuPulseAdvance(void) {
    MENU_PULSE_ADVANCE();
}

/* Returns the menu pulse counter gMenuPulseCounter. */
s32 menuPulseCounterGet(void) {
    return gMenuPulseCounter;
}

/* Returns pulse byte 0 (gMenuPulseFast): a 0..128 wave of the menu pulse counter with a period of 64 steps. */
u8 menuPulseFastGet(void) {
    return gMenuPulseFast;
}

/* Returns pulse byte 1 (gMenuPulseMid): a 0..128 wave of the menu pulse counter with a period of 128 steps. */
u8 menuPulseMidGet(void) {
    return gMenuPulseMid;
}

/* Returns pulse byte 2 (gMenuPulseSlow): a 0..128 wave of the menu pulse counter with a period of 256 steps. */
u8 menuPulseSlowGet(void) {
    return gMenuPulseSlow;
}

typedef void (*CompletionCallback)(void);

extern CompletionCallback gMenuDrawList[];
extern int gMenuDrawListCount;

/* kept: the one-member struct view of gMenuDrawListCount decides the emitted order of the count accesses. */
typedef struct CompletionCount {
    int queuedCallbacks;
} CompletionCount;

#define CALLBACK_COUNT (((CompletionCount *) &gMenuDrawListCount)->queuedCallbacks)

/* Appends a function to the 2D draw list of the menu screens (kept null-terminated); a null argument clears the list. */
void menuDrawListAdd(CompletionCallback completionCallback) {
    if (completionCallback) {
        gMenuDrawList[CALLBACK_COUNT++] = completionCallback;
        gMenuDrawList[gMenuDrawListCount] = 0;
    } else {
        gMenuDrawListCount = 0;
        gMenuDrawList[0] = 0;
    }
}

void xglFontFlush(void);

/* Runs the draw list functions in order until the null terminator, then clears the list and calls xglFontFlush. */
void menuDrawListRun(void) {
    int completionSlot = 0;

    while (gMenuDrawList[completionSlot]) {
        gMenuDrawList[completionSlot++]();
    }
    menuDrawListAdd(0);
    xglFontFlush();
}

/* Command template of menuTransitionBegin: the 8-byte packet of screen command 0x0A. */
const unsigned char gSwapCommandTemplate[8] = { 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00 };

/* The 2D draw list of the menu screens: a fixed table of six entries, cleared at boot. */
CompletionCallback gMenuDrawList[6] = { 0 };

/* The menu pulse counter and its wave values, the callback swap flag and the font buffers. */
u32 gMenuPulseCounter = 0;
u8 gMenuPulseFast = 0;
u8 gMenuPulseMid = 0;
u8 gMenuPulseSlow = 0;
s8 gMenuTransitionFlag = 0;
s32 gFontEscapeBuffer = 0;
char *gFontNumberBuffer = 0;
int gMenuDrawListCount = 0;