#include "common.h"
#include "main/xgl_pad.h"
#include "main/xgl_2.h"

typedef unsigned char u8;

typedef int s32;

typedef struct CflLightTestCycle {
    u8 unmodeled_00[0x8];
    unsigned int frameCount; /* +0x08 */
} CflLightTestCycle;

/* One playback object (actor) of a CF LIGHT test slot; the fields are the ones any of the slot functions reads. */
typedef struct CflLightTestPlayback {
    u8 unk_00[0x20];
    float posX; /* +0x20 */
    float posY; /* +0x24 */
    float posZ; /* +0x28 */
    u8 unk_2C[0x28];
    float offsetX; /* +0x54 */
    u8 unk_58[0x38];
    unsigned int stateFlags; /* +0x90: bit 0x1000 is set on slot 1 */
    u8 unk_94[0x45C];
    float frameTime; /* +0x4F0: current frame, converted to int for the FRAME n line */
    u8 unk_4F4[0x20];
    CflLightTestCycle *cycle; /* +0x514 */
} CflLightTestPlayback;

typedef struct CflLightTestMenuItem {
    const char *label;
    void (*onTriangle)(void); /* +0x04: pad button 0x10 */
    void (*onCircle)(void);   /* +0x08: pad button 0x20 */
    void (*onCross)(void);    /* +0x0C: pad button 0x40 */
    void (*onSquare)(void);   /* +0x10: pad button 0x80 */
    void (*update)(void);
    void (*draw)(s32 x, s32 y);
} CflLightTestMenuItem;

void cflLightTestMapLoad(void);
void cflLightTestActorLoad(void);
void cflLightTestMotionLoad(void);
void cflLightTestSlotPlay(void);
void cflLightTestSlotStep(void);
void cflLightTestSlotPlaySwapId(void);
void cflLightTestSlotAdvanceFrame(void);
void cflLightTestSlotDrawInfo(s32 x, s32 y);
void cflLightTestSlotDrawName(s32 x, s32 y);

/* The four rows of the CF LIGHT test menu (Map, Actor, Motion, Start blend). */
CflLightTestMenuItem gCflLightTestMenuItems[4] = {
    /* JP: マップ
     * EN: Map */
    { "\245\336\245\303\245\327", 0, cflLightTestMapLoad, 0, 0, 0, 0 },
    /* JP: アクター
     * EN: Actor */
    { "\245\242\245\257\245\277\241\274", 0, cflLightTestActorLoad, 0, 0, cflLightTestSlotStep, cflLightTestSlotDrawName },
    /* JP: モーション
     * EN: Motion */
    { "\245\342\241\274\245\267\245\347\245\363", 0, cflLightTestMotionLoad, 0, 0, 0, 0 },
    /* JP: ブレンド開始
     * EN: Start blend */
    { "\245\326\245\354\245\363\245\311\263\253\273\317", 0, cflLightTestSlotPlay, 0, cflLightTestSlotPlaySwapId, cflLightTestSlotAdvanceFrame, cflLightTestSlotDrawInfo },
};

s32 gCflLightTestSlotIndex = 0;
CflLightTestPlayback *gCflLightTestFixedSlot = 0;
s32 gCflLightTestMenuOpen = 0;
s32 gCflLightTestMenuRow = 0;
const char *gCflLightTestHostPrefix = "host0:/home/xeno/work/";
s32 gCflLightTestMessageFrames = 0;
char gCflLightTestFilePath[256] = { 0 };

/* One view of the CFL light test object: the flags word and the four file blocks. */
typedef struct CflLightTestView {
    u8 unk_000[0x90];
    s32 unmodeled_090;
    u8 unk_094[0x504 - 0x94];
    s32 pxyFile;
    s32 txyFile;
    s32 xhrFile;
    u8 unk_510[4];
    s32 xapFile;
} CflLightTestView;

extern char cflLightTestMessageBuffer[];


char *strcpy(char *destination, const char *source);

/* Shows a caption message for 60 frames (0x3C) and copies the text into the message buffer. */
void cflLightTestSetMessage(const char *text) {
    gCflLightTestMessageFrames = 0x3C;
    strcpy(cflLightTestMessageBuffer, text);
}

void xglFontPrintDirect(const char *text);

void xglFontPrint(int x, int y, unsigned int color, const char *text);

/* Counts the message down one frame and draws the caption and the message while frames remain. */
void cflLightTestDrawMessage(void) {
    s32 remaining;

    remaining = gCflLightTestMessageFrames - 1;
    if (remaining < 0) {
        gCflLightTestMessageFrames = 0;
        return;
    }
    gCflLightTestMessageFrames = remaining;
    if (!(remaining > 0)) {
        return;
    }
    xglFontPrint(0xA, 0x190, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col1060f0;");
    xglFontPrintDirect(cflLightTestMessageBuffer);
}

s32 RgHeapAllocById(s32, s32, const char *, s32);

void assertFailed(const char *message, const char *file, int line);

s32 xglDebFileRead(char *fileName, s32 destination);

s32 xglDebFileSize(s32);

/* Loads fileName into a heap block of its size plus 0x10 bytes; returns the block, or 0 for an empty file. */
s32 cflLightTestLoadFile(s32 heapId, char *fileName) {
    s32 fileSize;
    s32 loadedFileAddr;

    loadedFileAddr = 0;
    fileSize = xglDebFileSize(fileName);
    if (fileSize > 0) {
        loadedFileAddr = RgHeapAllocById(heapId, fileSize + 0x10, "CFLLightTest.euc.c", 0x86);
        if (loadedFileAddr == 0) {
            assertFailed("pData", "CFLLightTest.euc.c", 0x87);
        }
        xglDebFileRead(fileName, loadedFileAddr);
    }
    return loadedFileAddr;
}

void RgHeapFree(s32 address, void *name, s32 line);

/* Frees the four file blocks of a view and clears their fields. */
void cflLightTestFreeBuffers(CflLightTestView *viewer) {
    s32 pxyFile;
    s32 txyFile;
    s32 xhrFile;
    s32 xapFile;

    if (viewer != 0) {
        pxyFile = viewer->pxyFile;
        if (pxyFile != 0) {
            RgHeapFree(pxyFile, "CFLLightTest.euc.c", 0x98);
            viewer->pxyFile = 0;
        }
        txyFile = viewer->txyFile;
        if (txyFile != 0) {
            RgHeapFree(txyFile, "CFLLightTest.euc.c", 0x9C);
            viewer->txyFile = 0;
        }
        xhrFile = viewer->xhrFile;
        if (xhrFile != 0) {
            RgHeapFree(xhrFile, "CFLLightTest.euc.c", 0xA0);
            viewer->xhrFile = 0;
        }
        xapFile = viewer->xapFile;
        if (xapFile != 0) {
            RgHeapFree(xapFile, "CFLLightTest.euc.c", 0xA4);
            viewer->xapFile = 0;
        }
    }
}

char *stringFindSubstring(char *fileName, const char *extension);

CflLightTestView *XenoActorAlloc(void);

void XenoActorRelease(CflLightTestView *viewer);

void XenoActorRebuildBuffers(CflLightTestView *viewer);

/* Loads the .pxy and .txy files of fileName into a new view in viewerSlot; a failed load releases the view. */
void cflLightTestViewLoadPxyTxy(CflLightTestView **viewerSlot, char *fileName) {
    char *extension;

    extension = stringFindSubstring(fileName, ".pxy");
    if (extension == 0) {
        /* JP: PXYを選択してください
         * EN: Please select a PXY file. */
        cflLightTestSetMessage("PXY\244\362\301\252\302\362\244\267\244\306\244\257\244\300\244\265\244\244");
        return;
    }
    if (*viewerSlot != 0) {
        cflLightTestFreeBuffers(*viewerSlot);
        XenoActorRelease(*viewerSlot);
        *viewerSlot = 0;
    }
    *viewerSlot = XenoActorAlloc();
    extension[1] = 'p';
    extension[2] = 'x';
    extension[3] = 'y';
    (*viewerSlot)->pxyFile = cflLightTestLoadFile(1, fileName);
    if ((*viewerSlot)->pxyFile == 0) {
        /* JP: PXYがありません
         * EN: No PXY file. */
        cflLightTestSetMessage("PXY\244\254\244\242\244\352\244\336\244\273\244\363");
        cflLightTestFreeBuffers(*viewerSlot);
        XenoActorRelease(*viewerSlot);
        *viewerSlot = 0;
        return;
    }
    extension[1] = 't';
    extension[2] = 'x';
    extension[3] = 'y';
    (*viewerSlot)->txyFile = cflLightTestLoadFile(1, fileName);
    if ((*viewerSlot)->txyFile == 0) {
        /* JP: TEXがありません
         * EN: No TEX file. */
        cflLightTestSetMessage("TEX\244\254\244\242\244\352\244\336\244\273\244\363");
        cflLightTestFreeBuffers(*viewerSlot);
        XenoActorRelease(*viewerSlot);
        *viewerSlot = 0;
        return;
    }
    XenoActorRebuildBuffers(*viewerSlot);
}


/* Loads all four files of fileName (.pxy, .txy, .xhr, .xap) into a new view; baseName receives the file's base name. */
void cflLightTestViewLoadAll(CflLightTestView **viewerSlot, char *fileName, char *baseName) {
    char *extension;

    extension = stringFindSubstring(fileName, ".pxy");
    if (extension == 0) {
        /* JP: PXYを選択してください
         * EN: Please select a PXY file. */
        cflLightTestSetMessage("PXY\244\362\301\252\302\362\244\267\244\306\244\257\244\300\244\265\244\244");
        return;
    }
    __builtin_strcpy(baseName, "");
    if (*viewerSlot != 0) {
        cflLightTestFreeBuffers(*viewerSlot);
        XenoActorRelease(*viewerSlot);
        *viewerSlot = 0;
    }
    *viewerSlot = XenoActorAlloc();
    (*viewerSlot)->unmodeled_090 |= 0x08000000;
    extension[1] = 'p';
    extension[2] = 'x';
    extension[3] = 'y';
    (*viewerSlot)->pxyFile = cflLightTestLoadFile(1, fileName);
    if ((*viewerSlot)->pxyFile == 0) {
        /* JP: PXYがありません
         * EN: No PXY file. */
        cflLightTestSetMessage("PXY\244\254\244\242\244\352\244\336\244\273\244\363");
        cflLightTestFreeBuffers(*viewerSlot);
        XenoActorRelease(*viewerSlot);
        *viewerSlot = 0;
    } else {
        extension[1] = 't';
        extension[2] = 'x';
        extension[3] = 'y';
        (*viewerSlot)->txyFile = cflLightTestLoadFile(1, fileName);
        if ((*viewerSlot)->txyFile == 0) {
            /* JP: TEXがありません
             * EN: No TEX file. */
            cflLightTestSetMessage("TEX\244\254\244\242\244\352\244\336\244\273\244\363");
            cflLightTestFreeBuffers(*viewerSlot);
            XenoActorRelease(*viewerSlot);
            *viewerSlot = 0;
        } else {
            extension[1] = 'x';
            extension[2] = 'h';
            extension[3] = 'r';
            (*viewerSlot)->xhrFile = cflLightTestLoadFile(1, fileName);
            if ((*viewerSlot)->xhrFile == 0) {
                /* JP: XHRがありません
                 * EN: No XHR file. */
                cflLightTestSetMessage("XHR\244\254\244\242\244\352\244\336\244\273\244\363");
                cflLightTestFreeBuffers(*viewerSlot);
                XenoActorRelease(*viewerSlot);
                *viewerSlot = 0;
            } else {
                extension[1] = 'x';
                extension[2] = 'a';
                extension[3] = 'p';
                (*viewerSlot)->xapFile = cflLightTestLoadFile(2, fileName);
                extension[0] = 0;
                do {
                    extension--;
                } while (*extension != '/');
                strcpy(baseName, extension + 1);
                XenoActorRebuildBuffers(*viewerSlot);
                return;
            }
        }
    }
}

s32 sprintf();

void XenoActorSetMode(void *actor, s32 mode);

/* Reloads the .xap block of an existing view; without the .xap extension it shows a message instead. */
void cflLightTestViewReloadXap(CflLightTestView **viewerSlot, char *fileName) {
    char messageText[64];
    char *extension;
    CflLightTestView *viewer;

    extension = stringFindSubstring(fileName, ".xap");
    if (extension == 0) {
        /* JP: .xapではありません
         * EN: Not a .xap file. */
        sprintf(messageText, ".xap\244\307\244\317\244\242\244\352\244\336\244\273\244\363");
        cflLightTestSetMessage(messageText);
        return;
    }
    viewer = *viewerSlot;
    if (viewer == 0) {
        /* JP: モデルを読み込んでください
         * EN: Please load a model. */
        cflLightTestSetMessage("\245\342\245\307\245\353\244\362\306\311\244\337\271\376\244\363\244\307\244\257\244\300\244\265\244\244");
        return;
    }
    if (viewer->xapFile != 0) {
        RgHeapFree(viewer->xapFile, "CFLLightTest.euc.c", 0x13B);
        (*viewerSlot)->xapFile = 0;
    }
    extension[1] = 'x';
    extension[2] = 'a';
    extension[3] = 'p';
    (*viewerSlot)->xapFile = cflLightTestLoadFile(2, fileName);
    XenoActorRebuildBuffers(*viewerSlot);
    XenoActorSetMode(*viewerSlot, 0);
}

char cflLightTestMessageBuffer[64] = { 0 };

typedef short s16;

/* Host file request block at gCflLightTestRequestBlock (a tool on the development PC would answer it; none exists here): text window at 0x10, requested file name at 0x11C. */
typedef struct CflLightTestRequestState {
    s32 unk_00;
    s32 textX;
    s32 textY;
    s32 fileRequestPending;           /* 0x0C: set to 1 while a file request is pending */
    char message[0x100];        /* 0x10 */
    s32 unk_110;
    s32 unk_114;
    void *printFunction;        /* 0x118: xglFontDebugPrintf */
    char fileName[0x102];       /* 0x11C */
    s16 unk_21E;
    s16 unk_220;
} CflLightTestRequestState;

#define gCflLightTestRequest gCflLightTestRequestBlock

/* The file name block is the fileName field of the request block (0x11C in). */

#define offsetof(type, field) ((s32) &((type *) 0)->field)

#define CONTAINER_OF(member, type, field) ((type *) ((void *) (member) - offsetof(type, field)))

typedef struct CflLightTestFileNameBlock {
    char fileName[0x102];
} CflLightTestFileNameBlock;

#define gCflLightTestFileName (*(CflLightTestFileNameBlock *) gCflLightTestRequestFileName)

extern CflLightTestRequestState gCflLightTestRequestBlock;


extern unsigned char xglFontDebugPrintf[];

/* Resets the host file request block: text window position, the message text and an empty requested file name. */
void cflLightTestRequestWindowInit(const char *text)
{
  gCflLightTestRequest.textX = 0x14;
  gCflLightTestRequest.textY = 0x14;
  gCflLightTestRequest.unk_00 = 8;
  gCflLightTestRequest.fileRequestPending = 0;
  strcpy(gCflLightTestRequest.message, text);
  gCflLightTestRequest.printFunction = xglFontDebugPrintf;
  gCflLightTestRequest.unk_110 = 0x027B0000;
  gCflLightTestRequest.unk_114 = 0x100000;
  gCflLightTestRequest.fileName[0] = 0;
}

extern unsigned char gCflLightTestRequestFileName[];

s32 xglRenderIoBegin();

s32 xglRenderIoEnd();

s32 xglSleep();

/* Stores the requested file name, marks the request pending and waits for two IO cycles; returns -1 in every case,
 * so the callers (which continue only on 1) never open a file. */
s32 cflLightTestFileRequest(const char *fileName)
{
  CflLightTestRequestState *fileRequest;

  strcpy(gCflLightTestFileName.fileName, fileName);
  fileRequest = CONTAINER_OF(&gCflLightTestFileName, CflLightTestRequestState, fileName);
  fileRequest->unk_220 = fileRequest->unk_21E = 0;
  fileRequest->fileRequestPending = 1;
  xglRenderIoBegin();
  xglSleep();
  xglRenderIoEnd();
  xglSleep();
  return -1;
}


/* One of the eight CF LIGHT test slots: the loaded file name, the actor and its two motion numbers. */
typedef struct CflLightTestSlotEntry {
    char fileName[0x20];      /* +0x00 */
    CflLightTestPlayback *actor; /* +0x20 */
    s32 id;                   /* +0x24: third sprintf argument */
    s32 playMode;             /* +0x28 */
} CflLightTestSlotEntry;

typedef struct CflLightTestSlotTable {
    CflLightTestSlotEntry slots[8];
} CflLightTestSlotTable;

extern CflLightTestSlotTable gCflLightSlotTable;


void XenoActorSetBlendFrames(void *actor, float value);

void XenoActorRequestLocalBlend(void *actor);


/* Starts the current slot actor on channel 12 with its play mode and copies the play mode into its id. */
void cflLightTestSlotPlay(void) {
    CflLightTestPlayback *actor = gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor;

    if (actor != 0) {
        XenoActorSetBlendFrames(actor, 12.0f);
        XenoActorRequestLocalBlend(actor);
        XenoActorSetMode(actor, gCflLightSlotTable.slots[gCflLightTestSlotIndex].playMode);
        gCflLightSlotTable.slots[gCflLightTestSlotIndex].id = gCflLightSlotTable.slots[gCflLightTestSlotIndex].playMode;
    }
}

/* Starts the current slot actor on channel 12, then swaps its id and playMode fields. */
void cflLightTestSlotPlaySwapId(void) {
    CflLightTestPlayback *actor = gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor;

    if (actor != 0) {
        XenoActorSetBlendFrames(actor, 12.0f);
        XenoActorRequestLocalBlend(actor);
        XenoActorSetMode(actor, gCflLightSlotTable.slots[gCflLightTestSlotIndex].playMode);
        {
            s32 id = gCflLightSlotTable.slots[gCflLightTestSlotIndex].id;

            gCflLightSlotTable.slots[gCflLightTestSlotIndex].id = gCflLightSlotTable.slots[gCflLightTestSlotIndex].playMode;
            gCflLightSlotTable.slots[gCflLightTestSlotIndex].playMode = id;
        }
    }
}

/* One slot as the slot functions see it; the entries are 0x2C bytes each. */
typedef struct CflLightTestSlotView {
    CflLightTestPlayback *playback; /* +0x00 */
    char *messageText;           /* +0x04: third sprintf argument */
    s32 frameIndex;              /* +0x08 */
    char nextFileName[0x20];     /* +0x0C: file name of the following slot */
} CflLightTestSlotView;

extern unsigned short gPad0RepeatedButtons[];

extern unsigned char gCflLightTestSlotViews[];

/* Steps the current slot frame index with pad 0 repeated bits 0x2000 (RIGHT: forward) or 0x8000 (LEFT: back) and wraps it at the cycle frame count. */
void cflLightTestSlotAdvanceFrame(void) {
    s32 playingSlot = gCflLightTestSlotIndex;
    CflLightTestSlotView *slotView = CONTAINER_OF((s32 *) gCflLightTestSlotViews + playingSlot * 11, CflLightTestSlotView, frameIndex);
    s32 *slotFrameIndex = (s32 *) gCflLightTestSlotViews + playingSlot * 11;
    CflLightTestCycle *cycle;

    if (slotView->playback == 0) {
        return;
    }
    cycle = slotView->playback->cycle;
    if (cycle == 0) {
        return;
    }
    if (gPad0RepeatedButtons[0] & 0x2000) {
        *slotFrameIndex = *slotFrameIndex + 1;
        if (*slotFrameIndex < cycle->frameCount) {
            return;
        }
        *slotFrameIndex = 0;
    } else if (gPad0RepeatedButtons[0] & 0x8000) {
        *slotFrameIndex = *slotFrameIndex - 1;
        if (*slotFrameIndex >= 0) {
            return;
        }
        *slotFrameIndex = cycle->frameCount - 1;
    }
}




/* Draws the info line (ID, next play mode, last frame) of the current slot when its actor has a cycle. */
void cflLightTestSlotDrawInfo(s32 x, s32 y) {
    char infoText[0x40];

    if (gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor != 0 && gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor->cycle != 0) {
        sprintf(infoText, "ID %3d -> NEXT %3d / %3d", gCflLightSlotTable.slots[gCflLightTestSlotIndex].id,
                      gCflLightSlotTable.slots[gCflLightTestSlotIndex].playMode,
                      gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor->cycle->frameCount - 1);
        xglFontPrint(x + 0x82, y, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
        xglFontPrintDirect(infoText);
    }
}





void cflLightTestRequestWindowInit(const char *text);

s32 cflLightTestFileRequest(const char *fileName);

s32 strcmp();

s32 strlen();


s32 memset();

extern CflLightTestSlotView gCflLightTestSlotEntries[];

/* Actor row: asks the host tool for a file name, loads the four files of the actor into the current slot and sets
 * bit 0x1000 of the actor state of slot 1. */
void cflLightTestActorLoad(void) {
    u8 hostFilePath[0x100];

    memset(hostFilePath, 0, 0x100);
    cflLightTestRequestWindowInit(gCflLightTestHostPrefix);
    if (cflLightTestFileRequest(gCflLightTestFilePath) == 1) {
        if (strcmp(gCflLightTestRequestFileName, "")) {
            char *scanStart = gCflLightTestFilePath - 1;
            char *baseNameStart;

            sprintf(hostFilePath, "%s%s", gCflLightTestHostPrefix, gCflLightTestRequestFileName);
            strcpy(gCflLightTestFilePath, gCflLightTestRequestFileName);
            baseNameStart = scanStart + strlen(gCflLightTestFilePath);
            while (baseNameStart != gCflLightTestFilePath) {
                if (*baseNameStart == '/') {
                    baseNameStart++;
                    break;
                }
                baseNameStart--;
            }
            *baseNameStart = 0;
            cflLightTestViewLoadAll(&gCflLightTestSlotEntries[gCflLightTestSlotIndex], hostFilePath,
                          gCflLightTestSlotEntries[gCflLightTestSlotIndex - 1].nextFileName);
            if (gCflLightTestSlotIndex == 1) {
                gCflLightTestSlotEntries[1].playback->stateFlags |= 0x1000;
            }
        }
    }
}



/* Map row: asks the host tool for a file name and loads the model and texture into the fixed slot through cflLightTestViewLoadPxyTxy. */
void cflLightTestMapLoad(void) {
    u8 hostFilePath[0x100];

    memset(hostFilePath, 0, 0x100);
    cflLightTestRequestWindowInit(gCflLightTestHostPrefix);
    if ((cflLightTestFileRequest(gCflLightTestFilePath) == 1) && (strcmp(gCflLightTestRequestFileName, "") != 0)) {
        sprintf(hostFilePath, "%s%s", gCflLightTestHostPrefix, gCflLightTestRequestFileName);
        cflLightTestViewLoadPxyTxy(&gCflLightTestFixedSlot, hostFilePath);
    }
}


/* Motion row: asks the host tool for a file name and loads it as the .xap motion of the current slot through cflLightTestViewReloadXap. */
void cflLightTestMotionLoad(void) {
    u8 hostFilePath[0x100];

    memset(hostFilePath, 0, 0x100);
    cflLightTestRequestWindowInit(gCflLightTestHostPrefix);
    if ((cflLightTestFileRequest(gCflLightTestFilePath) == 1) && (strcmp(gCflLightTestRequestFileName, "") != 0)) {
        sprintf(hostFilePath, "%s%s", gCflLightTestHostPrefix, gCflLightTestRequestFileName);
        cflLightTestViewReloadXap(&gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor, hostFilePath);
    }
}

/* Moves the current slot with pad 0 repeated bits 0x2000 (RIGHT: next) or 0x8000 (LEFT: previous); wraps at 8 slots. */
void cflLightTestSlotStep(void) {
    s32 nextSlot;

    if (gPad0RepeatedButtons[0] & 0x2000) {
        nextSlot = gCflLightTestSlotIndex + 1;
        gCflLightTestSlotIndex = nextSlot;
        if (nextSlot >= 8) {
            gCflLightTestSlotIndex = 0;
        }
    } else if (gPad0RepeatedButtons[0] & 0x8000) {
        nextSlot = gCflLightTestSlotIndex - 1;
        if (nextSlot < 0) {
            gCflLightTestSlotIndex = 7;
        } else {
            gCflLightTestSlotIndex = nextSlot;
        }
    }
}

/* Draws the current slot text lines: its file name (or Empty) and, when the actor exists, FRAME n from its frame time. */
void cflLightTestSlotDrawName(s32 x, s32 y) {
    char infoText[0x40];
    CflLightTestPlayback *actor = gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor;

    if (strcmp(gCflLightSlotTable.slots[gCflLightTestSlotIndex].fileName, "")) {
        sprintf(infoText, "ID %3d Name %s", gCflLightTestSlotIndex,
                      gCflLightSlotTable.slots[gCflLightTestSlotIndex].fileName);
    } else {
        sprintf(infoText, "ID %3d Empty", gCflLightTestSlotIndex);
    }
    xglFontPrint(x + 130, y, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
    xglFontPrintDirect(infoText);
    if (actor != 0) {
        xglFontPrint(330, 380, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
        sprintf(infoText, "FRAME %4d\n", (s32) actor->frameTime);
        xglFontPrintDirect(infoText);
    }
}

extern PadRecord PadData;

void xglCurSetRotateY(float angle);

void xglCurApplyVector(Vector4 *destination, const Vector4 *source);

/* Moves the current slot actor: the right stick changes offsetX, the left stick (rotated by the camera yaw) changes posX and posZ,
 * and held bits 4 and 1 raise and lower posY. */
void cflLightTestActorPadMove(void) {
    Vector4 rightStick;
    Vector4 leftStick;
    float speed = 5.0f;
    CflLightTestPlayback *actor = gCflLightSlotTable.slots[gCflLightTestSlotIndex].actor;

    if (actor != 0) {
        rightStick.x = PadData.rightX;
        rightStick.y = 0.0f;
        rightStick.z = PadData.rightY;
        rightStick.w = 1.0f;
        leftStick.x = PadData.leftX;
        leftStick.y = 0.0f;
        leftStick.z = PadData.leftY;
        leftStick.w = 1.0f;
        xglCurSetRotateY(xglStudioGetCamera2(0)->travel.rotation.y);
        xglCurApplyVector(&leftStick, &leftStick);
        actor->offsetX += rightStick.x * 0.0003f * speed;
        actor->posX += leftStick.x * 0.0002f * speed;
        actor->posZ += leftStick.z * 0.0002f * speed;
        if (PadData.held & 4) {
            actor->posY += 0.002f * speed;
        }
        if (PadData.held & 1) {
            actor->posY -= 0.002f * speed;
        }
    }
}





extern u8 gCflLightTestPartFlags[];


void *InstanceOfRgHeapById(s32 id);

void InitRgHeap(void *heap, unsigned int address, unsigned int size);

void XenoActorReleaseAll(void);

void XenoActorPoolInitDefault(void);

void xglStudioReset(void);

void setCurrentStudio(s32 studio);

void xglStudioMainCameraInit(void);

void xglCameraSetPadPort(struct XglCamera *camera, s32 port);

void gifStateSetTimings(s32 a, s32 b, s32 c);

void sdvStoreValue(s32 value);

void studioCameraAt(struct XglCamera **camera, s32 index);

void pxySetFieldMode(s32 enabled);

void pxyEnableFlag8(void);

void XenoActorSetHoldFlag(void);

void XenoActorClearHoldFlag(void);

void XenoActorSetPartFlags(CflLightTestPlayback *actor, u8 *flags);

void cflLightTestDrawMessage(void);

void XenoActorDoit(void);

void XenoActorDisp(void);

void xglRenderClearFrame(void);


/* CF LIGHT test main loop (the CF LIGHT row of the debug launcher): runs the four-row menu until SELECT+START, then releases the actors. */
void cflLightTestMainLoop(void) {
    struct XglCamera *camera;
    unsigned int i;
    s32 holdState = 0;

    for (i = 0; i < 0x100; i++) {
        gCflLightTestPartFlags[i] = 1;
    }
    InitRgHeap(InstanceOfRgHeapById(0), 0xE00000, 0x2EE000);
    InitRgHeap(InstanceOfRgHeapById(1), 0x10EE000, 0x7D0000);
    InitRgHeap(InstanceOfRgHeapById(2), 0x18BE000, 0x2EE000);
    XenoActorReleaseAll();
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 2;
    xglCameraSetPadPort(camera, 0);
    gifStateSetTimings(5, 0x80, 15);
    memset(&gCflLightSlotTable, 0, 0x160);
    sdvStoreValue(1);
    while ((PadData.heldAndPressed & 0x8000100) != 0x8000100) {
        studioCameraAt(&camera, 0);
        pxySetFieldMode(1);
        pxyEnableFlag8();
        if (gCflLightTestMenuOpen == 1) {
            if (PadData.repeated & 0x1000) {
                if (--gCflLightTestMenuRow < 0) {
                    gCflLightTestMenuRow = 3;
                }
            } else if (PadData.repeated & 0x4000) {
                if (++gCflLightTestMenuRow >= 4) {
                    gCflLightTestMenuRow = 0;
                }
            } else if (PadData.pressed & 0x10) {
                if (gCflLightTestMenuItems[gCflLightTestMenuRow].onTriangle) {
                    gCflLightTestMenuItems[gCflLightTestMenuRow].onTriangle();
                }
            } else if (PadData.pressed & 0x40) {
                if (gCflLightTestMenuItems[gCflLightTestMenuRow].onCross) {
                    gCflLightTestMenuItems[gCflLightTestMenuRow].onCross();
                }
            } else if (PadData.pressed & 0x20) {
                if (gCflLightTestMenuItems[gCflLightTestMenuRow].onCircle) {
                    gCflLightTestMenuItems[gCflLightTestMenuRow].onCircle();
                }
            } else if (PadData.pressed & 0x80) {
                if (gCflLightTestMenuItems[gCflLightTestMenuRow].onSquare) {
                    gCflLightTestMenuItems[gCflLightTestMenuRow].onSquare();
                }
            }
            for (i = 0; i < 4; i++) {
                if (i == gCflLightTestMenuRow) {
                    xglFontPrint(10, i * 20 + 10, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col60c000;");
                } else {
                    xglFontPrint(10, i * 20 + 10, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
                }
                xglFontPrintDirect(gCflLightTestMenuItems[i].label);
                if (gCflLightTestMenuItems[i].draw) {
                    gCflLightTestMenuItems[i].draw(10, i * 20 + 10);
                }
            }
            if (gCflLightTestMenuItems[gCflLightTestMenuRow].update) {
                gCflLightTestMenuItems[gCflLightTestMenuRow].update();
            }
            camera->cameraState = 1;
            cflLightTestActorPadMove();
        } else if (gCflLightTestMenuOpen == 0) {
            camera->cameraState = 2;
        }
        if (PadData.pressed & 0x800) {
            holdState = holdState != 1;
        }
        if (PadData.repeated & 0x100) {
            holdState = 2;
        }
        if (PadData.pressed & 0x10) {
            if (gCflLightTestMenuOpen == 1) {
                gCflLightTestMenuOpen = 0;
            } else if (gCflLightTestMenuOpen == 0) {
                gCflLightTestMenuOpen = 1;
            }
        }
        if (holdState == 1) {
            XenoActorSetHoldFlag();
        } else {
            XenoActorClearHoldFlag();
        }
        if (holdState == 2) {
            holdState = 1;
        }
        if (gCflLightTestFixedSlot != 0) {
            gCflLightTestFixedSlot->stateFlags |= 0x40000000;
            XenoActorSetPartFlags(gCflLightTestFixedSlot, gCflLightTestPartFlags);
        }
        cflLightTestDrawMessage();
        XenoActorDoit();
        XenoActorDisp();
        ((void (*)(void)) xglSleep)();
    }
    sdvStoreValue(0);
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

u8 gCflLightTestPartFlags[256];

CflLightTestSlotTable gCflLightSlotTable;

CflLightTestRequestState gCflLightTestRequestBlock;
