#include "common.h"
#include "main/xc_decode.h"

/* .rodata: read by modelViewerCameraInit and modelViewerEnter. */
const float modelViewerTransformFactors[4] = {
    0.0f, 0.200000003f, 7.0f, 1.0f
};

const char modelViewerWallJpgName[16] = "wall.jpg";

#include "main/njString.h"

typedef signed char s8;

typedef int s32;

typedef unsigned int u32;

typedef unsigned char u8;

/* Model key table at gModelViewerKeyTable: rows of five words (model key, motion key, face key, distance factor, base Y); a zero key ends the table. */
extern u32 gModelViewerKeyTable[];

/* Finds the row of the model key table gModelViewerKeyTable whose model key is key; returns the zero-key terminator row when none matches. */
u32 *modelViewerFindKeyRow(s32 key) {
    s32 row = 0;

    while (gModelViewerKeyTable[row * 5] != 0 && key != gModelViewerKeyTable[row * 5]) {
        row++;
    }
    return &gModelViewerKeyTable[row * 5];
}

extern unsigned int gModelViewerFaceModels[];

/* Returns 1 when id is in gModelViewerFaceModels, the zero-terminated list of the models that have their own face motion. */
int modelViewerHasFaceMotion(unsigned int id) {
    int found;
    int index;

    found = 0;
    for (index = 0; gModelViewerFaceModels[index] != 0; index++) {
        if (id == gModelViewerFaceModels[index]) {
            found = 1;
            break;
        }
    }
    return found;
}

/* Layout of the list cursor of listCursor.c (counter with a [start, end) range). */
typedef struct ListCursor {
    /* 0x00 */ s32 unk_00;
    /* 0x04 */ s32 counter;
    /* 0x08 */ s32 counter_last;
    /* 0x0C */ s32 range_start;
    /* 0x10 */ s32 range_end;
    /* 0x14 */ s32 range_last;
    /* 0x18 */ s32 counter_saved;
    /* 0x1C */ s32 flag_a;
    /* 0x20 */ s32 flag_b;
    /* 0x24 */ s8 flag_c;
} ListCursor;

/* State block of the model viewer at gModelViewerStateBlock; only the offsets this file touches are named. kept: the macros keep each access on its original symbol. */
#define offsetof(type, field) ((u32) &((type *) 0)->field)
#define CONTAINER_OF(member, type, field) ((type *) ((member) - offsetof(type, field)))
#include "main/xgl_2.h"

/* Argument block handed to xglJpegLoadDecode (at ModelViewerState +0x17B0, 0x678 bytes with ModelViewerState.unk_1E10); the active camera
 * pointer and its saved copy live inside it. */
typedef struct ModelViewerObjectBlock {
    /* 0x000 */ const char *fileName; /* "wall.jpg" (modelViewerWallJpgName) */
    /* 0x004 */ s32 loadFlags;
    /* 0x008 */ s32 pooledBuffer; /* poolBlockAlloc(0xE0000) */
    /* 0x00C */ s32 bufferSize;
    /* 0x010 */ s32 frameCount;
    /* 0x014 */ u8 unk_014[0xC];
    /* 0x020 */ XglCamera *activeCamera;
    /* 0x024 */ u8 unk_024[0xC];
    /* 0x030 */ Vector4 objectVector;
    /* 0x040 */ f32 objectScaledY;
    /* 0x044 */ f32 objectScaledX;
    /* 0x048 */ u8 unk_048[0x4];
    /* 0x04C */ f32 objectScaledZ;
    /* 0x050 */ f32 objectDistance;
    /* 0x054 */ u8 unk_054[0xC];
    /* 0x060 */ XglCamera savedCamera;
} ModelViewerObjectBlock;

typedef struct ModelViewerState {
    /* 0x0000 */ u8 unk_0000[0x1206];
    /* 0x1206 */ s16 unk_1206;
    /* 0x1208 */ u8 unk_1208[0x8];
    /* 0x1210 */ ListCursor modelCursor;
    /* 0x1238 */ s32 modelCursorEnd;
    /* 0x123C */ s32 slotColumn;
    /* 0x1240 */ s32 modelCursorStart;
    /* 0x1244 */ u8 unk_1244[0x24];
    /* 0x1268 */ s32 modelCursorCount;
    /* 0x126C */ s32 slotRow;
    /* 0x1270 */ s32 listEntries[0x134];
    /* 0x1740 */ s32 textFileHandle;
    /* 0x1744 */ s32 flag1744;
    /* 0x1748 */ u8 unk_1748[0x8];
    /* 0x1750 */ s32 modelActor;
    /* 0x1754 */ s32 buffer1754;
    /* 0x1758 */ s32 buffer1758;
    /* 0x175C */ s32 effectResource;
    /* 0x1760 */ s32 buffer1760;
    /* 0x1764 */ s32 slotRowWord;
    /* 0x1768 */ s32 motionKey;
    /* 0x176C */ s32 faceKey;
    /* 0x1770 */ s32 motionRequested;
    /* 0x1774 */ s32 motionApplied;
    /* 0x1778 */ s32 motionStep;
    /* 0x177C */ u8 unk_177C[0x4];
    /* 0x1780 */ DoublewordVector4 bounds;
    /* 0x1790 */ float modelHeight;
    /* 0x1794 */ float modelOffset;
    /* 0x1798 */ float modelBaseY;
    /* 0x179C */ s32 flag179C;
    /* 0x17A0 */ s32 buffer17A0;
    /* 0x17A4 */ u8 unk_17A4[0xC];
    /* 0x17B0 */ ModelViewerObjectBlock objectBlock; /* gModelViewerObjectBlockData (0x678 bytes with the next field) */
    /* 0x1E10 */ XcLoadCommand loadCommand;
    /* 0x1E28 */ s32 loadStage;
    /* 0x1E2C */ s32 started;
    /* 0x1E30 */ s32 ready;
    /* 0x1E34 */ f32 scaleRatio;
    /* 0x1E38 */ u8 unk_1E38[0x8];
    /* 0x1E40 */ f32 transformZ0;
    /* 0x1E44 */ f32 transformZ1;
    /* 0x1E48 */ f32 transformZ2;
    /* 0x1E4C */ u8 unk_1E4C[0x4];
    /* 0x1E50 */ s32 savedArg;
} ModelViewerState;

/* The model actor read as the stage actor it points to (the pointer-typed view of ModelViewerState.modelActor). */
typedef struct ModelViewerActorView {
    /* 0x0000 */ u8 unk_0000[0x1750];
    /* 0x1750 */ struct XenoActor *modelActor;
} ModelViewerActorView;

#define gModelViewerActor (((ModelViewerActorView *) gModelViewerStateBlock)->modelActor)

/* Owner pointer of a source object (the owner is the model viewer state block). */
typedef struct ModelLoadSource {
    /* 0x00 */ u8 unk_00[0x10];
    /* 0x10 */ ModelViewerState *owner;
} ModelLoadSource;

#define gModelViewerState (*(ModelViewerState *) gModelViewerStateBlock)
#define gModelViewerObjectState (*CONTAINER_OF(gModelViewerObjectBlockData, ModelViewerState, objectBlock))
#define gModelViewerProgressState (*CONTAINER_OF(gModelViewerModelCursorStorage, ModelViewerState, modelCursor))
#define gModelViewerStatus (gModelViewerStatusWords[0])
#define gGameLoopFlags (gGameLoopRuntimeStorage[0])
#define gVmHandle (gVmHandleStorage[0])
#define gModelViewerFlagC (gModelViewerFlagCStorage[0])
#define gModelViewerTitlesFlag (gModelViewerTitlesFlagWords[0])
#define gModelViewerSecondaryFlag (gModelViewerSecondaryFlagSlot[0])

extern s32 gModelViewerStatusWords[];
extern s32 gModelViewerFlagCStorage[];
extern s32 gModelViewerTitlesFlagWords[];
extern s32 gModelViewerSecondaryFlagSlot[];
extern s32 gGameLoopRuntimeStorage[];
extern s32 gVmHandleStorage[];

/* Returns the model viewer status word. */
s32 modelViewerStatusGet(void) {
    return gModelViewerStatus;
}

#include "main/runtime.h"

/* Resets the model viewer state block, loads MVtext.bin, starts the wall.jpg JPEG decode and rebuilds the slot grid. */
s32 modelViewerEnter(s32 savedArg) {
    extern s32 poolBlockAlloc(s32);
    extern void modelViewerTextFileOpen(void);
    extern void modelViewerBuffersAlloc(void);
    extern void xglJpegLoadDecode(void *block);
    extern void modelViewerRecordsCount(void);
    extern s32 modelViewerBuildLists(void);
    extern u8 gModelViewerStateBlock[];

    memset(gModelViewerStateBlock, 0, 0x1E60);
    gGameLoopFlags = gGameLoopFlags & ~0x400;
    modelViewerTextFileOpen();
    memset(&gModelViewerState.modelActor, 0, 0x60);
    modelViewerBuffersAlloc();
    gModelViewerState.objectBlock.bufferSize = 0x200;
    gModelViewerState.objectBlock.frameCount = 0x1C0;
    gModelViewerState.objectBlock.fileName = modelViewerWallJpgName;
    gModelViewerState.objectBlock.loadFlags = 0x900000C;
    gModelViewerState.objectBlock.pooledBuffer = poolBlockAlloc(0xE0000);
    xglJpegLoadDecode(&gModelViewerState.objectBlock);
    gModelViewerState.flag1744 = 0;
    modelViewerRecordsCount();
    gModelViewerState.savedArg = savedArg;
    return modelViewerBuildLists();
}

void modelViewerTextFileClose(void);
void modelViewerBuffersFree(void);
void poolBlockWalkReport();

/* Sets the 0x400 VM flag, frees MVtext.bin, frees the model viewer buffers and the VM handle and reports the pool blocks. */
void modelViewerShutdown(void) {
    extern void poolBlockFree();
    extern void modelViewerTextFileClose();
    extern void modelViewerBuffersFree();
    s32 newVmFlags;

    newVmFlags = gGameLoopFlags | 0x400;
    gGameLoopFlags = newVmFlags;
    modelViewerTextFileClose();
    modelViewerBuffersFree();
    poolBlockFree(gVmHandle);
    poolBlockWalkReport();
}

extern u8 gModelViewerStateBlock[];
extern unsigned char gModelViewerObjectBlockData[];
void xglCdWaitQueueDrain();
void xcBlockClear(void *block);

/* Allocates the 0xC800-byte MVtext.bin buffer, loads the file with key 0x0900000B into it and waits for the CD queue to drain. */
void modelViewerTextFileOpen(void)
{
    extern s32 poolBlockAlloc();
    XcLoadCommand commandBuffer;
    s32 newTextFileHandle;

    newTextFileHandle = poolBlockAlloc(0xC800);
    gModelViewerState.textFileHandle = newTextFileHandle;
    xcBlockClear(&commandBuffer);
    commandBuffer.buffer = (void *) gModelViewerState.textFileHandle;
    commandBuffer.key = 0x0900000B;
    xcLoadFile(&commandBuffer);
    xglCdWaitQueueDrain(0, 0, 0);
}

/* Frees the MVtext.bin buffer when one is loaded and clears the text file handle. */
void modelViewerTextFileClose(void)
{
    extern s32 poolBlockFree();

    if (gModelViewerState.textFileHandle != 0)
    {
        poolBlockFree(gModelViewerState.textFileHandle);
    }
    gModelViewerState.textFileHandle = 0;
}

s32 tableGetWord(s32 table, s32 index);
void modelViewerRecordsCount(void);

/* Counts the MVD (model) records of each of the three model lists into listEntries[300..302]. */
void modelViewerRecordsCount(void) {
    s32 tableEntry;
    s32 tableOffset;
    s32 recordCount;
    s8 *mvdRecord;

    for (tableEntry = 0; tableEntry < 3; tableEntry++) {
        tableOffset = tableGetWord(gModelViewerState.textFileHandle, tableEntry * 2 + 1);
        recordCount = 0;
        mvdRecord = (s8 *) (gModelViewerState.textFileHandle + tableOffset);
        for (;;) {
            if (mvdRecord[0] != 'M') {
                break;
            }
            if (mvdRecord[1] != 'V') {
                break;
            }
            if (mvdRecord[2] == 'D') {
                recordCount++;
                mvdRecord += 48;
            } else {
                mvdRecord += 48;
                break;
            }
        }
        gModelViewerState.listEntries[300 + tableEntry] = recordCount;
    }
}

s32 tableResolveEntry(s32 target, s32 arg);

/* Reads MVD record recordIndex of the model list row into the nine slotRowWords; returns 0 when the record is not MVD. */
s32 modelViewerRecordRead(s32 *slotRowWords, s32 row, s32 recordIndex) {
    s32 tableBase;
    s32 stride;
    s8 *mvdRecord;

    if (gModelViewerState.textFileHandle == 0) {
        return 0;
    }
    if (recordIndex < 0) {
        return 0;
    }
    tableBase = gModelViewerState.textFileHandle + tableGetWord(gModelViewerState.textFileHandle, row * 2 + 1);
    mvdRecord = (s8 *) (48 * recordIndex + tableBase);
    ((s8 *) slotRowWords)[0] = mvdRecord[0];
    ((s8 *) slotRowWords)[1] = mvdRecord[1];
    ((s8 *) slotRowWords)[2] = mvdRecord[2];
    ((s8 *) slotRowWords)[3] = mvdRecord[3];
    if ((*slotRowWords & 0xFFFFFF) != 0x44564D) {
        return 0;
    }
    /* kept: recordIndex is reused as the word index; the reuse decides the emitted order. */
    recordIndex = recordIndex * 12;
    stride = recordIndex;
    recordIndex = stride + 1;
    slotRowWords[1] = tableGetWord(tableBase, recordIndex++);
    slotRowWords[2] = tableGetWord(tableBase, recordIndex++);
    slotRowWords[3] = tableResolveEntry(tableBase, recordIndex++);
    slotRowWords[5] = tableResolveEntry(tableBase, recordIndex++);
    slotRowWords[6] = tableGetWord(tableBase, recordIndex++);
    slotRowWords[4] = tableGetWord(tableBase, recordIndex++);
    slotRowWords[7] = tableGetWord(tableBase, recordIndex++);
    slotRowWords[8] = tableGetWord(tableBase, recordIndex);
    return 1;
}

/* Looks up text lookupIndex in the text table named by word 7 of MVtext.bin; returns 0 when MVtext.bin is not loaded. */
s32 modelViewerTextGet(s32 lookupIndex) {
    s32 tableOffset;

    if (gModelViewerState.textFileHandle == 0) {
        return 0;
    }
    tableOffset = tableGetWord(gModelViewerState.textFileHandle, 7);
    return tableResolveEntry(gModelViewerState.textFileHandle + tableOffset, lookupIndex);
}

extern s32 modelViewerLastListRow;
extern u8 gModelViewerModelCursorStorage[];
void listCursorSet(ListCursor *counter, s32 a, s32 b, s32 c);

/* Sets the current slot row; when it changes, clears the 15 slot texts and resets the model cursor. */
void modelViewerListSet(s32 row) {
    s32 slotIndex;

    gModelViewerState.slotRow = row;
    if (modelViewerLastListRow != row) {
        for (slotIndex = 0; slotIndex < 15; slotIndex++) {
            njStringSetLineText((NjString *) &gModelViewerStateBlock[0x100 * (slotIndex + 1)], 0);
        }
        listCursorSet((ListCursor *) gModelViewerModelCursorStorage, 0, 0, 15);
    }
    modelViewerLastListRow = gModelViewerState.slotRow;
}

/* Sets up the two plane hosts of the model viewer: the list plane of 15 slot texts at gModelViewerStateBlock, and the side plane
 * at gModelViewerSidePlaneBlock with the model cursor and its title text. */
void modelViewerPlanesSetup(void) {
    extern void linedPanelInit(void *plane);
    extern void linedPanelSetTitle(void *plane, s32 handle);
    extern void linedPanelSetLastRow(void *plane, s32 value);
    extern void linedPanelSetWidth(void *plane, f32 level);
    extern void linedPanelSetOffset(void *plane, f32 x, f32 y);
    extern void linedPanelSetMargin(void *plane, s32 value);
    extern void linedPanelSetRowSpacing(void *plane, s32 value);
    extern void listFrameSetPosition(void *plane, f32 x, f32 y);
    extern s32 modelViewerTextGet(s32 arg);
    extern void njStringReset(s32 string);
    extern void njStringResetWindow(s32 string);
    extern void listCursorClear(ListCursor * counter);
    extern void listCursorSetWrapMode(ListCursor * counter, s32 value);
    extern void listCursorSet(ListCursor * counter, s32 minValue, s32 maxValue, s32 lastIndex);
    extern void listCursorSetButtonPair(ListCursor * counter, s32 value);
    extern void listCursorSetPageJumpSource(ListCursor * counter, s32 value);
    extern void listCursorSetWindowStart(ListCursor * counter, s32 start);
    extern void listCursorSetRow(ListCursor * counter, s32 end);
    extern void sineWavesReset(void);
    extern f32 modelViewerLayout[];
    extern s32 gModelViewerSidePlaneBlock[];
    extern void njStringResetWindow(s32 string);
    u8 *listPlane;
    u8 *slotText;
    u8 *sidePlane;
    u8 *sideText;
    ListCursor *sideProgress;
    ModelViewerState *sideState;
    f32 *layout;
    s32 slotIndex;
    s32 yOffset;

    layout = modelViewerLayout;
    listPlane = gModelViewerStateBlock;
    slotText = listPlane + 0x100;
    linedPanelInit(listPlane);
    linedPanelSetTitle(listPlane, modelViewerTextGet(0));
    linedPanelSetLastRow(listPlane, 0xF);
    linedPanelSetWidth(listPlane, 290.0f);
    linedPanelSetOffset(listPlane, layout[0], layout[1]);
    linedPanelSetMargin(listPlane, 0x10);
    linedPanelSetRowSpacing(listPlane, 0x16);
    listFrameSetPosition(listPlane, 14.0f, 4.0f);
    yOffset = 0;
    for (slotIndex = 0xE; slotIndex >= 0; slotIndex--) {
        njStringReset((s32) slotText);
        njStringSetPosition((NjString *) slotText, modelViewerLayout[4], modelViewerLayout[5] + (f32) yOffset);
        yOffset += 0x16;
        njStringSetFlags((NjString *) slotText, 0xC);
        njStringSetZoom((NjString *) slotText, 0xF, 0xF);
        slotText += 0x100;
    }
    sidePlane = (u8 *) gModelViewerSidePlaneBlock;
    sideText = sidePlane + 0x100;
    sideProgress = (ListCursor *) (sidePlane + 0x210);
    sideState = (ModelViewerState *) (sidePlane - 0x1000);
    linedPanelInit(sidePlane);
    linedPanelSetTitle(sidePlane, modelViewerTextGet(1));
    linedPanelSetLastRow(sidePlane, 7);
    linedPanelSetWidth(sidePlane, 172.0f);
    linedPanelSetOffset(sidePlane, modelViewerLayout[6], modelViewerLayout[7]);
    linedPanelSetMargin(sidePlane, 0x10);
    linedPanelSetRowSpacing(sidePlane, 0x16);
    listFrameSetPosition(sidePlane, 9.0f, 4.0f);
    njStringResetWindow((s32) sideText);
    njStringSetPositionB((NjString *) sideText, modelViewerLayout[8], modelViewerLayout[9]);
    njStringSetZoomB((NjString *) sideText, 0xD, 0xD);
    njStringSetFlagsB((NjString *) sideText, 0x64);
    njStringSetColorB((NjString *) sideText, 0xC4, 0xC4, 0xC4);
    njStringSetVisibleLineSpan((NjString *) sideText, 7);
    njStringSetWordFC((NjString *) sideText, 0x9D);
    listCursorClear(sideProgress);
    listCursorSetWrapMode(sideProgress, 2);
    listCursorSet(sideProgress, 0, 0, 0xF);
    listCursorSetButtonPair(sideProgress, 0);
    listCursorSetPageJumpSource(sideProgress, 1);
    listCursorSetWindowStart(sideProgress, sideState->modelCursorStart);
    listCursorSetRow(sideProgress, sideState->modelCursorEnd);
    sineWavesReset();
    sideState->slotRow = 0;
}

#include "main/listCursor.h"

extern unsigned char gModelViewerModelCursorStorage[];

#define gModelViewerModelCursor (*(ListCursor *) gModelViewerModelCursorStorage)

/* Clears the model cursor (start and end) to zero. */
void modelViewerCursorReset(void) {
    listCursorSetWindowStart(&gModelViewerModelCursor, 0);
    listCursorSetRow(&gModelViewerModelCursor, 0);
}

/* Refreshes the model cursor for the current slot row, then sets the list texts from the slot grid rows. */
void modelViewerListRefresh(void) {
    extern void listCursorSetWindowSize(ListCursor * counter, s32 value);
    extern void listCursorSetItemCount(ListCursor * counter, s32 index);
    extern void listCursorUpdate(ListCursor * counter);
    extern s32 listCursorGetRow(ListCursor * counter);
    extern void listFrameSetPlane(u8 * plane);
    s32 slotRowWords[9];
    s32 *rowSlot;
    s32 *rowSlotAfter;
    ListCursor *progress;
    ModelViewerState *viewerState;
    s32 i;

    viewerState = (ModelViewerState *) gModelViewerStateBlock;
    rowSlot = (s32 *) (gModelViewerStateBlock + 0xC) + gModelViewerState.slotRow;
    if (*(s32 *) ((u8 *) rowSlot + 0x1720) < 0xF) {
        listCursorSetWindowSize(&viewerState->modelCursor, *(s32 *) ((u8 *) rowSlot + 0x1720));
    }
    progress = &viewerState->modelCursor;
    rowSlotAfter = (s32 *) (gModelViewerStateBlock + 0xC) + gModelViewerState.slotRow;
    i = 0;
    listCursorSetItemCount(progress, *(s32 *) ((u8 *) rowSlotAfter + 0x1720));
    listCursorUpdate(progress);
    gModelViewerState.slotColumn = listCursorGetPosition(progress);
    gModelViewerState.modelCursorEnd = listCursorGetRow(progress);
    gModelViewerState.modelCursorStart = listCursorGetWindowStart(progress);
    for (; i < 0xF; i++) {
        if (modelViewerRecordRead(
                slotRowWords, gModelViewerState.slotRow,
                gModelViewerState.listEntries[100 * gModelViewerState.slotRow + (gModelViewerState.modelCursorStart + i)]) !=
            0) {
            njStringSetLineText((NjString *) &gModelViewerStateBlock[0x100 * (i + 1)], slotRowWords[3]);
            if (i == gModelViewerState.modelCursorEnd) {
                njStringSetColor((NjString *) &gModelViewerStateBlock[0x100 * (i + 1)], 0xBA, 0xF7, 0xEC);
                gModelViewerState.unk_1206 = -1;
                njStringSetText((NjString *) ((u8 *) &gModelViewerState + 0x1100), (u8 *) slotRowWords[5]);
                gModelViewerState.listEntries[307] = slotRowWords[3];
                gModelViewerState.listEntries[306] = slotRowWords[2];
            } else {
                njStringSetColor((NjString *) &gModelViewerStateBlock[0x100 * (i + 1)], 0x65, 0x65, 0x65);
            }
        }
    }
    listFrameSetPlane(gModelViewerStateBlock);
    listFrameSetPlane(gModelViewerStateBlock + 0x1000);
}

/* Converts a grid value to the font coordinate: 16 units per cell, offset 0x6FF8. */
static __inline__ s32 fontCoord(s32 value) {
    return value * 16 + 0x6FF8;
}

/* Draws the model viewer: the list plane, the progress bar and the side panel. */
void modelViewerDraw(void) {
    extern f32 modelViewerLayout[];
    extern s32 gModelViewerSidePlaneBlock[];
    extern void listFrameDraw(void *plane);
    extern s32 listCursorGetRow(ListCursor * counter);
    extern s32 xglFontGetDepthIndex(void);
    extern s32 fontQueueDepthTest(s32 arg);
    extern void xglFontSetDepthIndex(s32 index);
    extern s32 sineWaveMidGet(void);
    extern void fontQueueRectTwoColors(s16 * rect, s32 colorA, s32 colorB, s32 flags);
    extern void njStringDraw(s32 slotText);
    extern void njStringDrawWindow(s32 slotText);
    extern void scrollBarDraw(s16 * rect, s32 slotValue, s32 count, s32 start);
    extern void xglFontFlush(void);
    u8 *listPlane;
    u8 *slotText;
    u8 *sidePlane;
    f32 *layout;
    s16 rect[4];
    s16 sideRect[4];
    s32 savedColorIndex;
    s32 textX;
    s32 textY;
    s32 progressEnd;
    s32 rowY;
    s32 i;

    listPlane = gModelViewerStateBlock;
    listFrameDraw(listPlane);
    progressEnd = listCursorGetRow(&gModelViewerState.modelCursor);
    slotText = listPlane + 0x100;
    layout = modelViewerLayout;
    savedColorIndex = xglFontGetDepthIndex();
    fontQueueDepthTest(0);
    textX = (s32) layout[0];
    textY = (s32) layout[5];
    rect[0] = fontCoord(textX);
    rowY = textY + 22 * progressEnd;
    rect[1] = fontCoord(rowY + 32);
    rect[2] = fontCoord(textX + 80);
    rect[3] = fontCoord(rowY + 54);
    xglFontSetDepthIndex(0x00FFFFF0);
    fontQueueRectTwoColors(
        rect, 0xE3FF5F, (s32) ((long long) ((((u32) sineWaveMidGet() >> 1) & 0xFF) + 42) << 24 | 0xE3FF5F),
        257);
    rect[0] = fontCoord((s32) layout[0] + 80);
    rect[2] = fontCoord((s32) layout[0] + 290);
    fontQueueRectTwoColors(
        rect, (s32) ((long long) ((((u32) sineWaveMidGet() >> 1) & 0xFF) + 42) << 24 | 0xE3FF5F), 0xE3FF5F,
        257);
    xglFontSetDepthIndex(savedColorIndex);
    for (i = 14; i >= 0; i--) {
        njStringDraw((s32) slotText);
        slotText += 0x100;
    }
    sidePlane = (u8 *) gModelViewerSidePlaneBlock;
    listFrameDraw(sidePlane);
    njStringDrawWindow((s32) (sidePlane + 0x100));
    sideRect[0] = fontCoord((s32) modelViewerLayout[10]);
    sideRect[1] = fontCoord((s32) modelViewerLayout[11] + 32);
    sideRect[2] = fontCoord((s32) modelViewerLayout[10] + 16);
    sideRect[3] = fontCoord((s32) modelViewerLayout[11] + 394);
    scrollBarDraw(sideRect, *(s32 *) (sidePlane + 0x72C + 4 * ((ModelViewerState *) (sidePlane - 0x1000))->slotRow), 15,
                  ((ModelViewerState *) (sidePlane - 0x1000))->modelCursorStart);
    xglFontFlush();
}

/* Does nothing. */
void modelViewerNoop(void) {

}

s32 sefResetEffectSystem();
s32 sefSetSceneMode(s32);
s32 XenoActorAlloc();
void listCursorSetButtonPair(ListCursor *counter, s32 value);
void listCursorSetPageJumpSource(ListCursor *counter, s32 value);
s32 modelViewerRecordRead(s32 *slotRowWords, s32 row, s32 recordIndex);
void modelViewerModelLoad(void);
s32 modelViewerCameraSave(void);

/* Initializes the model viewer state: allocates the model actor, marks it ready, saves the camera, reads the MVD record of the current slot, loads the slot resources, sets the model cursor words and the scene mode 2. */
void modelViewerShowInit(void)
{
    extern s32 modelViewerCameraInit();
    s32 slotRowWords[0xC];

    gModelViewerState.modelActor = XenoActorAlloc();
    gModelViewerState.ready = 1;
    gModelViewerState.loadStage = 0;
    modelViewerCameraSave();
    modelViewerCameraInit();
    modelViewerRecordRead(&slotRowWords[0], gModelViewerState.slotRow,
                  gModelViewerState.listEntries[gModelViewerState.slotRow * 0x64 + gModelViewerState.slotColumn]);
    gModelViewerState.slotRowWord = slotRowWords[4];
    modelViewerModelLoad();
    listCursorSetButtonPair(&gModelViewerState.modelCursor, 2);
    listCursorSetPageJumpSource(&gModelViewerState.modelCursor, 0);
    sefResetEffectSystem();
    sefSetSceneMode(2);
}

/* Rebuilds the model actor when the progress count changes, then refreshes the slot grid words. */
void modelViewerActorRefresh(void) {
    extern void listCursorUpdate(ListCursor * counter);
    extern s32 listCursorGetPosition(ListCursor * counter);
    extern void srsReleaseEffectRecordsByResource(s32, s32);
    extern void XenoActorRelease(s32);
    s32 slotRowWords[0xC];
    s32 progressCount;

    listCursorUpdate(&gModelViewerModelCursor);
    progressCount = listCursorGetPosition(&gModelViewerModelCursor);
    if (gModelViewerProgressState.modelCursorCount == progressCount) {
        return;
    }
    srsReleaseEffectRecordsByResource(gModelViewerProgressState.effectResource, 1);
    XenoActorRelease(gModelViewerProgressState.modelActor);
    gModelViewerProgressState.modelActor = XenoActorAlloc();
    progressCount = listCursorGetPosition(&gModelViewerModelCursor);
    modelViewerRecordRead(&slotRowWords[0], gModelViewerProgressState.slotRow,
                  gModelViewerProgressState.listEntries[gModelViewerProgressState.slotRow * 0x64 + progressCount]);
    gModelViewerProgressState.slotRowWord = slotRowWords[4];
    gModelViewerProgressState.listEntries[0x133] = slotRowWords[3];
    gModelViewerProgressState.listEntries[0x132] = slotRowWords[2];
    modelViewerModelLoad();
}

void modelViewerTryStart(void);
s32 pxyEnableFlag8();
s32 pxyEnableFlag800000();
s32 sefFrameUpdate();
s32 XenoActorDisp();
s32 listCursorGetPosition(ListCursor *counter);
s32 listCursorGetWindowStart(ListCursor *counter);
s32 xglImageUploadHalves(u8 *base);
void modelViewerActorRefresh(void);

/* Per-frame refresh: uploads the object block; when started it refreshes the result actor, runs the viewer camera update and the actor draw, otherwise tries to start. Then it copies the progress start, end and count into the progress state. */
void modelViewerRefresh(void)
{
    extern s32 XenoActorDoit();
    extern s32 modelViewerCameraUpdate();
    s32 value;

    xglImageUploadHalves(gModelViewerObjectBlockData);
    value = gModelViewerObjectState.started;
    if (value != 0)
    {
        modelViewerCameraUpdate();
        modelViewerActorRefresh();
        value = gModelViewerObjectState.motionRequested;
        gModelViewerObjectState.motionApplied = value;
        sefFrameUpdate();
        pxyEnableFlag800000();
        pxyEnableFlag8();
        XenoActorDoit();
        XenoActorDisp();
    }
    else
    {
        modelViewerTryStart();
    }
    gModelViewerProgressState.modelCursorStart = listCursorGetWindowStart(&gModelViewerModelCursor);
    gModelViewerProgressState.modelCursorEnd = listCursorGetRow(&gModelViewerModelCursor);
    gModelViewerProgressState.modelCursorCount = listCursorGetPosition(&gModelViewerModelCursor);
}

/* Draws the actor when gModelViewerFlagC is set. */
void modelViewerActorDrawOnFlag(void) {
    if (gModelViewerFlagC != 0) {
        XenoActorDisp();
    }
}

void modelViewerCountersDraw(void);
void modelViewerTitlesDraw(void);

/* Draws the list cursors, and the titles when gModelViewerTitlesFlag is set. */
void modelViewerUpdate(void) {
    modelViewerCountersDraw();
    if (gModelViewerTitlesFlag != 0) {
        modelViewerTitlesDraw();
    }
}

extern s8 gVsyncsPerFrame;
/* Restores the active camera from the copy saved in the model viewer state block. */
void modelViewerCameraRestore(void);

/* Releases the effect records and actor, clears the started and ready flags and resets the camera. */
void modelViewerActorRelease(void) {
    extern void srsReleaseEffectRecordsByResource(s32, s32);
    extern void XenoActorRelease(s32);
    extern void XenoActorDoit(void);

    srsReleaseEffectRecordsByResource(gModelViewerState.effectResource, 1);
    XenoActorRelease(gModelViewerState.modelActor);
    XenoActorDoit();
    gModelViewerState.started = 0;
    gModelViewerState.ready = 0;
    modelViewerCameraRestore();
    gVsyncsPerFrame = 1;
}

/* Allocates the three model viewer pool buffers (0x190000, 0x214000 and 0x7800 bytes). */
void modelViewerBuffersAlloc(void) {
    extern s32 poolBlockAlloc(s32);

    gModelViewerState.buffer1754 = poolBlockAlloc(0x190000);
    gModelViewerState.buffer1758 = poolBlockAlloc(0x214000);
    gModelViewerState.buffer1760 = poolBlockAlloc(0x7800);
}

s32 XenoActorReleaseAll();

/* Frees the three model viewer pool buffers in reverse order, then releases all actors. */
void modelViewerBuffersFree(void) {
    extern s32 poolBlockFree(s32);

    poolBlockFree(gModelViewerState.buffer1760);
    poolBlockFree(gModelViewerState.buffer1758);
    poolBlockFree(gModelViewerState.buffer1754);
    XenoActorReleaseAll();
}

/* Sets the load stage of the owner to 2 when the face key is set, else 3 when the motion key is set, else 4 (nothing left to load). */
void modelViewerOnModelLoaded(ModelLoadSource *loadSource)
{
    ModelViewerState *owner;

    owner = loadSource->owner;
    if (gModelViewerState.faceKey != 0)
    {
        owner->loadStage = 2;
        return;
    }
    if (gModelViewerState.motionKey != 0)
    {
        owner->loadStage = 3;
        return;
    }
    owner->loadStage = 4;
}

/* Sets the load stage of the owner to 3 when the secondary flag is set, else 4. */
void modelViewerOnFaceLoaded(ModelLoadSource *loadSource) {
    ModelViewerState *owner;

    owner = loadSource->owner;
    if (gModelViewerSecondaryFlag != 0) {
        owner->loadStage = 3;
        return;
    }
    owner->loadStage = 4;
}

s32 xglCdReadQueuedCount(s32 channel);

/* Sets the load stage of the owner to 4 (loaded) when CD read queue channel 0 holds exactly one queued read. */
void modelViewerLoadCheckDone(ModelLoadSource *loadSource) {
    ModelViewerState *owner;

    owner = loadSource->owner;
    if (xglCdReadQueuedCount(0) == 1) {
        owner->loadStage = 4;
    }
}

#include "main/xenoActor.h"

/* Row returned by modelViewerFindKeyRow: the motion key at +4, the face key at +8, the distance factor at +12 and the base Y at +16. */
typedef struct ModelKeyRow {
    /* 0x00 */ u8 unk_00[0x4];
    /* 0x04 */ s32 motionKey;
    /* 0x08 */ s32 faceKey;
    /* 0x0C */ float distanceFactor;
    /* 0x10 */ float baseY;
} ModelKeyRow;

/* Clears the model actor resources and loads the model files for the current slot row. */
void modelViewerModelLoad(void) {
    XenoActor *actor;
    ModelKeyRow *slotInfo;

    actor = gModelViewerActor;
    gModelViewerState.started = 0;
    gModelViewerState.buffer17A0 = 0;
    gModelViewerState.loadStage = 0;
    actor->rsrc[0] = 0;
    actor->rsrc[1] = 0;
    actor->rsrc[2] = 0;
    actor->rsrc[11] = 0;
    actor->rsrc[9] = 0;
    actor->rsrc[4] = 0;
    if (gModelViewerState.slotRowWord < 0) {
        gModelViewerState.slotRowWord = 0;
        gModelViewerState.motionKey = 0;
        gModelViewerState.faceKey = 0;
        return;
    }
    slotInfo = (ModelKeyRow *) modelViewerFindKeyRow(gModelViewerState.slotRowWord);
    gModelViewerState.motionKey = slotInfo->motionKey;
    gModelViewerState.modelBaseY = slotInfo->baseY;
    gModelViewerState.faceKey = slotInfo->faceKey;
    gModelViewerState.modelOffset = slotInfo->distanceFactor;
    if (slotInfo == 0) {
        gModelViewerState.loadStage = 4;
        gModelViewerState.slotRowWord = 0;
        gModelViewerState.motionKey = 0;
        gModelViewerState.faceKey = 0;
        return;
    }
    if (gModelViewerState.slotRowWord == 0) {
        return;
    }
    xcBlockClear(&gModelViewerState.loadCommand);
    gModelViewerState.loadStage = 1;
    gModelViewerState.loadCommand.key = gModelViewerState.slotRowWord;
    gModelViewerState.loadCommand.buffer = (void *) gModelViewerState.buffer1754;
    gModelViewerState.loadCommand.completionCallback = modelViewerOnModelLoaded;
    gModelViewerState.loadCommand.callbackParam = (int) gModelViewerStateBlock;
    if (xcLoadFile(&gModelViewerState.loadCommand) != 0) {
        gModelViewerState.flag179C = modelViewerHasFaceMotion(gModelViewerState.slotRowWord);
    } else {
        gModelViewerState.loadStage = 4;
        return;
    }
    if (gModelViewerState.flag179C != 0) {
        if (gModelViewerState.faceKey != 0) {
            gModelViewerState.loadCommand.key = gModelViewerState.faceKey;
            gModelViewerState.loadCommand.buffer = (void *) gModelViewerState.buffer1760;
            gModelViewerState.loadCommand.completionCallback = modelViewerOnFaceLoaded;
            gModelViewerState.loadCommand.callbackParam = (int) gModelViewerStateBlock;
            if (xcLoadFile(&gModelViewerState.loadCommand) == 0) {
                gModelViewerState.faceKey = 0;
                gModelViewerActor->rsrc[9] = 0;
            }
        } else {
            gModelViewerActor->rsrc[9] = 0;
        }
    } else {
        gModelViewerState.faceKey = 0;
    }
    if (gModelViewerState.motionKey != 0) {
        if (gModelViewerState.motionKey > 0x09FFFFFF) {
            gModelViewerState.buffer17A0 = 1;
        } else {
            gModelViewerState.buffer17A0 = 0;
        }
        gModelViewerState.loadCommand.key = gModelViewerState.motionKey;
        gModelViewerState.loadCommand.buffer = (void *) gModelViewerState.buffer1758;
        gModelViewerState.loadCommand.completionCallback = modelViewerLoadCheckDone;
        gModelViewerState.loadCommand.callbackParam = (int) gModelViewerStateBlock;
        if (xcLoadFile(&gModelViewerState.loadCommand) != 0) {
            return;
        }
        gModelViewerState.motionKey = 0;
        gModelViewerActor->rsrc[4] = 0;
        return;
    }
    gModelViewerActor->rsrc[4] = 0;
}

void modelViewerStart(void);
void modelViewerResourcesLink(void);

/* Starts the model display when loadStage is 4: clears started, then links the resources, sets started and calls modelViewerStart. */
void modelViewerTryStart(void)
{
    extern void modelViewerStart();

    gModelViewerState.started = 0;
    if (gModelViewerState.loadStage != 4)
    {
        return;
    }
    modelViewerResourcesLink();
    gModelViewerState.started = 1;
    modelViewerStart();
}

void modelViewerActorSetup(void);

/* Sets up the model actor, runs its update, sets gVsyncsPerFrame to 2 and initializes the viewer camera and its update. */
void modelViewerStart(void) {
    extern void XenoActorDoit();
    extern void modelViewerCameraInit();
    extern void modelViewerCameraUpdate();
    modelViewerActorSetup();
    XenoActorDoit();
    gVsyncsPerFrame = 2;
    modelViewerCameraInit();
    modelViewerCameraUpdate();
}

/* Points the model actor at the loaded resources and spawns the effect for the side resource. */
void modelViewerResourcesLink(void) {
    extern void srsStartResourceLoad(s32, s32);
    extern void sefRequestInitAttached(void *);
    extern s32 srsFileBufferName(s32);
    extern s32 srsParseEffectFileName();
    extern void sefSpawnEffectFromRequest(void *);
    extern int xcLocatePayload(XcPayloadLinks **, u8 *);
    extern unsigned char gCharacterFaceTable[];
    s32 effectRequest[32];
    XcPayloadLinks *mainPayload;
    XcPayloadLinks *sidePayload;
    XcPayloadLinks *mainHeader;
    XenoActor *actor;
    s32 effectFileSize;
    XcPayloadLinks *sideHeader;

    if (gModelViewerState.slotRowWord != 0) {
        xcLocatePayload(&mainPayload, (u8 *) gModelViewerState.buffer1754);
        mainHeader = mainPayload;
        actor = gModelViewerActor;
        actor->rsrc[0] = (u8 *) mainHeader + mainHeader->firstOffset;
        actor->rsrc[1] = (u8 *) mainHeader + mainHeader->secondOffset;
        actor->rsrc[2] = (u8 *) mainHeader + mainHeader->thirdOffset;
        actor->rsrc[11] = (u8 *) mainHeader + mainHeader->fourthOffset;
        if (gModelViewerState.flag179C != 0 && gModelViewerState.faceKey != 0) {
            actor->rsrc[9] = (void *) gModelViewerState.buffer1760;
        } else {
            actor->rsrc[9] = (void *) gCharacterFaceTable;
        }
        gModelViewerState.bounds = *(DoublewordVector4 *) ((u8 *) gModelViewerActor->rsrc[0] + 160);
        gModelViewerState.modelHeight = gModelViewerState.bounds.vector.y;
        if (gModelViewerState.bounds.vector.y < gModelViewerState.bounds.vector.z) {
            gModelViewerState.modelHeight = gModelViewerState.bounds.vector.z;
        }
        if (gModelViewerState.modelHeight < gModelViewerState.bounds.vector.x) {
            gModelViewerState.modelHeight = gModelViewerState.bounds.vector.x;
        }
    }

    if (gModelViewerState.motionKey != 0) {
        if (gModelViewerState.buffer17A0 != 0) {
            gModelViewerActor->rsrc[4] = (void *) gModelViewerState.buffer1758;
        } else {
            xcLocatePayload(&sidePayload, (u8 *) gModelViewerState.buffer1758);
            sideHeader = sidePayload;
            if (gModelViewerActor->rsrc[4] != 0) {
                gModelViewerActor->rsrc[4] = (u8 *) sideHeader + sideHeader->firstOffset;
                gModelViewerState.effectResource = (s32) ((u8 *) sideHeader + sideHeader->secondOffset);
            } else {
                gModelViewerActor->rsrc[4] = (u8 *) sideHeader + sideHeader->firstOffset;
                gModelViewerState.effectResource = (s32) ((u8 *) sideHeader + sideHeader->secondOffset);
            }
            if (gModelViewerState.motionKey != 0) {
                srsStartResourceLoad(gModelViewerState.effectResource, 0);
                sefRequestInitAttached(effectRequest);
                effectRequest[0] = (s32) gModelViewerActor;
                effectFileSize = srsFileBufferName(gModelViewerState.effectResource);
                effectRequest[11] = srsParseEffectFileName(effectFileSize) | 8;
                sefSpawnEffectFromRequest(effectRequest);
            }
        }
    } else {
        gModelViewerActor->rsrc[4] = 0;
    }
}

/* Sets the light and the start position of the model actor, then resets its mode and buffers. */
void modelViewerActorSetup(void) {
    extern void modelViewerLightSetLoad(s32);
    extern void *pxyModelRenderStateGet(void);
    extern void XenoActorSetBlendFrames(XenoActor *, float);
    extern void XenoActorPushMatrix(XenoActor *);
    extern void XenoActorSetMode(XenoActor *, s32);
    extern void XenoActorRebuildBuffers(XenoActor *);
    extern void XenoActorResetSolverBodies(XenoActor *);
    float zeroCoord;
    XenoActor *actorAlias;
    XenoActor *actor;
    void *lightSource;

    if (gModelViewerState.slotRow == 0) {
        modelViewerLightSetLoad(0);
    } else {
        modelViewerLightSetLoad(1);
    }
    actor = gModelViewerActor;
    lightSource = pxyModelRenderStateGet();
    actor->light = *(XenoLight *) lightSource;
    zeroCoord = 0.0f;
    actorAlias = gModelViewerActor;
    ((DoublewordVector4 *) &actorAlias->position)->vector.z = zeroCoord;
    ((DoublewordVector4 *) &actorAlias->position)->vector.x = zeroCoord;
    ((DoublewordVector4 *) &gModelViewerActor->position)->vector.y =
        -gModelViewerState.modelHeight * 0.5f - gModelViewerState.modelBaseY;
    XenoActorSetBlendFrames(gModelViewerActor, zeroCoord);
    XenoActorPushMatrix(gModelViewerActor);
    gModelViewerActor->shadowKind = 0;
    gModelViewerActor->selectedEntry = 0;
    gModelViewerActor->drawFlags |= 0x80000008;
    gModelViewerState.motionStep = 0;
    XenoActorSetMode(gModelViewerActor, 0);
    XenoActorRebuildBuffers(gModelViewerActor);
    XenoActorResetSolverBodies(gModelViewerActor);
}

/* Steps motionStep (0..11) up or down from the pad bits 0x1000 and 0x4000; a motion selector that nothing else uses. */
void modelViewerMotionStep(void) {
    extern s32 menuPadPressedTest(s32);
    s32 stepUp;
    s32 stepDown;

    if (menuPadPressedTest(0x1000) != 0) {
        stepUp = gModelViewerState.motionStep + 1;
        gModelViewerState.motionStep = stepUp;
        if (stepUp >= 12) {
            gModelViewerState.motionStep = 0;
        }
    }
    if (menuPadPressedTest(0x4000) == 0) {
        return;
    }
    stepDown = gModelViewerState.motionStep - 1;
    gModelViewerState.motionStep = stepDown;
    if (stepDown >= 0) {
        return;
    }
    gModelViewerState.motionStep = 11;
}

/* Copies motionStep into motionRequested while pad bit 0x20 is set; re-arms the model actor when the value changes. */
void modelViewerMotionApply(void) {
    extern s32 menuPadPressedTest(s32);
    extern void XenoActorSetBlendFrames(s32, float);
    extern void XenoActorRequestLocalBlend(s32);
    extern void XenoActorSetMode(s32, s32);

    if (menuPadPressedTest(0x20) != 0) {
        gModelViewerState.motionRequested = gModelViewerState.motionStep;
    }
    if (XenoActorIsDone(gModelViewerState.modelActor) != 0) {
        gModelViewerState.motionRequested = 0;
    }
    if (gModelViewerState.motionApplied == gModelViewerState.motionRequested) {
        return;
    }
    XenoActorSetBlendFrames(gModelViewerState.modelActor, 0.0f);
    XenoActorRequestLocalBlend(gModelViewerState.modelActor);
    XenoActorSetMode(gModelViewerState.modelActor, gModelViewerState.motionRequested);
}

float MMathCalcLengthSquared(const Vector4 *vector);
void XenoActorSetBlendFrames(XenoActor *actor, float channelValue);

/* Ray-sphere hit test: origin on the ray, direction (normalized here), sphere center and radius.
 * Writes the nearer hit point and returns 1, or returns 0 when the ray misses. */
int raySphereHit(Vector4 *hitPoint, const Vector4 *origin, const Vector4 *direction, const Vector4 *center,
                  float radius) {
    extern void xglVectorNormal(Vector4 * destination, const Vector4 *source);
    extern void xglVectorInner(float *dotProduct, const Vector4 *left, const void *right);

    Vector4 offset;
    Vector4 normal;
    float dot;
    float radiusSquared;
    float discriminant;
    float root;
    float tMinus;
    float tPlus;
    double absMinus;
    double absPlus;
    float hitDistance;

    xglVectorNormal(&normal, direction);
    __asm__ __volatile__("lqc2 vf3, 0(%2)\n"
                         "lqc2 vf2, 0(%1)\n"
                         "vsub.xyz vf2, vf2, vf3\n"
                         "sqc2 vf2, 0(%0)\n"
                         :
                         : "r"(&offset), "r"(origin), "r"(center)
                         : "memory");
    xglVectorInner(&dot, &offset, &normal);
    radiusSquared = radius * radius;
    discriminant = dot * dot - (MMathCalcLengthSquared(&offset) - radiusSquared);
    if (discriminant >= 0.0f) {
        root = __builtin_sqrtf(discriminant);
        tMinus = -dot - root;
        absMinus = tMinus;
        if (absMinus < 0.0) {
            absMinus = -absMinus;
        }
        tPlus = root - dot;
        absPlus = tPlus;
        if (absPlus < 0.0) {
            absPlus = -absPlus;
        }
        hitDistance = (absMinus <= absPlus) ? tMinus : tPlus;
        hitPoint->x = origin->x + normal.x * hitDistance;
        hitPoint->y = origin->y + normal.y * hitDistance;
        hitPoint->z = origin->z + normal.z * hitDistance;
        hitPoint->w = 1.0f;
        return 1;
    }
    return 0;
}

/* Saves the active camera in the object block, sets its pad port to 0 and stores 1 through sdvStoreValue. */
s32 modelViewerCameraSave(void) {
    extern XglCamera *xglStudioGetActiveCamera(void);
    extern void xglCameraSetPadPort(XglCamera *, s32);
    extern s32 sdvStoreValue(s32);

    gModelViewerState.objectBlock.activeCamera = xglStudioGetActiveCamera();
    gModelViewerState.objectBlock.savedCamera = *gModelViewerState.objectBlock.activeCamera;
    gModelViewerState.objectBlock.activeCamera->cameraState = 0;
    xglCameraSetPadPort(gModelViewerState.objectBlock.activeCamera, 0);
    return sdvStoreValue(1);
}

#include "quadword.h"
#include "shared.h"

/* Distance between two points (m_math.c). */
float MMathCalcDist(const Vector4 *first, const Vector4 *second);

#include "main/sv_get_image_item.h"

void cfeDirectionFromAngles(float *direction, const float *angles);
void pxyModelRenderStateLoadLight(const void *lightSet);

/* kept apart: the field types decide the emitted order (Vector4Elements stores reload the camera pointer). */
typedef struct ModelViewerCameraInitView {
    u8 unk_00[0x94];
    f32 fov; /* 0x94 */
    u8 unk_98[0x8];
    Vector4Elements rotation; /* 0xA0 */
    u8 unk_B0[0x20];
    Vector4Elements position; /* 0xD0 */
    u8 unk_E0[0x40];
    Vector4Elements chaseTarget; /* 0x120 */
} ModelViewerCameraInitView;

#define gModelViewerCameraInitView ((ModelViewerCameraInitView *) gModelViewerObjectState.objectBlock.activeCamera)

void njStringReset(void *string);
void njStringDraw(void *record);

/* Derives the scale and the three transform values from the model height and resets the viewer camera. */
void modelViewerCameraInit(void) {
    ModelViewerCameraInitView *viewCamera;

    gModelViewerObjectState.scaleRatio = gModelViewerObjectState.modelHeight / 1.7f;
    if (gModelViewerObjectState.modelOffset == 0.0f) {
        gModelViewerObjectState.modelOffset = 1.0f;
    }
    gModelViewerObjectState.transformZ0 = modelViewerTransformFactors[0] * gModelViewerObjectState.scaleRatio;
    gModelViewerObjectState.transformZ1 = modelViewerTransformFactors[1] * gModelViewerObjectState.scaleRatio;
    gModelViewerObjectState.transformZ2 =
        modelViewerTransformFactors[2] * gModelViewerObjectState.scaleRatio * gModelViewerObjectState.modelOffset;
    gModelViewerCameraInitView->rotation.vector.x = 0.0f;
    gModelViewerCameraInitView->rotation.vector.y = 0.0f;
    gModelViewerCameraInitView->rotation.vector.z = 0.0f;
    gModelViewerCameraInitView->position.vector.x = gModelViewerObjectState.transformZ0;
    gModelViewerCameraInitView->position.vector.y = gModelViewerObjectState.transformZ1;
    gModelViewerCameraInitView->position.vector.z = gModelViewerObjectState.transformZ2;
    gModelViewerCameraInitView->chaseTarget.vector.x = 0.0f;
    gModelViewerCameraInitView->chaseTarget.vector.y = 0.0f;
    gModelViewerCameraInitView->chaseTarget.vector.z = 0.0f;
    viewCamera = gModelViewerCameraInitView;
    viewCamera->fov = 0.34906587f;
    gModelViewerObjectState.objectBlock.objectScaledX = gModelViewerObjectState.transformZ2;
    gModelViewerObjectState.objectBlock.objectScaledZ = gModelViewerObjectState.transformZ1;
    gModelViewerObjectState.objectBlock.objectDistance =
        MMathCalcDist(&viewCamera->chaseTarget.vector, &viewCamera->position.vector);
    QuadwordZero(&gModelViewerObjectState.objectBlock.objectVector);
    gModelViewerObjectState.objectBlock.objectScaledY = gModelViewerObjectState.scaleRatio * 0.001f;
}

#include "vu0_macro.h"

extern void *memset(void *dst, s32 value, u32 size);

typedef struct ModelViewerPad {
    u8 unk_00[0x2];
    u16 directionPressed;
    u8 unk_04[0x8];
    s8 rightStickX;
    s8 rightStickY;
    s8 leftStickX;
    s8 leftStickY;
} ModelViewerPad;

typedef struct ModelViewerMatrix {
    DoublewordAlignedVector4 rows[4];
} ModelViewerMatrix;

extern ModelViewerPad *menuPadGet(void);
extern s16 gPad0VerticalPressure[];
extern const ModelViewerMatrix MMathUnitMatrix;
extern Matrix4 *MMathRotateMatrixX(Matrix4 *outMatrix, Matrix4 *matrix, float angle);
extern Matrix4 *MMathRotateMatrixY(Matrix4 *outMatrix, Matrix4 *matrix, float angle);
extern Vector4 *MMathApplyMatrix(Vector4 *outVector, Matrix4 *matrix, const Vector4 *vector);
extern float MMathCalcLength(const Vector4 *vector);
extern int raySphereHit(Vector4 *hitPoint, const Vector4 *origin, const Vector4 *direction, const Vector4 *center, float radius);

typedef struct ModelViewerCameraUpdateView {
    u8 unk_00[0x94];
    f32 fov; /* 0x94 */
    u8 unk_98[0x8];
    DoublewordVector4 rotation; /* 0xA0 */
    u8 unk_B0[0x20];
    DoublewordVector4 position; /* 0xD0 */
    u8 unk_E0[0x40];
    DoublewordVector4 chaseTarget; /* 0x120 */
} ModelViewerCameraUpdateView;

#define gModelViewerCameraUpdateView ((ModelViewerCameraUpdateView *) gModelViewerObjectState.objectBlock.activeCamera)

typedef struct ModelViewerActorPosition {
    u8 unk_00[0x20];
    DoublewordVector4 position;
} ModelViewerActorPosition;

/* Viewer camera update: applies the pad to the rotation and travel, clamps the vertical travel and keeps the camera out of the model sphere. */
void modelViewerCameraUpdate(void) {
    DoublewordAlignedVector4 originVector;
    ModelViewerMatrix rotation;
    DoublewordVector4 rotatedTravel;
    DoublewordVector4 travel;
    DoublewordVector4 hitVector;
    ModelViewerPad *padInput;
    ModelViewerCameraUpdateView *viewerCamera;
    float stepSize;
    float halfReach;
    float travelLength;
    float savedObjectZ;

    stepSize = gModelViewerObjectState.scaleRatio * 0.7f;
    memset(&originVector, 0, sizeof(Vector4));
    originVector.w = 1.0f;
    savedObjectZ = gModelViewerObjectState.objectBlock.objectScaledZ;
    padInput = menuPadGet();
    if (padInput->directionPressed & 0x100) {
        gModelViewerCameraUpdateView->rotation.vector.x = 0.0f;
        gModelViewerCameraUpdateView->rotation.vector.y = 0.0f;
        gModelViewerCameraUpdateView->rotation.vector.z = 0.0f;
        gModelViewerCameraUpdateView->position.vector.x = gModelViewerObjectState.transformZ0;
        gModelViewerCameraUpdateView->position.vector.y = gModelViewerObjectState.transformZ1;
        gModelViewerCameraUpdateView->position.vector.z = gModelViewerObjectState.transformZ2;
        gModelViewerCameraUpdateView->chaseTarget.vector.x = 0.0f;
        gModelViewerCameraUpdateView->chaseTarget.vector.y = 0.0f;
        gModelViewerCameraUpdateView->chaseTarget.vector.z = 0.0f;
        gModelViewerObjectState.objectBlock.objectScaledX = gModelViewerObjectState.transformZ2;
        gModelViewerObjectState.objectBlock.objectScaledZ = gModelViewerObjectState.transformZ1;
    }
    halfReach = (gModelViewerObjectState.modelHeight + stepSize) * 0.5f;
    gModelViewerCameraUpdateView->position.vector.y = 0.0f;
    gModelViewerCameraUpdateView->rotation.vector.y += padInput->leftStickX * 0.001f;
    gModelViewerCameraUpdateView->rotation.vector.x += padInput->leftStickY * 0.001f;
    if (gModelViewerCameraUpdateView->rotation.vector.y < 0.0f) {
        gModelViewerCameraUpdateView->rotation.vector.y = 6.2831855f;
    }
    if (6.2831855f < gModelViewerCameraUpdateView->rotation.vector.y) {
        gModelViewerCameraUpdateView->rotation.vector.y = 0.0f;
    }
    if (gModelViewerCameraUpdateView->rotation.vector.x < 0.0f) {
        gModelViewerCameraUpdateView->rotation.vector.x = 6.2831855f;
    }
    if (6.2831855f < gModelViewerCameraUpdateView->rotation.vector.x) {
        gModelViewerCameraUpdateView->rotation.vector.x = 0.0f;
    }
    if (gModelViewerObjectState.slotRow == 0) {
        if (0.69813174f < gModelViewerCameraUpdateView->rotation.vector.x &&
            gModelViewerCameraUpdateView->rotation.vector.x < 2.443461f) {
            if (0.0f < (float) padInput->leftStickY) {
                gModelViewerCameraUpdateView->rotation.vector.x = 0.69813174f;
            }
        }
        if (gModelViewerCameraUpdateView->rotation.vector.x < 2.443461f &&
            0.69813174f < gModelViewerCameraUpdateView->rotation.vector.x) {
            if ((float) padInput->leftStickY < 0.0f) {
                gModelViewerCameraUpdateView->rotation.vector.x = 2.443461f;
            }
        }
    }
    {
        float nextObjectZ = gModelViewerObjectState.objectBlock.objectScaledX +
                      padInput->rightStickY * gModelViewerObjectState.objectBlock.objectScaledY;
        travel.vector = (Vector4){0.0f, 0.0f, nextObjectZ, 1.0f};
        rotation = MMathUnitMatrix;
        rotatedTravel = travel;
        gModelViewerObjectState.objectBlock.objectScaledX = nextObjectZ;
    }
    MMathRotateMatrixY((Matrix4 *) &rotation, (Matrix4 *) &rotation, gModelViewerCameraUpdateView->rotation.vector.y);
    MMathRotateMatrixX((Matrix4 *) &rotation, (Matrix4 *) &rotation, gModelViewerCameraUpdateView->rotation.vector.x);
    MMathApplyMatrix(&rotatedTravel.vector, (Matrix4 *) &rotation, &rotatedTravel.vector);
    Vu0SefAddVectorXYZ(&gModelViewerCameraUpdateView->position.vector, &rotatedTravel.vector, &originVector);
    if ((float) padInput->rightStickY == 0.0f) {
        gModelViewerObjectState.objectBlock.objectScaledZ -=
            gPad0VerticalPressure[0] * gModelViewerObjectState.objectBlock.objectScaledY;
        if (gModelViewerObjectState.bounds.vector.y * 0.5f < gModelViewerObjectState.objectBlock.objectScaledZ) {
            gModelViewerObjectState.objectBlock.objectScaledZ = gModelViewerObjectState.bounds.vector.y * 0.5f;
        }
        if (gModelViewerObjectState.objectBlock.objectScaledZ < -gModelViewerObjectState.bounds.vector.y * 0.5f) {
            gModelViewerObjectState.objectBlock.objectScaledZ = -gModelViewerObjectState.bounds.vector.y * 0.5f;
        }
    }
    gModelViewerCameraUpdateView->position.vector.y += gModelViewerObjectState.objectBlock.objectScaledZ;
    travel = gModelViewerCameraUpdateView->position;
    travelLength = MMathCalcLength(&travel.vector);
    travel.vector.y -= gModelViewerObjectState.objectBlock.objectScaledZ;
    MMathCalcLength(&travel.vector);
    if (travelLength < halfReach) {
        raySphereHit(&hitVector.vector, &gModelViewerCameraUpdateView->position.vector, &travel.vector, &originVector, halfReach);
        viewerCamera = gModelViewerCameraUpdateView;
        viewerCamera->position = hitVector;
        __asm__ __volatile__("lqc2 vf1, 0(%2)\n"
                             "mfc1 $8, %3\n"
                             "qmtc2.ni $8, vf2\n"
                             "vmulx.xyz vf1, vf1, vf2x\n"
                             "sqc2 vf1, 0(%1)\n"
                             : "=m"(viewerCamera->position)
                             : "r"(&viewerCamera->position.vector), "r"(&viewerCamera->position.vector), "f"(1.005f),
                               "m"(viewerCamera->position)
                             : "$8", "memory");
        gModelViewerObjectState.objectBlock.objectScaledZ = savedObjectZ;
        travel = viewerCamera->position;
        travel.vector.y -= savedObjectZ;
        gModelViewerObjectState.objectBlock.objectScaledX = MMathCalcLength(&travel.vector);
    }
    ((ModelViewerActorPosition *) gModelViewerObjectState.modelActor)->position.vector.y =
        0.0f - gModelViewerObjectState.modelBaseY;
    gModelViewerCameraUpdateView->position.vector.y += gModelViewerObjectState.bounds.vector.y * 0.5f;
    gModelViewerCameraUpdateView->chaseTarget.vector.y += gModelViewerObjectState.bounds.vector.y * 0.5f;
}

/* Saved copy of the active camera (0x600 bytes, copied as doublewords); its fields are not read here. */
typedef struct ModelViewerCameraBlock {
    unsigned long long words[0xC0];
} ModelViewerCameraBlock;

/* Restores the active camera from the copy saved in the model viewer state block. */
void modelViewerCameraRestore(void) {
    *(ModelViewerCameraBlock *) gModelViewerState.objectBlock.activeCamera =
        *(ModelViewerCameraBlock *) &gModelViewerState.objectBlock.savedCamera;
}

extern char *strcpy(char *dst, const char *src);
extern int sprintf(char *dst, const char *format, ...);
void njPlaneInit(void *plane);
void njPlaneSetSize(void *plane, f32 x, f32 y);
void njPlaneSetTint(void *plane, f32 r, f32 g, f32 b);
void njPlaneSetLevel(void *plane, f32 level);
void njPlaneSetOffset(void *plane, f32 x, f32 y);
void njPlaneDrawBoxBlend(void *plane, s32 inset, u32 colour, u32 blendMode);
void strcat(char *dest, const void *source);
void fontQueueRectTwoColors(s16 *rect, u32 firstColour, u32 secondColour, u32 colourNibbles);
void xglFontBindAtlas(void);
s32 xglFontDrawStringScaled(u16 x, u16 y, char *text, s32 size);
void fontQueueColorState(int mask);
extern float modelViewerLayout[];
extern char modelViewerNumberFormat[];

/* Draws the two counter planes (slot counter and label) with their texts and the frame rectangle. */
void modelViewerCountersDraw(void) {
    u8 counterPlane[0xC0];
    u8 labelPlane[0xC0];
    u8 counterText[0x100];
    u8 labelText[0x100];
    s16 rect[4];
    char numberText[12];
    char labelString[24];
    float *layout;
    float textX;
    float textY;

    memset(numberText, 0, 12);
    memset(labelString, 0, 24);
    njPlaneInit(counterPlane);
    njPlaneSetSize(counterPlane, 417.0f, 47.0f);
    njPlaneSetTint(counterPlane, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel(counterPlane, 115.0f);
    njStringReset(counterText);
    njStringSetFlags(counterText, 12);
    njStringSetLineText(counterText, gModelViewerState.listEntries[0x133]);
    njPlaneInit(labelPlane);
    njPlaneSetSize(labelPlane, 74.0f, 47.0f);
    njPlaneSetTint(labelPlane, 27.0f, 28.0f, 32.0f);
    njPlaneSetLevel(labelPlane, 115.0f);
    njStringReset(labelText);
    njStringSetZoom(labelText, 14, 16);
    njStringSetFlags(labelText, 12);
    sprintf(numberText, modelViewerNumberFormat, gModelViewerState.listEntries[0x132]);
    strcpy(labelString, modelViewerTextGet(2));
    strcat(labelString, numberText);
    njStringSetLineText(labelText, (s32) labelString);
    layout = modelViewerLayout;
    njPlaneSetOffset(counterPlane, layout[2], layout[3]);
    njPlaneSetOffset(labelPlane, layout[2] + 413.0f, layout[3]);
    njStringSetPosition(counterText, layout[2] + 9.0f, layout[3] + 22.0f);
    njStringSetPosition(labelText, layout[2] + 424.0f, layout[3] + 13.0f);
    njPlaneDrawBoxBlend(counterPlane, 34, 0x73201C1B, 0);
    njPlaneDrawBoxBlend(labelPlane, 34, 0x73201C1B, 0);
    textX = layout[2] + 4.0f;
    textY = layout[3] + 4.0f;
    rect[0] = (s16) (((s32) textX << 4) + 28664);
    rect[1] = (s16) (((s32) textY << 4) + 29176);
    rect[2] = (s16) (((s32) (textX + 406.0f) << 4) + 28664);
    rect[3] = (s16) (((s32) (textY + 18.0f) << 4) + 29176);
    fontQueueRectTwoColors(rect, 0x73402C2C, 0x00402C2C, 257);
    xglFontBindAtlas();
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled((((s32) layout[2] << 4) + 28792) & 0xFFF8, (((s32) layout[3] << 4) + 29272) & 0xFFF8,
                            modelViewerTextGet(gModelViewerState.slotRow + 14), 16);
    njStringDraw(counterText);
    njStringDraw(labelText);
}

/* Fills the light set for the scene (scene 0 selects the second set), normalises the six direction angles and loads it. */
void modelViewerLightSetLoad(s32 scene) {
    XglLightSet lightSet;
    XglLightSet *lightView;
    Vector4 *directionVector;
    s32 i;

    lightView = &lightSet;
    if (scene != 0) {
        f32 zeroValue = 0.0f;
        f32 unitValue = 1.0f;
        f32 colorRow0 = 0.93f;
        f32 colorRow1 = 0.32f;
        f32 colorRow2 = 0.3f;
        f32 ambientColor = 0.16f;
        f32 ambientColorLower = 0.19f;
        f32 dirAngle00 = 5.6636f;
        f32 dirAngle01 = 0.643195f;
        f32 dirAngle10 = 4.90137291f;
        f32 dirAngle11 = 0.258952f;
        f32 dirAngle20 = 5.585045815f;
        f32 dirAngle21 = 4.037010193f;
        f32 viewAngle = 1.5707964f;
        lightSet.colors[0][0] = lightSet.colors[0][1] = lightSet.colors[0][2] = colorRow0;
        lightSet.colors[1][0] = lightSet.colors[1][1] = lightSet.colors[1][2] = colorRow1;
        lightSet.colors[2][0] = lightSet.colors[2][1] = lightSet.colors[2][2] = colorRow2;
        lightSet.colors[3][2] = lightSet.colors[4][2] = lightSet.colors[5][2] = zeroValue;
        lightSet.colors[3][1] = lightSet.colors[4][1] = lightSet.colors[5][1] = zeroValue;
        lightSet.colors[3][0] = lightSet.colors[4][0] = lightSet.colors[5][0] = zeroValue;
        lightSet.ambientColor.x = lightSet.ambientColor.y = lightSet.ambientColor.z = ambientColor;
        lightSet.ambientColorLower.x = lightSet.ambientColorLower.y = lightSet.ambientColorLower.z = ambientColorLower;
        lightSet.directions[0][0] = dirAngle00;
        lightSet.directions[0][1] = dirAngle01;
        lightSet.directions[0][2] = unitValue;
        lightSet.directions[0][3] = unitValue;
        lightSet.directions[1][0] = dirAngle10;
        lightSet.directions[1][1] = dirAngle11;
        lightSet.directions[1][2] = unitValue;
        lightSet.directions[1][3] = unitValue;
        lightSet.directions[2][0] = dirAngle20;
        lightSet.directions[2][1] = dirAngle21;
        lightSet.directions[2][2] = unitValue;
        lightSet.directions[2][3] = unitValue;
        lightSet.directions[3][0] = lightSet.directions[4][0] = lightSet.directions[5][0] = zeroValue;
        lightSet.directions[3][1] = lightSet.directions[4][1] = lightSet.directions[5][1] = zeroValue;
        lightSet.directions[3][2] = lightSet.directions[4][2] = lightSet.directions[5][2] = unitValue;
        lightSet.directions[3][3] = lightSet.directions[4][3] = lightSet.directions[5][3] = unitValue;
        lightSet.viewDirection.x = viewAngle;
        lightSet.viewDirection.y = zeroValue;
        lightSet.viewDirection.z = unitValue;
        lightSet.viewDirection.w = unitValue;
    } else {
        f32 unitValue = 1.0f;
        f32 zeroValue = 0.0f;
        f32 colorRow0 = 0.71f;
        f32 colorRow1 = 0.5f;
        f32 colorRow2 = 0.37f;
        f32 colorRow3 = 0.15f;
        f32 ambientColor = 0.2f;
        f32 ambientColorLower = 0.22f;
        f32 dirAngle00 = 6.060427189f;
        f32 dirAngle01 = 0.1948080063f;
        f32 dirAngle10 = 2.356194019f;
        f32 dirAngle11 = 1.303755045f;
        f32 dirAngle20 = 0.2962659895f;
        f32 dirAngle21 = 3.786631107f;
        f32 dirAngle31 = 5.683983803f;
        f32 viewAngle = 1.5707964f;
        lightSet.colors[0][0] = lightSet.colors[0][1] = lightSet.colors[0][2] = colorRow0;
        lightSet.colors[1][0] = lightSet.colors[1][1] = lightSet.colors[1][2] = colorRow1;
        lightSet.colors[2][0] = lightSet.colors[2][1] = lightSet.colors[2][2] = colorRow2;
        lightSet.colors[3][0] = lightSet.colors[3][1] = lightSet.colors[3][2] = colorRow3;
        lightSet.colors[4][2] = lightSet.colors[5][2] = zeroValue;
        lightSet.colors[4][1] = lightSet.colors[5][1] = zeroValue;
        lightSet.colors[4][0] = lightSet.colors[5][0] = zeroValue;
        lightSet.ambientColor.x = lightSet.ambientColor.y = lightSet.ambientColor.z = ambientColor;
        lightSet.ambientColorLower.x = lightSet.ambientColorLower.y = lightSet.ambientColorLower.z = ambientColorLower;
        lightSet.directions[0][0] = dirAngle00;
        lightSet.directions[0][1] = dirAngle01;
        lightSet.directions[0][2] = unitValue;
        lightSet.directions[0][3] = unitValue;
        lightSet.directions[1][0] = dirAngle10;
        lightSet.directions[1][1] = dirAngle11;
        lightSet.directions[1][2] = unitValue;
        lightSet.directions[1][3] = unitValue;
        lightSet.directions[2][0] = dirAngle20;
        lightSet.directions[2][1] = dirAngle21;
        lightSet.directions[2][2] = unitValue;
        lightSet.directions[2][3] = unitValue;
        lightSet.directions[3][0] = zeroValue;
        lightSet.directions[3][1] = dirAngle31;
        lightSet.directions[3][2] = unitValue;
        lightSet.directions[3][3] = unitValue;
        lightSet.directions[4][0] = zeroValue;
        lightSet.directions[4][1] = zeroValue;
        lightSet.directions[4][2] = unitValue;
        lightSet.directions[4][3] = unitValue;
        lightSet.directions[5][0] = zeroValue;
        lightSet.directions[5][1] = zeroValue;
        lightSet.directions[5][2] = unitValue;
        lightSet.directions[5][3] = unitValue;
        lightSet.viewDirection.x = viewAngle;
        lightSet.viewDirection.y = zeroValue;
        lightSet.viewDirection.z = unitValue;
        lightSet.viewDirection.w = unitValue;
    }
    directionVector = (Vector4 *) lightView->directions;
    i = 6;
    for (; i >= 0; i--, directionVector++) {
        cfeDirectionFromAngles((float *) directionVector, (float *) directionVector);
    }
    lightView->pointPositions[0][0] = lightView->pointPositions[0][1] = lightView->pointPositions[0][2] =
        lightView->pointPositions[0][3] = 0.0f;
    lightView->pointPositions[1][0] = lightView->pointPositions[1][1] = lightView->pointPositions[1][2] =
        lightView->pointPositions[1][3] = 0.0f;
    lightView->pointPositions[2][0] = lightView->pointPositions[2][1] = lightView->pointPositions[2][2] =
        lightView->pointPositions[2][3] = 0.0f;
    lightView->pointColors[0][0] = lightView->pointColors[0][1] = lightView->pointColors[0][2] =
        lightView->pointColors[0][3] = 0.0f;
    lightView->pointColors[1][0] = lightView->pointColors[1][1] = lightView->pointColors[1][2] =
        lightView->pointColors[1][3] = 0.0f;
    lightView->pointColors[2][0] = lightView->pointColors[2][1] = lightView->pointColors[2][2] =
        lightView->pointColors[2][3] = 0.0f;
    pxyModelRenderStateLoadLight(lightView);
}

/* Stores newTitlesFlag in gModelViewerTitlesFlag, the flag that modelViewerUpdate reads to draw the titles. */
void modelViewerTitlesFlagSet(s32 newTitlesFlag) {
    gModelViewerTitlesFlag = newTitlesFlag;
}

s32 modelViewerTextGet(s32 arg);
s32 njStringCountLines(s32 value);
void linedPanelInit(void *planeHost);
void linedPanelSetLastRow(void *planeHost, s32 value);
void linedPanelSetWidth(void *planeHost, float level);
void linedPanelSetOffset(void *planeHost, float x, float y);
void linedPanelSetMargin(void *planeHost, s32 value);
void linedPanelSetRowSpacing(void *planeHost, s32 value);
void listFrameSetPlane(void *planeHost);
void listFrameDraw(void *planeHost);

/* Sets up and draws the four plane hosts with their title and label texts in the right-hand column. */
void modelViewerTitlesDraw(void) {
    u8 planeHosts[4][0x100];
    u8 titleStrings[4][0x100];
    u8 labelStrings[4][0x100];
    float *layout;
    float *cursor;
    s32 yOffset;
    s32 hostIndex;

    layout = modelViewerLayout;
    cursor = (float *) planeHosts + 1;
    yOffset = 0;
    for (hostIndex = 0; hostIndex < 4; hostIndex++) {
        njStringReset(titleStrings[hostIndex]);
        njStringSetFlags(titleStrings[hostIndex], 12);
        njStringSetLineText(titleStrings[hostIndex], modelViewerTextGet(hostIndex + 6));
        njStringReset(labelStrings[hostIndex]);
        njStringSetFlags(labelStrings[hostIndex], 12);
        njStringSetLineText(labelStrings[hostIndex], modelViewerTextGet(hostIndex + 10));
        linedPanelInit(planeHosts[hostIndex]);
        linedPanelSetLastRow(planeHosts[hostIndex], njStringCountLines(modelViewerTextGet(hostIndex + 10)) + 1);
        linedPanelSetWidth(planeHosts[hostIndex], layout[12] + layout[13]);
        linedPanelSetOffset(planeHosts[hostIndex], layout[14], layout[15] + (float) yOffset);
        yOffset += 60;
        linedPanelSetMargin(planeHosts[hostIndex], 8);
        linedPanelSetRowSpacing(planeHosts[hostIndex], 22);
        njStringSetPosition(titleStrings[hostIndex], cursor[-1] + 10.0f, cursor[0] + 8.0f);
        njStringSetPosition(labelStrings[hostIndex], cursor[-1] + 10.0f, cursor[0] + 8.0f + 22.0f);
        cursor += 64;
    }
    for (hostIndex = 0; hostIndex < 4; hostIndex++) {
        listFrameSetPlane(planeHosts[hostIndex]);
    }
    for (hostIndex = 0; hostIndex < 4; hostIndex++) {
        listFrameDraw(planeHosts[hostIndex]);
        njStringDraw(titleStrings[hostIndex]);
        njStringDraw(labelStrings[hostIndex]);
    }
}

typedef struct ModelRecord {
    /* 0x00 */ u8 tag[4];
    /* 0x04 */ s32 flagIndex;
    /* 0x08 */ u8 unmodeled_08[0x10];
    /* 0x18 */ s32 mode;
    /* 0x1C */ s32 category;
    /* 0x20 */ s32 itemId;
} ModelRecord;

extern u8 gModelViewerSeenFlags[];
s32 partyOwnsItem(s32 category, s32 itemId);

/* Builds the three model lists (listEntries): for each of the three tables, keeps the records whose mode passes savedArg or the roll test. */
void modelViewerBuildLists(void) {
    ModelRecord modelRecord;
    s32 tableIndex;
    s32 recordIndex;
    s32 keptCount;

    memset(gModelViewerState.listEntries, -1, 1200);
    for (tableIndex = 0; tableIndex < 3; tableIndex++) {
        keptCount = 0;
        for (recordIndex = 0; recordIndex < gModelViewerState.listEntries[300 + tableIndex]; recordIndex++) {
            modelViewerRecordRead((s32 *) &modelRecord, tableIndex, recordIndex);
            if (modelRecord.mode >= 0 && modelRecord.mode <= gModelViewerState.savedArg) {
                gModelViewerSeenFlags[modelRecord.flagIndex] |= 2;
                gModelViewerState.listEntries[100 * tableIndex + keptCount] = recordIndex;
                keptCount++;
            } else if (modelRecord.mode == 512) {
                if (partyOwnsItem(modelRecord.category, modelRecord.itemId) != 0) {
                    gModelViewerState.listEntries[100 * tableIndex + keptCount] = recordIndex;
                    keptCount++;
                    gModelViewerSeenFlags[modelRecord.flagIndex] |= 2;
                } else if ((gModelViewerSeenFlags[modelRecord.flagIndex] & 2) != 0) {
                    gModelViewerState.listEntries[100 * tableIndex + keptCount] = recordIndex;
                    keptCount++;
                }
            }
        }
        gModelViewerState.listEntries[303 + tableIndex] = keptCount;
    }
}

/* .data: the tables the asm functions read, in address order. */
u32 gModelViewerKeyTable[3596] = {
    0x2000001u, 0x3000001u, 0, 0, 0, 0x2000002u, 0x3000001u, 0,
    0, 0, 0x2000003u, 0x3000001u, 0, 0, 0, 0x2000004u,
    0x3000001u, 0, 0, 0, 0x2000005u, 0x3000001u, 0, 0,
    0, 0x2000006u, 0x3000001u, 0, 0, 0, 0x2000007u, 0x3000001u,
    0, 0, 0, 0x2000008u, 0x3000001u, 0, 0, 0,
    0x2000009u, 0x3000001u, 0, 0, 0, 0x200000Au, 0x3000001u, 0,
    0, 0, 0x200000Bu, 0x3000001u, 0, 0, 0, 0x200000Cu,
    0x3000001u, 0, 0, 0, 0x200000Du, 0x3000001u, 0, 0,
    0, 0x200000Eu, 0x3000001u, 0, 0, 0, 0x200000Fu, 0x3000004u,
    0, 0, 0, 0x2000010u, 0x3000008u, 0, 0, 0,
    0x2000011u, 0x3000008u, 0, 0, 0, 0x2000012u, 0x3000008u, 0,
    0, 0, 0x2000013u, 0x3000008u, 0, 0, 0, 0x2000014u,
    0x3000008u, 0, 0, 0, 0x2000015u, 0x3000008u, 0, 0,
    0, 0x2000016u, 0x3000008u, 0, 0, 0, 0x2000017u, 0x3000008u,
    0, 0, 0, 0x2000018u, 0x3000006u, 0, 0, 0,
    0x2000019u, 0x3000006u, 0, 0, 0, 0x200001Au, 0x300000Bu, 0,
    0, 0, 0x200001Bu, 0x300000Bu, 0, 0, 0, 0x200001Cu,
    0x300000Bu, 0, 0, 0, 0x200001Du, 0x300000Cu, 0, 0,
    0, 0x200001Eu, 0x3000005u, 0, 0, 0, 0x200001Fu, 0x3000005u,
    0, 0, 0, 0x2000020u, 0x3000005u, 0, 0, 0,
    0x2000021u, 0x300000Au, 0, 0, 0, 0x2000022u, 0x300000Au, 0,
    0, 0, 0x2000023u, 0x300000Au, 0, 0, 0, 0x2000024u,
    0x3000007u, 0, 0, 0, 0x2000025u, 0x3000007u, 0, 0,
    0, 0x2000026u, 0x300000Du, 0, 0, 0, 0x2000027u, 0x300000Du,
    0, 0, 0, 0x2000028u, 0x300000Du, 0, 0, 0,
    0x2000029u, 0x300000Eu, 0, 0, 0, 0x200002Au, 0x300000Fu, 0,
    0, 0, 0x200002Bu, 0x300000Fu, 0, 0, 0, 0x200002Cu,
    0x3000001u, 0xA000027u, 0, 0, 0x200002Du, 0x3000001u, 0xA000027u, 0,
    0, 0x200002Eu, 0x3000001u, 0xA000027u, 0, 0, 0x200002Fu, 0x3000001u,
    0xA000027u, 0, 0, 0x2000030u, 0x3000004u, 0, 0, 0,
    0x2000031u, 0x3000008u, 0xA000024u, 0, 0, 0x2000032u, 0x3000008u, 0xA000024u,
    0, 0, 0x2000033u, 0x3000008u, 0xA000024u, 0, 0, 0x2000034u,
    0x3000008u, 0xA000024u, 0, 0, 0x2000035u, 0x3000008u, 0xA000024u, 0,
    0, 0x2000036u, 0x3000008u, 0xA000024u, 0, 0, 0x2000037u, 0x300000Bu,
    0xA000021u, 0, 0, 0x2000038u, 0x300000Bu, 0xA000021u, 0, 0,
    0x2000039u, 0x300000Bu, 0xA000021u, 0, 0, 0x200003Au, 0x3000005u, 0xA000020u,
    0, 0, 0x200003Bu, 0x3000005u, 0xA000020u, 0, 0, 0x200003Cu,
    0x3000005u, 0xA000020u, 0, 0, 0x200003Du, 0x300000Au, 0xA00001Du, 0,
    0, 0x200003Eu, 0x300000Au, 0xA00001Du, 0, 0, 0x200003Fu, 0x300000Au,
    0xA00001Du, 0, 0, 0x2000040u, 0x3000007u, 0xA00002Cu, 0, 0,
    0x2000041u, 0x3000007u, 0xA00002Cu, 0, 0, 0x2000042u, 0x300000Du, 0xA00001Cu,
    0, 0, 0x2000043u, 0x300000Du, 0xA00001Cu, 0, 0, 0x2000044u,
    0x300000Du, 0xA00001Cu, 0, 0, 0x2000045u, 0x300000Du, 0, 0,
    0, 0x2000046u, 0x3000006u, 0xA000026u, 0, 0, 0x2000047u, 0x3000006u,
    0xA000026u, 0, 0, 0x2000048u, 0x3000008u, 0xA000024u, 0, 0,
    0x2010001u, 0x300001Fu, 0, 0, 0, 0x2010002u, 0x300001Fu, 0,
    0, 0, 0x2010003u, 0x300001Fu, 0, 0, 0, 0x2010004u,
    0x300001Fu, 0, 0, 0, 0x2010005u, 0x300001Fu, 0, 0,
    0, 0x2010006u, 0x300001Fu, 0, 0, 0, 0x2010007u, 0x300001Fu,
    0, 0, 0, 0x2010008u, 0x300001Fu, 0, 0, 0,
    0x2010009u, 0, 0, 0, 0, 0x201000Au, 0, 0,
    0, 0, 0x201000Bu, 0x3000020u, 0, 0, 0, 0x201000Cu,
    0x3000020u, 0, 0, 0, 0x201000Du, 0x3000015u, 0, 0,
    0, 0x201000Eu, 0x3000015u, 0, 0, 0, 0x201000Fu, 0x3000031u,
    0, 0, 0, 0x2010010u, 0x3000031u, 0, 0, 0,
    0x2010011u, 0x3000031u, 0, 0, 0, 0x2010012u, 0x3000031u, 0,
    0, 0, 0x2010013u, 0x3000031u, 0, 0, 0, 0x2010014u,
    0x300002Eu, 0, 0, 0, 0x2010015u, 0x3000032u, 0, 0,
    0, 0x2010016u, 0x3000032u, 0, 0, 0, 0x2010017u, 0x3000017u,
    0, 0, 0, 0x2010018u, 0x3000026u, 0, 0, 0,
    0x2010019u, 0x3000026u, 0, 0, 0, 0x201001Au, 0x3000014u, 0,
    0, 0, 0x201001Bu, 0x3000014u, 0, 0, 0, 0x201001Cu,
    0x3000014u, 0, 0, 0, 0x201001Du, 0x3000022u, 0, 0,
    0, 0x201001Eu, 0x3000022u, 0, 0, 0, 0x201001Fu, 0x3000027u,
    0, 0, 0, 0x2010020u, 0x3000027u, 0, 0, 0,
    0x2010021u, 0, 0, 0, 0, 0x2010022u, 0, 0,
    0, 0, 0x2010023u, 0x300002Au, 0, 0, 0, 0x2010024u,
    0x300001Du, 0, 0, 0, 0x2010025u, 0x3000021u, 0, 0,
    0, 0x2010026u, 0x300002Fu, 0, 0, 0, 0x2010027u, 0x3000033u,
    0, 0, 0, 0x2010028u, 0x300001Eu, 0, 0, 0,
    0x2010029u, 0x300001Eu, 0, 0, 0, 0x201002Au, 0x3000019u, 0,
    0, 0, 0x201002Bu, 0x3000019u, 0, 0, 0, 0x201002Cu,
    0x3000019u, 0, 0, 0, 0x201002Du, 0x3000019u, 0, 0,
    0, 0x201002Eu, 0x3000034u, 0, 0, 0, 0x201002Fu, 0x3000034u,
    0, 0, 0, 0x2010030u, 0x3000024u, 0, 0, 0,
    0x2010031u, 0x300002Bu, 0, 0, 0, 0x2010032u, 0x3000016u, 0,
    0, 0, 0x2010033u, 0x3000028u, 0, 0, 0, 0x2010034u,
    0x3000030u, 0, 0, 0, 0x2010035u, 0x300001Cu, 0, 0,
    0, 0x2010036u, 0x3000025u, 0, 0, 0, 0x2010037u, 0x3000018u,
    0, 0, 0, 0x2010038u, 0x3000018u, 0, 0, 0,
    0x2010039u, 0xA00000Eu, 0, 0, 0, 0x201003Au, 0x300001Bu, 0,
    0, 0, 0x201003Bu, 0x3000029u, 0, 0, 0, 0x201003Cu,
    0x300002Cu, 0, 0, 0, 0x201003Du, 0x300002Du, 0, 0,
    0, 0x201003Eu, 0x3000035u, 0, 0, 0, 0x201003Fu, 0x3000036u,
    0, 0, 0, 0x2010040u, 0x3000037u, 0, 0, 0,
    0x2010041u, 0x3000032u, 0xA00002Bu, 0, 0, 0x2010042u, 0x3000020u, 0,
    0, 0, 0x2010043u, 0x3000015u, 0xA00001Bu, 0, 0, 0x2010044u,
    0x3000019u, 0xA00001Fu, 0, 0, 0x2010045u, 0x3000019u, 0xA00001Fu, 0,
    0, 0x2010046u, 0x3000019u, 0xA00001Eu, 0, 0, 0x2010047u, 0x300001Fu,
    0xA000022u, 0, 0, 0x2010048u, 0x300001Fu, 0xA000023u, 0, 0,
    0x2010049u, 0x300001Fu, 0, 0, 0, 0x201004Au, 0x300001Fu, 0xA000022u,
    0, 0, 0x201004Bu, 0x3000034u, 0xA00001Fu, 0, 0, 0x201004Cu,
    0x3000034u, 0xA00001Fu, 0, 0, 0x201004Du, 0x300002Eu, 0xA000028u, 0,
    0, 0x201004Eu, 0x3000018u, 0, 0, 0, 0x201004Fu, 0x3000022u,
    0xA000025u, 0, 0, 0x2010050u, 0x3000031u, 0xA000029u, 0, 0,
    0x2010051u, 0x3000031u, 0xA00002Au, 0, 0, 0x2010052u, 0x3000031u, 0xA00002Au,
    0, 0, 0x2010053u, 0x3000031u, 0xA000029u, 0, 0, 0x2060001u,
    0x3000012u, 0, 0x3F4CCCCDu, 0, 0x2060002u, 0x3000010u, 0, 0,
    0, 0x2060003u, 0x3000010u, 0, 0, 0, 0x2060004u, 0x3000011u,
    0, 0, 0, 0x2060005u, 0x3000013u, 0, 0, 0,
    0x2060006u, 0x3000013u, 0, 0, 0, 0x2070001u, 0xA00000Fu, 0,
    0, 0, 0x2070002u, 0xA000010u, 0, 0, 0, 0x2070003u,
    0xA000011u, 0, 0, 0, 0x2070004u, 0xA000012u, 0, 0,
    0, 0x2070005u, 0xA000013u, 0, 0, 0, 0x2070006u, 0xA000014u,
    0, 0, 0, 0x2050001u, 0x301000Fu, 0, 0, 0,
    0x2050002u, 0x3010010u, 0, 0, 0, 0x2050003u, 0x3010011u, 0,
    0, 0, 0x2050004u, 0x3010012u, 0, 0, 0, 0x2050005u,
    0x3010013u, 0, 0, 0, 0x2050006u, 0x3010014u, 0, 0,
    0, 0x2050007u, 0x3010015u, 0, 0, 0, 0x2050008u, 0x3010016u,
    0, 0x3FB33333u, 0x3F800000u, 0x2050009u, 0x3010017u, 0, 0, 0,
    0x205000Au, 0x3010018u, 0, 0, 0, 0x205000Bu, 0x3010019u, 0,
    0, 0, 0x205000Cu, 0x301001Au, 0, 0, 0, 0x205000Du,
    0x301001Bu, 0, 0, 0, 0x205000Eu, 0x301001Cu, 0, 0,
    0, 0x205000Fu, 0x301001Du, 0, 0, 0, 0x2050010u, 0x301001Eu,
    0, 0, 0, 0x2050011u, 0x301001Fu, 0, 0, 0,
    0x2050012u, 0x3010020u, 0, 0, 0, 0x2050013u, 0x3010021u, 0,
    0, 0, 0x2050014u, 0x3010022u, 0, 0, 0, 0x2050015u,
    0x3010023u, 0, 0, 0, 0x2050016u, 0x3010024u, 0, 0,
    0, 0x2050017u, 0x3010025u, 0, 0, 0, 0x2050018u, 0x3010026u,
    0, 0, 0, 0x2050019u, 0x3010027u, 0, 0, 0,
    0x205001Au, 0x3010028u, 0, 0, 0, 0x205001Bu, 0x3010029u, 0,
    0, 0, 0x205001Cu, 0x301002Au, 0, 0, 0, 0x205001Du,
    0x301002Bu, 0, 0, 0, 0x205001Eu, 0x301002Cu, 0, 0,
    0, 0x205001Fu, 0x301002Du, 0, 0, 0, 0x2050020u, 0x301002Eu,
    0, 0, 0, 0x2050021u, 0x301002Fu, 0, 0, 0,
    0x2050022u, 0x3010030u, 0, 0, 0, 0x2050023u, 0x3010031u, 0,
    0, 0, 0x2050024u, 0x3010032u, 0, 0, 0, 0x2050025u,
    0x3010033u, 0, 0, 0, 0x2050026u, 0x3010034u, 0, 0,
    0, 0x2050027u, 0x3010035u, 0, 0, 0, 0x2050028u, 0x3010036u,
    0, 0, 0, 0x2050029u, 0x3010037u, 0, 0, 0,
    0x205002Au, 0x3010038u, 0, 0, 0, 0x205002Bu, 0x3010039u, 0,
    0, 0x3F800000u, 0x205002Cu, 0x301003Au, 0, 0, 0, 0x205002Du,
    0x301003Bu, 0, 0, 0, 0x205002Eu, 0x301003Cu, 0, 0,
    0, 0x205002Fu, 0x301003Du, 0, 0, 0, 0x2050030u, 0x301003Eu,
    0, 0, 0, 0x2050031u, 0x301003Fu, 0, 0, 0,
    0x2050032u, 0x3010040u, 0, 0, 0, 0x2050033u, 0x3010041u, 0,
    0, 0, 0x2050034u, 0x3010042u, 0, 0, 0, 0x2050035u,
    0x3010043u, 0, 0, 0, 0x2050036u, 0x3010044u, 0, 0,
    0, 0x2050037u, 0x3010045u, 0, 0, 0x3F800000u, 0x2050038u, 0x3010046u,
    0, 0, 0, 0x2050039u, 0x3010047u, 0, 0, 0,
    0x205003Au, 0x3010048u, 0, 0, 0, 0x205003Bu, 0x3010049u, 0,
    0, 0, 0x205003Cu, 0x301004Au, 0, 0, 0, 0x205003Du,
    0x301004Bu, 0, 0, 0, 0x205003Eu, 0x301004Cu, 0, 0,
    0, 0x205003Fu, 0x301004Du, 0, 0, 0, 0x2050040u, 0x301004Eu,
    0, 0, 0, 0x2050041u, 0x301004Fu, 0, 0, 0,
    0x2050042u, 0x3010050u, 0, 0, 0, 0x2050043u, 0x3010051u, 0,
    0, 0, 0x2050044u, 0x3010052u, 0, 0, 0, 0x2050045u,
    0x3010053u, 0, 0, 0, 0x2050046u, 0x3010054u, 0, 0,
    0, 0x2050047u, 0x3010055u, 0, 0, 0, 0x2050048u, 0x3010056u,
    0, 0x3FC00000u, 0, 0x2050049u, 0x3010057u, 0, 0, 0,
    0x205004Au, 0x3010058u, 0, 0, 0x41500000u, 0x205004Bu, 0x3010059u, 0,
    0, 0, 0x205004Cu, 0x301005Au, 0, 0x3FC00000u, 0, 0x205004Du,
    0x301005Bu, 0, 0, 0, 0x205004Eu, 0x301005Cu, 0, 0,
    0, 0x205004Fu, 0x301005Du, 0, 0, 0, 0x2050050u, 0x301005Eu,
    0, 0, 0, 0x2050051u, 0x301005Fu, 0, 0, 0,
    0x2050052u, 0x3010060u, 0, 0, 0, 0x2050053u, 0x3010061u, 0,
    0, 0, 0x2050054u, 0x3010062u, 0, 0, 0, 0x2050055u,
    0x3010063u, 0, 0, 0x3F000000u, 0x2050056u, 0x3010064u, 0, 0,
    0, 0x2050057u, 0x3010065u, 0, 0, 0x3F000000u, 0x2050058u, 0x3010066u,
    0, 0, 0, 0x2050059u, 0x3010067u, 0, 0, 0,
    0x205005Au, 0x3010068u, 0, 0, 0, 0x205005Bu, 0x3010069u, 0,
    0, 0, 0x205005Cu, 0x301006Au, 0, 0, 0, 0x205005Du,
    0x301006Bu, 0, 0, 0, 0x205005Eu, 0x301006Cu, 0, 0,
    0, 0x205005Fu, 0x301006Du, 0, 0, 0, 0x2050060u, 0x301006Eu,
    0, 0, 0, 0x2050061u, 0x301006Fu, 0, 0, 0,
    0x2050062u, 0x3010070u, 0, 0, 0, 0x2050063u, 0x3010071u, 0,
    0, 0, 0x2050064u, 0x3010072u, 0, 0, 0, 0x2050065u,
    0x3010073u, 0, 0, 0, 0x2050066u, 0x3010074u, 0, 0,
    0, 0x2050067u, 0x3010075u, 0, 0, 0, 0x2050068u, 0x3010076u,
    0, 0, 0, 0x2050069u, 0x3010077u, 0, 0, 0,
    0x205006Au, 0x3010078u, 0, 0, 0, 0x205006Bu, 0x3010079u, 0,
    0, 0, 0x205006Cu, 0x301007Au, 0, 0, 0, 0x205006Du,
    0x301007Bu, 0, 0, 0, 0x205006Eu, 0x301007Cu, 0, 0,
    0, 0x205006Fu, 0x301007Du, 0, 0, 0, 0x2050070u, 0x301007Eu,
    0, 0, 0, 0x2050071u, 0x301007Fu, 0, 0, 0,
    0x2050072u, 0x3010080u, 0, 0, 0, 0x2050073u, 0x3010081u, 0,
    0, 0, 0x2050074u, 0x3010082u, 0, 0, 0, 0x2050075u,
    0x3010083u, 0, 0, 0x41500000u, 0x2050076u, 0x3010084u, 0, 0,
    0x41500000u, 0x2050077u, 0x3010085u, 0, 0, 0, 0x2050078u, 0x3010086u,
    0, 0, 0, 0x2050079u, 0x3010087u, 0, 0, 0,
    0x205007Au, 0x3010088u, 0, 0, 0, 0x205007Bu, 0x3010089u, 0,
    0, 0, 0x205007Cu, 0x301008Au, 0, 0x3F4CCCCDu, 0xBF800000u, 0x205007Du,
    0x301008Bu, 0, 0, 0, 0x205007Eu, 0x301008Cu, 0, 0,
    0, 0x205007Fu, 0x301008Du, 0, 0x3F4CCCCDu, 0, 0x2050080u, 0x301008Eu,
    0, 0, 0, 0x2050081u, 0x301008Fu, 0, 0, 0,
    0x2050082u, 0x3010090u, 0, 0, 0, 0x2050083u, 0xA000019u, 0,
    0, 0, 0x2050084u, 0x3010092u, 0, 0, 0, 0x2050085u,
    0x3010093u, 0, 0, 0, 0x2050086u, 0x3010094u, 0, 0,
    0, 0x2050087u, 0x3010095u, 0, 0, 0, 0x2050088u, 0x3010096u,
    0, 0, 0, 0x2050089u, 0x3010097u, 0, 0, 0,
    0x205008Au, 0x3010098u, 0, 0, 0, 0x205008Bu, 0x3010099u, 0,
    0, 0, 0x205008Cu, 0x301009Au, 0, 0, 0, 0x205008Du,
    0x301009Bu, 0, 0, 0, 0x205008Eu, 0x301009Cu, 0, 0,
    0, 0x205008Fu, 0x301009Du, 0, 0x3F19999Au, 0xC1200000u, 0x2050090u, 0x301009Eu,
    0, 0, 0, 0x2050091u, 0x301009Fu, 0, 0, 0,
    0x2050092u, 0x30100A0u, 0, 0, 0, 0x2050093u, 0x30100A1u, 0,
    0x3FC00000u, 0x41200000u, 0x2050094u, 0x30100A2u, 0, 0, 0, 0x2050095u,
    0x30100A3u, 0, 0, 0, 0x2050096u, 0x30100A4u, 0, 0,
    0, 0x2050097u, 0x30100A5u, 0, 0, 0, 0x2050098u, 0x30100A6u,
    0, 0, 0, 0x2050099u, 0x30100A7u, 0, 0, 0,
    0x205009Au, 0x30100A8u, 0, 0, 0, 0x205009Bu, 0x30100A9u, 0,
    0, 0, 0x205009Cu, 0x30100AAu, 0, 0, 0, 0x205009Du,
    0x30100ABu, 0, 0, 0, 0x205009Eu, 0x30100ACu, 0, 0,
    0, 0x2040001u, 0, 0, 0, 0, 0x2040002u, 0,
    0, 0, 0, 0x2040003u, 0xA000001u, 0, 0, 0,
    0x2040004u, 0xA000002u, 0, 0, 0, 0x2040005u, 0xA000003u, 0,
    0, 0, 0x2040006u, 0xA000004u, 0, 0, 0, 0x2040007u,
    0xA000005u, 0, 0, 0, 0x2040008u, 0, 0, 0,
    0, 0x2040009u, 0, 0, 0, 0, 0x204000Au, 0,
    0, 0, 0, 0x204000Bu, 0, 0, 0, 0,
    0x204000Cu, 0, 0, 0, 0, 0x204000Du, 0, 0,
    0, 0, 0x204000Eu, 0, 0, 0, 0, 0x204000Fu,
    0, 0, 0, 0, 0x2040010u, 0, 0, 0,
    0, 0x2040011u, 0, 0, 0, 0, 0x2040012u, 0,
    0, 0, 0, 0x2040013u, 0, 0, 0, 0,
    0x2040014u, 0, 0, 0, 0, 0x2040015u, 0, 0,
    0, 0, 0x2040016u, 0, 0, 0, 0, 0x2040017u,
    0, 0, 0, 0, 0x2040018u, 0, 0, 0,
    0, 0x2040019u, 0, 0, 0, 0, 0x204001Au, 0,
    0, 0, 0, 0x204001Bu, 0xA000006u, 0, 0, 0,
    0x204001Cu, 0xA000007u, 0, 0, 0, 0x204001Du, 0xA000008u, 0,
    0, 0, 0x204001Eu, 0, 0, 0, 0, 0x204001Fu,
    0, 0, 0, 0, 0x2040020u, 0, 0, 0,
    0, 0x2040021u, 0, 0, 0, 0, 0x2040022u, 0xA000009u,
    0, 0, 0, 0x2040023u, 0, 0, 0, 0,
    0x2040024u, 0, 0, 0, 0, 0x2040025u, 0, 0,
    0, 0, 0x2040026u, 0, 0, 0, 0, 0x2040027u,
    0, 0, 0, 0, 0x2040028u, 0, 0, 0,
    0, 0x2040029u, 0, 0, 0, 0, 0x204002Au, 0,
    0, 0, 0, 0x204002Bu, 0, 0, 0, 0,
    0x204002Cu, 0, 0, 0, 0, 0x204002Du, 0, 0,
    0, 0, 0x204002Eu, 0, 0, 0, 0, 0x204002Fu,
    0, 0, 0, 0, 0x2040030u, 0, 0, 0,
    0, 0x2040031u, 0, 0, 0, 0, 0x2040032u, 0,
    0, 0, 0, 0x2040033u, 0, 0, 0, 0,
    0x2040034u, 0, 0, 0, 0, 0x2040035u, 0, 0,
    0, 0, 0x2040036u, 0, 0, 0, 0, 0x2040037u,
    0, 0, 0, 0, 0x2040038u, 0, 0, 0,
    0, 0x2040039u, 0, 0, 0, 0, 0x204003Au, 0,
    0, 0, 0, 0x204003Bu, 0, 0, 0, 0,
    0x204003Cu, 0, 0, 0, 0, 0x204003Du, 0, 0,
    0, 0, 0x204003Eu, 0, 0, 0, 0, 0x204003Fu,
    0, 0, 0, 0, 0x2040040u, 0, 0, 0,
    0, 0x2040041u, 0, 0, 0, 0, 0x2040042u, 0,
    0, 0, 0, 0x2040043u, 0, 0, 0, 0,
    0x2040044u, 0, 0, 0, 0, 0x2040045u, 0, 0,
    0, 0, 0x2040046u, 0, 0, 0, 0, 0x2040047u,
    0, 0, 0, 0, 0x2040048u, 0, 0, 0,
    0, 0x2040049u, 0, 0, 0, 0, 0x204004Au, 0,
    0, 0, 0, 0x204004Bu, 0, 0, 0, 0,
    0x204004Cu, 0, 0, 0, 0, 0x204004Du, 0, 0,
    0, 0, 0x204004Eu, 0, 0, 0, 0, 0x204004Fu,
    0, 0, 0, 0, 0x2040050u, 0, 0, 0,
    0, 0x2040051u, 0, 0, 0, 0, 0x2040052u, 0,
    0, 0, 0, 0x2040053u, 0, 0, 0, 0,
    0x2040054u, 0, 0, 0, 0, 0x2040055u, 0, 0,
    0, 0, 0x2040056u, 0, 0, 0, 0, 0x2040057u,
    0, 0, 0, 0, 0x2040058u, 0, 0, 0,
    0, 0x2040059u, 0, 0, 0, 0, 0x204005Au, 0,
    0, 0, 0, 0x204005Bu, 0, 0, 0, 0,
    0x204005Cu, 0, 0, 0, 0, 0x204005Du, 0, 0,
    0, 0, 0x204005Eu, 0, 0, 0, 0, 0x204005Fu,
    0, 0, 0, 0, 0x2040060u, 0, 0, 0,
    0, 0x2040061u, 0, 0, 0, 0, 0x2040062u, 0,
    0, 0, 0, 0x2040063u, 0, 0, 0, 0,
    0x2040064u, 0, 0, 0, 0, 0x2040065u, 0, 0,
    0, 0, 0x2040066u, 0, 0, 0, 0, 0x2040067u,
    0, 0, 0, 0, 0x2040068u, 0, 0, 0,
    0, 0x2040069u, 0, 0, 0, 0, 0x204006Au, 0,
    0, 0, 0, 0x204006Bu, 0xA00000Au, 0, 0, 0,
    0x204006Cu, 0, 0, 0, 0, 0x204006Du, 0, 0,
    0, 0, 0x204006Eu, 0, 0, 0, 0, 0x204006Fu,
    0, 0, 0, 0, 0x2040070u, 0, 0, 0,
    0, 0x2040071u, 0, 0, 0, 0, 0x2040072u, 0,
    0, 0, 0, 0x2040073u, 0, 0, 0, 0,
    0x2040074u, 0, 0, 0, 0, 0x2040075u, 0, 0,
    0, 0, 0x2040076u, 0, 0, 0, 0, 0x2040077u,
    0, 0, 0, 0, 0x2040078u, 0, 0, 0,
    0, 0x2040079u, 0, 0, 0, 0, 0x204007Au, 0,
    0, 0, 0, 0x204007Bu, 0, 0, 0, 0,
    0x204007Cu, 0, 0, 0, 0, 0x204007Du, 0, 0,
    0, 0, 0x204007Eu, 0, 0, 0, 0, 0x204007Fu,
    0, 0, 0, 0, 0x2040080u, 0, 0, 0,
    0, 0x2040081u, 0, 0, 0, 0, 0x2040082u, 0,
    0, 0, 0, 0x2040083u, 0, 0, 0, 0,
    0x2040084u, 0, 0, 0, 0, 0x2040085u, 0, 0,
    0, 0, 0x2040086u, 0, 0, 0, 0, 0x2040087u,
    0, 0, 0, 0, 0x2040088u, 0, 0, 0,
    0, 0x2040089u, 0, 0, 0, 0, 0x204008Au, 0,
    0, 0, 0, 0x204008Bu, 0, 0, 0, 0,
    0x204008Cu, 0, 0, 0, 0, 0x204008Du, 0, 0,
    0, 0, 0x204008Eu, 0, 0, 0, 0, 0x204008Fu,
    0, 0, 0, 0, 0x2040090u, 0, 0, 0,
    0, 0x2040091u, 0, 0, 0, 0, 0x2040092u, 0,
    0, 0, 0, 0x2040093u, 0, 0, 0, 0,
    0x2040094u, 0, 0, 0, 0, 0x2040095u, 0, 0,
    0, 0, 0x2040096u, 0, 0, 0, 0, 0x2040097u,
    0, 0, 0, 0, 0x2040098u, 0, 0, 0,
    0, 0x2040099u, 0, 0, 0, 0, 0x204009Au, 0,
    0, 0, 0, 0x204009Bu, 0, 0, 0, 0,
    0x204009Cu, 0, 0, 0, 0, 0x204009Du, 0, 0,
    0, 0, 0x204009Eu, 0, 0, 0, 0, 0x204009Fu,
    0, 0, 0, 0, 0x20400A0u, 0, 0, 0,
    0, 0x20400A1u, 0, 0, 0, 0, 0x20400A2u, 0,
    0, 0, 0, 0x20400A3u, 0, 0, 0, 0,
    0x20400A4u, 0, 0, 0, 0, 0x20400A5u, 0xA00000Bu, 0,
    0, 0, 0x20400A6u, 0, 0, 0, 0, 0x20400A7u,
    0, 0, 0, 0, 0x20400A8u, 0, 0, 0,
    0, 0x20400A9u, 0, 0, 0, 0, 0x20400AAu, 0,
    0, 0, 0, 0x20400ABu, 0, 0, 0, 0,
    0x20400ACu, 0, 0, 0, 0, 0x20400ADu, 0, 0,
    0, 0, 0x20400AEu, 0, 0, 0, 0, 0x20400AFu,
    0, 0, 0, 0, 0x20400B0u, 0, 0, 0,
    0, 0x20400B1u, 0, 0, 0, 0, 0x20400B2u, 0,
    0, 0, 0, 0x20400B3u, 0, 0, 0, 0,
    0x20400B4u, 0, 0, 0, 0, 0x20400B5u, 0, 0,
    0, 0, 0x20400B6u, 0xA00000Cu, 0, 0, 0, 0x20400B7u,
    0, 0, 0, 0, 0x20400B8u, 0, 0, 0,
    0, 0x20400B9u, 0, 0, 0, 0, 0x20400BAu, 0,
    0, 0, 0, 0x20400BBu, 0, 0, 0, 0,
    0x20400BCu, 0, 0, 0, 0, 0x20400BDu, 0, 0,
    0, 0, 0x20400BEu, 0, 0, 0, 0, 0x20400BFu,
    0, 0, 0, 0, 0x20400C0u, 0, 0, 0,
    0, 0x20400C1u, 0, 0, 0, 0, 0x20400C2u, 0,
    0, 0, 0, 0x20400C3u, 0, 0, 0, 0,
    0x20400C4u, 0, 0, 0, 0, 0x20400C5u, 0, 0,
    0, 0, 0x20400C6u, 0, 0, 0, 0, 0x20400C7u,
    0, 0, 0, 0, 0x20400C8u, 0, 0, 0,
    0, 0x20400C9u, 0, 0, 0, 0, 0x20400CAu, 0,
    0, 0, 0, 0x20400CBu, 0, 0, 0, 0,
    0x20400CCu, 0, 0, 0, 0, 0x20400CDu, 0, 0,
    0, 0, 0x20400CEu, 0, 0, 0, 0, 0x20400CFu,
    0, 0, 0, 0, 0x20400D0u, 0, 0, 0,
    0, 0x20400D1u, 0, 0, 0, 0, 0x20400D2u, 0,
    0, 0, 0, 0x20400D3u, 0, 0, 0, 0,
    0x20400D4u, 0, 0, 0, 0, 0x20400D5u, 0, 0,
    0, 0, 0x20400D6u, 0, 0, 0, 0, 0x20400D7u,
    0, 0, 0, 0, 0x20400D8u, 0, 0, 0,
    0, 0x20400D9u, 0, 0, 0, 0, 0x20400DAu, 0,
    0, 0, 0, 0x20400DBu, 0, 0, 0, 0,
    0x20400DCu, 0, 0, 0, 0, 0x20400DDu, 0, 0,
    0, 0, 0x20400DEu, 0, 0, 0, 0, 0x20400DFu,
    0, 0, 0, 0, 0x20400E0u, 0, 0, 0,
    0, 0x20400E1u, 0, 0, 0, 0, 0x20400E2u, 0,
    0, 0, 0, 0x20400E3u, 0, 0, 0, 0,
    0x20400E4u, 0, 0, 0, 0, 0x20400E5u, 0, 0,
    0, 0, 0x20400E6u, 0, 0, 0, 0, 0x20400E7u,
    0, 0, 0, 0, 0x20400E8u, 0, 0, 0,
    0, 0x20400E9u, 0, 0, 0, 0, 0x20400EAu, 0,
    0, 0, 0, 0x20400EBu, 0, 0, 0, 0,
    0x20400ECu, 0, 0, 0, 0, 0x20400EDu, 0, 0,
    0, 0, 0x20400EEu, 0, 0, 0, 0, 0x20400EFu,
    0, 0, 0, 0, 0x20400F0u, 0, 0, 0,
    0, 0x20400F1u, 0, 0, 0, 0, 0x20400F2u, 0,
    0, 0, 0, 0x20400F3u, 0, 0, 0, 0,
    0x20400F4u, 0, 0, 0, 0, 0x20400F5u, 0, 0,
    0, 0, 0x20400F6u, 0, 0, 0, 0, 0x20400F7u,
    0, 0, 0, 0, 0x20400F8u, 0, 0, 0,
    0, 0x20400F9u, 0, 0, 0, 0, 0x20400FAu, 0,
    0, 0, 0, 0x20400FBu, 0, 0, 0, 0,
    0x20400FCu, 0, 0, 0, 0, 0x20400FDu, 0, 0,
    0, 0, 0x20400FEu, 0, 0, 0, 0, 0x20400FFu,
    0, 0, 0, 0, 0x2040100u, 0, 0, 0,
    0, 0x2040101u, 0xA00000Du, 0, 0, 0, 0x2040102u, 0,
    0, 0, 0, 0x2040103u, 0, 0, 0, 0,
    0x2040104u, 0, 0, 0, 0, 0x2040105u, 0, 0,
    0, 0, 0x2040106u, 0, 0, 0, 0, 0x2040107u,
    0, 0, 0, 0, 0x2040108u, 0, 0, 0,
    0, 0x2040109u, 0, 0, 0, 0, 0x204010Au, 0,
    0, 0, 0, 0x204010Bu, 0, 0, 0, 0,
    0x204010Cu, 0, 0, 0, 0, 0x204010Du, 0, 0,
    0, 0, 0x204010Eu, 0, 0, 0, 0, 0x204010Fu,
    0, 0, 0, 0, 0x2040110u, 0, 0, 0,
    0, 0x2040111u, 0, 0, 0, 0, 0x2040112u, 0,
    0, 0, 0, 0x2040113u, 0, 0, 0, 0,
    0x2040114u, 0, 0, 0, 0, 0x2040115u, 0, 0,
    0, 0, 0x2040116u, 0, 0, 0, 0, 0x2040117u,
    0, 0, 0, 0, 0x2040118u, 0, 0, 0,
    0, 0x2040119u, 0, 0, 0, 0, 0x204011Au, 0,
    0, 0, 0, 0x204011Bu, 0, 0, 0, 0,
    0x204011Cu, 0, 0, 0, 0, 0x204011Du, 0, 0,
    0, 0, 0x204011Eu, 0, 0, 0, 0, 0x204011Fu,
    0, 0, 0, 0, 0x2040120u, 0, 0, 0,
    0, 0x2040121u, 0, 0, 0, 0, 0x2040122u, 0,
    0, 0, 0, 0x2040123u, 0, 0, 0, 0,
    0x2040124u, 0, 0, 0, 0, 0x2040125u, 0, 0,
    0, 0, 0x2040126u, 0, 0, 0, 0, 0x2040127u,
    0, 0, 0, 0, 0x2040128u, 0, 0, 0,
    0, 0x2040129u, 0, 0, 0, 0, 0x204012Au, 0,
    0, 0, 0, 0x204012Bu, 0, 0, 0, 0,
    0x204012Cu, 0, 0, 0, 0, 0x204012Du, 0, 0,
    0, 0, 0x204012Eu, 0, 0, 0, 0, 0x204012Fu,
    0, 0, 0, 0, 0x2040130u, 0, 0, 0,
    0, 0x2040131u, 0, 0, 0, 0, 0x2040132u, 0,
    0, 0, 0, 0x2040133u, 0, 0, 0, 0,
    0x2040134u, 0, 0, 0, 0, 0x2040135u, 0, 0,
    0, 0, 0x2040136u, 0, 0, 0, 0, 0x2040137u,
    0, 0, 0, 0, 0x2040138u, 0, 0, 0,
    0, 0x2040139u, 0, 0, 0, 0, 0x204013Au, 0,
    0, 0, 0, 0x204013Bu, 0, 0, 0, 0,
    0x204013Cu, 0, 0, 0, 0, 0x204013Du, 0, 0,
    0, 0, 0x204013Eu, 0, 0, 0, 0, 0x204013Fu,
    0, 0, 0, 0, 0x2040140u, 0, 0, 0,
    0, 0x2040141u, 0, 0, 0, 0, 0x2040142u, 0,
    0, 0, 0, 0x2040143u, 0, 0, 0, 0,
    0x2040144u, 0, 0, 0, 0, 0x2040145u, 0, 0,
    0, 0, 0x2040146u, 0, 0, 0, 0, 0x2040147u,
    0, 0, 0, 0, 0x2040148u, 0, 0, 0,
    0, 0x2040149u, 0, 0, 0, 0, 0x204014Au, 0,
    0, 0, 0, 0x204014Bu, 0, 0, 0, 0,
    0x204014Cu, 0, 0, 0, 0, 0x204014Du, 0, 0,
    0, 0, 0x204014Eu, 0, 0, 0, 0, 0x204014Fu,
    0, 0, 0, 0, 0x2040150u, 0, 0, 0,
    0, 0x2040151u, 0, 0, 0, 0, 0x2040152u, 0,
    0, 0, 0, 0x2040153u, 0, 0, 0, 0,
    0x2040154u, 0, 0, 0, 0, 0x2040155u, 0, 0,
    0, 0, 0x2040156u, 0, 0, 0, 0, 0x2040157u,
    0, 0, 0, 0, 0x2040158u, 0, 0, 0,
    0, 0x2040159u, 0, 0, 0, 0, 0x204015Au, 0,
    0, 0, 0, 0x204015Bu, 0, 0, 0, 0,
    0x204015Cu, 0, 0, 0, 0, 0x204015Du, 0, 0,
    0, 0, 0x204015Eu, 0, 0, 0, 0, 0x204015Fu,
    0, 0, 0, 0, 0x2040160u, 0, 0, 0,
    0, 0x2040161u, 0, 0, 0, 0, 0x2040162u, 0,
    0, 0, 0, 0x2040163u, 0, 0, 0, 0,
    0x2040164u, 0, 0, 0, 0, 0x2040165u, 0, 0,
    0, 0, 0x2040166u, 0, 0, 0, 0, 0x2040167u,
    0, 0, 0, 0, 0x2040168u, 0, 0, 0,
    0, 0x2040169u, 0, 0, 0, 0, 0x204016Au, 0,
    0, 0, 0, 0x204016Bu, 0, 0, 0, 0,
    0x204016Cu, 0, 0, 0, 0, 0x204016Du, 0, 0,
    0, 0, 0x204016Eu, 0, 0, 0, 0, 0x204016Fu,
    0, 0, 0, 0, 0x2040170u, 0, 0, 0,
    0, 0x2040171u, 0, 0, 0, 0, 0x2040172u, 0,
    0, 0, 0, 0x2040173u, 0, 0, 0, 0,
    0x2040174u, 0, 0, 0, 0, 0x2040175u, 0, 0,
    0, 0, 0x2040176u, 0, 0, 0, 0, 0x2040177u,
    0, 0, 0, 0, 0x2040178u, 0, 0, 0,
    0, 0x2040179u, 0, 0, 0, 0, 0x204017Au, 0,
    0, 0, 0, 0x204017Bu, 0, 0, 0, 0,
    0x204017Cu, 0, 0, 0, 0, 0x204017Du, 0, 0,
    0, 0, 0x204017Eu, 0, 0, 0, 0, 0x204017Fu,
    0, 0, 0, 0, 0x2040180u, 0, 0, 0,
    0, 0x2040181u, 0, 0, 0, 0, 0x2040182u, 0,
    0, 0, 0, 0x2040183u, 0, 0, 0, 0,
    0x2040184u, 0, 0, 0, 0, 0x2040185u, 0, 0,
    0, 0, 0x2080001u, 0xA000015u, 0, 0, 0, 0x2080002u,
    0xA000016u, 0, 0, 0, 0x2080003u, 0xA000017u, 0, 0,
    0, 0x2080004u, 0xA000018u, 0, 0, 0, 0, 0,
    0, 0, 0, 0
};

u32 gModelViewerFaceModels[48] = {
    0x200002Cu, 0x200002Du, 0x200002Eu, 0x200002Fu, 0x2000030u, 0x2000031u, 0x2000032u, 0x2000033u,
    0x2000034u, 0x2000035u, 0x2000036u, 0x2000037u, 0x2000038u, 0x2000039u, 0x200003Au, 0x200003Bu,
    0x200003Cu, 0x200003Du, 0x200003Eu, 0x200003Fu, 0x2000040u, 0x2000041u, 0x2000042u, 0x2000043u,
    0x2000044u, 0x2000046u, 0x2000047u, 0x2010041u, 0x2010042u, 0x2010043u, 0x2010044u, 0x2010045u,
    0x2010046u, 0x2010047u, 0x2010048u, 0x2010049u, 0x201004Au, 0x201004Bu, 0x201004Cu, 0x201004Du,
    0x201004Eu, 0x201004Fu, 0x2010050u, 0x2010051u, 0x2010052u, 0x2010053u, 0x2060006u, 0
};

float modelViewerLayout[20] = {
    13.0f, 47.0f, 13.0f, 47.0f, 27.0f, 64.0f, 327.0f, 47.0f,
    336.0f, 64.0f, 303.0f, 47.0f, 160.0f, 327.0f, 13.0f, 94.0f,
    173.0f, 94.0f, 0.0f, 0.0f
};

/* .sdata */
s32 modelViewerLastListRow = 0;

char modelViewerNumberFormat[4] = "%d";

extern s32 gModelViewerSidePlaneBlock[132];
extern unsigned char gModelViewerModelCursorStorage[96];

/* .bss: the model viewer state block, the whole .bss of this file (0x006052A0..0x006069CC). gModelViewerSidePlaneBlock,
   gModelViewerModelCursorStorage and gModelViewerSlotGrid are splat labels inside it, resolved by address; the code
   reaches past gModelViewerStateBlock + 0x1000 into them. */
u8 gModelViewerStateBlock[0x172C];
