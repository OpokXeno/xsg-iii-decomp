#include "common.h"
#include "shared.h"
#include "main/sefEffectRuntime.h"
#include "main/textStepState.h"
#include "gs.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

typedef unsigned char u8;

typedef signed char s8;

typedef int s32;

typedef float f32;

typedef unsigned int u32;

extern u8 gTextStepCounter;
extern f32 gWindowParams[];
extern s32 gTextLabelBox[8];
extern u8 gTextLineBuffer[16];

/* Text step object (a message window or balloon). textStepSetRows takes the same object. Offsets are the engine's. */
typedef struct TextStep {
    s32 statusBits;          /* +0x00: status bits (0x8 stopped at a page end, 0x10 started, 0x80 hold, 0x800 text pending) */
    s32 unk_04;         /* +0x04: cleared by stepStateResetToPending */
    u8 unk_08[0x10 - 0x08];
    f32 offsetX;        /* +0x10: added to rectX0 for rectX1 */
    f32 offsetY;        /* +0x14: added to rectY0 for rectY1 */
    u8 unk_18[0x20 - 0x18];
    f32 rectLeft;         /* +0x20 */
    f32 rectTop;         /* +0x24 */
    f32 rectRight;         /* +0x28 */
    f32 rectBottom;         /* +0x2C */
    f32 sortKey;         /* +0x30: sort key of the draw list, largest first */
    f32 visibility;         /* +0x34: 0 to 1, a window at 0 is not drawn */
    f32 openTimer;  /* +0x38: open timer, 1.0 when open; multiplies visibility in textStepDrawPath */
    s32 colourText;           /* +0x3C: first colour word, font colour of the window */
    s32 colourBox;           /* +0x40: second colour word, box colour */
    s32 textFlags;          /* +0x44: bit 0: balloon (clear: screen window) */
    s32 nameText;    /* +0x48: pointer to the speaker name, 0 when none */
    s8 *textStart;     /* +0x4C: text start pointer */
    s8 *windowStart;    /* +0x50 */
    s8 *cursor;         /* +0x54 */
    s8 *windowEnd;      /* +0x58 */
    s32 auxValue;         /* +0x5C */
    u8 packetBuffer[3];       /* +0x60: buffer passed to packetSpanUpdate */
    u8 stopped;           /* +0x63: stop flag set by <f> */
    u8 requestedRows;  /* +0x64: rows asked by <l> */
    u8 text[0x3B];      /* +0x65 */
    s32 changeProgress;         /* +0xA0: page change progress */
    u8 rowsPerPage;           /* +0xA4: rows per page */
    u8 unk_A5;
    u8 holdFrames;            /* +0xA6: minimum display time in frames */
    u8 heightDelta;           /* +0xA7: height difference of a row change */
    s8 printOffsetX;    /* +0xA8 */
    s8 printOffsetY;    /* +0xA9 */
} TextStep;

void buttonPictureAppendGifPackets(union GifRecord *gifPackets, s32 *gifPacketCount, struct TextTagOwner *owner);
void textStepBeginOpening();
void keywordLabelRelease();
void textStepUpdateActiveRow(TextStep *textStep);
void nameplateDraw();
void textSetBalloonMode(s32 mode);
void textSetInactiveTint();
void nameplateSetInactive();
void nameplateSetActive();
void scratchBatchRunCallbacks();
void balloonBatchAppendHeader();
void textGsQueueTexReset();
struct TextPacketEntry;
void textPacketListProcess(struct TextPacketEntry *packetEntry, TextStep *textStep);
void packetBufferSetCurrent(s32 key);
s8 *packetSpanUpdate(s8 *cursor, s8 *windowEnd, void *buffer, s32 advance);
s32 scratchBatchQueueCallback();
s32 xglFontGetStringWidth();
s32 xglFontPrint();
void buttonPictureClearWindow(void *key);
void textStepBeginClosing(TextStep *textStep);
void textStepSetRows(TextStep *textStep, s32 index);
void messageParamsSet(s32 mode, f32 x, f32 y);

/* Advances gTextStepCounter by one. */
void textStepCounterAdvance(void) {
    gTextStepCounter += 1;
}

extern const u8 gTextDefaults;

typedef struct ByteCell {
    u8 value;
} ByteCell;

/* Resets a text step to its defaults: flags, rect, scales and print offsets, then sets the active row. */
void textStepInitDefaults(TextStep *textStep) {
    memset(textStep, 0, 176);
    textStep->unk_04 = 1;
    textStep->statusBits |= 1;
    textStep->offsetX = 488.0f;
    textStep->offsetY = 93.0f;
    textStep->rectLeft = 11.0f;
    textStep->rectTop = 340.0f;
    textStep->rectRight = 499.0f;
    textStep->rectBottom = 433.0f;
    textStep->colourText = 0x6e2f2f2f;
    textStep->colourBox = 0x786c6448;
    textStep->visibility = 1.0f;
    textStep->sortKey = 0.0f;
    /* kept: a plain read of gTextDefaults does not match the byte view */
    textStep->packetBuffer[2] = ((const ByteCell *) &gTextDefaults)->value;
    textStep->openTimer = 1.0f;
    textStep->printOffsetX = 16;
    textStep->printOffsetY = 6;
    textStepUpdateActiveRow(textStep);
}

extern f32 gTextRowScale;

/* Sets rowsPerPage from the vertical position: (offsetY - 2 * printOffsetY + 0.1) / 27; a balloon with a name subtracts 25 first. */
void textStepUpdateActiveRow(TextStep *textStep) {
    f32 stepRow;

    if (textStep->textFlags & 1) {
        if (textStep->nameText != 0) {
            stepRow = ((textStep->offsetY - (textStep->printOffsetY * 2)) - 25.0f + 0.1f) *
                    gTextRowScale;
            textStep->rowsPerPage = stepRow;
            return;
        }
    }
    stepRow = ((textStep->offsetY - (textStep->printOffsetY * 2)) + 0.1f) * gTextRowScale;
    textStep->rowsPerPage = stepRow;
}

/* Releases the owner, clears the tag key and unk_04, and marks the step text pending (status bit 0x800, bit 0x1 cleared). */
void stepStateResetToPending(TextStep *textStep) {
    keywordLabelRelease();
    buttonPictureClearWindow(textStep);
    textStep->unk_04 = 0;
    textStep->statusBits = (textStep->statusBits & ~1) | 0x800;
}

s8 *textSkipBracketGroup();
s32 textSkipOpenBracket();
void stepStateResetWindow(TextStep *textStep);
void textStepSetColourText(TextStep *textStep, s32 fontColour);
void textStepSetColourBox(TextStep *textStep, s32 boxColour);
void textStepBindTags();
void textStepLayout(TextStep *textStep, s32 mode);
void textStepPeekMode();
void textSetBalloonMode();
s8 *textSkipNewlines(s8 *windowStart, s8 index);

/* Sets the draw mode and both tags from textFlags bit 0, stores the text start and the name pointer, resolves the mode and lays the step out. */
void stepStateSetup(TextStep *textStep, s32 textSource, s32 requestedMode) {
    u8 resolvedMode;
    s8 *textStart;
    s32 nameText;

    resolvedMode = requestedMode;
    if (textStep->textFlags & 1) {
        textSetBalloonMode(1);
        textStepSetColourText(textStep, 0x6E3E3030);
        textStepSetColourBox(textStep, 0x6E3E3030);
    } else {
        textSetBalloonMode(0);
        textStepSetColourText(textStep, 0x6E2F2F2F);
        textStepSetColourBox(textStep, 0x786C6448);
    }
    textStart = textSkipBracketGroup(textSource);
    textStep->textStart = textStart;
    nameText = textSkipOpenBracket(textSource);
    textStep->nameText = nameText;
    if (resolvedMode == 0) {
        textStepPeekMode(&resolvedMode, textStep, textStep->textStart);
    }
    textStepLayout(textStep, resolvedMode);
    textStepBindTags(textStep, textStep->textStart);
    textStepUpdateActiveRow(textStep);
    stepStateResetWindow(textStep);
}

void stepStateUpdateWindowEnd(TextStep *textStep);

/* Sets windowEnd from windowStart and rowsPerPage through textSkipNewlines, when windowStart is set. */
void stepStateUpdateWindowEnd(TextStep *textStep) {
    s8 *windowStart;

    windowStart = textStep->windowStart;
    if (windowStart != 0) {
        textStep->windowEnd = textSkipNewlines(windowStart, textStep->rowsPerPage);
    }
}

/* Sets the top-left corner to (x, y) and the bottom-right corner to (x + offsetX, y + offsetY). */
void stepStateSetOrigin(TextStep *textStep, f32 x, f32 y) {
    textStep->rectLeft = x;
    textStep->rectTop = y;
    textStep->rectRight = x + textStep->offsetX;
    textStep->rectBottom = y + textStep->offsetY;
}

/* Sets the four rect edges from the arguments, each converted with * 0x10 and the 0x7000 / 0x7200 base. */
void stepStateSetRectFixed(TextStep *textStep, f32 left, f32 top, f32 right, f32 bottom) {
    textStep->rectLeft = ((s32) left * 0x10) + 0x7000;
    textStep->rectTop = ((s32) top * 0x10) + 0x7200;
    textStep->rectRight = ((s32) right * 0x10) + 0x7000;
    textStep->rectBottom = ((s32) bottom * 0x10) + 0x7200;
}

typedef struct PairSnapshot {
    u8 bytes[8];
} PairSnapshot;

typedef struct VectorSnapshot {
    u8 bytes[16];
} VectorSnapshot;

typedef struct Vec2f {
    f32 x;
    f32 y;
} Vec2f;

typedef struct BalloonRectView {
    u8 unk_00[0x20];
    f32 rectLeft;
    f32 rectTop;
    f32 rectRight;
    f32 rectBottom;
    u8 unk_30[0x70 - 0x30];
    VectorSnapshot vectorSnapshot;
    PairSnapshot pairSnapshot;
} BalloonRectView;

void xglStudioCameraPlaneOffset(void *out, f32 x, f32 y);
void xglStudioSetActiveCameraMatrices(void);
s32 xglProjectPointToGsScreen(f32 *x, f32 *y, void *v);

/* Copies the scene point and the plane size into the balloon record, then fills its two screen rects. */
void balloonSetRectFromPoint(BalloonRectView *balloonRect, VectorSnapshot *vectorSource, Vec2f *planePosition) {
    VectorSnapshot planeOffset;
    VectorSnapshot summedVector;
    VectorSnapshot *summedOut;
    union {
        Vec2f v;
    } *planePositionView;

    /* kept: 8-byte struct copy of the pair */
    balloonRect->pairSnapshot = *(PairSnapshot *) planePosition;
    balloonRect->vectorSnapshot = *vectorSource;
    /* kept: the union view with the void cast; a plain Vec2f field read does not match */
    planePositionView = (void *) planePosition;
    xglStudioCameraPlaneOffset(&planeOffset, planePositionView->v.x, -planePositionView->v.y);
    summedOut = &summedVector;
    __asm__ __volatile__(
        "lqc2 $vf20, 0(%2)\n\tlqc2 $vf21, 0(%3)\n\tvadd.xyzw $vf20, $vf20, $vf21\n\tsqc2 $vf20, 0(%1)"
        : "=m"(*summedOut)
        : "r"(summedOut), "r"(vectorSource), "r"(&planeOffset)
        : "memory");
    xglStudioSetActiveCameraMatrices();
    xglProjectPointToGsScreen(&balloonRect->rectLeft, &balloonRect->rectTop, vectorSource);
    xglProjectPointToGsScreen(&balloonRect->rectRight, &balloonRect->rectBottom, &summedVector);
}

/* Returns the step offsets, scaled by 0.8888 on the balloon path (textFlags bit 0). */
void textStepGetScaledOffset(f32 *offsetX, f32 *offsetY, TextStep *textStep) {
    if (!(textStep->textFlags & 1)) {
        *offsetX = textStep->offsetX;
        *offsetY = textStep->offsetY;
    } else {
        *offsetX = textStep->offsetX * 0.8888f;
        *offsetY = textStep->offsetY * 0.8888f;
    }
}

/* Sets offsetX and offsetY, each only when its argument is not zero. */
void stepStateSetOffsetIfNonZero(TextStep *textStep, f32 x, f32 y) {
    if (x != 0.0f) {
        textStep->offsetX = x;
    }
    if (y != 0.0f) {
        textStep->offsetY = y;
    }
}

/* Points windowStart and cursor at textStart, then updates windowEnd. */
void stepStateResetWindow(TextStep *textStep) {
    s8 *textStart;

    textStart = textStep->textStart;
    textStep->windowStart = textStart;
    textStep->cursor = textStart;
    stepStateUpdateWindowEnd(textStep);
}

/* Sets status bit 0x20 (blendMode 1) or 0x40 (blendMode 2) in *statusBits, after textStepBeginOpening. */
void blendStateSetModeFlag(s32 *statusBits, s32 blendMode) {
    textStepBeginOpening();
    if (blendMode == 1) {
        *statusBits = *statusBits | 0x20;
    } else if (blendMode == 2) {
        *statusBits = *statusBits | 0x40;
    }
}

/* Releases the owner, clears the tag key and reinitialises the step with textStepBeginClosing, then sets status bit 0x20 (blendMode 1) or 0x40 (blendMode 2). */
void textStepBeginClose(TextStep *textStep, s32 blendMode) {
    keywordLabelRelease();
    buttonPictureClearWindow(textStep);
    textStepBeginClosing(textStep);
    if (blendMode == 1) {
        textStep->statusBits = textStep->statusBits | 0x20;
    } else if (blendMode == 2) {
        textStep->statusBits = textStep->statusBits | 0x40;
    }
}

/* Sets status bit 0x10 (started) and clears changeProgress; a non-zero requestedStepIndex is also applied with textStepSetRows. */
void textStepStartPageChange(TextStep *textStep, s32 requestedStepIndex) {
    s32 nextStatusBits;

    nextStatusBits = textStep->statusBits | 0x10;
    textStep->changeProgress = 0;
    textStep->statusBits = nextStatusBits;
    if (requestedStepIndex != 0) {
        textStepSetRows(textStep, requestedStepIndex);
    }
}

void textStepStateUpdate(TextTag *tag);
void drawListInsert(s32 *drawObject);

/* Per-frame update of an active step: runs the draw mode and textStepStateUpdate unless game loop flag 0x4000 is set, then drawListInsert while the step stays active. */
void textStepUpdateFrame(TextStep *textStep) {
    if (textStep->statusBits & 1) {
        if (!(gGameLoopRuntimeStorage.flags & 0x4000)) {
            if (textStep->textFlags & 1) {
                textSetBalloonMode(1);
            } else {
                textSetBalloonMode(0);
            }
            /* the original call passes a TextStep */
            textStepStateUpdate((TextTag *) textStep);
        }
        if (textStep->statusBits & 1) {
            drawListInsert((s32 *) textStep);
        }
    }
}

void stepStateDraw(TextStep *textStep);

/* Draws the step when its scales are positive and its rect lies on screen (balloon or screen window bounds). */
void textStepDrawIfVisible(TextStep *textStep) {
    if (textStep->textFlags & 1) {
        textSetBalloonMode(1);
    } else {
        textSetBalloonMode(0);
    }
    if (textStep->visibility <= 0.0f) {
        return;
    }
    if (textStep->rectRight <= textStep->rectLeft) {
        return;
    }
    if (textStep->rectBottom <= textStep->rectTop) {
        return;
    }
    if (textStep->textFlags & 1) {
        if (textStep->rectRight < 28672.0f) {
            return;
        }
        if (36864.0f <= textStep->rectLeft) {
            return;
        }
        if (textStep->rectBottom < 29184.0f) {
            return;
        }
        if (36352.0f <= textStep->rectTop) {
            return;
        }
    } else {
        if (textStep->rectRight < 0.0f) {
            return;
        }
        if (512.0f <= textStep->rectLeft) {
            return;
        }
        if (textStep->rectBottom < 0.0f) {
            return;
        }
        if (448.0f <= textStep->rectTop) {
            return;
        }
    }
    stepStateDraw(textStep);
}

typedef union GsQueueSlot {
    struct {
        u64 value;
        u64 reg;
    } regWrite;
    u64 words[2];
} GsQueueSlot;

void pageCursorDraw(GsQueueSlot *queue, s32 *count, void *a2, s32 flag);

/* Queues a GS TEX1_1 register write, then calls pageCursorDraw with the frame bit of gTextStepCounter. */
void textGsQueueTexReset(GsQueueSlot *gsQueue, s32 *queueCount, void *drawArg) {
    s32 frameBit;

    frameBit = gTextStepCounter & 8;
    gsQueue[*queueCount].words[1] = GS_TEX1_1;
    gsQueue[*queueCount].words[0] = 0;
    *queueCount += 1;
    pageCursorDraw(gsQueue, queueCount, drawArg, frameBit);
}

/* Scratch batch callback: appends the GIF packets of the text tag owner (buttonPictureAppendGifPackets). */
void textFlushCallback(void) {
    /* the original call passes no arguments */
    ((void (*)(void)) buttonPictureAppendGifPackets)();
}

/* Per-frame advance of a text step: 0.066 when statusBits 0x40 is set, 0.1 on the balloon path or by default, 0.0166 when textFlags 0x40 is set. */
f32 textStepAdvanceRate(TextStep *textStep) {
    if (textStep->statusBits & 0x40) {
        return 0.066f;
    }
    if (textStep->textFlags & 1) {
        return 0.1f;
    }
    if (textStep->textFlags & 0x40) {
        return 0.0166f;
    }
    return 0.1f;
}

/* Releases the owner, clears the tag key, moves windowStart to windowEnd and updates windowEnd. */
void stepStateSyncWindow(TextStep *textStep) {
    keywordLabelRelease();
    buttonPictureClearWindow(textStep);
    textStep->windowStart = textStep->windowEnd;
    stepStateUpdateWindowEnd(textStep);
}

void textStepBeginClose(TextStep *textStep, s32 blendMode);

/* Resets the blend state with mode 0 when holdFrames is zero. */
void textStepCloseWhenHeld(TextStep *textStep) {
    if (textStep->holdFrames == 0) {
        textStepBeginClose(textStep, 0);
    }
}

/* Advances the cursor through the scratch packet buffer, restarts the step when a different row count is requested, sets status bit 0x8 and processes the packet list while the scratchpad flag is set. */
void stepStateAdvanceText(TextStep *textStep, s32 advance)
{
    packetBufferSetCurrent(0x70003000);
    textStep->cursor = packetSpanUpdate(textStep->cursor, textStep->windowEnd, textStep->packetBuffer, advance);
    packetBufferSetCurrent(0);
    if ((textStep->requestedRows != 0) && (textStep->rowsPerPage != textStep->requestedRows)) {
        textStepStartPageChange(textStep, textStep->requestedRows);
        textStepUpdateActiveRow(textStep);
        stepStateUpdateWindowEnd(textStep);
    }
    if (textStep->stopped != 0) {
        textStep->statusBits |= 8;
    }
    if (SEF_SCRATCHPAD(s8, 0x3000) != 0) {
        textPacketListProcess((struct TextPacketEntry *) 0x70003000, textStep);
    }
}

struct TextStepCursor;
s32 textStepMeasureLine(f32 *rectOut, s8 *textStart, s8 *textEnd, s8 *extraTextEnd, struct TextStepCursor *cursor);
s32 textStepMeasureRect(f32 *rectOut, s8 *windowStart, s8 *cursor, s32 extra, TextStep *textStep);

/* Measures the text rect with textStepMeasureLine and adds the print offsets to it. */
s32 textStepMeasureRect(f32 *rectOut, s8 *windowStart, s8 *cursor, s32 extraTextEnd, TextStep *textStep) {
    if (textStepMeasureLine(rectOut, windowStart, cursor, extraTextEnd, (struct TextStepCursor *) textStep)) {
        rectOut[0] = rectOut[0] + textStep->printOffsetX;
        rectOut[1] = rectOut[1] + textStep->printOffsetY;
        rectOut[2] = rectOut[2] + textStep->printOffsetX;
        rectOut[3] = rectOut[3] + textStep->printOffsetY;
        return 1;
    }
    return 0;
}

/* Returns the step offsetX and offsetY through the two output pointers. */
void stepStateFetchOffset(f32 *offsetX, f32 *offsetY, TextStep *textStep) {
    *offsetX = textStep->offsetX;
    *offsetY = textStep->offsetY;
}

/* Stores auxValue. */
void stepStateSetAuxValue(TextStep *textStep, s32 auxValue) {
    textStep->auxValue = auxValue;
}

/* Stores the visibility, 0 to 1 (a window at 0 is not drawn). */
void textStepSetVisibility(TextStep *textStep, f32 visibility) {
    textStep->visibility = visibility;
}

/* Stores the colour word of the font (colourText). */
void textStepSetColourText(TextStep *textStep, s32 fontColour) {
    textStep->colourText = fontColour;
}

/* Stores the colour word of the window box (colourBox). */
void textStepSetColourBox(TextStep *textStep, s32 boxColour) {
    textStep->colourBox = boxColour;
}

/* Stores the sort key of the draw list (balloons store their camera distance). */
void textStepSetSortKey(TextStep *textStep, f32 sortKey) {
    textStep->sortKey = sortKey;
}

typedef union VectorWords {
    Vector4 vector;
    s32 words[4];
} VectorWords;

/* Same object as TextStep, with a 16-byte position at 0x90 where TextStep has the text tail:
   kept apart: the position and the text tail overlap at 0x90. */
typedef struct TextStepWithPosition {
    s32 statusBits; /* +0x00: status bits (0x8 dirty, 0x10 started, 0x80 hold, 0x800 text pending) */
    s32 unk_04;     /* +0x04: cleared by stepStateResetToPending */
    u8 unk_08[0x10 - 0x08];
    f32 offsetX; /* +0x10: added to rectX0 for rectX1 */
    f32 offsetY; /* +0x14: added to rectY0 for rectY1 */
    u8 unk_18[0x20 - 0x18];
    f32 rectLeft;       /* +0x20 */
    f32 rectTop;        /* +0x24 */
    f32 rectRight;      /* +0x28 */
    f32 rectBottom;     /* +0x2C */
    f32 sortKey;      /* +0x30 */
    f32 visibility; /* +0x34 */
    f32 openTimer;
    s32 colourText;             /* +0x3C */
    s32 colourBox;             /* +0x40 */
    s32 textFlags;        /* +0x44: bit 0: balloon (clear: screen window) */
    s32 nameText;      /* +0x48 */
    s8 *textStart;        /* +0x4C: text start pointer */
    s8 *windowStart;      /* +0x50 */
    s8 *cursor;           /* +0x54 */
    s8 *windowEnd;        /* +0x58 */
    s32 auxValue;         /* +0x5C */
    u8 packetBuffer[3];   /* +0x60: buffer passed to packetSpanUpdate */
    u8 stopped;             /* +0x63 */
    u8 requestedRows;    /* +0x64 */
    u8 text[0x2B];        /* +0x65 */
    VectorWords position; /* +0x90 */
    s32 changeProgress;           /* +0xA0 */
    u8 rowsPerPage;   /* +0xA4: current step index */
    u8 unk_A5;
    u8 holdFrames; /* +0xA6 */
    u8 heightDelta;
    s8 printOffsetX; /* +0xA8 */
    s8 printOffsetY; /* +0xA9 */
} TextStepWithPosition;

/* Stores the position in a TextStepWithPosition and sets textFlags bit 5. */
void textStepSetPosition(TextStepWithPosition *textStep, Vector4 *position) {
    textStep->position.vector = *position;
    textStep->textFlags |= 0x20;
}

/* Stores holdFrames (minimum display time) and sets status bit 0x80. */
void textStepSetHoldFrames(TextStep *textStep, s8 holdFrames) {
    textStep->holdFrames = holdFrames;
    textStep->statusBits |= 0x80;
}

extern char gTextMarkerChars[];
s8 *stringFindSubstring(s8 *text, char *accept);
void keywordLabelBind();

/* Binds every marker character of the text (the set in gTextMarkerChars) to the step through keywordLabelBind. */
void textStepBindTags(TextStepWithPosition *textStep, s8 *text) {
    while (*text != 0) {
        text = stringFindSubstring(text, gTextMarkerChars);
        if (text == 0) {
            break;
        }
        keywordLabelBind(textStep, text);
        text++;
    }
}

/* gTextDefaults: the default text speed read by textStepInitDefaults, then the minigame flag (set by messageSystemBegin; a balloon outside the minigame shows at most two rows). */
typedef struct TextDefaultsBlock {
    u8 textSpeed;
    u8 minigame;
} TextDefaultsBlock;

void textMeasureLines(f32 *offsetX, f32 *offsetY, s8 *textStart);
s32 textLineWidth(void *text);
s32 textFindCharOrEnd(s32, s32);

/* Lays out one text step: its print offsets, the name width when the step has a name, and the rectangle.
 * explicitRow 0 keeps the row from the text flags; any other value is the row itself. */
void textStepLayout(TextStep *textStep, s32 explicitRow) {
    s8 *labelText;
    s32 closeBracket;
    s32 width;
    s32 flags;

    if (textStep->textFlags & 1) {
        textStep->printOffsetX = 16;
        textStep->printOffsetY = 8;
    } else {
        textStep->printOffsetX = 16;
        textStep->printOffsetY = 6;
    }
    textMeasureLines(&textStep->offsetX, &textStep->offsetY, textStep->textStart);
    if (textStep->textFlags & 1) {
        labelText = (s8 *) textStep->nameText;
        if (labelText != 0) {
            closeBracket = textFindCharOrEnd((s32) labelText, ']');
            *(s8 *) closeBracket = 0;
            width = textLineWidth((s8 *) textStep->nameText);
            *(s8 *) closeBracket = ']';
            if (textStep->offsetX < (f32) width) {
                textStep->offsetX = (f32) width;
            }
        }
    }
    textStep->offsetX = textStep->offsetX + (f32) (textStep->printOffsetX * 2);
    flags = textStep->textFlags;
    if (explicitRow == 0) {
        if (flags & 1) {
            if (((TextDefaultsBlock *) &gTextDefaults)->minigame == 0 && 2.0f < textStep->offsetY) {
                textStep->offsetY = 2.0f;
            }
        } else if ((flags & 0xc0) == 0) {
            textStep->offsetY = 3.0f;
        }
    } else {
        textStep->offsetY = (f32) explicitRow;
    }
    textStep->offsetY = textStep->offsetY * 27.0f + (f32) (textStep->printOffsetY * 2);
    if (flags & 0x100) {
        textStep->offsetX = textStep->offsetX + 11.0f;
    }
    if ((textStep->textFlags & 1) && textStep->nameText != 0) {
        textStep->offsetY = textStep->offsetY + 25.0f;
    }
    if ((flags & 0xc1) == 0) {
        textStep->rectTop = 433.0f - textStep->offsetY;
    }
    textStep->rectRight = textStep->rectLeft + textStep->offsetX;
    textStep->rectBottom = textStep->rectTop + textStep->offsetY;
}

typedef struct PacketSpanBuffer {
    u8 unk00[2];
    u8 windowMode;
    u8 unk03;
    u8 unk04;
    u8 windowBytes[7];
} PacketSpanBuffer;

/* Scans the packet span of the text without keeping it: the requested rows replace the mode. */
void textStepPeekMode(u8 *resolvedMode, TextStepWithPosition *textStep, s8 *textStart) {
    PacketSpanBuffer savedSpan;
    PacketSpanBuffer *packetSpan;
    s8 *windowEnd;

    /* kept: explicit span view of the u8 packetBuffer field */
    packetSpan = (PacketSpanBuffer *) textStep->packetBuffer;
    windowEnd = textFindCharOrEnd(textStart, 0);
    savedSpan = *packetSpan;
    packetSpanUpdate(textStart, windowEnd, packetSpan, 0);
    if (textStep->requestedRows != 0) {
        *resolvedMode = textStep->requestedRows;
    }
    *packetSpan = savedSpan;
}

void balloonQueueDraw(TextStep *textStep);
s32 textFindLineBreak(TextStep *textStep);
void stepStateQueueFlush(TextStep *textStep);
void stepStateLayoutText(TextStep *textStep);
void stepStateDrawText(TextStep *textStep);
void textStepDrawPath(TextStepWithPosition *textStep);
void messageParamsSet(s32, f32, f32);

/* Draws the step: the balloon path (textFlags bit 0) queues the balloon draw (balloonQueueDraw), the screen window path calls textStepDrawPath; then the text is laid out and queued unless its status bits say it is done, and the scratch batch callbacks run. */
void stepStateDraw(TextStep *textStep)
{
    s32 textFlags;

    textFlags = textStep->textFlags;
    if (textFlags & 1) {
        if (!(textFlags & 2)) {
            messageParamsSet(0, 0.0f, 0.0f);
        } else {
            messageParamsSet(1, 0.0f, 0.0f);
        }
        balloonQueueDraw(textStep);
    } else {
        messageParamsSet(0, textStep->rectLeft, textStep->rectTop);
        textStepDrawPath(textStep);
    }
    if (textStep->textFlags & 1) {
        if (!(textStep->statusBits & 0x16)) {
            stepStateLayoutText(textStep);
            textFindLineBreak(textStep);
            stepStateQueueFlush(textStep);
        }
    } else if (!(textStep->statusBits & 6)) {
        stepStateDrawText(textStep);
        if (!(textStep->statusBits & 0x10)) {
            textFindLineBreak(textStep);
            stepStateQueueFlush(textStep);
        }
    }
    scratchBatchRunCallbacks();
}

/* Fade amount (openTimer * visibility) passed by address to fadeLayerPacketWrite. */
static f32 sTextFadeAmount;
void dialogueBandDraw();
void windowBoxDraw();
void windowBoxAnimatedDraw();
void fadeLayerPacketWrite();

/* Draws the step: the darkening fade layer for textFlags 0x40, the 0x80 path (windowBoxDraw / windowBoxAnimatedDraw), or the default path. */
void textStepDrawPath(TextStepWithPosition *textStep) {
    s32 holdFlag;

    if (textStep->textFlags & 0x40) {
        sTextFadeAmount = textStep->openTimer * textStep->visibility;
        scratchBatchQueueCallback(fadeLayerPacketWrite, &sTextFadeAmount);
        return;
    }
    holdFlag = textStep->textFlags & 0x80;
    if (holdFlag != 0) {
        if (textStep->statusBits & 6) {
            windowBoxAnimatedDraw(textStep, holdFlag);
            return;
        }
        windowBoxDraw(textStep, holdFlag);
        return;
    }
    dialogueBandDraw(textStep);
}

/* Queues balloonBatchAppendHeader (the balloon draw) on the batch with the step as argument. */
void balloonQueueDraw(TextStep *textStep) {
    scratchBatchQueueCallback(balloonBatchAppendHeader, textStep);
}

/* When textFlags 0x100 is set and the cursor has reached windowEnd (with 0x200, or status bits 0x108 set), backs the cursor over a trailing \n escape, measures the line into gTextLineBuffer and queues textGsQueueTexReset. Returns the queue result or the status value. */
s32 textFindLineBreak(TextStep *textStep)
{
    s32 textFlags;
    s32 lineBreakResult;
    s32 lineBreakStatus;
    s8 *windowEnd;
    s8 *textStart;
    s8 *candidate;
    s8 *cursor;

    textFlags = textStep->textFlags;
    lineBreakStatus = textFlags & 0x100;
    if ((lineBreakStatus != 0) && ((cursor = textStep->cursor, windowEnd = textStep->windowEnd, lineBreakStatus = cursor < windowEnd, lineBreakStatus == 0)))
    {
        if ((textFlags & 0x200) || ((lineBreakStatus = textStep->statusBits & 0x108, lineBreakStatus != 0)))
        {
            textStart = textStep->textStart;
            candidate = cursor - 2;
            if (((candidate >= textStart) && (candidate[0] == '\\')) && (cursor[-1] == 'n'))
            {
                for (;;)
                {
                    cursor = candidate;
                    candidate = cursor - 2;
                    if (candidate[0] == '\\')
                    {
                        if (cursor[-1] == 'n')
                        {
                            continue;
                        }
                    }
                    break;
                }

            }
            textStepMeasureRect(gTextLineBuffer, textStep->windowStart, cursor, 0, textStep);
            lineBreakResult = scratchBatchQueueCallback(textGsQueueTexReset, gTextLineBuffer);
            lineBreakStatus = lineBreakResult;
        }
    }
    return lineBreakStatus;
}

void textFlushCallback(void);

/* Queues textFlushCallback on the scratch batch with the step as argument. */
void stepStateQueueFlush(TextStep *textStep) {
    scratchBatchQueueCallback(textFlushCallback, textStep);
}

void keywordLabelsDraw(s8 *, s8 *);
s32 balloonPrintText(s32, s32);
void textDrawPacket(s32, s8 *, s8 *, u8 *);
s32 textDrawBracketTag(s32, s32);

/* Draws the text window through textDrawPacket, the name through textDrawBracketTag when the step has one, then the header and the slot tags of the window. */
void stepStateLayoutText(TextStep *textStep) {
    s32 labelOffset;

    labelOffset = 0;
    textDrawPacket(0x70000000, textStep->windowStart, textStep->cursor, textStep->text);
    if (textStep->nameText != 0) {
        labelOffset = textFindCharOrEnd(0x70000000, 0) + 5;
        textDrawBracketTag(labelOffset, textStep->nameText);
    }
    balloonPrintText(0x70000000, labelOffset);
    keywordLabelsDraw(textStep->windowStart, textStep->cursor);
}

/* Draws the name (with its plate unless textFlags 0x40 is set) and the step text at the print offsets; textFlags bit 0x800 switches the inactive-speaker grey tint on and off around both. */
void stepStateDrawText(TextStep *textStep) {
    s32 nameText;
    s32 textX;
    s32 textY;

    if (textStep->textFlags & 0x800) {
        textSetInactiveTint(1);
        scratchBatchQueueCallback(nameplateSetInactive, 0);
    }
    nameText = textStep->nameText;
    if (nameText != 0) {
        textDrawBracketTag(0x70000000, nameText);
        if (!(textStep->textFlags & 0x40)) {
            textX = gTextLabelBox[0] + xglFontGetStringWidth(0x70000000);
            textY = gTextLabelBox[1] + 0x14;
            gTextLabelBox[4] = textX;
            gTextLabelBox[5] = textY;
            scratchBatchQueueCallback(nameplateDraw, gTextLabelBox);
        }
        xglFontPrint((s32) (gWindowParams[0] + 25.0f), (s32) (gWindowParams[1] + -16.0f), 0xFFFFFF, 0x70000000);
    }
    textDrawPacket(0x70000000, textStep->windowStart, textStep->cursor, textStep->text);
    xglFontPrint((s32) (textStep->printOffsetX + gWindowParams[0]), (s32) (textStep->printOffsetY + gWindowParams[1] + 4.0f), 0xFFFFFF, 0x70000000);
    if (textStep->textFlags & 0x800) {
        textSetInactiveTint(0);
        scratchBatchQueueCallback(nameplateSetActive, 0);
    }
}

s32 gTextLabelBox[8] = { 25, -11, 0, 0, 0, 0, 0, 0 };

f32 gTextRowScale = 0.0370370373f;

u8 gTextStepCounter = 0;

char gTextMarkerChars[] = "<k";

/* .sbss, autobss: the uninitialized data of this file, in address order. */
s32 gNameplateInactive;
