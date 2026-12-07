#include "common.h"
#include "shared.h"
#include "main/menuStatusWindows.h"
#include "main/keyGuide.h"
typedef signed char s8;
typedef int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
#include "main/njPlane.h"
#include "main/njString.h"

/* Sets the flag byte of Database entry entryNumber (gDatabaseEntryFlags) to tier stage (behind the database.setFlag
   native): stage 0 clears it, stage 1 needs an idle byte,
   stage 2 needs bit 0x2 and not 0x8, stage 3 needs bit 0x4. Each step sets its bit (0x2, 0x4, 0x8) and 0x1.
   Returns 1 when the step was taken. */
s32 databaseEntrySetStage(s32 entryNumber, s32 stage) {
    extern s8 gDatabaseEntryFlags[];
    s32 stepTaken = 0;

    switch (stage) {
    case 1:
        if (gDatabaseEntryFlags[entryNumber] == 0) {
            gDatabaseEntryFlags[entryNumber] |= 0x2;
            if (!(gDatabaseEntryFlags[entryNumber] & 0x1)) {
                gDatabaseEntryFlags[entryNumber] |= 0x1;
            }
            stepTaken = 1;
        }
        break;
    case 2:
        if ((gDatabaseEntryFlags[entryNumber] & 0x2) && !(gDatabaseEntryFlags[entryNumber] & 0x8)) {
            gDatabaseEntryFlags[entryNumber] |= 0x4;
            if (!(gDatabaseEntryFlags[entryNumber] & 0x1)) {
                gDatabaseEntryFlags[entryNumber] |= 0x1;
            }
            stepTaken = 1;
        }
        break;
    case 3:
        if (gDatabaseEntryFlags[entryNumber] & 0x4) {
            gDatabaseEntryFlags[entryNumber] |= 0x8;
            if (!(gDatabaseEntryFlags[entryNumber] & 0x1)) {
                gDatabaseEntryFlags[entryNumber] |= 0x1;
            }
            stepTaken = 1;
        }
        break;
    case 0:
        gDatabaseEntryFlags[entryNumber] = 0;
        stepTaken = 1;
        break;
    }
    return stepTaken;
}

/* The notice box (0x2B0 bytes): box geometry, two planes (box and title bar) and the body njString record. Built by
   databaseNoticeDraw through noticeBoxInit, noticeBoxLayout and noticeBoxDraw; also used by the
   Segment File and the viewer screens. */
typedef struct NoticeBox {
    s32 boxX;                   /* 0x000 */
    s32 boxY;                   /* 0x004 */
    s32 boxWidth;               /* 0x008 */
    s32 boxHeight;              /* 0x00C */
    s32 unk_010;                /* 0x010: colour word 0x00FFFF00 stored by noticeBoxInit */
    s32 lineCount;              /* 0x014 */
    u8 unk_018[0x8];
    NjPlane plane0;             /* 0x020 */
    u8 unk_0A0[0x40];
    NjPlane plane1;             /* 0x0E0 */
    u8 unk_160[0x40];
    u8 textRecord[0x100];       /* 0x1A0: the njString record */
    s32 title;         /* 0x2A0: title text, stored by noticeBoxSetTitle when nonzero */
    u8 unk_2A4[0xC];
} NoticeBox;

void njPlaneInit(NjPlane *plane);
void njPlaneSetTintWord(NjPlane *plane, u64 value);
void njStringReset(void *entry);
void noticeBoxInit(NoticeBox *box);

/* Resets a notice box: box origin and size, colour word, both planes and the body njString record
   (style flags 12, zoom 15 x 15, word20 22). */
void noticeBoxInit(NoticeBox *box) {
    NjString *textString;

    box->unk_010 = 0x00FFFF00;
    box->boxHeight = 0;
    box->boxWidth = 0;
    box->boxY = 0;
    box->boxX = 0;
    njPlaneInit(&box->plane0);
    njPlaneSetTintWord(&box->plane0, 0x734F4240);
    njPlaneInit(&box->plane1);
    njPlaneSetTintWord(&box->plane1, 0x73AA8D87);
    textString = (NjString *) box->textRecord;
    njStringReset(textString);
    njStringSetFlags(textString, 12);
    njStringSetZoom(textString, 15, 15);
    njStringSetWord20(textString, 22);
    box->lineCount = 0;
}

void njPlaneSetOffset(NjPlane *plane, f32 x, f32 y);
void njPlaneSetSize(NjPlane *plane, f32 x, f32 y);
s32 njStringCountLines(s32 value);
s32 njStringLayoutAll(NjString *string);
void noticeBoxLayout(NoticeBox *box, s32 body);

/* Lays out a notice box for a nonzero body text: counts the lines, sizes the box from the text width and the
   line count, centres it on the 512x448 screen and places both planes and the body. */
void noticeBoxLayout(NoticeBox *box, s32 body) {
    extern s32 gNoticeBoxDefaults[];

    if (body == 0) {
        return;
    }
    njStringSetLineText((NjString *) box->textRecord, body);
    box->lineCount = njStringCountLines(body);
    /* kept: the default row loads are overwritten below; removing them changes the emitted code. */
    if (box->lineCount >= 2) {
        box->boxX = gNoticeBoxDefaults[4];
        box->boxY = gNoticeBoxDefaults[5];
        box->boxWidth = gNoticeBoxDefaults[6];
        box->boxHeight = gNoticeBoxDefaults[7];
    } else {
        box->boxX = gNoticeBoxDefaults[0];
        box->boxY = gNoticeBoxDefaults[1];
        box->boxWidth = gNoticeBoxDefaults[2];
        box->boxHeight = gNoticeBoxDefaults[3];
    }
    box->boxWidth = njStringLayoutAll((NjString *) box->textRecord) + 32;
    box->boxX = (512 - box->boxWidth) / 2;
    box->boxHeight = 22 * box->lineCount + 26;
    box->boxY = (448 - box->boxHeight) / 2;
    njPlaneSetOffset(&box->plane0, box->boxX, box->boxY);
    njPlaneSetOffset(&box->plane1, (box->boxX + 4), (box->boxY + 4));
    njStringSetPosition((NjString *) box->textRecord, (box->boxX + 17),
                        (box->boxY + 24));
    njPlaneSetSize(&box->plane0, box->boxWidth, box->boxHeight);
    njPlaneSetSize(&box->plane1, (box->boxWidth - 7), 18.0f);
}

typedef struct KeyGuidePair {
    s32 button;
    s32 text;
} KeyGuidePair;

typedef struct KeyGuideTable {
    u8 unk_00[0x10];
    KeyGuidePair pairs[11];
} KeyGuideTable;

/* The Database screen state embeds the Database context gDatabaseContextBlock at offset 0x70 (databaseScreenInit). */
#define offsetof(type, field) ((u32) &((type *) 0)->field)

typedef struct DatabaseScreenState {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    const char *helpBarText;    /* 0x0C */
    u8 unk_10[0x58];
    void (*update)(void);  /* 0x68 */
    void (*draw)(void);   /* 0x6C */
    u8 databaseContext[0x458];     /* 0x70 */
    s32 unk_4C8;
    s32 unk_4CC;
    s32 unk_4D0;
    u8 unk_4D4[0x38];
    s32 enabled;                /* 0x50C */
} DatabaseScreenState;

#define gDatabaseScreenState (*(DatabaseScreenState *) ((void *) gDatabaseContextBlock - offsetof(DatabaseScreenState, databaseContext)))
/* The key guide table at gDatabaseScreenStateBlock + 0x10 (databaseKeyGuideInit); each function declares it as an unsized extern. */
#define gKeyGuideTable (*(KeyGuideTable *) gDatabaseScreenStateBlock)

/* The menu pad snapshot returned by menuPadGet; the repeated word (+0x04) bits 0x20 (circle) and 0x40 (cross)
   select the state change. */
typedef struct MenuPadView {
    s32 unk_00;
    u16 repeated;
} MenuPadView;

/* Stores newTitle as the title of the notice box when it is nonzero; a zero value keeps the stored title. */
void noticeBoxSetTitle(NoticeBox *box, s32 newTitle) {
    if (newTitle != 0) {
        box->title = newTitle;
    }
}

void xglFontFlush(void);
void fontQueueColorState(s32 mask);
void xglFontBindAtlas(void);
s32 xglFontDrawRightAlignedHalfCell(s32 baseX, s32 baseY, s32 glyphKind, s32 glyphIndex);
void njPlaneDrawBoxBlend(NjPlane *plane, s32 a1, s32 a2, s32 a3);
void njPlaneSubmitGsRecords(NjPlane *plane);
void njStringDraw(void *string);
void xglDirectQueueLineFlat(u64 start, u64 end, u64 color);
void noticeBoxDraw(NoticeBox *box);

/* Draws a notice box: the two planes, one rule per body line (lineCount rows, 22 px apart), the title and the body text. */
void noticeBoxDraw(NoticeBox *box) {
    DoublewordVector4 barStart;
    DoublewordVector4 barEnd;
    f32 rowScreenY;
    s32 rowsDrawn;
    s32 rowOffset;
    s32 boxY;
    s32 fontCellY;

    xglFontFlush();
    rowsDrawn = 0;
    njPlaneDrawBoxBlend(&box->plane0, 34, 0x734F4240, 0);
    njPlaneSubmitGsRecords(&box->plane1);
    barStart.vector.x = (box->boxX + 4);
    barEnd.vector.x = (box->boxX + 4) + (f32) box->boxWidth - 8.0f;
    if (box->lineCount > 0) {
        rowOffset = 0;
        do {
            rowScreenY = box->boxY + rowOffset + 24;
            rowsDrawn++;
            rowOffset += 22;
            barEnd.vector.y = rowScreenY;
            barStart.vector.y = rowScreenY;
            xglDirectQueueLineFlat(barStart.words[0], barEnd.words[0], 0x8078635F);
        } while (rowsDrawn < box->lineCount);
    }
    fontQueueColorState(0x80562E2D);
    boxY = box->boxY;
    fontCellY = boxY << 4;
    xglFontBindAtlas();
    fontCellY = (fontCellY + 29288) & 0xFFF8;
    xglFontDrawRightAlignedHalfCell(32760, fontCellY, box->title, 16);
    njStringDraw(&box->textRecord);
}

char *strcpy(char *, const char *);
s32 databaseTextGet(s32);
void strcat(char *, s32);

/* Copies labelText into labelBuffer, then appends Database text 53 + index with strcat.
   index is clamped to 4; a negative one copies only. */
void databaseLabelBuild(char *labelBuffer, const char *labelText, s32 index) {
    if (index >= 5) {
        index = 4;
    }
    strcpy(labelBuffer, labelText);
    if (index < 0) {
        return;
    }
    strcat(labelBuffer, databaseTextGet(index + 53));
}

void *memset(void *, s32, s32);

/* Clears the 0x200-byte Database entry flag table gDatabaseEntryFlags. */
void databaseEntryFlagsClear(void) {
    extern u8 gDatabaseEntryFlags[];
    memset(&gDatabaseEntryFlags, 0, 0x200);
}

static s32 gDatabaseScreenEnabled[1613];

/* Returns nonzero when gDatabaseScreenEnabled[0] (the `enabled` word of the screen state, cleared when circle or cross leaves the top choice) is set. */
s32 databaseTopChoiceShown(void) {
    return gDatabaseScreenEnabled[0] != 0;
}

/* Returns 0. */
s32 databaseReturnFalse(void) {
    return 0;
}

/* Empty function: no body, nothing to do. */
void databaseNoop(void) {

}

typedef struct DatabaseEntryRef {
    s16 bank;
    s16 record;
} DatabaseEntryRef;

typedef struct DatabaseEntryTable {
    u8 unmodeled_00[0x7C];
    s32 entryCount;
    u8 unmodeled_80[0x508];
    DatabaseEntryRef entries[1];
} DatabaseEntryTable;

typedef struct DatabaseRecord {
    u8 unmodeled_00[0x3C];
    s32 baseThreshold;
    s32 midThreshold;
    s32 highThreshold;
    u8 unmodeled_48[0x88];
} DatabaseRecord;

s32 databaseRecordLoad(DatabaseRecord *record, s32 bank, s32 recordNumber);
extern s32 gDatabaseScreenStateBlock[];
s32 storyProgressOrClearGet(void);

#define gDatabaseEntryTable (*(DatabaseEntryTable *) gDatabaseScreenStateBlock)

/* Refreshes the flag bytes gDatabaseEntryFlags[1..entryCount] from the story progress and each entry's thresholds: at the high
   or mid threshold it sets 0x8 or 0x4 (and 0x1), at the base it sets 0x2, and an entry without a record clears its byte.
   This is the threshold refresh that nothing calls. */
void databaseEntryFlagsRefresh(void) {
    extern u8 gDatabaseEntryFlags[];
    DatabaseRecord record;
    s32 progress;
    s32 entryNumber;

    progress = storyProgressOrClearGet();
    for (entryNumber = 1; entryNumber < gDatabaseEntryTable.entryCount + 1; entryNumber++) {
        if (databaseRecordLoad(&record, gDatabaseEntryTable.entries[entryNumber].bank, gDatabaseEntryTable.entries[entryNumber].record) != 0) {
            if (record.baseThreshold >= 0) {
                if (record.highThreshold > 0 && progress >= record.highThreshold) {
                    s32 entryFlags = gDatabaseEntryFlags[entryNumber] | 8;
                    gDatabaseEntryFlags[entryNumber] = entryFlags;
                    if (!(entryFlags & 1)) {
                        gDatabaseEntryFlags[entryNumber] = entryFlags | 1;
                    }
                } else if (record.midThreshold > 0 && progress >= record.midThreshold) {
                    s32 entryFlags = gDatabaseEntryFlags[entryNumber] | 4;
                    gDatabaseEntryFlags[entryNumber] = entryFlags;
                    if (!(entryFlags & 1)) {
                        gDatabaseEntryFlags[entryNumber] = entryFlags | 1;
                    }
                } else if (!(progress < record.baseThreshold)) {
                    s32 entryFlags = gDatabaseEntryFlags[entryNumber];
                    if (!(entryFlags & 2)) {
                        if (!(entryFlags & 1)) {
                            gDatabaseEntryFlags[entryNumber] = entryFlags | 1;
                        }
                    }
                    gDatabaseEntryFlags[entryNumber] |= 2;
                }
            }
        } else {
            gDatabaseEntryFlags[entryNumber] = 0;
        }
    }
}

void databaseKeyGuideInit(void);
void menuPadReset(void);
s32 databaseContextClear();
s32 databaseTextLoad();
s32 databaseDataAlloc();
s32 jpegBuffersAlloc();
void sineWavesReset(void);
void xglPadSetRepeat(int port, unsigned short mask, int delay, int interval);

/* Database screen init: sets the pad repeat, resets the menu pad and the buffers, clears the state words, fills the key
   guide table (databaseKeyGuideInit) and opens the top choice (databaseTopChoiceEnter). */
void databaseScreenInit(void)
{
    extern s32 gDatabaseContextBlock[];
    extern s32 databaseTopChoiceEnter();
    DatabaseScreenState *screen;
    xglPadSetRepeat(0, 0xF00C, 0xA, 3);
    menuPadReset();
    jpegBuffersAlloc();
    databaseTextLoad();
    databaseDataAlloc();
    screen = &gDatabaseScreenState;
    databaseContextClear(gDatabaseContextBlock);
    sineWavesReset();
    screen->unk_4C8 = 0;
    screen->unk_00 = 0;
    screen->unk_04 = 0;
    screen->unk_08 = 0;
    /* kept: the do-while(0) keeps the unk_4D0 store where the match needs it. */
    do { screen->unk_4D0 = 0; } while (0);
    screen->unk_4CC = 0;
    databaseKeyGuideInit();
    databaseTopChoiceEnter();
}

s32 messageTextGet(s32);

/* Fills the 11 entries of the key guide table with a button mask and a text. Texts come from the Database text table
   (databaseTextGet), entry 9 from messageTextGet; entries 4, 6 and 10 get no text. */
void databaseKeyGuideInit(void) {
    extern s32 gDatabaseScreenStateBlock[];
    s32 text1;
    s32 text2;
    s32 text3;
    s32 text5;
    s32 text8;
    s32 text9;

    gKeyGuideTable.pairs[0].button = 0x10;
    gKeyGuideTable.pairs[0].text = databaseTextGet(0x1D);
    gKeyGuideTable.pairs[1].button = 0x40;
    text1 = databaseTextGet(0x1C);
    gKeyGuideTable.pairs[2].button = 0x20;
    gKeyGuideTable.pairs[1].text = text1;
    text2 = databaseTextGet(0x1B);
    gKeyGuideTable.pairs[3].button = 8;
    gKeyGuideTable.pairs[2].text = text2;
    text3 = databaseTextGet(0x21);
    gKeyGuideTable.pairs[5].button = 8;
    gKeyGuideTable.pairs[4].button = 4;
    gKeyGuideTable.pairs[3].text = text3;
    gKeyGuideTable.pairs[4].text = 0;
    text5 = databaseTextGet(0x22);
    gKeyGuideTable.pairs[6].button = 4;
    gKeyGuideTable.pairs[7].button = 0x20;
    gKeyGuideTable.pairs[5].text = text5;
    gKeyGuideTable.pairs[6].text = 0;
    gKeyGuideTable.pairs[7].text = databaseTextGet(0x1F);
    gKeyGuideTable.pairs[8].button = 0x80;
    text8 = databaseTextGet(0x1E);
    gKeyGuideTable.pairs[9].button = 2;
    gKeyGuideTable.pairs[8].text = text8;
    text9 = messageTextGet(0x23);
    gKeyGuideTable.pairs[9].text = text9;
    gKeyGuideTable.pairs[10].button = 1;
    gKeyGuideTable.pairs[10].text = 0;
}

s32 databaseDataLoad(s32 *);
s32 databaseBanksRescan(s32 *);

/* Reloads the Database data file (databaseDataLoad) and rescans the banks (databaseBanksRescan) of the context gDatabaseContextBlock.
   Called by databaseCategoryListEnter. */
void databaseDataRefresh(void) {
    extern s32 gDatabaseContextBlock[];
    databaseDataLoad(gDatabaseContextBlock);
    databaseBanksRescan(gDatabaseContextBlock);
}

void menuPadUpdate(void);
void sineWavesAdvance(void);
MenuPadView *menuPadGet();

/* Per-frame update of the Database screen: copies the pad, advances the sine waves, runs the state update callback,
   latches triangle (0x10), R2 (0x2) and L2 (0x1) into the exit request and the two latches, and sets the help bar text. */
void databaseScreenFrame(void) {
    DatabaseScreenState *screen;
    extern s32 gDatabaseScreenStateBlock[];

    menuPadUpdate();
    sineWavesAdvance();
    screen = (DatabaseScreenState *) gDatabaseScreenStateBlock;
    screen->update();
    if (menuPadGet()->repeated & 0x10) {
        screen->unk_00 = 1;
    }
    if (menuPadGet()->repeated & 0x2) {
        screen->unk_04 = 1;
    }
    if (menuPadGet()->repeated & 0x1) {
        screen->unk_08 = 1;
    }
    helpBarTextSet(screen->helpBarText);
}

void databaseNoticeDraw(void);
extern s32 gDatabaseDrawCallback[];

/* Runs the draw callback of the current state (gDatabaseDrawCallback[0]) and, when bit 0x1 of gDatabaseEntryFlags[0] is
   set, draws the completion notice box. */
void databaseScreenDraw(void) {
    extern u8 gDatabaseEntryFlags[];
    extern s32 gDatabaseDrawCallback[];

    ((void (*)(void)) gDatabaseDrawCallback[0])();
    if (((s8 *) &gDatabaseEntryFlags)[0] & 1) {
        databaseNoticeDraw();
    }
}

s32 databaseDataFree();
s32 jpegBuffersFree();

/* Database screen shutdown: frees the jpeg buffers and the data block, then clears the help bar text (helpBarTextSet(0)). */
void databaseScreenShutdown(void) {
    jpegBuffersFree();
    databaseDataFree();
    helpBarTextSet(0);
}

s32 keyGuideClearEntries();

/* Clears the key guide, adds entries 0, 1, 2, 9 and 10 of the key guide table and commits it. Used when the top choice opens. */
void databaseKeyGuideTopChoice(void) {
    extern s32 gDatabaseScreenStateBlock[];

    keyGuideClearEntries();
    keyGuideAddEntry(gKeyGuideTable.pairs[0].button, gKeyGuideTable.pairs[0].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[1].button, gKeyGuideTable.pairs[1].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[2].button, gKeyGuideTable.pairs[2].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[9].button, gKeyGuideTable.pairs[9].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[10].button, gKeyGuideTable.pairs[10].text);
    keyGuideCommit();
}

/* The same screen state with the two callbacks stored as words (databaseCategoryListEnter, databaseEntryListEnter, databaseEntryViewerEnter); kept
   apart from DatabaseScreenState: the field types decide the emitted order of the (s32) callback stores. */
typedef struct DatabaseScreenStateWords {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
    u8 unk_0C[0x5C];
    s32 updateWord;        /* 0x68 */
    s32 drawWord;         /* 0x6C */
    u8 databaseContext[0x458];
    s32 unk_4C8;
    s32 unk_4CC;
    s32 unk_4D0;
} DatabaseScreenStateWords;

#define gDatabaseScreenStateWords (*(DatabaseScreenStateWords *) ((void *) gDatabaseContextBlock - offsetof(DatabaseScreenStateWords, databaseContext)))

void categoryListBindContext(s32 *);
void topChoiceOpen(void);
void topChoiceCursorUpdate(void);
void databaseTopChoiceUpdate(void);
void databaseTopChoiceDraw(void);
s32 gDatabaseContextBlock[52];

/* Opens the top choice (state 1): sets its key guide, binds the context, opens the two-line choice and its cursor, installs
   databaseTopChoiceUpdate and databaseTopChoiceDraw as the update and draw callbacks, and sets enabled. */
void databaseTopChoiceEnter(void) {
    DatabaseScreenState *screen;

    databaseKeyGuideTopChoice();
    categoryListBindContext(gDatabaseContextBlock);
    topChoiceOpen();
    topChoiceCursorUpdate();
    screen = &gDatabaseScreenState;
    screen->update = databaseTopChoiceUpdate;
    screen->draw = databaseTopChoiceDraw;
    screen->enabled = 1;
}

void seVoiceStartDefault(unsigned int soundId);
void categoryListUpdate();
s32 topChoiceCountRead(void);
void categoryListWindowReset(void);
void databaseCategoryListEnter(void);

/* Update callback of the top choice: moves its cursor, then circle (0x20, system sound 2) stores the row as the list mode and opens
   the category list, cross (0x40, system sound 8) sets the exit request; both clear enabled. */
void databaseTopChoiceUpdate(void) {
    MenuPadView *pad;

    topChoiceCursorUpdate();
    gDatabaseScreenStateBlock[3] = databaseTextGet(16);
    pad = menuPadGet();
    if (pad->repeated & 0x20) {
        seVoiceStartDefault(2);
        gDatabaseScreenStateBlock[1931] = topChoiceCountRead();
        databaseCategoryListEnter();
        categoryListWindowReset();
        categoryListUpdate();
        gDatabaseScreenStateBlock[323] = 0;
    } else if (menuPadGet()->repeated & 0x40) {
        seVoiceStartDefault(8);
        gDatabaseScreenStateBlock[0] = 1;
        gDatabaseScreenStateBlock[323] = 0;
    }
}

s32 topChoiceDraw();

/* Draw callback of the top choice: draws its two lines (topChoiceDraw). */
void databaseTopChoiceDraw(void) {
    topChoiceDraw();
}

/* Clears the key guide, adds entries 0 to 2 of the key guide table and commits it. Used when the category list opens. */
void databaseKeyGuideCategoryList(void) {
    extern s32 gDatabaseScreenStateBlock[];

    keyGuideClearEntries();
    keyGuideAddEntry(gKeyGuideTable.pairs[0].button, gKeyGuideTable.pairs[0].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[1].button, gKeyGuideTable.pairs[1].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[2].button, gKeyGuideTable.pairs[2].text);
    keyGuideCommit();
}

void categoryListSetup(void);
void categoryListWindowRestore(void);
void databaseCategoryListUpdate(void);
void databaseCategoryListDraw(void);

/* Opens the category list (state 2): reloads and rescans the data, sets its key guide, binds the context, sets up the list cursor
   and installs databaseCategoryListUpdate and databaseCategoryListDraw as the update and draw callbacks. */
void databaseCategoryListEnter(void) {
    databaseDataRefresh();
    databaseKeyGuideCategoryList();
    categoryListBindContext(gDatabaseContextBlock);
    categoryListSetup();
    categoryListWindowRestore();
    categoryListUpdate();
    gDatabaseScreenStateWords.updateWord = (s32) databaseCategoryListUpdate;
    gDatabaseScreenStateWords.drawWord = (s32) databaseCategoryListDraw;
}

extern s32 gDatabaseHelpText[];
void databaseEntryListEnter();
s32 categoryListHasEntries();

/* Update callback of the category list: refreshes the list, sets the help bar text (Database text 0x10) in gDatabaseHelpText[0], then
   circle (0x20) either clears the notice bit 0x1 of gDatabaseEntryFlags[0] or opens the entry list when the category has entries,
   and cross (0x40) goes back to the top choice. */
void databaseCategoryListUpdate(void) {
    extern u8 gDatabaseEntryFlags[];
    extern void databaseTopChoiceEnter();
    s32 textHandle;
    char noticeMask;

    categoryListUpdate();
    textHandle = databaseTextGet(0x10);
    noticeMask = 1;
    gDatabaseHelpText[0] = textHandle;
    if ((gDatabaseEntryFlags[0]) & noticeMask) {
        if ((menuPadGet()->repeated) & 0x20) {
            seVoiceStartDefault(2);
            gDatabaseEntryFlags[0] &= 0xFE;
        }
    } else if ((menuPadGet()->repeated) & 0x20) {
        seVoiceStartDefault(2);
        if (categoryListHasEntries() != 0) {
            databaseEntryListEnter();
        }
    } else if ((menuPadGet()->repeated) & 0x40) {
        seVoiceStartDefault(8);
        databaseTopChoiceEnter();
    }
}

s32 categoryListDraw();

/* Draw callback of the category list: draws it (categoryListDraw). */
void databaseCategoryListDraw(void) {
    categoryListDraw();
}

/* Clears the key guide, adds entries 0 to 4 of the key guide table and commits it. Used when the entry list opens. */
void databaseKeyGuideEntryList(void) {
    extern s32 gDatabaseScreenStateBlock[];

    keyGuideClearEntries();
    keyGuideAddEntry(gKeyGuideTable.pairs[0].button, gKeyGuideTable.pairs[0].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[1].button, gKeyGuideTable.pairs[1].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[2].button, gKeyGuideTable.pairs[2].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[3].button, gKeyGuideTable.pairs[3].text);
    keyGuideAddEntry(gKeyGuideTable.pairs[4].button, gKeyGuideTable.pairs[4].text);
    keyGuideCommit();
}

void dbEntryListContextSet(s32);
void dbEntryListInit(void);
void dbEntryListRefresh(void);
void dbEntryListUpdate(void);
void databaseEntryListUpdate(void);
void databaseEntryListDraw(void);

/* Opens the entry list (state 3): sets its key guide, binds the context to the list, builds and refreshes it and installs
   databaseEntryListUpdate and databaseEntryListDraw as the update and draw callbacks. */
void databaseEntryListEnter(void) {
    databaseKeyGuideEntryList();
    dbEntryListContextSet((s32) gDatabaseContextBlock);
    dbEntryListInit();
    dbEntryListRefresh();
    dbEntryListUpdate();
    gDatabaseScreenStateWords.updateWord = (s32) databaseEntryListUpdate;
    gDatabaseScreenStateWords.drawWord = (s32) databaseEntryListDraw;
}

void databaseEntryViewerEnter(void);

/* Update callback of the entry list: runs the list, copies the help bar text, circle (0x20) opens the entry viewer and cross
   (0x40) goes back to the category list. */
void databaseEntryListUpdate(void) {
    dbEntryListUpdate();
    gDatabaseScreenStateBlock[3] = gDatabaseScreenStateBlock[321];
    if (menuPadGet()->repeated & 0x20) {
        seVoiceStartDefault(2);
        databaseEntryViewerEnter();
    } else if (menuPadGet()->repeated & 0x40) {
        seVoiceStartDefault(8);
        databaseCategoryListEnter();
    }
    /* kept: the trailing status test is part of the emitted code (a plain call does not match). */
    if (menuPadGet()) {
        return;
    }
}

s32 dbEntryListDraw();

/* Draw callback of the entry list: draws it (dbEntryListDraw). */
void databaseEntryListDraw(void) {
    dbEntryListDraw();
}

void panelStateWordSet(s32);
void panelStateReset(void);
void dbEntryViewerRefresh(void);
void dbEntryViewerUpdate(void);
void databaseEntryViewerUpdate(void);
void databaseEntryViewerDraw(void);

/* Opens the entry viewer (state 4): binds the context to the viewer, resets and refreshes it and installs
   databaseEntryViewerUpdate and databaseEntryViewerDraw as the update and draw callbacks. */
void databaseEntryViewerEnter(void) {
    panelStateWordSet((s32) gDatabaseContextBlock);
    panelStateReset();
    dbEntryViewerRefresh();
    dbEntryViewerUpdate();
    gDatabaseScreenStateWords.updateWord = (s32) databaseEntryViewerUpdate;
    gDatabaseScreenStateWords.drawWord = (s32) databaseEntryViewerDraw;
}

void databaseEntryListEnter(void);
s32 panelStatusByteGet(void);
s32 dbEntryViewerFollowLink(void);

/* Update callback of the entry viewer: when the viewer reports status 1 and a page may follow, circle (0x20) turns the page
   (system sound 2) or is refused (system sound 3); cross (0x40) goes back to the entry list. */
void databaseEntryViewerUpdate(void) {
    s32 pageMayFollow;

    pageMayFollow = 0;
    dbEntryViewerUpdate();
    gDatabaseScreenStateBlock[3] = gDatabaseScreenStateBlock[321];
    if (panelStatusByteGet() == 1) {
        if (gDatabaseScreenStateBlock[1931] != 0 || gDatabaseScreenStateBlock[303] != 8) {
            pageMayFollow = 1;
        }
    }
    if (menuPadGet()->repeated & 0x20) {
        if (pageMayFollow != 0) {
            if (dbEntryViewerFollowLink() != 0) {
                seVoiceStartDefault(2);
                dbEntryViewerRefresh();
                dbEntryViewerUpdate();
            } else {
                seVoiceStartDefault(3);
            }
        }
    } else if (menuPadGet()->repeated & 0x40) {
        seVoiceStartDefault(8);
        databaseEntryListEnter();
    }
    /* kept: the trailing status test is part of the emitted code (a plain call does not match). */
    if (menuPadGet()) {
        return;
    }
}

s32 panelDrawKeepFontColor();

/* Draw callback of the entry viewer: draws it with its font colour kept (panelDrawKeepFontColor). */
void databaseEntryViewerDraw(void) {
    panelDrawKeepFontColor();
}

/* Returns the exit request (word 0 of the screen state): set by triangle in any state and by cross on the top choice. */
s32 databaseExitRequested(void) {
    extern s32 gDatabaseScreenStateBlock[];
    return gDatabaseScreenStateBlock[0] != 0;
}

extern s32 gDatabaseR2Latch[];

/* Returns nonzero when the R2 latch (gDatabaseR2Latch[0]) is set. No caller. */
s32 databaseR2Latched(void) {
    return gDatabaseR2Latch[0] != 0;
}

extern s32 gDatabaseL2Latch[];

/* Returns nonzero when the L2 latch (gDatabaseL2Latch[0]) is set. No caller. */
s32 databaseL2Latched(void) {
    return gDatabaseL2Latch[0] != 0;
}

void noticeBoxSetTitle(NoticeBox *box, s32 newTitle);

/* Builds and draws the completion notice box: init, title = Database text 0x31, body = Database text 0x32 laid out and drawn.
   Called by databaseScreenDraw. */
void databaseNoticeDraw(void) {
    NoticeBox box;
    s32 titleText;
    s32 body;

    noticeBoxInit(&box);
    titleText = databaseTextGet(0x31);
    noticeBoxSetTitle(&box, titleText);
    body = databaseTextGet(0x32);
    noticeBoxLayout(&box, body);
    noticeBoxDraw(&box);
}

/* .bss, autobss: the uninitialized data of this file, in address order. */
extern s32 gDatabaseR2Latch[];
extern s32 gDatabaseL2Latch[];
u32 gDatabaseScreenTail[243];

unsigned int gNoticeBoxDefaults[8] = {
    65, 195, 385, 56, 65, 185, 385, 77
};

s32 gDatabaseHelpText[25];

/* .bss, autobss: the uninitialized data of this file, in address order. */
s32 gDatabaseScreenStateBlock[3];
