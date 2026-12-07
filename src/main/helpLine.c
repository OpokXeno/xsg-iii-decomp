#include "common.h"
#include "main/fontWidth.h"
#include "main/xglFontEscape.h"
#include "main/fontQueue.h"
#include "main/helpLine.h"
#include "main/xglFontDraw.h"

/* The pending button glyph, set by fontQueue.c (xglFontQueueButtonGlyph) and drawn, then cleared, by helpLineDraw:
   the request flag, the button kind, the shade (alpha) and the cell position. */
u8 gPendingGlyphRequest;
u8 gPendingGlyphButton;
u8 gPendingGlyphShade;
u16 gPendingGlyphX;
u16 gPendingGlyphY;
static const char * gHelpLineText;
static s16 gHelpLineDrawLimit;
static s8 gHelpLineOffset;
static s8 gHelpLineTargetOffset;
static s32 gHelpLinePanOffset;
static s32 gHelpLineWidth;
static s32 gHelpLineNeedsScroll;
extern s8 gVsyncsPerFrame;
/* The font escape printed at the origin before the help text. */
const char gHelpLineTextPrefix[] = "\x15\x02\x01\x14";

/* Draws the help line at cell (x, y): with withBackground a dark band across the screen and a strip faded at both
   ends, then text and the corner glyph. reveal (clamped to 0..0x300) animates it: up to 0x100 the glyph slides in
   from the right and fades in, above 0x100 the text is uncovered left to right. Last the pending glyph row, which
   it consumes. */
void helpLineDraw(s32 x, s32 y, const char *text, s32 reveal, s32 withBackground) {
    u32 colours[2];
    FontRect rect;
    GlyphRect glyph;
    s32 fade;
    s32 glyphOffset;

    xglFontResetState();
    if (reveal > 0x300) {
        reveal = 0x300;
    } else if (reveal < 0) {
        reveal = 0;
    }
    if (reveal < 0x200) {
        fade = 0x80 - (reveal >> 2);
    } else {
        fade = 0;
    }
    /* kept: reveal is reused as the clip width; a separate local changes the register allocation. */
    if (reveal > 0x100) {
        reveal -= 0x100;
    } else {
        reveal = 0;
    }
    if (withBackground != 0) {
        fontQueueColorState(0x80141414);
        fontQueueSprite(CELL_GS_X(0), CELL_GS_Y_SNAPPED(y), CELL_GS_X(0x200), CELL_GS_Y(0x1C0));
        colours[0] = 0x80AC5B5A;
        colours[1] = 0xAC5B5A;
        rect.left = CELL_GS_X(0x3B);
        /* kept: the rows are written CELL_GS_Y(y + n); they share one y << 4 with the glyph and the sprite. */
        rect.top = CELL_GS_Y(y + 2);
        rect.right = CELL_GS_X(0x1C4);
        rect.bottom = CELL_GS_Y(y + 4);
        fontQueueRectFourColors(&rect, colours, 0);
        rect.left = CELL_GS_X(0xC);
        rect.right = CELL_GS_X(0x3B);
        fontQueueRectFourColors(&rect, colours, 0x1010);
        rect.left = CELL_GS_X(0x1C4);
        rect.right = CELL_GS_X(0x1F3);
        fontQueueRectFourColors(&rect, colours, 0x101);
    }
    xglFontPrintTitle();
    xglFontPrintScaleEscape(0xF);
    xglFontPrintIndexed(0, 0, gHelpLineTextPrefix);
    xglFontSetColor(0x70, 0x70, 0x70);
    if (text != 0) {
        xglFontPrintIndexed(x, y + 6, xglFontCopyWithSpaceBreaks(text));
    }
    glyphOffset = 0;
    if (fade >= 0x40) {
        if (fade < 0x80) {
            /* kept: << 1, not * 2, which the compiler folds into fade * 2 - 0x80 and does not match. */
            glyphOffset = (fade - 0x40) << 1;
        } else {
            glyphOffset = 0x80;
        }
    }
    fontQueueColorState(((unsigned long long) (0x80 - glyphOffset) << 24) | 0x808080);
    glyph.screenX = CELL_GS_X(x + glyphOffset) - (0xF << 4);
    glyph.clutOffset = 0x33C;
    glyph.texU = 0xF20;
    glyph.texV = 0x570;
    glyph.screenY = CELL_GS_Y(y + 0xA);
    glyph.width = 0xE0;
    glyph.height = 0xD0;
    xglFontQueueGlyphRect(&glyph);
    fontQueueScissor(0, 0, reveal + 0x18, 0x1BF);
    xglFontResetState();
    if (gPendingGlyphRequest != 0) {
        fontQueueColorState(((unsigned long long) gPendingGlyphShade << 24) | 0x808080);
        xglFontQueueFlaggedRow(CELL_GS_X_SNAPPED(gPendingGlyphX), CELL_GS_Y_SNAPPED(gPendingGlyphY),
                               1 << gPendingGlyphButton);
        gPendingGlyphRequest = 0;
    }
    fontQueueFullScissor();
}

/* Clears the help line state: no help line, draw limit and offsets zero, no pending glyph. */
void helpLineReset(void) {
    gHelpLineText = 0;
    gHelpLineDrawLimit = 0;
    gHelpLineOffset = 0;
    gHelpLineTargetOffset = 0;
    gHelpLinePanOffset = 0;
    gHelpLineWidth = 0;
    gHelpLineNeedsScroll = 0;
    gPendingGlyphX = 0;
    gPendingGlyphY = 0;
    gPendingGlyphButton = 0;
    gPendingGlyphShade = 0;
    gPendingGlyphRequest = 0;
}

/* Sets the help text (0 = none): expands its button escapes in place and measures its lines
   and width. */
void helpLineSetText(const char *newHelpText) {
    if (gHelpLineText != newHelpText) {
        gHelpLineText = newHelpText;
        if (gHelpLineDrawLimit >= 0x320) {
            gHelpLineDrawLimit = 0x320;
        }
        if (newHelpText != 0) {
            /* The button escapes of the help text are expanded in place. */
            xglFontExpandButtonEscapes((char *) newHelpText);
            gHelpLineTargetOffset = xglFontCountLines(newHelpText) * 0x14;
            gHelpLineWidth = xglFontGetMultilineWidth(newHelpText);
        } else {
            gPendingGlyphRequest = 0;
            gHelpLineWidth = 0;
            gHelpLineTargetOffset = -0x18;
        }
        gHelpLinePanOffset = 0;
        if (gHelpLineWidth >= 0x1E1) {
            gHelpLineNeedsScroll = 1;
            return;
        }
        gHelpLineNeedsScroll = 0;
    }
}

/* Per-frame tick of the help line: grows gHelpLineDrawLimit by gVsyncsPerFrame (x16 up to 0x100, or up to 0x320 while
   a help line is set), pans a scrolling help line and wraps it at gHelpLineWidth + 0x20, and eases gHelpLineOffset toward
   gHelpLineTargetOffset by 4. */
void helpLineUpdate(void) {
    if (gHelpLineText != 0 && gHelpLineDrawLimit < 0x320) {
        gHelpLineDrawLimit += gVsyncsPerFrame << 4;
    } else if (gHelpLineDrawLimit < 0x100) {
        gHelpLineDrawLimit += gVsyncsPerFrame << 4;
        if (gHelpLineDrawLimit > 0x100) {
            gHelpLineDrawLimit = 0x100;
        }
    } else if (gHelpLineNeedsScroll != 0) {
        if (gHelpLineDrawLimit >= 0x349) {
            gHelpLinePanOffset += gVsyncsPerFrame;
            if (gHelpLineWidth + 0x20 < gHelpLinePanOffset) {
                gHelpLinePanOffset = gHelpLinePanOffset - gHelpLineWidth - 0x20;
            }
        } else {
            gHelpLineDrawLimit += gVsyncsPerFrame;
        }
    }
    if (gHelpLineTargetOffset > gHelpLineOffset) {
        gHelpLineOffset += 4;
    }
    if (gHelpLineTargetOffset < gHelpLineOffset) {
        gHelpLineOffset -= 4;
    }
}

/* Draws the help line at screen row position: once, or twice side by side while it scrolls. */
void helpLineDrawRow(s32 position) {
    if (gHelpLineNeedsScroll != 0) {
        helpLineDraw(0x18 - gHelpLinePanOffset, position - gHelpLineOffset, gHelpLineText, gHelpLineDrawLimit, 1);
        helpLineDraw((gHelpLineWidth - gHelpLinePanOffset) + 0x38, position - gHelpLineOffset, gHelpLineText, gHelpLineDrawLimit,
                        0);
        return;
    }
    helpLineDraw(0x18, position - gHelpLineOffset, gHelpLineText, gHelpLineDrawLimit, 1);
}

/* Returns the help text set by helpLineSetText. */
const char *helpLineGetText(void) {
    return gHelpLineText;
}

/* Snaps gHelpLineOffset to gHelpLineTargetOffset at once. */
void helpLineSnapOffset(void) {
    gHelpLineOffset = gHelpLineTargetOffset;
}

