#include "common.h"
#include "main/helpLine.h"

#include "shared.h"
#include "main/njPlane.h"
#include "quadword.h"
#include "vu0_macro.h"
#include "main/xgl_2.h"
typedef int s32;

s32 memset();

/* Clears the 0x110-byte damage number slot at planeSlot. */
void blockClear110(void *planeSlot) {
    memset(planeSlot, 0, 0x110);
}

/* One floating damage or heal number, 0x110 bytes. gDamageNumberTable holds 5 groups of 32 slots, one group per owner actor. */
typedef struct DamageNumberSlot {
    void *actor;                            /* 0x00: owner actor key, 0 when free */
    u8 unk_04[0xC];
    NjPlane plane;                          /* 0x10 */
    u8 unk_90[0x40];
    DoublewordAlignedVector4 worldPosition; /* 0xD0 */
    f32 screenPos[2];                       /* 0xE0: cursor x and y */
    f32 level;                              /* 0xE8: opacity of the number, 0..128 */
    f32 markLevel[3];                          /* 0xEC: opacity of each of the three word marks, 128 at the start */
    s32 onScreen;                           /* 0xF8 */
    s32 amount;                             /* 0xFC: the number shown */
    s32 lifeFrames;                         /* 0x100: 30 at submit, counts down */
    s8 markFrames[3];                       /* 0x104: frames each mark has been shown */
    s8 markMask;                           /* 0x107: which marks are shown: bit 2 the first, bit 1 the second, bit 0 the third */
    s8 style;                               /* 0x108: 0..5, selects the tint and the offset */
    s8 liveState;                           /* 0x109: 0 free, 1 active, 2 emphasised */
    s8 animFrame;                           /* 0x10A: size of the digits in pixels, 34 at the start */
    u8 unk_10b[5];
} DamageNumberSlot;

typedef struct DamageNumberTable {
    DamageNumberSlot groups[5][32];
} DamageNumberTable;

unsigned char gDamageNumberTable[0x5D0380 - 0x5C5980]; /* DamageNumberTable gDamageNumbers */

#define gDamageNumbers (*(DamageNumberTable *) ((unsigned char *)&gDamageNumberTable))

void blockClear110(void *planeSlot);
void njPlaneInit(NjPlane *plane);

/* Clears every damage number slot and resets its plane record. */
void damageNumbersReset(void) {
    s32 groupNumber;
    s32 slotNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        for (slotNumber = 0; slotNumber < 32; slotNumber++) {
            blockClear110(&gDamageNumbers.groups[groupNumber][slotNumber]);
            njPlaneInit(&gDamageNumbers.groups[groupNumber][slotNumber].plane);
            gDamageNumbers.groups[groupNumber][slotNumber].actor = 0;
        }
    }
}

/* The tail of a plane slot (0x100..0x10F), addressed as its own record: kept, the field offsets decide the emitted loads. */
typedef struct DamageNumberTail {
    s32 lifeFrames;
    s8 markFrames[3];
    s8 markMask;
    s8 style;
    s8 liveState;
    s8 animFrame;
    u8 unk_10b[5];
} DamageNumberTail;

/* Group world position (4 floats) of each group, read by damageNumberGroupPositionGet. */
extern f32 gDamageNumberGroupPositionsValue[5][4];

typedef union PlaneKey {
    s32 key;
    void *actor;
} PlaneKey;

extern PlaneKey gDamageNumberGroupActorPointers[5];
void xenoActorJointPointTransform(s32 actor, Vector4 *vector, s8 mode);
s32 XenoActorMulVector(s32 actor, s32 value, Vector4 *out, s32 count);
float MMathCalcDist(const Vector4 *first, const Vector4 *second);
float MMathMakeRandom2PI(void);
float xglSin(float angle);
float xglCos(float angle);

/*
 * Starts a floating damage or heal number for an actor: reuses the actor's group or takes a free one, then fills the first
 * free slot and starts its life at 30 frames. markMask selects the word marks shown beside the number. The scanned slots take the actor key too (kept: the store order).
 */
void damageNumberSubmit(s32 actor, s32 amount, s8 style, s32 markMask) {
    s32 slotNumber;
    s32 planeGroup;
    AlignedVector4 snapshot;
    AlignedVector4 actorPointA;
    AlignedVector4 actorPointB;
    float jitterRadius;
    float jitterX;
    float jitterY;
    float jitterZ;
    s32 planeSlotOffset;
    DamageNumberSlot *planeSlot;
    DamageNumberTail *tail;
    s32 posOffsetX;
    s32 posOffsetY;
    s32 posOffsetZ;
    u8 *planeTableBytes;
    u8 *planeTableBase;
    s32 tailOffset;

    slotNumber = 0;
    if (amount < 0) {
        amount = 0;
    }
    planeGroup = 0;
    for (; slotNumber < 5; slotNumber++) {
        if (gDamageNumbers.groups[slotNumber][0].actor == (void *) actor) {
            planeGroup = slotNumber;
            break;
        }
    }
    if (slotNumber == 5) {
        for (slotNumber = 0; slotNumber < 5; slotNumber++) {
            if (gDamageNumbers.groups[slotNumber][0].actor == 0) {
                planeGroup = slotNumber;
                break;
            }
        }
    }
    for (slotNumber = 0; slotNumber < 32; slotNumber++) {
        tailOffset = (((((slotNumber << 4) + slotNumber) << 4) + (((planeGroup << 4) + planeGroup) << 9)) + 256);
        /* kept: the slot is addressed through the table at each store; a slot pointer changes the emitted order. */
        planeSlot = &gDamageNumbers.groups[planeGroup][slotNumber];
        /* kept: the tail record is table base plus tailOffset; the field-address form emits other code. */
        planeTableBase = (u8 *) &gDamageNumberTable;
        tail = (DamageNumberTail *) (planeTableBase + tailOffset);
        planeSlot->actor = (void *) actor;
        if (tail->liveState <= 0) {
            tail->markMask = 0;
            gDamageNumbers.groups[planeGroup][slotNumber].amount = amount;
            gDamageNumbers.groups[planeGroup][slotNumber].actor = (void *) actor;
            tail->style = style;
            tail->liveState = 1;
            tail->markMask = markMask;
            tail->lifeFrames = 30;
            xenoActorJointPointTransform((s32) planeSlot->actor, &gDamageNumbers.groups[planeGroup][slotNumber].worldPosition, 1);
            QuadwordCopyT0(&snapshot, &gDamageNumbers.groups[planeGroup][slotNumber].worldPosition);
            XenoActorMulVector((s32) planeSlot->actor, 2, &actorPointA, 0);
            XenoActorMulVector((s32) planeSlot->actor, 3, &actorPointB, 0);
            jitterRadius = (MMathCalcDist(&actorPointA, &actorPointB) * 2) / 3.0f;
            switch (tail->style) {
            case 3:
                jitterX = 0.0f;
                jitterY = -0.2f;
                jitterZ = 0.0f;
                break;
            case 1:
                jitterX = 0.0f;
                jitterY = 0.2f;
                jitterZ = 0.0f;
                break;
            case 4:
                jitterX = 0.0f;
                jitterY = 0.2f;
                jitterZ = 0.0f;
                break;
            case 2:
                jitterX = 0.0f;
                jitterY = 0.0f;
                jitterZ = 0.0f;
                break;
            case 5:
                jitterX = 0.0f;
                jitterY = 0.0f;
                jitterZ = 0.0f;
                break;
            default:
                jitterX = xglSin(MMathMakeRandom2PI()) * jitterRadius;
                jitterY = xglCos(MMathMakeRandom2PI()) * jitterRadius;
                jitterZ = xglSin(MMathMakeRandom2PI()) * jitterRadius;
                break;
            }
            /* kept: the position is written through byte offsets; field stores change the emitted order. */
            planeTableBytes = (u8 *) &gDamageNumberTable;
            planeSlotOffset = (((slotNumber << 4) + slotNumber) << 4) + (((planeGroup << 4) + planeGroup) << 9);
            posOffsetX = planeSlotOffset + 208;
            posOffsetY = planeSlotOffset + 212;
            posOffsetZ = planeSlotOffset + 216;
            *(f32 *) &planeTableBytes[posOffsetX] += jitterX;
            *(f32 *) &planeTableBytes[posOffsetY] += jitterY;
            *(f32 *) &planeTableBytes[posOffsetZ] += jitterZ;
            gDamageNumberGroupActorPointers[planeGroup].key = actor;
            gDamageNumberGroupPositionsValue[planeGroup][0] = *(f32 *) &planeTableBytes[posOffsetX];
            gDamageNumberGroupPositionsValue[planeGroup][1] = *(f32 *) &planeTableBytes[posOffsetY];
            gDamageNumberGroupPositionsValue[planeGroup][2] = *(f32 *) &planeTableBytes[posOffsetZ];
            gDamageNumberGroupPositionsValue[planeGroup][3] = 1.0f;
            __asm__ __volatile__("lqc2 vf1, 0(%1)\n"
                                 "lqc2 vf2, 0(%2)\n"
                                 "vsub.xyz vf1, vf1, vf2\n"
                                 "sqc2 vf1, 0(%3)\n"
                                 : "+m"(*(Vector4 *) gDamageNumberGroupPositionsValue[planeGroup])
                                 : "r"((Vector4 *) gDamageNumberGroupPositionsValue[planeGroup]), "r"(&snapshot),
                                   "r"((Vector4 *) gDamageNumberGroupPositionsValue[planeGroup])
                                 : "memory");
            gDamageNumbers.groups[planeGroup][slotNumber].level = 128.0f;
            gDamageNumbers.groups[planeGroup][slotNumber].animFrame = 34;
            if (gDamageNumbers.groups[planeGroup][slotNumber].markMask & 4) {
                gDamageNumbers.groups[planeGroup][slotNumber].markLevel[0] = 128.0f;
            }
            if (gDamageNumbers.groups[planeGroup][slotNumber].markMask & 2) {
                gDamageNumbers.groups[planeGroup][slotNumber].markLevel[1] = 128.0f;
            }
            if (gDamageNumbers.groups[planeGroup][slotNumber].markMask & 1) {
                gDamageNumbers.groups[planeGroup][slotNumber].markLevel[2] = 128.0f;
            }
            return;
        }
    }
}

/* Returns the world position record of the group owned by actor, or 0 when no group is owned by it. */
unsigned char *damageNumberGroupPositionGet(s32 actor) {
    s32 groupNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        if (actor == ((s32 *) &gDamageNumberGroupActorPointers)[groupNumber]) {
            return &((unsigned char *) &gDamageNumberGroupPositionsValue)[groupNumber * 16];
        }
    }
    return 0;
}

extern const char gPlaneSlotDebugFormat[24];

void xglFontDebugPrintf(s32 x, s32 y, const char *format, ...);

/* Debug print, no caller: prints "[group][slot]" at the screen position of every slot whose state is not 0. */
void damageNumbersDebugPrint(void) {
    s32 groupNumber;
    s32 slotNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        for (slotNumber = 0; slotNumber < 32; slotNumber++) {
            if (gDamageNumbers.groups[groupNumber][slotNumber].liveState != 0) {
                xglFontDebugPrintf(50 * groupNumber + 10, 10 * slotNumber + 10, gPlaneSlotDebugFormat, groupNumber,
                                   slotNumber);
            }
        }
    }
}

void njPlaneSetLevel(NjPlane *plane, f32 level);
void damageNumberGroupSortByLife(s32 planeGroup);
void _CurMatrixSet(Matrix4 *matrix);
void _CurSetViewScaleTrans(Vector4 *scale, Vector4 *translation);
int _CurRotTransPersClipScreen(ScreenVector4 *screenOut, const Vector4 *point);
XglCamera *xglStudioGetActiveCamera(void);

/*
 * Steps every number: counts its life down, shrinks the digits, animates its word marks, projects the number to the
 * screen and places it. With drawFrame 0 an off-screen slot is skipped from the rest of its step.
 */
void damageNumbersStep(s32 drawFrame) {
    s32 planeGroup;
    s32 slotNumber;
    s32 markIndex;
    s32 firstActiveMark;
    ScreenVector4 screen;
    struct {
        s32 x;
        s32 y;
    } cursor;
    XglCamera *camera;

    for (planeGroup = 0; planeGroup < 5; planeGroup++) {
        for (slotNumber = 0; slotNumber < 32; slotNumber++) {
            if (gDamageNumbers.groups[planeGroup][slotNumber].actor == 0) {
                gDamageNumbers.groups[planeGroup][slotNumber].liveState = 0;
            }
            if (gDamageNumbers.groups[planeGroup][slotNumber].liveState != 0) {
                gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames -= 1;
                firstActiveMark = 3;
                for (markIndex = 2; markIndex >= 0; markIndex--) {
                    if (gDamageNumbers.groups[planeGroup][slotNumber].markLevel[markIndex] > 0.0f) {
                        firstActiveMark = markIndex;
                    }
                }
                if (firstActiveMark == 2 && gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames <= 0) {
                    blockClear110(&gDamageNumbers.groups[planeGroup][slotNumber]);
                    continue;
                }
                if (gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames >= 21) {
                    gDamageNumbers.groups[planeGroup][slotNumber].animFrame -= 1;
                } else {
                    gDamageNumbers.groups[planeGroup][slotNumber].animFrame = 24;
                }
                if (gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames < 20) {
                    gDamageNumbers.groups[planeGroup][slotNumber].level =
                        gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames * 6.0f;
                }
                if (gDamageNumbers.groups[planeGroup][slotNumber].level >= 128.0f) {
                    gDamageNumbers.groups[planeGroup][slotNumber].level = 128.0f;
                }
                if (gDamageNumbers.groups[planeGroup][slotNumber].level < 0.0f) {
                    gDamageNumbers.groups[planeGroup][slotNumber].level = 0.0f;
                }
                njPlaneSetLevel(&gDamageNumbers.groups[planeGroup][slotNumber].plane,
                                gDamageNumbers.groups[planeGroup][slotNumber].level);
                for (markIndex = 2; markIndex >= 0; markIndex--) {
                    if (gDamageNumbers.groups[planeGroup][slotNumber].markLevel[markIndex] != 0.0f) {
                        if (gDamageNumbers.groups[planeGroup][slotNumber].markFrames[markIndex] >= 4) {
                            gDamageNumbers.groups[planeGroup][slotNumber].markLevel[markIndex] -= 8.0f;
                        }
                        gDamageNumbers.groups[planeGroup][slotNumber].markFrames[markIndex] += 1;
                        if (gDamageNumbers.groups[planeGroup][slotNumber].markLevel[markIndex] < 0.0f) {
                            gDamageNumbers.groups[planeGroup][slotNumber].markLevel[markIndex] = 0.0f;
                        }
                        if (gDamageNumbers.groups[planeGroup][slotNumber].markFrames[markIndex] < 8) {
                            break;
                        }
                    }
                }
                camera = xglStudioGetActiveCamera();
                _CurMatrixSet(&camera->volume[0].viewMatrix);
                _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
                if (_CurRotTransPersClipScreen(
                        &screen, (Vector4 *) ((s32) gDamageNumbers.groups[planeGroup][slotNumber].actor + 32)) != 0) {
                    gDamageNumbers.groups[planeGroup][slotNumber].onScreen = 0;
                    if (drawFrame == 0) {
                        continue;
                    }
                }
                if (_CurRotTransPersClipScreen(
                        &screen, &gDamageNumbers.groups[planeGroup][slotNumber].worldPosition) != 0) {
                    gDamageNumbers.groups[planeGroup][slotNumber].onScreen = 0;
                    if (drawFrame == 0) {
                        continue;
                    }
                }
                gDamageNumbers.groups[planeGroup][slotNumber].onScreen = 1;
                /* Screen values are in 1/16 pixel; 1792 and 1824 are subtracted as literal offsets. */
                cursor.x = screen.x / 16 - 1792;
                if ((f32) cursor.x < 60.0f) {
                    cursor.x = 60;
                } else if ((f32) cursor.x > 452.0f) {
                    cursor.x = 452;
                }
                cursor.y = screen.y / 16 - 1824;
                if (gDamageNumbers.groups[planeGroup][slotNumber].style == 0) {
                    if ((f32) cursor.y < 130.0f) {
                        cursor.y = 130;
                    } else if ((f32) cursor.y > 318.0f) {
                        cursor.y = 318;
                    }
                }
                gDamageNumbers.groups[planeGroup][slotNumber].screenPos[0] = cursor.x;
                gDamageNumbers.groups[planeGroup][slotNumber].screenPos[1] =
                    (f32) (cursor.y - 16) -
                    (f32) (30 - gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames);
                if (gDamageNumbers.groups[planeGroup][slotNumber].lifeFrames < 0) {
                    gDamageNumbers.groups[planeGroup][slotNumber].liveState = 0;
                }
            } else {
                blockClear110(&gDamageNumbers.groups[planeGroup][slotNumber]);
            }
        }
        damageNumberGroupSortByLife(planeGroup);
    }
}

/* Sorts one group's 32 slots by lifeFrames (ascending selection sort); the slot with the most life is state 2. */
void damageNumberGroupSortByLife(s32 planeGroup) {
    s32 i;
    s32 j;
    DamageNumberSlot swapSlot;

    for (i = 0; i < 31; i++) {
        for (j = i + 1; j < 32; j++) {
            if (gDamageNumbers.groups[planeGroup][i].lifeFrames > gDamageNumbers.groups[planeGroup][j].lifeFrames) {
                swapSlot = gDamageNumbers.groups[planeGroup][i];
                gDamageNumbers.groups[planeGroup][i] = gDamageNumbers.groups[planeGroup][j];
                gDamageNumbers.groups[planeGroup][j] = swapSlot;
            }
        }
    }
    if (gDamageNumbers.groups[planeGroup][31].liveState != 0) {
        gDamageNumbers.groups[planeGroup][31].liveState = 2;
    }
    for (i = 0; i < 31; i++) {
        if (gDamageNumbers.groups[planeGroup][i].liveState != 0) {
            gDamageNumbers.groups[planeGroup][i].liveState = 1;
        }
    }
}

typedef struct PlaneMark {
    s32 x;
    s32 y;
    s32 unk_08;
    s32 unk_0c;
    u8 unk_10[0x10];
    f32 markValue;
    s32 markKind;
} PlaneMark;

void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneDrawNumberCentred(NjPlane *plane, s32 value, s32 mode);
void hudLabelDraw(PlaneMark *mark);

const char gPlaneSlotDebugFormat[24] = "[%d][%02d]";

/* Draws one group's live numbers: tint by style, offset the plane, then one word mark per shown mark bit. */
void damageNumberGroupDraw(s32 planeGroup) {
    s32 slotNumber;
    s32 screenX;
    s32 screenY;
    s32 amount;
    PlaneMark mark;

    for (slotNumber = 0; slotNumber < 32; slotNumber++) {
        if (gDamageNumbers.groups[planeGroup][slotNumber].liveState > 0) {
            screenX = gDamageNumbers.groups[planeGroup][slotNumber].screenPos[0];
            screenY = gDamageNumbers.groups[planeGroup][slotNumber].screenPos[1];
            amount = gDamageNumbers.groups[planeGroup][slotNumber].amount;
            if (gDamageNumbers.groups[planeGroup][slotNumber].onScreen != 0) {
                switch (gDamageNumbers.groups[planeGroup][slotNumber].style) {
                case 1:
                    njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 68.0f, 203.0f, 68.0f);
                    break;
                case 2:
                    njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 68.0f, 203.0f, 183.0f);
                    break;
                case 3:
                    njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 169.0f, 108.0f, 120.0f);
                    break;
                case 4:
                    njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 248.0f, 122.0f, 0.0f);
                    break;
                case 5:
                    njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 148.0f, 117.0f, 167.0f);
                    break;
                default:
                    if (gDamageNumbers.groups[planeGroup][slotNumber].liveState == 2) {
                        njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 196.0f, 196.0f, 196.0f);
                    } else {
                        njPlaneSetTint(&gDamageNumbers.groups[planeGroup][slotNumber].plane, 101.0f, 101.0f, 101.0f);
                    }
                    break;
                }
                njPlaneSetOffset(&gDamageNumbers.groups[planeGroup][slotNumber].plane, screenX, screenY);
                njPlaneDrawNumberCentred(&gDamageNumbers.groups[planeGroup][slotNumber].plane, amount,
                              gDamageNumbers.groups[planeGroup][slotNumber].animFrame);
                if ((gDamageNumbers.groups[planeGroup][slotNumber].markMask & 4) &&
                    gDamageNumbers.groups[planeGroup][slotNumber].markFrames[0] != 0) {
                    mark.x = screenX;
                    mark.y = screenY - gDamageNumbers.groups[planeGroup][slotNumber].markFrames[0] * 2 - 16;
                    mark.unk_08 = 0;
                    mark.markValue = gDamageNumbers.groups[planeGroup][slotNumber].markLevel[0];
                    mark.unk_0c = 18;
                    mark.markKind = 5;
                    hudLabelDraw(&mark);
                }
                if ((gDamageNumbers.groups[planeGroup][slotNumber].markMask & 2) &&
                    gDamageNumbers.groups[planeGroup][slotNumber].markFrames[1] != 0) {
                    mark.x = screenX;
                    mark.y = screenY - gDamageNumbers.groups[planeGroup][slotNumber].markFrames[1] * 2 - 16;
                    mark.unk_08 = 0;
                    mark.markValue = gDamageNumbers.groups[planeGroup][slotNumber].markLevel[1];
                    mark.unk_0c = 18;
                    mark.markKind = 2;
                    hudLabelDraw(&mark);
                }
                if ((gDamageNumbers.groups[planeGroup][slotNumber].markMask & 1) &&
                    gDamageNumbers.groups[planeGroup][slotNumber].markFrames[2] != 0) {
                    mark.x = screenX;
                    mark.y = screenY - gDamageNumbers.groups[planeGroup][slotNumber].markFrames[2] * 2 - 16;
                    mark.unk_08 = 0;
                    mark.markValue = gDamageNumbers.groups[planeGroup][slotNumber].markLevel[2];
                    mark.unk_0c = 18;
                    mark.markKind = 1;
                    hudLabelDraw(&mark);
                }
            }
        }
    }
}

/* Draws the five groups of damage numbers. */
void damageNumbersDraw(void) {
    s32 groupNumber;

    for (groupNumber = 0; groupNumber < 5; groupNumber++) {
        damageNumberGroupDraw(groupNumber);
    }
}

s32 fontQueueColorState(s32);
s32 xglFontSetDepthIndex(s32);
s32 xglFontGetDepthIndex();
s32 xglFontGetStateMask();

/* Draws the sheet frame 0x19F (helpLineDrawRow) at font depth 0xFFFF01 and tint 0x80808080, then restores the font state. */
void hudSheetFrameDraw(void) {
    s32 savedStateMask;
    s32 savedColorIndex;

    savedColorIndex = xglFontGetDepthIndex();
    savedStateMask = xglFontGetStateMask();
    xglFontSetDepthIndex(0xFFFF01);
    fontQueueColorState(0x80808080);
    helpLineDrawRow(0x19F);
    fontQueueColorState(savedStateMask);
    xglFontSetDepthIndex(savedColorIndex);
}

s32 keyGuideDrawAt(s32);

/* Draws the key guide guideIndex (keyGuideDrawAt) with the same font state as hudSheetFrameDraw. Not related to the damage numbers. */
void hudKeyGuideDraw(s32 guideIndex) {
    s32 savedStateMask;
    s32 savedColorIndex;

    savedColorIndex = xglFontGetDepthIndex();
    savedStateMask = xglFontGetStateMask();
    xglFontSetDepthIndex(0xFFFF01);
    fontQueueColorState(0x80808080);
    keyGuideDrawAt(guideIndex);
    fontQueueColorState(savedStateMask);
    xglFontSetDepthIndex(savedColorIndex);
}
