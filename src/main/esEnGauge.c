#include "common.h"
#include "main/keyGuide.h"
#include "main/njPlane.h"
#include "main/njString.h"
#include "shared.h"
#include "gs.h"
#include "main/xgl_direct_queue.h"

typedef enum RowNameEnum {
    ROW_NAME_MAX = 0x7FFFFFFF
} RowNameEnum;

struct EsGaugeBlock {
    float gaugeX;
    float gaugeY;
    unsigned char unmodeled_0008[0x0010 - 0x0008];
    unsigned char unusedTitle[0x0100];
    unsigned char unusedSubtitle[0x0100];
    unsigned char costEndPlane[0x00C0];
    unsigned char rowPlanes[20][0x00C0];
    unsigned char rowNames[20][0x0100];
    int gaugeMode;
    int esCommandCount;
    int rowTickY[20];
    int spanCurrentY;
    int spanQueuedY;
    int spanCursorY;
    int queuedCostTotal;
    int cursorFadeFrames;
    int gaugeOpacity;
    int currentEn;
    int maxEn;
    int cursorCost;
    int cursorName;
    int queuePosition;
    int rowCost[20];
    RowNameEnum rowName[20];
    unsigned char unmodeled_26F4[0x5048 - 0x26F4];
    int hudLayerFlags;
};

typedef int s32;

extern struct EsGaugeBlock gMainGlobals;

typedef struct SetupPair {
    int high;
    int low;
} SetupPair;

typedef struct EsGaugeRequest {
    int currentEn;
    int maxEn;
    int mode;
    int queuePosition;
    int esCommandCount;
    SetupPair pairs[22];
} EsGaugeRequest;

extern s32 gEsEnGaugeQueuePositionAtSetup;
extern s32 gSceneLinkCache[];
void keyGuideClearEntries(void);

/* Copies an E.S. battle setup request (current and maximum EN, mode, queue position, command count, the 22 name and cost pairs) into the EN gauge block. When the queue position goes from zero to non-zero it registers the key guide entries of the command queue, and when it goes back to zero it registers the single-entry guide. */
void esEnGaugeSetup(EsGaugeRequest *request) {
    int rowIndex;
    int cursorNameInit;
    int currentEn;
    int cost;
    int name;
    int gaugeModeInit;

    gMainGlobals.queuePosition = 0;
    gMainGlobals.esCommandCount = 0;
    cursorNameInit = request->pairs[20].high;
    currentEn = request->currentEn;
    gMainGlobals.cursorName = cursorNameInit;
    gMainGlobals.currentEn = currentEn;
    gMainGlobals.maxEn = request->maxEn;
    gMainGlobals.queuePosition = request->queuePosition;
    gMainGlobals.cursorCost = request->pairs[20].low;
    memset(gMainGlobals.rowCost, 0, 80);
    memset(gMainGlobals.rowName, 0, 440);
    for (rowIndex = 0; rowIndex < gMainGlobals.queuePosition; rowIndex++) {
        gMainGlobals.rowCost[rowIndex] = 0;
        cost = request->pairs[rowIndex].low;
        name = request->pairs[rowIndex].high;
        gMainGlobals.rowCost[rowIndex] = cost;
        gMainGlobals.rowName[rowIndex] = name;
    }
    gaugeModeInit = request->mode;
    gMainGlobals.esCommandCount = request->esCommandCount;
    gMainGlobals.gaugeMode = gaugeModeInit;
    if (gEsEnGaugeQueuePositionAtSetup == 0 && gMainGlobals.queuePosition > 0) {
        keyGuideClearEntries();
        keyGuideAddEntry(gSceneLinkCache[0], gSceneLinkCache[1]);
        keyGuideAddEntry(gSceneLinkCache[2], gSceneLinkCache[3]);
        keyGuideCommit();
    } else if (gEsEnGaugeQueuePositionAtSetup > 0 && gMainGlobals.queuePosition == 0) {
        keyGuideClearEntries();
        keyGuideAddEntry(gSceneLinkCache[2], gSceneLinkCache[3]);
        keyGuideCommit();
    }
    gEsEnGaugeQueuePositionAtSetup = gMainGlobals.queuePosition;
}

typedef float f32;

typedef unsigned char u8;

/* The word at gPublishMaskStorage (an unsized table in the original: kept unsized so the code keeps its addressing). */
#define gPublishMask (*(s32 *) gPublishMaskStorage)

extern unsigned char gPublishMaskStorage[];

/* Sets the word at gPublishMaskStorage to 0xFFFF when publishEnabled is non-zero, otherwise to 0 (the role of the word is not visible in the code). */
void publishMaskSet(s32 publishEnabled) {
    if (publishEnabled != 0) {
        gPublishMask = 0xFFFF;
        return;
    }
    gPublishMask = 0;
}

/* Sets or clears HUD layer flag 0x0001 (the ticks of the mode B pack, the command list) of the E.S. battle HUD layer flags (hudLayerFlags). */
void esHudSetCommandListLayer(s32 enable) {
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 1;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFFFE;
}

/* Sets or clears one HUD layer flag group (the four unit panels) of the E.S. battle HUD layer flags (hudLayerFlags): flagGroup 1, 2, 3 and 5 are the single bits 0x0200, 0x0400, 0x0800 and 0x1000; group 4 is the three bits 0x0E00. */
void esHudSetUnitPanelLayer(s32 flagGroup, s32 enable) {
    if (flagGroup == 4) {
        if (enable != 0) {
            gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0xE00;
            return;
        }
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xF1FF;
        return;
    }
    if (flagGroup == 1) {
        if (enable != 0) {
            gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x200;
            return;
        }
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFDFF;
        return;
    }
    if (flagGroup == 2) {
        if (enable != 0) {
            gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x400;
            return;
        }
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFBFF;
        return;
    }
    if (flagGroup == 3) {
        if (enable != 0) {
            gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x800;
            return;
        }
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xF7FF;
        return;
    }
    if (flagGroup != 5) {
        return;
    }
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x1000;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xEFFF;
}

/* Sets or clears HUD layer flag 0x0002 (the EN gauge) of the E.S. battle HUD layer flags (hudLayerFlags). */
void esHudSetGaugeLayer(s32 enable) {
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 2;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFFFD;
}

/* Sets or clears HUD layer flag 0x0008 (the counter box) of the E.S. battle HUD layer flags (hudLayerFlags). */
void esHudSetCounterBoxLayer(s32 enable) {
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 8;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFFF7;
}

s32 reticleAssignActor(s32 a0);

/* Sets or clears HUD layer flag 0x0010 (the effect pool planes). Setting returns the new flag word; clearing returns the result of reticleAssignActor. */
s32 esHudSetEffectPoolLayer(s32 enable) {
    s32 sequenceFlagWord;

    if (enable != 0) {
        sequenceFlagWord = gMainGlobals.hudLayerFlags | 0x10;
        gMainGlobals.hudLayerFlags = sequenceFlagWord;
        return sequenceFlagWord;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFFEF;
    return reticleAssignActor(enable);
}

/* Sets or clears HUD layer flag 0x0020 (the scene groups) of the E.S. battle HUD layer flags (hudLayerFlags). */
void esHudSetSceneGroupsLayer(s32 enable) {
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x20;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFFDF;
}

/* Sets or clears HUD layer flag 0x0040 (the key guide) of the E.S. battle HUD layer flags (hudLayerFlags). */
void esHudSetKeyGuideLayer(s32 enable) {
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x40;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFFBF;
}

/* Sets or clears HUD layer flag 0x0080 (the sheet frame) of the E.S. battle HUD layer flags (hudLayerFlags). */
void esHudSetSheetFrameLayer(s32 enable) {
    if (enable != 0) {
        gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags | 0x80;
        return;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFF7F;
}

s32 damageNumbersReset(void);

/* Sets or clears HUD layer flag 0x0100 (the damage numbers). Setting returns the new flag word; clearing returns the result of damageNumbersReset. */
s32 esHudSetDamageNumbersLayer(s32 enable) {
    s32 sequenceFlagWord;

    if (enable != 0) {
        sequenceFlagWord = gMainGlobals.hudLayerFlags | 0x100;
        gMainGlobals.hudLayerFlags = sequenceFlagWord;
        return sequenceFlagWord;
    }
    gMainGlobals.hudLayerFlags = gMainGlobals.hudLayerFlags & 0xFEFF;
    return damageNumbersReset();
}

void slotUsedFlagSet(s32 slotId, s32 used);

/* Marks slot usedSlotId as used through slotUsedFlagSet (called by the event viewer and robo menu code). */
void slotMarkUsed(s32 usedSlotId) {
    slotUsedFlagSet(usedSlotId, 1);
}

/* Clears the used flag of the twelve slots. */
void slotUsedFlagsClearAll(void) {
    s32 slotId;

    for (slotId = 0; slotId < 12; slotId++) {
        slotUsedFlagSet(slotId, 0);
    }
}

#define gPublishedCount (*(s32 *) gPublishedCountStorage)

extern unsigned char gPublishedCountStorage[];

/* Stores the published count word (gPublishedCountStorage). */
void publishedCountSet(s32 newPublishedCount) {
    gPublishedCount = newPublishedCount;
}

static float gEsEnGaugeGlowLevel;
extern float gEsEnGaugePhase;
float xglSin(float angle);
double fptodp(float value);
double dpAdd(double lhs, double rhs);
float dptofp(double value);


void njPlaneInit(NjPlane *element);
void njPlaneSetOffset(NjPlane *element, float x, float y);
void njPlaneSetSize(NjPlane *element, float scale, float y);
void njPlaneSetLevel(NjPlane *element, float value);
void njPlaneSetMode(NjPlane *element, int count);
void njPlaneSubmitGsRecords(NjPlane *element);

/* One plane of the EN gauge: the NjPlane record at +0x00, then 0x40 bytes this TU does not model (the stride is 0xC0). */
typedef struct GaugePlaneSlot {
    NjPlane plane;
    unsigned char unmodeled_80[0x40];
} GaugePlaneSlot;

/* Draws the pulsing glow of the EN gauge: gEsEnGaugeGlowLevel comes from the sine of the gauge phase through dpAdd; when the span between the queued and cursor EN is not negative, eight additive planes (a ring of offsets around the span) are placed at the gauge column and submitted. */
void esEnGaugeDrawGlow(void)
{
    GaugePlaneSlot planes[8];
    float spanLength;
    int planeIndex;

    gEsEnGaugeGlowLevel = dptofp(dpAdd(fptodp(xglSin(gEsEnGaugePhase)), 1.5)) * 8.0f;
    spanLength = gMainGlobals.spanCursorY - gMainGlobals.spanQueuedY;
    if (!(spanLength < 0.0f)) {
        for (planeIndex = 0; planeIndex < 8; planeIndex++) {
            njPlaneInit(&planes[planeIndex].plane);
            njPlaneSetTint(&planes[planeIndex].plane, 89.0f, 232.0f, 209.0f);
            njPlaneSetLevel(&planes[planeIndex].plane, gEsEnGaugeGlowLevel);
            njPlaneSetMode(&planes[planeIndex].plane, 32);
            njPlaneSetSize(&planes[planeIndex].plane, 6.0f, spanLength);
        }
        njPlaneSetOffset(&planes[0].plane, gMainGlobals.gaugeX + 17.0f - 2.0f, gMainGlobals.spanQueuedY);
        njPlaneSetOffset(&planes[1].plane, gMainGlobals.gaugeX + 17.0f, gMainGlobals.spanQueuedY - 2);
        njPlaneSetOffset(&planes[2].plane, gMainGlobals.gaugeX + 17.0f + 2.0f, gMainGlobals.spanQueuedY);
        njPlaneSetOffset(&planes[3].plane, gMainGlobals.gaugeX + 17.0f, gMainGlobals.spanQueuedY + 2);
        njPlaneSetOffset(&planes[4].plane, gMainGlobals.gaugeX + 17.0f - 1.0f, gMainGlobals.spanQueuedY - 1);
        njPlaneSetOffset(&planes[5].plane, gMainGlobals.gaugeX + 17.0f + 1.0f, gMainGlobals.spanQueuedY - 1);
        njPlaneSetOffset(&planes[6].plane, gMainGlobals.gaugeX + 17.0f + 1.0f, gMainGlobals.spanQueuedY + 1);
        njPlaneSetOffset(&planes[7].plane, gMainGlobals.gaugeX + 17.0f - 1.0f, gMainGlobals.spanQueuedY + 1);
        for (planeIndex = 0; planeIndex < 8; planeIndex++) {
            njPlaneSubmitGsRecords(&planes[planeIndex].plane);
        }
    }
}


extern s32 gLayoutPointTable[];
void njStringReset(NjString *string);

/* Resets the whole EN gauge block, sets both EN values to 999, then sets up its two unused title strings, the cost-end plane and the twenty row planes and name strings. */
void esEnGaugeInit(void) {
    s32 recordIndex;

    memset(&gMainGlobals, 0, 9984);
    gMainGlobals.currentEn = 999;
    gMainGlobals.maxEn = 999;
    gMainGlobals.gaugeX = (f32) gLayoutPointTable[0];
    gMainGlobals.gaugeY = (f32) gLayoutPointTable[1];
    njStringReset((NjString *) gMainGlobals.unusedTitle);
    njStringSetColor((NjString *) gMainGlobals.unusedTitle, 186, 247, 236);
    njStringSetZoom((NjString *) gMainGlobals.unusedTitle, 13, 14);
    njStringSetFlags((NjString *) gMainGlobals.unusedTitle, 524);
    njStringReset((NjString *) gMainGlobals.unusedSubtitle);
    njStringSetColor((NjString *) gMainGlobals.unusedSubtitle, 186, 247, 236);
    njStringSetZoom((NjString *) gMainGlobals.unusedSubtitle, 13, 14);
    njStringSetFlags((NjString *) gMainGlobals.unusedSubtitle, 12);
    njPlaneInit((NjPlane *) gMainGlobals.costEndPlane);
    njPlaneSetMode((NjPlane *) gMainGlobals.costEndPlane, 34);
    for (recordIndex = 0; recordIndex < 20; recordIndex++) {
        njPlaneInit((NjPlane *) gMainGlobals.rowPlanes[recordIndex]);
        njPlaneSetTint((NjPlane *) gMainGlobals.rowPlanes[recordIndex], 128.0f, 128.0f, 128.0f);
        njPlaneSetLevel((NjPlane *) gMainGlobals.rowPlanes[recordIndex], 128.0f);
        njPlaneSetMode((NjPlane *) gMainGlobals.rowPlanes[recordIndex], 2);
        njStringReset((NjString *) gMainGlobals.rowNames[recordIndex]);
        njStringSetColor((NjString *) gMainGlobals.rowNames[recordIndex], 186, 247, 236);
        njStringSetZoom((NjString *) gMainGlobals.rowNames[recordIndex], 15, 15);
        njStringSetFlags((NjString *) gMainGlobals.rowNames[recordIndex], 2060);
    }
    gMainGlobals.gaugeOpacity = 0;
}

/* Re-initialises the unused titles, the cost-end plane, the row planes and the row name strings without clearing the block, and zeroes the opacity, the fade frames and the gauge mode. */
void esEnGaugeResetStrings(void) {
    s32 recordIndex;

    gMainGlobals.gaugeX = (f32) gLayoutPointTable[0];
    gMainGlobals.gaugeY = (f32) gLayoutPointTable[1];
    njStringReset((NjString *) gMainGlobals.unusedTitle);
    njStringSetColor((NjString *) gMainGlobals.unusedTitle, 186, 247, 236);
    njStringSetZoom((NjString *) gMainGlobals.unusedTitle, 13, 14);
    njStringSetFlags((NjString *) gMainGlobals.unusedTitle, 524);
    njStringReset((NjString *) gMainGlobals.unusedSubtitle);
    njStringSetColor((NjString *) gMainGlobals.unusedSubtitle, 186, 247, 236);
    njStringSetZoom((NjString *) gMainGlobals.unusedSubtitle, 13, 14);
    njStringSetFlags((NjString *) gMainGlobals.unusedSubtitle, 12);
    njPlaneInit((NjPlane *) gMainGlobals.costEndPlane);
    njPlaneSetMode((NjPlane *) gMainGlobals.costEndPlane, 34);
    for (recordIndex = 0; recordIndex < 20; recordIndex++) {
        njPlaneInit((NjPlane *) gMainGlobals.rowPlanes[recordIndex]);
        njPlaneSetTint((NjPlane *) gMainGlobals.rowPlanes[recordIndex], 128.0f, 128.0f, 128.0f);
        njPlaneSetLevel((NjPlane *) gMainGlobals.rowPlanes[recordIndex], 128.0f);
        njPlaneSetMode((NjPlane *) gMainGlobals.rowPlanes[recordIndex], 2);
        njStringReset((NjString *) gMainGlobals.rowNames[recordIndex]);
        njStringSetColor((NjString *) gMainGlobals.rowNames[recordIndex], 186, 247, 236);
        njStringSetZoom((NjString *) gMainGlobals.rowNames[recordIndex], 15, 15);
        njStringSetFlags((NjString *) gMainGlobals.rowNames[recordIndex], 2060);
    }
    gMainGlobals.gaugeOpacity = 0;
    gMainGlobals.cursorFadeFrames = 0;
    gMainGlobals.gaugeMode = 0;
}

typedef struct PlaneOrigin {
    float x;
    float y;
} PlaneOrigin;

/* Stores the top left corner (x, y) of the EN gauge that the drawing functions offset from. */
void esEnGaugeSetOrigin(PlaneOrigin origin) {
    gMainGlobals.gaugeX = origin.x;
    gMainGlobals.gaugeY = origin.y;
}

#define gRecordWord (*(s32 *) gRecordWordStorage)

extern unsigned char gRecordWordStorage[];

/* Stores value in the record word (gRecordWordStorage), the cursor record value of counterBoxFrameUpdate. */
void recordWordSet(s32 value) {
    gRecordWord = value;
}


void njStringSetTint(NjString *string, u64 rgba);
extern s32 gPlaneRingStringCounterPrev;
extern s32 gPlaneRingRowCountPrev;

/* Converts the EN values to screen y positions for the gauge in the current gaugeMode (0: spans only, 1: rows too), then moves the cost-end plane and the row planes and name strings. */
void esEnGaugeUpdateSpans(void) {
    s32 originX;
    s32 originY;
    s32 rowIndex;
    s32 gaugeBaseX;
    f32 gaugeBaseXFloat;
    s32 colorAlpha;
    s32 columnX[2];
    unsigned char *firstStringRecord;
    unsigned char *rowString;

    originX = (s32) gMainGlobals.gaugeX;
    originY = (s32) gMainGlobals.gaugeY;
    gMainGlobals.queuedCostTotal = 0;
    switch (gMainGlobals.gaugeMode) {
    case 0:
        gMainGlobals.spanQueuedY = originY + 198 - 166 * gMainGlobals.currentEn / gMainGlobals.maxEn;
        return;
    case 1:
        rowIndex = 0;
        gMainGlobals.spanQueuedY = originY + 198 - 166 * gMainGlobals.currentEn / gMainGlobals.maxEn;
        if (gMainGlobals.queuePosition > 0) {
            columnX[0] = originX + 37;
            columnX[1] = originX + 57;

            firstStringRecord = gMainGlobals.rowNames[0];
            do {
                rowString = firstStringRecord + rowIndex * 256;
                gMainGlobals.queuedCostTotal += gMainGlobals.rowCost[rowIndex];
                gMainGlobals.rowTickY[rowIndex] =
                    gMainGlobals.spanQueuedY + 166 * gMainGlobals.queuedCostTotal / gMainGlobals.maxEn;
                njPlaneSetLevel((NjPlane *) gMainGlobals.rowPlanes[rowIndex], 128.0f);
                njStringSetTint((NjString *) rowString, 0x80AC5B5A);
                njPlaneSetOffset((NjPlane *) gMainGlobals.rowPlanes[rowIndex], (f32) columnX[0],
                                 (f32) (gMainGlobals.rowTickY[rowIndex] - 10));
                njStringSetPosition((NjString *) rowString, (f32) columnX[1],
                                    (f32) (gMainGlobals.rowTickY[rowIndex] - 10));
                njStringSetLineText((NjString *) rowString, gMainGlobals.rowName[rowIndex]);
                rowIndex++;
            } while (rowIndex < gMainGlobals.queuePosition);
        }
        break;
    default:
        return;
    }
    {
        s32 oldDrawCount;

        gMainGlobals.spanCurrentY = originY + 198 - 166 * gMainGlobals.currentEn / gMainGlobals.maxEn;
        oldDrawCount = gMainGlobals.queuedCostTotal;
        gMainGlobals.spanQueuedY =
            originY + 198 - 166 * (gMainGlobals.currentEn - oldDrawCount) / gMainGlobals.maxEn;
        gMainGlobals.queuedCostTotal += gMainGlobals.cursorCost;
        gMainGlobals.spanCursorY =
            gMainGlobals.spanCurrentY + 166 * gMainGlobals.queuedCostTotal / gMainGlobals.maxEn;
    }
    if (gMainGlobals.cursorCost != 0) {
        gaugeBaseX = originX + 37;
        gMainGlobals.cursorFadeFrames = gMainGlobals.cursorFadeFrames + 1;
        if (gMainGlobals.cursorFadeFrames >= 31) {
            gMainGlobals.cursorFadeFrames = 30;
        }
        if ((gPlaneRingStringCounterPrev == 0 && gMainGlobals.cursorName != 0) || gPlaneRingRowCountPrev != gMainGlobals.queuePosition) {
            gMainGlobals.cursorFadeFrames = 0;
        }
        gaugeBaseXFloat = (f32) gaugeBaseX;
        njPlaneSetOffset((NjPlane *) gMainGlobals.costEndPlane, gaugeBaseXFloat, (f32) (gMainGlobals.spanCursorY - 10));
        colorAlpha = 192 - 32 * gMainGlobals.cursorFadeFrames;
        if (colorAlpha > 128) {
            colorAlpha = 128;
        }
        njPlaneSetLevel((NjPlane *) gMainGlobals.costEndPlane, (f32) colorAlpha);
        if (gMainGlobals.cursorFadeFrames < 4) {
            gaugeBaseX += 5 * (4 - gMainGlobals.cursorFadeFrames);
        }
        njPlaneSetLevel((NjPlane *) gMainGlobals.rowPlanes[gMainGlobals.queuePosition],
                        (f32) (32 * gMainGlobals.cursorFadeFrames));
        colorAlpha = gMainGlobals.cursorFadeFrames << 4;
        if (colorAlpha > 128) {
            colorAlpha = 128;
        }
        njStringSetTint((NjString *) gMainGlobals.rowNames[gMainGlobals.queuePosition],
                      ((u64) colorAlpha << 24) | 0x00808080);
        njPlaneSetOffset((NjPlane *) gMainGlobals.rowPlanes[gMainGlobals.queuePosition], gaugeBaseXFloat,
                         (f32) (gMainGlobals.spanCursorY - 10));
        njStringSetPosition((NjString *) gMainGlobals.rowNames[gMainGlobals.queuePosition], (f32) (gaugeBaseX + 20),
                            (f32) (gMainGlobals.spanCursorY - 10));
        njStringSetLineText((NjString *) gMainGlobals.rowNames[gMainGlobals.queuePosition],
                           gMainGlobals.cursorName);
    }
    gPlaneRingStringCounterPrev = gMainGlobals.cursorName;
    gPlaneRingRowCountPrev = gMainGlobals.queuePosition;
}


s32 xglFontGetDepthIndex(void);
s32 xglFontGetStateMask(void);
void esEnGaugeSubmitFrame(void);
void esEnGaugeSubmitSpanSprite(void);
void esEnGaugeSubmitRows(void);
void xglFontSetDepthIndex(s32 index);
void fontQueueColorState(s32 state);
void *hudTextLookup(s32 index);
void xglFontDrawStringScaled(s32 x, s32 y, void *entry, s32 scale);
void xglFontDrawDigits(s32 x, s32 y, s32 value, s32 digits);
s32 xglFontDrawUnsignedNumber(s32 baseX, s32 baseY, s32 number, s32 scale);
void xglFontQueueCursorSprite(s32 x, s32 y, s32 size);
void njPlaneDrawGlyph(NjPlane *plane, s32 glyph, s32 mode);

/* Draws the whole EN gauge when layer bit 0x2 is set: the frame, the span (mode 0) or the rows and glow (mode 1), then the label, the EN left after the queue and the maximum EN. */
void esEnGaugeDraw(void) {
    GaugePlaneSlot cursorPlanes[2];
    unsigned short cursorPosition[2];
    s32 rawTextY;
    s32 colorIndex;
    s32 stateMask;
    s32 originX;
    s32 originY;
    f32 planeX;
    void *titleEntry;

    colorIndex = xglFontGetDepthIndex();
    stateMask = xglFontGetStateMask();
    originX = (s32) gMainGlobals.gaugeX;
    originY = (s32) gMainGlobals.gaugeY;
    esEnGaugeSubmitFrame();
    switch (gMainGlobals.gaugeMode) {
    case 0:
        esEnGaugeSubmitSpanSprite();
        break;
    case 1:
        esEnGaugeSubmitRows();
        esEnGaugeDrawGlow();
        break;
    }
    njPlaneInit(&cursorPlanes[0].plane);
    njPlaneSetMode(&cursorPlanes[0].plane, 2);
    planeX = (f32) (originX + 15);
    njPlaneSetOffset(&cursorPlanes[0].plane, planeX, (f32) (originY + 18));
    njPlaneSetLevel(&cursorPlanes[0].plane, (f32) gMainGlobals.gaugeOpacity);
    njPlaneDrawGlyph(&cursorPlanes[0].plane, 40, 0);
    njPlaneInit(&cursorPlanes[1].plane);
    njPlaneSetMode(&cursorPlanes[1].plane, 2);
    njPlaneSetOffset(&cursorPlanes[1].plane, planeX, (f32) (originY + 205));
    njPlaneSetLevel(&cursorPlanes[1].plane, (f32) gMainGlobals.gaugeOpacity);
    njPlaneDrawGlyph(&cursorPlanes[1].plane, 41, 0);
    rawTextY = ((2043 + originY) << 4) - 8;
    fontQueueColorState(GS_SET_RGBAQ(0x2D, 0x2E, 0x56, gMainGlobals.gaugeOpacity, 0));
    titleEntry = hudTextLookup(3);
    xglFontDrawStringScaled((((1805 + originX) << 4) - 8) & 0xFFF8, (((2047 + originY) << 4) - 8) & 0xFFF8,
                            titleEntry, 13);
    originY = (unsigned short) rawTextY;
    fontQueueColorState(GS_SET_RGBAQ(0xC4, 0xC4, 0xC4, gMainGlobals.gaugeOpacity, 0));
    xglFontDrawDigits((((1855 + originX) << 4) - 8) & 0xFFF8, originY,
                      gMainGlobals.currentEn - gMainGlobals.queuedCostTotal, 16);
    xglFontDrawUnsignedNumber((((1870 + originX) << 4) - 8) & 0xFFF8, originY, gMainGlobals.maxEn, 16);
    cursorPosition[0] = (unsigned short) (((1857 + originX) << 4) - 8);
    cursorPosition[1] = rawTextY;
    xglFontQueueCursorSprite(cursorPosition[0], originY, 16);
    fontQueueColorState(stateMask);
    xglFontSetDepthIndex(colorIndex);
}


extern XglDirectQueueEntry *xglDirectQueueBuffer;
extern int xglDirectQueueCount;
void nmlPacketGsInit(void);
void xglDirectQueueSubmitRef(void);

/* One A+D register write of the direct queue as this TU lays it out (the shared entry is a union, which is alias set 0). */
typedef struct GsQueueRecord {
    u64 registerValue;
    u64 registerAddress;
} GsQueueRecord;

/* Builds the gauge frame as a GS packet list (one PRIM/RGBAQ/XYZ group per shape, with the XYZ3 and XYZ2 address registers) in the direct queue and submits it. */
void esEnGaugeSubmitFrame(void) {
    GsQueueRecord *record;
    GsQueueRecord *queueWriteStart;
    int originX;
    int originY;
    int alpha;
    int gsXyz3Address = 0x0D;

    originX = (int) gMainGlobals.gaugeX;
    originY = (int) gMainGlobals.gaugeY;
    nmlPacketGsInit();
    queueWriteStart = record = (GsQueueRecord *) (xglDirectQueueBuffer + QUEUE_COUNT);
    record->registerValue = 5;
    record->registerAddress = 8;
    record++;
    record->registerValue = GS_SET_SCISSOR(0, 0x1FF, 0, 0x1BF);
    record->registerAddress = 64;
    record++;
    record->registerValue = 0x30003;
    record->registerAddress = 71;
    record++;
    originY = originY * 16;
    record->registerValue = 1;
    record->registerAddress = 70;
    record++;
    record->registerValue = 0x8000000044ULL;
    record->registerAddress = 66;
    record++;
    originX = originX * 16;
    alpha = gMainGlobals.gaugeOpacity;
    if (alpha >= 78) {
        alpha = 77;
    }
    record->registerValue = 76;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(14, 38, 34, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7200, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7310, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7F40, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x8050, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    alpha = gMainGlobals.gaugeOpacity;
    if (alpha >= 116) {
        alpha = 115;
    }
    record->registerValue = 74;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(89, 232, 209, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7200, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x72D0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x7F80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x8050, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7310, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x7F40, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x73C0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70B0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x71C0, originY + 0x7E90, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7000, originY + 0x81B0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x70D0, originY + 0x80E0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7710, originY + 0x80E0, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    alpha = gMainGlobals.gaugeOpacity;
    if (alpha >= 129) {
        alpha = 128;
    }
    record->registerValue = 78;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(0, 0, 0, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7100, originY + 0x73D0, 0xFFFF00);
    record->registerAddress = gsXyz3Address;
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7180, originY + 0x7E80, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    record->registerValue = 78;
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(72, 72, 72, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerAddress = gsXyz3Address;
    record->registerValue = GS_SET_XYZ(originX + 0x7110, originY + 0x7400, 0xFFFF00);
    record++;
    record->registerValue = GS_SET_XYZ(originX + 0x7170, originY + 0x7E60, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    xglDirectQueueCount = QUEUE_COUNT + (((unsigned int) record - (unsigned int) queueWriteStart) >> 4);
    xglDirectQueueSubmitRef();
}

/* Builds the packet of the filled EN span of mode 0, a sprite (PRIM, RGBAQ, two XYZ) into the direct queue and submits it. */
void esEnGaugeSubmitSpanSprite(void) {
    GsQueueRecord *record;
    GsQueueRecord *queueWriteStart;
    int originX;
    int originY;
    int alpha;
    int spanStart;

    originX = (int) gMainGlobals.gaugeX;
    originY = (int) gMainGlobals.gaugeY;
    alpha = gMainGlobals.gaugeOpacity;
    if (alpha > 128) {
        alpha = 128;
    }
    nmlPacketGsInit();
    spanStart = gMainGlobals.spanQueuedY;
    queueWriteStart = record = (GsQueueRecord *) (xglDirectQueueBuffer + xglDirectQueueCount);
    record->registerValue = GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 0, 0);
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(89, 232, 209, alpha, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7110, spanStart * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = 0x0D;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7170, originY * 16 + 0x7E60, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    QUEUE_COUNT = xglDirectQueueCount + (((unsigned int) record - (unsigned int) queueWriteStart) >> 4);
    xglDirectQueueSubmitRef();
}

void njStringDraw(NjString *string);

/* The next free record of the direct queue. */
static inline GsQueueRecord *queueBegin(void) {
    return (GsQueueRecord *) xglDirectQueueBuffer + QUEUE_COUNT;
}

/* Adds the records between queueWriteStart and record to the direct queue count. */
static inline void queueCommit(GsQueueRecord *record, GsQueueRecord *queueWriteStart) {
    QUEUE_COUNT += ((unsigned int) record - (unsigned int) queueWriteStart) >> 4;
}

/* Builds the packets of the queued-cost span and the per-row ticks into the direct queue, submits them, then draws the row markers and name strings and the cost-end marker. */
void esEnGaugeSubmitRows(void) {
    GsQueueRecord *record;
    GsQueueRecord *queueWriteStart;
    int originX;
    int originY;
    int index;
    int spanEnd;
    int levelY;
    struct EsGaugeBlock *gaugeBlockPlus8;

    originX = (int) gMainGlobals.gaugeX;
    originY = (int) gMainGlobals.gaugeY;
    nmlPacketGsInit();
    spanEnd = gMainGlobals.spanCursorY;
    queueWriteStart = record = queueBegin();
    record->registerValue = GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 0, 0);
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(59, 124, 113, 128, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue =
        GS_SET_XYZ(originX * 16 + 0x7110, gMainGlobals.spanCurrentY * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = 0x0D;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7170, spanEnd * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    if (gMainGlobals.cursorName != 0) {
        gMainGlobals.rowName[gMainGlobals.queuePosition] = gMainGlobals.cursorName;
    }
    /* Stores spanEnd at byte 9688 + queuePosition * 4 of the block; this TU's struct does not name that word. */
    gaugeBlockPlus8 = (struct EsGaugeBlock *) ((char *) &gMainGlobals + 8);
    *(int *) ((char *) gaugeBlockPlus8 + 9680 + gMainGlobals.queuePosition * 4) = spanEnd;
    record->registerValue = GS_SET_PRIM(6, 1, 0, 0, 1, 0, 0, 0, 0);
    record->registerAddress = GS_PRIM;
    record++;
    record->registerValue = GS_SET_RGBAQ(89, 232, 209, 128, 1);
    record->registerAddress = GS_RGBAQ;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7110, gMainGlobals.spanCursorY * 16 + 0x7200, 0xFFFF00);
    record->registerAddress = 0x0D;
    record++;
    record->registerValue = GS_SET_XYZ(originX * 16 + 0x7170, originY * 16 + 0x7E60, 0xFFFF00);
    record->registerAddress = GS_XYZ2;
    record++;
    for (index = 0; index < gMainGlobals.queuePosition; index++) {
        record->registerValue = GS_SET_PRIM(1, 1, 0, 0, 1, 0, 0, 0, 0);
        record->registerAddress = GS_PRIM;
        record++;
        record->registerValue = GS_SET_RGBAQ(89, 232, 209, 128, 1);
        record->registerAddress = GS_RGBAQ;
        record++;
        levelY = gMainGlobals.rowTickY[index] * 16 + 0x7200;
        record->registerValue = GS_SET_XYZ(originX * 16 + 0x70D0, levelY, 0xFFFF00);
        record->registerAddress = 0x0D;
        record++;
        record->registerValue = GS_SET_XYZ(originX * 16 + 0x7230, levelY, 0xFFFF00);
        record->registerAddress = GS_XYZ2;
        record++;
    }
    if (gMainGlobals.cursorCost != 0) {
        record->registerValue = GS_SET_PRIM(1, 1, 0, 0, 1, 0, 0, 0, 0);
        record->registerAddress = GS_PRIM;
        record++;
        record->registerValue = GS_SET_RGBAQ(89, 232, 209, 128, 1);
        record->registerAddress = GS_RGBAQ;
        record++;
        record->registerValue =
            GS_SET_XYZ(originX * 16 + 0x70D0, gMainGlobals.spanCursorY * 16 + 0x7200, 0xFFFF00);
        record->registerAddress = 0x0D;
        record++;
        record->registerValue =
            GS_SET_XYZ(originX * 16 + 0x7230, gMainGlobals.spanCursorY * 16 + 0x7200, 0xFFFF00);
        record->registerAddress = GS_XYZ2;
        record++;
    }
    queueCommit(record, queueWriteStart);
    xglDirectQueueSubmitRef();
    for (index = 0; index < gMainGlobals.queuePosition; index++) {
        njPlaneDrawGlyph((NjPlane *) gMainGlobals.rowPlanes[index], 123, 0);
        njStringDraw((NjString *) gMainGlobals.rowNames[index]);
    }
    if (gMainGlobals.cursorCost != 0) {
        njPlaneDrawGlyph((NjPlane *) gMainGlobals.rowPlanes[gMainGlobals.queuePosition], 126, 0);
        njStringDraw((NjString *) gMainGlobals.rowNames[gMainGlobals.queuePosition]);
        if (gMainGlobals.cursorFadeFrames < 4) {
            njPlaneDrawGlyph((NjPlane *) gMainGlobals.costEndPlane, 126, 0);
        }
    }
}

/* .sdata: the three words the asm functions read and write through their symbols. */
s32 gEsEnGaugeQueuePositionAtSetup = 0;

s32 gPlaneRingStringCounterPrev = 0;

s32 gPlaneRingRowCountPrev = 0;

/* .bss: the buffers of the asm functions (guessed type: the code reads them only through the asm). */
unsigned char gPlaneRingScratchA[192];
unsigned char gPlaneRingScratchB[9068];
unsigned char gRecordWordStorage[10756];

/* .sbss, autobss: the uninitialized data of this file, in address order. */
float gEsEnGaugePhase;



s32 reticleAssignActor(s32);
s32 reticleSetColourSet(s32);

/* Points the reticles at actor: sets the colour set of all reticle records (reticleSetColourSet), then hands the actor to them (reticleAssignActor). Twin of reticlePoint in boostGauge.c. */
void esReticlePoint(s32 actor, s32 colourSet) {
    reticleSetColourSet(colourSet);
    reticleAssignActor(actor);
}

s32 sceneSlotGroupsReset();
s32 damageNumbersReset();

/* Resets the scene groups (sceneSlotGroupsReset, defined in tu362.c), then the plane slots (damageNumbersReset, tu369.c). */
void hudResetSceneGroupsAndDamageNumbers(void) {
    sceneSlotGroupsReset();
    damageNumbersReset();
}

s32 sceneCounterLimitReset();

/* Clears the effect pool counters through sceneCounterLimitReset (tu362.c): counter limit 8, resetCounter 0. */
void effectPoolResetCounters(void) {
    sceneCounterLimitReset();
}

void sceneWordTableStore();
s32 valueTableSet();

/* Stores the leading run of non-zero slot values and clears every slot from the first zero slot on. */
void valueTableStorePrefix(s32 *slotLevels) {
    s32 i;
    s32 runEnded;

    runEnded = 0;
    for (i = 0; i < 12; i++) {
        if (slotLevels[i] != 0 && runEnded == 0) {
            sceneWordTableStore(i, slotLevels[i], 1);
            /* kept: the re-test of the stored slot decides the emitted order. */
            if (slotLevels[i] == 0) {
                valueTableSet(i, 0);
            } else {
                valueTableSet(i, 1);
            }
        } else {
            sceneWordTableStore(i, 0, 1);
            runEnded = 1;
            valueTableSet(i, 0);
        }
    }
}

extern s32 gPendingCounterValue[];
s32 counterSet(void);

/* Stores pendingCounterValue in word 0 of gPendingCounterValue, then calls counterSet (tu362.c) with no arguments: it takes the value still in $a0. */
void pendingValueCommit(s32 pendingCounterValue) {
    gPendingCounterValue[0] = pendingCounterValue;
    counterSet();
}

s32 valueTableSet(void);

/* Forwards its two arguments, unchanged, to valueTableSet (tu362.c). */
void slotEntryClear(void) {
    valueTableSet();
}

s32 sceneRecordsFill();

/* Forwards its arguments, unchanged, to sceneRecordsFill (tu362.c). */
void recordListFlush(void) {
    sceneRecordsFill();
}

s32 hitReadoutStart();

/* Starts a new hit readout: calls hitReadoutStart (tu373.c), which shows the total row and restarts its counter. */
void hitReadoutShowTotal(void) {
    hitReadoutStart();
}

s32 damageNumberSubmit();

/* Submits a damage number (actor, amount, mark bits) in style 0 through damageNumberSubmit (tu369.c). */
void damageNumberSubmitPlain(s32 id, s32 submitValue, s32 submitFlags) {
    damageNumberSubmit(id, submitValue, 0, submitFlags);
}

/* Submits a damage number (actor, amount, mark bits) in style 2 (teal) through damageNumberSubmit (tu369.c). */
void damageNumberSubmitTeal(s32 id, s32 submitValue, s32 submitFlags) {
    damageNumberSubmit(id, submitValue, 2, submitFlags);
}

s32 hitReadoutPairDigitsSet();

/* Feeds the pair row of the hit readout: calls hitReadoutPairDigitsSet (tu373.c) with no arguments, so it receives the caller's $a0 and $a1 (the two numbers) unchanged. */
void hitReadoutSetPair(void) {
    hitReadoutPairDigitsSet();
}

s32 hitReadoutTotalDigitsSet();

/* Updates the hit readout in its E.S. layout: the arguments are the total, the count and the colour kind, passed to hitReadoutTotalDigitsSet (tu373.c) with layout 1. */
void hitReadoutSetTotal(s32 id, s32 submitValue, s32 submitFlags) {
    hitReadoutTotalDigitsSet(id, submitValue, 1, submitFlags);
}

s32 hitReadoutReset();

/* Hides the hit readout and clears its digits through hitReadoutReset. */
void hitReadoutHide(void) {
    hitReadoutReset();
}

s32 damageMarkerARegisterActor();

/* Forwards its arguments, unchanged, to damageMarkerARegisterActor (tu362.c). */
void ownerModeRequest(void) {
    damageMarkerARegisterActor();
}

/* .bss: one 32-byte block. Word 0 is the pending counter value; tu401's asm reads word 1 as gPublishMaskStorage and
   words 3..7 as gPublishedCountStorage (inner labels of this block). */
s32 gPendingCounterValue[8];
