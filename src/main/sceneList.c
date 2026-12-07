#include "common.h"
#include "main/menuStatusWindows.h"
#include "main/partyRoster.h"
#include "main/padStatus.h"
#include "main/pagedTable.h"
#include "main/helpLine.h"
#include "main/keyGuide.h"
#include "main/optionsSceneReturn.h"
#include "main/systemMessageTable.h"
#include "main/xglFontDraw.h"

extern char *gFontEscapeBuffer;
void sprintf();

s32 previewPathBuild(s32 entry);

/* Formats the preview picture path of an entry, mnu\umn\<entry + 1>.jpg, into gFontEscapeBuffer and returns that buffer address. */
s32 previewPathBuild(s32 entry) {
    char pathFormat[15] = "mnu\\umn\\%d.jpg";

    sprintf(gFontEscapeBuffer, pathFormat, entry + 1);
    return (s32) gFontEscapeBuffer;
}

s32 memset(void *dst, s32 value, s32 size);
s32 xglJpegDecode(void *jpegRequest);

/* Decodes a JPEG image: builds a zeroed 0x20-byte request for xglJpegDecode with the input in word 0 and the output in word 1. */
void jpegDecode(void *previewPicture, void *jpegInput) {
    void *jpegRequest[8];

    memset(&jpegRequest[0], 0, 0x20);
    jpegRequest[0] = jpegInput;
    jpegRequest[1] = previewPicture;
    xglJpegDecode(&jpegRequest[0]);
}

typedef struct SceneList {
    u8 previewPicture[8][0xE000];   /* +0x000: one decoded preview picture per entry, written by jpegDecode */
    u8 previewFileBuffer[0xE000];  /* +0x70000: receives one whole preview file (the read has no size limit) */
    u8 backgroundFieldBlock[0x340];      /* +0x7E000: the block of the background field, whose address shardFieldInit takes */
    PagedTable pagedTable;      /* +0x7E340: the list of entries; its cursor is the entry under the cursor */
    ChoicePrompt prompt;             /* +0x7E37C: the Yes/No prompt that sceneListPromptSet opens */
    u8 unmodeled_7E388[8];
    s32 scrollPosition;         /* +0x7E390 */
    s32 scrollTarget;      /* +0x7E394 */
    s32 scrollPrevious;         /* +0x7E398 */
    s8 cursorFrame;              /* +0x7E39C */
    s8 chosenEntry;                 /* +0x7E39D: the entry the player picked */
    u8 frameFade[3];             /* +0x7E39E: brightness of each of the three highlight frames */
    u8 entryCount;               /* +0x7E3A1: number of listed entries (the ring length when it is 3 or more) */
    s8 previewState[8];          /* +0x7E3A2: per entry, 0 not started, 1 reading, 2 decoded; set by previewReadStart and the read callback */
    s16 fadeInTimer;              /* +0x7E3AA */
    s16 slideStartOffset;     /* +0x7E3AC */
    s8 promptOpen;                  /* +0x7E3AE: 1 while the confirmation prompt is open */
    s8 slideState;               /* +0x7E3AF: 0 idle, 1 the chosen panel slides up, 2 it slides back */
    s8 slideProgress;               /* +0x7E3B0: progress of that slide, 0x80 at the start and 0 at the end */
    s8 lockedWindowOpen;            /* +0x7E3B1: 1 while the locked window is open */
    s8 exitPhase;                   /* +0x7E3B2: set to 2 by a soft reset and 1 on back; the loop ends when nonzero */
    u8 unmodeled_7e3b3[0x7E3C0 - 0x7E3B3];
} SceneList;

static SceneList *gSceneListBlock;

#define gSceneList (*gSceneListBlock)

void previewReadStart(s32 entry);
void previewReadCallback();

/* CD read callback: a finished read (status 4) decodes its JPEG and marks the entry ready; the next entry's read then starts while entries remain. */
void previewReadCallback(s32 cdReadEvent, s32 unusedArg, s32 entry) {
    switch (cdReadEvent) {
    case -2:
    case -1:
        break;
    case 4:
        jpegDecode(gSceneList.previewPicture[entry], gSceneList.previewFileBuffer);
        gSceneList.previewState[entry] = 2;
        break;
    case 0:
    case 1:
    case 2:
    case 3:
    default:
        return;
    }
    entry++;
    if (entry < gSceneList.entryCount) {
        previewReadStart(entry);
    }
}

s32 xglCdSetReadTag(s32 slot);

/* Starts the read of the preview picture of an entry: marks it as reading, sets the CD read tag, builds the path and reads the whole file into the shared preview file buffer. */
void previewReadStart(s32 entry) {
    s32 cdFileHandle;
    gSceneList.previewState[entry] = 1;
    xglCdSetReadTag(entry);
    cdFileHandle = previewPathBuild(entry);
    xglCdReadFile(cdFileHandle, &gSceneList.previewFileBuffer, 1, previewReadCallback);
}

extern s32 xglDirectQueueBuffer;
extern s32 xglDirectQueueCount;
extern u8 gPicturePacketTemplate[];
s32 xglPacketGetCurrent(void);
void sceVif1PkCnt(s32 packet, s32 count);
void sceVif1PkAddDataN(s32 packet, void *data, s32 size);
void sceVif1PkRef(s32 packet, s32 address, s32 size, s32 a, s32 b, s32 c);
void nmlPacketGsInit(void);
s32 xglFontGetDepthIndex(void);
void xglDirectQueueSubmitRef(void);

typedef struct GifAdEntry {
    unsigned long gifDataWord;   /* +0x00 */
    unsigned long gifRegAddress; /* +0x08: the A+D register address */
} GifAdEntry;

typedef struct FontVifBlock {
    u8 unmodeled_00[0x40];
    unsigned long vifSetupWords; /* +0x40 */
    u8 unmodeled_48[0x18];
    s32 vifTransferSize;         /* +0x60: 0xE00 for the sceVif1PkRef size */
} FontVifBlock;

/* Draws one decoded preview picture: a VIF setup packet in gPicturePacketTemplate and a GIF queue of font state and quad packets, submitted at the end. */
void previewPictureSubmit(s32 x, s32 y, s32 packetRefAddress, s32 colour) {
    s32 packet;
    u8 alpha;
    GifAdEntry *queueStart;
    GifAdEntry *queue;
    s32 colourIndex;
    FontVifBlock *vifBlock;
    s32 queueCount;
    unsigned long xyPacked;

    alpha = colour;
    vifBlock = (FontVifBlock *) gPicturePacketTemplate;
    packet = xglPacketGetCurrent();
    vifBlock->vifSetupWords = ((unsigned long) 0x70 << 32) | 0x80;
    vifBlock->vifTransferSize = 0xE00;
    sceVif1PkCnt(packet, 0);
    sceVif1PkAddDataN(packet, vifBlock, 0x1C);
    sceVif1PkRef(packet, packetRefAddress, 0xE00, 0, 0x51000E00, 0);
    fontQueueColorState(alpha << 24);
    fontQueueSprite(CELL_GS_X_SNAPPED(x - 2), CELL_GS_Y_SNAPPED(y - 2), CELL_GS_X_SNAPPED(x + 0x52),
                    CELL_GS_Y_SNAPPED(y + 0x48));
    fontQueueColorState((unsigned long) alpha << 24 | 0x808080);
    nmlPacketGsInit();

    queue = (GifAdEntry *) (xglDirectQueueBuffer + xglDirectQueueCount * 16);
    queueStart = queue;
    queue->gifRegAddress = 0x3F;
    queue->gifDataWord = 0;
    queue += 1;
    queue->gifDataWord = ((unsigned long) 2 << 16 | 0x6402) << 16 | 0x3800;
    queue->gifRegAddress = 6;
    queue += 1;
    queue->gifDataWord = ((unsigned long) 0x80 << 32) | 0x80;
    queue->gifRegAddress = 0x3B;
    queue += 1;
    queue->gifRegAddress = 8;
    queue->gifDataWord = 5;
    queue += 1;
    queue->gifDataWord = 0x60;
    queue->gifRegAddress = 0x14;
    queue += 1;
    queue->gifRegAddress = 0;
    queue->gifDataWord = 0x156;
    queue += 1;
    queue->gifRegAddress = 3;
    queue->gifDataWord = 0;
    queue += 1;
    colourIndex = xglFontGetDepthIndex();
    xyPacked = ((x + 0x700) << 4) | (((unsigned long) ((y + 0x720) << 4)) << 16);
    queue->gifRegAddress = 5;
    queue->gifDataWord = xyPacked | ((unsigned long) colourIndex << 32);
    queue += 1;
    queue->gifDataWord = 0x07000800;
    queue->gifRegAddress = 3;
    queue += 1;
    colourIndex = xglFontGetDepthIndex();
    queue->gifRegAddress = 5;
    queueCount = xglDirectQueueCount;
    queue->gifDataWord = ((x + 0x750) << 4) | (((unsigned long) ((y + 0x766) << 4)) << 16) |
                                        ((unsigned long) colourIndex << 32);
    queue += 1;
    xglDirectQueueCount = queueCount + ((u32) queue - (u32) queueStart) / 16;
    xglDirectQueueSubmitRef();
}


/* Opens (openPrompt != 0) or closes the confirmation prompt of the chosen entry. Open: sets the help sheet and the prompt, marks it open, starts the slide of the chosen panel and its start offset. Close: clears the open flag and sends a sliding panel back (slideState 2) when it has finished sliding up, otherwise stops it. */
void sceneListPromptSet(s32 openPrompt) {
    const char *playSheetText;
    const char *promptText;
    const char *stopSheetText;
    if (openPrompt != 0) {
        keyGuideSetStandard(6, 0);
        playSheetText = messageTextGet(0x30F);
        helpLineSetText(playSheetText);
        promptText = messageTextGet(0x30D);
        choicePromptInit(&gSceneList.prompt, promptText, 1, 0);
        gSceneList.promptOpen = 1;
        gSceneList.slideState = 1;
        gSceneList.slideProgress = -0x80;
        gSceneList.slideStartOffset = (gSceneList.chosenEntry * 0x670) - gSceneList.scrollTarget;
        return;
    }
    keyGuideSetStandard(7, 0);
    stopSheetText = messageTextGet(0x30E);
    helpLineSetText(stopSheetText);
    gSceneList.promptOpen = 0;
    if ((gSceneList.slideProgress >= 0) && (gSceneList.slideState == 1)) {
        gSceneList.slideState = 2;
        return;
    }
    gSceneList.slideState = 0;
}

void *memPoolAlloc(s32 size);

/* Allocates and zeroes the 0x7E3C0-byte scene list state at gSceneListBlock. Always returns 1. */
s32 sceneListAlloc(void) {
    SceneList *newList;

    menuDrawListInit();
    pagedTablePoolInit();
    newList = memPoolAlloc(0x7E3C0);
    gSceneListBlock = newList;
    memset(newList, 0, 0x7E3C0);
    systemMessageTableEnable();
    return 1;
}

void xglPadSetDefaults(void);
s32 xglCdServiceIfPending(void);
void menuFrameStep(void);
void shardFieldRelease(void *block);
void memPoolFree(void *block);
void sceneListShutdown(void);

/* Scene list shutdown: waits for pending CD reads, ends the background field, frees the state and clears gSceneListBlock. */
void sceneListShutdown(void) {
    xglPadSetDefaults();
    while (xglCdServiceIfPending() != 0) {
        menuFrameStep();
    }
    shardFieldRelease(gSceneList.backgroundFieldBlock);
    memPoolFree(gSceneListBlock);
    gSceneListBlock = 0;
}

s32 storyProgressGet(void);
void sceneListPromptSet(s32 openPrompt);
void xglPadSetRepeat(s32 a, s32 b, s32 c, s32 d);
extern u16 gSceneListEntries[][4];
void sceneListSetup(void);

/* Scene list setup after the state allocation: lists the entries whose progress threshold is reached (greyed when the first party has fewer than 3 members, the fourth one until progress 199), sets the scroll origin and starts the first preview read. */
void sceneListSetup(void) {
    PagedTable *pagedTable;
    u16 *keyFlags;
    SceneList *list;
    s32 scrollOrigin;
    s32 i;

    gSceneList.fadeInTimer = 0;
    choicePromptInit(&gSceneList.prompt, 0, 0, 0);
    keyGuideReset();
    helpLineReset();
    pagedTable = &gSceneList.pagedTable;
    pagedTableInit(pagedTable, 8);
    pagedTableSetPageSizes(pagedTable, 3, 0);
    for (i = 0; i < 8; i++) {
        if (storyProgressGet() >= gSceneListEntries[i][2]) {
            if (battleRosterEntryIdCountGet(0) < 3) {
                pagedTableAppend(pagedTable, (void *) i, 258);
            } else {
                pagedTableAppend(pagedTable, (void *) i, 2);
            }
        }
    }
    if (storyProgressGet() < 199 && (pagedTableGetKeyAt(pagedTable, 3) & 0x100) == 0) {
        if (pagedTable->capacity != 0) {
            keyFlags = &pagedTable->entryKeys[3].flags;
            *keyFlags |= 0x8100;
        }
    }
    gSceneList.entryCount = pagedTable->filledEntryCount;
    list = gSceneListBlock;
    pagedTable->flags |= 0x16;
    list->cursorFrame = 0;
    gSceneList.frameFade[0] = -128;
    gSceneList.frameFade[1] = 0;
    gSceneList.frameFade[2] = 0;
    scrollOrigin = gSceneList.pagedTable.cursor * 1648 - 1008;
    gSceneList.scrollPrevious = scrollOrigin;
    gSceneList.scrollTarget = scrollOrigin;
    gSceneList.scrollPosition = scrollOrigin;
    sceneListPromptSet(0);
    previewReadStart(0);
    xglPadSetRepeat(0, 0xF000, 10, 3);
}

/* Draws the placeholder box of an entry at a row, with messageLineCount message lines starting at messageBase. */
void scenePlaceholderDraw(s32 row, s32 messageBase, s32 messageLineCount, s32 colour) {
    s32 i;
    u8 alpha;

    alpha = colour >> 24;
    fontQueueColorState(alpha << 24);
    fontQueueSprite(0x87B8, CELL_GS_Y_SNAPPED(row + 0x19), 0x8CF8, CELL_GS_Y_SNAPPED(row + 0x63));
    fontQueueColorState((unsigned long) alpha << 24 | 0x404040);
    fontQueueSprite(0x87D8, CELL_GS_Y_SNAPPED(row + 0x1B), 0x8CD8, CELL_GS_Y_SNAPPED(row + 0x61));
    fontQueueColorState(colour);
    row = row - messageLineCount * 8 + 64;
    for (i = 0; i < messageLineCount; i++) {
        xglFontDrawRightAlignedHalfCell(0x8A58, (u16) CELL_GS_Y(row + i * 16), messageTextGet(messageBase + i), 12);
    }
}

void xglFontPrintTitle(void);
void xglFontPrintAlphaCommand(s32 a, s32 b, s32 c);
void xglFontPrintShadowEffect(s32 a, s32 b, s32 c);
void xglFontPrintScaleEscape(s32 a);
void xglFontSetColor(s32 r, s32 g, s32 b);

/* Fixed-point product (left * right) >> 7 as an unsigned 64-bit value. */
static inline unsigned long long alphaMul(s32 left, s32 right) {
    return (unsigned long long) (left * right) >> 7;
}

/* Draws the panel of an entry at a row: backgrounds, number, title and text lines, then its preview picture when ready or the placeholder messages. */
void sceneEntryPanelDraw(s32 entry, s32 row, u8 alpha) {
    FontRect rect;
    unsigned long long shade;
    s32 colour;
    u16 y;
    s32 column;

    shade = (unsigned long long) alphaMul(alpha, 0x73) << 24;
    y = CELL_GS_Y(row);
    rect.left = 0x7288;
    rect.right = 0x8D78;
    rect.top = y;
    rect.bottom = y + 0x670;
    fontQueueColorState(shade | 0x221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = 0x72C8;
    rect.top = y + 0x40;
    rect.right = rect.left + 0x1A80;
    rect.bottom = rect.top + 0x120;
    fontQueueRectTwoColors(&rect, ((unsigned long long) alpha << 24) | 0x3A2827, 0x3A2827, 0x101);
    fontQueueColorState(((unsigned long long) alpha << 24) | 0x804443);
    xglFontDrawCharScaled(0x7348, y + 0x60, 0x2A, 0x10);
    colour = ((unsigned long long) alpha << 24) | 0x562E2D;
    fontQueueColorState(colour);
    column = xglFontDrawStringScaled(0x7448, y + 0x60, messageTextGet(0x30C), 0x10) + 4;
    column += xglFontDrawUnsignedNumber(((column << 4) + 0x7448) & 0xFFF8, y + 0x50, 0, 0xF);
    xglFontDrawUnsignedNumber(((column << 4) + 0x7448) & 0xFFF8, y + 0x50, entry + 1, 0xF);
    fontQueueColorState(shade | 0x423732);
    fontQueueLine(0x73C8, y + 0x310, 0x86C8, y + 0x310);
    fontQueueLine(0x73C8, y + 0x470, 0x86C8, y + 0x470);
    fontQueueLine(0x73C8, y + 0x5D0, 0x86C8, y + 0x5D0);
    xglFontPrintTitle();
    xglFontPrintAlphaCommand(0x44, 0, alpha);
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontPrintScaleEscape(0x10);
    xglFontSetColor(0x80, 0x80, 0x80);
    xglFontPrintIndexed(0x3F, row + 0x31, messageTextGet(entry * 2 + 0x320));
    xglFontPrintIndexed(0x3F, row + 0x47, messageTextGet(entry * 2 + 0x321));
    if ((u8) gSceneListBlock->previewState[entry] == 2) {
        previewPictureSubmit(0x17E, row + 0x1B, (s32) gSceneListBlock->previewPicture[entry], alpha);
        xglFontBindAtlas();
    } else {
        scenePlaceholderDraw(row, 0x264, 2, colour);
    }
}

typedef struct SpritePos {
    s16 x;
    u16 y;
} SpritePos;

typedef struct ScrollWord {
    s32 scrollTargetWord;
} ScrollWord;

void xglFontFlush(void);
void fontQueueSpriteReset(void);
void shardFieldUpdate(void *block);
s32 colorModulateByte(u8 level, u8 flag);
void keyGuideDrawAt(s32);
void fontDrawRotatedSpriteU143(SpritePos *pos, s32, s32, s32);
void fontDrawPanelFrame(SpritePos *pos, s32, s32);

typedef struct SceneListRef {
    SceneList *player;
} SceneListRef;

/* Returns the scene list state block, read through the SceneListRef view of gSceneListBlock. */
static inline SceneList *sceneList(void) {
    return ((SceneListRef *) &gSceneListBlock)->player;
}

/* Same product as alphaMul with the operands in the other order (alpha * scale >> 7). Kept separate: the operand order decides the emitted code. */
static inline unsigned long long alphaMulView(s32 scale, s32 alpha) {
    return (unsigned long long) (alpha * scale) >> 7;
}

/* Draws the scene list: background field, scrolling panels, highlight frames, scroll arrows, sliding panel, prompt, locked window, help window and key guide. */
void sceneListDraw(void) {
    PagedTable *pagedTableView = &sceneList()->pagedTable;
    SpritePos sprite;
    s32 alpha;
    s32 i;
    s32 pos;
    u32 nextPos;
    s32 entry;
    s32 smoothed;
    s32 colour;
    u32 level;
    u8 levelFlagByte;
    const char *headerText;
    const char *messageText;
    u16 key;

    xglFontFlush();
    xglFontSetDigitStep(10);
    xglFontSetAlphaScale(0x80);
    fontQueueSpriteReset();
    xglFontSetAlphaScale(sceneList()->fadeInTimer < 16 ? ((u8) sceneList()->fadeInTimer * 8) & 0xFF : 0x80);
    shardFieldUpdate(sceneList()->backgroundFieldBlock);
    xglFontBindAtlas();
    xglFontSetAlphaScale((0x80 - colorModulateByte((u8) sceneList()->prompt.fadeIn,
                                                   sceneList()->prompt.fadeOut)) &
                         0xFF);

    smoothed =
        sceneList()->scrollPosition +
        ((sceneList()->scrollPosition - sceneList()->scrollPrevious) +
         ((((ScrollWord *) &sceneList()->scrollTarget)->scrollTargetWord - sceneList()->scrollPosition) >>
          3));
    sceneList()->scrollPosition = smoothed;
    sceneList()->scrollPrevious = smoothed;

    if ((u32) sceneList()->entryCount < 3) {
        pos = 0x3F0;
        for (i = 0; i < sceneList()->entryCount; i++) {
            nextPos = pos + 0x670;
            if (nextPos < 0x2270U) {
                if (pos < 0x3F0) {
                    alpha = 0x80 - ((0x3F0 - pos) >> 3);
                } else if (pos > 0x10D0) {
                    alpha = 0x80 - ((pos - 0x10D0) >> 3);
                } else {
                    alpha = 0x80;
                }
                entry = (i + sceneList()->entryCount) % sceneList()->entryCount;
                level = pagedTableGetSlotByte(pagedTableView, entry);
                level >>= 1;
                level += 0x60;
                level &= 0xFF;
                levelFlagByte = pagedTableGetFlagByte(pagedTableView, entry);
                colour = colorModulateByte(level, levelFlagByte);
                xglFontSetColorScale((colour >> sceneList()->lockedWindowOpen) & 0xFF);
                if (alpha > 0 && (sceneList()->slideState == 0 || entry != sceneList()->chosenEntry)) {
                    sceneEntryPanelDraw(entry, pos >> 4, alpha);
                }
            }
            pos = nextPos;
        }
    } else {
        pos = -sceneList()->scrollPosition - sceneList()->entryCount * 0x670;
        for (i = -sceneList()->entryCount; i < sceneList()->entryCount * 2; i++) {
            nextPos = pos + 0x670;
            if (nextPos < 0x2270U) {
                if (pos < 0x3F0) {
                    alpha = 0x80 - ((0x3F0 - pos) >> 3);
                } else if (pos > 0x10D0) {
                    alpha = 0x80 - ((pos - 0x10D0) >> 3);
                } else {
                    alpha = 0x80;
                }
                entry = (i + sceneList()->entryCount) % sceneList()->entryCount;
                level = pagedTableGetSlotByte(pagedTableView, entry);
                level >>= 1;
                level += 0x60;
                level &= 0xFF;
                levelFlagByte = pagedTableGetFlagByte(pagedTableView, entry);
                colour = colorModulateByte(level, levelFlagByte);
                xglFontSetColorScale((colour >> sceneList()->lockedWindowOpen) & 0xFF);
                if (alpha > 0 && (sceneList()->slideState == 0 || entry != sceneList()->chosenEntry)) {
                    sceneEntryPanelDraw(entry, pos >> 4, alpha);
                }
            }
            pos = nextPos;
        }
    }

    xglFontSetColorScale(sceneList()->lockedWindowOpen != 0 ? 0x40 : 0x80);
    xglFontResetState();
    sprite.x = 0x7288;
    sprite.y = 0x75E8;
    for (i = 0; i < 3; i++) {
        fontQueueColorState(
            (alphaMulView(menuPulseFastGet() / 2 + 0x40, sceneList()->frameFade[i]) << 24) | 0x71802F);
        fontDrawPanelFrame(&sprite, 0x1AF0, 0x670);
        sprite.y += 0x670;
    }

    if (sceneList()->entryCount >= 3) {
        xglFontSetColorScale((menuPulseMidGet() + 0x40) & 0xFF);
        fontQueueColorState(0x80562E2D);
        sprite.x = 0x7F78;
        sprite.y = 0x74C8;
        fontDrawRotatedSpriteU143(&sprite, 0, 0x110, 0x110);
        sprite.y = -0x76B8;
        fontDrawRotatedSpriteU143(&sprite, 2, 0x110, 0x110);
        xglFontSetColorScale(0x80);
    }

    xglFontSetAlphaScale(0x80);
    if (sceneList()->slideState != 0) {
        pos =
            ((((sceneList()->slideStartOffset - 0x3F0) * (u8) sceneList()->slideProgress) >> 7) + 0x3F0);
        sceneEntryPanelDraw(sceneList()->chosenEntry, pos >> 4, 0x80);
    }
    choicePromptDraw(&sceneList()->prompt, 0, 0xAE);
    xglFontSetColorScale(0x80);

    if (sceneList()->lockedWindowOpen != 0) {
        headerText = messageTextGet(0x313);
        key = pagedTableGetKeyAt(&sceneList()->pagedTable,
                                                                             sceneList()->pagedTable.cursor);
        if (key & 0x8000) {
            messageText = messageTextGet(0x314);
        } else {
            messageText = messageTextGet(0x312);
        }
        centeredTextWindowDraw(0x100, 0xA0, headerText, messageText);
    }

    xglFontSetAlphaScale(sceneList()->fadeInTimer < 16 ? ((u8) sceneList()->fadeInTimer * 8) & 0xFF : 0x80);
    helpLineDrawRow(0x19F);
    xglFontSetAlphaScale(0x80);
    xglFontSetAlphaScale(sceneList()->fadeInTimer < 16 ? ((u8) sceneList()->fadeInTimer * 8) & 0xFF : 0x80);
    keyGuideDrawAt(0x18E - helpLineGetOffset());
    messageText = messageTextGet(9);
    helpBarDraw(0, 0xB, messageText, 0);
    xglFontSetAlphaScale(0x80);
}

extern u8 gSceneListChoice;
extern s8 gVsyncsPerFrame;
void seVoiceStartDefault(unsigned int handle);
s32 menuPadConfirmPressed(void);
s32 menuPadCancelPressed(void);

/* Per-frame update of the scene list: fade timer, cursor movement from the pad, highlight fades, the prompt, the locked window and the slide of the chosen panel. */
void sceneListUpdate(void) {
    PagedTable *cursor;
    s32 i;

    if (sceneList()->fadeInTimer < 255) {
        sceneList()->fadeInTimer += gVsyncsPerFrame << 1;
    }
    cursor = &sceneList()->pagedTable;
    pagedTableAnimateSlots(cursor);
    if (sceneList()->promptOpen == 0 && sceneList()->lockedWindowOpen == 0) {
        if (sceneList()->entryCount < 3) {
            if ((menuPadStatusGet()->pressed & 0x1000) || (menuPadStatusGet()->pressed & 0x4000)) {
                if (sceneList()->entryCount >= 2) {
                    pagedTableMoveCursor(cursor, 1);
                    sceneList()->cursorFrame ^= 1;
                    seVoiceStartDefault(1);
                }
            }
        } else {
            if ((menuPadStatusGet()->repeated & 0x1000) && !(menuPadStatusGet()->held & 0x4000) &&
                (cursor->cursor != 0 || (menuPadStatusGet()->pressed & 0x1000))) {
                pagedTableMoveCursor(cursor, -1);
                if (sceneList()->cursorFrame > 0) {
                    sceneList()->cursorFrame -= 1;
                } else {
                    sceneList()->scrollTarget -= 0x670;
                }
                cursor->firstVisible = (cursor->cursor - sceneList()->cursorFrame + sceneList()->entryCount) %
                                 sceneList()->entryCount;
                if (cursor->cursor == sceneList()->entryCount - 1) {
                    sceneList()->scrollPosition += sceneList()->entryCount * 0x670;
                    sceneList()->scrollPrevious += sceneList()->entryCount * 0x670;
                    sceneList()->scrollTarget += sceneList()->entryCount * 0x670;
                }
                seVoiceStartDefault(1);
            }
            if ((menuPadStatusGet()->repeated & 0x4000) && !(menuPadStatusGet()->held & 0x1000) &&
                (cursor->cursor != sceneList()->entryCount - 1 || (menuPadStatusGet()->pressed & 0x4000))) {
                pagedTableMoveCursor(cursor, 1);
                if (sceneList()->cursorFrame < 2) {
                    sceneList()->cursorFrame += 1;
                } else {
                    sceneList()->scrollTarget += 0x670;
                }
                cursor->firstVisible = (cursor->cursor - sceneList()->cursorFrame + sceneList()->entryCount) %
                                 sceneList()->entryCount;
                if (cursor->cursor == 0) {
                    sceneList()->scrollPosition -= sceneList()->entryCount * 0x670;
                    sceneList()->scrollPrevious -= sceneList()->entryCount * 0x670;
                    sceneList()->scrollTarget -= sceneList()->entryCount * 0x670;
                }
                seVoiceStartDefault(1);
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (sceneList()->cursorFrame == i) {
            if ((s8) sceneList()->frameFade[i] >= 0) {
                sceneList()->frameFade[i] =
                    (u8) (sceneList()->frameFade[i] + (u8) gVsyncsPerFrame * 0x10);
            }
        } else if ((u8) sceneList()->frameFade[i] != 0) {
            sceneList()->frameFade[i] = (u8) (sceneList()->frameFade[i] - (u8) gVsyncsPerFrame * 0x10);
        }
    }
    if (sceneList()->lockedWindowOpen != 0) {
        if (menuPadConfirmPressed() != 0 || menuPadCancelPressed() != 0) {
            sceneList()->lockedWindowOpen = 0;
            sceneListPromptSet(0);
            seVoiceStartDefault(8);
        } else if (menuPadStatusGet()->pressed & 0x10) {
            sceneList()->exitPhase = 1;
            seVoiceStartDefault(7);
        }
    } else if (sceneList()->promptOpen != 0) {
        if (choicePromptUpdate(&sceneList()->prompt, 1) != 0) {
            if (sceneList()->prompt.state == 0) {
                gSceneListChoice = sceneList()->chosenEntry;
                sceneList()->exitPhase = 2;
                seVoiceStartDefault(2);
            } else {
                seVoiceStartDefault(8);
            }
            sceneListPromptSet(0);
        }
    } else {
        choicePromptUpdate(&sceneList()->prompt, 0);
        if (menuPadConfirmPressed() != 0) {
            if (pagedTableGetKeyAt(&sceneList()->pagedTable,
                                                                     sceneList()->pagedTable.cursor) &
                0x100) {
                sceneList()->lockedWindowOpen = 1;
                keyGuideSetStandard(7, 0);
                seVoiceStartDefault(3);
            } else {
                sceneList()->chosenEntry = sceneList()->pagedTable.cursor;
                sceneListPromptSet(1);
                seVoiceStartDefault(2);
            }
        } else if (menuPadCancelPressed() != 0 || (menuPadStatusGet()->pressed & 0x10)) {
            sceneList()->exitPhase = 1;
            seVoiceStartDefault(7);
        }
    }
    if (sceneList()->slideState == 1 && (u8) sceneList()->slideProgress != 0) {
        sceneList()->slideProgress = (s8) ((u8) sceneList()->slideProgress - (u8) gVsyncsPerFrame * 0x10);
    } else if (sceneList()->slideState == 2) {
        if (sceneList()->slideProgress >= 0) {
            sceneList()->slideProgress = (s8) ((u8) sceneList()->slideProgress + (u8) gVsyncsPerFrame * 0x10);
        } else {
            sceneList()->slideState = 0;
        }
    }
    keyGuideUpdate();
    helpLineUpdate();
}

s32 menuPadSoftReset(void);
void gameAbortRequest(void);
void menuTransitionBegin(s32 command);
void menuTransitionEnd(void);
void pxyEnableFlag8(void);
s32 sceneListRunLoop();

/* Scene list main loop: runs sceneListUpdate until the exit phase is set, sending the swap-word commands; returns 0. */
s32 sceneListRunLoop(void) {
    do {
        sceneListUpdate();
        if (menuPadSoftReset()) {
            gameAbortRequest();
            gSceneList.exitPhase = 2;
        }
        if (gSceneList.exitPhase != 0) {
            menuTransitionBegin((gSceneList.exitPhase == 2) ? 30 : 5);
        }
        pxyEnableFlag8();
        menuDrawListAdd(sceneListDraw);
        menuFrameStep();
    } while (gSceneList.exitPhase == 0);
    menuTransitionEnd();
    return 0;
}

void memPoolInit(s32 base, s32 size);
void memPoolReset();
s32 sceneListPipeline();

/* Runs the scene list: opens the screen with one vsync per frame and a private pool, then enters the place of the entry picked in gSceneListChoice (0xFF when none). Returns the loop result. */
s32 sceneListRun(void) {
    s32 loopResult;
    s32 savedVsyncs;
    u32 entryWord;
    u32 *entryRecord;

    savedVsyncs = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    memPoolInit(0x980000, 0x100000);
    gSceneListChoice = -1;
    loopResult = sceneListPipeline();
    pagedTablePoolShutdown();
    memPoolReset();
    gVsyncsPerFrame = savedVsyncs;
    if (gSceneListChoice != 0xFF) {
        entryRecord = &((u32 *) gSceneListEntries)[gSceneListChoice * 2];
        entryWord = entryRecord[0];
        sceneEnterWithReturn(entryWord & 0x3FFF, ((s16 *) entryRecord)[1], (entryWord >> 0xE) & 3);
    }
    return loopResult;
}

s32 shardFieldInit(void *block);
s32 sceneListAlloc();

/* Runs the scene list screen: allocates the state (-1 when that fails), starts the background field and sound 0xB, runs setup and the loop and shuts down. Returns the loop result. */
s32 sceneListPipeline(void) {
    s32 loopResult;

    if (sceneListAlloc() == 0) {
        return -1;
    }
    shardFieldInit(&gSceneList.backgroundFieldBlock);
    seVoiceStartDefault(0xB);
    sceneListSetup();
    loopResult = sceneListRunLoop();
    sceneListShutdown();
    return loopResult;
}

u16 gSceneListEntries[][4] = {
    { 1010, 1, 0, 0 },
    { 1150, 101, 102, 0 },
    { 1810, 100, 102, 0 },
    { 18494, 3, 116, 0 },
    { 2670, 101, 257, 0 },
    { 20094, 101, 269, 0 },
    { 3830, 100, 284, 0 },
    { 20394, 100, 314, 0 }
};

u8 gPicturePacketTemplate[112] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 6, 0, 0, 81,
    4, 0, 0, 0, 0, 0, 0, 16,
    14, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 56, 8, 0,
    80, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    81, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    82, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    83, 0, 0, 0, 0, 0, 0, 0,
    0, 112, 0, 0, 0, 0, 0, 8,
    0, 0, 0, 0, 0, 0, 0, 0
};

u8 gSceneListChoice = 0xFF;
s32 gSceneListUnusedWord = 0;
