#include "common.h"
#include "main/fontWidth.h"
#include "main/keyGuide.h"
#include "main/systemMessageTable.h"
#include "main/xglFontEscape.h"
#include "main/fontQueue.h"
#include "main/xglFontDraw.h"

/* One button-guide entry: the button glyph mask and the text drawn beside it. */
typedef struct KeyGuideEntry {
    /* +0x00 */ s32 buttonMask;
    /* +0x04 */ const char *text;
} KeyGuideEntry;

/* Button masks whose glyph is the narrow one; the other buttons take the wide glyph. */
#define KEY_GUIDE_NARROW_GLYPH_BUTTONS 0xF0
/* Glyph widths in pixels, added after the text of an entry. */
#define KEY_GUIDE_NARROW_GLYPH_WIDTH 0x11
#define KEY_GUIDE_WIDE_GLYPH_WIDTH 0x16
/* The guide scrolls when its total width is this many pixels or more. */
#define KEY_GUIDE_SCROLL_WIDTH 0x1ED

static KeyGuideEntry gKeyGuidePrevEntries[KEY_GUIDE_MAX_ENTRIES];
static KeyGuideEntry gKeyGuideEntries[KEY_GUIDE_MAX_ENTRIES];
extern s8 gVsyncsPerFrame;
static s16 gKeyGuidePrevCount;
static s16 gKeyGuideEntryCount;
static s16 gKeyGuideFade;
static s32 gKeyGuideScrollPos;
static s32 gKeyGuideTotalWidth;
static s32 gKeyGuideScrolls;

/* Clears the whole key guide: both entry lists, the fade, the scroll and the total width. */
void keyGuideReset(void) {
    gKeyGuidePrevCount = 0;
    gKeyGuideEntryCount = 0;
    gKeyGuideFade = 0;
    gKeyGuideScrollPos = 0;
    gKeyGuideTotalWidth = 0;
    gKeyGuideScrolls = 0;
}

/* Sets the text of the entry with this button mask, or appends a new entry while fewer than KEY_GUIDE_MAX_ENTRIES
   exist. */
void keyGuideAddEntry(s32 buttonMask, const char *text) {
    s32 i;

    if (gKeyGuideEntryCount < KEY_GUIDE_MAX_ENTRIES) {
        for (i = 0; i < gKeyGuideEntryCount; i++) {
            if (gKeyGuideEntries[i].buttonMask == buttonMask) {
                gKeyGuideEntries[i].text = text;
                return;
            }
        }
        gKeyGuideEntries[gKeyGuideEntryCount].buttonMask = buttonMask;
        gKeyGuideEntries[gKeyGuideEntryCount].text = text;
        gKeyGuideEntryCount++;
    }
}

/* Removes the entry with this button mask and text and moves the later entries down. */
void keyGuideRemoveEntry(s32 buttonMask, const char *text) {
    s32 found;
    s32 i;

    found = -1;
    for (i = 0; i < gKeyGuideEntryCount; i++) {
        if (gKeyGuideEntries[i].buttonMask == buttonMask && gKeyGuideEntries[i].text == text) {
            found = i;
            break;
        }
    }
    if (found != -1) {
        for (i = found + 1; i < gKeyGuideEntryCount; i++) {
            gKeyGuideEntries[i - 1] = gKeyGuideEntries[i];
        }
        gKeyGuideEntryCount--;
    }
}

/* Drops the current key-guide entries; the previous list and the fade stay as they are. */
void keyGuideClearEntries(void) {
    gKeyGuideEntryCount = 0;
}

/* Restarts the fade and sums the width of every entry; the guide scrolls when it is 0x1ED or wider. */
void keyGuideCommit(void) {
    KeyGuideEntry *guideEntry;
    s32 i;

    gKeyGuideFade = 0x80;
    gKeyGuideTotalWidth = 0;
    for (i = 0; i < gKeyGuideEntryCount; i++) {
        guideEntry = &gKeyGuideEntries[i];
        /* Always true for an array element; without the test the compiler keeps gKeyGuideTotalWidth in a register
           past the loop instead of reloading it as the original does, and the function misses. */
        if (guideEntry) {
            if (guideEntry->text) {
                gKeyGuideTotalWidth += ((xglFontGetFormattedWidth(guideEntry->text) * 12) >> 4) + 8;
            }
            if (guideEntry->buttonMask & KEY_GUIDE_NARROW_GLYPH_BUTTONS) {
                gKeyGuideTotalWidth += KEY_GUIDE_NARROW_GLYPH_WIDTH;
            } else {
                gKeyGuideTotalWidth += KEY_GUIDE_WIDE_GLYPH_WIDTH;
            }
        }
    }
    if (gKeyGuideTotalWidth >= KEY_GUIDE_SCROLL_WIDTH) {
        gKeyGuideScrolls = 1;
    } else {
        gKeyGuideScrolls = 0;
    }
}

/*
 * Per-frame tick. When the fade runs out the current entries become the previous list. The scroll
 * position advances and wraps at the total width while the guide scrolls, else it decays to 0.
 */
void keyGuideUpdate(void) {
    s32 i;

    if (gKeyGuideFade > 0) {
        gKeyGuideFade -= gVsyncsPerFrame << 4;
        if (gKeyGuideFade <= 0) {
            gKeyGuideFade = 0;
            for (i = 0; i < gKeyGuideEntryCount; i++) {
                gKeyGuidePrevEntries[i] = gKeyGuideEntries[i];
            }
            gKeyGuidePrevCount = gKeyGuideEntryCount;
        }
    }
    if (gKeyGuideScrolls) {
        gKeyGuideScrollPos += gVsyncsPerFrame;
        if (gKeyGuideScrollPos > gKeyGuideTotalWidth) {
            gKeyGuideScrollPos -= gKeyGuideTotalWidth;
        }
    } else if (gKeyGuideScrollPos > 0) {
        gKeyGuideScrollPos >>= gVsyncsPerFrame;
    }
}

/* One key-guide entry, right-aligned at rightX: the text (if any), then the button glyph. Returns the
   total width used so the caller can keep subtracting it from rightX. */
s32 keyGuideEntryDraw(s32 rightX, s32 y, KeyGuideEntry *guideEntry, s32 alpha) {
    s32 width;
    s32 glyphX;

    fontQueueColorState(((long long) alpha << 24) | 0x00808080);
    width = 0;
    if (guideEntry->text != 0) {
        width = ((xglFontGetFormattedWidth(guideEntry->text) * 12) >> 4) + 8;
        xglFontPrintIndexed(rightX - width, y, guideEntry->text);
    }
    if (guideEntry->buttonMask & KEY_GUIDE_NARROW_GLYPH_BUTTONS) {
        width += KEY_GUIDE_NARROW_GLYPH_WIDTH;
    } else {
        width += KEY_GUIDE_WIDE_GLYPH_WIDTH;
    }
    glyphX = rightX - width;
    xglFontQueueFlaggedRow(CELL_GS_X_SNAPPED(glyphX), CELL_GS_Y_SNAPPED(y), guideEntry->buttonMask);
    return width;
}

/* The key guide at scrollX: while the fade runs the entries both lists share are drawn once, the rest of the new
   list fades in over the rest of the previous one; afterwards only the previous list is drawn. */
void keyGuideDraw(s32 scrollX, s32 y) {
    s32 sharedRightX;
    s32 rightX;
    s32 commonPrefixLength;
    s32 i;

    xglFontBindAtlas();
    xglFontPrintTitle();
    xglFontPrintScaleEscape(0xC);
    xglFontPrintOutlineEffect(0, 0, 0, 2);
    xglFontSetColor(0x5A, 0x5C, 0x78);
    if (gKeyGuideFade > 0) {
        sharedRightX = scrollX + 0x1F6;
        commonPrefixLength = 0;
        /* do-while: for (i = 0; i < KEY_GUIDE_MAX_ENTRIES; i++) copies the count tests ahead of the loop. */
        i = 0;
        do {
            if (i >= gKeyGuideEntryCount || i >= gKeyGuidePrevCount) {
                break;
            }
            if (gKeyGuidePrevEntries[i].buttonMask != gKeyGuideEntries[i].buttonMask
                || gKeyGuidePrevEntries[i].text != gKeyGuideEntries[i].text) {
                break;
            }
            commonPrefixLength++;
            sharedRightX -= keyGuideEntryDraw(sharedRightX, y, &gKeyGuidePrevEntries[i], 0x80);
            i++;
        } while (i < KEY_GUIDE_MAX_ENTRIES);
        /* The alpha is a byte: without the (u8) casts the original's andi and lbu of the fade go. */
        xglFontPrintAlphaCommand(0x44, 0, (u8) (0x80 - gKeyGuideFade));
        rightX = sharedRightX;
        for (i = commonPrefixLength; i < gKeyGuideEntryCount; i++) {
            rightX -= keyGuideEntryDraw(rightX, y, &gKeyGuideEntries[i], 0x80 - gKeyGuideFade);
        }
        xglFontPrintAlphaCommand(0x44, 0, (u8) gKeyGuideFade);
        rightX = sharedRightX;
        for (i = commonPrefixLength; i < gKeyGuidePrevCount; i++) {
            rightX -= keyGuideEntryDraw(rightX, y, &gKeyGuidePrevEntries[i], gKeyGuideFade);
        }
    } else {
        xglFontPrintAlphaCommand(0x44, 0, 0x80);
        rightX = scrollX + 0x1F6;
        for (i = 0; i < gKeyGuidePrevCount; i++) {
            rightX -= keyGuideEntryDraw(rightX, y, &gKeyGuidePrevEntries[i], 0x80);
        }
    }
}

/* Draws the key guide on row y at the scroll offset; while it scrolls, a second copy is drawn one total width
   further right. */
void keyGuideDrawAt(s32 y) {
    keyGuideDraw(-gKeyGuideScrollPos, y);
    if (gKeyGuideScrollPos != 0) {
        keyGuideDraw(gKeyGuideTotalWidth - gKeyGuideScrollPos, y);
    }
}

/* Presets the key guide: rebuilds it from the setupFlags bits (see the header, one standard button and message each) and the optional text
   of the 0x80 button, then measures it with keyGuideCommit. No memory card is involved. */
void keyGuideSetStandard(s32 setupFlags, const char *buttonText) {
    const char *resolvedText;
    keyGuideClearEntries();
    if (setupFlags & 1) {
        resolvedText = messageTextGet(0x20);
        keyGuideAddEntry(0x10, resolvedText);
    }
    if (buttonText != 0) {
        keyGuideAddEntry(0x80, buttonText);
    }
    if (setupFlags & 2) {
        resolvedText = messageTextGet(0x1F);
        keyGuideAddEntry(0x40, resolvedText);
    }
    if (setupFlags & 4) {
        resolvedText = messageTextGet(0x1E);
        keyGuideAddEntry(0x20, resolvedText);
    }
    if (setupFlags & 8) {
        resolvedText = messageTextGet(0x22);
        keyGuideAddEntry(8, resolvedText);
        keyGuideAddEntry(4, 0);
    }
    if (setupFlags & 0x10) {
        resolvedText = messageTextGet(0x23);
        keyGuideAddEntry(2, resolvedText);
        keyGuideAddEntry(1, 0);
    }
    if (setupFlags & 0x20) {
        resolvedText = messageTextGet(0x2C);
        keyGuideAddEntry(2, resolvedText);
        keyGuideAddEntry(1, 0);
    }
    keyGuideCommit();
}

