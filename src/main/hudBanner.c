#include "common.h"
#include "main/xc_decode.h"

#include "shared.h"
#include "main/njPlane.h"
typedef signed char s8;

typedef int s32;

typedef unsigned char u8;

typedef float f32;

/* State of the start bonus banner that slides in at the start of a battle: its two endpoints, frame counters, icon number
   (the glyph 0x35 + iconNumber) and phase (which message is shown). */
typedef struct BannerState {
    /* 0x00 */ f32 fromX;
    /* 0x04 */ f32 fromY;
    /* 0x08 */ u8 unk_08[0x8];
    /* 0x10 */ f32 toX;
    /* 0x14 */ f32 toY;
    /* 0x18 */ s32 slideStepCount;
    /* 0x1C */ s32 fadeLevel;
    /* 0x20 */ s32 enabled;
    /* 0x24 */ s8 iconNumber;
    /* 0x25 */ s8 phase;
} BannerState;

extern unsigned char gBannerStateArea[];

#define gBannerState (*(BannerState *) &gBannerStateArea)

/* Clears the whole banner state: both endpoints, the slide and fade counters, the enabled flag, the phase
 * and the icon number. */
void bannerStateClear(void) {
    gBannerState.fromX = 0;
    gBannerState.fromY = 0;
    gBannerState.slideStepCount = 0;
    gBannerState.fadeLevel = 0;
    gBannerState.enabled = 0;
    gBannerState.phase = 0;
    gBannerState.iconNumber = 0;
}

/* Starts the banner: enables it and restarts its slide step and fade counters. */
void bannerStart(void)
{
    gBannerState.slideStepCount = 0;
    gBannerState.fadeLevel = 0;
    gBannerState.enabled = 1;
}

/* Stops the banner: slide step and fade go to zero and enabled is cleared. */
void bannerStop(void)
{
    gBannerState.slideStepCount = 0;
    gBannerState.fadeLevel = 0;
    gBannerState.enabled = 0;
}

extern s8 gBannerPhaseBytes[];

/* Stores sceneStage as the banner phase (gBannerPhaseBytes[0]): 0 shows message 74, anything else message 75. */
void bannerSetPhase(s8 sceneStage) {
    gBannerPhaseBytes[0] = sceneStage;
}

extern s8 gBannerIcon[];

/* Stores sceneLinkSetting as the banner icon number (gBannerIcon[0]; the glyph drawn is 0x35 + this number). */
void bannerSetIcon(s8 sceneLinkSetting) {
    gBannerIcon[0] = sceneLinkSetting;
}

/* Banner slide: while enabled, slideStepCount counts up; for the first 4 steps the endpoints move toward the
 * positions in gBannerPositionTable, and the link disables itself after 0x1F steps. */
extern s32 gBannerPositionTable[8];

void bannerSlideUpdate(void) {
    s32 slideStep;
    s32 columnOffset;

    if (gBannerState.enabled == 0) {
        return;
    }
    slideStep = gBannerState.slideStepCount + 1;
    gBannerState.slideStepCount = slideStep;
    if (slideStep < 5) {
        gBannerState.fadeLevel = slideStep << 5;
        columnOffset = (4 - slideStep) * 10;
        gBannerState.fromX = (f32) (gBannerPositionTable[0] + columnOffset);
        gBannerState.toX = (f32) (gBannerPositionTable[2] + columnOffset);
        gBannerState.fromY = (f32) gBannerPositionTable[1];
        gBannerState.toY = (f32) gBannerPositionTable[3];
    }
    if (gBannerState.slideStepCount >= 0x1F) {
        gBannerState.enabled = 0;
        return;
    }
}

typedef long long s64;

void njPlaneInit(NjPlane *plane);
void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetMode(NjPlane *plane, s32 mode);
void njPlaneSetTintWord(NjPlane *plane, u64 value);
void njPlaneDrawGlyph(NjPlane *plane, s32 id, s32 flags);
s32 njPlaneDrawTextRecordRight(s32 *packetWords);
s32 stringTableGet(s32 id);
void fontQueueRectTwoColors(u16 *rect, s32 x, s32 y, s32 color);

typedef struct BannerFrame {
    s32 packetWords[12];
    NjPlane plane;
    u8 planeMatrix[0x40];
    u16 rect[4];
} BannerFrame;

/* Scene x to the screen x of a banner rect: 16 units per pixel plus the 0x6FF8 origin. */
static __inline__ s32 bannerScreenX(s32 x) {
    return x * 16 + 0x6FF8;
}

/* Scene y to the screen y of a banner rect: 16 units per pixel plus the 0x71F8 origin. */
static __inline__ s32 bannerScreenY(s32 y) {
    y <<= 4;
    y += 0x71F8;
    return y;
}

/* Draws the banner while enabled: two font rects and a GS packet built from the link state; returns 0
 * when the link is disabled, else the packet submit result. */
s32 bannerDraw(void) {
    BannerFrame frame;
    s32 drawStatus;
    s32 halfFadeWord;
    u16 *positionHalfwords;

    drawStatus = gBannerState.enabled;
    /* kept: the do/while(0) with break keeps the early-exit order. */
    do {
        if (drawStatus == 0) {
            break;
        }
        njPlaneInit(&frame.plane);
        njPlaneSetOffset(&frame.plane, gBannerState.fromX + 10.0f, gBannerState.fromY);
        njPlaneSetMode(&frame.plane, 2);
        njPlaneSetTintWord(&frame.plane, ((s64) gBannerState.fadeLevel << 0x18) | 0x545934);
        halfFadeWord = (gBannerState.fadeLevel / 2) << 0x18;
        frame.rect[1] = bannerScreenY((s32) gBannerState.toY);
        frame.rect[0] = bannerScreenX((s32) gBannerState.toX);
        frame.rect[2] = bannerScreenX((s32) gBannerState.toX + 64);
        positionHalfwords = (u16 *) gBannerPositionTable;
        frame.rect[3] = bannerScreenY(positionHalfwords[10] + (s32) gBannerState.toY);
        fontQueueRectTwoColors(frame.rect, 0, halfFadeWord, 0x101);
        frame.rect[0] = bannerScreenX((s32) gBannerState.toX + 64);
        frame.rect[2] = bannerScreenX(positionHalfwords[8] + (s32) gBannerState.toX);
        fontQueueRectTwoColors(frame.rect, halfFadeWord, halfFadeWord, 0x101);
        *(f32 *) &frame.packetWords[5] = 45.0f;
        *(f32 *) &frame.packetWords[6] = 46.0f;
        *(f32 *) &frame.packetWords[7] = 86.0f;
        *(f32 *) &frame.packetWords[8] = (f32) gBannerState.fadeLevel;
        frame.packetWords[0] = (s32) gBannerState.fromX;
        frame.packetWords[1] = (s32) gBannerState.fromY;
        frame.packetWords[3] = 18;
        frame.packetWords[2] = 0;
        if (gBannerState.phase == 0) {
            frame.packetWords[4] = stringTableGet(74);
        } else {
            frame.packetWords[4] = stringTableGet(75);
        }
        njPlaneDrawGlyph(&frame.plane, gBannerState.iconNumber + 0x35, 0);
        drawStatus = njPlaneDrawTextRecordRight(frame.packetWords);
    } while (0);
    return drawStatus;
}

static unsigned char gHudTextTable[1024];
void xglCdWaitQueueDrain();
void xcBlockClear(void *block);

/* Loads the HUD text table: submits the load command (resource key 0x09000005) into gHudTextTable and waits for the read. */
void hudTextLoad(void) {
    XcLoadCommand packet;

    xcBlockClear(&packet);
    packet.key = 0x09000005;
    packet.buffer = gHudTextTable;
    xcLoadFile(&packet);
    xglCdWaitQueueDrain(0, 0, 0);
}

s32 tableGetWord();
s32 tableResolveEntry();

/* Looks up the HUD text of key: finds it in the subtable that word 1 of gHudTextTable points to. */
s32 hudTextLookup(s32 key) {
    s32 subtableOffset;
    subtableOffset = tableGetWord(gHudTextTable, 1);
    return tableResolveEntry(&gHudTextTable[subtableOffset], key);
}

/* Stores x, y and z in the first three floats of vector. */
void vecSetXYZ(f32 *vector, f32 x, f32 y, f32 z) {
    vector[0] = x;
    vector[1] = y;
    vector[2] = z;
}

typedef struct VectorTriple {
    Vector4 vectors[3];
} VectorTriple;

/* Not a banner function: copies three vectors into dstVectors; the copy goes through a local array, which decides the emitted stores. */
void vectorTripleCopy(VectorTriple *dstVectors, Vector4 *firstVector, Vector4 *secondVector, Vector4 *thirdVector) {
    VectorTriple vectors;

    vectors.vectors[0] = *firstVector;
    {
        Vector4 *secondVectorSlot = &vectors.vectors[1];

        *secondVectorSlot = *secondVector;
    }
    /* kept: the empty do/while(0) between the two copies decides the emitted order. */
    do {
    } while (0);
    {
        Vector4 *thirdVectorSlot = &vectors.vectors[2];

        *thirdVectorSlot = *thirdVector;
    }
    dstVectors->vectors[0] = vectors.vectors[0];
    dstVectors->vectors[1] = vectors.vectors[1];
    dstVectors->vectors[2] = vectors.vectors[2];
}

/* .data: gBannerPositionTable holds the banner positions read above; gFallbackBubbleOffsets is read by targetPanelLayout (another TU). */
s32 gBannerPositionTable[8] = {
    462, 200, 296, 200, 216, 22, 0, 0
};

f32 gFallbackBubbleOffsets[4] = {
    0.0f, -70.0f, 0.0f, 0.0f
};