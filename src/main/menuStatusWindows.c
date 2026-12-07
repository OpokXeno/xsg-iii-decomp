#include "common.h"
#include "main/fontWidth.h"
#include "main/battle_stats.h"
#include "ov02/battle_unit_slots.h"
#include "main/menuStatusWindows.h"
#include "main/fontQueue.h"
#include "main/cameraActor.h"
#include "main/pagedTable.h"
#include "main/sheetFrame.h"
#include "main/partyRoster.h"
#include "main/equipSkill.h"
#include "main/fontSprite.h"
#include "ov04/main_calls.h"
#include "ov02/battle_data_records.h"
#include "ov02/battle_text.h"
#include "main/systemMessageTable.h"
#include "main/menuBackground.h"
#include "main/xglFontDraw.h"
#include "gs.h"
#include "main/runtime.h"
#include "main/padStatus.h"
#include "main/xglFontEscape.h"
#include "main/mcSaveImage.h"
#include "main/xglFontQueue.h"
#include "main/portraitCell.h"
#include "ov02/exp_record.h"

/* HP colours of the status cards and the character panels: HP not above zero, and HP at most a quarter of the
   maximum. */
#define CHARACTER_PANEL_HP_CRITICAL_COLOUR 0x801D115A
#define CHARACTER_PANEL_HP_LOW_COLOUR 0x80146771

/* The play-state header of the save game (SaveGameHeader, main/partyRoster.h); cleared at a new game. */
SaveGameHeader gSaveGameHeader = { 0 };

/* The text helpBarTextFlush draws; null when there is none. */
extern const char *gHelpBarText;
/* "---", drawn in place of the cost of a skill-board node. */
extern char gNoCostText[];
/* ":" between the name of a stat and its value. */
extern char gStatColonText[];
/* The stat the character status card shows in place of HP and EP (1 to 9); 0 shows HP and EP. */
extern u8 gStatusCardShownStat;

/* Skill-board node list at cell (x, y): the framed panel with its ruled columns, the heading with the page and row the
 * actor points at (the last row names only its page; a fully learned row adds message 0x1F7), then one line per table
 * entry: the node's icon and text, its cost (gNoCostText "---" once learned or on the last row) and the glow of a
 * learned node. kept: the snapped GS positions are truncated to u16 before the mask (CELL_GS_X_SNAPPED /
 * CELL_GS_Y_SNAPPED alone keep two masks in the code). */
void skillBoardNodeListDraw(s32 x, s32 y, CameraActor *actor, PagedTable *table) {
    FontRect rect;
    s32 lastRow;
    s32 i;
    char *text;
    s32 nodeValue;
    s32 nodeType;
    s32 highlighted;

    /* kept: the offsets go inside CELL_GS_X/Y here and below; CELL_GS_X(x) + (n << 4) changes the register use. */
    rect.top = CELL_GS_Y(y);
    rect.bottom = CELL_GS_Y(y + 0x6A);
    rect.left = CELL_GS_X(x);
    rect.right = CELL_GS_X(x + 0xC);
    lastRow = actor->row == 7;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.left = CELL_GS_X(x + 0x10);
    rect.right = CELL_GS_X(x + 0xC0);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.left = CELL_GS_X(x + 0xC0);
    rect.right = CELL_GS_X(x + 0xEC);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    fontQueueColorState(0x80000000);
    fontQueueSprite(CELL_GS_X_SNAPPED(x + 0xB), rect.top, CELL_GS_X_SNAPPED(x + 0x10), rect.bottom);
    rect.top = CELL_GS_Y(y + 0xF);
    fontQueueColorState(0x73423732);
    for (i = 3; i >= 0; i--) {
        fontQueueLine(CELL_GS_X(x + 2), rect.top, CELL_GS_X(x + 0xA), rect.top);
        fontQueueLine(CELL_GS_X(x + 0x10), rect.top, CELL_GS_X(x + 0xBE), rect.top);
        fontQueueLine(CELL_GS_X(x + 0xC0), rect.top, CELL_GS_X(x + 0xEA), rect.top);
        rect.top += 0x16 << 4;
    }
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0xCB), CELL_GS_Y(y + 2), messageTextGet(0x3F), 0xD);
    if (lastRow) {
        sprintf(gFontNumberBuffer, "%s %s", messageTextGet(0x1F6), messageTextGet(actor->page + 0x1FB));
        xglFontDrawStringScaled((u16) CELL_GS_X(x + 0x17) & GS_PIXEL_MASK, CELL_GS_Y(y + 2), gFontNumberBuffer,
                                0xD);
    } else {
        if (actor->page >= 2) {
            sprintf(gFontNumberBuffer, "%s %s-%s", messageTextGet(0x1F4), messageTextGet(0x1F5),
                    messageTextGet(actor->page * 6 + actor->row + 0x1EE));
        } else {
            sprintf(gFontNumberBuffer, "%s %s-%d", messageTextGet(0x1F4), messageTextGet(actor->page + 0x1FB),
                    actor->row + 1);
        }
        xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x17), CELL_GS_Y(y + 2), gFontNumberBuffer,
                                0xD);
        if (skillBoardRowNibbleGet(actor->character, actor->page, actor->row) == 0xF) {
            fontQueueColorState(0x80432E7F);
            xglFontDrawStringScaled((u16) CELL_GS_X(x + 0x72) & GS_PIXEL_MASK, CELL_GS_Y(y + 2),
                                    messageTextGet(0x1F7), 0xD);
        }
    }
    xglFontPrintTitle();
    xglFontPrintScaleEscape(0xE);
    xglFontPrintShadowEffect(0, 0, 0);
    rect.top = y + 0x11; /* the box top doubles as the entry row, in cells */
    for (i = 0; i < table->filledEntryCount; i++) {
        highlighted = pagedTableGetSlotByte(table, i) >= 0x11;
        text = 0;
        nodeValue = skillBoardNodeValueGet(actor->character, actor->page, actor->row, i);
        nodeType = skillBoardNodeTypeGet(actor->character, actor->page, actor->row, i);
        if (actor->row == 7 && (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DISABLED)) {
            text = messageTextGet(0x165);
        } else if (nodeValue != 0) {
            switch (nodeType) {
            case 2:
                text = battleArtsEntryTextGet(nodeValue, 0);
                nodeType = 0;
                break;
            case 1:
                text = battleEtherEntryTextGet(nodeValue, 0);
                break;
            case 0:
                text = battlePoolEntryTextGet(nodeValue, 0);
                nodeType = 2;
                break;
            case 3:
                text = battleSpecialEntryTextGet(nodeValue, 0);
                break;
            }
            fontQueueColorState(0x80808080);
            fontDrawRectOfCell(CELL_GS_X(x + 0x12), (u16) CELL_GS_Y(rect.top) & GS_PIXEL_MASK, nodeType + 0xC);
        }
        if (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DIMMED) {
            fontQueueColorState(0x80F98980);
        } else {
            /* The alpha byte is widened before the shift: shifted as an int it loses the byte mask and the 64-bit
             * shift. */
            fontQueueColorState(((u64) (u8) ((u32) pagedTableGetSlotByte(table, i) >> 1) << 24) | 0xE3FF5F);
        }
        highlightBarDraw(CELL_GS_X(x + 0x10), (u16) CELL_GS_Y(rect.top - 1) & GS_PIXEL_MASK, 0xDC << 4, 0x16 << 4);
        fontQueueColorState(0x80808080);
        if (text != 0) {
            if (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DISABLED) {
                if (highlighted) {
                    xglFontSetColor(0x2E, 0x3D, 0x3B);
                } else {
                    xglFontSetColor(0x31, 0x31, 0x31);
                }
            } else if (highlighted) {
                if (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DIMMED) {
                    xglFontSetColor(0x40, 0x44, 0x7C);
                } else {
                    xglFontSetColor(0x5D, 0x7B, 0x76);
                }
            } else {
                xglFontSetColor(0x62, 0x62, 0x62);
            }
            xglFontPrintIndexed(x + 0x32, rect.top, text);
        }
        if (highlighted) {
            fontQueueColorState(0x80767B5D);
        } else {
            fontQueueColorState(0x80626262);
        }
        if (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DISABLED) {
            fontQueueColorState(colorBlendAverage(xglFontGetStateMask(), 0x80000000));
        }
        if (actor->row == 7 || skillBoardRowBitTest(actor->character, actor->page, actor->row, i)) {
            xglFontDrawRightAligned16(CELL_GS_X(x + 0xE2), CELL_GS_Y_SNAPPED(rect.top + 1), gNoCostText, 0x10);
        } else {
            xglFontDrawDigitsLower(CELL_GS_X(x + 0xE2), CELL_GS_Y_SNAPPED(rect.top + 1),
                                   skillBoardNodeCostGet(actor->character, actor->page, actor->row, i), 0x10);
        }
        if (skillBoardRowBitTest(actor->character, actor->page, actor->row, i)) {
            xglFontQueueHighlightPanel(CELL_GS_X(x + 0xC), (u16) CELL_GS_Y(rect.top) & GS_PIXEL_MASK, 0,
                                       (menuPulseMidGet() >> 1) + 0x40);
        }
        rect.top += 0x16;
    }
}

/* Draws the text of entry lookupEntryKey from the table lookupTableId (0 pool, 1 slot, 2 item, 3 action; any other id
 * draws no text) in the text box at (x, y) of width 0xE0. */
void entryTextBoxDrawByTable(s32 x, s32 y, s32 lookupTableId, s32 lookupEntryKey) {
    char *foundText;

    foundText = 0;
    switch (lookupTableId) {
    case 2:
        foundText = battleArtsEntryTextGet(lookupEntryKey, 1);
        break;
    case 1:
        foundText = battleEtherEntryTextGet(lookupEntryKey, 1);
        break;
    case 0:
        foundText = battlePoolEntryTextGet(lookupEntryKey, 1);
        break;
    case 3:
        foundText = battleSpecialEntryTextGet(lookupEntryKey, 1);
        break;
    }
    fontQueueColorState(0x80626262);
    entryTextBoxDrawKeepColour(x, y, foundText, 0xE0);
}


/* Draws caption captionId at cell (x, y): a box 0x29 cells wide with a second box of 0xB7 cells beside it, 0x1C high,
 * the caption icon gCaptionIconCells[captionId] and the message messageTextGet(captionId + 0xFF). */
void iconCaptionDraw(s32 x, s32 y, s32 captionId) {
    FontRect rect;
    s32 captionTop;
    s32 textY;
    s32 captionLeft; /* kept: s32, a u16 here changes the code */

    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x) + (0x29 << 4);
    rect.bottom = CELL_GS_Y(y) + (0x1C << 4);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = rect.right;
    rect.right += 0xB7 << 4;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    captionLeft = CELL_GS_X(x + 0x2D);
    captionTop = CELL_GS_Y(y + 4);
    rect.top = captionTop;
    rect.right = CELL_GS_X(x + 0x2D) + (0xB0 << 4);
    rect.left = captionLeft;
    rect.bottom = CELL_GS_Y(y + 4) + (0x14 << 4);
    textY = CELL_GS_Y(y + 7);
    fontQueueRectTwoColors(&rect, 0x803A2827, 0x3A2827, 0x101);
    fontQueueColorState(0x80808080);
    fontDrawRectOfCell(CELL_GS_X_SNAPPED(x + 6), captionTop & GS_PIXEL_MASK, gCaptionIconCells[captionId]);
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x30), textY & GS_PIXEL_MASK,
                            messageTextGet(captionId + 0xFF), 0x10);
}

/* Draws the skill-points panel of unit unitId at cell (x, y): an outer box 0xC0 cells wide, an inner box, the label of
 * message 0x12B, a colon and the unit's skill points. */
void skillPointsPanelDraw(s32 x, s32 y, s32 unitId) {
    FontRect rect;
    BattleStats *stats;

    stats = unitGetValueById(unitId);
    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0xC0);
    rect.bottom = CELL_GS_Y(y + 0x18);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = CELL_GS_X(x + 4);
    rect.top = CELL_GS_Y(y + 4);
    rect.right = CELL_GS_X(x + 0xBC);
    rect.bottom = CELL_GS_Y(y + 0x14);
    fontQueueRectTwoColors(&rect, 0x803A2827, 0x3A2827, 0x101);
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 7), CELL_GS_Y(y + 6), messageTextGet(0x12B), 0xD);
    xglFontDrawCharScaled(CELL_GS_X_SNAPPED(x + 0x78), CELL_GS_Y(y + 6), ':', 0xD);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(CELL_GS_X_SNAPPED(x + 0xB0), CELL_GS_Y_SNAPPED(y + 5), stats->killCount, 0xD);
}

/* Draws a window centred on cell x with its top at y, as wide as the wider of the two texts plus 0x20 cells. The title
 * is centred on the top line and the body centred 0x1E cells lower. Either text may be null. */
void centeredTextWindowDraw(s32 x, s32 y, const char *titleText, const char *bodyText) {
    FontRect rect;
    s32 titleWidth;
    s32 bodyWidth;
    s32 width;
    s32 left;

    titleWidth = 0;
    bodyWidth = 0;
    if (titleText != 0) {
        titleWidth = xglFontGetFormattedWidth(titleText);
    }
    if (bodyText != 0) {
        bodyWidth = xglFontGetFormattedWidth(bodyText);
    }
    width = (bodyWidth < titleWidth) ? titleWidth : bodyWidth;
    width += 0x20;
    left = CELL_GS_X(x - (width >> 1));
    rect.left = left;
    rect.top = CELL_GS_Y(y);
    rect.right = left + (width << 4);
    rect.bottom = CELL_GS_Y(y) + (0x3D << 4);
    fontQueueColorState(0x73272120);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    fontQueueColorState(0x80554643);
    fontQueueSprite(rect.left + 0x40, rect.top + 0x40, rect.right - 0x40, rect.top + 0x1B0);
    xglFontPrintTitle();
    xglFontPrintScaleEscape(0x10);
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontPrintAlphaCommand(0x44, 0, 0x80);
    if (titleText != 0) {
        xglFontSetColor(0x2D, 0x2D, 0x56);
        xglFontPrintIndexed(x - (titleWidth >> 1), y + 4, titleText);
    }
    if (bodyText != 0) {
        xglFontSetColor(0x62, 0x62, 0x62);
        xglFontPrintIndexed(x - (bodyWidth >> 1), y + 0x1E, bodyText);
    }
}

/* Draws a fixed-width window centred at cell (x, y) with a centred title and a multi-line body (either may be null). */
void multiLineTextWindowDraw(s32 x, s32 y, const char *titleText, const char *bodyText) {
    FontRect rect;
    s32 titleWidth;
    s32 lineCount;
    s32 bodyHeight;

    titleWidth = 0;
    if (titleText != 0) {
        titleWidth = xglFontGetFormattedWidth(titleText);
    }
    lineCount = xglFontCountLines(bodyText);
    bodyHeight = lineCount * 0x180;
    lineCount += 2;
    /* kept: the offset goes inside CELL_GS_X; CELL_GS_X(x) - (0xE0 << 4) changes the code. */
    rect.left = CELL_GS_X(x - 0xE0);
    rect.right = rect.left + (0x1C0 << 4);
    rect.top = CELL_GS_Y(y) - (bodyHeight >> 1);
    rect.bottom = rect.top + bodyHeight + (0x3D << 4);
    fontQueueColorState(0x73272120);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    fontQueueColorState(0x80554643);
    fontQueueSprite(rect.left + 0x40, rect.top + 0x40, rect.right - 0x40, rect.top + 0x1B0);
    rect.bottom = rect.top + 0x1E0;
    fontQueueColorState(0x73423732);
    /* kept: do/while, so the test sits at the bottom of the loop. */
    if (lineCount > 0) {
        do {
            fontQueueLine(rect.left + 0x20, rect.bottom, rect.right - 0x20, rect.bottom);
            rect.bottom += 0x180;
        } while (--lineCount != 0);
    }
    xglFontPrintTitle();
    xglFontPrintScaleEscape(0x10);
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontPrintAlphaCommand(0x44, 0, 0x80);
    /* rect.top becomes the cell row of the box top for the texts. */
    rect.top = GS_CELL_Y(rect.top);
    if (titleText != 0) {
        xglFontSetColor(0x2D, 0x2D, 0x56);
        xglFontPrintIndexed(x - (titleWidth >> 1), rect.top + 4, titleText);
    }
    if (bodyText != 0) {
        xglFontPrintScaleEscape(0xF);
        xglFontSetColor(0x62, 0x62, 0x62);
        xglFontPrintIndexed(x - 0xD8, rect.top + 0x1F, bodyText);
    }
}

/* Draws the help bar at cell (x, y): a box starting at x + 0x20 that is minWidth cells wide (0x90 when 0, widened to fit
 * text), a dark frame with a highlight panel and, when text is not null, the text at x + 0x2C. */
void helpBarDraw(s32 x, s32 y, const char *text, s32 minWidth) {
    FontRect rect;
    s32 width;
    s32 textWidth;
    s32 left;

    width = (minWidth != 0) ? minWidth : 0x90;
    if (text != 0) {
        textWidth = (xglFontGetFormattedWidth(text) * 14 >> 4) + 0x20;
        if (width < textWidth) {
            width = textWidth;
        }
    }
    left = CELL_GS_X(x + 0x20);
    rect.left = left;
    rect.top = CELL_GS_Y(y);
    rect.right = left + (width << 4);
    rect.bottom = CELL_GS_Y(y) + (0x19 << 4);
    xglFontDrawDefault(&rect, 0);
    rect.left = CELL_GS_X(x);
    rect.right = CELL_GS_X(x) + (0x1B << 4);
    fontQueueColorState(0x73514442);
    xglFontDrawBoxBlend(&rect, 2, 0x734B3E3E, 1);
    fontQueueColorState(0x80000000);
    fontQueueSprite(CELL_GS_X_SNAPPED(x + 0x1B), rect.top, left & GS_PIXEL_MASK, rect.bottom);
    xglFontQueueHighlightPanel(CELL_GS_X_SNAPPED(x + 0x1C), CELL_GS_Y_SNAPPED(y + 3), 1, 0x80);
    if (text != 0) {
        xglFontPrintTitle();
        xglFontPrintScaleEscape(0xE);
        xglFontPrintShadowEffect(0, 0, 0);
        xglFontPrintIndexed(x + 0x2C, y + 2, text);
    }
}

/* Sets the help-bar text that helpBarTextFlush draws; null clears it. */
void helpBarTextSet(const char *value) {
    gHelpBarText = value;
}

/* Draws the help-bar text, if one is set, on cell row 0xB. */
void helpBarTextFlush(void) {
    if (gHelpBarText != 0) {
        helpBarDraw(0, 0xB, gHelpBarText, 0);
    }
}



/* Draws a level frame for rect: the framed outline at rect->left + 0x100 with the level byte >> 1, a 0xB0-wide
 * box at rect->left, a sprite beside it and the highlight panel at (rect->left + 0xC0, rect->top + 0x30). dimmed != 0
 * selects the dimmed frame colour. */
void rectDrawLevelFrame(FontRect *rect, s32 level, s32 dimmed) {
    FontRect rectCopy;
    s32 frameLeft;
    u16 rectY;
    u16 rectRight;
    u16 rectBottom;
    u16 rectX;
    u16 left;
    u16 top;
    u32 levelByte;

    levelByte = level & 0xFF;
    rectY = rect->top;
    rectRight = rect->right;
    rectBottom = rect->bottom;
    frameLeft = rect->left + 0x100;
    rectCopy.left = frameLeft;
    rectCopy.top = rectY;
    rectCopy.right = rectRight;
    rectCopy.bottom = rectBottom;
    xglFontDrawFramedRect(&rectCopy, levelByte >> 1, ((dimmed != 0) ? (0xF98980) : (0xA8B234)));
    rectX = rect->left;
    rectCopy.left = rectX;
    rectCopy.right = rectX + 0xB0;
    fontQueueColorState(0x73514442);
    xglFontDrawBoxBlend(&rectCopy, 2, 0x734B3E3E, 1);
    fontQueueColorState(0x80000000);
    left = rect->left;
    top = rect->top;
    fontQueueSprite((left + 0xB0) & 0xFFFF, top, (left + 0x110) & 0xFFFF, (top + 0x190) & 0xFFFF);
    xglFontQueueHighlightPanel((rect->left + 0xC0) & 0xFFFF, (rect->top + 0x30) & 0xFFFF, dimmed, levelByte);
}

/* The same frame as rectDrawLevelFrame, but the highlight panel always gets shade 0x80 instead of the level byte. */
void rectDrawLevelFrameFixed(FontRect *rect, s32 level, s32 dimmed) {
    FontRect rectCopy;
    s32 frameLeft;
    u16 rectHeight;
    u16 rectRight;
    u16 rectY;
    u16 rectX;
    u16 left;
    u16 top;
    u32 levelByte;

    rectY = rect->top;
    levelByte = level & 0xFF;
    rectRight = rect->right;
    rectHeight = rect->bottom;
    frameLeft = rect->left + 0x100;
    rectCopy.left = frameLeft;
    rectCopy.top = rectY;
    rectCopy.right = rectRight;
    rectCopy.bottom = rectHeight;
    xglFontDrawFramedRect(&rectCopy, levelByte >> 1, ((dimmed != 0) ? (0xF98980) : (0xA8B234)));
    rectX = rect->left;
    rectCopy.left = rectX;
    rectCopy.right = rectX + 0xB0;
    fontQueueColorState(0x73514442);
    xglFontDrawBoxBlend(&rectCopy, 2, 0x734B3E3E, 1);
    fontQueueColorState(0x80000000);
    left = rect->left;
    top = rect->top;
    fontQueueSprite((left + 0xB0) & 0xFFFF, top, (left + 0x110) & 0xFFFF, (top + 0x190) & 0xFFFF);
    xglFontQueueHighlightPanel((rect->left + 0xC0) & 0xFFFF, (rect->top + 0x30) & 0xFFFF, dimmed, 0x80);
}


/* Draws the page of a PagedTable at cell (x, y) plus its text box origin: a level frame and the text of each entry,
 * fading the entries in one after the other as reveal grows (each entry starts 4 steps later per row of distance
 * from the cursor). Entries are laid out in a row when altPageSize has bit 3 set, else in a column, wrapping after
 * a page; a key with PAGED_TABLE_KEY_RULE leaves an extra gap after its entry. */
void pagedTableDrawPage(PagedTable *table, s32 x, s32 y, s32 reveal) {
    s32 i;
    s32 startX;
    s32 startY;
    s32 rowIndex;
    s32 pageLength;
    s32 entry;
    s32 delay;
    s32 textFade;
    s32 highlightFade;
    s32 frameFade;
    u8 level;
    u8 green;
    u8 blue;
    char *text;
    FontRect rect;

    if (table->capacity == 0) {
        return;
    }
    rowIndex = 0;
    x += table->textBox[0];
    y += table->textBox[1];
    entry = table->firstVisible;
    pageLength = pagedTableGetPageLength(table);
    startX = x;
    startY = y;
    xglFontSetAlphaScale(xglFontScaleAlpha(reveal < 0x10 ? (u8) (reveal << 3) : 0x80));
    for (i = 0; i < pageLength; i++, entry++) {
        delay = (entry - table->cursor < 0 ? table->cursor - entry : entry - table->cursor) * 4;
        if (entry >= table->filledEntryCount) {
            break;
        }
        if (reveal < delay + 0x10) {
            textFade = 0;
        } else if (reveal < delay + 0x20) {
            textFade = reveal - delay - 0x10;
        } else {
            textFade = 0x10;
        }
        if (reveal < delay + 0x20) {
            highlightFade = 0;
        } else if (reveal < delay + 0x30) {
            highlightFade = reveal - delay - 0x20;
        } else {
            highlightFade = 0x10;
        }
        frameFade = reveal - pagedTableGetPageLength(table) * 4 - 8;
        if (frameFade < 0) {
            frameFade = 0;
        } else if (frameFade > 0x10) {
            frameFade = 0x10;
        }
        rect.left = CELL_GS_X(x);
        rect.top = CELL_GS_Y(y);
        rect.right = rect.left + (table->headerSize << 4);
        rect.bottom = rect.top + (table->headerOffset << 4);
        switch (table->entryKeys[entry].flags & PAGED_TABLE_KEY_KIND_MASK) {
        case 1:
        default:
            text = table->entryPointers[entry];
            break;
        case 5:
            text = messageTextGet((s32) table->entryPointers[entry]);
            break;
        }
        if (!(table->entryKeys[entry].flags & PAGED_TABLE_KEY_HIDDEN)) {
            if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_FIXED_FRAME) {
                level = (pagedTableGetSlotByte(table, entry) * frameFade) >> 4;
                rectDrawLevelFrameFixed(&rect, level,
                                        table->cursor != entry ||
                                            (table->entryKeys[entry].flags & PAGED_TABLE_KEY_DIMMED));
            } else {
                level = (pagedTableGetSlotByte(table, entry) * frameFade) >> 4;
                rectDrawLevelFrame(&rect, level, table->entryKeys[entry].flags & PAGED_TABLE_KEY_DIMMED);
            }
        }
        xglFontDepthIndexAdd(2);
        if (text != 0 && !(table->entryKeys[entry].flags & PAGED_TABLE_KEY_HIDDEN)) {
            xglFontPrintTitle();
            xglFontPrintScaleEscape(0x10);
            xglFontPrintShadowEffect(0, 0, 0);
            xglFontPrintAlphaCommand(0x44, 0, (u8) (((textFade << 3) * pagedTableGetFlagByte(table, entry)) >> 7));
            if (highlightFade != 0) {
                if (entry == table->cursor) {
                    if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_DIMMED) {
                        xglFontSetColor(0x40, 0x44, 0x7C);
                    } else {
                        green = ((pagedTableGetSlotByte(table, entry) * 0x19) >> 7) + 0x62;
                        blue = ((pagedTableGetSlotByte(table, entry) * 0x14) >> 7) + 0x62;
                        xglFontSetColor(0x62, green, blue);
                    }
                } else {
                    xglFontSetColor(0x62, 0x62, 0x62);
                }
            } else {
                xglFontSetColor(0x70, 0x70, 0x80);
            }
            xglFontPrintIndexed(x + 0x1C, y + 1, text);
            if (table->cursor < entry) {
                fontQueueScissor(x, y, x + table->headerSize - 1, y + ((table->headerOffset * textFade) >> 4) - 1);
            } else if (entry < table->cursor) {
                fontQueueScissor(x, y + ((table->headerOffset * (0x10 - textFade)) >> 4), x + table->headerSize - 1,
                                 y + table->headerOffset - 1);
            } else if (textFade == 0) {
                fontQueueScissor(0, 0, 0, 0);
            }
            if (reveal < 0x80) {
                xglFontResetState();
            }
            fontQueueFullScissor();
        }
        rowIndex++;
        if (table->navOptions & 8) {
            if (rowIndex == pagedTableGetPageLength(table)) {
                rowIndex = 0;
                x = startX;
            } else {
                x += table->headerSize;
                if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_RULE) {
                    x += table->headerOffset;
                }
            }
        } else {
            if (rowIndex == pagedTableGetPageLength(table)) {
                rowIndex = 0;
                y = startY;
            } else {
                y += table->headerOffset;
                if (table->entryKeys[entry].flags & PAGED_TABLE_KEY_RULE) {
                    y += table->headerOffset;
                }
            }
        }
    }
    xglFontSetAlphaScale(0x80);
    fontQueueDepthTest(0);
}

/* Row of pageCount page markers ending left of position, with an arrow sprite at each end. With a label, marker
   selectedPage is lit and the label is drawn on a shade (alpha from menuPulseFastGet) above it; without one the row
   is dimmed. */
void pageTabsDraw(ScreenPoint *position, s32 selectedPage, s32 pageCount, const char *label) {
    GlyphRect marker;
    ScreenPoint arrowPosition;
    u16 rowX;
    u16 labelX;
    s32 page;

    rowX = position->x - (pageCount << 7) - 0x220;
    marker.screenY = position->y + 0x30;
    marker.screenX = rowX + 0x110;
    if (label != 0) {
        fontQueueColorState(0x80808080);
    } else {
        fontQueueColorState(0x73808080);
    }
    marker.clutOffset = 0x33C;
    marker.texU = 0xEA0;
    marker.width = 0x80;
    marker.height = 0xB0;
    marker.unmodeled_E = 0;
    for (page = 0; page < pageCount; page++) {
        if (page == selectedPage && label != 0) {
            marker.texV = 0x570;
        } else {
            marker.texV = 0x620;
        }
        xglFontQueueGlyphRect(&marker);
        marker.screenX += 0x80;
    }
    if (label != 0) {
        labelX = rowX + (selectedPage << 7);
        /* Widened to u64: the plain 32-bit shift gives sll/addu instead of dsll and the sign extension to int. */
        fontQueueColorState(((u64) ((menuPulseFastGet() >> 1) + 0x30) << 24) | 0xAC5B5A);
        xglFontQueueShadeSprite(labelX + 0xA8, position->y - 0x18, 0x140, 0x150);
        labelX += 0x150 - xglFontTextWidth(label, 14) * 8;
        fontQueueColorState(0x80562E2D);
        xglFontDrawStringScaled(labelX, position->y + 0xD0, label, 14);
        fontQueueColorState(0x80562E2D);
    } else {
        fontQueueColorState(0x40562E2D);
    }
    arrowPosition.x = rowX;
    arrowPosition.y = position->y + 0x30;
    fontDrawRotatedSpriteU160(&arrowPosition, 3, 0x60, 0xB0);
    arrowPosition.x = position->x - 0x60;
    fontDrawRotatedSpriteU160(&arrowPosition, 1, 0x60, 0xB0);
}

/* Draws a vertical scrollbar inside rect for totalCount items with visibleCount visible starting at scrollIndex. */
void scrollBarDraw(FontRect *rect, s32 totalCount, s32 visibleCount, s32 scrollIndex) {
    FontRect bar;
    u16 width;
    u16 trackHeight;

    if (totalCount <= 0) {
        totalCount = 1;
    }
    width = rect->right - rect->left;
    trackHeight = rect->bottom - rect->top - 0x200;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(rect, 2, 0x73312A29, 1);
    fontQueueColorState(0x80562E2D);
    bar.left = rect->left + (width >> 1) - 0x40;
    bar.top = rect->top + 0x40;
    /* fontDrawRotatedSpriteU160 reads only the point's left and top: the two arrow sprites share bar's position. */
    fontDrawRotatedSpriteU160((ScreenPoint *) &bar, 0, 0x80, 0x80);
    bar.top = rect->bottom - 0xC0;
    fontDrawRotatedSpriteU160((ScreenPoint *) &bar, 2, 0x80, 0x80);
    width -= 0x80;
    bar.left = rect->left + 0x40;
    bar.top = rect->top + 0xE0;
    bar.right = bar.left + width + 0x10;
    bar.bottom = bar.top + trackHeight + 0x30;
    fontQueueColorState(0x80000000);
    fontDrawFramedRect(&bar, 0x11, 0, 0);
    if (visibleCount > totalCount) {
        visibleCount = totalCount;
    }
    bar.left = rect->left + 0x50;
    bar.top = rect->top + (trackHeight * scrollIndex) / totalCount + 0x100;
    bar.right = bar.left + width - 0x20;
    bar.bottom = (trackHeight * visibleCount) / totalCount;
    bar.bottom += bar.top;
    if (bar.bottom > rect->bottom - 0x100) {
        bar.bottom = rect->bottom - 0x100;
    }
    fontQueueColorState(0x73312A29);
    xglFontDrawBoxBlend(&bar, 0x12, 0x7378635F, 1);
}

/* Caption box at cell (x, y) with message 0x5B and up to two glyph pair slots. */
void rectDrawCaptionPairBox(s32 x, s32 y, s32 firstPair, s32 secondPair) {
    FontRect rect;
    char *caption;

    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0xAC);
    rect.bottom = CELL_GS_Y(y + 0x2A);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 0x23, 0, 0);
    fontQueueColorState(0x80545934);
    caption = messageTextGet(0x5B);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x11), CELL_GS_Y_SNAPPED(y + 0xF), caption, 0xD);
    fontQueueColorState(0x80808080);
    rect.top = CELL_GS_Y(y + 5);
    if (secondPair > 0) {
        rect.left = CELL_GS_X(x + 0x4F);
    } else {
        rect.left = CELL_GS_X(x + 0x66);
    }
    /* The pair slot position is the rect's first two halfwords: left and top. */
    portraitDrawPairHalf((ScreenPoint *) &rect, firstPair);
    if (secondPair != 0) {
        rect.left = CELL_GS_X(x + 0x7F);
        portraitDrawPairHalf((ScreenPoint *) &rect, secondPair);
    }
}

/* Draws a boxed value at cell (cellX, cellY): the number, then message 0x5C as its label beside it. */
void labelledValueBoxDraw(s32 cellX, s32 cellY, s32 number) {
    FontRect box;
    char *label;
    box.left = CELL_GS_X(cellX);
    box.top = CELL_GS_Y(cellY);
    box.right = CELL_GS_X(cellX + 0xAC);
    box.bottom = CELL_GS_Y(cellY + 0x1D);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&box, 0x23, 0, 0);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(CELL_GS_X_SNAPPED(cellX + 0x91), CELL_GS_Y_SNAPPED(cellY + 7), number, 0x10);
    label = messageTextGet(0x5C);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(cellX + 0x95), CELL_GS_Y_SNAPPED(cellY + 9), label, 0x10);
}

/* Draws a boxed play-time (HHH:MM:SS, clamped to 999:59:59) at cell (x, y). */
void playTimeBoxDraw(s32 x, s32 y, u32 totalSeconds) {
    FontRect rect;
    u16 digitY;
    u16 colonY;

    /* The offsets go inside CELL_GS_X/Y here and below: CELL_GS_X(x) + (n << 4) changes the code. */
    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0xAC);
    rect.bottom = CELL_GS_Y(y + 0x1D);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 0x23, 0, 0);
    fontQueueColorState(0x80626262);
    if (totalSeconds > 3599999U) {
        totalSeconds = 3599999U;
    }
    digitY = CELL_GS_Y(y + 7);
    xglFontDrawDigitsMinTwo(CELL_GS_X_SNAPPED(x + 0xA0), digitY, totalSeconds % 60U, 0x10);
    totalSeconds /= 60U;
    xglFontDrawDigitsMinTwo(CELL_GS_X_SNAPPED(x + 0x80), digitY, totalSeconds % 60U, 0x10);
    totalSeconds /= 60U;
    xglFontDrawDigits(CELL_GS_X_SNAPPED(x + 0x5F), digitY, totalSeconds, 0x10);
    colonY = CELL_GS_Y(y + 8);
    xglFontDrawCharScaled(CELL_GS_X_SNAPPED(x + 0x62), colonY, ':', 0x10);
    xglFontDrawCharScaled(CELL_GS_X_SNAPPED(x + 0x83), colonY, ':', 0x10);
}

/* Stores shownStat as the stat index gStatusCardShownStat that the status card draws (called by itemPageUpdate and
   mainMenuFree). */
void statusCardShownStatSet(u8 shownStat) {
    gStatusCardShownStat = shownStat;
}

/* Roster entry ids: 1 to 12 are characters, 13 to 17 are units. */
#define ROSTER_ID_FIRST_CHARACTER 1
#define ROSTER_ID_LAST_CHARACTER 12
#define ROSTER_ID_FIRST_UNIT 13
#define ROSTER_ID_LAST_UNIT 17
/* Card pitch of the roster column: 73 in the wide layout, 48 in the narrow one. */
#define ROSTER_CARD_PITCH_WIDE 73
#define ROSTER_CARD_PITCH_NARROW 48

/* The placement of the character status card. */
const StatusCardLayout gCharacterStatusCardLayouts[1] = {
    { 0x0000, 0x0000, 0x0D30, 0x0300, { 0xFE00, 0x0000 },
      { .character = { { 0x0740, 0x0070 }, { 0x0020, 0x0060 }, 0x0013, 0x0004, { 0x0A60, 0x0070 }, { 0x0050, 0x01D0 },
                       { 0x0780, 0x01D0 }, { 0x03F0, 0x01A0 }, { 0x0A60, 0x01A0 } } } },
};

/* Draws the status card of character (roster ids 1 to 12) at position with the placement layout picks: box, portrait,
   cursor mark or '*', level gauge and level, then HP and EP (with extended set, the experience points and those left to
   the next level instead; with gStatusCardShownStat set, the one stat it selects), and the name. highlight sets the
   alpha of the two gradient fills: its high byte for the first, its low byte for the second, each halved. */
void characterStatusCardDraw(ScreenPoint *position, s32 character, s32 layout, s32 highlight, s32 extended) {
    FontRect rect;
    u32 colours[2];
    BattleStats *stats;
    ExpRecord *record;
    const StatusCardLayout *card;
    s32 expForLevel;
    char *caption;
    s32 digits;

    card = &gCharacterStatusCardLayouts[layout];
    stats = unitGetValueById(character);
    record = expRecordGet(character);
    rect.left = position->x + card->boxX;
    rect.top = position->y + card->boxY;
    rect.right = rect.left + card->boxWidth;
    rect.bottom = rect.top + card->boxHeight;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    colours[0] = GS_SET_RGBAQ(0x2F, 0x80, 0x71, highlight >> 9, 0);
    colours[1] = GS_SET_RGBAQ(0x2F, 0x80, 0x71, 0, 0);
    fontQueueRectFourColors(&rect, colours, 0x101);
    colours[0] = GS_SET_RGBAQ(0x50, 0x54, 0x80, 0, 0);
    colours[1] = GS_SET_RGBAQ(0x50, 0x54, 0x80, (highlight & 0xFF) >> 1, 0);
    fontQueueRectFourColors(&rect, colours, 0x101);
    fontQueueColorState(0x80808080);
    /* rect's left/top are the point the glyph drawer reads. */
    rect.left = position->x + card->portrait.x;
    rect.top = position->y + card->portrait.y;
    portraitDrawCrop48((ScreenPoint *) &rect, character);
    rect.left = position->x + card->boxX + (3 << 4);
    rect.top = position->y + card->boxY + (4 << 4);
    rect.right = rect.left + card->boxWidth - (5 << 4);
    rect.bottom = rect.top + (0x12 << 4);
    /* Characters 8 to 12 take the brown fill, 1 to 7 the dark one. */
    fontQueueRectTwoColors(&rect, character >= 8 ? 0x584130 : 0x3A2827, character >= 8 ? 0x80584130 : 0x803A2827,
                           0x101);
    if (battleRosterCursorEntryIdGet(0) == character) {
        fontQueueColorState(0x80808080);
        fontDrawAtlasCell(position->x + card->character.cursorMark.x,
                          position->y + card->character.cursorMark.y - (1 << 4), 5);
    } else {
        fontQueueColorState(0x80804443);
        xglFontDrawCharScaled(position->x + card->character.cursorMark.x, position->y + card->character.cursorMark.y,
                              '*', 0x10);
    }
    fontQueueColorState(0x80808080);
    expForLevel = ((PackedExpWord *) battleExpNeededGet(stats->expLevel))->expForLevel;
    if (expForLevel != 0) {
        xglFontQueueLevelGauge(position->x + card->character.gauge.x, position->y + card->character.gauge.y,
                               (expForLevel - record->expToNext) * 40 / expForLevel, 0);
    }
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(position->x + card->character.levelCaption.x, position->y + card->character.levelCaption.y,
                            messageTextGet(0x3C), 0xD);
    if (extended) {
        xglFontDrawStringScaled(position->x + (5 << 4), position->y + card->character.hpCaption.y, messageTextGet(0x3F),
                                0xD);
        xglFontDrawStringScaled(position->x + (0x53 << 4), position->y + card->character.epCaption.y,
                                messageTextGet(0x5D), 0xD);
    } else if (gStatusCardShownStat == 0) {
        xglFontDrawStringScaled(position->x + card->character.hpCaption.x, position->y + card->character.hpCaption.y,
                                messageTextGet(0x3D), 0xD);
        xglFontDrawStringScaled(position->x + card->character.epCaption.x, position->y + card->character.epCaption.y,
                                messageTextGet(0x3E), 0xD);
    } else {
        caption = 0;
        switch (gStatusCardShownStat) {
        case 1:
            caption = messageTextGet(0x41);
            break;
        case 2:
            caption = messageTextGet(0x42);
            break;
        case 3:
            caption = messageTextGet(0x43);
            break;
        case 4:
            caption = messageTextGet(0x44);
            break;
        case 5:
            caption = messageTextGet(0x46);
            break;
        case 6:
            caption = messageTextGet(0x47);
            break;
        case 7:
            caption = messageTextGet(0x45);
            break;
        case 8:
            caption = messageTextGet(0x48);
            break;
        case 9:
            caption = messageTextGet(0x49);
            break;
        }
        if (caption != 0) {
            xglFontDrawStringScaled(position->x + card->character.hpCaption.x,
                                    position->y + card->character.hpCaption.y, caption, 0xD);
        }
    }
    fontQueueColorState(0x80AC5B5A);
    xglFontDrawUnsignedNumber(position->x + card->character.levelCaption.x + (0x13 << 4),
                              position->y + card->character.levelCaption.y - (2 << 4), stats->expLevel, 0xF);
    if (extended) {
        fontQueueColorState(0x80626262);
        xglFontDrawUnsignedNumber(position->x + (0x1B << 4), position->y + card->character.epValue.y, record->skillPoints,
                                  0x10);
        xglFontDrawUnsignedNumber(position->x + (0x90 << 4), position->y + card->character.hpValue.y, record->expToNext,
                                  0x10);
    } else if (gStatusCardShownStat == 0) {
        fontQueueColorState(0x80626262);
        xglFontQueueCursorSprite(position->x + card->character.epValue.x, position->y + card->character.epValue.y,
                                 0x10);
        xglFontDrawDigits(position->x + card->character.epValue.x + (2 << 4), position->y + card->character.epValue.y,
                          stats->ep, 0x10);
        xglFontDrawUnsignedNumber(position->x + card->character.epValue.x + (8 << 4),
                                  position->y + card->character.epValue.y, stats->maxEp, 0x10);
        if (stats->hp <= 0) {
            fontQueueColorState(CHARACTER_PANEL_HP_CRITICAL_COLOUR);
        } else if (stats->hp * 4 <= stats->maxHp) {
            fontQueueColorState(CHARACTER_PANEL_HP_LOW_COLOUR);
        }
        xglFontQueueCursorSprite(position->x + card->character.hpValue.x, position->y + card->character.hpValue.y,
                                 0x10);
        xglFontDrawDigits(position->x + card->character.hpValue.x + (2 << 4), position->y + card->character.hpValue.y,
                          stats->hp, 0x10);
        xglFontDrawUnsignedNumber(position->x + card->character.hpValue.x + (8 << 4),
                                  position->y + card->character.hpValue.y, stats->maxHp, 0x10);
    } else {
        fontQueueColorState(0x80626262);
        switch (gStatusCardShownStat) {
        case 1:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->physAttack, 0x10);
            break;
        case 2:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->physDefence, 0x10);
            break;
        case 3:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->hitRate, 0x10);
            break;
        case 4:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->evadeRate, 0x10);
            break;
        case 5:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->magAttack, 0x10);
            break;
        case 6:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->magDefence, 0x10);
            break;
        case 7:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->speed, 0x10);
            break;
        case 8:
            xglFontDrawUnsignedNumber(position->x + (0x30 << 4), position->y + card->character.epValue.y,
                                      stats->critRate, 0x10);
            break;
        case 9:
            digits = xglFontDrawUnsignedNumber(position->x + (0x50 << 4), position->y + card->character.epValue.y,
                                               stats->gaugePercent, 0x10);
            fontDrawSprite17(position->x + (digits << 4) + (0x54 << 4), position->y + card->character.epValue.y);
            break;
        }
    }
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontSetColor(0x5A, 0x5B, 0xAC);
    xglFontPrintScaleEscape(0xC);
    xglFontPrintIndexed(GS_CELL_X(position->x) + card->character.nameCellX,
                        GS_CELL_Y(position->y) + card->character.nameCellY, batUnitNameGet(character));
}

/* The placement of the unit status card. */
const StatusCardLayout gUnitStatusCardLayouts[1] = {
    { 0x0000, 0x0000, 0x0D30, 0x0490, { 0xFE00, 0x0040 },
      { .unit = { { 0x0020, 0x0060 }, 0x0013, 0x0004, { 0x0060, 0x01D0 }, { 0x0060, 0x0320 }, { 0x04A0, 0x01B0 },
                  { 0x04A0, 0x0300 }, { { 0x08B0, 0x0190 }, { 0x0AD0, 0x0190 } } } } },
};

/* Draws the status card of unit (roster ids 13 to 17) at position with the placement layout picks; highlight sets the
   alpha of the two gradient fills. */
void unitStatusCardDraw(ScreenPoint *position, s32 unit, s32 layout, s32 highlight) {
    FontRect rect;
    u32 colours[2];
    const StatusCardLayout *card;
    BattleStats *stats;
    s32 linkedEntry;

    card = &gUnitStatusCardLayouts[layout];
    stats = unitGetValueById(unit);
    rect.left = position->x + card->boxX;
    rect.top = position->y + card->boxY;
    rect.right = rect.left + card->boxWidth;
    rect.bottom = rect.top + card->boxHeight;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    colours[0] = GS_SET_RGBAQ(0x2F, 0x80, 0x71, highlight >> 9, 0);
    colours[1] = GS_SET_RGBAQ(0x2F, 0x80, 0x71, 0, 0);
    fontQueueRectFourColors(&rect, colours, 0x101);
    colours[0] = GS_SET_RGBAQ(0x50, 0x54, 0x80, 0, 0);
    colours[1] = GS_SET_RGBAQ(0x50, 0x54, 0x80, (highlight & 0xFF) >> 1, 0);
    fontQueueRectFourColors(&rect, colours, 0x101);
    fontQueueColorState(0x80808080);
    /* rect's left/top are the point the glyph drawers read. */
    rect.left = position->x + card->portrait.x;
    rect.top = position->y + card->portrait.y;
    portraitDrawFull((ScreenPoint *) &rect, unit);
    linkedEntry = battleRosterLinkedEntryIdGet(unit, 0);
    rect.left = position->x + card->unit.linkedGlyphs[0].x;
    rect.top = position->y + card->unit.linkedGlyphs[0].y;
    if (linkedEntry != 0) {
        portraitDrawCrop43((ScreenPoint *) &rect, linkedEntry);
    }
    rect.left = position->x + card->unit.linkedGlyphs[1].x;
    rect.top = position->y + card->unit.linkedGlyphs[1].y;
    linkedEntry = battleRosterLinkedEntryIdGet(unit, 1);
    if (linkedEntry != 0) {
        portraitDrawCrop43((ScreenPoint *) &rect, linkedEntry);
    }
    rect.left = position->x + card->boxX + (3 << 4);
    rect.top = position->y + card->boxY + (4 << 4);
    rect.right = rect.left + card->boxWidth - (5 << 4);
    rect.bottom = position->y + card->boxY + (0x16 << 4);
    fontQueueRectTwoColors(&rect, 0x3A2827, 0x803A2827, 0x101);
    if (battleRosterCursorEntryIdGet(1) == unit) {
        fontQueueColorState(0x80808080);
        fontDrawAtlasCell(position->x + card->unit.cursorMark.x, position->y + card->unit.cursorMark.y - (1 << 4), 5);
    } else {
        fontQueueColorState(0x80804443);
        xglFontDrawCharScaled(position->x + card->unit.cursorMark.x, position->y + card->unit.cursorMark.y, '*', 0x10);
    }
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(position->x + card->unit.hpCaption.x, position->y + card->unit.hpCaption.y,
                            messageTextGet(0x3D), 0xD);
    xglFontDrawStringScaled(position->x + card->unit.epCaption.x, position->y + card->unit.epCaption.y,
                            messageTextGet(0x4C), 0xD);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(position->x + card->unit.epValue.x + (2 << 4), position->y + card->unit.epValue.y, stats->maxEp,
                      0x10);
    if (stats->hp <= 0) {
        fontQueueColorState(CHARACTER_PANEL_HP_CRITICAL_COLOUR);
    } else if (stats->maxHp >= stats->hp * 4) {
        fontQueueColorState(CHARACTER_PANEL_HP_LOW_COLOUR);
    }
    xglFontQueueCursorSprite(position->x + card->unit.hpValue.x, position->y + card->unit.hpValue.y, 0x10);
    xglFontDrawDigits(position->x + card->unit.hpValue.x + (2 << 4), position->y + card->unit.hpValue.y, stats->hp,
                      0x10);
    xglFontDrawUnsignedNumber(position->x + card->unit.hpValue.x + (8 << 4), position->y + card->unit.hpValue.y,
                              stats->maxHp, 0x10);
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontSetColor(0x5A, 0x5B, 0xAC);
    xglFontPrintScaleEscape(0xC);
    xglFontPrintIndexed(GS_CELL_X(position->x) + card->unit.nameCellX,
                        GS_CELL_Y(position->y) + card->unit.nameCellY, batUnitNameGet(unit));
}

/* Draws the status card of roster entry entryId at position: ids 1 to 12 are characters, 13 to 17 are units. */
void rosterEntryStatusCardDraw(ScreenPoint *position, s32 entryId, s32 layout, s32 highlight, s32 extended) {
    if (entryId >= ROSTER_ID_FIRST_CHARACTER && entryId <= ROSTER_ID_LAST_CHARACTER) {
        characterStatusCardDraw(position, entryId, layout, highlight, extended);
    }
    if (entryId >= ROSTER_ID_FIRST_UNIT && entryId <= ROSTER_ID_LAST_UNIT) {
        unitStatusCardDraw(position, entryId, layout, highlight);
    }
}

/* Top y of the card of roster entry index: entries 0-2 start at 0x2F, later
   ones at 0x4D (wide layout, spaced 73 apart) or 0x34 (narrow layout, spaced 48 apart). */
s32 rosterCardYGet(s32 wideLayout, s32 index) {
    s32 cardY;
    cardY = 0x2F;
    if (index >= 3) {
        cardY = 0x4D;
        if (wideLayout == 0) {
            cardY = 0x34;
        }
    }
    if (wideLayout != 0) {
        cardY += index * ROSTER_CARD_PITCH_WIDE;
    } else {
        cardY += index * ROSTER_CARD_PITCH_NARROW;
    }
    return cardY;
}

/* Draws the status cards of roster flags & 1 in a column at cell x: a red bar under the first entries and a blue bar
   under the rest, one card per entry (highlight from the slot bytes of both tables, unless flags & 2), then the
   cursor frames of secondaryTable and of primaryTable (rotated corner sprites when flags & 2). */
void rosterCardsDraw(s32 x, s32 flags, PagedTable *primaryTable, PagedTable *secondaryTable) {
    ScreenPoint point;
    s32 rosterIndex;
    u8 colorScale;
    s32 entryCount;
    s32 redRows;
    s32 blueRows;
    s32 highlight;
    s32 slot;
    s32 i;

    rosterIndex = flags & 1;
    colorScale = xglFontGetColorScale();
    entryCount = battleRosterEntryIdCountGet(rosterIndex);
    if (rosterIndex) {
        if (entryCount < 4) {
            redRows = entryCount * ROSTER_CARD_PITCH_WIDE;
            blueRows = 0;
        } else {
            redRows = 0xDB;
            blueRows = 0x67;
        }
    } else if (entryCount < 4) {
        redRows = entryCount * ROSTER_CARD_PITCH_NARROW;
        blueRows = 0;
    } else {
        redRows = 0x90;
        blueRows = entryCount * ROSTER_CARD_PITCH_NARROW - 0x90;
    }
    if (redRows > 0 && redRows < 0x6A) {
        redRows = 0x6A;
    }
    if (blueRows > 0 && blueRows < 0x6A) {
        blueRows = 0x6A;
    }
    if (rosterIndex) {
        if (redRows > 0) {
            xglFontQueueBarRed(CELL_GS_X_SNAPPED(x), CELL_GS_Y(0x2F), redRows);
        }
        if (blueRows > 0) {
            xglFontQueueBarBlue(CELL_GS_X_SNAPPED(x), CELL_GS_Y(0x119), blueRows);
        }
    } else {
        if (redRows > 0) {
            xglFontQueueBarRed(CELL_GS_X_SNAPPED(x), CELL_GS_Y(0x2F), redRows);
        }
        if (blueRows > 0) {
            xglFontQueueBarBlue(CELL_GS_X_SNAPPED(x), CELL_GS_Y(0xC4), blueRows);
        }
    }
    /* The cell sums are shifted here and below; CELL_GS_X(x) + (n << 4) keeps x << 4 in a saved register instead. */
    point.x = CELL_GS_X(x + 0x2C);
    /* The cards stack vertically: the roster column offset is the card's y. */
    for (i = 0; i < entryCount; i++) {
        point.y = CELL_GS_Y(rosterCardYGet(rosterIndex, i));
        highlight = 0;
        if (primaryTable != 0 && !(flags & 2)) {
            highlight = pagedTableGetSlotByte(primaryTable, i) << 8;
        }
        if (secondaryTable != 0 && !(flags & 2)) {
            highlight |= pagedTableGetSlotByte(secondaryTable, i);
        }
        if (primaryTable != 0) {
            xglFontSetColorScale((pagedTableGetFlagByte(primaryTable, i) * colorScale) >> 7);
        } else {
            xglFontSetColorScale(colorScale);
        }
        rosterEntryStatusCardDraw(&point, battleRosterEntryIdGet(i, rosterIndex), 0, highlight, flags & 4);
        if (primaryTable != 0 && (pagedTableGetKeyAt(primaryTable, i) & PAGED_TABLE_KEY_FIXED_FRAME)) {
            fontQueueColorState(0x80808080);
            fontDrawSprite16(point.x - (0x20 << 4), point.y);
        }
    }
    xglFontSetColorScale(colorScale);
    xglFontResetState();
    if (secondaryTable != 0) {
        point.x = CELL_GS_X(x + 0xC);
        entryCount = secondaryTable->filledEntryCount;
        for (i = 0; i < entryCount; i++) {
            slot = pagedTableGetSlotByte(secondaryTable, i);
            point.y = CELL_GS_Y(rosterCardYGet(rosterIndex, i));
            if (slot != 0) {
                /* The alpha is shifted as a 64-bit value: an int shift gives sll and drops the sign extension. */
                fontQueueColorState(((unsigned long long) (slot + (slot >> 1)) << 24) | 0x805450);
                fontDrawPanelFrame(&point, 0xF30, rosterIndex ? 0x490 : 0x300);
            }
        }
    }
    if (primaryTable != 0) {
        if (flags & 2) {
            point.x = CELL_GS_X(x - 8);
        } else {
            point.x = CELL_GS_X(x + 0xC);
        }
        entryCount = primaryTable->filledEntryCount;
        for (i = 0; i < entryCount; i++) {
            slot = pagedTableGetSlotByte(primaryTable, i);
            point.y = CELL_GS_Y(rosterCardYGet(rosterIndex, i));
            if (slot != 0) {
                if (flags & 2) {
                    fontQueueColorState(((unsigned long long) slot << 24) | 0x808080);
                    point.y += rosterIndex * 0xC0 + 0xF0;
                    fontDrawRotatedSpriteU232(&point, 1, 0x180, 0x130);
                } else {
                    fontQueueColorState(((unsigned long long) (slot + (slot >> 1)) << 24) | 0x71802F);
                    fontDrawPanelFrame(&point, 0xF30, rosterIndex ? 0x490 : 0x300);
                }
            }
        }
    }
}

/* Draws the detail panel of a character at cell (x, y): portrait glyph, level, HP and EP with their maxima, the two
   experience counters with their captions, and the character's name. */
void characterStatusPanelDraw(s32 x, s32 y, s32 character) {
    FontRect rect;
    BattleStats *stats;
    ExpRecord *expRecord;
    s32 barLeft;
    u16 epY;
    u16 hpY;
    u32 clearColour;
    u32 opaqueColour;

    stats = unitGetValueById(character);
    expRecord = expRecordGet(character);
    /* x and y hold GS coordinates from here on (separate GS locals change the register allocation). */
    x = CELL_GS_X(x);
    y = CELL_GS_Y(y);
    /* The bars' left edge is one local: writing x + (4 << 4) at each use changes the register allocation. */
    barLeft = x + (4 << 4);
    rect.left = x;
    rect.top = y;
    rect.right = x + (0xAE << 4);
    rect.bottom = y + (0x5E << 4);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    fontQueueColorState(0x80808080);
    rect.left = x - (0x23 << 4);
    rect.top = y + (0xF << 4);
    /* The glyph position is the rect's first two halfwords: left and top. */
    portraitDrawFull((ScreenPoint *) &rect, character);
    /* The same RGB without and with alpha; the if/else form of the choice branches instead of using movn. */
    clearColour = (character >= 8) ? 0x584130 : 0x3A2827;
    opaqueColour = (character >= 8) ? 0x80584130 : 0x803A2827;
    rect.left = barLeft;
    rect.top = y + (4 << 4);
    rect.right = x + (0xAB << 4);
    rect.bottom = y + (0x17 << 4);
    fontQueueRectTwoColors(&rect, clearColour, opaqueColour, 0x101);
    rect.top = y + (0x38 << 4);
    rect.bottom = y + (0x5A << 4);
    fontQueueRectTwoColors(&rect, opaqueColour, clearColour, 0x101);
    if (battleRosterCursorEntryIdGet(0) == character) {
        fontQueueColorState(0x80808080);
        fontDrawAtlasCell((x + (3 << 4)) & GS_PIXEL_MASK, (y + (5 << 4)) & GS_PIXEL_MASK, 5);
    } else {
        fontQueueColorState(0x80804443);
        xglFontDrawCharScaled(barLeft & GS_PIXEL_MASK, (y + (6 << 4)) & GS_PIXEL_MASK, '*', 0x10);
    }
    fontQueueColorState(0x80545934);
    xglFontDrawRightAligned16(x + (0x8F << 4), y + (8 << 4), messageTextGet(0x3C), 0xD);
    xglFontDrawStringScaled(x + (0x12 << 4), y + (0x1A << 4), messageTextGet(0x3D), 0xD);
    xglFontDrawStringScaled(x + (0x12 << 4), y + (0x2A << 4), messageTextGet(0x3E), 0xD);
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled(x + (0x12 << 4), y + (0x3B << 4), messageTextGet(0x3F), 0xD);
    xglFontDrawStringScaled(x + (0x12 << 4), y + (0x4B << 4), messageTextGet(0x40), 0xD);
    /* epY and hpY are u16 locals: (y + n) & 0xFFFF at each call keeps an unmasked copy and spills. */
    epY = y + (0x27 << 4);
    fontQueueColorState(0x80AC5B5A);
    xglFontDrawUnsignedNumber(x + (0x93 << 4), y + (6 << 4), stats->expLevel, 0xF);
    fontQueueColorState(0x80626262);
    xglFontQueueCursorSprite(x + (0x59 << 4), epY, 0x10);
    xglFontDrawDigits(x + (0x5A << 4), epY, stats->ep, 0x10);
    xglFontDrawUnsignedNumber(x + (0x62 << 4), epY, stats->maxEp, 0x10);
    xglFontDrawUnsignedNumber(x + (0x30 << 4), y + (0x39 << 4), expRecord->skillPoints, 0xF);
    xglFontDrawUnsignedNumber(x + (0x30 << 4), y + (0x49 << 4), expRecord->exp, 0xF);
    if (stats->hp <= 0) {
        fontQueueColorState(CHARACTER_PANEL_HP_CRITICAL_COLOUR);
    } else if (stats->hp * 4 <= stats->maxHp) {
        fontQueueColorState(CHARACTER_PANEL_HP_LOW_COLOUR);
    }
    hpY = y + (0x17 << 4);
    xglFontQueueCursorSprite(x + (0x59 << 4), hpY, 0x10);
    xglFontDrawDigits(x + (0x5A << 4), hpY, stats->hp, 0x10);
    xglFontDrawUnsignedNumber(x + (0x62 << 4), hpY, stats->maxHp, 0x10);
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontSetColor(0x5A, 0x5B, 0xAC);
    xglFontPrintScaleEscape(0xD);
    xglFontPrintIndexed(GS_CELL_X(x) + 0x13, GS_CELL_Y(y) + 4, batUnitNameGet(character));
}

/* Experience panel of character at cell (x, y): portrait glyph in a box, the labels of messages 0x3C and 0x3F with
   the level and the experience points, then the name. */
void characterExpPanelDraw(s32 x, s32 y, s32 character) {
    FontRect rect;
    BattleStats *stats;
    ExpRecord *expRecord;

    stats = unitGetValueById(character);
    expRecord = expRecordGet(character);
    fontQueueColorState(0x80808080);
    /* x and y hold GS coordinates from here; separate locals for them give another register allocation. */
    y = CELL_GS_Y(y);
    rect.top = y;
    x = CELL_GS_X(x);
    rect.left = x;
    /* The glyph position is the rect's first two halfwords: left and top. */
    portraitDrawCrop48((ScreenPoint *) &rect, character);
    rect.left = x + (0x20 << 4);
    rect.top = y;
    rect.right = x + (0xA0 << 4);
    rect.bottom = y + (0x30 << 4);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    fontQueueColorState(0x803A2827);
    fontQueueSprite((x + (0x24 << 4)) & GS_PIXEL_MASK, (y + (0x4 << 4)) & GS_PIXEL_MASK,
                    (x + (0x9D << 4)) & GS_PIXEL_MASK, (y + (0x16 << 4)) & GS_PIXEL_MASK);
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled((x + (0x73 << 4)) & GS_PIXEL_MASK, (y + (0x8 << 4)) & GS_PIXEL_MASK, messageTextGet(0x3C),
                            13);
    xglFontDrawStringScaled((x + (0x34 << 4)) & GS_PIXEL_MASK, (y + (0x1D << 4)) & GS_PIXEL_MASK, messageTextGet(0x3F),
                            13);
    fontQueueColorState(0x80AC5B5A);
    xglFontDrawUnsignedNumber((x + (0x87 << 4)) & GS_PIXEL_MASK, (y + (0x6 << 4)) & GS_PIXEL_MASK, stats->expLevel, 15);
    fontQueueColorState(0x80626262);
    xglFontDrawUnsignedNumber((x + (0x4C << 4)) & GS_PIXEL_MASK, (y + (0x1A << 4)) & GS_PIXEL_MASK,
                              expRecord->skillPoints, 15);
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontSetColor(0x5A, 0x5B, 0xAC);
    xglFontPrintScaleEscape(0xD);
    /* The name sits at cell (x + 0x26, y + 4), recovered from the GS coordinates; the cell x + 0x26 keeps x live
       and changes the register allocation. */
    xglFontPrintIndexed(GS_CELL_X(x) + 0x26, GS_CELL_Y(y) + 4, batUnitNameGet(character));
}

/* Character detail panel at cell (x, y): portrait, the two linked members, cursor mark, the three captions, maximum
   EP, current HP over maximum HP (HP is drawn in the critical colour when it is not above zero, in the low colour when
   it is at most a quarter of the maximum), and the name.
   kept: panel.box and panel.portraitPosition share one union, so the glyph position reuses the rectangle's storage. */
void characterPanelDraw(s32 x, s32 y, s32 character) {
    union {
        FontRect box;
        ScreenPoint portraitPosition;
    } panel;
    BattleStats *stats;
    s32 linkedEntryId;
    u16 right;
    u16 bottom;
    u16 labelX;
    u16 hpY;

    stats = unitGetValueById(character);
    x = CELL_GS_X(x);
    y = CELL_GS_Y(y);
    bottom = y + 0x720;
    right = x + 0xC70;
    panel.box.right = right;
    panel.box.bottom = bottom;
    panel.box.left = x;
    panel.box.top = y;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&panel.box, 2, 0, 0);
    fontQueueColorState(0x80808080);
    panel.portraitPosition.x = x + 0xC0;
    panel.portraitPosition.y = y + 0x280;
    portraitDrawFull(&panel.portraitPosition, character);
    linkedEntryId = battleRosterLinkedEntryIdGet(character, 0);
    panel.portraitPosition.x = x + 0x690;
    panel.portraitPosition.y = y + 0x430;
    if (linkedEntryId != 0) {
        portraitDrawCrop43(&panel.portraitPosition, linkedEntryId);
    }
    panel.portraitPosition.x = x + 0x960;
    panel.portraitPosition.y = y + 0x430;
    linkedEntryId = battleRosterLinkedEntryIdGet(character, 1);
    if (linkedEntryId != 0) {
        portraitDrawCrop43(&panel.portraitPosition, linkedEntryId);
    }
    panel.box.left = x + 0x40;
    panel.box.top = y + 0x40;
    panel.box.right = x + 0xC40;
    panel.box.bottom = y + 0x1F0;
    fontQueueRectTwoColors(&panel.box, 0x3A2827, 0x803A2827, 0x101);
    if (battleRosterCursorEntryIdGet(1) == character) {
        fontQueueColorState(0x80808080);
        fontDrawAtlasCell((x + 0x30) & GS_PIXEL_MASK, (y + 0xB0) & GS_PIXEL_MASK, 5);
    } else {
        fontQueueColorState(0x80804443);
        xglFontDrawCharScaled((x + 0x40) & GS_PIXEL_MASK, (y + 0xC0) & GS_PIXEL_MASK, 0x2A, 0x10);
    }
    labelX = x + 0x350;
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(labelX, y + 0x230, messageTextGet(0x3D), 0xD);
    xglFontDrawStringScaled(labelX, y + 0x330, messageTextGet(0x4C), 0xD);
    xglFontDrawStringScaled(labelX, y + 0x520, messageTextGet(0x4D), 0xD);
    fontQueueColorState(0x80626262);
    xglFontDrawDigits(x + 0x7F0, y + 0x300, stats->maxEp, 0x10);
    if (stats->hp <= 0) {
        fontQueueColorState(CHARACTER_PANEL_HP_CRITICAL_COLOUR);
    } else if (stats->hp * 4 <= stats->maxHp) {
        fontQueueColorState(CHARACTER_PANEL_HP_LOW_COLOUR);
    }
    hpY = y + 0x200;
    xglFontQueueCursorSprite((u16) (x + 0x7E0), hpY, 0x10);
    xglFontDrawDigits(x + 0x7F0, hpY, stats->hp, 0x10);
    xglFontDrawUnsignedNumber((u16) (x + 0x870), hpY, stats->maxHp, 0x10);
    xglFontPrintTitle();
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontSetColor(0x5A, 0x5B, 0xAC);
    xglFontPrintScaleEscape(0xD);
    xglFontPrintIndexed(((x - 0x6FF8) >> 4) + 0x13, ((y - 0x71F8) >> 4) + 0xA, batUnitNameGet(character));
}


/* Draws a stat value at (x, y) coloured by its comparison with a reference: above it in 0x80713F37 with arrow
   sprite 0, below it in 0x8016164A with arrow sprite 2, equal in grey with no arrow. */
void statValueDraw(u16 x, u16 y, s32 value, s32 reference) {
    ScreenPoint arrowPosition;
    if (reference < value) {
        fontQueueColorState(0x80713F37);
        arrowPosition.x = x + 0x20;
        arrowPosition.y = y;
        fontDrawRotatedSpriteU160(&arrowPosition, 0, 0xD0, 0x110);
    } else if (value < reference) {
        fontQueueColorState(0x8016164A);
        arrowPosition.x = x + 0x20;
        arrowPosition.y = y;
        fontDrawRotatedSpriteU160(&arrowPosition, 2, 0xD0, 0x110);
    } else {
        fontQueueColorState(0x80626262);
    }
    xglFontDrawDigits(x, y, value, 0x10);
}

/* Draws the stat table of character at cell (x, y): a box with seven separator lines, two columns of stat
   names, each stat value coloured against comparedStats (the character's own stats when null), and the gauge
   percentage with its sprite. */
void statTableDraw(s32 x, s32 y, s32 character, BattleStats *comparedStats) {
    FontRect rect;
    BattleStats *stats;
    s32 i;

    stats = unitGetValueById(character);
    /* kept: x and y become GS coordinates in place; separate left/top locals change the register allocation. */
    y = CELL_GS_Y(y);
    x = CELL_GS_X(x);
    rect.left = x;
    rect.top = y;
    rect.right = x + (0xE0 << 4);
    rect.bottom = y + (0x87 << 4);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top = y + (0x18 << 4);
    rect.bottom = y + (0x81 << 4);
    fontQueueColorState(0x73423732);
    for (i = 0; i < 7; i++) {
        fontQueueLine(rect.left + 0x20, rect.top, rect.right - 0x20, rect.top);
        rect.top += 0x110;
    }
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x0A << 4), messageTextGet(0x3D), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x1B << 4), messageTextGet(0x3E), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x2C << 4), messageTextGet(0x41), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x3D << 4), messageTextGet(0x42), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x4E << 4), messageTextGet(0x43), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x0A << 4), messageTextGet(0x44), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x1B << 4), messageTextGet(0x45), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x2C << 4), messageTextGet(0x46), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x3D << 4), messageTextGet(0x47), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x4E << 4), messageTextGet(0x48), 0xD);
    xglFontDrawRightAligned16(x + (0x96 << 4), y + (0x5F << 4), messageTextGet(0x4A), 0xD);
    xglFontDrawRightAligned16(x + (0x96 << 4), y + (0x70 << 4), messageTextGet(0x49), 0xD);
    rect.top = y + (0x0A << 4);
    for (i = 0; i < 5; i++) {
        xglFontDrawStringScaled(x + (0x27 << 4), rect.top, gStatColonText, 0xD);
        rect.top += 0x110;
    }
    rect.top = y + (0x0A << 4);
    for (i = 0; i < 7; i++) {
        xglFontDrawStringScaled(x + (0x97 << 4), rect.top, gStatColonText, 0xD);
        rect.top += 0x110;
    }
    if (comparedStats == 0) {
        comparedStats = stats;
    }
    statValueDraw(x + (0x60 << 4), y + (0x08 << 4), stats->maxHp, comparedStats->maxHp);
    statValueDraw(x + (0x60 << 4), y + (0x19 << 4), stats->maxEp, comparedStats->maxEp);
    statValueDraw(x + (0x60 << 4), y + (0x2A << 4), stats->physAttack, comparedStats->physAttack);
    statValueDraw(x + (0x60 << 4), y + (0x3B << 4), stats->physDefence, comparedStats->physDefence);
    statValueDraw(x + (0x60 << 4), y + (0x4C << 4), stats->hitRate, comparedStats->hitRate);
    statValueDraw(x + (0xD0 << 4), y + (0x08 << 4), stats->evadeRate, comparedStats->evadeRate);
    statValueDraw(x + (0xD0 << 4), y + (0x19 << 4), stats->speed, comparedStats->speed);
    statValueDraw(x + (0xD0 << 4), y + (0x2A << 4), stats->magAttack, comparedStats->magAttack);
    statValueDraw(x + (0xD0 << 4), y + (0x3B << 4), stats->magDefence, comparedStats->magDefence);
    statValueDraw(x + (0xD0 << 4), y + (0x4C << 4), stats->critRate, comparedStats->critRate);
    statValueDraw(x + (0xD0 << 4), y + (0x5D << 4), stats->maxBreak, comparedStats->maxBreak);
    statValueDraw(x + (0xC6 << 4), y + (0x6E << 4), stats->gaugePercent, comparedStats->gaugePercent);
    fontQueueColorState(0x80626262);
    fontDrawSprite17(x + (0xC8 << 4), y + (0x6E << 4));
}

/* Draws the short stat table of character at cell (x, y): a box with five separator lines, two columns of five
   stat names, and each stat value coloured against comparedStats (the character's own stats when null). */
void statTableShortDraw(s32 x, s32 y, s32 character, BattleStats *comparedStats) {
    FontRect rect;
    BattleStats *stats;
    s32 i;

    stats = unitGetValueById(character);
    /* kept: x and y become GS coordinates in place; separate left/top locals change the register allocation. */
    y = CELL_GS_Y(y);
    x = CELL_GS_X(x);
    rect.left = x;
    rect.top = y;
    rect.right = x + (0xE0 << 4);
    rect.bottom = y + (0x65 << 4);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top = y + (0x18 << 4);
    rect.bottom = y + (0x81 << 4);
    fontQueueColorState(0x73423732);
    for (i = 0; i < 5; i++) {
        fontQueueLine(rect.left + 0x20, rect.top, rect.right - 0x20, rect.top);
        rect.top += 0x110;
    }
    fontQueueColorState(0x80545934);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x0A << 4), messageTextGet(0x3D), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x1B << 4), messageTextGet(0x4C), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x2C << 4), messageTextGet(0x4E), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x3D << 4), messageTextGet(0x4F), 0xD);
    xglFontDrawStringScaled(x + (0x07 << 4), y + (0x4E << 4), messageTextGet(0x43), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x0A << 4), messageTextGet(0x44), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x1B << 4), messageTextGet(0x45), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x2C << 4), messageTextGet(0x46), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x3D << 4), messageTextGet(0x47), 0xD);
    xglFontDrawStringScaled(x + (0x70 << 4), y + (0x4E << 4), messageTextGet(0x48), 0xD);
    rect.top = y + (0x0A << 4);
    for (i = 0; i < 5; i++) {
        xglFontDrawStringScaled(x + (0x27 << 4), rect.top, gStatColonText, 0xD);
        rect.top += 0x110;
    }
    rect.top = y + (0x0A << 4);
    for (i = 0; i < 5; i++) {
        xglFontDrawStringScaled(x + (0x97 << 4), rect.top, gStatColonText, 0xD);
        rect.top += 0x110;
    }
    if (comparedStats == 0) {
        comparedStats = stats;
    }
    statValueDraw(x + (0x60 << 4), y + (0x08 << 4), stats->maxHp, comparedStats->maxHp);
    statValueDraw(x + (0x60 << 4), y + (0x19 << 4), stats->maxEp, comparedStats->maxEp);
    statValueDraw(x + (0x60 << 4), y + (0x2A << 4), stats->physAttack, comparedStats->physAttack);
    statValueDraw(x + (0x60 << 4), y + (0x3B << 4), stats->physDefence, comparedStats->physDefence);
    statValueDraw(x + (0x60 << 4), y + (0x4C << 4), stats->hitRate, comparedStats->hitRate);
    statValueDraw(x + (0xD0 << 4), y + (0x08 << 4), stats->evadeRate, comparedStats->evadeRate);
    statValueDraw(x + (0xD0 << 4), y + (0x19 << 4), stats->speed, comparedStats->speed);
    statValueDraw(x + (0xD0 << 4), y + (0x2A << 4), stats->magAttack, comparedStats->magAttack);
    statValueDraw(x + (0xD0 << 4), y + (0x3B << 4), stats->magDefence, comparedStats->magDefence);
    statValueDraw(x + (0xD0 << 4), y + (0x4C << 4), stats->critRate, comparedStats->critRate);
}

/* Draws the options list of table at cell (x, y): a name column and a value column of one row per entry, the rows
   shaded by their slot bytes; each entry is an option number whose value text comes from the save image. With
   separateLast set the last entry is drawn apart in a box below the list. */
void optionListDraw(s32 x, s32 y, PagedTable *table, s32 separateLast) {
    FontRect rect;
    s32 count;
    s32 i;
    s32 valueTextId;
    s32 language;
    u8 grey;
    const char *valueText;

    count = table->filledEntryCount;
    if (separateLast) {
        count--;
    }
    /* kept: the offsets go inside CELL_GS_X/Y; CELL_GS_X(x) + (n << 4) keeps x << 4 in one register and moves x to the stack. */
    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0xC0);
    rect.bottom = CELL_GS_Y(y + count * 22 + 0x19);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.left = CELL_GS_X(x + 0xC0);
    rect.right = CELL_GS_X(x + 0x1A0);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top = CELL_GS_Y(y + 0xF);
    fontQueueColorState(0x73423732);
    /* kept: count + 1 lines, one more than the rows, so the loop bound stays i < count + 1. */
    for (i = 0; i < count + 1; i++) {
        fontQueueLine(CELL_GS_X(x + 2), rect.top, CELL_GS_X(x + 0xBE), rect.top);
        fontQueueLine(CELL_GS_X(x + 0xC2), rect.top, CELL_GS_X(x + 0x19E), rect.top);
        rect.top += 0x160;
    }
    if (separateLast) {
        rect.left = CELL_GS_X(x);
        rect.top = CELL_GS_Y(y + count * 22 + 0x19);
        rect.right = CELL_GS_X(x + 0x1A0);
        rect.bottom = CELL_GS_Y(y + count * 22 + 0x19) + (0x20 << 4);
        fontQueueColorState(0x73312A29);
        xglFontDrawBoxBlend(&rect, 2, 0, 0);
    }
    rect.top = CELL_GS_Y(y + 0xF);
    for (i = 0; i < count; i++) {
        if (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DIMMED) {
            fontQueueColorState(0x80F98980);
        } else {
            /* kept: alpha comes from the slot byte; the (u64) cast keeps the shift 64-bit (dsll). */
            fontQueueColorState(((u64) (pagedTableGetSlotByte(table, i) >> 1) << 24) | 0xE3FF5F);
        }
        highlightBarDraw(CELL_GS_X(x + 2), rect.top, 0x19C0, 0x160);
        rect.top += 0x160;
    }
    if (separateLast) {
        rect.top = CELL_GS_Y(y + count * 22 + 0x1E);
        fontQueueColorState(((u64) (pagedTableGetSlotByte(table, count) >> 1) << 24) | 0xE3FF5F);
        highlightBarDraw(CELL_GS_X_SNAPPED(x + 2), rect.top, 0x19C0, 0x160);
    }
    xglFontPrintTitle();
    xglFontPrintScaleEscape(0xF);
    xglFontPrintShadowEffect(0, 0, 0);
    xglFontSetColor(0x62, 0x62, 0x62);
    rect.top = y + 0xF;
    for (i = 0; i < count; i++) {
        xglFontPrintIndexed(x + 0x11, rect.top, messageTextGet((s32) pagedTableGetEntryAt(table, i) + 0x19A));
        rect.top += 0x16;
    }
    if (separateLast) {
        grey = (0x62 * pagedTableGetFlagByte(table, count)) >> 7;
        xglFontSetColor(grey, grey, grey);
        rect.top = y + count * 22 + 0x1E;
        xglFontPrintIndexed(x + 0x11, rect.top, messageTextGet((s32) pagedTableGetEntryAt(table, count) + 0x19A));
    }
    rect.top = y + 0xF;
    for (i = 0; i < count; i++) {
        valueTextId = 0;
        switch ((s32) pagedTableGetEntryAt(table, i)) {
        case 0:
            valueTextId = gSaveImage.soundMode + 0x1B0;
            break;
        case 1:
            valueTextId = 0x1AF - gSaveImage.subtitlesOn;
            break;
        case 2:
            valueTextId = gSaveImage.vibrationOff + 0x1AE;
            break;
        case 3:
            valueTextId = gSaveImage.cursorMemoryOff + 0x1AE;
            break;
        case 5:
            language = gSaveImage.language;
            if (language == 0) {
                language = 2;
            }
            valueTextId = language + 0x1B1;
            break;
        case 8:
            valueTextId = 0x1AF - gSaveImage.messageSkip;
            break;
        }
        if (valueTextId != 0) {
            if (table->cursor == i) {
                fontQueueColorState(0x80562E2D);
                /* kept: rect.right and rect.bottom hold the cursor sprite position; a ScreenPoint local would move the frame. */
                ((ScreenPoint *) &rect.right)->x = CELL_GS_X(x + 0xBD);
                ((ScreenPoint *) &rect.right)->y = CELL_GS_Y(rect.top + 3);
                fontDrawRotatedSpriteU143((ScreenPoint *) &rect.right, 3, 0x110, 0x110);
                valueText = messageTextGet(valueTextId);
                ((ScreenPoint *) &rect.right)->x = CELL_GS_X(x + xglFontGetFormattedWidth(valueText) + 0xD5);
                fontDrawRotatedSpriteU143((ScreenPoint *) &rect.right, 1, 0x110, 0x110);
                if (pagedTableGetKeyAt(table, i) & PAGED_TABLE_KEY_DIMMED) {
                    xglFontSetColor(0x40, 0x44, 0x7C);
                } else {
                    xglFontSetColor(0x5D, 0x7B, 0x76);
                }
            } else {
                xglFontSetColor(0x62, 0x62, 0x62);
            }
            xglFontPrintIndexed(x + 0xD1, rect.top, messageTextGet(valueTextId));
        }
        rect.top += 0x16;
    }
}

/* Highlight bar of the font state's colour over the box at (x, y): two half-width rectangles side by side,
   the left blended with flags 0x1010, the right with 0x101, the second colour being the mask without alpha. */
void highlightBarDraw(u16 x, u16 y, u16 width, u16 height) {
    FontRect rect;
    u32 mask;
    u32 rgb;
    u32 halfWidth;
    mask = xglFontGetStateMask();
    halfWidth = width >> 1;
    rgb = mask & COLOUR_RGB_MASK;
    rect.left = x;
    rect.top = y;
    rect.right = x + halfWidth;
    rect.bottom = height + y;
    fontQueueRectTwoColors(&rect, mask, rgb, 0x1010);
    rect.left = rect.right;
    rect.right += halfWidth;
    fontQueueRectTwoColors(&rect, mask, rgb, 0x101);
}

/* Draws a four-line caption box with message 0x50 as title, then the item text in the caller's saved font colour. */
void entryTextBoxDrawKeepColour(s32 x, s32 y, char *text, s32 width) {
    FontRect rect;
    s32 savedColour;
    s32 line;
    char *caption;

    savedColour = xglFontGetStateMask();
    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + width);
    rect.bottom = CELL_GS_Y(y + 0x5C);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top += 0x110;
    fontQueueColorState(0x73423732);
    for (line = 3; line >= 0; line--) {
        fontQueueLine(rect.left + 0x20, rect.top, rect.right - 0x20, rect.top);
        rect.top += 0x160;
    }
    fontQueueColorState(0x80562E2D);
    caption = messageTextGet(0x50);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 6), CELL_GS_Y_SNAPPED(y + 3), caption, 0xD);
    fontQueueColorState(savedColour);
    xglFontPrintTitledText(x + 8, y + 0x12, text, width);
}

/* Draws a five-line caption box starting 0x16 cells above cell (x, y) with message 0x50 as title and text below it. */
void entryTextBoxTallDrawKeepColour(s32 x, s32 y, char *text, s32 width) {
    FontRect rect;
    s32 savedColour;
    s32 i;

    savedColour = xglFontGetStateMask();
    /* kept: the offsets go inside CELL_GS_Y; CELL_GS_Y(y) + (n << 4) changes the codegen. */
    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y - 0x16);
    rect.right = CELL_GS_X(x + width);
    rect.bottom = CELL_GS_Y(y + 0x5C);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top += 0x110;
    fontQueueColorState(0x73423732);
    for (i = 4; i >= 0; i--) {
        fontQueueLine((rect.left + 0x20) & 0xFFFF, rect.top, (rect.right - 0x20) & 0xFFFF, rect.top);
        rect.top += 0x160;
    }
    fontQueueColorState(0x80562E2D);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 6), CELL_GS_Y_SNAPPED(y - 0x13), messageTextGet(0x50), 0xD);
    fontQueueColorState(savedColour);
    xglFontPrintTitledText(x + 8, y - 4, text, width);
}

/* Draws a four-line caption box with message 0x5F as title, then the item text in the default text colour. */
void entryTextBoxDraw(s32 x, s32 y, char *text, s32 width) {
    FontRect rect;
    s32 line;
    char *caption;

    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + width);
    rect.bottom = CELL_GS_Y(y + 0x5C);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top += 0x110;
    fontQueueColorState(0x73423732);
    for (line = 3; line >= 0; line--) {
        fontQueueLine(rect.left + 0x20, rect.top, rect.right - 0x20, rect.top);
        rect.top += 0x160;
    }
    fontQueueColorState(0x80562E2D);
    caption = messageTextGet(0x5F);
    xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 6), CELL_GS_Y_SNAPPED(y + 3), caption, 0xD);
    fontQueueColorState(0x80626262);
    xglFontPrintTitledText(x + 8, y + 0x12, text, width);
}

/* Draws two help messages for the selected slot of a one-based row. */
void slotHelpTextDraw(s32 x, s32 y, s32 row, s32 helpSlotNo) {
    FontRect rect;
    s32 rowIndex;
    char *text;

    rowIndex = row - 1;
    if (helpSlotNo < 2) {
        rect.left = CELL_GS_X(x);
        rect.top = CELL_GS_Y(y);
        rect.right = CELL_GS_X(x + 0x140);
        rect.bottom = CELL_GS_Y(y + 0x3A);
        fontQueueColorState(0x73221E1D);
        xglFontDrawBoxBlend(&rect, 2, 0, 0);
        rect.top += 0x210;
        fontQueueColorState(0x73423732);
        fontQueueLine(rect.left + 0x20, rect.top, rect.right - 0x20, rect.top);
        xglFontPrintTitle();
        xglFontPrintScaleEscape(0xE);
        xglFontPrintShadowEffect(0, 0, 0);
        xglFontSetColor(0x62, 0x62, 0x62);
        xglFontPrintIndexed(0, 0, xglFontTitleString);
        text = messageTextGet((s32)((u32)rowIndex << 1) + helpSlotNo + 0x208);
        xglFontPrintIndexed(x + 8, y + 0xC, text);
        if (helpSlotNo != 0) {
            xglFontSetColor(0x5D, 0x28, 0x7F);
        } else {
            xglFontSetColor(0x7F, 0x31, 0x5D);
        }
        /* kept: the 0x7FFFFFFF mask keeps the sll; plain (u32)rowIndex << 1 folds into the add and drops it. */
        text = messageTextGet((s32)(((u32)rowIndex & 0x7FFFFFFF) << 1) + helpSlotNo + 0x216);
        xglFontPrintIndexed(x + 8, y - 8, text);
    }
}

/* Draws one row of the slot list at cell (x, y): a framed box, on the first row the "slot" caption bar, five
   separator lines, then the name and the description of pool entry itemNumber (nothing when it is 0). */
void poolEntryRowDraw(s32 x, s32 y, s32 poolRowIndex, u8 itemNumber) {
    FontRect rect;
    s32 poolRowTextY;
    s32 height;
    s32 cellY;
    s32 i;

    cellY = y + poolRowIndex * 0x77;
    height = (poolRowIndex != 0) ? 0x64 : 0x77;
    rect.left = CELL_GS_X(x);
    if (poolRowIndex >= 2) {
        rect.top = CELL_GS_Y(cellY - 0x13);
    } else {
        rect.top = CELL_GS_Y(cellY);
    }
    rect.right = CELL_GS_X(x + 0xE0);
    rect.bottom = rect.top + height * 16;
    fontQueueColorState(0x7A272120);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    if (poolRowIndex == 0) {
        fontQueueColorState(0x80554643);
        fontQueueSprite((rect.left + 0x40) & 0xFFFF, (rect.top + 0x40) & 0xFFFF, (rect.right - 0x40) & 0xFFFF,
                        (rect.top + 0x160) & 0xFFFF);
        fontQueueColorState(0x80562E2D);
        xglFontDrawStringScaled(rect.left + 0x90, rect.top + 0x70, messageTextGet(0xF7), 0xD);
        rect.top += 0x130;
    }
    poolRowTextY = (rect.top - 0x71F8) >> 4;
    rect.top += 0x50;
    fontQueueColorState(0x7A423732);
    for (i = 4; i >= 0; i--) {
        fontQueueLine((rect.left + 0x20) & 0xFFFF, rect.top, (rect.right - 0x20) & 0xFFFF, rect.top);
        rect.top += 0x160;
    }
    if (itemNumber != 0) {
        xglFontPrintTitle();
        xglFontPrintScaleEscape(0x10);
        xglFontPrintShadowEffect(0, 0, 0);
        xglFontSetColor(0x80, 0x46, 0x28);
        xglFontPrintIndexed(x + 8, poolRowTextY + 5, battlePoolEntryTextGet(itemNumber, 0));
        fontQueueColorState(0x80626262);
        xglFontPrintTitledText(x + 8, poolRowTextY + 0x1C, battlePoolEntryTextGet(itemNumber, 1), 0xE0);
    }
}

/* Draws the skills carried by an accessory (skillCarrierKind 3, target record) or a unit skill (skillCarrierKind 7,
   motion record): one row per pool entry number, up to four, stopping at the first empty one; an empty row when the
   record is missing. */
void poolEntryListDraw(s32 x, s32 y, s32 skillCarrierKind, s32 entryNumber) {
    EquipRecord *record;
    s32 i;

    record = 0;
    if (skillCarrierKind == 3) {
        record = battleAccessoryEntryGet(entryNumber);
    }
    if (skillCarrierKind == 7) {
        record = battleEsDiskEntryGet(entryNumber);
    }
    if (record != 0) {
        for (i = 0; i < 4 && (i == 0 || record->items[i] != 0); i++) {
            poolEntryRowDraw(x, y, i, record->items[i]);
        }
    } else {
        poolEntryRowDraw(x, y, 0, 0);
    }
}

/* Colour of a skill-board cell in colour set colourSet (the rows of gCellColourRows: 0 cell fill, 1 learned marks,
   2 level label): with useRowColour the set's row colour, otherwise 0x7D6A5A on the last board row (boardRow 7)
   and else the set's colour for the skill page's index within its group of four. */
u32 skillBoardCellColourGet(s32 skillPage, s32 boardRow, s32 useRowColour, s32 colourSet) {
    u32 colour;
    if (useRowColour != 0) {
        colour = gCellColourRows[colourSet].rowColour;
    } else {
        colour = 0x7D6A5A;
        if (boardRow != 7) {
            colour = gCellColourRows[colourSet].cellColours[skillPage & 3];
        }
    }
    return colour;
}

/* Draws skill-board cell cellIndex (page in the high bits, row in the low three) of character at position: a shade
   under the last row or a fully learned row, the cell in its colour (spinning when cellFlags bit 0 is set), then either
   the last row's caption or the four learned-node marks and the row's label. cellFlags 3 takes the colour set's row colour. */
void skillBoardCellDraw(ScreenPoint *position, s32 character, s32 cellIndex, s32 cellFlags) {
    ScreenPoint mark;
    s32 page;
    s32 row;
    s32 available;
    s32 isLastRow;
    s32 learned;
    s32 i;
    u32 colour;

    page = cellIndex >> 3;
    row = cellIndex & 7;
    available = skillBoardRowAvailable(character, page, row);
    isLastRow = row == 7;
    learned = skillBoardRowNibbleGet(character, page, row);
    if (isLastRow || learned == 0xF) {
        fontQueueColorState(skillBoardCellColourGet(page, row, cellFlags == 3, 0) | 0x4D000000);
        xglFontQueueShadeSprite(position->x - 0x1A0, position->y - 0x1A0, 0x320, 0x350);
    }
    fontQueueColorState(skillBoardCellColourGet(page, row, cellFlags == 3, 0) | (available ? 0x4D000000 : 0x26000000));
    if (cellFlags & 1) {
        fontDrawSpinningSquares(position->x, position->y, 0x280);
    } else {
        fontDrawQuarterTurnSquares(position->x, position->y, 0x280);
    }
    if (isLastRow) {
        fontQueueColorState(0x8073665C);
        xglFontDrawRightAlignedHalfCell(position->x, position->y - 0x70, messageTextGet(0x1F6), 0xE);
        return;
    }
    mark.x = position->x - 0x160;
    mark.y = position->y - 0xA0;
    for (i = 0; i < 4; i++) {
        colour = skillBoardCellColourGet(page, row, cellFlags == 3, 1);
        fontQueueColorState(((learned >> i) & 1) ? (colour | 0x80000000) : (colour | 0x20000000));
        fontDrawRectOfCell(mark.x, mark.y, 0x10);
        mark.x += 0xA0;
    }
    if (page >= 2) {
        const char *boardText = messageTextGet(0x1F4);
        const char *pageText = messageTextGet(0x1F5);

        sprintf(gFontNumberBuffer, "%s %s-%s", boardText, pageText, messageTextGet(page * 6 + row + 0x1EE));
    } else {
        const char *boardText = messageTextGet(0x1F4);

        sprintf(gFontNumberBuffer, "%s %s-%d", boardText, messageTextGet(page + 0x1FB), row + 1);
    }
    fontQueueColorState(skillBoardCellColourGet(page, row, cellFlags == 3, 2) | (available ? 0x4D000000 : 0x26000000));
    xglFontDrawRightAlignedHalfCell(position->x, position->y + 0x1A0, gFontNumberBuffer, 0xE);
}

/* Draws the equipment slot row of a character at cell (x, y): the slot's icon and caption, then the item in the
   slot. Slot 10 of an E.S. unit shows its summed unit-skill cost against the capacity of its part (slot 9), or the
   number of installed unit skills when the row is low on screen; character 0 shows a placeholder text. */
void equipSlotRowDraw(s32 x, s32 y, s32 character, s32 equipSlotNo) {
    FontRect rect;
    s32 capacity;
    s32 skillCost;
    ItemData *part;
    s16 itemId;

    /* kept: the offsets go inside CELL_GS_X/Y here and below; CELL_GS_X(x) + (n << 4) changes the codegen. */
    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0x2D);
    rect.bottom = CELL_GS_Y(y + 0x2F);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = CELL_GS_X(x + 0x2D);
    rect.right = CELL_GS_X(x + 0x2D) + (0xB3 << 4);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0, 0);
    rect.left = CELL_GS_X(x + 0x31);
    rect.top = CELL_GS_Y(y + 4);
    rect.right = CELL_GS_X(x + 0x31) + (0xAC << 4);
    rect.bottom = CELL_GS_Y(y + 4) + (0x12 << 4);
    fontQueueRectTwoColors(&rect, 0x803A2827, 0x3A2827, 0x101);
    if (equipSlotNo >= 0) {
        fontQueueColorState(0x80808080);
        fontDrawRectOfCell(CELL_GS_X_SNAPPED(x + 8), CELL_GS_Y_SNAPPED(y + 8), equipSlotNo);
        fontQueueColorState(0x80562E2D);
        xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x34), CELL_GS_Y_SNAPPED(y + 5), messageTextGet(equipSlotNo + 0xD8),
                                0x10);
    }
    if (character == 0) {
        if (equipSlotNo >= 0) {
            xglFontPrintTitle();
            xglFontPrintShadowEffect(0, 0, 0);
            xglFontSetColor(0x62, 0x62, 0x62);
            xglFontPrintIndexed(x + 0x34, y + 0x16, messageTextGet(equipSlotNo >= 5 ? 0x389 : 0x388));
        }
    } else if (equipSlotNo == 10) {
        if (y < 0x5B) {
            capacity = 0;
            part = itemDataGet(6, *equipSlotGet(character, 9));
            if (part != 0) {
                capacity = part->equipment.capacity;
            }
            skillCost = gBattleRosterTable.characters[character].skillCost;
            fontQueueColorState(0x80545934);
            xglFontDrawStringScaled(CELL_GS_X_SNAPPED(x + 0x48), CELL_GS_Y_SNAPPED(y + 0x1D), messageTextGet(0xE3),
                                    0xD);
            fontQueueColorState(0x80626262);
            xglFontDrawDigitsLower(CELL_GS_X_SNAPPED(x + 0x84), CELL_GS_Y(y + 0x1A), skillCost, 0x10);
            xglFontDrawUnsignedNumberLower(CELL_GS_X_SNAPPED(x + 0x92), CELL_GS_Y(y + 0x1A), capacity, 0x10);
            xglFontQueueCursorSprite(CELL_GS_X_SNAPPED(x + 0x86), CELL_GS_Y(y + 0x1A), 0x10);
        } else {
            xglFontPrintTitle();
            xglFontPrintShadowEffect(0, 0, 0);
            xglFontSetColor(0x62, 0x62, 0x62);
            xglFontPrintIndexed(x + 0x34, y + 0x16,
                                fontFormatPlaceholderNumber(messageTextGet(0xF1), recordActiveSlotCount(character),
                                                            '%'));
        }
    } else {
        itemId = *equipSlotGet(character, equipSlotNo);
        if (itemId != 0) {
            xglFontPrintTitle();
            xglFontPrintShadowEffect(0, 0, 0);
            if (equipSlotNo == 1 && itemId >= 0x41) {
                xglFontSetColor(0x80, 0x46, 0x28);
            } else {
                xglFontSetColor(0x62, 0x62, 0x62);
            }
            xglFontPrintIndexed(x + 0x34, y + 0x16, itemTextGet(slotKindResolve(equipSlotNo), itemId, 0));
        }
    }
}

/* .sdata of this file, defined after the code: the functions above address the two texts as objects of unknown size
   (lui/addiu, not gp-relative), as the original does. */
char gNoCostText[] = "---";
const char *gHelpBarText = 0;
u8 gStatusCardShownStat = 0;
char gStatColonText[] = ":";
