#include "common.h"
#include "main/xgl_pad.h"

#define PAD_SELECT 0x0100
#define PAD_START 0x0800
#define PAD_UP 0x1000
#define PAD_DOWN 0x4000
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_TRIANGLE 0x0010
#define PAD_L1 0x0004
#define PAD_LEFT 0x8000
#define PAD_RIGHT 0x2000

typedef char *va_list;
#define va_start(ap, last) ((ap) = (va_list)__builtin_next_arg(last) - (8 - __builtin_args_info(2)) * 8)
typedef int s32;
s32 vsprintf(char *, const char *, va_list);
void xglFontDebugPrintf(int x, int y, const char *format, ...);

s32 padHeldAll(PadRecord *, s32);
s32 padPressedAll(PadRecord *, s32);
s32 padDirectionRepeatedAll(PadRecord *, s32);

/* Formats a printf-style message into a 256-byte buffer and prints it with xglFontDebugPrintf at the debug text cell column*4, row*10. */
void xglFontDebugPrintfCell(s32 column, s32 row, const char *format, ...) {
    va_list formatArgs;
    char formattedText[0x100];
    va_start(formatArgs, format);

    vsprintf(formattedText, format, formatArgs);
    xglFontDebugPrintf(column * 4, row * 0xA, formattedText);
}

void xglFontDebugPrefixSet(const char *prefix);

/* Resets the debug font prefix to the default: shadow, background 3 and grey text colour. */
void xglFontDebugPrefixReset(void) {
    xglFontDebugPrefixSet("$shadow+1,+1,000000;$bg3;$colc0c0c0;\031\003\022\020\020");
}

const char debugFontPrefixGrey[16] = "$colc0c0c0;";
const char debugFontPrefixGreen[16] = "$col00c000;";
const char debugRuleLine[16] = "--------------";
/* JP: == 前の画面に戻る ==
 * EN: == Back to previous screen == */
const char gDebugBackToPreviousScreenText[24] = "== \xc1" "\xb0" "\xa4" "\xce" "\xb2" "\xe8" "\xcc" "\xcc" "\xa4" "\xcb" "\xcc" "\xe1" "\xa4" "\xeb" " ==";

struct PadMenuEntry {
    s32 unmodeled_00;
    void (*onSelect)(void);
};

/* Debug pad menu over plain entries: UP/DOWN move the cursor and CIRCLE runs the entry callback. Returns 1 to leave (CROSS, CIRCLE on an entry without callback, or SELECT+START with SELECT or START newly pressed), 0 otherwise; returns 0 at once while SELECT is held. */
s32 debugPadMenuUpdate(PadRecord *pad, struct PadMenuEntry *menuEntries, s32 menuEntryCount, s32 *selectedIndex) {
    struct PadMenuEntry *selectedEntry;

    if (padHeldAll(pad, PAD_SELECT)) {
        return 0;
    }
    if (padDirectionRepeatedAll(pad, PAD_UP)) {
        *selectedIndex -= 1;
        if (*selectedIndex < 0) {
            *selectedIndex = menuEntryCount - 1;
        }
    } else if (padDirectionRepeatedAll(pad, PAD_DOWN)) {
        *selectedIndex += 1;
        if (*selectedIndex >= menuEntryCount) {
            *selectedIndex = 0;
        }
    }
    if (padPressedAll(pad, PAD_CROSS)) {
        return 1;
    }
    selectedEntry = menuEntries + *selectedIndex;
    if (padPressedAll(pad, PAD_CIRCLE)) {
        if (selectedEntry->onSelect == 0) {
            return 1;
        }
        selectedEntry->onSelect();
    }
    if (padHeldAll(pad, PAD_SELECT | PAD_START)) {
        if (padPressedAll(pad, PAD_SELECT)) {
            return 1;
        }
        if (padPressedAll(pad, PAD_START)) {
            return 1;
        }
    }
    return 0;
}

struct DebugTextEntry {
    const char *format;
    s32 unmodeled_04;
};

/* Draws the debug text entries one per row from row, highlighting the selected one with the second prefix. */
void debugTextMenuDraw(s32 column, s32 row, const struct DebugTextEntry *menuEntries, s32 menuEntryCount, s32 selected) {
    const struct DebugTextEntry *selectedEntry;
    s32 i;

    xglFontDebugPrefixSet(debugFontPrefixGrey);
    for (i = 0; i < menuEntryCount; i++) {
        if (selected != i) {
            xglFontDebugPrintfCell(column + 2, row + i, menuEntries[i].format);
        }
    }
    xglFontDebugPrefixSet(debugFontPrefixGreen);
    selectedEntry = menuEntries + selected;
    xglFontDebugPrintfCell(column + 2, row + selected, selectedEntry->format);
}

struct DebugDrawable {
    s32 unmodeled_00[4];
    void (*draw)(struct DebugDrawable *, s32, s32);
};

/* Draws the debug drawables one per row from row, skipping undrawable ones and drawing the selected one last with the second prefix. */
void debugDrawableMenuDraw(s32 column, s32 row, struct DebugDrawable *const *menuItems, s32 menuItemCount, s32 selected) {
    struct DebugDrawable *menuItem;
    s32 i;

    xglFontDebugPrefixSet(debugFontPrefixGrey);
    for (i = 0; i < menuItemCount; i++) {
        menuItem = menuItems[i];
        if (menuItem->draw != 0 && selected != i) {
            menuItem->draw(menuItem, column + 2, row + i);
        }
    }
    xglFontDebugPrefixSet(debugFontPrefixGreen);
    menuItem = menuItems[selected];
    menuItem->draw(menuItem, column + 2, row + selected);
}

struct PadMenuItem {
    s32 unmodeled_00[5];
    void (*onInput)(struct PadMenuItem *, s32, s32);
};

/* Debug pad menu over items with an onInput callback: UP/DOWN move the cursor; LEFT/RIGHT (with L1 as flag) and TRIANGLE/CIRCLE send input codes 0-3. Returns 1 to leave (CROSS, or CIRCLE on an item without onInput, or SELECT+START with SELECT or START pressed). */
s32 debugPadItemMenuUpdate(PadRecord *pad, struct PadMenuItem **menuItems, s32 menuItemCount, s32 *selectedIndex) {
    struct PadMenuItem *menuItem;
    s32 isL1Held;

    if (padHeldAll(pad, PAD_SELECT)) {
        return 0;
    }
    if (padDirectionRepeatedAll(pad, PAD_UP)) {
        *selectedIndex -= 1;
        if (*selectedIndex < 0) {
            *selectedIndex = menuItemCount - 1;
        }
    } else if (padDirectionRepeatedAll(pad, PAD_DOWN)) {
        *selectedIndex += 1;
        if (*selectedIndex >= menuItemCount) {
            *selectedIndex = 0;
        }
    }
    if (padPressedAll(pad, PAD_CROSS)) {
        return 1;
    }
    menuItem = menuItems[*selectedIndex];
    if (menuItem->onInput != 0) {
        isL1Held = padHeldAll(pad, PAD_L1) != 0;
        if (padDirectionRepeatedAll(pad, PAD_LEFT)) {
            menuItem->onInput(menuItem, 0, isL1Held);
        } else if (padDirectionRepeatedAll(pad, PAD_RIGHT)) {
            menuItem->onInput(menuItem, 1, isL1Held);
        }
        if (padPressedAll(pad, PAD_TRIANGLE)) {
            menuItem->onInput(menuItem, 2, 0);
        } else if (padPressedAll(pad, PAD_CIRCLE)) {
            menuItem->onInput(menuItem, 3, 0);
        }
    } else if (padPressedAll(pad, PAD_CIRCLE)) {
        return 1;
    }
    if (padHeldAll(pad, PAD_SELECT | PAD_START)) {
        if (padPressedAll(pad, PAD_SELECT)) {
            return 1;
        }
        if (padPressedAll(pad, PAD_START)) {
            return 1;
        }
    }
    return 0;
}
