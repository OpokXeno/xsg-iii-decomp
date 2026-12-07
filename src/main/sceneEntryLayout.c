#include "common.h"
#include "shared.h"
#include "main/fontQueue.h"
#include "main/njPlane.h"

typedef int s32;

typedef signed char s8;

s32 actionBannerInit();
s32 actionBannerSetText();
s32 actionBannerSetColour(s32);
s32 actionBannerSetIcon(s32);
void fontQueueRectTwoColors(FontRect *rect, u32 firstColour, u32 secondColour, u32 colourNibbles);
s32 xglFontGetDepthIndex(void);
s32 xglFontGetStateMask(void);
void xglFontSetDepthIndex(s32 colourIndex);

/* Partial view of the global block at gMainGlobals: only the fields layoutDrawCounterBox reads (the counter box number, its position and its fade level). */
typedef struct LayoutBlock {
    u8 unmodeled_0000[0x504C];
    s32 digitValue; /* +0x504C */
    f32 originX;    /* +0x5050 */
    f32 originY;    /* +0x5054 */
    s32 level;      /* +0x5058 */
} LayoutBlock;

extern LayoutBlock gMainGlobals;
void njPlaneInit(NjPlane *plane);
void njPlaneSetLevel(NjPlane *plane, f32 level);
void njPlaneSetMode(NjPlane *plane, s32 mode);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void hudShadowRuleDraw(s32 x, s32 y, s32 colourIndex, s32 level);
void njPlaneDrawDigitsLeft(NjPlane *plane, s32 value, s32 count, s32 unused);
void njPlaneDrawGlyph(NjPlane *plane, s32 glyph, s32 unused);
void njPlaneSetBounds(NjPlane *plane, s32 x, s32 y, s32 width, s32 height);
void njPlaneSetSize(NjPlane *plane, f32 x, f32 y);

/* An NjPlane is followed by an unmodeled 0x40-byte tail in the plane objects (tu369, tu385). */
typedef struct PlaneSlot {
    NjPlane plane;
    u8 unk_80[0x40];
} PlaneSlot;

/* Draws the counter box: a rect and a shadow pair at the origin, a red plane with two digits of digitValue, and a framed glyph plane 18. */
void layoutDrawCounterBox(void) {
    f32 origin[2];
    FontRect rect;
    PlaneSlot digitPlane;
    PlaneSlot framePlane;
    s32 colourIndex;
    s32 stateMask;

    colourIndex = xglFontGetDepthIndex();
    stateMask = xglFontGetStateMask();
    origin[0] = gMainGlobals.originX;
    origin[1] = gMainGlobals.originY;
    xglFontSetDepthIndex(0x00FFFF01);
    rect.left = CELL_GS_X((s32) origin[0]);
    rect.top = CELL_GS_Y((s32) origin[1]);
    rect.right = CELL_GS_X((s32) origin[0] + 65);
    rect.bottom = CELL_GS_Y((s32) origin[1] + 55);
    fontQueueRectTwoColors(&rect, 0, gMainGlobals.level << 24, 0x101);
    hudShadowRuleDraw((s32) (origin[0] + 3.0f), (s32) (origin[1] + 55.0f), 0x3F, gMainGlobals.level);
    njPlaneInit(&digitPlane.plane);
    njPlaneSetTint(&digitPlane.plane, 255.0f, 92.0f, 92.0f);
    njPlaneSetLevel(&digitPlane.plane, (f32) gMainGlobals.level);
    njPlaneSetMode(&digitPlane.plane, 2);
    njPlaneSetOffset(&digitPlane.plane, origin[0] + 50.0f, origin[1] + 27.0f);
    njPlaneDrawDigitsLeft(&digitPlane.plane, gMainGlobals.digitValue, 2, 0);
    njPlaneInit(&framePlane.plane);
    njPlaneSetMode(&framePlane.plane, 16);
    njPlaneSetOffset(&framePlane.plane, origin[0] + 3.0f, origin[1] + 7.0f);
    njPlaneSetSize(&framePlane.plane, 52.0f, 17.0f);
    njPlaneSetBounds(&framePlane.plane, 0, 0, 52, 17);
    njPlaneSetLevel(&framePlane.plane, (f32) gMainGlobals.level);
    njPlaneDrawGlyph(&framePlane.plane, 18, 0);
    fontQueueColorState(stateMask);
    xglFontSetDepthIndex(colourIndex);
}

/* Shows captionText as the caption line: resets the plane block, sets draw flags A and B, then sets the layout text (actionBannerSetText). */
void entryCaptionShow(s32 captionText, s32 entryDrawFlagB, s32 entryDrawFlagA) {
    actionBannerInit();
    actionBannerSetColour(entryDrawFlagA);
    actionBannerSetIcon(entryDrawFlagB);
    actionBannerSetText(captionText);
}

/* Hides the caption line: resets the plane block and sets the layout text to 0. */
void entryCaptionHide(void) {
    actionBannerInit();
    actionBannerSetText(0);
}

s32 unitMarkerBind();

/* Binds the actor passed in $a0 to a label slot (unitMarkerBind, tu374.c); the robo_menu caller passes the actor there. */
void labelSlotBindActor(void) {
    unitMarkerBind();
}

s32 unitMarkersReset();

/* Resets the label slots (unitMarkersReset, tu374.c). */
void entryLabelSlotsReset(void) {
    unitMarkersReset();
}

s32 bannerStart();
s32 bannerSetIcon(s8);

/* Stores iconNumber as the start bonus banner icon (bannerSetIcon, tu375.c), then starts the banner (bannerStart). */
void esBonusBannerShow(s8 iconNumber) {
    bannerSetIcon(iconNumber);
    bannerStart();
}

s32 bannerStop();

/* Ends the banner: clears its state counters (bannerStop, tu375.c). */
void esBonusBannerEnd(void) {
    bannerStop();
}

typedef struct NjTintLevel {
    f32 tint[3];
    f32 level;
} NjTintLevel;

/* Plane text record of njPlaneDrawTextRecord (njPlane.c). */
typedef struct NjTextRecord {
    s32 x;
    s32 y;
    s32 planeMode;
    s32 fontSize;
    const char *text;
    NjTintLevel tintLevel;
} NjTextRecord;

extern s32 gLayoutPointTable[32];
void njPlaneDrawTextRecord(NjTextRecord *textRecordSource);
u8 *hudTextLookup(s32 key);
void xglFontBindAtlas(void);

/* Draws the caption text record (hudTextLookup(49)) over a dark rect at the gLayoutPointTable[30..31] cell. */
void layoutDrawCaptionBox(void) {
    NjTextRecord textRecord;
    NjTintLevel textTint;
    FontRect rect;
    s32 colourIndex;
    s32 stateMask;
    s32 cellX;
    s32 cellY;

    colourIndex = xglFontGetDepthIndex();
    stateMask = xglFontGetStateMask();
    xglFontSetDepthIndex(0x00FFFFF1);
    xglFontBindAtlas();
    textRecord.x = gLayoutPointTable[30] + 10;
    textRecord.y = gLayoutPointTable[31];
    textRecord.planeMode = 0;
    textRecord.fontSize = 18;
    textRecord.text = hudTextLookup(49);
    textTint.tint[0] = 72.0f;
    textTint.tint[1] = 119.0f;
    textTint.tint[2] = 114.0f;
    textTint.level = 128.0f;
    textRecord.tintLevel = textTint;
    cellX = (u16) gLayoutPointTable[30];
    cellY = (u16) gLayoutPointTable[31];
    rect.left = CELL_GS_X(cellX);
    rect.top = CELL_GS_Y(cellY);
    rect.right = CELL_GS_X(cellX + 100);
    rect.bottom = CELL_GS_Y(cellY + 19);
    fontQueueRectTwoColors(&rect, 0x60000000, 0, 0x101);
    njPlaneDrawTextRecord(&textRecord);
    fontQueueColorState(stateMask);
    xglFontSetDepthIndex(colourIndex);
}