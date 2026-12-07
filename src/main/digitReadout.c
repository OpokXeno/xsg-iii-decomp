#include "common.h"

typedef signed char s8;

typedef float f32;

typedef unsigned char u8;

typedef int s32;

#include "main/njPlane.h"

void njPlaneInit(NjPlane *plane);
void njPlaneSetMode(NjPlane *plane, s32 mode);
void *memset(void *, int, unsigned int);

typedef struct HitReadoutPlane {
    NjPlane plane;
    u8 unk_080[0x40];
} HitReadoutPlane;

/* The state block at gHitReadoutState (0x550 bytes): the hit readout of the E.S. battle, with a count row, a pair row
 * and a total row (the position, opacity, frame counter and visibility of each), the six digit planes of the total and the
 * layout (0 ordinary battle, 1 E.S. battle). */
typedef struct HitReadoutState {
    f32 countX; /* 0x000 */
    f32 countY; /* 0x004 */
    u8 unk_008[0x10 - 0x08];
    f32 pairX; /* 0x010 */
    f32 pairY; /* 0x014 */
    u8 unk_018[0x20 - 0x18];
    f32 totalX; /* 0x020 */
    f32 totalY; /* 0x024 */
    u8 unk_028[0x30 - 0x28];
    f32 digitPositions[6][2]; /* 0x030, position of total digit i: x at 0x30 + 8 * i, then y */
    HitReadoutPlane planes[6]; /* 0x060, 0xC0 bytes per slot */
    f32 digitOpacity[6];         /* 0x4E0 */
    s32 totalOpacity;            /* 0x4F8 */
    s32 totalFrames;            /* 0x4FC */
    s32 colourKind;            /* 0x500 */
    s32 totalVisible;            /* 0x504 */
    s32 countOpacity;            /* 0x508 */
    s32 countFrames;            /* 0x50C */
    s32 countVisible;            /* 0x510 */
    s32 pairOpacity;            /* 0x514 */
    s32 pairFrames;            /* 0x518 */
    s32 pairVisible;            /* 0x51C */
    s32 digitFrames;            /* 0x520 */
    s32 pairFirst;            /* 0x524 */
    s32 pairFirstDigits;            /* 0x528 */
    s32 pairSecond;            /* 0x52C */
    s32 count;            /* 0x530 */
    s32 digitCount;            /* 0x534 */
    s32 shown;            /* 0x538 */
    s8 digits[6];          /* 0x53C */
    s8 layout;             /* 0x542 */
    u8 unk_543[0x550 - 0x543];
} HitReadoutState;

extern HitReadoutState gHitReadoutState;
extern s32 gHitReadoutLayout[14];

/* Resets the hit readout at gHitReadoutState: stores the layout (0 ordinary battle, 1 E.S. battle), loads the row
 * positions from gHitReadoutLayout and initialises the six digit planes. */
void hitReadoutInit(s8 layout) {
    s32 planeIndex;

    gHitReadoutState.layout = layout;
    if (layout == 0) {
        gHitReadoutState.countX = gHitReadoutLayout[2];
        gHitReadoutState.countY = gHitReadoutLayout[3];
    } else {
        f32 leadValue;
        leadValue = gHitReadoutLayout[0];
        gHitReadoutState.countY = gHitReadoutLayout[1];
        gHitReadoutState.pairX = gHitReadoutLayout[2];
        gHitReadoutState.pairY = gHitReadoutLayout[3];
        gHitReadoutState.countX = leadValue;
    }
    gHitReadoutState.totalX = gHitReadoutLayout[4];
    gHitReadoutState.totalY = gHitReadoutLayout[5];
    for (planeIndex = 0; planeIndex < 6; planeIndex++) {
        njPlaneInit(&gHitReadoutState.planes[planeIndex].plane);
        njPlaneSetMode(&gHitReadoutState.planes[planeIndex].plane, 2);
        gHitReadoutState.digitPositions[planeIndex][0] = (gHitReadoutLayout[10] + planeIndex * 20);
        gHitReadoutState.digitPositions[planeIndex][1] = (gHitReadoutLayout[11] + 4);
    }
    gHitReadoutState.digitFrames = 0;
    gHitReadoutState.count = 0;
    memset(gHitReadoutState.digits, 0, 6);
    gHitReadoutState.colourKind = 0;
    gHitReadoutState.shown = 0;
    gHitReadoutState.digitCount = 0;
    gHitReadoutState.totalFrames = 0;
    gHitReadoutState.totalOpacity = 0;
    gHitReadoutState.countFrames = 0;
    gHitReadoutState.countOpacity = 0;
    gHitReadoutState.pairFrames = 0;
    gHitReadoutState.pairOpacity = 0;
    gHitReadoutState.totalVisible = 0;
    /* kept: do-while(0) block (a reset macro) holds the 510/51C stores last */
    do {
        gHitReadoutState.countVisible = 0;
        gHitReadoutState.pairVisible = 0;
    } while (0);
}

/* Shows the total row (totalVisible) and restarts its opacity and frame counter. */
void hitReadoutStart(void) {
    gHitReadoutState.totalVisible = 1;
    gHitReadoutState.totalFrames = 0;
    gHitReadoutState.totalOpacity = 0;
}

/* Stores the two numbers of the pair row and shows it (a negative number hides it), then counts the decimal digits of the
 * first number into pairFirstDigits (at most 6) to place the separator. */
void hitReadoutPairDigitsSet(s32 number, s32 secondNumber) {
    s32 digitIndex;
    s32 remaining;

    gHitReadoutState.pairFirst = number;
    gHitReadoutState.pairSecond = secondNumber;
    if (number < 0 || secondNumber < 0) {
        gHitReadoutState.pairVisible = 0;
        return;
    }
    if (gHitReadoutState.pairVisible == 0) {
        gHitReadoutState.pairOpacity = 0;
        gHitReadoutState.pairVisible = 1;
        gHitReadoutState.pairFrames = 0;
    }
    gHitReadoutState.pairFirstDigits = 0;
    remaining = gHitReadoutState.pairFirst;
    for (digitIndex = 0; digitIndex < 6; digitIndex++) {
        remaining /= 10;
        gHitReadoutState.pairFirstDigits++;
        if (remaining == 0) {
            break;
        }
    }
}

/* Writes the six decimal digits of the total into the digit slots, drops the leading zeros (a total of 0 keeps one digit),
 * stores the count shown in the count row and the colour kind of the total, and updates the visibility flags: the count
 * row is shown only when the count is 2 or more and layout is not 0. */
void hitReadoutTotalDigitsSet(s32 number, s32 countValue, s8 layoutFlag, s32 colourKindValue) {
    s32 remaining;
    s32 digitIndex;
    s32 radix;

    gHitReadoutState.shown = 1;
    gHitReadoutState.count = countValue;
    gHitReadoutState.digitFrames = 0;
    gHitReadoutState.digitCount = 0;
    remaining = number;
    radix = 10;
    for (digitIndex = 5; digitIndex >= 0; digitIndex--) {
        gHitReadoutState.digits[digitIndex] = remaining % radix;
        remaining = remaining / radix;
    }
    for (digitIndex = 0; digitIndex < 6; digitIndex++) {
        if (gHitReadoutState.digits[digitIndex] > 0) {
            gHitReadoutState.digitCount = digitIndex;
            break;
        }
    }
    if (number == 0) {
        gHitReadoutState.digitCount = 5;
    } else {
        for (digitIndex = 0; digitIndex < 6 - gHitReadoutState.digitCount; digitIndex++) {
            gHitReadoutState.digits[digitIndex] =
                gHitReadoutState
                    .digits[gHitReadoutState.digitCount + digitIndex];
        }
    }
    gHitReadoutState.digitCount = 6 - gHitReadoutState.digitCount;
    if (gHitReadoutState.totalVisible == 0 && layoutFlag == 0) {
        gHitReadoutState.totalOpacity = 0;
        gHitReadoutState.totalFrames = 0;
        gHitReadoutState.totalVisible = 1;
    }
    gHitReadoutState.colourKind = colourKindValue;
    gHitReadoutState.countVisible = 0;
    if (gHitReadoutState.count >= 2) {
        gHitReadoutState.countVisible = 1;
    }
    if (layoutFlag == 0) {
        gHitReadoutState.countVisible = 0;
    }
    if (gHitReadoutState.countVisible == 0) {
        gHitReadoutState.countOpacity = 0;
        gHitReadoutState.countFrames = 0;
        gHitReadoutState.countVisible = 0;
    }
}

/* Hides the hit readout: clears shown, the six digits, the digit frame counter and the pair row flag. */
void hitReadoutReset(void) {
    gHitReadoutState.shown = 0;
    memset(gHitReadoutState.digits, 0, 6);
    gHitReadoutState.digitFrames = 0;
    gHitReadoutState.pairVisible = 0;
}

void njPlaneSetSize(NjPlane *plane, f32 x, f32 y);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetLevel(NjPlane *plane, f32 level);
double dpFromInt(s32 value);
double dpmul(double lhs, double rhs);
double dpAdd(double lhs, double rhs);
float dptofp(double value);
s32 dpToInt(double value);

/* Per-frame update: advances the frame counters of the visible rows (capped at 100) and recomputes the row opacities and
 * slide-in positions and the size, opacity and position of each of the six digit planes of the total. */
void hitReadoutUpdate(void) {
    s32 planeIndex;
    s32 planeStride;
    s32 age;
    s32 width;
    s32 halfWidth;
    s32 countFrames;
    s32 pairFrames;
    s32 totalFrames;
    s32 restX;
    s32 totalRestX;

    if (gHitReadoutState.shown != 0) {
        gHitReadoutState.digitFrames = gHitReadoutState.digitFrames + 1;
        if (gHitReadoutState.totalVisible != 0) {
            gHitReadoutState.totalFrames =
                gHitReadoutState.totalFrames + 1;
        }
        if (gHitReadoutState.countVisible != 0) {
            gHitReadoutState.countFrames =
                gHitReadoutState.countFrames + 1;
        }
        if (gHitReadoutState.pairVisible != 0) {
            gHitReadoutState.pairFrames =
                gHitReadoutState.pairFrames + 1;
        }
    }
    if (gHitReadoutState.digitFrames >= 101) {
        gHitReadoutState.digitFrames = 100;
    }
    if (gHitReadoutState.totalFrames >= 101) {
        gHitReadoutState.totalFrames = 100;
    }
    if (gHitReadoutState.countFrames >= 101) {
        gHitReadoutState.countFrames = 100;
    }
    if (gHitReadoutState.pairFrames >= 101) {
        gHitReadoutState.pairFrames = 100;
    }
    for (planeIndex = 0, planeStride = 0; planeIndex < 6; planeIndex++, planeStride += 20) {
        njPlaneSetMode(&gHitReadoutState.planes[planeIndex].plane, 0);
        age = gHitReadoutState.digitFrames - planeIndex;
        gHitReadoutState.digitOpacity[planeIndex] =
            dptofp(dpmul(dpFromInt(age - 2), 128.0));
        if (128.0f < gHitReadoutState.digitOpacity[planeIndex]) {
            gHitReadoutState.digitOpacity[planeIndex] = 128.0f;
        }
        if (gHitReadoutState.digitOpacity[planeIndex] < 0.0f) {
            gHitReadoutState.digitOpacity[planeIndex] = 0.0f;
        }
        width = 48 - 12 * age;
        if (width < 0) {
            width = 0;
        }
        halfWidth = width >> 1;
        gHitReadoutState.digitPositions[planeIndex][0] = (gHitReadoutLayout[10] + planeStride - halfWidth);
        gHitReadoutState.digitPositions[planeIndex][1] = (gHitReadoutLayout[11] - halfWidth + 2);
        width += 36;
        njPlaneSetSize(&gHitReadoutState.planes[planeIndex].plane, width, width);
        countFrames = gHitReadoutState.countFrames;
        gHitReadoutState.countOpacity =
            dpToInt(dpmul(dpFromInt(countFrames), 64.0));
        if (gHitReadoutState.countOpacity >= 129) {
            gHitReadoutState.countOpacity = 128;
        }
        if (gHitReadoutState.countOpacity < 0) {
            gHitReadoutState.countOpacity = 0;
        }
        totalFrames = gHitReadoutState.totalFrames;
        gHitReadoutState.totalOpacity =
            dpToInt(dpmul(dpFromInt(totalFrames), 64.0));
        if (gHitReadoutState.totalOpacity >= 129) {
            gHitReadoutState.totalOpacity = 128;
        }
        if (gHitReadoutState.totalOpacity < 0) {
            gHitReadoutState.totalOpacity = 0;
        }
        if (gHitReadoutState.layout == 0) {
            restX = gHitReadoutLayout[2];
            gHitReadoutState.countX = dptofp(
                dpAdd(dpFromInt(restX), dpmul(dpFromInt(countFrames - 2), 10.0)));
            if (restX < gHitReadoutState.countX) {
                gHitReadoutState.countX = restX;
            }
            totalRestX = gHitReadoutLayout[4];
            gHitReadoutState.totalX = dptofp(
                dpAdd(dpFromInt(totalRestX), dpmul(dpFromInt(totalFrames - 2), 10.0)));
            if (totalRestX < gHitReadoutState.totalX) {
                gHitReadoutState.totalX = totalRestX;
            }
        } else {
            restX = gHitReadoutLayout[0];
            gHitReadoutState.countX = dptofp(
                dpAdd(dpFromInt(restX), dpmul(dpFromInt(countFrames - 2), 10.0)));
            if (restX < gHitReadoutState.countX) {
                gHitReadoutState.countX = restX;
            }
            totalRestX = gHitReadoutLayout[4];
            gHitReadoutState.totalX = dptofp(
                dpAdd(dpFromInt(totalRestX), dpmul(dpFromInt(totalFrames - 2), 10.0)));
            if (totalRestX < gHitReadoutState.totalX) {
                gHitReadoutState.totalX = totalRestX;
            }
            pairFrames = gHitReadoutState.pairFrames;
            gHitReadoutState.pairOpacity =
                dpToInt(dpmul(dpFromInt(pairFrames), 64.0));
            if (gHitReadoutState.pairOpacity >= 129) {
                gHitReadoutState.pairOpacity = 128;
            }
            if (gHitReadoutState.pairOpacity < 0) {
                gHitReadoutState.pairOpacity = 0;
            }
            restX = gHitReadoutLayout[2];
            gHitReadoutState.pairX = dptofp(
                dpAdd(dpFromInt(restX), dpmul(dpFromInt(pairFrames - 2), 10.0)));
            if (restX < gHitReadoutState.pairX) {
                gHitReadoutState.pairX = restX;
            }
        }
        njPlaneSetTint(&gHitReadoutState.planes[planeIndex].plane, 196.0f, 196.0f, 196.0f);
        njPlaneSetLevel(&gHitReadoutState.planes[planeIndex].plane,
                        gHitReadoutState.digitOpacity[planeIndex]);
        njPlaneSetOffset(&gHitReadoutState.planes[planeIndex].plane,
                         gHitReadoutState.digitPositions[planeIndex][0],
                         gHitReadoutState.digitPositions[planeIndex][1]);
    }
}

typedef short s16;

/* A tint of four floats: red, green, blue, alpha. */
typedef struct TintRgba {
    f32 red;
    f32 green;
    f32 blue;
    f32 alpha;
} TintRgba;

typedef struct ReadoutTextRecord {
    s32 x;
    s32 y;
    s32 zero;
    s32 scale;
    s32 link;
    TintRgba tint;
} ReadoutTextRecord;

typedef struct ReadoutRect {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
} ReadoutRect;

s32 xglFontGetStateMask();
void njPlaneSetTintWord(NjPlane *plane, long long colour);
void xglFontBindAtlas();
s32 hudTextLookup(s32 key);
void fontQueueRectTwoColors(ReadoutRect *rect, s32 colour, s32 unk1, s32 unk2);
void njPlaneDrawNumberCentred(NjPlane *plane, s32 value, s32 unk);
void njPlaneDrawNumberFrom(NjPlane *plane, s32 value, s32 unk);
void njPlaneDrawTextRecord(ReadoutTextRecord *cursor);
void njPlaneDrawGlyph(NjPlane *plane, s32 value, s32 unk);
void fontQueueColorState(s32 value);

/* Draws the rows of the hit readout (count row, pair row, total row; each enabled by its visible flag while shown is
 * set), then restores the font state mask. */
void hitReadoutDraw(void) {
    ReadoutTextRecord textRecord;
    TintRgba tint;
    ReadoutRect fontRect;
    HitReadoutPlane countPlane;
    HitReadoutPlane firstPlane;
    HitReadoutPlane secondPlane;
    HitReadoutPlane separatorPlane;
    s32 colourIndex;
    s32 stateMask;
    s32 index;

    stateMask = xglFontGetStateMask();
    if (gHitReadoutState.shown != 0) {
        if (gHitReadoutState.countVisible != 0) {
            tint.blue = 196.0f;
            tint.alpha = (f32) gHitReadoutState.countOpacity;
            tint.green = 196.0f;
            tint.red = 196.0f;
            njPlaneInit(&countPlane.plane);
            if (gHitReadoutState.layout == 0) {
                njPlaneSetOffset(&countPlane.plane, (f32) (gHitReadoutLayout[8] + 0x18),
                                 (f32) (gHitReadoutLayout[9] + 2));
            } else {
                njPlaneSetOffset(&countPlane.plane, (f32) (gHitReadoutLayout[6] + 0x18),
                                 (f32) (gHitReadoutLayout[7] + 2));
            }
            njPlaneSetTintWord(&countPlane.plane, ((long long) gHitReadoutState.countOpacity << 0x18) | 0x7E7EC5);
            xglFontBindAtlas();
            textRecord.scale = 0x12;
            textRecord.zero = 0;
            textRecord.y = (s32) gHitReadoutState.countY;
            textRecord.x = (s32) (gHitReadoutState.countX + 21.0f);
            textRecord.link = hudTextLookup(14);
            tint.red = 70.0f;
            tint.green = 71.0f;
            tint.blue = 133.0f;
            textRecord.tint = tint;
            if (gHitReadoutState.count >= 2) {
                fontRect.x0 = (s16) (((s32) gHitReadoutState.countX * 0x10) + 0x6FF8);
                fontRect.y0 = (s16) (((s32) gHitReadoutState.countY * 0x10) + 0x71F8);
                fontRect.x1 = (s16) (((s32) (gHitReadoutState.countX + 196.0f) * 0x10) + 0x6FF8);
                fontRect.y1 = (s16) (((s32) (gHitReadoutState.countY + 19.0f) * 0x10) + 0x71F8);
                colourIndex = gHitReadoutState.countOpacity;
                if (colourIndex >= 0x61) {
                    colourIndex = 0x60;
                }
                fontQueueRectTwoColors(&fontRect, colourIndex << 0x18, 0, 0x101);
                njPlaneDrawNumberCentred(&countPlane.plane, gHitReadoutState.count, 24);
                njPlaneDrawTextRecord(&textRecord);
            }
        }
        if (gHitReadoutState.pairVisible != 0) {
            tint.blue = 196.0f;
            tint.alpha = (f32) gHitReadoutState.pairOpacity;
            tint.green = 196.0f;
            tint.red = 196.0f;
            njPlaneInit(&firstPlane.plane);
            njPlaneSetOffset(&firstPlane.plane, (f32) (gHitReadoutLayout[8] + 0x14),
                             (f32) (gHitReadoutLayout[9] + 2));
            njPlaneSetTintWord(&firstPlane.plane, ((long long) gHitReadoutState.pairOpacity << 0x18) | 0xA0C5A0);
            njPlaneInit(&separatorPlane.plane);
            njPlaneSetOffset(&separatorPlane.plane,
                             (f32) (gHitReadoutLayout[8] + (gHitReadoutState.pairFirstDigits * 0x10) + 0x14),
                             (f32) gHitReadoutLayout[9]);
            njPlaneSetTintWord(&separatorPlane.plane, ((long long) gHitReadoutState.pairOpacity << 0x18) | 0xA0C5A0);
            njPlaneSetMode(&separatorPlane.plane, 2);
            njPlaneInit(&secondPlane.plane);
            njPlaneSetOffset(&secondPlane.plane,
                             (f32) (gHitReadoutLayout[8] + (gHitReadoutState.pairFirstDigits * 0x10) + 0x2C),
                             (f32) (gHitReadoutLayout[9] + 2));
            njPlaneSetTintWord(&secondPlane.plane, ((long long) gHitReadoutState.pairOpacity << 0x18) | 0xA0C5A0);
            xglFontBindAtlas();
            textRecord.scale = 0x12;
            textRecord.zero = 0;
            textRecord.y = (s32) gHitReadoutState.pairY;
            textRecord.x = (s32) (gHitReadoutState.pairX + 8.0f);
            textRecord.link = hudTextLookup(50);
            tint.red = 70.0f;
            tint.green = 71.0f;
            tint.blue = 133.0f;
            textRecord.tint = tint;
            fontRect.x0 = (s16) (((s32) gHitReadoutState.pairX * 0x10) + 0x6FF8);
            fontRect.y0 = (s16) (((s32) gHitReadoutState.pairY * 0x10) + 0x71F8);
            fontRect.x1 = (s16) (((s32) (gHitReadoutState.pairX + 196.0f) * 0x10) + 0x6FF8);
            fontRect.y1 = (s16) (((s32) (gHitReadoutState.pairY + 19.0f) * 0x10) + 0x71F8);
            colourIndex = gHitReadoutState.pairOpacity;
            if (colourIndex >= 0x61) {
                colourIndex = 0x60;
            }
            fontQueueRectTwoColors(&fontRect, colourIndex << 0x18, 0, 0x101);
            if (gHitReadoutState.pairSecond > 0) {
                njPlaneDrawGlyph(&separatorPlane.plane, 0x8A, 0);
            }
            njPlaneDrawNumberFrom(&firstPlane.plane, gHitReadoutState.pairFirst, 24);
            njPlaneDrawNumberFrom(&secondPlane.plane, gHitReadoutState.pairSecond, 24);
            njPlaneDrawTextRecord(&textRecord);
        }
        if (gHitReadoutState.totalVisible != 0) {
            textRecord.y = (s32) gHitReadoutState.totalY;
            textRecord.x = (s32) (gHitReadoutState.totalX + 12.0f);
            textRecord.link = hudTextLookup(15);
            tint.red = 72.0f;
            tint.green = 119.0f;
            tint.blue = 114.0f;
            tint.alpha = (f32) gHitReadoutState.totalOpacity;
            textRecord.scale = 0x12;
            textRecord.zero = 0;
            textRecord.tint = tint;
            fontRect.x0 = (s16) (((s32) gHitReadoutState.totalX * 0x10) + 0x6FF8);
            fontRect.y0 = (s16) (((s32) gHitReadoutState.totalY * 0x10) + 0x71F8);
            fontRect.x1 = (s16) (((s32) (gHitReadoutState.totalX + 196.0f) * 0x10) + 0x6FF8);
            fontRect.y1 = (s16) (((s32) (gHitReadoutState.totalY + 19.0f) * 0x10) + 0x71F8);
            colourIndex = gHitReadoutState.totalOpacity;
            if (colourIndex >= 0x61) {
                colourIndex = 0x60;
            }
            fontQueueRectTwoColors(&fontRect, colourIndex << 0x18, 0, 0x101);
            xglFontBindAtlas();
            njPlaneDrawTextRecord(&textRecord);
            {
                for (index = 0; index < gHitReadoutState.digitCount; index++) {
                    switch (gHitReadoutState.colourKind) {
                    case 1:
                        njPlaneSetTint(&gHitReadoutState.planes[index].plane, 68.0f, 203.0f, 68.0f);
                        break;
                    case 2:
                        njPlaneSetTint(&gHitReadoutState.planes[index].plane, 68.0f, 203.0f, 183.0f);
                        break;
                    default:
                        njPlaneSetTint(&gHitReadoutState.planes[index].plane, 196.0f, 196.0f, 196.0f);
                        break;
                    }
                    njPlaneDrawGlyph(&gHitReadoutState.planes[index].plane, (s8) gHitReadoutState.digits[index] + 0x2B,
                                     0);
                }
            }
        }
    }
    fontQueueColorState(stateMask);
}

/* .data: table of word pairs read by the asm functions above. */
s32 gHitReadoutLayout[14] = {
    0, 282, 0, 312, 0, 342, 95, 278,
    89, 308, 89, 334, 24, 24
};

/* .bss: the uninitialized data of this file, in address order. */
HitReadoutState gHitReadoutState;