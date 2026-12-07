#include "common.h"
#include "main/sound_driver.h"
#include "main/xgl_font.h"

#include "main/xgl_2.h"
#include "main/xgl_pad.h"
#include "gs.h"
#include "main/xgl_render.h"
#include "main/optionsSceneReturn.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))
typedef unsigned char u8;

typedef struct {
    u8 tagBytes[40];
} TagTableBytes;

const TagTableBytes gPoolTagMasks = {
    {
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0xf0, 0xff, 0xff, 0xff,
        0xf0, 0xff, 0xff, 0xff, 0xf0, 0xff, 0xff, 0xff,
        0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00
    }
};

const TagTableBytes gPoolExpectedTags = {
    {
        0x00, 0x00, 0x01, 0xcf, 0x01, 0x00, 0x01, 0xcf,
        0x00, 0x01, 0x01, 0xcf, 0x01, 0x01, 0x01, 0xcf,
        0x02, 0x01, 0x01, 0xcf, 0x00, 0x02, 0x01, 0xcf,
        0x10, 0x02, 0x01, 0xcf, 0x20, 0x02, 0x01, 0xcf,
        0x00, 0x03, 0x01, 0xcf, 0xff, 0xff, 0xff, 0xff
    }
};

/* JP: メモリがたりないくさい
 * EN: Looks like we're short on memory. */
const char gLowMemoryMessageJp[24] = "\xa5" "\xe1" "\xa5" "\xe2" "\xa5" "\xea" "\xa4" "\xac" "\xa4" "\xbf" "\xa4" "\xea" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xaf" "\xa4" "\xb5" "\xa4" "\xa4" "";

extern u32 gEventHeapSize;
void assertFailed(const char *message, const char *file, int line);

typedef int s32;

s32 poolReleaseMatching(s32 fieldNumber, s32 expected, s32 mask);
void poolBlockWalkReport();
u32 poolBlockLargestFree(void);
s32 poolBlockAlloc(u32);

/* Frees pool tags, last table entry first, until poolBlockLargestFree reports at least
 * `limit` free; then returns poolBlockAlloc of that free amount (0 when limit is 0). */
s32 xenoActorEventAllocStreamPool(u32 limit) {
    s32 tagMasks[10];
    s32 expectedTags[10];
    s32 *expected;
    s32 *walk;
    s32 tagSlot;
    s32 tagCount;
    s32 fitResult;
    s32 endTag;
    s32 tagOffset;

    /* kept: the expected pointer is a separate variable; the array name decides the register order. */
    expected = expectedTags;
    *(TagTableBytes *) tagMasks = gPoolTagMasks;
    *(TagTableBytes *) expected = gPoolExpectedTags;
    fitResult = 0;
    if (limit != 0) {
        gEventHeapSize = limit;
        tagCount = 0;
        if (expected[0] != -1) {
            endTag = -1;
            walk = expected;
            do {
                walk++;
                tagCount++;
            } while (*walk != endTag);
        }
        if (poolBlockLargestFree() >= gEventHeapSize) {
        emitResult:
            fitResult = poolBlockAlloc(poolBlockLargestFree());
        } else {
            tagSlot = tagCount;
            for (;;) {
                tagSlot--;
                tagOffset = tagSlot * 4;
                poolReleaseMatching(1, *(s32 *) ((u8 *) expected + tagOffset),
                                    *(s32 *) ((u8 *) tagMasks + tagOffset));
                poolBlockWalkReport();
                if (poolBlockLargestFree() >= gEventHeapSize) {
                    goto emitResult;
                }
                if (tagSlot == 0) {
                    break;
                }
            }
        }
        if (fitResult == 0) {
            if (&gLowMemoryMessageJp != 0) {
                /* JP: メモリがたりないくさい
                 * EN: Looks like we're short on memory. */
                assertFailed(
                    "nTop!=0 || !\"\245\341\245\342\245\352\244\254\244\277\244\352\244\312\244\244\244\257\244\265\244\244\"",
                    "EventViewer.euc.c", 0x51);
            }
        }
    }
    return fitResult;
}

extern s32 gEventBlock;
s32 xevAddModeBits(s32);
s32 xevGetMode();
s32 xglCdGetSectorAlignedFileSize();
s32 xevModeIsGame();
s32 xevResourceStreamLoad();
s32 eventViewerSilenceSound();

/* Silences the sound; when mode bit 0x1 (the game's own event files) is set and mode bit 0x8 is clear, loads the event
 * resource stream if the file has a size, then adds mode bit 0x8. */
void eventViewerCdPoll(void) {
    eventViewerSilenceSound();
    if ((xevModeIsGame() != 0) && !(xevGetMode() & 8)) {
        if (xglCdGetSectorAlignedFileSize() > 0) {
            gEventBlock = xevResourceStreamLoad();
        }
        xevAddModeBits(8);
    }
}

s32 xenoActorEventGetBufferA(void);
s32 xenoActorEventGetBufferC(void);
s32 captionLoadFile(s32, u8 *, s32);
void XenoActorReleaseAll(void);
s32 XenoActorPoolInitDefault();
void XenoActorInitHeap(s32, s32);
void xglStudioReset(void);
void setCurrentStudio(s32);
void xglStudioMainCameraInit(void);
void xglCameraSetPadPort(XglCamera *camera, s32 port);
void xglCdSetReadBuffers(u32, u32, u32, u32);
s32 xevModeLooseFiles(void);
s32 xglCdGetCachedFileSize(void);
s32 xglCdServiceIfPending();
void xenoActorEventPrefetchBlock(void);
void xenoActorEventReadDispatch(s32);
void xenoActorEventReadNextChunk(void);
void xenoActorPlayAdxSound(s32);
void eventViewerCdPoll(void);

/* Size of the event area at gEventBlock. */
#define EVENT_AREA_BYTES 0x80000

/* Event-player boot: resets actors and the studio, sets camera 2 on pad port 1, then loads the event file into the event
 * block (sized by xenoActorEventAllocStreamPool when the files are loose, or after the CD poll otherwise) and starts the
 * actor heap after it, reads the first chunk and starts the event ADX track. */
void eventViewerBoot(void) {
    XglCamera *camera;
    s32 eventAreaBase;
    s32 heapBase;
    s32 heapUsed;

    camera = xglStudioGetCamera2(0);
    XenoActorReleaseAll();
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera->cameraState = 1;
    xglCameraSetPadPort(camera, 1);
    xglCdSetReadBuffers(0x980000, 0x9C0000, 0xA00000, 0xA40000);
    if (xevModeLooseFiles() != 0 || xevModeIsGame() == 0) {
        xenoActorEventPrefetchBlock();
        eventAreaBase = xenoActorEventAllocStreamPool(gEventHeapSize - 0xFF);
        gEventBlock = eventAreaBase;
        if (eventAreaBase == 0) {
            assertFailed("g_pEvAddrTop!=0", "EventViewer.euc.c", 0xA8);
        }
        heapBase = captionLoadFile(gEventBlock, "evt/", xenoActorEventGetBufferC());
        heapUsed = heapBase - gEventBlock;
        XenoActorInitHeap(heapBase, EVENT_AREA_BYTES - heapUsed);
        xenoActorEventReadDispatch(gEventBlock + EVENT_AREA_BYTES);
    } else if (xevModeIsGame() != 0) {
        eventViewerCdPoll();
        do {
        } while (xglCdServiceIfPending() != 0);
        xenoActorEventPrefetchBlock();
        if (xglCdGetCachedFileSize() > 0) {
            heapBase = captionLoadFile(gEventBlock, "evt/", xenoActorEventGetBufferC());
            heapUsed = heapBase - gEventBlock;
            XenoActorInitHeap(heapBase, EVENT_AREA_BYTES - heapUsed);
            xenoActorEventReadDispatch(gEventBlock + EVENT_AREA_BYTES);
            poolBlockWalkReport();
        }
    }
    xenoActorEventReadNextChunk();
    xenoActorPlayAdxSound(xenoActorEventGetBufferA());
    do {
    } while (xglCdServiceIfPending() != 0);
}

s32 xglFontPrintDirect();
s32 xglFontPrint();

/* Loading caption: draws `caption` at (10, 30), then NOW LOADING... at (300, 350), each with its font style string. */
void eventViewerDrawCaption(u8 *caption) {
    xglFontPrint(0xA, 0x1E, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col60c000;");
    xglFontPrintDirect(caption);
    xglFontPrint(0x12C, 0x15E, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col304070;");
    xglFontPrintDirect("NOW LOADING...");
}

static char **gEventViewerLineTable;
s32 xglCdGetFileSize(const char *);
void *memset(void *, s32, unsigned int);

/* Reads the text file `path` into buffer and splits it into 128-byte lines (CR LF or LF)
 * in the table at 0x1F97000; returns the line count, or -1 when the read fails. */
s32 eventViewerLoadLineFile(char *fileBuffer, const char *path) {
    s32 fileSize;
    s32 i;
    s32 lineCount;
    s32 column;
    char **lineTable;
    char *lineBuffer;

    fileSize = xglCdGetFileSize(path);
    memset(fileBuffer, 0, fileSize);
    if (xglCdReadFile(path, fileBuffer, 0, 0) <= 0) {
        return -1;
    }
    memset((void *) 0x1F97000, 0, 0x19000);
    lineTable = (char **) 0x1F97000;
    gEventViewerLineTable = lineTable;
    lineBuffer = (char *) 0x1F97400;
    for (i = 0; i < 256; i++) {
        lineTable[i] = lineBuffer;
        lineBuffer += 128;
    }
    lineCount = 0;
    column = 0;
    for (i = 0; i < fileSize; i++) {
        if (fileBuffer[i] == '\r' && fileBuffer[i + 1] == '\n') {
            lineTable[lineCount][column] = 0;
            lineCount++;
            column = 0;
            lineTable = gEventViewerLineTable;
        } else if (fileBuffer[i] != '\n') {
            lineTable[lineCount][column] = fileBuffer[i];
            column++;
            lineTable = gEventViewerLineTable;
        }
    }
    lineTable[lineCount][column] = 0;
    return lineCount;
}

extern PadRecord PadData[2];
extern u8 gSubtitlesOption[];
extern s32 gEventHeapTopAddress;
extern char *gEventViewerTextBuffer;
void xglSleep();
void xglRenderClearFrame();
void xglCameraSetWindow(s32, s32, s32, s32, s32);
s32 xglStudioSelectGetActiveCamera(s32);
void studioCameraAt();
void pxyEnableFlag8();
void xglRenderIoBegin();
s32 sprintf(char *dst, const char *fmt, ...);
u32 soundWorkBufferSize();
void poolInit(s32, s32);
void soundWorkSource();
void xevSetMode();
void eventViewerResetStart(s32 eventName);
void eventViewerRunEvent(void *arg);

/* Event file menu: draws the lines of evt.flist (15 per page) with the selected one
 * highlighted, moves the selection with the pad, and on pressed & 0xA0 loads the chosen
 * event and calls eventViewerRunEvent with its name; returns to the actor reset at the end. */
void eventViewerFileMenu(void) {
    XglCamera *camera;
    char *listText;
    s32 pathBuffer[0x40];
    s32 lineCount;
    s32 selectedLine;
    s32 pageIndex;
    s32 pageStart;
    s32 pageEnd;
    s32 lastLine;
    s32 line;
    u32 reservedSize;

    selectedLine = 0;
    camera = xglStudioGetCamera2(0);
    listText = gEventViewerTextBuffer;
    xglSleep();
    xglSleep();
    lineCount = eventViewerLoadLineFile(listText, "evt\\.flist");
    if (lineCount >= 0) {
        gSubtitlesOption[0] = 1;
        if ((PadData[0].heldAndPressed & 0x08000100) != 0x08000100) {
            lastLine = lineCount - 1;
            do {
                studioCameraAt(&camera, 0);
                pxyEnableFlag8();
                xglRenderIoBegin();
                pageIndex = selectedLine / 15;
                pageStart = pageIndex * 15;
                pageEnd = (pageIndex + 1) * 15;
                if (PadData[0].directionRepeated & 0x1000) {
                    selectedLine--;
                    if (selectedLine < pageStart) {
                        selectedLine = pageStart + 14;
                    }
                    if (selectedLine >= lineCount) {
                        selectedLine = lastLine;
                    }
                }
                if (PadData[0].directionRepeated & 0x4000) {
                    selectedLine++;
                    if (selectedLine >= pageEnd) {
                        selectedLine = pageStart;
                    }
                    if (selectedLine >= lineCount) {
                        selectedLine = pageStart;
                    }
                }
                if (PadData[0].directionRepeated & 0x8000) {
                    selectedLine -= selectedLine % 15;
                    selectedLine -= 15;
                    if (selectedLine < 0) {
                        selectedLine = lastLine;
                    }
                }
                if (PadData[0].directionRepeated & 0x2000) {
                    selectedLine -= selectedLine % 15;
                    selectedLine += 15;
                    if (selectedLine >= lineCount) {
                        selectedLine = 0;
                    }
                }
                line = pageStart;
                sprintf(&SEF_SCRATCHPAD(void, 0x0), "%2d / %2d", pageIndex + 1, lastLine / 15 + 1, pageStart);
                xglFontPrint(0xA, 5, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
                /* kept: the cast matches the unprototyped xglFontPrintDirect call of the original. */
        ((void (*)()) xglFontPrintDirect)(&SEF_SCRATCHPAD(char, 0x0));
                for (; line < pageEnd && line < lineCount; line++) {
                    if (line == selectedLine) {
                        xglFontPrint(0xA, (selectedLine - pageStart) * 20 + 0x1E, 0xFFFFFF,
                                     "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col60c000;");
                    } else {
                        xglFontPrint(0xA, (line - pageStart) * 0x14 + 0x1E, 0xFFFFFF,
                                     "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
                    }
                    xglFontPrintDirect(gEventViewerLineTable[line]);
                }
                if (PadData[0].pressed & 0xA0) {
                    sprintf(pathBuffer, "evt\\%s", gEventViewerLineTable[selectedLine]);
                    {
                        gEventViewerTextBuffer = (char *) 0xE00000;
                        gEventHeapTopAddress = 0x01FB0000;
                        gEventHeapSize = 0x011B0000;
                        poolInit(0xE00000, 0x011B0000);
                    }
                    reservedSize = soundWorkBufferSize(8);
                    soundWorkSource(1, poolBlockAlloc(reservedSize), reservedSize);
                    gEventHeapSize = gEventHeapSize - reservedSize;
                    if (PadData[0].pressed & 0x80) {
                        xevSetMode(0x32);
                    } else if (PadData[0].held & 1) {
                        xevSetMode(0x13);
                    } else {
                        xevSetMode(0x12);
                    }
                    eventViewerDrawCaption(gEventViewerLineTable[selectedLine]);
                    xglSleep();
                    eventViewerDrawCaption(gEventViewerLineTable[selectedLine]);
                    xglSleep();
                    eventViewerDrawCaption(gEventViewerLineTable[selectedLine]);
                    xglSleep();
                    eventViewerResetStart((s32) gEventViewerLineTable[selectedLine]);
                    eventViewerCdPoll();
                    eventViewerRunEvent(gEventViewerLineTable[selectedLine]);
                }
                camera->cameraState = 1;
                xglRenderClearFrame();
                xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 0x1C, 0x200, 0x15C);
                xglSleep();
            } while ((PadData[0].heldAndPressed & 0x08000100) != 0x08000100);
        }
        XenoActorReleaseAll();
        xglRenderClearFrame();
        xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 0, 0x200, 0x1C0);
    }
}

typedef long long s64;

extern s32 gEventViewerDisplayMode;
s64 xenoActorEventGetCurrentRangeLength(void);
s32 xevFrameStatusLowBitSet(void);
s32 xevCurrentCut(void);
s32 xenoActorEventGetCurrentDataBase(void);
s32 xenoActorEventGetMemorySizeA(void);
s32 xenoActorEventGetMemorySizeB(void);
s32 xenoActorEventGetMemorySizeC(void);
s32 xenoActorEventGetGameModeMemorySize(void);
s32 xenoActorEventCountInactive(void);
s32 xenoActorEventCountActive(void);
s32 xenoActorEventGetEffectCapacity(void);
s32 xenoActorEventGetCurrentField38(void);
s32 xenoActorEventGetCurrentField18(void);
s32 xenoActorEventGetCurrentField30(void);
s32 xevGetDisplayCounter(void);
s32 debugDrawStringShadow(const char *text, s32 x, s32 y, f32 weight, s32 kind, s32 count, s32 mode);

#define EV_SCRATCH (&SEF_SCRATCHPAD(char, 0x0))

/* Two-digit BCD of frameNumber / 1800 (frames at 30 per second, so whole minutes): the first field of the debug TIME line. */
static __inline__ s32 evBcdMinutes(s32 frameNumber) {
    s32 minuteField = frameNumber / 1800;
    return ((minuteField / 10) << 4) + (minuteField % 10);
}

/* Two-digit BCD of (frameNumber / 30) % modulus: the seconds field of the TIME line (the caller passes 60). */
static __inline__ s32 evBcdSeconds(s32 frameNumber, s32 modulus) {
    s32 secondField = (frameNumber / 30) % modulus;
    return ((secondField / 10) << 4) + (secondField % 10);
}

/* Two-digit BCD of frameNumber % 30: the frame field of the TIME line. */
static __inline__ s32 evBcdFrames(s32 frameNumber) {
    s32 remainder = frameNumber % 30;
    return ((remainder / 10) << 4) + (remainder % 10);
}

/* Reinterprets the 64-bit pattern `bits` as a double (through a union, no conversion). */
static __inline__ double dbits_to_f64(s64 bits) {
    union {
        double asDouble;
        s64 asBits;
    } u;
    u.asBits = bits;
    return u.asDouble;
}

/* Reinterprets the double `doubleValue` as its 64-bit pattern (through a union, no conversion). */
static __inline__ s64 f64_to_dbits(double doubleValue) {
    union {
        double asDouble;
        s64 asBits;
    } u;
    u.asDouble = doubleValue;
    return u.asBits;
}

s32 xevGetGlobalFrame(void);

/* Event-viewer debug HUD: prints the frame, CUT, TIME, DISP and the MB figures of the
 * CD stream (memStat*) or of the heap (mapCount, objCount, effCount), each in a fixed screen
 * position; the warning line colours by the memory left under memLimitMB. */
void eventViewerDebugHud(void) {
    s32 allCapacity;
    s32 frameNumber;
    s64 rangeLength;
    s32 readyBitSet;
    s32 driveBitSet;
    s32 cutCount;
    s32 streamDataBase;
    s32 eventBufferC;
    s32 mapCapacity;
    s32 objCapacity;
    s32 effCapacity;
    s32 mapUsed;
    s32 effUsed;
    s64 memBits;
    f32 memUsedMB;
    f32 textScale;
    f32 memStat248;
    f32 memStat244;
    f32 memStat240;
    f32 memStat23C;
    f32 memLimitMB;
    f32 roundHalf;
    const char *memFormat;

    frameNumber = xevGetGlobalFrame();
    rangeLength = xenoActorEventGetCurrentRangeLength();
    readyBitSet = xevFrameStatusLowBitSet();
    driveBitSet = xevModeIsGame();
    cutCount = xevCurrentCut();
    streamDataBase = (s32) (f32) xenoActorEventGetCurrentDataBase();
    roundHalf = 0.5f;
    memStat23C = (f32) xenoActorEventGetMemorySizeA() * 9.5367431640625e-07f;
    memLimitMB = 17.6875f;
    memStat240 = (f32) xenoActorEventGetMemorySizeB() * 9.5367431640625e-07f;
    memStat244 = (f32) xenoActorEventGetMemorySizeC() * 9.5367431640625e-07f;
    memStat248 = (f32) xenoActorEventGetGameModeMemorySize() * 9.5367431640625e-07f;
    eventBufferC = xenoActorEventGetBufferC();
    sprintf(EV_SCRATCH, "%s", eventBufferC);
    debugDrawStringShadow(EV_SCRATCH, 10, 2, 1.7f, 0xFFF06060, 0xFFFFFF, 1);
    if (cutCount < 0) {
        cutCount = 0;
    }
    if (cutCount >= 0) {
        sprintf(EV_SCRATCH, "CUT %d", cutCount);
        debugDrawStringShadow(EV_SCRATCH, 10, 20, 1.2f, 0xFFF06060, 0xFFFFFF, 1);
    }
    memUsedMB = 1.2f;
    sprintf(EV_SCRATCH, "FRAME %4d / %4d", frameNumber, rangeLength);
    debugDrawStringShadow(EV_SCRATCH, 100, 2, memUsedMB, -1, 0xFFFFFF, 1);
    sprintf(EV_SCRATCH, "TIME %2x/%2x/%2x", evBcdMinutes(frameNumber), evBcdSeconds(frameNumber, 60), evBcdFrames(frameNumber));
    debugDrawStringShadow(EV_SCRATCH, 250, 15, memUsedMB, -1, 0xFFFFFF, 1);
    sprintf(EV_SCRATCH, "DISP   %3d / 30", 30 - xevGetDisplayCounter());
    debugDrawStringShadow(EV_SCRATCH, 100, 15, memUsedMB, -1, 0xFFFFFF, 1);
    if (gEventViewerDisplayMode == 2) {
        if (readyBitSet != 0) {
            sprintf(EV_SCRATCH, "LIGHT EVENT");
        } else {
            sprintf(EV_SCRATCH, "LIGHT CF");
        }
        debugDrawStringShadow(EV_SCRATCH, 330, 380, 1.2f, -1, 0xFFFFFF, 1);
        if (driveBitSet != 0) {
            sprintf(EV_SCRATCH, "READ VCD");
        } else {
            sprintf(EV_SCRATCH, "READ EV_EP3");
        }
        textScale = 1.2f;
        debugDrawStringShadow(EV_SCRATCH, 330, 395, textScale, -1, 0xFFFFFF, 1);
        sprintf(EV_SCRATCH, "STREAM %6d Byte", streamDataBase);
        debugDrawStringShadow(EV_SCRATCH, 330, 410, textScale, -1, 0xFFFFFF, 1);
        if (xevModeIsGame() != 0) {
            memUsedMB = memStat248 + roundHalf;
            if (memLimitMB < memStat248 + 2.0f) {
                {
                    const char *allFormat = "ALL %2.2f / %2.2fMB";
                    sprintf(EV_SCRATCH, allFormat, memUsedMB, 17.6875);
                }
                debugDrawStringShadow(EV_SCRATCH, 150, 380, textScale, 0xFF0000FF, 0xFFFFFF, 1);
            } else if (memLimitMB < memStat248 + 5.0f) {
                {
                    const char *allFormat = "ALL %2.2f / %2.2fMB";
                    sprintf(EV_SCRATCH, allFormat, memUsedMB, 17.6875);
                }
                debugDrawStringShadow(EV_SCRATCH, 150, 380, textScale, 0xFF00FFFF, 0xFFFFFF, 1);
            } else {
                {
                    const char *allFormat = "ALL %2.2f / %2.2fMB";
                    sprintf(EV_SCRATCH, allFormat, memUsedMB, 17.6875);
                }
                debugDrawStringShadow(EV_SCRATCH, 150, 380, textScale, -1, 0xFFFFFF, 1);
            }
            {
                const char *matFormat;
                matFormat = "MAT %2.2f / %2.2fMB";
                memBits = f64_to_dbits(memUsedMB);
                memUsedMB = 1.2f;
                sprintf(EV_SCRATCH, matFormat, 0.5, dbits_to_f64(memBits));
            }
            {
                const char *xepFormat = "XEP %2.2f / %2.2fMB";
                debugDrawStringShadow(EV_SCRATCH, 150, 395, memUsedMB, -1, 0xFFFFFF, 1);
                sprintf(EV_SCRATCH, xepFormat, memStat248, dbits_to_f64(memBits));
            }
            debugDrawStringShadow(EV_SCRATCH, 150, 410, memUsedMB, -1, 0xFFFFFF, 1);
        } else {
            s32 objUsed;
            mapCapacity = xenoActorEventCountInactive();
            objCapacity = xenoActorEventCountActive();
            effCapacity = xenoActorEventGetEffectCapacity();
            allCapacity = mapCapacity + objCapacity + effCapacity;
            mapUsed = xenoActorEventGetCurrentField38();
            objUsed = xenoActorEventGetCurrentField18();
            effUsed = xenoActorEventGetCurrentField30();
            memUsedMB = memStat23C + memStat240 + memStat244 + roundHalf;
            sprintf(EV_SCRATCH, "ALL %3d / %3d", objUsed + mapUsed + effUsed, allCapacity);
            debugDrawStringShadow(EV_SCRATCH, 20, 380, textScale, -1, 0xFFFFFF, 1);
            sprintf(EV_SCRATCH, "OBJ %3d / %3d", objUsed, objCapacity);
            debugDrawStringShadow(EV_SCRATCH, 20, 395, textScale, -1, 0xFFFFFF, 1);
            sprintf(EV_SCRATCH, "MAP %3d / %3d", mapUsed, mapCapacity);
            debugDrawStringShadow(EV_SCRATCH, 20, 410, textScale, -1, 0xFFFFFF, 1);
            sprintf(EV_SCRATCH, "EFF %3d / %3d", effUsed, effCapacity);
            debugDrawStringShadow(EV_SCRATCH, 20, 425, textScale, -1, 0xFFFFFF, 1);
            if (memLimitMB < memUsedMB + 2.0f) {
                double limitMB = 17.6875;
                memFormat = "MEM %2.2f / %2.2fMB";
                sprintf(EV_SCRATCH, memFormat, memUsedMB, limitMB);
                debugDrawStringShadow(EV_SCRATCH, 150, 380, textScale, 0xFF0000FF, 0xFFFFFF, 1);
            } else if (memLimitMB < memUsedMB + 5.0f) {
                double limitMB = 17.6875;
                {
                    const char *memLineFormat = "MEM %2.2f / %2.2fMB";
                    memBits = f64_to_dbits(memUsedMB);
                    sprintf(EV_SCRATCH, memLineFormat, dbits_to_f64(memBits), limitMB);
                }
                debugDrawStringShadow(EV_SCRATCH, 150, 380, textScale, 0xFF00FFFF, 0xFFFFFF, 1);
            } else {
                {
                    const char *memLineFormat = "MEM %2.2f / %2.2fMB";
                    memBits = f64_to_dbits(memUsedMB);
                    sprintf(EV_SCRATCH, memLineFormat, dbits_to_f64(memBits), 17.6875);
                }
                debugDrawStringShadow(EV_SCRATCH, 150, 380, textScale, -1, 0xFFFFFF, 1);
            }
            {
                float lineScale;

                sprintf(EV_SCRATCH, "    %2.2f / %2.2fMB", (double) memStat23C, (double) memUsedMB);
                lineScale = 1.2f;
                debugDrawStringShadow(EV_SCRATCH, 150, 395, lineScale, -1, 0xFFFFFF, 1);
                sprintf(EV_SCRATCH, "    %2.2f / %2.2fMB", memStat240, (double) memUsedMB);
                debugDrawStringShadow(EV_SCRATCH, 150, 410, lineScale, -1, 0xFFFFFF, 1);
                sprintf(EV_SCRATCH, "    %2.2f / %2.2fMB", memStat244, (double) memUsedMB);
                debugDrawStringShadow(EV_SCRATCH, 150, 425, lineScale, -1, 0xFFFFFF, 1);
            }
        }
    }
    if (xevModeIsGame() != 0) {
        memUsedMB = memStat248 + roundHalf;
    } else {
        memUsedMB = memStat23C + memStat240 + memStat244 + roundHalf;
    }
    if (memLimitMB < memUsedMB + 2.0f) {
        sprintf(EV_SCRATCH, "WARNING BREAK CF MAP MEM");
        debugDrawStringShadow(EV_SCRATCH, 100, 30, 1.2f, 0xFF0000FF, 0xFFFFFF, 1);
    } else if (memLimitMB < memUsedMB + 5.0f) {
        sprintf(EV_SCRATCH, "WARNING BREAK CF MEM");
        debugDrawStringShadow(EV_SCRATCH, 100, 30, 1.2f, 0xFF00FFFF, 0xFFFFFF, 1);
    }
}

void sceVif1PkCnt(void *packet, unsigned int count);
void sceVif1PkOpenDirectHLCode(void *packet, unsigned int count);
void sceVif1PkCloseDirectHLCode(void *packet);
void gifStateReset(void);
void gifStateAddReg(int gifAddress, u64 gifData);
void gifStateFlush(void);
void gameClearRuntimeFlag(void);
void xglFontSelectFinalCallback(s32 flag);
void captionStepText(s32 status, s32 flag);
void xglFontFlush(void);
extern s32 gEventViewerPaused;
void eventViewerFrameCallback(void *packet);

/* Frame callback of the event player: writes one GIF packet that sets the scissor to 0..512 x 0..448, then either
 * selects the final font callback (paused outside display mode 2) or clears the game runtime flag, steps the captions
 * and flushes the font. */
void eventViewerFrameCallback(void *packet) {
    sceVif1PkCnt(packet, 0);
    sceVif1PkOpenDirectHLCode(packet, 0);
    gifStateReset();
    gifStateAddReg(GS_SCISSOR_1, GS_SET_SCISSOR(0, 512, 0, 448));
    gifStateFlush();
    sceVif1PkCloseDirectHLCode(packet);
    if (gEventViewerPaused != 0 && gEventViewerDisplayMode != 2) {
        xglFontSelectFinalCallback(1);
    } else {
        gameClearRuntimeFlag();
    }
    captionStepText(xevGetGlobalFrame(), gEventViewerDisplayMode != 2);
    xglFontFlush();
}

extern s32 gEventViewerWindowTop;
s32 xevResetGameMode();
s32 gifStateResetTimings();

/* Resets the player: loads font 0, waits for the CD service, sets the window top to 0x37, resets the GIF
 * timings and the actor pool, resets the event mode word to the game mode, then clears the display mode, pause and
 * event block globals. */
void eventViewerReset(void) {
    xglFontLoad(0, 0);
    do {

    } while (xglCdServiceIfPending() != 0);
    gEventViewerWindowTop = 0x37;
    gifStateResetTimings();
    XenoActorPoolInitDefault();
    xevResetGameMode();
    gEventViewerDisplayMode = 0;
    gEventViewerPaused = 0;
    gEventBlock = 0;
}

void stateExchangeOff();
void stateExchangeOn();
void stateExchangeOverrideSet();

/* Per-frame render: clears the frame, turns the state exchange on (display mode 0) or off, applies the state override, then
 * sets the window from gEventViewerWindowTop. */
void eventViewerRender(void) {
    s32 camera;
    s32 windowTop;
    xglRenderClearFrame();
    if (gEventViewerDisplayMode == 0) {
        stateExchangeOn();
    } else {
        stateExchangeOff();
    }
    stateExchangeOverrideSet();
    camera = xglStudioSelectGetActiveCamera(0);
    windowTop = gEventViewerWindowTop;
    xglCameraSetWindow(camera, 0, windowTop, 0x200, windowTop + 0x140);
}

/* Empty per-frame hook, called between eventViewerRender and eventViewerPauseToggle. */
void eventViewerNoop(void) {

}

s32 xevHalfRateMode(void);
void xenoActorEventAdvanceCounters(s32);
void xenoActorEventFrameUpdate(s32);
extern signed char gVsyncsPerFrame;
extern s32 gEventViewerFrameAdvanced;
s32 xevGetFrameStatus();

/* Runs the event frame update once or more per frame by the frame status word (bit 0x2 ends the frame early, bit 0x100
 * sets gEventViewerFrameAdvanced, bit 0x40 and frameStatusMask 0x24 gate the extra updates) and advances the event
 * counters; gVsyncsPerFrame becomes 4 in the four-blank pacing mode, else 2. */
void eventViewerFrameStep(void) {
    s32 frameStatusMask = 0x24;
    s32 i;

    gEventViewerFrameAdvanced = 0;
    if (xevGetFrameStatus() & 2) {
        return;
    }
    xenoActorEventFrameUpdate(gEventViewerPaused);
    if (xevGetFrameStatus() & 0x100) {
        gEventViewerFrameAdvanced = 1;
    }
    if (xevHalfRateMode()) {
        gVsyncsPerFrame = 4;
        xenoActorEventAdvanceCounters(gEventViewerPaused);
        if (xevGetFrameStatus() & 2) {
            return;
        }
        xenoActorEventFrameUpdate(gEventViewerPaused);
        if (xevGetFrameStatus() & 0x100) {
            gEventViewerFrameAdvanced = 1;
        }
    } else {
        gVsyncsPerFrame = 2;
    }
    if (xevGetFrameStatus() & 0x40) {
        if (xevGetFrameStatus() & 2) {
            return;
        }
        xenoActorEventFrameUpdate(gEventViewerPaused);
        if (xevGetFrameStatus() & 0x100) {
            gEventViewerFrameAdvanced = 1;
        }
        if (xevHalfRateMode()) {
            xenoActorEventAdvanceCounters(gEventViewerPaused);
            if (xevGetFrameStatus() & 2) {
                return;
            }
            xenoActorEventFrameUpdate(gEventViewerPaused);
            if (xevGetFrameStatus() & 0x100) {
                gEventViewerFrameAdvanced = 1;
            }
        }
    }
    if ((xevGetFrameStatus() & frameStatusMask) != frameStatusMask) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (xevGetFrameStatus() & 2) {
            return;
        }
        xenoActorEventFrameUpdate(gEventViewerPaused);
        if (xevGetFrameStatus() & 0x100) {
            gEventViewerFrameAdvanced = 1;
        }
    }
}

void XenoActorSetHoldFlag(void);
void XenoActorClearHoldFlag(void);
s32 seVoiceStartDriver(s32 voice);
void soundSlotSetPause(int soundSlotNumber, int level);
void xglRenderIoEnd(void);
extern s32 gEventViewerHoldFlag;

/* Per-frame pause toggle: PAD pressed & 0x800 flips gEventViewerPaused between running (0) and
 * paused (1) with the sound pause; draws the render IO begin or end by that state. */
void eventViewerPauseToggle(void) {
    if (gEventViewerPaused != 0) {
        XenoActorSetHoldFlag();
        gEventViewerHoldFlag = 1;
    } else {
        XenoActorClearHoldFlag();
        gEventViewerHoldFlag = 0;
    }
    if (gEventViewerFrameAdvanced == 0) {
        XenoActorSetHoldFlag();
    }
    if (gEventViewerPaused == 2) {
        gEventViewerPaused = 1;
    }
    if (PadData[0].pressed & 0x800) {
        seVoiceStartDriver(26);
        if (gEventViewerPaused == 1) {
            gEventViewerPaused = 0;
            xglClockShiftStartTime();
            soundSlotSetPause(1, 0);
        } else {
            gEventViewerPaused = 1;
            xglClockSampleDayTime();
            soundSlotSetPause(1, 1);
        }
    }
    if (gEventViewerPaused == 0) {
        xglRenderIoBegin();
    } else {
        xglRenderIoEnd();
    }
}

void caption_rewind();
void xglCdInitReadRing();
void xenoActorPlayBufferedAdx();

/* Returns 1 when the event is over (frame status bit 0x2 set and mode bit 0x2, the loop request, clear); with the loop
 * request it rewinds the captions and the read ring and restarts the event track. */
s32 eventViewerIsFinished(void) {
    if (xevGetFrameStatus() & 2) {
        if ((xevGetMode() & 2) == 0) {
            return 1;
        }
        caption_rewind();
        xglCdInitReadRing();
        xenoActorPlayBufferedAdx();
    }
    return 0;
}

extern XglRenderStateBlock gRenderStateBlock;
s32 FlushCache(s32);
void xglDmaDirectNormal(u32, u32, u32);

/* One 64-bit GIF/GS word of a quadword in the scratchpad (value at [0], register at [1]). */
typedef union {
    u64 bits;
} GsDoubleword;

/* Sends a GIF DMA chain from the scratchpad: a tag, TEXFLUSH, a BITBLTBUF for the
 * work buffer, TRXPOS/TRXREG/TRXDIR, then the sync and the DMA at 0x70000000. */
void eventViewerSendBitbltChain(void) {
    GsDoubleword *gifTag;
    GsDoubleword *texFlushQword;
    GsDoubleword *bitbltQword;
    GsDoubleword *trxPosQword;
    GsDoubleword *trxRegQword;
    GsDoubleword *trxDirQword;
    u64 bitbltValue;

    gifTag = &SEF_SCRATCHPAD(GsDoubleword, 0x0);
    gifTag[1].bits = GIF_AD;
    texFlushQword = &SEF_SCRATCHPAD(GsDoubleword, 0x10);
    texFlushQword[1].bits = GS_TEXFLUSH;
    texFlushQword[0].bits = 0;
    bitbltValue = (((s32) gRenderStateBlock.work_buffer_base << 5) | 0x80000) |
             ((u64) gRenderStateBlock.display_buffer_base << 37) | (1ULL << 51) |
             ((u64) (s16) gRenderStateBlock.psm << 24) | ((u64) (s16) gRenderStateBlock.psm << 56);
    bitbltQword = &SEF_SCRATCHPAD(GsDoubleword, 0x20);
    bitbltQword[0].bits = bitbltValue;
    bitbltQword[1].bits = GS_BITBLTBUF;
    trxPosQword = &SEF_SCRATCHPAD(GsDoubleword, 0x30);
    trxPosQword[1].bits = GS_TRXPOS;
    trxPosQword[0].bits = 0;
    trxRegQword = &SEF_SCRATCHPAD(GsDoubleword, 0x40);
    trxRegQword[0].bits = GS_SET_TRXREG(0x200, 448);
    trxRegQword[1].bits = GS_TRXREG;
    trxDirQword = &SEF_SCRATCHPAD(GsDoubleword, 0x50);
    trxDirQword[0].bits = 2;
    trxDirQword[1].bits = GS_TRXDIR;
    gifTag[0].bits = 0x1000000000008005ULL;
    /* sync: wait until the GS bitbltValue stores above reach memory before the DMA reads them */
    __asm__ volatile("sync" ::: "memory");
    FlushCache(0);
    xglDmaDirectNormal(2, 0x70000000, 6);
}

extern unsigned char gStateFrameCallbacks[];

#define gStateFrameCallback (*(u8 **) gStateFrameCallbacks)

void slotSystemInit(void);
void poolBlockFree(s32);
void xglRenderLockSet(void);
void xglRenderHoldSet(void);
void xglRenderHoldClear(void);
void xglRenderLockClear(void);
void stateExchangeOverrideClear(void);
s32 xglRenderScaledModeSet();

/* Leaves the event viewer: waits for the CD, releases the actors and resets the callbacks,
 * read buffers and studio state, then restores the lock, hold and exchange overrides. */
void eventViewerStop(void) {
    do {
    } while (xglCdServiceIfPending() != 0);
    xglSleep();
    XenoActorReleaseAll();
    xevResetGameMode();
    xglRenderClearFrame();
    gStateFrameCallback = 0;
    xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 0, 0x200, 0x1C0);
    slotSystemInit();
    /* kept: the cast calls gifStateResetTimings through a void pointer (the original shape). */
    ((void (*)()) gifStateResetTimings)();
    gVsyncsPerFrame = 2;
    eventViewerSilenceSound();
    poolBlockFree(gEventBlock);
    gEventBlock = 0;
    gameClearRuntimeFlag();
    gEventHeapSize = 0x011B0000;
    gEventViewerTextBuffer = 0x00E00000;
    gEventHeapTopAddress = 0x01FB0000;
    /* kept: the empty do/while(0) is needed by the match (removing it changes the code). */
    do {
    } while (0);
    xglFontFlush();
    xglRenderLockSet();
    xglRenderHoldSet();
    xglRenderScaledModeSet(1);
    xglRenderHoldClear();
    xglRenderLockClear();
    stateExchangeOverrideClear();
    xglFontLoad(1, 0);
}

void eventViewerReset();
s32 xenoActorEventOpenFile(s32);

/* Resets the viewer, then opens the event named by eventName (the file-list line the menu passed). */
void eventViewerResetStart(s32 eventName) {
    eventViewerReset();
    xenoActorEventOpenFile(eventName);
}

s32 sefResetEffectSystem();
s32 sefSetSceneMode();
s32 sefResetEffectWorld();

/* Event player start: clears the render movie-active flag, installs eventViewerFrameCallback as the frame callback,
 * resets the effect world and system, sets scene mode 2 and the sound slot 1 volume. */
void eventViewerInit(void) {
    xglRenderScaledModeSet(0);
    gStateFrameCallback = eventViewerFrameCallback;
    gifStateResetTimings();
    sefResetEffectWorld();
    sefResetEffectSystem();
    sefSetSceneMode(2);
    soundSlotSetVolume(1, 0x7F, 0);
}

s32 strcmp(void *, void *);
void exit(int status) __attribute__((noreturn));
void gameAbortRequest(void);
void XenoActorDoit(void);
void XenoActorDisp(void);
void sefFrameUpdate(void);

const char gEventViewerInitText[16] = "$init;";

/* Plays the event eventName. Unless mode bit 0x10 is set it exits when the name differs from buffer C of the event
 * descriptor; otherwise it starts the player and runs the frame loop until the event ends, START+SELECT soft-resets
 * or the pause button of the paused player ends it, then leaves through eventViewerStop. */
void eventViewerRunEvent(void *eventName) {
    void *camera;
    s32 syncFlag;

    camera = xglStudioGetCamera2(0);
    poolBlockWalkReport();
    do {
        if ((xevGetMode() & 0x10) == 0 &&
            strcmp((void *) xenoActorEventGetBufferC(), eventName) != 0) {
            exit(1);
            gameAbortRequest();
        } else {
            syncFlag = 1;
            eventViewerInit();
            eventViewerBoot();
                    for (;;) {
                if ((PadData[0].heldAndPressed & 0x0800010CULL) == 0x0800010CULL) {
                    gameAbortRequest();
                    break;
                }
                if (gEventViewerPaused != 0 && (PadData[0].pressed & 0x10)) {
                    xglClockShiftStartTime();
                    seVoiceStartDriver(2);
                    break;
                }
                eventViewerRender();
                eventViewerNoop();
                /* kept: the call passes camera although eventViewerPauseToggle takes no argument. */
                ((void (*)(void *camera)) eventViewerPauseToggle)(camera);
                eventViewerFrameStep();
                XenoActorDoit();
                XenoActorDisp();
                if (gEventViewerHoldFlag != syncFlag) {
                    sefFrameUpdate();
                }
                xglSleep();
                if (eventViewerIsFinished() != 0) {
                    break;
                }
            }
        }
        eventViewerStop();
    } while (0);
    xglFontPrintDirect(gEventViewerInitText);
    poolBlockWalkReport();
}

s32 gEventBlock = 0;
s32 gEventViewerDisplayMode = 1;
s32 gEventViewerPaused = 0;
s32 gEventViewerHoldFlag = 0;
s32 gEventViewerFrameAdvanced = 0;
s32 gEventViewerWindowTop = 0x37;
u32 gEventHeapSize = 0x011B0000;
char *gEventViewerTextBuffer = (char *) 0x00E00000;
s32 gEventHeapTopAddress = 0x01FB0000;
