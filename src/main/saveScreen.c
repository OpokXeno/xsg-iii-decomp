#include "common.h"
#include "main/menuStatusWindows.h"
#include "main/messageRuntime.h"
#include "shared.h"

#include "main/saveScreen.h"
#include "main/xgl_render.h"
#include "main/xgl_cd.h"
#include "main/optionsSceneReturn.h"
#include "main/screenMonitor.h"
#include "gs.h"
#include "main/xgl_dma.h"
#include "main/xglDebugFile.h"
#include "main/partyRoster.h"
#include "main/pagedTable.h"
#include "main/mcSaveImage.h"
#include "main/padStatus.h"
#include "main/fontQueue.h"
#include "main/fontWidth.h"
#include "ov02/battle_unit_slots.h"
#include "main/helpLine.h"
#include "main/keyGuide.h"
#include "main/systemMessageTable.h"
#include "main/xglFontDraw.h"
#include "main/runtime.h"

u8 *resCmdFormatText(u8 *cursor, const char *format, int value, int flag);

/* A menu step: setup != 0 prepares it, 0 runs one frame. */
typedef void (*SaveMenuCallback)(int setup);
/* Draws one screen at the given alpha. */
typedef void (*SaveDrawCallback)(unsigned char alpha);

void saveScreenShowSheet(const char *sheetText, int withSetup, SaveMenuCallback nextMenu, SaveDrawCallback nextDraw);

struct SaveScreenRecordRow {
    unsigned short key;
    unsigned short extra;
};

/* Text id of each record kind (key = record id / 10); the row { 0, 0xFFFF } ends the table. The three zero rows after
 * it keep the next object, the quadword-aligned thumbnail DMA packet, on its 16-byte boundary. */
struct SaveScreenRecordRow saveScreenRecordTable[60] = {
    { 0x324, 0x302 }, { 0x2BF, 0x303 }, { 0x2C5, 0x304 }, { 0x346, 0x305 },
    { 0x34F, 0x306 }, { 0x358, 0x307 }, { 0x35F, 0x308 }, { 0x2DA, 0x309 },
    { 0x2E3, 0x30A }, { 0x2F8, 0x30B }, { 0x065, 0x2BC }, { 0x068, 0x2BC },
    { 0x06B, 0x2BC }, { 0x06F, 0x2BD }, { 0x07C, 0x2BE }, { 0x083, 0x2BE },
    { 0x07E, 0x2BE }, { 0x086, 0x2BE }, { 0x0A4, 0x2BF }, { 0x0AF, 0x2BF },
    { 0x0B5, 0x2BF }, { 0x0B8, 0x2BF }, { 0x0BE, 0x2BF }, { 0x0C3, 0x2BF },
    { 0x0C9, 0x2BF }, { 0x090, 0x2C0 }, { 0x0D5, 0x2C1 }, { 0x0D8, 0x2C1 },
    { 0x0E2, 0x2C1 }, { 0x0F1, 0x2C2 }, { 0x0F5, 0x2C2 }, { 0x10F, 0x2C3 },
    { 0x113, 0x2C3 }, { 0x123, 0x2C4 }, { 0x137, 0x2C5 }, { 0x157, 0x2C6 },
    { 0x161, 0x2C6 }, { 0x163, 0x2C6 }, { 0x167, 0x2C6 }, { 0x127, 0x2C4 },
    { 0x13F, 0x2C5 }, { 0x143, 0x2C5 }, { 0x174, 0x2C7 }, { 0x182, 0x2C8 },
    { 0x194, 0x2C9 }, { 0x1B1, 0x2CA }, { 0x1B3, 0x2CB }, { 0x1B6, 0x2CC },
    { 0x1BC, 0x2CD }, { 0x1BE, 0x2CE }, { 0x1C2, 0x2CE }, { 0x197, 0x2C9 },
    { 0x19B, 0x2C9 }, { 0x19F, 0x2C9 }, { 0x1A3, 0x2C9 }, { 0x1C4, 0x2CE },
    { 0x000, 0xFFFF },
    { 0x000, 0x000 }, { 0x000, 0x000 }, { 0x000, 0x000 },
};

/*
 * Looks up the row of saveScreenRecordTable whose key is recordId / 10 (row 0 when none matches). Returns the row's text id
 * (rows 10 and up, id = row + 0x2C6) or else its extra value; when outPair is set, the record words +0x08 and +0x0C
 * get the extra value and the text id.
 */
int saveScreenRecordLookup(int *outPair, int recordId) {
    int rowExtra = 0;
    int rowTextId;
    int rowIndex;

    if (outPair != 0) {
        outPair[2] = 0;
        outPair[3] = 0;
    }
    rowTextId = 0;
    rowIndex = 0;
    while (1) {
        if (recordId / 10 == saveScreenRecordTable[rowIndex].key) {
            rowExtra = saveScreenRecordTable[rowIndex].extra;
            rowTextId = (rowIndex >= 10) ? rowIndex + 0x2C6 : 0;
            break;
        }
        if (saveScreenRecordTable[rowIndex].key == 0 && saveScreenRecordTable[rowIndex].extra == 0xFFFF) {
            rowIndex = 0;
            break;
        }
        rowIndex++;
    }
    if (outPair != 0) {
        outPair[2] = rowExtra;
        outPair[3] = rowTextId;
    }
    return (rowTextId != 0) ? rowTextId : rowExtra;
}

struct McSlots {
    unsigned char fileIndexes[5];           /* file entry index per slot */
    unsigned char fileStatusBytes[5];       /* cleared by saveScreenClearStatusBytes */
};

/* The save screen state block at gSaveScreen (0x5BB40 bytes). */
struct McScreen {
    unsigned char fileUsed[100];            /* +0x000: card directory, nonzero = the file exists */
    unsigned char lastSavedFile;            /* +0x064 */
    unsigned char unmodeled_065[0x2000 - 0x65];
    SaveImage picture;                  /* +0x2000: file being loaded */
    unsigned char scanBuffer[0x10];         /* +0x150B0: buffer xglMcRequest fills */
    unsigned char thumbnails[5][0xE000];    /* +0x150C0: one decoded picture per slot */
    signed char message[0x80];              /* +0x5B0C0 */
    unsigned char fields[0x340];            /* +0x5B140 */
    SaveDrawCallback draw;           /* +0x5B480 */
    SaveDrawCallback drawFading;                  /* +0x5B484 */
    SaveMenuCallback menu;                /* +0x5B488 */
    SaveDrawCallback nextDraw;                        /* +0x5B48C */
    SaveMenuCallback nextMenu;                        /* +0x5B490 */
    char textBuffer[0x100];                 /* +0x5B494: the formatted text of messageText */
    const char *messageText;                /* +0x5B594 */
    PagedTable portTable;         /* +0x5B598: menu of the two card ports */
    PagedTable fileTable;         /* +0x5B5D4: menu of the files */
    ChoicePrompt gauge;                   /* +0x5B610 */
    McFileList fileList;             /* +0x5B61C */
    signed char lastFile;                   /* +0x5BB0C */
    signed char cursorRow;                  /* +0x5BB0D */
    signed char fileCount;                  /* +0x5BB0E */
    unsigned char ringAlpha[3];             /* +0x5BB0F: one level per ring slot */
    struct McSlots slots;                   /* +0x5BB12 */
    short fade;                             /* +0x5BB1C: fade step, full at 16 */
    short fadeLevel;                        /* +0x5BB1E: the level value saveScreenBeginLevelFade sets */
    unsigned char port;                     /* +0x5BB20 */
    unsigned char levelIndex[1];            /* +0x5BB21 */
    unsigned char mode;                     /* +0x5BB22 */
    unsigned char uiState;                  /* +0x5BB23 */
    unsigned char requestBits[1];           /* +0x5BB24 */
    signed char messagePending;                      /* +0x5BB25 */
    signed char cardBusy;                   /* +0x5BB26 */
    signed char fadeStage;                  /* +0x5BB27 */
    unsigned char fadeProgress[1];          /* +0x5BB28 */
    signed char cardReadPending;                      /* +0x5BB29 */
    unsigned char loadingSlot;              /* +0x5BB2A */
    signed char fileImageReady;             /* +0x5BB2B */
    signed char clearDataFound;                    /* +0x5BB2C */
    signed char unmodeled_5BB2D;
    signed char displayState;               /* +0x5BB2E: set to 2 by saveScreenConfirmNewGame */
    signed char fileLoaded;                     /* +0x5BB2F */
    unsigned char unmodeled_5BB30[0x10];
};
extern struct McScreen *gSaveScreen;

/* Formats text (a messageTextGet result) with value into the screen message; clears the message when text is 0. */
void saveScreenSetFormattedMessage(const char *text, int value) {
    if (text != 0) {
        sprintf(&gSaveScreen->message[0], text, value);
        return;
    }
    gSaveScreen->message[0] = 0;
}

void seVoiceStartDefault(unsigned int handle);

/*
 * Sets the menu step: a nonzero menu is set up and stored as screen->menu. With none, the display state is set to 1 (after the default voice when the screen mode is not 2).
 */
void saveScreenSetMenu(SaveMenuCallback menu, SaveDrawCallback draw) {
    struct McScreen *screen;

    if (menu != 0) {
        menu(1);
    }
    screen = gSaveScreen;
    screen->menu = menu;
    if (menu != 0) {
        return;
    }
    if (screen->mode != 2) {
        seVoiceStartDefault(7);
        screen = gSaveScreen;
    }
    screen->displayState = 1;
}

/*
 * Makes draw the current screen when it changed (the old one fades out), and steps the file list
 * alpha values. Falls through without a return value.
 */
int saveScreenSetDraw(SaveDrawCallback draw) { /* declared int, returns nothing */
    struct McScreen *screen;
    struct McScreen *last;
    SaveDrawCallback previousDraw;

    screen = gSaveScreen;
    if (draw != screen->draw) {
        setSteppedValue(&screen->fileList.fadingAlpha, screen->fileList.drawAlpha.level, 0);
        setSteppedValue(&gSaveScreen->fileList.drawAlpha, 0, 0x80);
        last = gSaveScreen;
        previousDraw = last->draw;
        last->draw = draw;
        last->drawFading = previousDraw;
    }
}

/* Sets the menu step, then the screen. */
int saveScreenSetMenuAndDraw(SaveMenuCallback menu, SaveDrawCallback draw) {
    saveScreenSetMenu(menu, draw);
    return saveScreenSetDraw(draw);
}

struct McCardRequest {
    unsigned char unmodeled_00[4];
    void *screen;
    unsigned char unmodeled_08[4];
    void (*callback)(void);
};


/* Selects the message sheet: resets the sheet to 0, then sets it to sheetIndex. */
void saveScreenSetMessage(const char *sheetText) {
    helpLineSetText(0);
    helpLineSetText(sheetText);
}

/* Formats format with value and flag into the buffer at cursor and returns the buffer (a plain sprintf helper; the
   name comes from the script command ";mpeg2" whose resCommandTable entry holds its address, it has nothing to do
   with MPEG). */
u8 *resCmdFormatText(u8 *cursor, const char *format, int value, int flag) {
    sprintf(cursor, format, value, flag);
    return cursor;
}

/* Formats text into the screen's text buffer with value and flag; returns the buffer. */
u8 *saveScreenFormatText(const char *text, int value, int flag) {
    return resCmdFormatText(&gSaveScreen->textBuffer[0], text, value, flag);
}

/* Stores the message text id and marks the message pending. */
void saveScreenSetMessageText(const char *text) {
    struct McScreen *screen = gSaveScreen;

    screen->messageText = text;
    screen->messagePending = 1;
}

void saveScreenPortMenuUpdate(s32 setup);
void saveScreenDrawMenu(u8 alpha);
void saveScreenHandleError(struct McScreen *screen, unsigned short cardResult);
void xglMcReset(void);

/*
 * Handles a card error: card results 1, 2 and 255 are not errors. Otherwise clears the file state, shows the
 * error message and resets the card.
 */
void saveScreenHandleCardResult(void) {
    u16 result = gSaveScreen->fileList.portResult[gSaveScreen->port];

    if ((u16) (result - 1) < 2 || result == 255) {
        return;
    }
    gSaveScreen->messagePending = 0;
    gSaveScreen->cardBusy = 0;
    gSaveScreen->fadeStage = 0;
    ((void (*)(void)) saveScreenHandleError)();
    gSaveScreen->cardReadPending = 0;
    xglMcReset();
    saveScreenShowSheet(saveScreenFormatText(gSaveScreen->messageText, gSaveScreen->port + 1, 0), 1,
                  (void *) saveScreenPortMenuUpdate, (void *) saveScreenDrawMenu);
    seVoiceStartDefault(3);
}

void saveScreenSetupMenuHandler(int arg0);
void saveScreenPlainMenuHandler(int arg0);

/* Shows the sheet text sheetText with its cancel and done callbacks; withSetup picks the setup or the plain menu
   handler. */
void saveScreenShowSheet(const char *sheetText, int withSetup, SaveMenuCallback nextMenu, SaveDrawCallback nextDraw) {
    struct McScreen *screen;

    saveScreenSetMessage(sheetText);
    screen = gSaveScreen;
    screen->nextMenu = nextMenu;
    screen->nextDraw = nextDraw;
    saveScreenSetMenuAndDraw(withSetup != 0 ? saveScreenSetupMenuHandler : saveScreenPlainMenuHandler, 0);
}

int menuPadConfirmPressed(void);
void keyGuideClearEntries(void);
s32 menuPadCancelPressed(void);

/* Menu handler: setup != 0 clears the setup status; otherwise, in ready mode 0x20 or 0x40, runs the stored event. */
void saveScreenSetupMenuHandler(int setup) {
    struct McScreen *screen;

    if (setup != 0) {
        keyGuideClearEntries();
        keyGuideAddEntry(0x40, messageTextGet(0x1F));
        keyGuideAddEntry(0x20, 0);
        keyGuideCommit();
        return;
    }
    if (menuPadConfirmPressed() || menuPadCancelPressed()) {
        SaveMenuCallback menu;
        SaveDrawCallback draw;

        screen = gSaveScreen;
        menu = screen->nextMenu;
        do {
            draw = gSaveScreen->nextDraw;
        } while (0);
        saveScreenSetMenuAndDraw(menu, draw);
        seVoiceStartDefault(8);
        screen = gSaveScreen;
        screen->nextMenu = 0;
        screen->nextDraw = 0;
    }
}

/* Menu handler: setup != 0 clears the setup status; otherwise, in ready mode 0x20, runs the stored event. */
void saveScreenPlainMenuHandler(int setup) {
    struct McScreen *screen;
    struct McScreen *after;

    if (setup != 0) {
        keyGuideClearEntries();
        keyGuideAddEntry(0x20, 0);
        keyGuideCommit();
        return;
    }
    if (menuPadConfirmPressed()) {
        SaveMenuCallback menu;
        SaveDrawCallback draw;

        screen = gSaveScreen;
        menu = screen->nextMenu;
        do {
            draw = gSaveScreen->nextDraw;
        } while (0);
        saveScreenSetMenuAndDraw(menu, draw);
        seVoiceStartDefault(8);
        after = gSaveScreen;
        after->nextMenu = 0;
        after->nextDraw = 0;
    }
}


/* Opens the Yes/No prompt with text (startOnSecond != 0 highlights the second answer) and stores nextMenu and nextDraw,
   which become the menu and draw callbacks when the first answer is chosen (the second answer returns to the active
   menu). Requests state 6. */
void saveScreenStartGauge(const char *text, int startOnSecond, SaveMenuCallback nextMenu, SaveDrawCallback nextDraw) {
    struct McScreen *screen;

    choicePromptInit(&gSaveScreen->gauge, text, startOnSecond, 0);
    screen = gSaveScreen;
    screen->nextMenu = nextMenu;
    screen->nextDraw = nextDraw;
    keyGuideSetStandard(6, 0);
    gSaveScreen->requestBits[0] = 1;
}

/* Per-frame step of the prompt request: when it finishes, the first answer installs the stored nextMenu and nextDraw,
   the other answer returns to the active menu; the stored callbacks are cleared. */
void saveScreenGaugeStep(void) {
    if (choicePromptUpdate(&gSaveScreen->gauge, 1)) {
        if (gSaveScreen->gauge.state == 0) {
            saveScreenSetMenuAndDraw(gSaveScreen->nextMenu,
                                  gSaveScreen->nextDraw);
            seVoiceStartDefault(2);
        } else {
            if (gSaveScreen->draw == 0) {
                saveScreenSetDraw(gSaveScreen->drawFading);
            }
            if (gSaveScreen->menu != 0) {
                gSaveScreen->menu(1);
            }
            seVoiceStartDefault(8);
        }
        gSaveScreen->requestBits[0] &= 0xFE;
        gSaveScreen->nextMenu = 0;
        gSaveScreen->nextDraw = 0;
    }
}

/* Card error step: clears request bit 0x01 and advances the gauge phase (choicePromptClose). */
void saveScreenHandleError(struct McScreen *screen, unsigned short cardResult) {
    gSaveScreen->requestBits[0] &= 0xFE;
    choicePromptClose(&gSaveScreen->gauge);
}

/* Sets the gauge flag 0x80 and request bit 0x02 (a request is pending). */
void saveScreenSetRequestFlag(void) {
    gSaveScreen->gauge.fadeOut = 0x80;
    gSaveScreen->requestBits[0] |= 2;
}

/* Starts the level fade: stage 1 at progress 0x80, level = levelIndex * 0x670 - fileList.fadeBase. */
void saveScreenBeginLevelFade(void) {
    gSaveScreen->fadeStage = 1;
    gSaveScreen->fadeProgress[0] = 0x80;
    gSaveScreen->fadeLevel = (gSaveScreen->levelIndex[0] * 0x670) - gSaveScreen->fileList.fadeBase;
}

/* Moves fade stage 1 to stage 2 while the fade byte is not negative; otherwise the stage returns to 0. */
void saveScreenStepFlagB(void) {
    if (((s8) gSaveScreen->fadeProgress[0] >= 0) && (gSaveScreen->fadeStage == 1)) {
        gSaveScreen->fadeStage = 2;
        return;
    }
    gSaveScreen->fadeStage = 0;
}

extern signed char gVsyncsPerFrame;

/* Steps the fade byte of gSaveScreen once per frame: stage 1 fades out to zero, stage 2 fades in until it turns
 * negative and returns to stage 0. */
void saveScreenStepFade(void) {
    if (gSaveScreen->fadeStage == 1) {
        if (gSaveScreen->fadeProgress[0] != 0) {
            gSaveScreen->fadeProgress[0] = gSaveScreen->fadeProgress[0] - ((u8) gVsyncsPerFrame << 4);
            return;
        }
    }
    if (gSaveScreen->fadeStage == 2) {
        if ((signed char) gSaveScreen->fadeProgress[0] >= 0) {
            gSaveScreen->fadeProgress[0] = gSaveScreen->fadeProgress[0] + ((u8) gVsyncsPerFrame << 4);
        } else {
            gSaveScreen->fadeStage = 0;
        }
    }
}

/* Clears the five slot file status bytes. */
void saveScreenClearStatusBytes(void) {
    s32 slot;

    slot = 0;
    do {
        gSaveScreen->slots.fileStatusBytes[slot] = 0;
        slot++;
    } while (slot < 5);
}

/* Clears the file state and picture state of all 50 file entries, then the slot status bytes. */
void saveScreenClearRecords(void) {
    s32 fileEntryIndex;

    for (fileEntryIndex = 0; fileEntryIndex < 50; fileEntryIndex++) {
        gSaveScreen->fileList.fileEntries[fileEntryIndex].fileState = 0;
        gSaveScreen->fileList.fileEntries[fileEntryIndex].pictureState = 0;
    }
    saveScreenClearStatusBytes();
}

struct McSlotRecord {
    unsigned int playTime; /* +0x00 */
    int unmodeled04;       /* +0x04 */
    unsigned char unmodeled_08[0x10 - 0x08];
    short row;           /* +0x10 */
    short rowSecond;     /* +0x12 */
    signed char rowFlag; /* +0x14 */
    signed char fileState;   /* +0x15: the entry's fileState */
    unsigned char unmodeled_16[0x18 - 0x16];
};

/* The McSlotRecord of slotIndex: a view over the file entries of the file list. */
static inline struct McSlotRecord *saveScreenSlotRecord(int slotIndex) {
    return &((struct McSlotRecord *) gSaveScreen->fileList.fileEntries)[slotIndex];
}


/* Reads one card file from saveFile (the picture buffer): a file that fails the check gets fileState 4, a loaded one
 * fileState 2 and the play time, row and row flag of its slot record. */
int saveScreenLoadFileRecord(int slotIndex, SaveImage *saveFile) {
    struct McSlotRecord *record = saveScreenSlotRecord(slotIndex);

    if (xglMcImageChecksum(saveFile, 0) == 0) {
        gSaveScreen->fileList.fileEntries[slotIndex].fileState = 4;
        return 0;
    }
    gSaveScreen->fileList.fileEntries[slotIndex].fileState = 2;
    record->playTime = xglClockDayTime2UInt(&saveFile->playTime);
    record->unmodeled04 = saveFile->savedState.money;
    record->row = saveFile->rosterTable.rosterPair.rosters[0].cursor;
    /* The pointer sum: entryIds[row] swaps the operands of the address addition. */
    record->row = *(saveFile->rosterTable.rosterPair.rosters[0].entryIds + (unsigned short) record->row);
    record->rowSecond = saveFile->battle.keySlots[(unsigned short) record->row - 1].expLevel;
    record->rowFlag = saveFile->clearMark;
    saveScreenRecordLookup(saveScreenSlotRecord(slotIndex), saveFile->savedState.saveTag);
    return 1;
}

/* The tail of a McFileEntry, reached from +4 of the entry; kept apart: the address form decides the emitted order. */
struct McFileFlags {
    unsigned char unmodeled_00[0x11];
    unsigned char fileState;
    unsigned char pictureState;
};

/* Gives every free file entry (fileState 0) a state: 1 while the card's free space holds another 95 blocks, else 3.
 * Returns how many entries got state 1. */
s32 saveScreenGrantFileStates(void) {
    s32 cardFreeBlocks;
    s32 i;
    s32 grantedCount;
    s32 fileEntryOffset;
    struct McFileFlags *fileEntryFlags;
    unsigned char grantedFileState;

    grantedCount = 0;
    cardFreeBlocks = gSaveScreen->fileList.freeSize;
    for (i = 0; i < 50; i++) {
        fileEntryOffset = 0x5B650 + i * 24;
        fileEntryFlags = (struct McFileFlags *) &((unsigned char *) gSaveScreen)[fileEntryOffset];
        if (fileEntryFlags->fileState == 0) {
            if (cardFreeBlocks >= 95) {
                grantedFileState = 1;
                cardFreeBlocks -= 95;
                grantedCount++;
            } else {
                grantedFileState = 3;
            }
            fileEntryFlags->fileState = grantedFileState;
        }
    }
    return grantedCount;
}

void cacheWritebackRange(void *start, void *end);
int sceGsSyncPath(int mode, int timeout);
int xglJpegEncode(JpegEncodeRequest *request);
extern XglRenderState sRender;
/* The GS packet that copies the frame to the thumbnail buffer (BITBLTBUF, TRXPOS, TRXREG, TRXDIR words); entries 8 and
 * 10 are filled in before each transfer. */
unsigned long long gSaveThumbnailDmaPacket[24] = {
    0, 0x5100000B00000000ULL, 0xA08B400000008001ULL, 0xE53531EEEEULL,
    0x30000ULL, 0x47ULL, 0x60ULL, 0x14ULL,
    0, 0x4CULL, 0, 0x6ULL,
    0x8000000080ULL, 0x8000000080ULL, 0, 0,
    0x71F700006FF8ULL, 0xFFFFFFFFULL, 0x1C0000002000ULL, 0,
    0x78F7000077F8ULL, 0xFFFFFFFFULL, 0, 0x3FULL,
};

/* Encodes the save icon (the 128 x 112 picture at GS block 0x3800, 8 blocks wide) into jpegBuffer at the given quality
 * (10 when quality is 0 or less). The bitblt packet gSaveThumbnailDmaPacket is sent first. Returns the encoded size. */
int saveThumbnailEncode(int quality, unsigned char *jpegBuffer)
{
    JpegEncodeRequest encodeRequest;
    unsigned long long bitbltWord;

    bitbltWord = 0x24020000 | (sRender.vram.draw_base << 5);
    gSaveThumbnailDmaPacket[10] = bitbltWord | (0xC800ULL << 19);
    gSaveThumbnailDmaPacket[8] = 0x801C0;
    cacheWritebackRange(gSaveThumbnailDmaPacket, gSaveThumbnailDmaPacket + 24);
    sceGsSyncPath(0, 0);
    xglDmaDirectNormal(2, (unsigned int) gSaveThumbnailDmaPacket, 12);
    sceGsSyncPath(0, 0);

    memset(&encodeRequest, 0, sizeof(encodeRequest));
    encodeRequest.outputBuffer = jpegBuffer;
    encodeRequest.frameBufferBase = 0x3800;
    encodeRequest.frameBufferWidth = 8;
    encodeRequest.width = 128;
    encodeRequest.height = 112;
    encodeRequest.originX = 0;
    encodeRequest.originY = 0;
    if (quality <= 0) {
        encodeRequest.luminanceQuality = 10;
        encodeRequest.chrominanceQuality = 10;
    } else {
        encodeRequest.luminanceQuality = quality;
        encodeRequest.chrominanceQuality = quality;
    }
    encodeRequest.samplingMode = 0;
    xglJpegEncode(&encodeRequest);
    return encodeRequest.outputSize;
}

typedef struct GifPacketData {
    u64 value;
    u64 address;
} GifPacketData;

#define GIF_PUT(gifCursor, registerValue, registerAddress) \
    (gifCursor)->value = (registerValue); \
    (gifCursor)->address = (registerAddress); \
    (gifCursor)++

typedef struct SaveIconUpload {
    u64 header[8];
    u64 transferSize; /* +0x40: TRXREG value */
    u64 registers[3];
    unsigned int loopCount; /* +0x60: GIFtag NLOOP */
    unsigned int tagFlags;  /* +0x64: high word of the GIFtag: FLG = IMAGE */
    u64 tagRegisters;       /* +0x68: GIFtag REGS (unused by IMAGE) */
} SaveIconUpload;

XglPacket *xglPacketGetCurrent(void);
void sceVif1PkCnt(XglPacket *packet, unsigned int count);
void sceVif1PkAddDataN(XglPacket *packet, const void *data, unsigned int qwc);
void sceVif1PkRef(XglPacket *packet, const void *data, unsigned int qwc, unsigned int a, unsigned int b, unsigned int c);
void nmlPacketGsInit(void);
int xglFontGetDepthIndex(void);
void xglDirectQueueSubmitRef(void);
extern int xglDirectQueueCount;
extern GifPacketData *xglDirectQueueBuffer;
/* The icon upload packet: GS registers, the TRXREG size, then the image GIFtag (loopCount is set before each send). */
SaveIconUpload gSaveIconUpload = {
    { 0, 0x5100000600000000ULL, 0x1000000000000004ULL, 0xE, 0x8380000000000ULL, 0x50, 0, 0x51 },
    0,
    { 0x52, 0, 0x53 },
    0x7000,
    0x08000000,
    0,
};

/* Screen x to GS primitive x: x * 16 plus the 0x7000 origin. */
static inline int gsPrimitiveX(int x) {
    x <<= 4;
    x += 0x7000;
    return x;
}

/* Screen y to GS primitive y: y * 16 plus the 0x7200 origin. */
static inline int gsPrimitiveY(int y) {
    y <<= 4;
    y += 0x7200;
    return y;
}

/* Queues the 128 x 112 save-icon sprite of pictureData at (screenX, screenY): the DMA packet of the picture, then
 * a GIF packet that sets the texture state and the two corners of the sprite. */
void saveScreenDrawIcon(int screenX, int screenY, void *pictureData, unsigned char alpha) {
    XglPacket *packet;
    GifPacketData *gifCursor;
    GifPacketData *gifStart;
    int depth;

    packet = xglPacketGetCurrent();
    gSaveIconUpload.transferSize = GS_SET_TRXREG(0x80, 0x70);
    gSaveIconUpload.loopCount = 0xE00;
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, &gSaveIconUpload, 28);
    sceVif1PkRef(packet, pictureData, 0xE00, 0, 0x51000E00, 0);
    fontQueueColorState(GS_SET_RGBAQ(0, 0, 0, alpha, 0));
    fontQueueSprite((gsPrimitiveX(screenX) - 0x28) & 0xFFF8, (gsPrimitiveY(screenY) - 0x28) & 0xFFF8,
                    (gsPrimitiveX(screenX) + 0x518) & 0xFFF8, (gsPrimitiveY(screenY) + 0x478) & 0xFFF8);
    fontQueueColorState(GS_SET_RGBAQ(0x80, 0x80, 0x80, alpha, 0));
    nmlPacketGsInit();
    gifStart = gifCursor = &xglDirectQueueBuffer[xglDirectQueueCount];
    GIF_PUT(gifCursor, 0, GS_TEXFLUSH);
    GIF_PUT(gifCursor, 0x264023800UL, GS_TEX0_1);
    GIF_PUT(gifCursor, (u64) 0x80 | ((u64) 0x80 << 32), GS_TEXA);
    GIF_PUT(gifCursor, GS_SET_CLAMP(1, 1, 0, 0, 0, 0), GS_CLAMP_1);
    GIF_PUT(gifCursor, 0x60, GS_TEX1_1);
    GIF_PUT(gifCursor, 0x156, GS_PRIM);
    GIF_PUT(gifCursor, GS_SET_UV(0, 0), GS_UV);
    depth = xglFontGetDepthIndex();
    GIF_PUT(gifCursor, GS_SET_XYZ(gsPrimitiveX(screenX), gsPrimitiveY(screenY), (unsigned int) depth), GS_XYZ2);
    GIF_PUT(gifCursor, GS_SET_UV(0x800, 0x700), GS_UV);
    depth = xglFontGetDepthIndex();
    GIF_PUT(gifCursor, GS_SET_XYZ(gsPrimitiveX(screenX) + 0x500, gsPrimitiveY(screenY) + 0x460, (unsigned int) depth),
            GS_XYZ2);
    xglDirectQueueCount += ((unsigned int) gifCursor - (unsigned int) gifStart) >> 4;
    xglDirectQueueSubmitRef();
}

s32 xglJpegDecode();

/* Decodes the thumbnail JPEG stored at +0x58 of the save image saveImage into the slot buffer decodedDestination:
   xglJpegDecode gets the words saveImage + 0x58 (source) and decodedDestination (picture buffer). */
void saveThumbnailDecode(s32 decodedDestination, s32 saveImage) {
    s32 decodeRequest[8];

    memset(&decodeRequest[0], 0, 0x20U);
    decodeRequest[0] = saveImage + 0x58;
    decodeRequest[1] = decodedDestination;
    xglJpegDecode(&decodeRequest[0]);
}

/* Returns 1 when fileIndex is one of the five file indexes that start at fileTable.scrollLimit - cursorRow + 49 (mod 50). */
int saveScreenFileInWindow(s32 fileIndex) {
    s32 windowFile;
    s32 i;

    windowFile = gSaveScreen->fileTable.cursor -
                 gSaveScreen->cursorRow + 49;
    for (i = 0; i < 5; i++) {
        windowFile %= 50;
        if (fileIndex == windowFile) {
            return 1;
        }
        windowFile++;
    }
    return 0;
}

struct McCardRequestView {
    s32 fileIndex;
    void *screen;
    s32 size;
    void (*callback)(void);
};

int xglMcRequest(int port, int command, struct McCardRequest *cardRequest, void *buffer);

/* Starts loading file fileIndex of the card into slot: the slot's previous file loses its pictureState, the file's picture
 * buffer is cleared and an xglMcRequest read (command 4) fills it. */
void saveScreenStartSlotLoad(s32 loadSlot, s32 fileIndex) {
    struct McCardRequestView cardRequest;
    s32 pictureSize;

    if (gSaveScreen->cardReadPending == 0) {
        if (gSaveScreen->slots.fileStatusBytes[loadSlot] == 2) {
            gSaveScreen
                ->fileList.fileEntries[gSaveScreen->slots.fileIndexes[loadSlot]]
                .pictureState = 0;
        }
        pictureSize = sizeof(SaveImage);
        gSaveScreen->slots.fileStatusBytes[loadSlot] = 1;
        gSaveScreen->slots.fileIndexes[loadSlot] = fileIndex;
        gSaveScreen->fileList.fileEntries[fileIndex].thumbnailSlot = loadSlot;
        gSaveScreen->fileList.fileEntries[fileIndex].pictureState = 1;
        memset(&gSaveScreen->picture, 0, pictureSize);
        cardRequest.fileIndex = fileIndex;
        cardRequest.size = pictureSize;
        cardRequest.screen = &gSaveScreen->picture;
        xglMcRequest(gSaveScreen->port, 4, &cardRequest,
                     gSaveScreen->scanBuffer);
        gSaveScreen->loadingSlot = loadSlot;
        gSaveScreen->cardReadPending = 1;
    }
}

void saveThumbnailDecode(s32 decodedDestination, s32 saveImage);

/* Finishes the card read of the loading slot: marks the slot loaded (status 2), then decodes the file's header
 * (saveScreenLoadFileRecord, only for fileState 5) and its thumbnail, unless that header read fails. */
void saveScreenFinishSlotLoad(void) {
    signed char slotIndex;
    s32 fileIndex;

    if (gSaveScreen
            ->fileList.portResult[gSaveScreen->port] == 255) {
        return;
    }
    slotIndex = (signed char) gSaveScreen->loadingSlot;
    fileIndex = gSaveScreen->slots.fileIndexes[slotIndex];
    gSaveScreen->slots.fileStatusBytes[slotIndex] = 2;
    gSaveScreen->fileList.fileEntries[fileIndex].pictureState = 2;
    if (!(gSaveScreen->fileList.fileEntries[fileIndex].fileState == 5 &&
          saveScreenLoadFileRecord(fileIndex, &gSaveScreen->picture) ==
              0)) {
        saveThumbnailDecode(
            (s32) gSaveScreen->thumbnails[slotIndex],
            (s32) &gSaveScreen->picture);
    }
    gSaveScreen->cardReadPending = 0;
}

/* Loads fileIndex into the first slot that is empty or holds a file outside the window (saveScreenFileInWindow). */
void saveScreenLoadFileIntoFreeSlot(s32 fileIndex) {
    s32 i;

    for (i = 0; i < 5; i++) {
        if (gSaveScreen->slots.fileStatusBytes[i] == 0 ||
            (gSaveScreen->slots.fileStatusBytes[i] == 2 &&
             !saveScreenFileInWindow(gSaveScreen->slots.fileIndexes[i]))) {
            saveScreenStartSlotLoad(i, fileIndex);
            return;
        }
    }
}

/* The five files around the cursor whose pictures are loaded, as offsets from the window start. */
signed char gSaveWindowOffsets[5] = { 0, 1, 2, -1, 3 };

/* Once no card read is pending, starts the load of every file of the five-file window that is marked 2 or 5 and
 * not loaded yet. */
void saveScreenStartPendingLoads(void) {
    s32 windowStart;
    s32 i;
    s32 fileIndex;
    s32 fileEntryOffset;
    struct McFileFlags *fileEntryFlags;

    if (gSaveScreen->cardReadPending != 0) {
        saveScreenFinishSlotLoad();
    }
    if (gSaveScreen->cardReadPending != 0) {
        return;
    }
    windowStart =
        gSaveScreen->fileTable.cursor -
        gSaveScreen->cursorRow + 50;
    windowStart %= 50;
    for (i = 0; i < 5; i++) {
        fileIndex = (windowStart + gSaveWindowOffsets[i] + 50) % 50;
        fileEntryOffset = 0x5B650 + fileIndex * 24;
        fileEntryFlags = (struct McFileFlags *) ((unsigned char *) gSaveScreen + fileEntryOffset);
        if ((fileEntryFlags->fileState == 2 || fileEntryFlags->fileState == 5) && fileEntryFlags->pictureState == 0) {
            saveScreenLoadFileIntoFreeSlot(fileIndex);
        }
    }
}

extern s16 gGameBootMode;
void dataModeSaveAnswerSet(s32 index);
void saveScreenFileListUpdate(s32 setup);
void saveScreenFormatCardUpdate(int formatRequested);

/* Clears keyBits in the key flags of row menuRowIndex of menu, when the menu has entries. */
static inline void saveMenuKeyClear(PagedTable *menu, s32 menuRowIndex, unsigned short keyBits) {
    if (menu->capacity != 0) {
        menu->entryKeys[menuRowIndex].flags &= ~keyBits;
    }
}

/* Sets keyBits in the key flags of row menuRowIndex of menu, when the menu has entries. */
static inline void saveMenuKeySet(PagedTable *menu, s32 menuRowIndex, unsigned short keyBits) {
    if (menu->capacity != 0) {
        menu->entryKeys[menuRowIndex].flags |= keyBits;
    }
}

/* Port menu. Key bit 0x100 of each port entry is cleared when its card result is 1 or 2, else set. setup builds
 * the port menu texts; otherwise the port menu runs (pagedTableUpdate) and its selection picks a port. */
void saveScreenPortMenuUpdate(s32 setup) {
    s32 selection;
    s32 port;
    PagedTable *table = &gSaveScreen->portTable;

    for (port = 0; port < 2; port++) {
        if (gSaveScreen->fileList.portResult[port] == 1 ||
            gSaveScreen->fileList.portResult[port] == 2) {
            saveMenuKeyClear(table, port, 0x100);
        } else {
            saveMenuKeySet(table, port, 0x100);
        }
    }
    if (setup != 0) {
        keyGuideClearEntries();
        keyGuideAddEntry(0x10, messageTextGet(0x20));
        keyGuideAddEntry(0x40, messageTextGet(gGameBootMode == 2 ? 0x9E : 0x1F));
        keyGuideAddEntry(0x20, messageTextGet(0x1E));
        keyGuideCommit();
        saveScreenSetMessage(messageTextGet(gSaveScreen->mode + 0x28A));
        gSaveScreen->messagePending = 0;
        saveScreenSetFormattedMessage(messageTextGet(gSaveScreen->mode + 0x258), 0);
        return;
    }
    pagedTableAnimateSlots(table);
    if (pagedTableUpdate(table, &selection)) {
        if (selection >= 3) {
            if (gGameBootMode == 2) {
                dataModeSaveAnswerSet(0);
            }
            saveScreenSetMenuAndDraw(0, 0);
        } else if (selection != 0) {
            seVoiceStartDefault(2);
            gSaveScreen->port = selection - 1;
            switch (gSaveScreen->fileList.portResult[selection - 1]) {
            case 1:
                saveScreenSetMenuAndDraw(saveScreenFileListUpdate,
                                      saveScreenDrawMenu);
                break;
            case 2:
                saveScreenSetMessage(
                    saveScreenFormatText(messageTextGet(0x28E), selection, 0));
                if (gSaveScreen->mode == 1) {
                    saveScreenSetMenuAndDraw(saveScreenFileListUpdate,
                                          saveScreenDrawMenu);
                } else {
                    saveScreenSetDraw(0);
                    saveScreenStartGauge(messageTextGet(0x260), 1, saveScreenFormatCardUpdate, 0);
                    saveScreenSetMessageText(messageTextGet(0x28C));
                }
                break;
            }
        } else {
            if (menuPadConfirmPressed()) {
                saveScreenShowSheet(saveScreenFormatText(
                                  messageTextGet(0x28C),
                                  gSaveScreen->portTable.cursor + 1, 0),
                              1, saveScreenPortMenuUpdate, saveScreenDrawMenu);
            }
        }
    } else {
        if (menuPadStatusGet()->pressed & 0x50) {
            if (gGameBootMode == 2) {
                if (menuPadStatusGet()->pressed & 0x40) {
                    seVoiceStartDefault(2);
                    dataModeSaveAnswerSet(2);
                } else {
                    seVoiceStartDefault(7);
                    dataModeSaveAnswerSet(1);
                }
                gSaveScreen->displayState = 1;
            } else {
                saveScreenSetMenuAndDraw(0, 0);
            }
        }
    }
}

void xglFontPrintTitle(void);
void xglFontPrintShadowEffect(s32 a, s32 b, s32 c);
void xglFontSetColor(s32 red, s32 green, s32 blue);

/* Draws the save menu panel: the title bar, the three rows of the file list (or of the port list) and the three
 * text rows of the portMenu, each row's brightness taken from its flag byte. */
void saveScreenDrawMenu(u8 alpha) {
    s32 i;
    FontRect rect;
    PagedTable *portMenu = &gSaveScreen->portTable;

    xglFontSetAlphaScale(alpha);
    rect.left = 0x79C8;
    rect.top = 0x7CF8;
    rect.right = 0x8668;
    rect.bottom = 0x8268;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled(0x7A48, 0x7D18, messageTextGet(0x25F), 0xD);
    rect.top = 0x7DE8;
    fontQueueColorState(0x73423732);
    for (i = 3; i >= 0; i--) {
        fontQueueLine(0x79E8, rect.top, 0x8648, rect.top);
        rect.top += 0x160;
    }
    if (gSaveScreen->menu == saveScreenFileListUpdate) {
        fontQueueColorState(0x5AF98980);
        highlightBarDraw(0x79E8, (0x7DE8 + gSaveScreen->port * 0x160) & 0xFFF8,
                      0xC60, 0x160);
    } else {
        rect.top = 0x7DE8;
        for (i = 0; i < 3; i++) {
            fontQueueColorState(((u64) (u8) ((u32) pagedTableGetSlotByte(portMenu, i) >> 1) << 24) | 0xE3FF5F);
            highlightBarDraw(0x79E8, rect.top, 0xC60, 0x160);
            rect.top += 0x160;
        }
    }
    rect.top = 0xBF;
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    for (i = 0; i < 3; i++) {
        s32 brightness = pagedTableGetFlagByte(portMenu, i);
        const char *text = pagedTableGetEntryAt(portMenu, i);
        s32 width = xglFontGetFormattedWidth(text);
        u32 color = 0x80626262;

        if (i == portMenu->cursor) {
            color = gSaveScreen->menu == saveScreenFileListUpdate ? 0x807C4440 : 0x80767B5D;
        }
        xglFontSetColor((u8) (((color & 0xFF) * brightness) >> 7),
                        (u8) ((((color >> 8) & 0xFF) * brightness) >> 7),
                        (u8) ((((color >> 16) & 0xFF) * brightness) >> 7));
        xglFontPrintIndexed(0x100 - (width >> 1), rect.top, text);
        rect.top += 0x16;
    }
}

void saveScreenSetRequestFlag(void);
void menuFrameStep(void);
s32 xglMcMain(s32 mode, struct McScreen *screen);

typedef struct PortResultWord {
    s32 value;
} PortResultWord;

/* Card format and check screen. formatRequested starts the format request (command 7); otherwise polls the card
 * (xglMcMain, at most 101 times while it stays busy) and shows the result of the port. */
void saveScreenFormatCardUpdate(int formatRequested) {
    int pollCount;

    if (formatRequested != 0) {
        keyGuideSetStandard(0, 0);
        saveScreenSetMessage(
            saveScreenFormatText(messageTextGet(0x28F), gSaveScreen->port + 1, 0));
        saveScreenSetMessageText(messageTextGet(0x290));
        saveScreenSetRequestFlag();
        xglMcRequest(gSaveScreen->port, 7, 0, gSaveScreen->scanBuffer);
        return;
    }
    pollCount = 0;
    if (gSaveScreen->fileList.portResult[gSaveScreen->port] != 0xFF) {
    poll:
        if (gSaveScreen->fileList.portResult[gSaveScreen->port] == 2) {
            ((PortResultWord *) gSaveScreen->fileList.portResult)->value = xglMcMain(2, gSaveScreen);
            pollCount++;
            menuFrameStep();
            if (pollCount < 101) {
                goto poll;
            }
        }
        gSaveScreen->messagePending = 0;
        if (gSaveScreen->fileList.portResult[gSaveScreen->port] == 1) {
            saveScreenSetMenuAndDraw(saveScreenFileListUpdate, saveScreenDrawMenu);
        } else {
            saveScreenShowSheet(saveScreenFormatText(messageTextGet(0x290), gSaveScreen->port + 1, 0),
                          1, saveScreenPortMenuUpdate, saveScreenDrawMenu);
        }
        ((void (*)()) saveScreenHandleError)();
    }
}

struct McCardRequestAlt {
    s32 fileIndex;
    void *screen;
    s32 size;
    void (*callback)(void);
};

void saveScreenClearRecords(void);

void saveScreenMenuStep(s32 setup);
void saveScreenDrawFileList(u8 alpha);

/* Save-file list screen. setup starts the card directory read (command 2) and builds the file table; otherwise
 * the uiState machine reads the free space, then counts the saved files and grants the file entries. */
void saveScreenFileListUpdate(s32 setup) {
    struct McCardRequestAlt cardRequest;
    s32 i;
    s32 fileIndex;
    s32 grantedCount;
    PagedTable *fileMenu;

    if (setup != 0) {
        gSaveScreen->uiState = 0;
        saveScreenSetMessage(saveScreenFormatText(
            messageTextGet(0x291), gSaveScreen->port + 1, 0));
        saveScreenSetMessageText(messageTextGet(0x28C));
        keyGuideSetStandard(0, 0);
        gSaveScreen->cardBusy = 0;
        mcFileListScrollInit(&gSaveScreen->fileList, 0xC6, 4);
        mcFileListScrollAdd(&gSaveScreen->fileList,
                          gSaveScreen->fileList.scrollLimit);
        fileMenu = &gSaveScreen->fileTable;
        pagedTableSetPageSizes(fileMenu, 3, 0);
        for (i = 0; i < 50; i++) {
            pagedTableAppend(fileMenu, (void *) i, 2);
        }
        fileMenu->flags |= 0x16;
        gSaveScreen->cursorRow = 0;
        gSaveScreen->ringAlpha[0] = -0x80;
        gSaveScreen->ringAlpha[1] = 0;
        gSaveScreen->ringAlpha[2] = 0;
        saveScreenClearRecords();
        xglMcReset();
        cardRequest.fileIndex = -1;
        cardRequest.screen = gSaveScreen;
        xglMcRequest(gSaveScreen->port, 2, &cardRequest,
                     gSaveScreen->scanBuffer);
        return;
    }
    switch (gSaveScreen->uiState) {
    case 0:
        if (gSaveScreen
                ->fileList.portResult[gSaveScreen->port] != 0xFF) {
            gSaveScreen->fileCount = 0;
            for (fileIndex = 0; fileIndex < 50; fileIndex++) {
                if (gSaveScreen->fileUsed[fileIndex] != 0) {
                    gSaveScreen->fileList.fileEntries[fileIndex].fileState = 5;
                    gSaveScreen->fileCount++;
                }
            }
            gSaveScreen->lastFile =
                gSaveScreen->lastSavedFile;
            if (gSaveGameHeader.port != gSaveScreen->port) {
                gSaveGameHeader.fileIndex = -1;
            }
            if (gSaveGameHeader.fileIndex == 0xFF) {
                pagedTableSeek(&gSaveScreen->fileTable, (u16) gSaveScreen->lastFile);
            } else {
                pagedTableSeek(&gSaveScreen->fileTable, gSaveGameHeader.fileIndex);
            }
            gSaveScreen->uiState = 1;
        }
        break;
    case 1:
        xglMcRequest(gSaveScreen->port, 1, 0,
                     &gSaveScreen->fileList.freeSize);
        gSaveScreen->uiState = 10;
        break;
    case 10:
        if (gSaveScreen
                ->fileList.portResult[gSaveScreen->port] != 0xFF) {
            if (gSaveScreen
                    ->fileList.portResult[gSaveScreen->port] == 2) {
                gSaveScreen->fileList.freeSize = 0x2000;
            }
            gSaveScreen->uiState = 11;
        }
        break;
    default:
        gSaveScreen->uiState++;
        break;
    case 16:
        grantedCount = saveScreenGrantFileStates();
        gSaveScreen->cardBusy = 0;
        if (gSaveScreen->fileCount == 0 && grantedCount == 0 &&
            gSaveScreen->mode == 0) {
            saveScreenShowSheet(
                saveScreenFormatText(
                    messageTextGet(0x28D), gSaveScreen->port + 1, 0x5F),
                1, saveScreenPortMenuUpdate, saveScreenDrawMenu);
            return;
        }
        gSaveScreen->fileList.scroll =
            gSaveScreen->fileList.fadeBase =
                gSaveScreen->fileList.scrollTarget =
                    gSaveScreen->fileTable.cursor * 0x670 - 0x3F0;
        saveScreenSetMenuAndDraw(saveScreenMenuStep, saveScreenDrawFileList);
        break;
    }
    mcFileListScrollStep(&gSaveScreen->fileList, 1);
}

void saveScreenLoadState(s32 setup);
void saveScreenSaveState(s32 setup);

typedef struct SaveScreenRef {
    struct McScreen *screen;
} SaveScreenRef;

/* Reads gSaveScreen through a struct view: the plain global read compiles differently. */
static inline struct McScreen *saveScreen(void) {
    return ((SaveScreenRef *) &gSaveScreen)->screen;
}

/* Save screen step. setup != 0 enters the screen. Otherwise the cursor moves over
   the file list with the up and down pad state, the three cursor rings fade, and
   the chosen file starts its message and its load or save screen. */
void saveScreenMenuStep(s32 setup) {
    s32 ringIndex;
    PagedTable *fileTable;

    if (setup != 0) {
        saveScreenSetMessage(messageTextGet(saveScreen()->mode + 0x292));
        saveScreenSetMessageText(messageTextGet(0x28C));
        keyGuideSetStandard(7, 0);
        saveScreenStepFlagB();
        saveScreenSetFormattedMessage(messageTextGet(saveScreen()->mode + 0x25D), saveScreen()->port + 1);
        saveScreen()->fileList.scroll = saveScreen()->fileList.scrollTarget = saveScreen()->fileList.fadeBase;
        return;
    }
    fileTable = &saveScreen()->fileTable;
    pagedTableAnimateSlots(fileTable);
    if ((menuPadStatusGet()->repeated & 0x1000) && !(menuPadStatusGet()->held & 0x4000) &&
        (fileTable->cursor != 0 || (menuPadStatusGet()->pressed & 0x1000))) {
        pagedTableMoveCursor(fileTable, -1);
        if (saveScreen()->cursorRow > 0) {
            saveScreen()->cursorRow--;
        } else {
            saveScreen()->fileList.fadeBase -= 0x670;
        }
        fileTable->firstVisible = (fileTable->cursor - saveScreen()->cursorRow + 50) % 50;
        if (fileTable->cursor == 49) {
            saveScreen()->fileList.scroll += 50 * 0x670;
            saveScreen()->fileList.scrollTarget += 50 * 0x670;
            saveScreen()->fileList.fadeBase += 50 * 0x670;
        }
        seVoiceStartDefault(1);
    }
    if ((menuPadStatusGet()->repeated & 0x4000) && !(menuPadStatusGet()->held & 0x1000) &&
        (fileTable->cursor != 49 || (menuPadStatusGet()->pressed & 0x4000))) {
        pagedTableMoveCursor(fileTable, 1);
        if (saveScreen()->cursorRow < 2) {
            saveScreen()->cursorRow++;
        } else {
            saveScreen()->fileList.fadeBase += 0x670;
        }
        fileTable->firstVisible = (fileTable->cursor - saveScreen()->cursorRow + 50) % 50;
        if (fileTable->cursor == 0) {
            saveScreen()->fileList.scroll -= 50 * 0x670;
            saveScreen()->fileList.scrollTarget -= 50 * 0x670;
            saveScreen()->fileList.fadeBase -= 50 * 0x670;
        }
        seVoiceStartDefault(1);
    }
    for (ringIndex = 0; ringIndex < 3; ringIndex++) {
        if (saveScreen()->cursorRow == ringIndex) {
            if (saveScreen()->ringAlpha[ringIndex] < 0x80) {
                saveScreen()->ringAlpha[ringIndex] += (u8) gVsyncsPerFrame * 16;
            }
        } else if (saveScreen()->ringAlpha[ringIndex] > 0) {
            saveScreen()->ringAlpha[ringIndex] -= (u8) gVsyncsPerFrame * 16;
        }
    }
    saveScreenStartPendingLoads();
    if (menuPadConfirmPressed() && (saveScreen()->mode != 0 || saveScreen()->fileImageReady != 0)) {
        saveScreen()->levelIndex[0] = saveScreen()->fileTable.cursor;
        switch (saveScreen()->fileList.fileEntries[saveScreen()->levelIndex[0]].fileState) {
        case 0:
        case 5:
        default:
            seVoiceStartDefault(3);
            break;
        case 1:
            if (saveScreen()->mode != 0) {
                seVoiceStartDefault(3);
                saveScreenShowSheet(messageTextGet(0x29F), 1, saveScreenMenuStep, saveScreenDrawFileList);
                saveScreenBeginLevelFade();
                break;
            }
        case 2:
            seVoiceStartDefault(2);
            saveScreenSetDraw(0);
            saveScreenBeginLevelFade();
            if (saveScreen()->fileList.fileEntries[saveScreen()->levelIndex[0]].fileState == 1) {
                saveScreenSetMessage(saveScreenFormatText(
                    messageTextGet(0x294), saveScreen()->port + 1, 0));
            } else {
                saveScreenSetMessage(saveScreenFormatText(
                    messageTextGet(saveScreen()->mode + 0x295), saveScreen()->port + 1, 0));
            }
            saveScreenStartGauge(messageTextGet(saveScreen()->mode + 0x26F), saveScreen()->mode == 0,
                          saveScreen()->mode != 0 ? saveScreenLoadState : saveScreenSaveState, 0);
            break;
        case 3:
            seVoiceStartDefault(3);
            if (saveScreen()->mode != 0) {
                saveScreenShowSheet(messageTextGet(0x29F), 1, saveScreenMenuStep, saveScreenDrawFileList);
                saveScreenBeginLevelFade();
            } else {
                saveScreenShowSheet(saveScreenFormatText(messageTextGet(0x28D),
                                                                             saveScreen()->port + 1, 0x5F),
                              1, saveScreenMenuStep, saveScreenDrawFileList);
                saveScreenBeginLevelFade();
            }
            break;
        case 4:
            seVoiceStartDefault(3);
            saveScreenShowSheet(messageTextGet(saveScreen()->mode + 0x29D), 1, saveScreenMenuStep, saveScreenDrawFileList);
            saveScreenBeginLevelFade();
            break;
        }
    } else if (menuPadCancelPressed() && saveScreen()->cardReadPending == 0) {
        seVoiceStartDefault(8);
        saveScreenSetMenuAndDraw(saveScreenPortMenuUpdate, saveScreenDrawMenu);
    } else if ((menuPadStatusGet()->pressed & 0x10) && saveScreen()->cardReadPending == 0) {
        saveScreenSetMenuAndDraw(0, 0);
    }
}

/* Draws one column of the save file list. packedGlyphs holds the glyph index above
   bit 8 and the glyph count in its low byte (the register is reused after the first sprite).
   The glyph kinds are the message ids from firstTextId on. */
void saveScreenDrawGlyphColumn(s32 column, s32 firstTextId, s32 packedGlyphs, s32 colour) {
    s32 drawn;
    s32 cellPosition;
    s32 cellX;
    char *lineText;
    s32 glyphIndex;
    u8 alpha;

    drawn = 0;
    glyphIndex = packedGlyphs >> 8;
    alpha = colour >> 24;
    fontQueueColorState(alpha << 24);
    fontQueueSprite(
        29480, (((column + 1848) << 4) + 8) & 0xfff8, 30824, (((column + 1922) << 4) + 8) & 0xfff8);
    packedGlyphs &= 0xff;
    fontQueueColorState(((u64) alpha << 24) | 0x404040);
    fontQueueSprite(
        29512, (((column + 1850) << 4) + 8) & 0xfff8, 30792, (((column + 1920) << 4) + 8) & 0xfff8);
    fontQueueColorState(colour);
    column = column - packedGlyphs * 8 + 64;
    if (packedGlyphs != 0) {
        cellPosition = column * 16 + 29176;
        do {
            cellX = cellPosition & 0xffff;
            cellPosition += 256;
            lineText = messageTextGet(firstTextId + drawn);
            drawn++;
            xglFontDrawRightAlignedHalfCell(30152, cellX, lineText, glyphIndex);
        } while (drawn < packedGlyphs);
    }
}

void xglFontPrintAlphaCommand();
void xglFontPrintScaleEscape();

/* Fade product alpha * scale shifted down by 7, so a scale of 128 is full strength. */
static inline unsigned long long alphaMul(s32 scale, s32 alpha) {
    return (unsigned long long) (alpha * scale) >> 7;
}

void saveScreenDrawFileRow(s32 fileIndex, s32 row, u8 alpha);

/* Draws one save file row: the frame, the file number and the details of the file
   state (record->fileState). row is the screen row, alpha the fade. */
void saveScreenDrawFileRow(s32 fileIndex, s32 row, u8 alpha) {
    FontRect rect;
    char numberText[16];
    McFileEntry *record =
        &gSaveScreen->fileList.fileEntries[fileIndex];
    unsigned long long shade = (unsigned long long) alphaMul(alpha, 115) << 24;
    u16 rowY = ((row + 0x71F) << 4) + 8;
    u32 playSeconds;

    rect.left = 0x7288;
    rect.top = rowY;
    rect.right = 0x8D78;
    rect.bottom = rowY + 0x670;
    fontQueueColorState(shade | 0x221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = 0x72C8;
    rect.top = rowY + 0x40;
    rect.right = rect.left + 0x1A80;
    rect.bottom = rect.top + 0x120;
    fontQueueRectTwoColors(&rect, ((unsigned long long) alpha << 24) | 0x3A2827, 0x3A2827, 0x101);
    fontQueueColorState(((unsigned long long) alpha << 24) | 0x804443);
    xglFontDrawCharScaled(0x7348, rowY + 0x60, 42, 16);
    xglFontPrintTitle();
    xglFontPrintAlphaCommand(0x44, 0, alpha);
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontPrintScaleEscape(14);
    xglFontPrintIndexed(
        69, row + 3, resCmdFormatText(numberText, messageTextGet(609), fileIndex + 1, 0));
    switch (record->fileState) {
    case 2:
        xglFontSetColor(90, 91, 172);
        xglFontPrintScaleEscape(13);
        xglFontPrintIndexed(151, row + 3, messageTextGet((u16) record->row + 679));
        fontQueueColorState(((unsigned long long) alpha << 24) | 0x545934);
        xglFontDrawStringScaled(0x7ED8, rowY + 0x70, messageTextGet(60), 13);
        xglFontDrawStringScaled(0x8348, rowY + 0x70, messageTextGet(610), 13);
        xglFontDrawStringScaled(0x8348, rowY + 0x1A0, messageTextGet(87), 13);
        fontQueueColorState(((unsigned long long) alpha << 24) | 0xAC5B5A);
        xglFontDrawDigits(0x8158, rowY + 0x40, (u16) record->rowSecond, 16);
        fontQueueColorState(((unsigned long long) alpha << 24) | 0x626262);
        /* Play time in seconds, clamped to 999:59:59 (0x36EE7F). */
        playSeconds = record->playTime > 0x36EE7F ? 0x36EE7F : record->playTime;
        xglFontDrawDigitsMinTwo(0x8CB8, rowY + 0x40, playSeconds % 60, 16);
        playSeconds /= 60;
        xglFontDrawDigitsMinTwo(0x8AB8, rowY + 0x40, playSeconds % 60, 16);
        playSeconds /= 60;
        xglFontDrawDigits(0x88A8, rowY + 0x40, playSeconds, 16);
        xglFontDrawCharScaled(0x88D8, rowY + 0x50, 58, 16);
        xglFontDrawCharScaled(0x8AE8, rowY + 0x50, 58, 16);
        xglFontDrawDigits(0x8BC8, rowY + 0x160, record->unmodeled04, 16);
        xglFontDrawStringScaled(0x8C08, rowY + 0x180, messageTextGet(92), 16);
        fontQueueColorState(shade | 0x423732);
        fontQueueLine(0x7938, rowY + 0x310, 0x8C38, rowY + 0x310);
        fontQueueLine(0x7938, rowY + 0x470, 0x8C38, rowY + 0x470);
        fontQueueLine(0x7938, rowY + 0x5D0, 0x8C38, rowY + 0x5D0);
        xglFontPrintScaleEscape(16);
        xglFontSetColor(128, 128, 128);
        if (record->textIds[0] != 0) {
            xglFontPrintIndexed(150, row + 49,
                                               messageTextGet(record->textIds[0]));
        }
        if (record->textIds[1] != 0) {
            xglFontPrintIndexed(150, row + 71,
                                               messageTextGet(record->textIds[1]));
        }
        if ((u8) record->rowFlag != 0) {
            xglFontPrintScaleEscape(14);
            xglFontPrintIndexed(169, row + 26, messageTextGet(642));
        }
        if (record->pictureState == 2) {
            saveScreenDrawIcon(
                53, row + 27, gSaveScreen->thumbnails[record->thumbnailSlot], alpha);
            xglFontBindAtlas();
        } else {
            saveScreenDrawGlyphColumn(row, 612, 0xC02, ((unsigned long long) alpha << 24) | 0x562E2D);
        }
        break;
    case 1:
        xglFontPrintScaleEscape(16);
        xglFontPrintIndexed(
            149, row + 50, messageTextGet(gSaveScreen->mode + 618));
        saveScreenDrawGlyphColumn(row, 611, 0xC01, ((unsigned long long) alpha << 24) | 0x545934);
        break;
    case 3:
        xglFontPrintScaleEscape(16);
        xglFontPrintIndexed(
            149, row + 50, messageTextGet(gSaveScreen->mode + 620));
        saveScreenDrawGlyphColumn(row, 614, 0xC02, ((unsigned long long) alpha << 24) | 0x562E2D);
        break;
    case 4:
        xglFontPrintScaleEscape(16);
        xglFontPrintIndexed(149, row + 50, messageTextGet(622));
        saveScreenDrawGlyphColumn(row, 616, 0xB02, ((unsigned long long) alpha << 24) | 0x16164A);
        break;
    default:
        saveScreenDrawGlyphColumn(row, 612, 0xC02, ((unsigned long long) alpha << 24) | 0x562E2D);
        break;
    }
}

void fontDrawPanelFrame(u16 *pos, s32 a, s32 b);
void fontDrawRotatedSpriteU143(u16 *pos, s32 index, s32 w, s32 h);

/* Draws the whole save file list (rows at the scroll position), the three cursor
   rings and the two picture frames. alpha is the fade of the screen. */
void saveScreenDrawFileList(u8 alpha) {
    s32 rowY;
    s32 loopIndex;
    s32 scroll;
    s32 fadeBase;
    s32 scrollTarget;
    s32 scrollPosition;
    s32 nextRowY;
    s32 rowFade;
    s32 tableRow;
    u16 queuePos[2];
    PagedTable *fileTable = &gSaveScreen->fileTable;

    xglFontSetAlphaScale(alpha);
    scroll = gSaveScreen->fileList.scroll;
    fadeBase = gSaveScreen->fileList.fadeBase;
    scrollTarget = gSaveScreen->fileList.scrollTarget;
    scrollPosition = scroll + (scroll - scrollTarget + ((fadeBase - scroll) >> 3));
    gSaveScreen->fileList.scroll = scrollPosition;
    rowY = -82400 - scrollPosition;
    gSaveScreen->fileList.scrollTarget = scrollPosition;
    for (loopIndex = -50; loopIndex < 100; loopIndex++) {
        nextRowY = rowY + 1648;
        if ((u32) nextRowY < 8816) {
            if (rowY < 1008) {
                rowFade = 128 - ((1008 - rowY) >> 3);
            } else if (rowY >= 4305) {
                rowFade = 128 - ((rowY - 4304) >> 3);
            } else {
                rowFade = 128;
            }
            tableRow = (loopIndex + 50) % 50;
            xglFontSetColorScale((u8) (((u32) pagedTableGetSlotByte(fileTable, tableRow) >> 1) + 96));
            if (rowFade > 0) {
                if (gSaveScreen->fadeStage == 0 ||
                    tableRow != gSaveScreen->levelIndex[0]) {
                    saveScreenDrawFileRow(tableRow, rowY >> 4, (u8) rowFade);
                }
            }
        }
        rowY = nextRowY;
    }
    xglFontSetColorScale(128);
    xglFontResetState();
    queuePos[0] = 29320;
    queuePos[1] = 30184;
    for (loopIndex = 0; loopIndex < 3; loopIndex++) {
        fontQueueColorState(
            (alphaMul(menuPulseFastGet() / 2 + 64,
                      gSaveScreen->ringAlpha[loopIndex])
             << 24) |
            0x71802F);
        fontDrawPanelFrame(queuePos, 6896, 1648);
        queuePos[1] += 1648;
    }
    xglFontSetColorScale((u8) (menuPulseMidGet() + 64));
    fontQueueColorState(0x80562E2D);
    queuePos[0] = 32632;
    queuePos[1] = 29896;
    fontDrawRotatedSpriteU143(queuePos, 0, 272, 272);
    queuePos[1] = -30392;
    fontDrawRotatedSpriteU143(queuePos, 2, 272, 272);
    xglFontSetColorScale(128);
}

/* Draws the fading level row (levelIndex[0]) at the position that fadeLevel and fadeProgress give, at full alpha. */
void saveScreenDrawLevel(void) {
    s32 scaled;
    s32 level;

    scaled = (gSaveScreen->fadeLevel - 0x3F0) * gSaveScreen->fadeProgress[0];
    level = (scaled >> 7) + 0x3F0;
    saveScreenDrawFileRow(gSaveScreen->levelIndex[0], level >> 4, 0x80);
}

extern char *gFontEscapeBuffer;
extern char gSaveIconEmptyTitleText[];
extern u8 gSaveClearMark[];
extern s32 xglMcSetIconTitle(s32 a, s32 b, s32 c);

typedef struct LoopStatusView {
    u32 flags;
    u8 unmodeled_04[4];
    s16 placeNumber;
} LoopStatusView;

extern LoopStatusView gGameLoopRuntimeStorage;

/* Builds the title text of the save icon shown in the memory card browser (the leader's name, the level as two digits,
   and the clear word when the place is 7600, loop flag 0x08000000 or the image clear mark is set).
   fileBuffer and fileNumber are handed on unchanged to xglMcSetIconTitle. */
s32 saveScreenBuildIconTitle(s32 fileBuffer, s32 fileNumber) {
    char *iconTitleText;
    char *titleText;
    char *tensText;
    char *onesText;
    char *labelText;
    BattleStats *rosterEntry;
    LoopStatusView *status;
    s32 level;

    iconTitleText = gFontEscapeBuffer;
    titleText = gSaveIconEmptyTitleText;
    tensText = titleText;
    rosterEntry = unitGetValueById(battleRosterCursorEntryIdGet(0));
    level = rosterEntry->expLevel;
    onesText = messageTextGet(level % 10 + 631);
    if (level >= 10) {
        tensText = messageTextGet((level / 10) % 10 + 631);
    }
    status = &gGameLoopRuntimeStorage;
    if (status->placeNumber == 7600 || (status->flags & 0x08000000) != 0 || gSaveClearMark[0] != 0) {
        titleText = messageTextGet(641);
    }
    labelText = messageTextGet(630);
    sprintf(iconTitleText, labelText, messageTextGet(battleRosterCursorEntryIdGet(0) + 679), tensText, onesText,
            titleText);
    return xglMcSetIconTitle(fileBuffer, fileNumber, iconTitleText);
}

struct McCardRequestSave {
    s32 fileIndex;
    void *screen;
    s32 size;
    void (*callback)(void);
};

extern u8 *gSaveFileBuffer;

/* Card state machine of the save: setup != 0 enters it. Builds the icon title, sends CREATE and
   then SAVE of the packed image, shows the result and waits for the menu. */
void saveScreenSaveState(s32 setup) {
    struct McCardRequestSave cardRequest;
    McFileList *list;

    if (setup != 0) {
        gSaveScreen->uiState = 0;
        mcFileListScrollInit(&gSaveScreen->fileList, 0xC6, 0x160);
        saveScreenSetMessage(saveScreenFormatText(
            messageTextGet(0x297), gSaveScreen->port + 1, 0));
        gSaveScreen->cardBusy = 3;
        saveScreenSetMessageText(messageTextGet(0x299));
        keyGuideSetStandard(0, 0);
        saveScreenSetRequestFlag();
        return;
    }
    switch (gSaveScreen->uiState) {
    case 0:
        if (gSaveScreen->cardReadPending != 0) {
            saveScreenStartPendingLoads();
            break;
        }
        {
            u8 *file = gSaveFileBuffer;

            cardRequest.fileIndex = gSaveScreen->levelIndex[0];
            cardRequest.screen = file;
            saveScreenBuildIconTitle(file, cardRequest.fileIndex + 1);
            xglMcRequest(gSaveScreen->port, 6, &cardRequest,
                         gSaveScreen->scanBuffer);
            gSaveScreen->uiState = 1;
        }
        break;
    case 1:
        list = &gSaveScreen->fileList;
        list->position = 0x50;
        if (list->portResult[gSaveScreen->port] == 0xFF) {
            break;
        }
        gSaveScreen->uiState = 10;
    case 10:
        if (gSaveScreen->cardReadPending != 0) {
            saveScreenStartPendingLoads();
            break;
        }
        cardRequest.fileIndex = gSaveScreen->levelIndex[0];
        cardRequest.screen = &gSaveImage;
        cardRequest.size = sizeof(gSaveImage);
        xglMcImagePack();
        xglMcRequest(gSaveScreen->port, 5, &cardRequest,
                     gSaveScreen->scanBuffer);
        gSaveScreen->uiState = 11;
        mcFileListScrollAdd(&gSaveScreen->fileList,
                          gSaveScreen->fileList.scrollLimit);
        break;
    case 11:
        if (gSaveScreen
                ->fileList.portResult[gSaveScreen->port] != 0xFF) {
            gSaveScreen->uiState = 12;
        }
        break;
    case 12:
        if (gSaveScreen->fileList.scrollLimit ==
            gSaveScreen->fileList.shownPosition) {
            gSaveScreen
                ->fileList.fileEntries[gSaveScreen->levelIndex[0]]
                .fileState = 2;
            if (gSaveScreen
                    ->fileList.fileEntries[gSaveScreen->levelIndex[0]]
                    .pictureState == 2) {
                saveThumbnailDecode(
                    gSaveScreen
                        ->thumbnails[gSaveScreen
                                         ->fileList
                                         .fileEntries[gSaveScreen->levelIndex[0]]
                                         .thumbnailSlot],
                    &gSaveImage);
            } else {
                saveScreenStartPendingLoads();
            }
            saveScreenLoadFileRecord(gSaveScreen->levelIndex[0], &gSaveImage);
            saveScreenSetMessageText(messageTextGet(0x28C));
            gSaveScreen->cardBusy = 0;
            ((void (*)(void)) saveScreenHandleError)();
            saveScreenSetMessage(messageTextGet(0x29B));
            keyGuideClearEntries();
            keyGuideAddEntry(0x10, messageTextGet(0x20));
            keyGuideAddEntry(0x40, messageTextGet(0x1F));
            keyGuideAddEntry(0x20, 0);
            keyGuideCommit();
            gSaveScreen->uiState = 20;
            gSaveGameHeader.port = gSaveScreen->port;
            gSaveGameHeader.fileIndex = gSaveScreen->levelIndex[0];
            gSaveScreen->fileLoaded = 1;
            seVoiceStartDefault(0x1C);
        }
        break;
    case 20:
        if (gSaveScreen->cardReadPending != 0) {
            saveScreenStartPendingLoads();
            break;
        }
        if (menuPadConfirmPressed() || menuPadCancelPressed()) {
            if (menuPadConfirmPressed()) {
                seVoiceStartDefault(2);
            } else {
                seVoiceStartDefault(8);
            }
            saveScreenSetMenuAndDraw(saveScreenMenuStep, saveScreenDrawFileList);
        } else if (menuPadStatusGet()->pressed & 0x10) {
            saveScreenSetMenuAndDraw(0, 0);
        }
        break;
    }
    mcFileListScrollStep(&gSaveScreen->fileList, 2);
}

struct McCardRequestLoad {
    s32 fileIndex;
    void *screen;
    s32 size;
    void (*callback)(void);
};

/* Card state machine of the load: setup != 0 enters it. One LOAD request (command 4) straight into
   the save image, then the same wait for the menu. */
void saveScreenLoadState(s32 setup) {
    struct McCardRequestLoad cardRequest;

    if (setup != 0) {
        gSaveScreen->uiState = 0;
        mcFileListScrollInit(&gSaveScreen->fileList, 0xC6, 0xA);
        saveScreenSetMessage(saveScreenFormatText(
            messageTextGet(0x298), gSaveScreen->port + 1, 0));
        gSaveScreen->cardBusy = 3;
        mcFileListScrollAdd(&gSaveScreen->fileList,
                          gSaveScreen->fileList.scrollLimit);
        saveScreenSetMessageText(messageTextGet(0x29A));
        keyGuideSetStandard(0, 0);
        saveScreenSetRequestFlag();
        return;
    }
    switch (gSaveScreen->uiState) {
    case 0:
        if (gSaveScreen->cardReadPending != 0) {
            saveScreenStartPendingLoads();
            break;
        }
        cardRequest.fileIndex = gSaveScreen->levelIndex[0];
        cardRequest.screen = &gSaveImage;
        cardRequest.size = sizeof(gSaveImage);
        xglMcRequest(gSaveScreen->port, 4, &cardRequest,
                     gSaveScreen->scanBuffer);
        gSaveScreen->uiState = 1;
        break;
    case 1:
        if (gSaveScreen
                ->fileList.portResult[gSaveScreen->port] != 0xFF) {
            gSaveScreen->uiState = 2;
        }
        break;
    case 2:
        if (gSaveScreen->fileList.scrollLimit ==
            gSaveScreen->fileList.shownPosition) {
            gSaveScreen->cardBusy = 0;
            ((void (*)(void)) saveScreenHandleError)();
            saveScreenSetMessage(messageTextGet(0x29C));
            keyGuideClearEntries();
            keyGuideAddEntry(0x40, messageTextGet(0x9F));
            keyGuideAddEntry(0x20, 0);
            keyGuideCommit();
            gSaveScreen->uiState = 20;
            gSaveScreen->messagePending = 0;
            gSaveGameHeader.port = gSaveScreen->port;
            gSaveGameHeader.fileIndex = gSaveScreen->levelIndex[0];
            monitorSetupRun(0);
            seVoiceStartDefault(0x1C);
        }
        break;
    default:
        if (gSaveScreen->uiState >= 0x3D || menuPadConfirmPressed() ||
            menuPadCancelPressed()) {
            saveScreenSetMenuAndDraw(0, 0);
            gSaveScreen->displayState = 2;
        } else {
            gSaveScreen->uiState++;
        }
        break;
    }
    mcFileListScrollStep(&gSaveScreen->fileList, 1);
}

void xglFontFlush(void);
void fontQueueSpriteReset(void);
void shardFieldUpdate(void *fields);
void gaugeBarDrawAt(void *list, s32 a, s32 b);
void xglFontPrintOutlineEffect(s32 a, s32 b, s32 c, s32 d);

/* The fade alpha: fade * 8 while fade is below 16, otherwise full (0x80). */
static inline s32 saveScreenFadeAlpha(void) {
    if (gSaveScreen->fade < 16) {
        return (u8) (gSaveScreen->fade << 3);
    }
    return 0x80;
}

/* Draws the save screen each frame: the file list and rings, the level and the card
   busy text, the clock, the frame sheet and the status message. */
void saveScreenDraw(void) {
    XglClock clock;
    const char *text;

    xglFontFlush();
    xglFontSetDigitStep(10);
    xglFontSetAlphaScale(0x80);
    fontQueueSpriteReset();
    xglFontSetAlphaScale(saveScreenFadeAlpha());
    shardFieldUpdate(gSaveScreen->fields);
    xglFontBindAtlas();
    if (gSaveScreen->drawFading != 0 &&
        gSaveScreen->fileList.fadingAlpha.level != 0) {
        gSaveScreen
            ->drawFading(gSaveScreen->fileList.fadingAlpha.level);
        xglFontResetState();
    }
    if (gSaveScreen->draw != 0 &&
        gSaveScreen->fileList.drawAlpha.level != 0) {
        gSaveScreen
            ->draw(gSaveScreen->fileList.drawAlpha.level);
        xglFontResetState();
    }
    xglFontSetAlphaScale(0x80);
    if (gSaveScreen->fadeStage != 0) {
        saveScreenDrawLevel();
        xglFontResetState();
    }
    xglFontSetAlphaScale(0x80);
    choicePromptDraw(&gSaveScreen->gauge,
                  gSaveScreen->requestBits[0] & 2,
                  gSaveScreen->mode >= 2 ? 0x10C : 0xAE);
    if (gSaveScreen->cardBusy != 0) {
        gaugeBarDrawAt(&gSaveScreen->fileList, 0x9F, 0x111);
        if (gSaveScreen->cardBusy & 2) {
            text = messageTextGet(gSaveScreen->mode + 0x271);
            xglFontPrintTitle();
            xglFontPrintScaleEscape(12);
            xglFontSetColor(0x34, 0x59, 0x54);
            xglFontPrintOutlineEffect(0, 0, 0, 2);
            xglFontPrintIndexed(0x100 - ((xglFontGetFormattedWidth((const char *) text) * 12) >> 5), 0x100, text);
        }
    }
    xglClockReadBcd(&clock);
    playTimeBoxDraw(0x200, 0x1C0, xglClockDayTime2UInt(&clock) - gSaveGameHeader.startTime);
    xglFontSetAlphaScale(saveScreenFadeAlpha());
    helpLineDrawRow(0x19F);
    xglFontSetAlphaScale(0x80);
    xglFontSetAlphaScale(saveScreenFadeAlpha());
    keyGuideDrawAt(0x18E - helpLineGetOffset());
    if (gSaveScreen->message[0] != 0) {
        helpBarDraw(0, 11, gSaveScreen->message, 0);
    }
    xglFontSetAlphaScale(0x80);
}

struct McScreen * memPoolAlloc();

/* Allocates the save screen state block (0x5BB40 bytes) from the pool, zeroes it and makes it gSaveScreen. Returns 1. */
s32 saveScreenCreate(void) {
    struct McScreen *screen;

    menuDrawListInit();
    pagedTablePoolInit();
    screen = memPoolAlloc(0x5BB40);
    gSaveScreen = screen;
    memset(screen, 0, 0x5BB40U);
    systemMessageTableEnable();
    return 1;
}

extern const char *gSaveImagePath;

const char gSaveIconPathTemplateText[24] = "mnu\\xx\\icon.bin";

/* Completion callback of the save file read: 4 marks the file image ready, -2 and -1 read it again. */
void saveFileReadCallback(s32 fileReadState, s32 unusedA, s32 unusedB) {
    switch (fileReadState) {
    case 4:
        gSaveScreen->fileImageReady = 1;
        break;
    case 0:
    case 1:
    case 2:
    case 3:
        break;
    case -2:
    case -1:
        do {
            xglCdReadFile(gSaveImagePath, gSaveFileBuffer, 1, saveFileReadCallback);
        } while (0);
        break;
    }
}

typedef struct EncodedThumbnail {
    unsigned char bytes[0x1000];
} EncodedThumbnail;

/* The five-word command block filterGlobalFadeAwayStart and Mode1 send. */
typedef struct ScratchpadCommand {
    s32 words[5];
} ScratchpadCommand;

typedef struct GameLoopRuntime {
    s32 flags;
    unsigned char unmodeled_04[0x170];
    unsigned char slotState[4]; /* +0x174 */
} GameLoopRuntime;

extern EncodedThumbnail gSaveThumbnailEncoded;
void memPoolFree(void *block);
s32 xglCdServiceIfPending(void);
void filterGlobalFadeInStart(ScratchpadCommand *command);
void filterGlobalFadeAwayStart(ScratchpadCommand *command);
void slotSetupMode0(s32 a, s32 b, void *c);
unsigned char *stateBlockGet(void);
void pxySetColorScale(void *colorScale);
void pxyEnableFlag8(void);
void messageSystemStep(void);
void XenoActorDisp(void);
void xglPadSetRepeat(s32 a, s32 b, s32 c, s32 d);

/* Builds the save screen menus, the first thumbnail and the file read for the current mode, then waits for the CD read. */
void saveScreenSetup(void) {
    PagedTable *portMenu = &gSaveScreen->portTable;
    unsigned char *thumbnailBuffer;
    s32 thumbnailQuality;

    pagedTableInit(portMenu, 3);
    pagedTableSetPageSizes(portMenu, 3, 0);
    pagedTableAppend(portMenu, (void *) messageTextGet(0x25A), 0x101);
    pagedTableAppend(portMenu, (void *) messageTextGet(0x25B), 0x101);
    pagedTableAppend(portMenu, (void *) messageTextGet(gGameBootMode == 2 ? 0x9E : 0x25C), 1);
    portMenu->flags |= 0x48;
    portMenu->navOptions |= 0x100;
    if (gSaveScreen->mode == 0) {
        pagedTableSeek(portMenu, gSaveGameHeader.port & 1);
    } else {
        pagedTableSeek(portMenu, 0);
    }
    pagedTableInit(&gSaveScreen->fileTable, 50);
    gSaveScreen->fileList.portResult[0] =
        gSaveScreen->fileList.portResult[1] = 0;
    gSaveScreen->fade = 0;
    choicePromptInit(
        &gSaveScreen->gauge, 0, 0, 0);
    keyGuideReset();
    helpLineReset();
    if (gSaveScreen->mode == 0) {
        thumbnailBuffer = (unsigned char *) memPoolAlloc(0xE000);
        memset(thumbnailBuffer, 0, 0xE000);
        thumbnailQuality = 75;
        while (saveThumbnailEncode(thumbnailQuality, thumbnailBuffer) > 0x1000) {
            thumbnailQuality -= 25;
        }
        gSaveThumbnailEncoded = *(EncodedThumbnail *) thumbnailBuffer;
        memPoolFree(thumbnailBuffer);
        gSaveFileBuffer = memPoolAlloc(0x4000);
        gSaveScreen->fileImageReady = 0;
        xglGetLanguageCode(gSaveImagePath + 4);
        xglCdReadFile(gSaveImagePath, gSaveFileBuffer, 1, saveFileReadCallback);
        if (gSaveScreen->unmodeled_5BB2D != 0) {
            while (xglCdServiceIfPending()) {
                menuFrameStep();
            }
        } else {
            ScratchpadCommand command = {{10, 0, 0, 0, 0x80}};

            filterGlobalFadeInStart(&command);
            while (xglCdServiceIfPending()) {
                if (gGameLoopRuntimeStorage.flags & 0x40) {
                    slotSetupMode0(0xA0, 0x22, ((GameLoopRuntime *) &gGameLoopRuntimeStorage)->slotState);
                }
                pxySetColorScale(stateBlockGet() + 0x850);
                pxyEnableFlag8();
                messageSystemStep();
                XenoActorDisp();
                menuFrameStep();
            }
            filterGlobalFadeAwayStart(&command);
        }
    } else {
        gSaveFileBuffer = 0;
    }
    saveScreenSetMenuAndDraw(saveScreenPortMenuUpdate, saveScreenDrawMenu);
    xglPadSetRepeat(0, 0xF000, 10, 3);
}

void xglPadSetDefaults(void);
void Vibration_Stop(void);
void shardFieldRelease(void *block);

/* Tears the save screen down: stops the pad and the vibration, waits for the card, frees the buffers and the screen. */
void saveScreenDestroy(void) {
    xglPadSetDefaults();
    xglMcReset();
    Vibration_Stop();
    while (xglCdServiceIfPending() != 0) {
        menuFrameStep();
    }
    shardFieldRelease(gSaveScreen->fields);
    if (gSaveFileBuffer != 0) {
        memPoolFree(gSaveFileBuffer);
    }
    gSaveFileBuffer = 0;
    memPoolFree(gSaveScreen);
    gSaveScreen = 0;
}

int sceMcSync(s32 mode, s32 *cmd, s32 *result);
int slotTransitionFramesLeft(void);
void memPoolInit(void *block, s32 size);
void memPoolReset(void);
s32 saveScreenSession(s32 mode);

/* One save screen session: syncs the card, optionally runs a frame, then runs the screen with its own pool. */
s32 saveScreenRun(s32 mode) {
    s32 syncCmd;
    s32 syncResult;
    s32 savedVsyncsPerFrame;
    s32 screenResult;

    savedVsyncsPerFrame = gVsyncsPerFrame;
    sceMcSync(0, &syncCmd, &syncResult);
    ((void (*)(void)) xglMcMain)();
    sceMcSync(0, &syncCmd, &syncResult);
    ((void (*)(void)) xglMcMain)();
    sceMcSync(0, &syncCmd, &syncResult);
    if (mode == 0) {
        if (slotTransitionFramesLeft() != 0) {
            return 0;
        }
        if (gGameLoopRuntimeStorage.flags & 0x40) {
            slotSetupMode0(0xA0, 0x22, ((GameLoopRuntime *) &gGameLoopRuntimeStorage)->slotState);
        }
        pxySetColorScale(stateBlockGet() + 0x850);
        pxyEnableFlag8();
        messageSystemStep();
        XenoActorDisp();
        menuFrameStep();
    }
    gVsyncsPerFrame = 1;
    memPoolInit((void *) 0x980000, 0x100000);
    screenResult = saveScreenSession(mode);
    pagedTablePoolShutdown();
    memPoolReset();
    gVsyncsPerFrame = savedVsyncsPerFrame;
    return screenResult;
}

extern u8 gEpisodeTwoBonusFlag;
void shardFieldInit(unsigned char *field);
int saveConfirmMenu(int param);
void saveChoiceBoxDraw(unsigned char alpha);
void saveFileMenuUpdate(s32 setup);
void saveScreenDrawLabel(s32 alpha);

/* Runs the save screen for mode: creates it, builds its menus, runs the loop and frees it again. */
s32 saveScreenSession(s32 mode) {
    PagedTable *fileMenu;
    s32 sessionResult;
    s32 abortRequested;

    gEpisodeTwoBonusFlag = 0;
    if (saveScreenCreate() == 0) {
        return 0;
    }
    if (mode == 4) {
        mode = 0;
        gSaveScreen->unmodeled_5BB2D = 1;
    }
    gSaveScreen->mode = mode;
    saveScreenSetup();
    shardFieldInit(gSaveScreen->fields);
    if (mode == 2) {
        fileMenu = &gSaveScreen->fileTable;
        pagedTableSetPageSizes(fileMenu, 10, 0);
        pagedTableAppend(fileMenu, (void *) 0, 2);
        pagedTableAppend(fileMenu, (void *) 1, 2);
        pagedTableAppend(fileMenu, (void *) 2, 2);
        pagedTableAppend(fileMenu, (void *) 4, 2);
        pagedTableSetTextBox(fileMenu, 0, 192, 22);
        abortRequested = gEpisodeTwoBonusFlag;
        fileMenu->navOptions |= 0x180;
        if (abortRequested != 0) {
            saveScreenSetMenuAndDraw(saveFileMenuUpdate, saveScreenDrawLabel);
        } else {
            saveScreenSetMenuAndDraw(saveConfirmMenu, saveChoiceBoxDraw);
        }
    } else {
        seVoiceStartDefault(11);
    }
    sessionResult = saveScreenLoop();
    saveScreenDestroy();
    return sessionResult;
}

typedef struct CardResultWord {
    s32 result;
} CardResultWord;

/* One frame of the save screen: the card result, the list alphas and the fade, then the menu callback. */
void saveScreenStepFrame(void) {
    ((CardResultWord *) &gSaveScreen->fileList.portResult[0])->result =
        ((int (*)(void)) xglMcMain)();
    stepValueTowardTarget(&gSaveScreen->fileList.fadingAlpha);
    stepValueTowardTarget(&gSaveScreen->fileList.drawAlpha);
    if ((short) gSaveScreen->fade < 255) {
        gSaveScreen->fade =
            gSaveScreen->fade +
            (((s32) ((u32) (u8) gVsyncsPerFrame << 24)) >> 23);
    }
    if (gSaveScreen->messagePending != 0) {
        saveScreenHandleCardResult();
    }
    if ((signed char) gSaveScreen->requestBits[0] & 1) {
        saveScreenGaugeStep();
    } else {
        if (gSaveScreen->menu != 0) {
            gSaveScreen->menu(0);
        }
        choicePromptUpdate(&gSaveScreen->gauge, 0);
    }
    if (gSaveScreen->fadeStage != 0) {
        saveScreenStepFade();
    }
    keyGuideUpdate();
    helpLineUpdate();
}

s32 menuPadSoftReset(void);
void gameAbortRequest(void);
void menuTransitionBegin(s32 command);
void menuTransitionEnd(void);

/* Runs the save screen frames until a menu leaves; returns 1 when a file was loaded or the screen ends in state 2. */
s32 saveScreenLoop(void) {
    ScratchpadCommand cmd;
    s32 result;

    for (;;) {
        saveScreenStepFrame();
        if (gSaveScreen->messagePending == 0) {
            if (menuPadSoftReset() != 0 ||
                (gGameLoopRuntimeStorage.flags & 0x4000000) != 0) {
                gameAbortRequest();
                gSaveScreen->displayState = 3;
            }
        }
        if (gSaveScreen->displayState != 0) {
            if (gSaveScreen->mode == 0 ||
                gSaveScreen->displayState == 2) {
                menuTransitionBegin(5);
            }
        }
        pxyEnableFlag8();
        if (gSaveScreen->displayState != 3) {
            menuDrawListAdd(saveScreenDraw);
        }
        menuFrameStep();
        if (gSaveScreen->displayState != 0) {
            if (gSaveScreen->mode == 0 ||
                gSaveScreen->displayState == 2) {
                menuTransitionEnd();
            }
            break;
        }
    }
    if (gSaveScreen->displayState == 3) {
        memset(&cmd, 0, sizeof(cmd));
        cmd.words[4] = 0x80;
        filterGlobalFadeAwayStart(&cmd);
    }
    result = 0;
    if (gSaveScreen->displayState == 2 ||
        gSaveScreen->fileLoaded == 1) {
        result = 1;
    }
    return result;
}

void savePortMenuUpdate(s32 setup);
void saveDialogAnswer(s32 value);

/* The confirm dialog of the save screen: a nonzero setup opens it, otherwise it waits for the answer. */
int saveConfirmMenu(int setup) {
    if (setup != 0) {
        saveScreenSetMessage(messageTextGet(825));
        saveScreenSetFormattedMessage(0, 0);
        saveScreenStartGauge(messageTextGet(824), 0, savePortMenuUpdate, saveDialogAnswer);
        keyGuideClearEntries();
        if (gSaveScreen->mode == 2) {
            keyGuideAddEntry(64, messageTextGet(158));
        } else {
            keyGuideAddEntry(64, messageTextGet(31));
        }
        keyGuideAddEntry(32, messageTextGet(30));
        /* keyGuideCommit returns nothing; the original tail-calls it from this int function (j, not jal + return). */
        return ((int (*)(void)) keyGuideCommit)();
    } else {
        struct McScreen *screen = gSaveScreen;
        int answer = (signed char) screen->requestBits[0];

        if (answer == 0) {
            if (screen->mode == 3) {
                answer = saveScreenSetMenuAndDraw(0, 0);
            } else {
                answer = saveScreenSetMenuAndDraw(saveFileMenuUpdate, saveScreenDrawLabel);
            }
        }
        return answer;
    }
}

/* Draws the save options box: one row for each message from 820 up to a blank one (at most four), then their text. */
void saveChoiceBoxDraw(unsigned char alpha) {
    FontRect box;
    s32 lineCount;
    s32 i;
    s32 textWidth;
    s32 x;

    lineCount = 0;
    for (i = 0; i < 4; i++) {
        if (*(char *) messageTextGet(820 + i) == ' ') {
            break;
        }
        lineCount++;
    }
    xglFontSetAlphaScale(alpha);
    box.left = 29688;
    box.top = 30856;
    box.right = -29688;
    box.bottom = 31112 + lineCount * 352;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&box, 2, 0, 0);
    box.top = 30968;
    fontQueueColorState(0x73423732);
    if (lineCount + 1 > 0) {
        i = lineCount + 1;
        do {
            fontQueueLine(29720, box.top, 35816,
                                                                       box.top);
            box.top += 352;
        } while (--i != 0);
    }
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    box.top = 112;
    for (i = 0; i < lineCount; i++) {
        textWidth =
            xglFontGetFormattedWidth((const char *) messageTextGet(820 + i));
        x = 256 - (textWidth >> 1);
        xglFontPrintIndexed(
            x, box.top, (const char *) messageTextGet(820 + i));
        box.top += 22;
    }
}

extern s32 gSavedStoryProgress[];

/* Clears the story progress word of the saved state (gSavedStoryProgress[0] is savedState.storyProgress of the
   image) and sets displayState to 2: the answer of the new game configuration. */
void saveScreenConfirmNewGame(void) {
    gSavedStoryProgress[0] = 0;
    gSaveScreen->displayState = 2;
}

/* Clears flags in the key flags of row index of table, when the table has entries. */
static inline void saveMenuKeyClearView(PagedTable *table, s32 index,
                                           unsigned short flags) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags &= ~flags;
    }
}

/* Sets flags in the key flags of row index of table, when the table has entries. */
static inline void saveMenuKeySetView(PagedTable *table, s32 index,
                                         unsigned short flags) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags |= flags;
    }
}

void saveSlotListUpdate(int listLoadRequested);

/* The port and file menu callback: a setup call shows the port message; otherwise it runs the chosen action. */
void savePortMenuUpdate(s32 setup) {
    s32 selection;
    s32 i;
    PagedTable *portMenu = &gSaveScreen->portTable;

    for (i = 0; i < 2; i++) {
        if ((u16) (gSaveScreen->fileList.portResult[i] - 1) < 2) {
            saveMenuKeyClearView(portMenu, i, 0x100);
        } else {
            saveMenuKeySetView(portMenu, i, 0x100);
        }
    }
    if (setup != 0) {
        keyGuideSetStandard(6, 0);
        gSaveScreen->messagePending = 0;
        saveScreenSetMessage(messageTextGet(0x33A));
        saveScreenSetFormattedMessage(messageTextGet(0x33B), 0);
        return;
    }
    pagedTableAnimateSlots(portMenu);
    if (pagedTableUpdate(portMenu, &selection)) {
        if ((u32) selection >= 3) {
            seVoiceStartDefault(8);
            saveScreenSetMenuAndDraw(saveConfirmMenu, saveChoiceBoxDraw);
        } else if (selection != 0) {
            seVoiceStartDefault(2);
            gSaveScreen->port = selection - 1;
            switch (gSaveScreen->fileList.portResult[selection - 1]) {
            case 1:
            case 2:
                saveScreenSetMenuAndDraw(saveSlotListUpdate, saveDialogAnswer);
                break;
            }
        } else {
            if (menuPadConfirmPressed()) {
                saveScreenShowSheet(saveScreenFormatText(
                                  messageTextGet(0x28C),
                                  gSaveScreen->portTable.cursor + 1, 0),
                              1, savePortMenuUpdate, saveDialogAnswer);
            }
        }
    } else {
        if (menuPadStatusGet()->pressed & 0x50) {
            seVoiceStartDefault(8);
            saveScreenSetMenuAndDraw(saveConfirmMenu, saveChoiceBoxDraw);
        }
    }
}

/* Dialog answer callback: forwards the low byte of the answer to saveScreenDrawMenu. */
void saveDialogAnswer(s32 dialogResult) {
    saveScreenDrawMenu(dialogResult & 0xFF);
}

/* Clears flags in the key flags of row index of table, when the table has entries. */
static inline void saveMenuKeyClearAlt(PagedTable *table, s32 index,
                                           unsigned short flags) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags &= ~flags;
    }
}

/* Sets flags in the key flags of row index of table, when the table has entries. */
static inline void saveMenuKeySetAlt(PagedTable *table, s32 index,
                                         unsigned short flags) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags |= flags;
    }
}

void padVibrationSmallStart(s32 value);
void Vibration_Set_Strong(s32 a, s32 b, s32 c);
void soundDriverSetStreamMode(s32 mode);

/* The file list menu callback: a setup call shows its messages; otherwise it handles the buttons on the selected row. */
void saveFileMenuUpdate(s32 setup) {
    s32 selection;

    if (setup != 0) {
        saveScreenSetFormattedMessage(messageTextGet(0x341), 0);
        saveMenuKeyClearAlt(&gSaveScreen->fileTable,
                                gSaveScreen->fileTable.cursor, 0x800);
        keyGuideClearEntries();
        keyGuideAddEntry(0x40, messageTextGet(0x2B));
        keyGuideAddEntry(0x20, messageTextGet(0x1E));
        keyGuideCommit();
        return;
    }
    pagedTableAnimateSlots(&gSaveScreen->fileTable);
    helpLineSetText(messageTextGet(
        (s32) pagedTableGetCurrentEntry(&gSaveScreen->fileTable) + 0x1A4));
    if (pagedTableUpdate(&gSaveScreen->fileTable, &selection)) {
        seVoiceStartDefault(1);
    } else if (menuPadConfirmPressed() &&
               (s32) pagedTableGetCurrentEntry(&gSaveScreen->fileTable) == 4) {
        void *saveFileBuffer = ((struct McScreen * (*) ()) memPoolAlloc)(0x2800);
        seVoiceStartDefault(2);
        menuFrameStep();
        monitorSetupRun(saveFileBuffer);
        memPoolFree(saveFileBuffer);
    } else if (menuPadCancelPressed()) {
        saveMenuKeySetAlt(&gSaveScreen->fileTable,
                              gSaveScreen->fileTable.cursor, 0x800);
        helpLineSetText(messageTextGet(0x340));
        saveScreenStartGauge(messageTextGet(0x33F), 0, saveScreenConfirmNewGame, 0);
        seVoiceStartDefault(6);
    } else if (menuPadStatusGet()->pressed & 0xA000) {
        switch ((s32) pagedTableGetCurrentEntry(&gSaveScreen->fileTable)) {
        case 0:
            gSaveImage.soundMode ^= 1;
            soundDriverSetStreamMode(gSaveImage.soundMode);
            seVoiceStartDefault(1);
            break;
        case 1:
            gSaveImage.subtitlesOn ^= 1;
            seVoiceStartDefault(1);
            break;
        case 8:
            gSaveImage.messageSkip ^= 1;
            seVoiceStartDefault(1);
            break;
        case 2:
            gSaveImage.vibrationOff ^= 1;
            if (gSaveImage.vibrationOff == 0) {
                Vibration_Stop();
                padVibrationSmallStart(10);
                Vibration_Set_Strong(0x80, 0x10, 0x3C);
            }
            seVoiceStartDefault(1);
            break;
        case 5:
            xglMcLanguageCycle(menuPadStatusGet()->pressed & 0x8000 ? -1 : 1);
            seVoiceStartDefault(1);
            break;
        }
    }
}

/* Draws the file table at 0x30, 0x78 with the low byte of alpha as the font alpha. */
void saveScreenDrawLabel(s32 alpha) {
    xglFontSetAlphaScale(alpha & 0xFF);
    optionListDraw(0x30, 0x78, &gSaveScreen->fileTable, 0);
}

void saveBonusNoticeMenu(s32 setup);

/* Menu of the Episode II notice (no write is confirmed here): a setup call shows message 0x342 (the clear data was
   accepted) and sets gEpisodeTwoBonusFlag, the Episode II bonus flag; otherwise it opens the file list. */
void saveBonusNoticeMenu(s32 setup) {
    if (setup != 0) {
        saveScreenSetMessage(messageTextGet(0x342));
        gEpisodeTwoBonusFlag = 1;
        keyGuideClearEntries();
        keyGuideAddEntry(0x40, messageTextGet(0x9F));
        keyGuideAddEntry(0x20, 0);
        keyGuideCommit();
        return;
    }
    if (menuPadConfirmPressed() || menuPadCancelPressed()) {
        seVoiceStartDefault(2);
        gSaveScreen->mode == 3
            ? saveScreenSetMenuAndDraw(0, 0)
            : saveScreenSetMenuAndDraw(saveFileMenuUpdate,
                                    saveScreenDrawLabel);
    }
}

void saveBonusNoticeDraw(unsigned char alpha);

const char gSaveWriteConfirmEscapeText[8] = { 0x15, 0x02, 0x01, 0x16 };

/* Draws the Episode II data notice box: the save options box, then the two lines of messages 829 and 830. */
void saveBonusNoticeDraw(unsigned char alpha) {
    FontRect box;
    s32 i;

    saveChoiceBoxDraw(alpha);
    xglFontSetAlphaScale(alpha);
    box.left = 29688;
    box.top = -32072;
    box.right = -29688;
    box.bottom = -30792;
    fontQueueColorState(0x73272120);
    xglFontDrawBoxBlend(&box, 2, 0, 0);
    fontQueueColorState(0x73554643);
    fontQueueSprite(
        box.left + 64, box.top + 64, box.right + 0xFFC0, box.top + 432);
    box.top = -31592;
    fontQueueColorState(0x73423732);
    for (i = 0; i < 3; i++) {
        fontQueueLine(29720, box.top, 35816, box.top);
        box.top += 352;
    }
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled(29816, 0x8338, (u8 *) messageTextGet(829),
                                                                 16);
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontPrintScaleEscape(15);
    xglFontPrintIndexed(0, 0, gSaveWriteConfirmEscapeText);
    xglFontPrintIndexed(72, 298,
                                                                     (const char *) messageTextGet(830));
}

s32 saveCardRequestCallback(s32 mode, unsigned char *flagPtr);

/* Card request callback: -2 and -3 set the ui state; mode 3 records that Episode II clear data was found when its
   answer byte is nonzero (the field clearDataFound). */
s32 saveCardRequestCallback(s32 mode, unsigned char *clearDataByte) {
    if (mode == -2) {
        gSaveScreen->uiState = 1;
    } else if (mode == -3) {
        gSaveScreen->uiState = 2;
    } else if (mode == 3) {
        if (*clearDataByte != 0) {
            gSaveScreen->clearDataFound = 1;
        }
    }
    return 0;
}

/* Save slot list callback. A load request starts the card directory read (command 8), or goes to state 1 when the
 * port result is 2. Otherwise the uiState machine reports a card error (state 0), waits for the write confirm (state 1)
 * and shows the port sheet (state 2). */
void saveSlotListUpdate(int listLoadRequested)
{
    struct McCardRequest cardRequest;

    if (listLoadRequested != 0) {
        gSaveScreen->uiState = 0;
        saveScreenSetMessage(saveScreenFormatText(messageTextGet(0x291), gSaveScreen->port + 1, 0));
        keyGuideSetStandard(0, 0);
        gSaveScreen->cardBusy = 1;
        mcFileListScrollInit(&gSaveScreen->fileList, 198, 8);
        mcFileListScrollAdd(&gSaveScreen->fileList, gSaveScreen->fileList.scrollLimit);
        gSaveScreen->clearDataFound = 0;
        if (gSaveScreen->fileList.portResult[gSaveScreen->port] == 2) {
            gSaveScreen->uiState = 1;
            return;
        }
        cardRequest.screen = gSaveScreen;
        cardRequest.callback = saveCardRequestCallback;
        xglMcRequest(gSaveScreen->port, 8, &cardRequest, gSaveScreen->scanBuffer);
        return;
    }
    switch (gSaveScreen->uiState) {
    case 0: {
        struct McScreen *screen = gSaveScreen;
        unsigned short cardResult = screen->fileList.portResult[screen->port];

        if ((unsigned short) (cardResult - 1) >= 2 && cardResult != 0xFF) {
            screen->messagePending = 0;
            gSaveScreen->cardBusy = 0;
            gSaveScreen->fadeStage = 0;
            saveScreenHandleError(screen, cardResult);
            gSaveScreen->cardReadPending = 0;
            xglMcReset();
            saveScreenShowSheet(saveScreenFormatText(messageTextGet(0x28C), gSaveScreen->port + 1, 0), 1,
                          savePortMenuUpdate, saveDialogAnswer);
        }
        break;
    }
    case 1:
        if (gSaveScreen->fileList.scrollLimit == gSaveScreen->fileList.shownPosition) {
            gSaveScreen->cardBusy = 0;
            if (gSaveScreen->clearDataFound != 0) {
                seVoiceStartDefault(9);
                saveScreenSetMenuAndDraw(saveBonusNoticeMenu, saveBonusNoticeDraw);
            } else {
                saveScreenShowSheet(messageTextGet(0x33C), 1, savePortMenuUpdate, saveDialogAnswer);
            }
        }
        break;
    case 2:
        gSaveScreen->cardBusy = 0;
        saveScreenShowSheet(saveScreenFormatText(messageTextGet(0x28C), gSaveScreen->port + 1, 0), 1,
                      savePortMenuUpdate, saveDialogAnswer);
        break;
    }
    mcFileListScrollStep(&gSaveScreen->fileList, 1);
}

struct McScreen *gSaveScreen = 0;
u8 *gSaveFileBuffer = 0;
char gSaveIconEmptyTitleText[4] = { 0 };
const char *gSaveImagePath = gSaveIconPathTemplateText;
