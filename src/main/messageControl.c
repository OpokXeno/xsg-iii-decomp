#include "common.h"

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned char u8;

void scratchBatchQueueClear(void);

/* Origin of the window being drawn and its display mode: the record at gWindowParams. */
typedef struct WindowParams {
    f32 originX;
    f32 originY;
    s32 displayMode;
} WindowParams;

extern WindowParams gWindowParams[];

/* Stores the window origin and display mode in gWindowParams[0], after clearing the queued scratch batch callbacks. */
void messageParamsSet(s32 displayMode, f32 originX, f32 originY) {
    extern void scratchBatchQueueClear();
    f32 storedOriginX;
    f32 storedOriginY;
    s32 storedDisplayMode;

    storedDisplayMode = displayMode;
    storedOriginY = originY;
    storedOriginX = originX;
    scratchBatchQueueClear();
    gWindowParams[0].originX = storedOriginX;
    gWindowParams[0].originY = storedOriginY;
    gWindowParams[0].displayMode = storedDisplayMode;
}

extern s32 gScratchBatchQueueCount;

/* Queues callback with its arg for the scratch batch run by scratchBatchRunCallbacks; a full queue (7 entries) drops it. */
void scratchBatchQueueCallback(void (*callback)(void), s32 queuedArg) {
    extern s32 gScratchBatchQueueCount;
    extern unsigned int gDeferredCallQueue[14];
    s32 queueIndex = gScratchBatchQueueCount;

    if (queueIndex < 7) {
        gScratchBatchQueueCount = queueIndex + 1;
        ((unsigned int *) gDeferredCallQueue)[queueIndex * 2] = (unsigned int) callback;
        ((s32 *) gDeferredCallQueue)[queueIndex * 2 + 1] = queuedArg;
    }
}

void xglPacketScratchBegin();
void xglPacketScratchGetBatch();
void xglPacketScratchFlush();

/* Runs the queued callbacks in order inside one scratch batch, then empties the queue. */
void scratchBatchRunCallbacks(void) {
    extern void xglPacketScratchBegin(void);
    extern void xglPacketScratchGetBatch(void **quadsOut, s32 **countOut);
    extern void xglPacketScratchFlush(void);
    extern s32 gScratchBatchQueueCount;
    extern unsigned int gDeferredCallQueue[14];
    void *batchQuads;
    s32 *batchCount;
    s32 queuedIndex;
    void (*queuedCallback)(void *, s32 *, s32);
    s32 queuedArg;

    if (gScratchBatchQueueCount != 0) {
        xglPacketScratchBegin();
        xglPacketScratchGetBatch(&batchQuads, &batchCount);
        for (queuedIndex = 0; queuedIndex < gScratchBatchQueueCount; queuedIndex++) {
            queuedCallback = (void (*)(void *, s32 *, s32)) ((unsigned int *) gDeferredCallQueue)[queuedIndex * 2];
            queuedArg = ((s32 *) gDeferredCallQueue)[queuedIndex * 2 + 1];
            queuedCallback(batchQuads, batchCount, queuedArg);
        }
        xglPacketScratchFlush();
        gScratchBatchQueueCount = 0;
    }
}

extern f32 gMessageDimAlpha;

/* Empties the queue of scratch batch callbacks (gScratchBatchQueueCount = 0). */
void scratchBatchQueueClear(void) {
    gScratchBatchQueueCount = 0;
}

void messageFrameDraw(void);
extern unsigned char gMessageDrawList[];
extern void (*gFrameUpdateHooks[])(void);
s32 buttonPictureTableInit();
void talkPartnerReset();
void followSlotsClearAll();
void messageNativesRegister();
void messageBlockReset();
void faceCacheClear();
void eventPictureReset();
void nameplateResetInactive();
s32 memset();

/* Starts the message system for a place: resets the effects, follow slots, talk partner, text tags,
   draw list and face cache, registers the talk and extalk natives; clears the frame alpha and the minigame flag
   gMessageMinigameFlag, and installs messageFrameDraw as frame hook 0. */
void messageSystemInit(void) {
    extern s8 gMessageMinigameFlag;
    messageBlockReset();
    followSlotsClearAll();
    talkPartnerReset();
    buttonPictureTableInit();
    nameplateResetInactive();
    faceCacheClear();
    eventPictureReset();
    messageNativesRegister();
    memset(gMessageDrawList, 0, 0xA0);
    gMessageDimAlpha = 0.0f;
    gMessageMinigameFlag = 0;
    gFrameUpdateHooks[0] = messageFrameDraw;
}

void messageSystemInit(void);

/* Runs messageSystemInit and then sets the minigame flag gMessageMinigameFlag (the message system then skips the talk partner refresh). */
void messageSystemBegin(void) {
    extern s8 gMessageMinigameFlag;
    extern void messageSystemInit();
    messageSystemInit();
    gMessageMinigameFlag = 1;
}

extern s32 gGameLoopRuntimeStorage[];
void keywordLabelsUpdate();
void textStepCounterAdvance();
void messageUpdateAll();

/* Per-frame update of the message system (the "Talk" profile): runs messageUpdateAll; unless bit 0x4000 of
   gGameLoopRuntimeStorage[0] is set, also advances the follow slots and the text step counter. */
void messageSystemStep(void) {
    messageUpdateAll();
    if (!(gGameLoopRuntimeStorage[0] & 0x4000)) {
        keywordLabelsUpdate();
        textStepCounterAdvance();
    }
}

void talkPartnerRefresh();
void eventPictureDraw();
void messageModeLabelDraw();
void drawListSortByKey();
void drawListRender();

/* Per-frame draw hook (gFrameUpdateHooks[0]): draws the event picture, sorts and renders the draw list, draws the message
   mode label, and refreshes the talk partner while the minigame flag is not set. */
void messageFrameDraw(void) {
    extern u8 gMessageMinigameFlag;
    eventPictureDraw();
    drawListSortByKey();
    drawListRender();
    messageModeLabelDraw();
    if (gMessageMinigameFlag == 0) {
        talkPartnerRefresh();
    }
}

s32 fadeLayerAppend(s32, s32, f32);
s32 gsMakeFrame();
s32 xglPacketScratchAddQuad();

/* Draws the dark frame behind the first window that needs it through a scratch batch when gMessageDimAlpha is nonzero, then
   clears the alpha. */
void dimFrameDraw(void) {
    extern f32 gMessageDimAlpha;
    s32 frameBatchQuads;
    s32 frameBatchCount;
    s32 framePacket;

    if (gMessageDimAlpha != 0.0f) {
        xglPacketScratchBegin();
        xglPacketScratchGetBatch(&frameBatchQuads, &frameBatchCount);
        framePacket = gsMakeFrame(0);
        xglPacketScratchAddQuad(0x4C, framePacket);
        fadeLayerAppend(frameBatchQuads, frameBatchCount, gMessageDimAlpha);
        xglPacketScratchFlush();
        gMessageDimAlpha = 0.0f;
    }
}

void messageBlockShutdown();

/* Removes the frame hook, clears the message block and the next-window settings (messageBlockShutdown) and empties the face cache. */
void messageSystemShutdown(void) {
    gFrameUpdateHooks[0] = 0;
    messageBlockShutdown();
    faceCacheClear();
}

/* Puts an active window object (bit 0 of its first word) into the first free draw-list slot; a full list ignores it. */
void drawListInsert(s32 *drawObject) {
    s32 firstFreeDrawSlot;

    firstFreeDrawSlot = 0;
    if (drawObject[0] & 1) {
        for (;;) {
            if (firstFreeDrawSlot >= 40) {
                return;
            }
            if (((s32 *) gMessageDrawList)[firstFreeDrawSlot] == 0) {
                break;
            }
            firstFreeDrawSlot++;
        }
        ((s32 *) gMessageDrawList)[firstFreeDrawSlot] = (s32) drawObject;
    }
}

/* Sets the alpha of the dark frame drawn by dimFrameDraw. */
void messageFrameDimSet(f32 alpha) {
    extern f32 gMessageDimAlpha;
    gMessageDimAlpha = alpha;
}

extern unsigned char gTalkPrintfBuffer[];
s32 sprintf();
s32 talkWindowStart();

/* Native helper behind a formatted message: formats the text into gTalkPrintfBuffer with sprintf (format,
   formatArg) and shows it in the talk window with talkWindowStart. */
s32 talkWindowPrintf(s32 format, s32 formatArg) {
    sprintf(gTalkPrintfBuffer, format, formatArg);
    return talkWindowStart(gTalkPrintfBuffer, 0, 0, 0);
}

void itemNoticeBuild();

/* Shows the item notice in the top-left corner: passes the label text, the item name and the low byte of amount to itemNoticeBuild. */
void itemNotice(s32 label, s32 itemName, s32 amount) {
    itemNoticeBuild(label, itemName, amount & 0xFF);
}

void moneyNoticeBuild();

/* Shows the money notice: the body is one call to moneyNoticeBuild. */
void moneyNotice(void) {
    moneyNoticeBuild();
}

typedef struct SortEntry {
    u8 unk_00[0x30];
    f32 sortKey;
} SortEntry;

/* Sorts the draw list by sortKey, largest first (selection sort over the 40 slots).
 * kept apart: the SortEntry view of the slots decides the emitted order, not the s32 view. */
void drawListSortByKey(void) {
    extern unsigned char gMessageDrawList[];
    SortEntry *leadingEntry;
    SortEntry *laterEntry;
    SortEntry *swapEntry;
    s32 i;
    s32 k;

    for (i = 0; i < 39; i++) {
        leadingEntry = ((SortEntry **) gMessageDrawList)[i];
        if (leadingEntry != 0) {
            for (k = i + 1; k < 40; k++) {
                laterEntry = ((SortEntry **) gMessageDrawList)[k];
                if (laterEntry != 0 && leadingEntry->sortKey < laterEntry->sortKey) {
                    swapEntry = ((SortEntry **) gMessageDrawList)[i];
                    ((SortEntry **) gMessageDrawList)[i] = laterEntry;
                    ((SortEntry **) gMessageDrawList)[k] = swapEntry;
                }
            }
        }
    }
}

/* Renders the draw list: kind 1 entries (text steps) go to textStepDrawIfVisible and kind 2 entries (selection boxes) to
 * selectBoxDrawEntry; the dark frame (dimFrameDraw) is drawn once before the first entry that needs it,
 * then the list is cleared. */
void drawListRender(void) {
    extern unsigned char gMessageDrawList[];
    extern void xglFontFlush(void);
    extern void balloonBatchPendingClear(void);
    extern void fontTexturePrepare(void);
    extern void balloonBatchFlushIfPending(void);
    extern void dimFrameDraw(void);
    extern void textStepDrawIfVisible(s32 * drawEntry);
    extern void selectBoxDrawEntry(s32 * drawEntry);
    s32 *drawListSlots;
    s32 *drawEntry;
    s32 i;
    s32 dimFrameDrawn;
    s32 drawKind;

    dimFrameDrawn = 0;
    drawListSlots = (s32 *) gMessageDrawList;
    xglFontFlush();
    balloonBatchPendingClear();
    if (drawListSlots[0] != 0) {
        fontTexturePrepare();
    }
    for (i = 0; i < 40; i++) {
        drawEntry = (s32 *) drawListSlots[i];
        if (drawEntry != 0) {
            if (dimFrameDrawn == 0 && (drawEntry[1] != 1 || (drawEntry[17] & 1) == 0)) {
                balloonBatchFlushIfPending();
                dimFrameDrawn = 1;
                dimFrameDraw();
            }
            drawKind = drawEntry[1];
            switch (drawKind) {
            case 1:
                textStepDrawIfVisible(drawEntry);
                break;
            case 2:
                selectBoxDrawEntry(drawEntry);
                break;
            }
            xglFontFlush();
        }
    }
    balloonBatchFlushIfPending();
    dimFrameDraw();
    memset(gMessageDrawList, 0, 160);
}

/* .data, .sdata: scaffold items of this file, in address order. */
unsigned int gDeferredCallQueue[14] = { 0 };

unsigned char gMessageDrawList[168] = { 0 };

s32 gScratchBatchQueueCount = 0;

s32 gMessageControlUnusedWord = 0;

u8 gTextDefaults = 4;

s8 gMessageMinigameFlag = 0;

f32 gMessageDimAlpha = 0.0f;

/* .bss, autobss: the uninitialized data of this file, in address order. */
unsigned char gTalkPrintfBuffer[72];
