#include "common.h"
#include "main/ee_stdarg.h"
#include "main/xgl_pad.h"
#include "main/xgl_render.h"

typedef struct DebugTestEntry {
    const char *title;
    void (*start)(void);
    int (*update)(void);
    void (*finish)(void);
} DebugTestEntry;

typedef struct DebugTestMenu {
    DebugTestEntry entries[1];
} DebugTestMenu;

extern const void *const gEffectTestMenuRows[8];
extern const char kEffectTestNowLoadingText[];
extern const char gEffectTestMenuHeaderText[];
extern const char gEffectTestMenuExitHintText[];
extern char gChannelTableCursorMarkText[];
extern PadRecord PadData;
extern s32 gChannelTableEnabled;
void xglSleep(void);
void xglRenderClearFrame(void);
void xglRenderIoBegin(void);
void channelTableDebugPrintf(int x, int y, const char *format, ...);
void channelTableDebugPrintfUnconditional(int x, int y, const char *format, ...);

/* Effect-test menu: the pad selects an entry (gEffectTestMenuRows rows of four words), the entry's start handler
   runs on pressed 0x20 and its update handler runs every frame until it returns zero. */
#define MENU_ROW(i) (((const DebugTestEntry *) gEffectTestMenuRows)[i])

// Effect-test menu loop: pad bits 0x1000/0x4000 move the selection, pressed 0x20 starts the selected row (MENU_ROW),
// its update runs each frame until it returns 0; pressed 0x40 returns.
void effectTestMenuRun(void) {
    const DebugTestEntry *menuEntries = (const DebugTestEntry *) gEffectTestMenuRows;
    int (*const *rowUpdates)(void);
    int (*const *runRowUpdates)(void);
    void (*const *startHandler)(void);
    int selected = 0;
    int isRunning = 0;
    int i;

    xglRenderClearFrame();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0x40;
    gEnvFlags.color.blue = 0x80;
    gEnvFlags.color.alpha = 0;
    xglRenderIoBegin();
    while (1) {
        if (isRunning == 0) {
            if (PadData.repeated & 0x1000) {
                selected--;
                if (selected < 0) {
                    selected++;
                }
            }
            rowUpdates = &menuEntries[0].update;
            if (PadData.repeated & 0x4000) {
                selected++;
                if (rowUpdates[selected * 4] == 0) {
                    selected--;
                }
            }
            if (PadData.pressed & 0x20) {
                startHandler = &MENU_ROW(selected).start;
                if (*startHandler != 0) {
                    channelTableDebugPrintfUnconditional(170, 210, kEffectTestNowLoadingText);
                    xglSleep();
                    xglSleep();
                    (*startHandler)();
                }
                isRunning = 1;
            }
            channelTableDebugPrintfUnconditional(15, 15, gEffectTestMenuHeaderText);
            channelTableDebugPrintfUnconditional(20, selected * 8 + 38, gChannelTableCursorMarkText);
            channelTableDebugPrintfUnconditional(5, 215, gEffectTestMenuExitHintText);
            if (menuEntries->update != 0) {
                i = 0;
                do {
                    channelTableDebugPrintf(30, i * 8 + 38, MENU_ROW(i).title);
                    i++;
                } while (MENU_ROW(i).update != 0);
            }
            if (PadData.pressed & 0x40) {
                return;
            }
        } else {
            const DebugTestMenu *runMenu = (const DebugTestMenu *) gEffectTestMenuRows;
            runRowUpdates = &menuEntries[0].update;
            if (runRowUpdates[selected * 4] != 0) {
                if (runRowUpdates[selected * 4]() == 0) {
                    if (runMenu->entries[selected].finish != 0) {
                        runMenu->entries[selected].finish();
                    }
                    gChannelTableEnabled = 1;
                    gEnvFlags.color.green = 0x40;
                    gEnvFlags.color.blue = 0x80;
                    gEnvFlags.color.red = 0;
                    gEnvFlags.color.alpha = 0;
                    isRunning = 0;
                }
            }
        }
        xglSleep();
    }
}

typedef struct DebugTextPrefix {
    char prefixBytes[14];
} DebugTextPrefix;

typedef int s32;

extern const unsigned int channelTableDebugPrefix[4];
int vsprintf(char *buffer, const char *format, va_list formatArgs);
void xglFontDebugPrintf(s32 x, s32 y, const char *text);
void *memset();

/* Debug text at (x, y) while the channel tables are enabled. The 13-byte control prefix from
   channelTableDebugPrefix starts the line; the formatted text is written from byte 13. */
void channelTableDebugPrintf(s32 x, s32 y, const char *format, ...) {
    va_list formatArgs;
    char lineText[0x100];

    va_start(formatArgs, format);
    if (gChannelTableEnabled != 0) {
        *(DebugTextPrefix *) lineText = *(const DebugTextPrefix *) channelTableDebugPrefix;
        memset(&lineText[14], 0, 0xF2);
        vsprintf(&lineText[13], format, formatArgs);
        xglFontDebugPrintf(x, y, lineText);
    }
}

void *memcpy();

/* Debug text at (x, y) while the channel tables are enabled: prefixLength bytes of prefix,
   then the formatted text. */
void channelTableDebugPrintfPrefixed(const char *prefix, s32 prefixLength, s32 x, s32 y, const char *format, ...) {
    va_list formatArgs;
    char lineText[0x100];

    if (gChannelTableEnabled != 0) {
        va_start(formatArgs, format);
        memcpy(lineText, prefix, prefixLength);
        vsprintf(&lineText[prefixLength], format, formatArgs);
        xglFontDebugPrintf(x, y, lineText);
    }
}

/* Same line as channelTableDebugPrintf printed unconditionally (no channel-table enable check). */
void channelTableDebugPrintfUnconditional(s32 x, s32 y, const char *format, ...) {
    va_list formatArgs;
    char lineText[0x100];

    *(DebugTextPrefix *) lineText = *(const DebugTextPrefix *) channelTableDebugPrefix;
    memset(&lineText[14], 0, 0xF2);
    va_start(formatArgs, format);
    vsprintf(&lineText[13], format, formatArgs);
    xglFontDebugPrintf(x, y, lineText);
}

/* A table of the selected slot seen as the root array element: the records base word at +4 and the cursor at +8
 * (the word at +8 is the cursor, not a count). */
typedef struct ChannelTable {
    unsigned char unmodeled_00[4];
    s32 recordBase;                           /* +0x04 */
    s32 cursorIndex;                          /* +0x08 */
} ChannelTable;

typedef struct ChannelRecord {
    s32 name;  /* +0x00 */
    s32 typedValue; /* +0x04 */
    unsigned char unmodeled_08[0x84 - 0x08];
    s32 displayType;         /* +0x84 */
    s32 visible;             /* +0x88 */
    void (*fn8C)(void);      /* +0x8C */
    void (*fn90)(void);      /* +0x90 */
    void (*fn94)(void);      /* +0x94 */
    void (*fn98)(void);      /* +0x98 */
    ChannelTable *childTable; /* +0x9C */
} ChannelRecord;

/* Byte stride of one ChannelRecord inside a table. */
#define CHANNEL_RECORD_SIZE 0xA0

/* The 0x134-byte table at gChannelTableSetStorage: ten slot pointers, the selected slot at +0x28 and a ready flag at +0x2C. */
typedef struct ChannelTableSet {
    void *channelTables[10];                     /* +0x00: slot[0] also receives the index given to channelTableBegin */
    s32 selected;                       /* +0x28 */
    s32 ready;                          /* +0x2C */
    unsigned char unmodeled_30[0x130 - 0x30];
    ChannelRecord *drawnRecord;         /* +0x130 */
} ChannelTableSet;

/* Sets the flag that gates the channel-table debug text (channelTableDebugPrintf and its prefixed form). */
void channelTableEnabledSet(s32 enabled) {
    gChannelTableEnabled = enabled;
}

/* Turns the channel-table debug text on. */
void channelTableEnable(void) {
    gChannelTableEnabled = 1;
}

/* Turns the channel-table debug text off. */
void channelTableDisable(void) {
    gChannelTableEnabled = 0;
}

extern unsigned char gChannelTableSetStorage[];

#define gChannelTableSet (*(ChannelTableSet *) gChannelTableSetStorage)

/* The root (page) pointer in the selected slot of gChannelTableSet. */
void *channelTableSelectedRootGet(void) {
    return gChannelTableSet.channelTables[gChannelTableSet.selected];
}

/* Address of the record under the cursor of the selected table: recordBase plus cursorIndex records of 0xA0 bytes. */
s32 channelTableSelectedRecordGet(void) {
    ChannelTable *selectedTable;

    selectedTable = gChannelTableSet.channelTables[gChannelTableSet.selected];
    return selectedTable->recordBase + selectedTable->cursorIndex * CHANNEL_RECORD_SIZE;
}

extern s32 gChannelTableDrawnRecord[];

/* The record being drawn: the word at +0x130 of the channel table set (the word after its 304 bytes of storage). */
s32 channelTableDrawnRecordGet(void) {
    return gChannelTableDrawnRecord[0];
}

typedef struct ChannelRoot {
    s32 active;            /* +0x00 */
    ChannelRecord *levelRecords; /* +0x04 */
    s32 cursorIndex;           /* +0x08 */
    s32 levelRecordCount;  /* +0x0C */
} ChannelRoot;

/* kept: the void * levelRecords view decides the emitted order in channelTableResetRecords (see ChannelRoot). */
typedef struct ChannelRootRaw {
    s32 active;
    void *levelRecords;
    s32 cursorIndex;
    s32 levelRecordCount;
} ChannelRootRaw;

/* Walks the root array at rootArrayAddress (ends at active == 0). Each root with records gets its
   record count and cursor reset; a record that links to a nested table walks that table first. */
void channelTableResetRecords(s32 rootArrayAddress);

void channelTableResetRecords(s32 rootArrayAddress) {
    ChannelRoot *root;
    s32 recordPosition;
    ChannelRecord *recordArray;

    if (((ChannelRoot *) rootArrayAddress)->active == 0) {
        return;
    }
    root = (ChannelRoot *) rootArrayAddress;
    do {
        if (root->levelRecords != 0) {
            recordPosition = 0;
            if (root->levelRecords[0].name != 0) {
                do {
                    recordArray = (ChannelRecord *) ((ChannelRootRaw *) root)->levelRecords;
                    if (recordArray[recordPosition].childTable != 0) {
                        channelTableResetRecords((s32) recordArray[recordPosition].childTable);
                        recordArray = root->levelRecords;
                    }
                    recordPosition++;
                } while (recordArray[recordPosition].name != 0);
            }
            root->levelRecordCount = recordPosition;
            root->cursorIndex = 0;
        }
        root++;
    } while (root->active != 0);
}

/* Clears gChannelTableSet, makes tableId the first slot (also the selected one), marks the set ready and resets
   the records of that root array. */
void channelTableBegin(s32 tableId) {
    memset(&gChannelTableSet, 0, sizeof(ChannelTableSet));
    gChannelTableSet.channelTables[0] = (void *) tableId;
    gChannelTableSet.ready = 1;
    gChannelTableSet.selected = 0;
    channelTableResetRecords(tableId);
}

/* Descends into the table linked from the selected table's terminator record, when that table has
   records: it becomes the next slot and is selected. */
void channelTableEnterChild(void) {
    s32 selectedSlot = gChannelTableSet.selected;
    ChannelTable *selectedTable = gChannelTableSet.channelTables[selectedSlot];
    ChannelRecord *terminatorRecord;
    ChannelTable *childTable;
    s32 cursorIndex;

    cursorIndex = selectedTable->cursorIndex;
    if (selectedTable->recordBase == 0) {
        return;
    }
    if (((ChannelRecord *) selectedTable->recordBase)->name == 0) {
        return;
    }
    terminatorRecord = (ChannelRecord *) (cursorIndex * CHANNEL_RECORD_SIZE + selectedTable->recordBase);
    childTable = terminatorRecord->childTable;
    if (childTable == 0) {
        return;
    }
    if (childTable->recordBase == 0) {
        return;
    }
    gChannelTableSet.channelTables[selectedSlot + 1] = childTable;
    gChannelTableSet.selected = selectedSlot + 1;
}

extern char channelTableFormatName[];
extern char gChannelTableCircleMarkText[];
extern const unsigned int channelTableMenuPrefix[6];
extern const char channelTableFormatTwoStrings[8];
extern const char channelTableFormatHex[8];
extern const char channelTableFormatFloat[8];
extern const char channelTableLabelOn[8];
extern const char channelTableLabelOff[8];
extern const char channelTableFormatInt[8];

/* Channel table menu, run once per frame: the pad moves the cursor and runs the record handlers,
   then every table level and record is drawn. PadData.repeated: 0x40 backs out of the top level,
   0x1000 and 0x4000 move the cursor up and down, 0x20 / 0x2000 / 0x8000 run fn90 / fn98 / fn94. */
void channelTableMenuUpdate(void) {
    ChannelRoot *activeRoot;
    ChannelRecord *drawRecord;
    s32 menuLevel;
    s32 recordPosition;
    s32 drawX;
    s32 drawY;
    s32 scanIndex;
    s32 wrappedIndex;
    s32 levelRecordTotal;
    ChannelTableSet *channelTableSet = &gChannelTableSet;
    extern char gChannelTableNoHandlerMarkText[];

    for (menuLevel = 0; menuLevel <= channelTableSet->selected; menuLevel++) {
        drawX = menuLevel * 8 + 5;
        drawY = menuLevel * 6 + 5;
        channelTableDebugPrintfPrefixed((const char *) channelTableMenuPrefix, 17, drawX, drawY, channelTableFormatName,
                      ((ChannelRoot *) channelTableSet->channelTables[menuLevel])->active);
    }
    menuLevel--;
    activeRoot = (ChannelRoot *) channelTableSet->channelTables[menuLevel];
    if ((PadData.repeated & 0x40) != 0) {
        if (menuLevel != 0) {
            channelTableSet->channelTables[menuLevel] = 0;
            channelTableSet->selected--;
        }
    }
    if (activeRoot->levelRecords == 0) {
        return;
    }
    if (gChannelTableSet.ready != 0) {
        if (activeRoot->levelRecordCount != 0) {
            levelRecordTotal = activeRoot->levelRecordCount;
            if ((PadData.repeated & 0x1000) != 0) {
                scanIndex = activeRoot->cursorIndex;
                do {
                    wrappedIndex = levelRecordTotal - 1;
                    if (scanIndex - 1 >= 0) {
                        wrappedIndex = scanIndex - 1;
                    }
                    activeRoot->cursorIndex = wrappedIndex;
                    scanIndex = wrappedIndex;
                } while (activeRoot->levelRecords[scanIndex].visible == 0);
            }
            if ((PadData.repeated & 0x4000) != 0) {
                do {
                    activeRoot->cursorIndex = activeRoot->cursorIndex + 1;
                    if (activeRoot->cursorIndex > activeRoot->levelRecordCount - 1) {
                        activeRoot->cursorIndex = 0;
                    }
                } while (activeRoot->levelRecords[activeRoot->cursorIndex].visible == 0);
            }
        }
    }
    if ((PadData.repeated & 0x20) != 0) {
        if (activeRoot->levelRecords[activeRoot->cursorIndex].fn90 != 0) {
            activeRoot->levelRecords[activeRoot->cursorIndex].fn90();
        }
    }
    if ((PadData.repeated & 0x2000) != 0) {
        if (activeRoot->levelRecords[activeRoot->cursorIndex].fn98 != 0) {
            activeRoot->levelRecords[activeRoot->cursorIndex].fn98();
        }
    }
    if ((PadData.repeated & 0x8000) != 0) {
        if (activeRoot->levelRecords[activeRoot->cursorIndex].fn94 != 0) {
            activeRoot->levelRecords[activeRoot->cursorIndex].fn94();
        }
    }
    for (recordPosition = 0; recordPosition < activeRoot->levelRecordCount; recordPosition++) {
        drawRecord = &activeRoot->levelRecords[recordPosition];
        channelTableSet->drawnRecord = drawRecord;
        drawX = menuLevel * 8 + 13;
        drawY = (menuLevel + recordPosition) * 6 + 11;
        if (activeRoot->levelRecords[recordPosition].fn8C != 0) {
            activeRoot->levelRecords[recordPosition].fn8C();
            channelTableDebugPrintf(drawX, drawY, channelTableFormatTwoStrings, activeRoot->levelRecords[recordPosition].name,
                          (const char *) channelTableSet->unmodeled_30);
        } else {
            switch (activeRoot->levelRecords[recordPosition].displayType) {
            case 1:
                channelTableDebugPrintf(drawX, drawY, channelTableFormatHex, activeRoot->levelRecords[recordPosition].name, activeRoot->levelRecords[recordPosition].typedValue);
                break;
            case 2:
                channelTableDebugPrintf(drawX, drawY, channelTableFormatFloat, activeRoot->levelRecords[recordPosition].name,
                              (double) *(float *) &activeRoot->levelRecords[recordPosition].typedValue);
                break;
            case 3:
                channelTableDebugPrintf(drawX, drawY, channelTableFormatTwoStrings, activeRoot->levelRecords[recordPosition].name,
                              activeRoot->levelRecords[recordPosition].typedValue != 0 ? channelTableLabelOn : channelTableLabelOff);
                break;
            case 0:
                channelTableDebugPrintf(drawX, drawY, channelTableFormatInt, activeRoot->levelRecords[recordPosition].name, activeRoot->levelRecords[recordPosition].typedValue);
                break;
            case 4:
                channelTableDebugPrintf(drawX, drawY, channelTableFormatTwoStrings, activeRoot->levelRecords[recordPosition].name,
                              (const char *) &activeRoot->levelRecords[recordPosition].typedValue);
                break;
            case 5:
                channelTableDebugPrintf(drawX, drawY, channelTableFormatName, activeRoot->levelRecords[recordPosition].name);
                break;
            }
        }
    }
    if (activeRoot->levelRecordCount == 0) {
        return;
    }
    drawX = menuLevel * 8 + 5;
    drawY = (menuLevel + activeRoot->cursorIndex) * 6 + 11;
    {
        const char *prefix = (const char *) channelTableMenuPrefix;
        ChannelRecord *selectedRecord = &activeRoot->levelRecords[activeRoot->cursorIndex];
        char *format;
        if (selectedRecord->childTable != 0) {
            if (selectedRecord->childTable->recordBase != 0) {
                format = gChannelTableCircleMarkText;
            } else {
                format = gChannelTableNoHandlerMarkText;
            }
        } else {
            if (selectedRecord->fn90 != 0) {
                format = gChannelTableCircleMarkText;
            } else {
                format = gChannelTableNoHandlerMarkText;
            }
        }
        channelTableDebugPrintfPrefixed(prefix, 17, drawX, drawY, format);
    }
}

/* Toggles the typed value word of the selected table terminator record between 0 and 1. */
void channelTableToggleTerminator(void) {
    ChannelTable *selectedTable = gChannelTableSet.channelTables[gChannelTableSet.selected];
    ChannelRecord *terminatorRecord =
        (ChannelRecord *) (selectedTable->cursorIndex * CHANNEL_RECORD_SIZE + selectedTable->recordBase);

    terminatorRecord->typedValue = terminatorRecord->typedValue == 0;
}

unsigned char gChannelTableSetStorage[304] = { 0 };

s32 gChannelTableDrawnRecord[2] = { 0 };

s32 gChannelTableEnabled = 1;

s32 gEffectTestMenuEndTitle = 0;

/* JP: ＞
 * EN: Cursor mark (menu pointer) */
char gChannelTableCursorMarkText[4] = "\xa1\xe4";

char channelTableFormatName[4] = "%s";

/* JP: ○
 * EN: Circle mark */
char gChannelTableCircleMarkText[4] = "\xa1\xfb";

s32 gChannelTableNoHandlerMarkText = 0xDCA1;

s32 gChannelTableStateWord = 0;

s32 gChannelTableLimitWord = 0x11;

const unsigned int channelTableMenuPrefix[6] = { 0x0C0A0A12, 0x0DADAD00, 0x01010E03, 0x19000000, 2, 0 };

extern const char gEffectTestMenuTitleText[];
void effectTestInit();
void effectTestUpdate();
void effectTestReleaseActors();

/* Effect-test menu rows read by effectTestMenuRun, four words each: title, start, update, finish. The second row has
 * a zero update handler, which ends the list. */
const void *const gEffectTestMenuRows[8] = {
    gEffectTestMenuTitleText, effectTestInit, effectTestUpdate, effectTestReleaseActors, &gEffectTestMenuEndTitle, 0, 0, 0
};

/* JP:  1. 画面エフェクトテスト
 * EN:  1. Screen effect test */
const char gEffectTestMenuTitleText[32] = " 1. \xb2" "\xe8" "\xcc" "\xcc" "\xa5" "\xa8" "\xa5" "\xd5" "\xa5" "\xa7" "\xa5" "\xaf" "\xa5" "\xc8" "\xa5" "\xc6" "\xa5" "\xb9" "\xa5" "\xc8" "";

const char kEffectTestNowLoadingText[16] = "now loading...";

/* JP: ＴＥＳＴ　ＭＥＮＵ
 * EN: TEST MENU */
const char gEffectTestMenuHeaderText[24] = "\xa3" "\xd4" "\xa3" "\xc5" "\xa3" "\xd3" "\xa3" "\xd4" "\xa1" "\xa1" "\xa3" "\xcd" "\xa3" "\xc5" "\xa3" "\xce" "\xa3" "\xd5" "";

/* JP: ×：ＥＸＩＴ
 * EN: (X): EXIT */
const char gEffectTestMenuExitHintText[16] = "\xa1" "\xdf" "\xa1" "\xa7" "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xc9" "\xa3" "\xd4" "";

const unsigned int channelTableDebugPrefix[4] = {
    0xD0A0A12u, 0x1010E03u, 0x19000000u, 2
};

const char channelTableFormatTwoStrings[8] = "%s%s";

const char channelTableFormatHex[8] = "%s0x%x";

const char channelTableFormatFloat[8] = "%s%f";

/* JP: ＯＮ
 * EN: ON */
const char channelTableLabelOn[8] = "\xa3" "\xcf" "\xa3" "\xce" "";

/* JP: ＯＦＦ
 * EN: OFF */
const char channelTableLabelOff[8] = "\xa3" "\xcf" "\xa3" "\xc6" "\xa3" "\xc6" "";

const char channelTableFormatInt[8] = "%s%d";

const unsigned int gChannelTableMenuPrefixWords[6] = {
    0xC0A0A12u, 0xDADAD00u, 0x1010E03u, 0x19000000u, 2, 0
};
