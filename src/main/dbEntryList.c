#include "common.h"

typedef int s32;

extern s32 gModelViewerListCounts[];

/* Returns entry listIndex of gModelViewerListCounts (the kept model counts that the model viewer lists use). */
s32 modelViewerListCountGet(s32 listIndex) {
    return gModelViewerListCounts[listIndex];
}

struct DbContextListView;
extern struct DbContextListView *gDbEntryListContext[];

/* Stores the Database context in the handle slot gDbEntryListContext[0], the first word of gDbEntryListState, the entry list block. */
void dbEntryListContextSet(struct DbContextListView *context) {
    gDbEntryListContext[0] = context;
}

/* One bank record of the Database context (0x24 bytes, from +0x08; the context holds bank b at frames[b + 1]):
   unlocked entry count, percentage, title text, unlocked entries before the bank and the saved entry cursor. */
typedef struct DbBankRecord {
    s32 entryCount;
    s32 percent;
    unsigned char unmodeled_08[4];
    s32 titleText;
    s32 unlockedBefore;
    s32 entryRow;
    s32 entryPosition;
    s32 windowStart;
    s32 unmodeled_20;
} DbBankRecord;

/* Placement of one entry number: bank and record index of its record. */
typedef struct DbRecordPlacement {
    short unmodeled_00;
    short recordIndex;
} DbRecordPlacement;

/* The Database context (gDatabaseContextBlock) as the entry list sees it: current bank, category cursor (row, position, window
   start), entry cursor (row, position, window start), help text, entry name and the placement tables. */
typedef struct DbContextListView {
    s32 unmodeled_0000[2];
    DbBankRecord frames[30];
    unsigned char unmodeled_0440[0xC];
    s32 currentBank;
    s32 entryPositionCopy;
    unsigned char unmodeled_0454[4];
    s32 categoryRow;
    s32 categoryPosition;
    s32 categoryWindowStart;
    s32 entryRow;
    s32 entryPosition;
    s32 windowStart;
    unsigned char unmodeled_0470[0x24];
    s32 helpText;
    s32 entryName;
    unsigned char unmodeled_049C[4];
    s32 listedBanks[30];
    DbRecordPlacement recordPlacements[1024];
    s32 placedRecords[1024];
} DbContextListView;

typedef struct DbEntryRecord {
    s32 unmodeled_00;
    s32 flagIndex;
    unsigned char unmodeled_08[0xC];
    s32 count;
    unsigned char unmodeled_18[0xC];
    unsigned char *labels[3];
    unsigned char unmodeled_30[0x98];
} DbEntryRecord;

typedef struct ListCursor {
    s32 movedPending;
    s32 position;
    s32 lastItemIndex;
    s32 windowStart;
    s32 cursorRow;
    s32 lastRowIndex;
    s32 positionSaved;
    s32 buttonPair;
    s32 pageJumpSource;
    signed char wrapMode;
} ListCursor;

typedef struct DbEntryListRow {
    s32 active;
    unsigned char unmodeled_04[32];
} DbEntryListRow;

typedef struct DbEntryListRows {
    unsigned char unmodeled_00[0x30];
    DbEntryListRow rows[64];
} DbEntryListRows;

s32 listCursorGetWindowStart(ListCursor *cursor);
void listCursorSetWindowSize(ListCursor *cursor, s32 newWindowSize);
extern struct DbEntryListBlock gDbEntryListState;
extern ListCursor gDbEntryListCursorSet[2];
#define gCategoryCursor (gDbEntryListCursorSet[0])
#define gEntryCursor (gDbEntryListCursorSet[1])

#define gEntryListFrame ((unsigned char *) &gDbEntryListState + 0xBC0)

#define gEntryTextWindow ((unsigned char *) &gDbEntryListState + 0x1BC0)
extern unsigned char gDatabaseEntryFlags[];
void listCursorSetWindowStart(ListCursor *cursor, s32 value);
void listCursorSetRow(ListCursor *cursor, s32 value);
void listCursorSetItemCount(ListCursor *cursor, s32 newItemCount);
void listCursorSet(ListCursor *cursor, s32 newWindowStart, s32 newRow, s32 newItemCount);
s32 databaseRecordLoad(void *record, s32 bank, s32 entryNumber);
void njStringSetLineText(void *string, s32 value);
void njStringSetText(unsigned char *string, unsigned char *text);
s32 databaseTextGet(s32 channel);
void linedPanelInit(unsigned char *plane);
void linedPanelSetTitle(unsigned char *plane, s32 channel);
void linedPanelSetLastRow(unsigned char *plane, s32 value);
void linedPanelSetWidth(unsigned char *plane, float level);
void linedPanelSetOffset(unsigned char *plane, float x, float y);
void linedPanelSetMargin(unsigned char *plane, s32 value);
void linedPanelSetRowSpacing(unsigned char *plane, s32 value);
void listFrameSetPosition(unsigned char *plane, float x, float y);
void njStringReset(unsigned char *text);
void njStringResetWindow(unsigned char *text);
void njStringSetPosition(unsigned char *text, float x, float y);
void njStringSetFlags(unsigned char *text, s32 flags);
void njStringSetZoom(unsigned char *text, s32 x, s32 y);
void njStringSetPositionB(unsigned char *text, float x, float y);
void njStringSetZoomB(unsigned char *text, s32 x, s32 y);
void njStringSetFlagsB(unsigned char *text, s32 flags);
void njStringSetColorB(unsigned char *text, s32 r, s32 g, s32 b);
void njStringSetVisibleLineSpan(unsigned char *text, s32 span);
void njStringSetWordFC(unsigned char *text, s32 value);
void listCursorClear(ListCursor *cursor);
void listCursorSetButtonPair(ListCursor *cursor, s32 value);
void listCursorSetPageJumpSource(ListCursor *cursor, s32 value);
void listCursorSetWrapMode(ListCursor *cursor, s32 value);
void sineWavesReset(void);
void sineWavesSetPhase(s32 phase);
extern float gDbEntryListLayout[];

/* Builds the Database entry list: the 15-row list frame with its row strings, the text window for the short entry text,
   the summary window, the category cursor (window clamped to 10 categories) and the entry cursor (15 rows). */
void dbEntryListInit(void) {
    unsigned char *listPlane;
    unsigned char *textWindow;
    unsigned char *listText;
    unsigned char *detailText;
    unsigned char *planeC;
    s32 i;
    s32 channel;
    s32 categoryCount;
    DbContextListView **contextSlot;

    listPlane = gEntryListFrame;
    listText = listPlane + 256;
    linedPanelInit(listPlane);
    channel = databaseTextGet(1);
    linedPanelSetTitle(listPlane, channel);
    linedPanelSetLastRow(listPlane, 15);
    linedPanelSetWidth(listPlane, 290.0f);
    linedPanelSetOffset(listPlane, gDbEntryListLayout[0], gDbEntryListLayout[1]);
    linedPanelSetMargin(listPlane, 16);
    linedPanelSetRowSpacing(listPlane, 22);
    listFrameSetPosition(listPlane, 14.0f, 4.0f);
    for (i = 0; i < 15; i++) {
        njStringReset(listText);
        njStringSetPosition(listText, gDbEntryListLayout[2 * i + 2], gDbEntryListLayout[2 * i + 3]);
        njStringSetFlags(listText, 12);
        njStringSetZoom(listText, 15, 15);
        listText += 256;
    }

    textWindow = gEntryTextWindow;
    detailText = textWindow + 256;
    planeC = textWindow + 528;
    linedPanelInit(textWindow);
    channel = databaseTextGet(0);
    linedPanelSetTitle(textWindow, channel);
    linedPanelSetLastRow(textWindow, 7);
    linedPanelSetWidth(textWindow, 172.0f);
    linedPanelSetOffset(textWindow, gDbEntryListLayout[32], gDbEntryListLayout[33]);
    linedPanelSetMargin(textWindow, 16);
    linedPanelSetRowSpacing(textWindow, 22);
    listFrameSetPosition(textWindow, 9.0f, 4.0f);
    njStringResetWindow(detailText);
    njStringSetPositionB(detailText, gDbEntryListLayout[34], gDbEntryListLayout[35]);
    njStringSetZoomB(detailText, 13, 13);
    njStringSetFlagsB(detailText, 100);
    njStringSetColorB(detailText, 196, 196, 196);
    njStringSetVisibleLineSpan(detailText, 7);
    njStringSetWordFC(detailText, 170);
    linedPanelInit(planeC);
    linedPanelSetLastRow(planeC, 2);
    linedPanelSetWidth(planeC, 172.0f);
    linedPanelSetOffset(planeC, gDbEntryListLayout[38], gDbEntryListLayout[39]);
    linedPanelSetMargin(planeC, 16);
    linedPanelSetRowSpacing(planeC, 22);

    listCursorClear(&gCategoryCursor);
    listCursorSetWrapMode(&gCategoryCursor, 2);
    listCursorSetButtonPair(&gCategoryCursor, 2);
    /* kept: the handle is read from the block base (textWindow - 0x1BC0); a direct gDbEntryListContext read changes the load order. */
    contextSlot = (DbContextListView **) (textWindow - 7104);
    categoryCount = ((s32 *) contextSlot[0])[2];
    if (categoryCount < 10) {
        listCursorSetItemCount(&gCategoryCursor, categoryCount);
        listCursorSet(&gCategoryCursor, 0, 0, ((s32 *) contextSlot[0])[2]);
    } else {
        listCursorSetItemCount(&gCategoryCursor, categoryCount);
        listCursorSet(&gCategoryCursor, 0, 0, 10);
    }
    listCursorClear(&gEntryCursor);
    listCursorSetWrapMode(&gEntryCursor, 2);
    listCursorSet(&gEntryCursor, 0, 0, 15);
    listCursorSetButtonPair(&gEntryCursor, 0);
    listCursorSetPageJumpSource(&gEntryCursor, 3);
    sineWavesReset();
    sineWavesSetPhase(96);
}

typedef struct DetailText {
    unsigned char unmodeled_00[0x106];
    short markerIndex;
    unsigned char unmodeled_108[8];
} DetailText;

/* The block at gDbEntryListContext: the Database context pointer, the 15 entry records, the list frame, the 15 row strings and the text window. */
typedef struct DbEntryListBlock {
    DbContextListView *context;
    DbEntryRecord entryRecords[15];
    unsigned char unmodeled_0BBC[4];
    unsigned char listFrame[256];
    unsigned char rowStrings[3840];
    unsigned char textWindow[256];
    DetailText detailText;
    float summaryOffset[2];
    unsigned char unmodeled_0210[0xF8];
    signed char rowFlags[16];
} DbEntryListBlock;

extern ListCursor gDbEntryListCursorSet[2];
extern DbEntryListBlock gDbEntryListState;
void scrollBarDraw(short *rect, s32 count, s32 depth, s32 value);
void scaleRecordDrawLabel(s32 x, s32 y, s32 alpha, unsigned char *record);
s32 sineWaveSlowGet(void);
s32 sineWaveMidGet(void);
void xglFontDrawDigits(s32 x, s32 y, s32 value, s32 count);
void xglFontDrawRightAligned16(s32 x, s32 y, s32 channel, s32 count);
void xglFontSetAlphaScale(s32 alphaScale);
void xglFontFlush(void);
void xglFontBindAtlas(void);
void fontQueueColorState(s32 mask);
void fontQueueRectTwoColors(short *rect, s32 colourA, s32 colourB, s32 depth);
void fontQueueDepthTest(s32 depthTest);
void xglFontSetDepthIndex(s32 colourIndex);
s32 xglFontGetDepthIndex(void);
void listFrameDraw(void *listFrame);
void njStringDrawWindow(unsigned char *stringHeader);
void njStringDraw(unsigned char *stringHeader);
extern s32 gDbEntryListShownBank[1];
void listFrameSetPlane(void *plane);
void njStringSetTint(void *text, unsigned long color);
s32 listCursorGetRow(ListCursor *cursor);
void listCursorUpdate(ListCursor *cursor);

/* Refreshes the entry list for the current bank without moving the cursors: restores the saved entry cursor, rebuilds the
   entry cursor, loads the entry records of the visible rows with their tier numbers and sets the short text. */
void dbEntryListRefresh(void) {
    s32 currentBank;
    s32 entryCount;
    s32 windowStart;
    s32 i;
    s32 labelFlags;
    s32 labelIndex;

    currentBank = gDbEntryListState.context->currentBank;
    entryCount = gDbEntryListState.context->frames[currentBank + 1].entryCount;
    listCursorSetWindowStart(&gDbEntryListCursorSet[0], gDbEntryListState.context->categoryWindowStart);
    listCursorSetRow(&gDbEntryListCursorSet[0], gDbEntryListState.context->categoryRow);
    gDbEntryListState.context->entryRow = gDbEntryListState.context->frames[currentBank].entryRow;
    gDbEntryListState.context->entryPosition = gDbEntryListState.context->frames[currentBank].entryPosition;
    gDbEntryListState.context->windowStart = gDbEntryListState.context->frames[currentBank].windowStart;
    listCursorSetItemCount(&gDbEntryListCursorSet[1], entryCount);
    if (entryCount >= 16) {
        listCursorSet(&gDbEntryListCursorSet[1], gDbEntryListState.context->windowStart,
                         gDbEntryListState.context->entryRow, 15);
    } else {
        listCursorSet(&gDbEntryListCursorSet[1], gDbEntryListState.context->windowStart,
                         gDbEntryListState.context->entryRow, entryCount);
    }
    windowStart = gDbEntryListState.context->windowStart;
    for (i = 0; i < 15 && windowStart + i < entryCount; i++) {
        databaseRecordLoad(&gDbEntryListState.entryRecords[i], currentBank, windowStart + i);
        njStringSetLineText(&gDbEntryListState.rowStrings[256 * i], gDbEntryListState.entryRecords[i].count);
        labelFlags = gDatabaseEntryFlags[gDbEntryListState.entryRecords[i].flagIndex];
        if (labelFlags & 8) {
            gDbEntryListState.rowFlags[i] = 3;
        } else if (labelFlags & 4) {
            gDbEntryListState.rowFlags[i] = 2;
        } else if (labelFlags & 2) {
            gDbEntryListState.rowFlags[i] = 1;
        } else {
            gDbEntryListState.rowFlags[i] = 0;
        }
    }
    labelIndex = gDbEntryListState.rowFlags[gDbEntryListState.context->entryRow] - 1;
    if (labelIndex < 0) {
        labelIndex = 0;
    }
    gDbEntryListState.detailText.markerIndex = -1;
    njStringSetText(&gDbEntryListState.detailText,
                    gDbEntryListState.entryRecords[gDbEntryListState.context->entryRow].labels[labelIndex]);
}

/* Counts the active rows among the ten rows from the category cursor window start and stores the count as the window size
   of the category cursor. */
void dbEntryListActiveRowsCount(void) {
    s32 modelViewerStart;
    s32 activeCount;
    s32 i;
    DbEntryListRows *rowTable;

    modelViewerStart = listCursorGetWindowStart(&gCategoryCursor);
    activeCount = 0;
    rowTable = (DbEntryListRows *) gDbEntryListContext[0];
    for (i = 0; i < 10; i++) {
        if (rowTable->rows[modelViewerStart + i].active != 0) {
            activeCount++;
        }
    }
    listCursorSetWindowSize(&gCategoryCursor, activeCount);
}

/* Per-frame update of the entry list: steps the category cursor (its row plus window start selects the bank through
   listedBanks), restores the bank's saved entry cursor when the bank changed, steps the entry cursor and saves it back,
   then refreshes the row strings, tier numbers and short text and publishes the help text and entry name. */
void dbEntryListUpdate(void) {
    s32 currentBank;
    s32 frameIndex;
    s32 entryCount;
    s32 i;
    s32 labelFlags;
    s32 labelIndex;
    s32 snapshotEnd;
    s32 entryNumber;
    unsigned char *frameBytes;
    s32 saveOffset;
    s32 shownTotal;
    s32 previousTotal;
    s32 selected;

    listCursorUpdate(&gDbEntryListCursorSet[0]);
    gDbEntryListState.context->categoryWindowStart = listCursorGetWindowStart(&gDbEntryListCursorSet[0]);
    previousTotal = listCursorGetRow(&gDbEntryListCursorSet[0]);
    /* kept: frameBytes addresses the frame table one word off (+12); the reads below are the frame fields. */
    frameBytes = (unsigned char *) gDbEntryListState.context + 12;
    shownTotal = gDbEntryListShownBank[0];
    gDbEntryListState.context->categoryRow = previousTotal;
    gDbEntryListState.context->categoryPosition =
        gDbEntryListState.context->categoryRow + gDbEntryListState.context->categoryWindowStart;
    currentBank = gDbEntryListState.context->listedBanks[gDbEntryListState.context->categoryPosition];
    gDbEntryListState.context->currentBank = currentBank;
    frameIndex = currentBank;
    entryCount = ((s32 *) (frameBytes + 36 * currentBank))[8];
    saveOffset = 36 * currentBank + 16;
    gDbEntryListState.context->entryRow = *(s32 *) (frameBytes + saveOffset);
    gDbEntryListState.context->entryPosition = gDbEntryListState.context->frames[currentBank].entryPosition;
    gDbEntryListState.context->windowStart = gDbEntryListState.context->frames[currentBank].windowStart;
    if (shownTotal != currentBank) {
        listCursorSetItemCount(&gDbEntryListCursorSet[1], entryCount);
        if (entryCount >= 16) {
            listCursorSet(&gDbEntryListCursorSet[1], gDbEntryListState.context->windowStart,
                             gDbEntryListState.context->entryRow, 15);
        } else {
            listCursorSet(&gDbEntryListCursorSet[1], gDbEntryListState.context->windowStart,
                             gDbEntryListState.context->entryRow, entryCount);
        }
        for (i = 0; i < 15; i++) {
            njStringSetLineText(&gDbEntryListState.rowStrings[256 * i], 0);
        }
    }
    listCursorUpdate(&gDbEntryListCursorSet[1]);
    snapshotEnd = listCursorGetRow(&gDbEntryListCursorSet[1]);
    gDbEntryListState.context->entryRow = snapshotEnd;
    gDbEntryListState.context->windowStart = listCursorGetWindowStart(&gDbEntryListCursorSet[1]);
    gDbEntryListState.context->entryPosition =
        gDbEntryListState.context->entryRow + gDbEntryListState.context->windowStart;
    gDbEntryListState.context->entryPositionCopy = gDbEntryListState.context->entryPosition;
    gDbEntryListState.context->frames[frameIndex].entryRow = gDbEntryListState.context->entryRow;
    gDbEntryListState.context->frames[frameIndex].entryPosition = gDbEntryListState.context->entryPosition;
    gDbEntryListState.context->frames[frameIndex].windowStart = gDbEntryListState.context->windowStart;
    {
        s32 firstRowCopy;
        firstRowCopy = gDbEntryListState.context->windowStart;
        for (i = 0; i < 15 && i < entryCount; i++) {
            if (i == gDbEntryListState.context->entryRow) {
                njStringSetTint(&gDbEntryListState.rowStrings[256 * i], 0x80767b5dUL);
            } else {
                njStringSetTint(&gDbEntryListState.rowStrings[256 * i], 0x80626262UL);
            }
            entryNumber = gDbEntryListState.context
                        ->recordPlacements[gDbEntryListState.context
                                     ->placedRecords[gDbEntryListState.context->frames[frameIndex].unlockedBefore + firstRowCopy + i]]
                        .recordIndex;
            databaseRecordLoad(&gDbEntryListState.entryRecords[i], frameIndex, entryNumber);
            njStringSetLineText(&gDbEntryListState.rowStrings[256 * i], gDbEntryListState.entryRecords[i].count);
            labelFlags = gDatabaseEntryFlags[gDbEntryListState.entryRecords[i].flagIndex];
            if (labelFlags & 8) {
                gDbEntryListState.rowFlags[i] = 3;
            } else if (labelFlags & 4) {
                gDbEntryListState.rowFlags[i] = 2;
            } else if (labelFlags & 2) {
                gDbEntryListState.rowFlags[i] = 1;
            } else {
                gDbEntryListState.rowFlags[i] = 0;
            }
        }
    }
    labelIndex = gDbEntryListState.rowFlags[gDbEntryListState.context->entryRow] - 1;
    if (labelIndex < 0) {
        labelIndex = 0;
    }
    gDbEntryListState.detailText.markerIndex = -1;
    njStringSetText(&gDbEntryListState.detailText,
                    gDbEntryListState.entryRecords[gDbEntryListState.context->entryRow].labels[labelIndex]);
    selected = gDbEntryListState.context->entryRow;
    gDbEntryListShownBank[0] = frameIndex;
    gDbEntryListState.context->helpText =
        ((s32 *) ((unsigned char *) gDbEntryListState.context + 36 * frameIndex))[5];
    gDbEntryListState.context->entryName = gDbEntryListState.entryRecords[selected].count;
    listFrameSetPlane(gDbEntryListState.listFrame);
    listFrameSetPlane(gDbEntryListState.textWindow);
    listFrameSetPlane(&gDbEntryListState.summaryOffset);
}

s32 gDbEntryListShownBank[1] = { 0 };
/* Draws the entry list: the pulsing highlight bar of the cursor row, the 15 row strings, the text window, the summary
   window with the two percentages, the scroll bar and the new/updated label beside each visible row. */
void dbEntryListDraw(void) {
    unsigned char stringHeaderA[0x100];
    unsigned char stringHeaderB[0x100];
    short highlightRect[4];
    short barRect[4];
    s32 currentBank;
    s32 entryCount;
    s32 cursorRow;
    s32 savedColourIndex;
    s32 pulseAlpha;
    s32 drawCount;
    s32 channel;
    s32 i;
    DbEntryListBlock *block;
    DbEntryListBlock *blockCopy;
    unsigned char *textWindow;

    /* kept: blockCopy is a second pointer to gDbEntryListState; the compiler keeps both. */
    block = &gDbEntryListState;
    currentBank = block->context->currentBank;
    entryCount = block->context->frames[currentBank + 1].entryCount;

    njStringReset(stringHeaderA);
    njStringSetPosition(stringHeaderA, block->summaryOffset[0] + 144.0f, block->summaryOffset[1] + 17.0f);
    njStringSetFlags(stringHeaderA, 12);
    njStringSetLineText(stringHeaderA, (s32) "%");

    njStringReset(stringHeaderB);
    njStringSetPosition(stringHeaderB, block->summaryOffset[0] + 144.0f, block->summaryOffset[1] + 39.0f);
    njStringSetFlags(stringHeaderB, 12);
    njStringSetLineText(stringHeaderB, (s32) "%");

    /* kept: the coordinates below are 12.4 fixed point (value << 4, masked to 8 bytes); the mask is the emitted form. */
    listFrameDraw(block->listFrame);

    if (entryCount > 0) {
        cursorRow = listCursorGetRow(&gDbEntryListCursorSet[1]);
        savedColourIndex = xglFontGetDepthIndex();
        fontQueueDepthTest(0);
        highlightRect[0] = ((s32) gDbEntryListLayout[0] << 4) + 0x6FF8;
        highlightRect[1] = ((s32) gDbEntryListLayout[3 + 2 * cursorRow] << 4) + 0x71F8;
        highlightRect[2] = ((s32) (gDbEntryListLayout[0] + 80.0f) << 4) + 0x6FF8;
        highlightRect[3] = ((s32) (gDbEntryListLayout[3 + 2 * cursorRow] + 22.0f) << 4) + 0x71F8;
        xglFontSetDepthIndex(0xFFFFF0);
        pulseAlpha = (((unsigned int) sineWaveMidGet() >> 1) & 0xFF) + 0x2A;
        fontQueueRectTwoColors(highlightRect, 0xE3FF5F, (s32) (((long) pulseAlpha << 24) | 0xE3FF5F), 257);
        highlightRect[0] = ((s32) gDbEntryListLayout[0] << 4) + 0x74F8;
        highlightRect[2] = ((s32) (gDbEntryListLayout[0] + 290.0f) << 4) + 0x6FF8;
        pulseAlpha = (((unsigned int) sineWaveMidGet() >> 1) & 0xFF) + 0x2A;
        fontQueueRectTwoColors(highlightRect, (s32) (((long) pulseAlpha << 24) | 0xE3FF5F), 0xE3FF5F, 257);
        xglFontSetDepthIndex(savedColourIndex);
    }

    for (i = 0; i < 15; i++) {
        njStringDraw(&gDbEntryListState.rowStrings[256 * i]);
    }

    textWindow = gDbEntryListState.textWindow;
    listFrameDraw(textWindow);
    blockCopy = &gDbEntryListState;
    njStringDrawWindow(textWindow + 256);
    textWindow += 528;
    listFrameDraw(textWindow);
    xglFontBindAtlas();
    fontQueueColorState(0x80562E2D);

    channel = databaseTextGet(3);
    xglFontDrawRightAligned16(((((s32) blockCopy->summaryOffset[0]) << 4) + 0x7678) & 0xFFF8,
                              ((((s32) blockCopy->summaryOffset[1]) << 4) + 0x7368) & 0xFFF8, channel, 14);
    channel = databaseTextGet(4);
    xglFontDrawRightAligned16(((((s32) blockCopy->summaryOffset[0]) << 4) + 0x7678) & 0xFFF8,
                              ((((s32) blockCopy->summaryOffset[1]) << 4) + 0x74A8) & 0xFFF8, channel, 14);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(((((s32) blockCopy->summaryOffset[0]) << 4) + 0x78B8) & 0xFFF8,
                      ((((s32) blockCopy->summaryOffset[1]) << 4) + 0x7318) & 0xFFF8,
                      blockCopy->context->frames[currentBank + 1].percent, 16);
    xglFontDrawDigits(((((s32) blockCopy->summaryOffset[0]) << 4) + 0x78B8) & 0xFFF8,
                      ((((s32) blockCopy->summaryOffset[1]) << 4) + 0x7498) & 0xFFF8,
                      blockCopy->context->unmodeled_0000[0], 16);

    njStringDraw(stringHeaderA);
    njStringDraw(stringHeaderB);

    barRect[0] = ((s32) gDbEntryListLayout[40] << 4) + 0x6FF8;
    barRect[1] = ((s32) gDbEntryListLayout[41] << 4) + 0x71F8;
    barRect[2] = ((s32) (gDbEntryListLayout[40] + 16.0f) << 4) + 0x6FF8;
    barRect[3] = ((s32) (gDbEntryListLayout[41] + 362.0f) << 4) + 0x71F8;
    scrollBarDraw(barRect, entryCount, 15, blockCopy->context->windowStart);
    xglFontFlush();

    drawCount = blockCopy->context->frames[blockCopy->context->currentBank + 1].entryCount;
    drawCount = (drawCount < 16) ? drawCount : 15;
    if (drawCount > 0) {
        unsigned char *labelRecord = (unsigned char *) blockCopy->entryRecords;
        float *labelPos = &gDbEntryListLayout[3];
        i = drawCount;
        do {
            pulseAlpha = ((unsigned int) sineWaveSlowGet() >> 1) & 0xFF;
            i--;
            scaleRecordDrawLabel((s32) labelPos[-1], (s32) labelPos[0], pulseAlpha, labelRecord);
            labelPos += 2;
            labelRecord += 200;
        } while (i != 0);
    }
    xglFontSetAlphaScale(0x80);
}

/* Recomputes the category cursor words of the context from the current bank and the old position (window start = bank -
   position, row = position, position = bank). */
void dbEntryListCursorsSync(void)
{
    DbContextListView *context;
    s32 currentBank;
    s32 categoryWindowStart;
    s32 categoryRow;
    s32 categoryPosition;

    context = gDbEntryListContext[0];
    currentBank = context->currentBank;
    categoryWindowStart = currentBank - context->categoryPosition;
    categoryRow = currentBank - categoryWindowStart;
    context->categoryWindowStart = categoryWindowStart;
    context->categoryRow = categoryRow;
    categoryPosition = categoryRow + categoryWindowStart;
    context->categoryPosition = categoryPosition;
}

float gDbEntryListLayout[42] = {
    13.0f, 47.0f, 27.0f, 64.0f, 27.0f, 86.0f, 27.0f, 108.0f,
    27.0f, 130.0f, 27.0f, 152.0f, 27.0f, 174.0f, 27.0f, 196.0f,
    27.0f, 218.0f, 27.0f, 240.0f, 27.0f, 262.0f, 27.0f, 284.0f,
    27.0f, 306.0f, 27.0f, 328.0f, 27.0f, 350.0f, 27.0f, 372.0f,
    327.0f, 47.0f, 336.0f, 64.0f, 428.0f, 294.0f, 327.0f, 333.0f,
    303.0f, 47.0f
};

s32 gLayoutPointTable[32] = {
    0, 74, 26, 131, 26, 219, 80, 30,
    108, 30, 136, 30, 164, 30, 192, 30,
    220, 30, 248, 30, 276, 30, 304, 30,
    332, 30, 360, 30, 447, 30, 0, 101
};

s32 gModelViewerListCounts[6];
s32 gModelViewerTitlesFlagWords[9];
s32 gModelViewerSecondaryFlagSlot[18];
unsigned char gModelViewerObjectBlockData[8];
/* 414 words: gModelViewerFlagCStorage is the last word (an inner label). */
s32 gVmHandleStorage[414];
s32 gModelViewerStatusWords[12];
/* gDbEntryListContext is the first word of the entry list block (gDbEntryListState). */
DbEntryListBlock gDbEntryListState;
ListCursor gDbEntryListCursorSet[2];
unsigned char gSceneLinkCache[16];
unsigned char gMainGlobals[528];
