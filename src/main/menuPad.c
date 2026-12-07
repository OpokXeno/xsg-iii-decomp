#include "common.h"
typedef int s32;
typedef unsigned char u8;
typedef signed char s8;
typedef short s16;
typedef unsigned short u16;
#include "main/xgl_pad.h"
#include "main/sceneStateBlock.h"

/* Slides planeGroup->y toward labelY by scale, from whichever side it starts; on arrival it snaps to labelY and
 * stops (scale 0). Returns 1 once it has arrived. */
s32 planeGroupSlideToLabelY(PlaneGroup *planeGroup) {
    s32 arrived = 0;

    if (0.0f < planeGroup->scale) {
        f32 labelY = planeGroup->labelY;

        if (planeGroup->y < labelY) {
            planeGroup->y += planeGroup->scale;
        } else {
            planeGroup->y = labelY;
            planeGroup->scale = 0.0f;
            arrived = 1;
        }
    } else {
        f32 labelY = planeGroup->labelY;

        if (labelY < planeGroup->y) {
            planeGroup->y += planeGroup->scale;
        } else {
            planeGroup->y = labelY;
            planeGroup->scale = 0.0f;
            arrived = 1;
        }
    }
    return arrived;
}

void *memset(void *dest, int value, unsigned int count);
extern void xglCdFileRequestClear(s32 *request);
extern s32 xglCdReadRecordPrepare(s32 *request);
extern void xglCdWaitQueueDrain(s32 a, s32 b, s32 c);
extern s32 memPoolAlloc(s32 size);
extern void memPoolFree(s32 block);
extern void xglJpegDecode(s32 *request);

/* Reads CD record cdRecordId into a 0x6E72-byte pool jpegBuffer and JPEG-decodes it into decodeDestination. Returns the read
 * result, or 0 when the pool allocation, the decodeDestination or the record read fails. */
s32 xglJpegLoadRecord(s32 decodeDestination, s32 cdRecordId) {
    s32 jpegRequestWords[40];
    s32 jpegBuffer;
    s32 cdPrepareResult;

    jpegBuffer = memPoolAlloc(0x6E72);
    if (jpegBuffer == 0) {
        memPoolFree(0);
        return 0;
    }
    if (decodeDestination == 0) {
        memPoolFree(jpegBuffer);
        return 0;
    }
    xglCdFileRequestClear(&jpegRequestWords[8]);
    jpegRequestWords[9] = cdRecordId;
    jpegRequestWords[10] = jpegBuffer;
    jpegRequestWords[11] = 0;
    jpegRequestWords[8] = 0;
    cdPrepareResult = xglCdReadRecordPrepare(&jpegRequestWords[8]);
    xglCdWaitQueueDrain(0, 0, 0);
    if (cdPrepareResult == 0) {
        memPoolFree(jpegBuffer);
        return 0;
    }
    memset(jpegRequestWords, 0, 0x20);
    jpegRequestWords[0] = jpegBuffer;
    jpegRequestWords[1] = decodeDestination;
    xglJpegDecode(jpegRequestWords);
    return cdPrepareResult;
}

/* Menu pad snapshot at gMenuPad (pad 0, masked once per frame); the word at +0x04 is the repeated-buttons word. */
typedef struct MenuPad {
    u16 directionHeld;             /* +0x00 */
    u16 directionPressed;          /* +0x02 */
    u16 repeated;                /* +0x04 */
    u16 previousDirectionPressed;  /* +0x06 */
    u16 groupPressed;              /* +0x08 */
    u16 groupRepeated;             /* +0x0A */
    s8 rightStickX;                /* +0x0C */
    s8 rightStickY;                /* +0x0D */
    s8 leftStickX;                 /* +0x0E */
    s8 leftStickY;                 /* +0x0F */
} MenuPad;

extern MenuPad gMenuPad[];

/* Returns the address of gMenuPad[0], the menu pad snapshot of pad 0. */
MenuPad *menuPadGet(void) {
    return gMenuPad;
}

/* Pad input mask applied to the five button words; -1 (reset) lets every bit through. */
static s16 sMenuPadMask;

/* Clears the menu pad snapshot gMenuPad[0] (sticks, held, pressed and repeated words) and sets sMenuPadMask (the pad mask) to -1
 * so every button bit passes. */
void menuPadReset(void)
{
  sMenuPadMask = -1;
  gMenuPad[0].leftStickY = 0;
  gMenuPad[0].leftStickX = 0;
  gMenuPad[0].rightStickY = 0;
  gMenuPad[0].rightStickX = 0;
  gMenuPad[0].previousDirectionPressed = 0;
  gMenuPad[0].repeated = 0;
  gMenuPad[0].directionPressed = 0;
  gMenuPad[0].directionHeld = 0;
}

extern PadRecord PadData[];

/* Copies pad 0 into the menu pad snapshot: the five button words masked by sMenuPadMask, the previous frame's pressed
 * word kept in previousDirectionPressed, and the stick values. */
void menuPadUpdate(void) {
    u16 padMask = sMenuPadMask;
    u8 rightStickX = PadData[0].rightX;
    u16 heldBits = PadData[0].directionHeld & padMask;
    u16 pressedBits = PadData[0].directionPressed & padMask;
    u16 repeatedBits = PadData[0].directionRepeated & padMask;
    u16 groupPressedBits = PadData[0].groupPressed & padMask;
    u16 groupRepeatedBits = PadData[0].groupRepeated & padMask;
    u16 previousPressedBits = gMenuPad[0].directionPressed;
    u8 leftStickX = PadData[0].leftX;
    u8 rightStickY = PadData[0].rightY;
    u8 leftStickY = PadData[0].leftY;

    gMenuPad[0].leftStickY = leftStickY;
    gMenuPad[0].directionHeld = heldBits;
    gMenuPad[0].directionPressed = pressedBits;
    gMenuPad[0].repeated = repeatedBits;
    gMenuPad[0].groupPressed = groupPressedBits;
    gMenuPad[0].groupRepeated = groupRepeatedBits;
    gMenuPad[0].rightStickX = rightStickX;
    gMenuPad[0].rightStickY = rightStickY;
    gMenuPad[0].leftStickX = leftStickX;
    gMenuPad[0].previousDirectionPressed = previousPressedBits;
}

/* 1 when any bit of mask is in the held direction word (+0x00) of gMenuPad[0]. */
s32 menuPadHeldTest(s32 mask) {
    return (gMenuPad[0].directionHeld & mask) != 0;
}

/* 1 when any bit of mask is in the pressed direction word (+0x02) of gMenuPad[0]. */
s32 menuPadPressedTest(s32 mask) {
    return (gMenuPad[0].directionPressed & mask) != 0;
}

/* 1 when any bit of mask is in the repeated word (+0x04) of gMenuPad[0] (pressed or auto-repeating buttons). */
s32 menuPadRepeatedTest(s32 mask) {
    return (gMenuPad[0].repeated & mask) != 0;
}

/* Returns 1 when none of the buttons 0xF00F (direction keys and shoulder buttons) are held and a button of mask is pressed. */
s32 padCirclePressedAlone(s32 mask) {
    if ((PadData[0].directionHeld & 0xF00F) == 0) {
        if ((PadData[0].directionPressed & mask) != 0) {
            return 1;
        }
    }
    return 0;
}

MenuPad gMenuPad[3];
