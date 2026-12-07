#include "common.h"
#include "shared.h"
#include "main/gameLoop.h"
#include "main/runtime.h"
#include "main/sound_driver.h"
#include "main/xgl_pad.h"
#include "main/control_entry.h"
#include "main/xgl_font.h"
#include "main/gameLoopRuntime.h"
#include "main/soundCue.h"

/* No header owns the C library prototypes used here. */


extern const char *gDebugSaveWordHalfNames[];
extern const char gDebugCursorString[];
extern char gDebugSeMenuName[];
extern char gDebugUmnModeName[];
extern s32 gDebugSaveWordRow;
extern s32 gDebugSaveWordHalf;
extern s32 gDebugSaveWordBitIndex;
extern PadRecord PadData[];
/* Callees and scaffold symbols used by the debug menus (defined elsewhere). */
void xglPacketSetSendMode(s32 sendMode);
extern s32 gDebugBitmapIndex;
extern s32 gDebugBitmapSecondIndex;
extern s32 gDebugLoopFlagCursor;
extern s32 gDebugFootSeRow;
extern s32 gDebugFootSeBank;
extern s32 gDebugFootSeNum;
extern Vector4 gDebugSeOrigin; /* (0, 0, 0, 1) */
extern s32 gDebugSeRow;
extern s32 gDebugSeBank;
extern s32 gDebugSeIndex;
extern short gDebugSeBankBaseIds[];
extern const char *gDebugSeBankNames[];
extern s32 gDebugSaveByteIndex;

/* Control codes in front of every debug menu line. */
#define DEBUG_FONT_PREFIX "\022\010\020"
/* Pages of the top-level debug menu. */
#define DEBUG_MENU_PAGE_COUNT 9
/* The loop flag menu edits bits 16..28 of the loop flags word 1. */
#define DEBUG_LOOP_FLAG_COUNT 13
#define DEBUG_LOOP_FLAG_FIRST_MASK 0x10000
#define DEBUG_LOOP_FLAG_SEND_MODE_BIT 28
/* Index ranges of the bit, byte and mode-bit editors (all powers of two, used as wrap masks). */
#define DEBUG_BITMAP_INDEX_MASK 0x3FF
#define SAVE_FLAG_BYTE_INDEX_MASK 0x1F
#define DEBUG_MODE_BIT_INDEX_MASK 0x7FF
/* Inventory editor (page "Item"): one row per inventory category, followed by the GOLD (money) row. */
#define DEBUG_INVENTORY_KIND_COUNT 9
#define DEBUG_INVENTORY_COUNT_LIMIT 100
#define DEBUG_GOLD_LIMIT 100000000

/* Hex dump: an optional title line, then 16 bytes per line as hex (with a gap after bytes 7 and 15) and the
 * same bytes as text ('.' for non-printable). A line count <= 0 dumps 16 lines. */

void debugHexDump(const u8 *dumpAddress, s32 lineCount, const char *title)
{
    s32 line;
    s32 i;
    const u8 *hexCursor;
    const u8 *asciiCursor;

    if (lineCount <= 0) {
        lineCount = 16;
    }
    if (title != 0) {
        printf("%s\n", title);
    }
    if (dumpAddress == 0) {
        printf("[NULL]\n");
        return;
    }
    for (line = 0; line < lineCount; line++) {
        printf("$%08X: ", dumpAddress);
        hexCursor = dumpAddress;
        asciiCursor = dumpAddress;
        for (i = 0; i < 16; i++) {
            printf("%02X ", *hexCursor++);
            if (i == 7 || i == 15) {
                printf(" ");
            }
        }
        for (i = 15; i >= 0; i--) {
            /* the byte is read twice (test, then value), as in the original */
            printf("%c", (*asciiCursor >= 0x20 && *asciiCursor < 0x7F) ? *asciiCursor : '.');
            asciiCursor++;
        }
        printf("\n");
        dumpAddress += 16;
    }
}

/* Prints a vector: its address, then its four components as text. */
void debugPrintVector(const float *vector)
{
    printf("Vector [$%08X]\n", vector);
    printf("%.2f/%.2f/%.2f/%.2f\n", vector[0], vector[1], vector[2], vector[3]);
}

/* Prints a 4x4 matrix: its address, then one line per row. */
void debugPrintMatrix(const float *matrix)
{
    printf("Matrix [$%08X]\n", matrix);
    printf("%.2f/%.2f/%.2f/%.2f\n", matrix[0], matrix[1], matrix[2], matrix[3]);
    printf("%.2f/%.2f/%.2f/%.2f\n", matrix[4], matrix[5], matrix[6], matrix[7]);
    printf("%.2f/%.2f/%.2f/%.2f\n", matrix[8], matrix[9], matrix[10], matrix[11]);
    printf("%.2f/%.2f/%.2f/%.2f\n", matrix[12], matrix[13], matrix[14], matrix[15]);
}

extern s32 gDebugTopMenuPage;
extern const char *gDebugMenuPageNames[];
void debugSaveWordEditor(void);
void debugLoopFlagMenu(void);
void debugStateIndexEditor(void);
void debugBitmapEditor(void);
void debugSaveByteEditor(void);
void debugBitmapSecondEditor(void);
void debugInventoryEditor(void);
void debugSeTester(void);
void debugFootSeTester(void);

/* Page names of the debug menu (the SE entry is the sdata string below); the NULL ends the list. */
const char *gDebugMenuPageNames[] = {
    "CF Debug Flags", "Scenario", "1bit", "8bit", "Enemy", "Tresure", "Item", gDebugSeMenuName, "FootSE", 0,
};

/* Top-level debug menu loop: L1/R1 select the page (wrapping), the page title is shown and the page
 * handler runs every frame; holding L2 and pressing L3 leaves the menu. */
void debugMenuLoop(void)
{
    void (*menu[DEBUG_MENU_PAGE_COUNT])(void) = {
        debugLoopFlagMenu, debugStateIndexEditor, debugBitmapEditor, debugSaveByteEditor, debugSaveWordEditor,
        debugBitmapSecondEditor, debugInventoryEditor, debugSeTester, debugFootSeTester
    };
    char textBuffer[32];
    /* Pad halfwords are read once per frame into unsigned locals (matches the original register use). */
    unsigned held, pressed;
    while (1) {
        xglSleep();
        held = PadData[0].held;
        pressed = PadData[0].pressed;
        if ((held & PAD_L2) && (pressed & PAD_L3)) {
            break;
        }
        if (pressed & PAD_L1) {
            gDebugTopMenuPage = (gDebugTopMenuPage != 0) ? gDebugTopMenuPage - 1 : DEBUG_MENU_PAGE_COUNT - 1;
        }
        if (pressed & PAD_R1) {
            gDebugTopMenuPage = (gDebugTopMenuPage == DEBUG_MENU_PAGE_COUNT - 1) ? 0 : gDebugTopMenuPage + 1;
        }
        sprintf(textBuffer, DEBUG_FONT_PREFIX "%s", gDebugMenuPageNames[gDebugTopMenuPage]);
        xglFontDebugPrintf(0x10, 0x8, textBuffer);
        menu[gDebugTopMenuPage]();
    }
    xglSleep();
}

extern const char *gDebugLoopFlagNames[];
/* Loop flag names, one per flag; the NULL ends the list. */
const char *gDebugLoopFlagNames[] = {
    "DISPUID:   ", "DISPFLAG:  ", "NOPRELOAD: ", "DISPPERF:  ", "FASTMOVE:  ", "60FPS:     ", "DEBUGPAUSE:",
    "NOEFPACK:  ", "NOLCHANGE: ", "NOENCOUNT: ", "MIZUGI:    ", "HAKASE:    ", "PKTOVER:   ", 0,
};

/* The cursor string of the debug menus: the font control codes and a '>'. */
const char gDebugCursorString[8] = "\022\010\020>";

/* Debug flag menu: UP/DOWN move the cursor over the 13 flags (wrapping), TRIANGLE/CROSS toggle the selected
 * flag, which lives in bits 16..28 of the loop flags word 1. The flags are listed with their state, and bit
 * 28 of the word drives the packet send mode. */
void debugLoopFlagMenu(void)
{
    s32 buttons;
    s32 i;
    s32 mask; /* one flag-bit mask variable shared by the toggle and the listing (its register follows) */
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & PAD_UP) {
        /* 64-bit limits: the original compares against long variables (codegen-forcing: gives the xori/li+xor
         * compare). The other menus below limit their cursors the same way. */
        long minLimit = 0, maxLimit = DEBUG_LOOP_FLAG_COUNT - 1;
        gDebugLoopFlagCursor = (gDebugLoopFlagCursor != minLimit) ? gDebugLoopFlagCursor - 1 : maxLimit;
    }
    if (buttons & PAD_DOWN) {
        long minLimit = 0, maxLimit = DEBUG_LOOP_FLAG_COUNT - 1;
        gDebugLoopFlagCursor = (gDebugLoopFlagCursor == maxLimit) ? minLimit : gDebugLoopFlagCursor + 1;
    }
    if (buttons & (PAD_TRIANGLE | PAD_CROSS)) {
        mask = DEBUG_LOOP_FLAG_FIRST_MASK << gDebugLoopFlagCursor;
        GAME_LOOP_BLOCK->subFlags ^= mask;
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, gDebugLoopFlagCursor * 8 + 0x18, textBuffer);
    for (i = 0; i < DEBUG_LOOP_FLAG_COUNT; i++) {
        mask = DEBUG_LOOP_FLAG_FIRST_MASK << i;
        sprintf(textBuffer, DEBUG_FONT_PREFIX "%s %d", gDebugLoopFlagNames[i],
                      (GAME_LOOP_BLOCK->subFlags & mask) != 0);
        xglFontDebugPrintf(0x10, i * 8 + 0x18, textBuffer);
    }
    xglPacketSetSendMode((GAME_LOOP_BLOCK->subFlags >> DEBUG_LOOP_FLAG_SEND_MODE_BIT) & 1);
}

#define SAVE_STATE_DIGIT_COUNT 8 /* the state index as hex digits */
#define HEX_DIGIT_BITS 4
#define HEX_DIGIT_MASK 0xF
extern s32 gDebugStateDigitCursor;
/* Save state index editor: the index is shown as 8 hex digits. LEFT/RIGHT move the digit cursor (wrapping over
 * the 8 digits, counted from the lowest), TRIANGLE/CROSS step the selected digit by +1/-1 (wrapping within the
 * digit) and store the index back. */
void debugStateIndexEditor(void)
{
    s32 buttons;
    s32 hit; /* one test variable shared by the LEFT and the edit tests (required to match) */
    s32 storyProgress;
    s32 shift;
    s32 digit;
    s32 keep;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    hit = buttons & PAD_LEFT;
    if (hit) {
        gDebugStateDigitCursor++;
        gDebugStateDigitCursor &= SAVE_STATE_DIGIT_COUNT - 1;
    }
    if (buttons & PAD_RIGHT) {
        gDebugStateDigitCursor--;
        gDebugStateDigitCursor &= SAVE_STATE_DIGIT_COUNT - 1;
    }
    storyProgress = storyProgressGet();
    shift = gDebugStateDigitCursor * HEX_DIGIT_BITS;
    digit = (storyProgress >> shift) & HEX_DIGIT_MASK;
    if (buttons & PAD_TRIANGLE) {
        digit++;
    } else {
        digit--;
    }
    digit &= HEX_DIGIT_MASK;
    keep = storyProgress & ~(HEX_DIGIT_MASK << shift);
    hit = buttons & (PAD_TRIANGLE | PAD_CROSS);
    if (hit) {
        digit <<= shift;
        storyProgress = keep | digit;
        storyProgressSet(storyProgress);
    }
    sprintf(textBuffer, DEBUG_FONT_PREFIX "%08X", storyProgress);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "^");
    xglFontDebugPrintf(0x10 + (SAVE_STATE_DIGIT_COUNT - 1 - gDebugStateDigitCursor) * 4, 0x20, textBuffer);
}

/* One-bit flag editor over the first bitmap: LEFT/RIGHT move the bit index (SQUARE held: steps of ten),
 * TRIANGLE/CROSS toggle the bit, and the index and the bit value are shown. */
void debugBitmapEditor(void)
{
    PadRecord *pad = PadData;
    s32 buttons;
    s32 groupRepeated;
    s32 held;
    s32 buttonDelta;
    s32 bit;
    char textBuffer[32];

    /* separate load: groupRepeated goes through its own local, unlike the byte editor below (required to match) */
    groupRepeated = pad->groupRepeated;
    buttons = pad->repeated | groupRepeated;
    held = pad->held;
    buttonDelta = 0;
    if (buttons & (PAD_LEFT | PAD_RIGHT)) {
        if (buttons & PAD_LEFT) {
            buttonDelta = (held & PAD_SQUARE) ? -10 : -1;
        }
        if (buttons & PAD_RIGHT) {
            buttonDelta = (held & PAD_SQUARE) ? 10 : 1;
        }
        gDebugBitmapIndex = (gDebugBitmapIndex + buttonDelta) & DEBUG_BITMAP_INDEX_MASK;
    }
    bit = bitmapTestBit(gDebugBitmapIndex);
    if (buttons & (PAD_TRIANGLE | PAD_CROSS)) {
        bit = 1 - bit;
        bitmapSetBit(gDebugBitmapIndex, bit);
    }
    sprintf(textBuffer, DEBUG_FONT_PREFIX "#%04d: %d", gDebugBitmapIndex, bit);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
}

/* Byte-flag editor over the save flag bytes: LEFT/RIGHT move the byte index (0..0x1F), CROSS/TRIANGLE
 * step the value by -1/+1, SQUARE/CIRCLE by -10/+10, and the value is stored back every frame. */
void debugSaveByteEditor(void)
{
    PadRecord *pad = PadData;
    s32 buttons;
    s32 saveFlagValue;
    char textBuffer[32];

    buttons = pad->repeated | pad->groupRepeated;
    if (buttons & PAD_LEFT) {
        gDebugSaveByteIndex--;
        gDebugSaveByteIndex &= SAVE_FLAG_BYTE_INDEX_MASK;
    }
    if (buttons & PAD_RIGHT) {
        gDebugSaveByteIndex++;
        gDebugSaveByteIndex &= SAVE_FLAG_BYTE_INDEX_MASK;
    }
    saveFlagValue = saveFlagByteGet(gDebugSaveByteIndex);
    if (buttons & PAD_TRIANGLE) {
        saveFlagValue++;
        saveFlagValue &= 0xFF;
    }
    if (buttons & PAD_CROSS) {
        saveFlagValue--;
        saveFlagValue &= 0xFF;
    }
    if (buttons & PAD_SQUARE) {
        saveFlagValue = (saveFlagValue - 10) & 0xFF;
    }
    if (buttons & PAD_CIRCLE) {
        saveFlagValue = (saveFlagValue + 10) & 0xFF;
    }
    saveFlagByteSet(gDebugSaveByteIndex, saveFlagValue);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "#%02d: %03d", gDebugSaveByteIndex, saveFlagValue);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
}

/* Names of the two halves of the save word table (MODE flag of the "Enemy" page). */
const char *gDebugSaveWordHalfNames[] = { "NORMAL", gDebugUmnModeName };

/* Save word table editor (page "Enemy"): UP/DOWN pick the row (row 0: the MODE flag
 * that selects the lower or upper half of the table, row 1: the bit index). LEFT/RIGHT change the selected value
 * (the MODE flag toggles; the bit index steps by 1, or by 10 with SQUARE held), and TRIANGLE/CROSS toggle the bit
 * on row 1. The MODE name, the index and the bit value are shown. */
void debugSaveWordEditor(void)
{
    unsigned int singleStep;
    PadRecord *pad = PadData;
    char menuTextBuffer[32];
    s32 menuButtons;
    s32 heldButtons;
    s32 indexDelta;
    s32 bit;
    s32 newRow;
    s32 newHalf;
    s32 newWordBitIndex;

    heldButtons = pad->held;
    menuButtons = pad->repeated | pad->groupRepeated;
    indexDelta = 0;
    if (menuButtons & (PAD_UP | PAD_DOWN)) {
        newRow = 1 - gDebugSaveWordRow;
        gDebugSaveWordRow = newRow;
    }
    bit = saveWordTestBit(gDebugSaveWordBitIndex, gDebugSaveWordHalf);
    switch (gDebugSaveWordRow) {
    case 0:
        if (menuButtons & (PAD_LEFT | PAD_RIGHT | PAD_TRIANGLE | PAD_CROSS)) {
            newHalf = 1 - gDebugSaveWordHalf;
            gDebugSaveWordHalf = newHalf;
        }
        break;

    case 1:
        if (menuButtons & (PAD_LEFT | PAD_RIGHT)) {
            if (menuButtons & PAD_LEFT) {
                /* Codegen-forcing: a literal -1 here, and a literal 1 in the PAD_RIGHT branch below, do not match;
                 * gDebugSaveWordRow (the row) is 1 in this case, so it supplies the step of one. */
                singleStep = 1;
                indexDelta = (!(heldButtons & PAD_SQUARE)) ? (-singleStep) : (-10);
            }
            if (menuButtons & PAD_RIGHT) {
                indexDelta = (!(heldButtons & PAD_SQUARE)) ? (gDebugSaveWordRow) : (10);
            }
            newWordBitIndex = (gDebugSaveWordBitIndex + indexDelta) & DEBUG_MODE_BIT_INDEX_MASK;
            gDebugSaveWordBitIndex = newWordBitIndex;
        }
        if (menuButtons & (PAD_TRIANGLE | PAD_CROSS)) {
            bit = 1 - saveWordTestBit(gDebugSaveWordBitIndex, gDebugSaveWordHalf);
            saveWordSetBit(gDebugSaveWordBitIndex, gDebugSaveWordHalf, bit);
        }
        break;

    }

    sprintf(menuTextBuffer, gDebugCursorString);
    xglFontDebugPrintf(8, (gDebugSaveWordRow * 8) + 0x18, menuTextBuffer);
    sprintf(menuTextBuffer, DEBUG_FONT_PREFIX "MODE: %s", gDebugSaveWordHalfNames[gDebugSaveWordHalf]);
    xglFontDebugPrintf(0x10, 0x18, menuTextBuffer);
    sprintf(menuTextBuffer, DEBUG_FONT_PREFIX "#%04d: %d", gDebugSaveWordBitIndex, bit);
    xglFontDebugPrintf(0x10, 0x20, menuTextBuffer);
}

/* Same editor over the second bitmap: LEFT/RIGHT move the bit index (SQUARE held: steps of ten),
 * TRIANGLE/CROSS toggle the bit, and the index and the bit value are shown. */
void debugBitmapSecondEditor(void)
{
    PadRecord *pad = PadData;
    s32 buttons;
    s32 groupRepeated;
    s32 held;
    s32 buttonDelta;
    s32 bit;
    char textBuffer[32];

    /* separate load: groupRepeated goes through its own local, unlike the byte editor below (required to match) */
    groupRepeated = pad->groupRepeated;
    buttons = pad->repeated | groupRepeated;
    held = pad->held;
    buttonDelta = 0;
    if (buttons & (PAD_LEFT | PAD_RIGHT)) {
        if (buttons & PAD_LEFT) {
            buttonDelta = (held & PAD_SQUARE) ? -10 : -1;
        }
        if (buttons & PAD_RIGHT) {
            buttonDelta = (held & PAD_SQUARE) ? 10 : 1;
        }
        gDebugBitmapSecondIndex = (gDebugBitmapSecondIndex + buttonDelta) & DEBUG_BITMAP_INDEX_MASK;
    }
    bit = bitmapSecondTestBit(gDebugBitmapSecondIndex);
    if (buttons & (PAD_TRIANGLE | PAD_CROSS)) {
        bit = 1 - bit;
        bitmapSecondSetBit(gDebugBitmapSecondIndex, bit);
    }
    sprintf(textBuffer, DEBUG_FONT_PREFIX "#%04d: %d", gDebugBitmapSecondIndex, bit);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
}

extern s32 gDebugInventoryRow;
extern s32 gDebugInventoryItemIndex[];
extern const char *gDebugInventoryKindNames[];
/* Category names of the inventory editor (the GOLD entry is its money line). */
const char *gDebugInventoryKindNames[] = {
    "ITEM  ", "WEAPON", "ARMOR ", "ACC   ", "FRAME ", "ENERGY", "CPU   ", "DISK  ", "EVENT ", "GOLD",
};

/* Item index chosen for each inventory category. */
s32 gDebugInventoryItemIndex[10] = { 0 };

/* Inventory editor: UP/DOWN pick a row (9 inventory categories and GOLD), LEFT/RIGHT step the row's item index
 * (wrapping at 192), and TRIANGLE/CROSS/SQUARE/CIRCLE change the item count by +1/-1/-10/+10 (GOLD: +-1 and
 * +-1000). It reads and writes inventory counts only. */
void debugInventoryEditor(void)
{
    s32 buttons;
    s32 itemIndex;
    s32 buttonDelta;
    s32 editedCount;
    s32 i;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & PAD_UP) {
        long minLimit = 0, maxLimit = DEBUG_INVENTORY_KIND_COUNT;
        gDebugInventoryRow = (gDebugInventoryRow != minLimit) ? gDebugInventoryRow - 1 : maxLimit;
    }
    if (buttons & PAD_DOWN) {
        long minLimit = 0, maxLimit = DEBUG_INVENTORY_KIND_COUNT;
        gDebugInventoryRow = (gDebugInventoryRow == maxLimit) ? minLimit : gDebugInventoryRow + 1;
    }
    itemIndex = gDebugInventoryItemIndex[gDebugInventoryRow];
    if (buttons & (PAD_LEFT | PAD_RIGHT)) {
        buttonDelta = (buttons & PAD_LEFT) ? -1 : 0;
        if (buttons & PAD_RIGHT) {
            buttonDelta = 1;
        }
        itemIndex += buttonDelta;
        if (itemIndex < 0) {
            itemIndex += INVENTORY_CATEGORY_CAPACITY;
        }
        if (itemIndex >= INVENTORY_CATEGORY_CAPACITY) {
            itemIndex -= INVENTORY_CATEGORY_CAPACITY;
        }
        gDebugInventoryItemIndex[gDebugInventoryRow] = itemIndex;
    }
    if (gDebugInventoryRow < DEBUG_INVENTORY_KIND_COUNT) {
        editedCount = itemCountGet(gDebugInventoryRow, itemIndex);
        buttonDelta = 0;
        if (buttons & PAD_TRIANGLE) {
            buttonDelta = 1;
        }
        if (buttons & PAD_CROSS) {
            buttonDelta = -1;
        }
        if (buttons & PAD_SQUARE) {
            buttonDelta = -10;
        }
        if (buttons & PAD_CIRCLE) {
            buttonDelta = 10;
        }
        editedCount += buttonDelta;
        if (editedCount < 0) {
            editedCount += DEBUG_INVENTORY_COUNT_LIMIT;
        }
        if (editedCount >= DEBUG_INVENTORY_COUNT_LIMIT) {
            editedCount -= DEBUG_INVENTORY_COUNT_LIMIT;
        }
        if (buttonDelta != 0) {
            itemCountSet(gDebugInventoryRow, itemIndex, editedCount);
        }
    } else {
        editedCount = itemCountGet(INVENTORY_KIND_MONEY, 0);
        buttonDelta = 0;
        if (buttons & PAD_TRIANGLE) {
            buttonDelta = 1;
        }
        if (buttons & PAD_CROSS) {
            buttonDelta = -1;
        }
        if (buttons & PAD_SQUARE) {
            buttonDelta = -1000;
        }
        if (buttons & PAD_CIRCLE) {
            buttonDelta = 1000;
        }
        editedCount += buttonDelta;
        if (editedCount < 0) {
            editedCount += DEBUG_GOLD_LIMIT;
        }
        if (editedCount > DEBUG_GOLD_LIMIT - 1) {
            editedCount -= DEBUG_GOLD_LIMIT;
        }
        if (buttonDelta != 0) {
            itemCountSet(INVENTORY_KIND_MONEY, 0, editedCount);
        }
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, gDebugInventoryRow * 8 + 0x18, textBuffer);
    for (i = 0; i < DEBUG_INVENTORY_KIND_COUNT; i++) {
        sprintf(textBuffer, DEBUG_FONT_PREFIX "%s #%03d: %2d", gDebugInventoryKindNames[i], gDebugInventoryItemIndex[i],
                      itemCountGet(i, gDebugInventoryItemIndex[i]));
        xglFontDebugPrintf(0x10, i * 8 + 0x18, textBuffer);
    }
    /* i is now DEBUG_INVENTORY_KIND_COUNT: the name entry of the GOLD row. */
    sprintf(textBuffer, DEBUG_FONT_PREFIX "%s:  %8d", gDebugInventoryKindNames[i], itemCountGet(INVENTORY_KIND_MONEY, 0));
    xglFontDebugPrintf(0x10, 0x60, textBuffer);
}

/* Sound id base of each SE tester bank: debugSeTester adds the index to it. */
short gDebugSeBankBaseIds[] = { 1, 64, 90, 96, 128, 160, 175, 185, 201, 236, 0, 0 };

/* Map names of the SE tester banks; the NULLs pad the list. */
const char *gDebugSeBankNames[] = {
    "SYSTEM", "FOOT", "BREAK", "MAP_M", "MAP_BG", "MAP00_M", "MAP00_BG", "MAP00_FOOT", "MAP00", "MAP00b", 0, 0,
};

/* Sound effect tester: UP/DOWN pick the page (bank or index), LEFT/RIGHT step the selected value, CIRCLE plays
 * the voice for the bank base plus index, and CROSS runs the sound reset. */
void debugSeTester(void)
{
    s32 buttons;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & (PAD_UP | PAD_DOWN)) {
        gDebugSeRow = (gDebugSeRow + 1) & 1;
    }
    if (buttons & PAD_LEFT) {
        if (gDebugSeRow == 0) {
            /* 64-bit limits: the original compares against long variables (gives the original compare/select code) */
            long minLimit = 0, maxLimit = 9;
            gDebugSeBank = (minLimit < gDebugSeBank) ? gDebugSeBank - 1 : maxLimit;
        } else {
            long minLimit = 0, maxLimit = 99;
            gDebugSeIndex = (minLimit < gDebugSeIndex) ? gDebugSeIndex - 1 : maxLimit;
        }
    }
    if (buttons & PAD_RIGHT) {
        if (gDebugSeRow == 0) {
            long minLimit = 0, maxLimit = 9;
            gDebugSeBank = (gDebugSeBank < maxLimit) ? gDebugSeBank + 1 : minLimit;
        } else {
            long minLimit = 0, maxLimit = 99;
            gDebugSeIndex = (gDebugSeIndex < maxLimit) ? gDebugSeIndex + 1 : minLimit;
        }
    }
    if (buttons & PAD_CIRCLE) {
        seVoiceStartDefault(gDebugSeBankBaseIds[gDebugSeBank] + gDebugSeIndex);
    }
    if (buttons & PAD_CROSS) {
        soundChannelsReset();
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, gDebugSeRow * 8 + 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "BANK: %s", gDebugSeBankNames[gDebugSeBank]);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "INDEX: %d", gDebugSeIndex);
    xglFontDebugPrintf(0x10, 0x20, textBuffer);
}

/* The (0, 0, 0, 1) vector given to the foot SE command. */
Vector4 gDebugSeOrigin = { 0.0f, 0.0f, 0.0f, 1.0f };

/* Foot SE tester: UP/DOWN pick the page (bank or number), LEFT/RIGHT step the selected value and CIRCLE plays
 * the sound with that bank and number. */
void debugFootSeTester(void)
{
    s32 buttons;
    char textBuffer[32];

    buttons = PadData[0].repeated | PadData[0].groupRepeated;
    if (buttons & (PAD_UP | PAD_DOWN)) {
        gDebugFootSeRow = (gDebugFootSeRow + 1) & 1;
    }
    if (buttons & PAD_LEFT) {
        if (gDebugFootSeRow == 0) {
            /* 64-bit limits: the original compares against long variables (gives the original compare/select code) */
            long minLimit = 0, maxLimit = 4;
            gDebugFootSeBank = (minLimit < gDebugFootSeBank) ? gDebugFootSeBank - 1 : maxLimit;
        } else {
            long minLimit = 0, maxLimit = 3;
            gDebugFootSeNum = (minLimit < gDebugFootSeNum) ? gDebugFootSeNum - 1 : maxLimit;
        }
    }
    if (buttons & PAD_RIGHT) {
        if (gDebugFootSeRow == 0) {
            long minLimit = 0, maxLimit = 4;
            gDebugFootSeBank = (gDebugFootSeBank < maxLimit) ? gDebugFootSeBank + 1 : minLimit;
        } else {
            long minLimit = 0, maxLimit = 3;
            gDebugFootSeNum = (gDebugFootSeNum < maxLimit) ? gDebugFootSeNum + 1 : minLimit;
        }
    }
    if (buttons & PAD_CIRCLE) {
        footstepCommand(gDebugFootSeBank, gDebugFootSeNum, 0, &gDebugSeOrigin);
    }
    sprintf(textBuffer, gDebugCursorString);
    xglFontDebugPrintf(0x8, gDebugFootSeRow * 8 + 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "BANK: %d", gDebugFootSeBank);
    xglFontDebugPrintf(0x10, 0x18, textBuffer);
    sprintf(textBuffer, DEBUG_FONT_PREFIX "NUM: %d", gDebugFootSeNum);
    xglFontDebugPrintf(0x10, 0x20, textBuffer);
}

/* Scalars of the debug menus (the sdata items), the SE and UMN names, in address order. */
char gDebugSeMenuName[4] = "SE";
s32 gDebugTopMenuPage = 0;
s32 gDebugLoopFlagCursor = 0;
s32 gDebugStateDigitCursor = 0;
s32 gDebugBitmapIndex = 0;
s32 gDebugSaveByteIndex = 0;
s32 gDebugSaveWordRow = 0;
s32 gDebugSaveWordHalf = 0;
s32 gDebugSaveWordBitIndex = 0;
char gDebugUmnModeName[4] = "UMN";
s32 gDebugBitmapSecondIndex = 0;
s32 gDebugInventoryRow = 0;
s32 gDebugSeRow = 0;
s32 gDebugSeBank = 0;
s32 gDebugSeIndex = 0;
s32 gDebugFootSeRow = 0;
s32 gDebugFootSeBank = 0;
s32 gDebugFootSeNum = 0;
/* .sdata: one more word after the sound cue number; nothing reads it. */
s32 gDebugSoundCueSpareWord = 0;
