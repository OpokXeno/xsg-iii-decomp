/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_PADSTATUS_H
#define INCLUDE_MAIN_PADSTATUS_H

#include "shared.h"

typedef void (*CompletionCallback)(void);

/* Menu pad status at gPadStatusMasks (not a header): the pad masks of the frame (+0x00 held, +0x02 pressed, +0x04 repeated,
 * +0x06 pressed in the previous frame) and the two group words at +0x08 and +0x0A. */
typedef struct MenuPadStatus {
    unsigned short held;
    unsigned short pressed;
    unsigned short repeated;
    unsigned short previousPressed;
    unsigned short stickPressed;
    unsigned short stickRepeated;
} MenuPadStatus;

/* A 16-bit level that steps toward a target level. */
typedef struct SteppedValue {
    s16 level;
    s16 targetLevel;
} SteppedValue;

/* The scratchpad text buffer numbers and formatted texts are written to. */
extern char *gFontNumberBuffer;

/* The menu pulse bytes: fast and middle sine waves of the menu pulse counter. */
u8 menuPulseFastGet(void);
u8 menuPulseMidGet(void);

/* Returns the menu pad status of the frame. */
MenuPadStatus *menuPadStatusGet(void);

/* Appends a function to the 2D draw list of the menu screens (null-terminated); a null argument clears the list. */
void menuDrawListAdd(CompletionCallback completionCallback);

/* Sets the level and the target level of stepped. */
void setSteppedValue(SteppedValue *stepped, s16 currentLevel, s16 targetLevel);
/* Sets the target level of stepped. */
void setSteppedTarget(SteppedValue *stepped, s16 targetLevel);
/* Moves the level one step toward the target level per frame and stops on it. */
void stepValueTowardTarget(SteppedValue *stepped);

/* Resets the menu draw list, the menu pad status and the menu pulse counter. */
void menuDrawListInit(void);
/* Clears / sets bits of the low and high status masks the pad status is filtered with. */
void clearStatusBits(s32 clearLowBits, s32 clearHighBits);
void setStatusBits(s32 setLowBits, s32 setHighBits);
/* 1 when only PAD_CIRCLE / only PAD_CROSS is pressed this frame and nothing was pressed the frame before. */
s32 menuPadConfirmPressed(void);
s32 menuPadCancelPressed(void);
/* 1 when L1, R1 and SELECT are held and START is pressed (the soft reset). */
s32 menuPadSoftReset(void);
/* Begins a menu transition: sends screen command 0x0A with argument and exchanges the final packet callback slots 7 and
   10; menuTransitionEnd ends it. */
void menuTransitionBegin(s32 argument);
void menuTransitionEnd(void);
/* The menu frame step: pad update and one menu pulse step. */
void menuFrameStep(void);

#endif /* INCLUDE_MAIN_PADSTATUS_H */
