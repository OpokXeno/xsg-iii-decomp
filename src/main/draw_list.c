#include "common.h"
#include "shared.h"

#include "main/sv_get_image_item.h"
#include "main/xgl_pad.h"


extern DrawList svDrawList;
extern int svDrawListFlushCode[];

/* A slot seen as its two doublewords. */
typedef union DrawSlot {
    Quadword quadword;
    u64 halves[2];
} DrawSlot;

/* The slot table seen as slots (DrawSlot) or as the Quadword entries of DrawList. */
typedef union DrawSlotView {
    Quadword *quads;
    DrawSlot *asSlots;
} DrawSlotView;

void xglSleep(void);


/* A 128-bit store or load of the +0x30 analog group (a C store of a zero is `por $4,$0,$0; sq $4,0x30(pad)`;
 * QuadwordZero would drop the por and change the register allocation of xglPadRead). */
typedef unsigned int PadQuadword __attribute__((mode(TI)));


extern PadRecord PadData[2];

void xglFontDebugPrintf(int x, int y, const char *format, ...);
void xglRenderClearFrame(void);

/* Writes flushCode to svDrawListFlushCode[0], the word that svDrawListFlush uses as the closing record of the list. */
void drawListSetFlushCode(int flushCode)
{
    svDrawListFlushCode[0] = flushCode;
}

/* Base of the slot table. */
Quadword *drawListGetSlots(void)
{
    return svDrawList.entries;
}

/* The slot at end_index, the first one past the queued slots. */
Quadword *drawListGetNextSlot(void)
{
    return svDrawList.entries + svDrawList.end_index;
}

/* Advances end_index by one slot. */
void drawListCommitSlot(void)
{
    svDrawList.end_index = svDrawList.end_index + 1;
}

/* Advances end_index by increment slots. */
void drawListCommitSlots(int increment)
{
    svDrawList.end_index = svDrawList.end_index + increment;
}

/* Appends one slot passed by value. */
void drawListAppendSlot(Quadword appendedSlot)
{
    svDrawList.entries[svDrawList.end_index] = appendedSlot;
    svDrawList.end_index = svDrawList.end_index + 1;
}

/* Appends one slot given as its two doublewords, the low one first. */
void drawListAppendSlotHalves(u64 lowDoubleword, u64 highDoubleword)
{
    DrawSlotView drawSlotView;

    /* the slot is written through the DrawSlot union drawSlotView (the halves are u64 stores); entries is a Quadword * */
    drawSlotView.quads = &svDrawList.entries[svDrawList.end_index];
    drawSlotView.asSlots->halves[0] = lowDoubleword;
    drawSlotView.asSlots->halves[1] = highDoubleword;
    svDrawList.end_index = svDrawList.end_index + 1;
}

/* Appends four consecutive slots copied from inputSlots. */
void drawListAppendFourSlots(const Quadword *inputSlots)
{
    int appendStart = svDrawList.end_index;
    svDrawList.end_index = appendStart + 4;
    svDrawList.entries[appendStart] = inputSlots[0];
    svDrawList.entries[appendStart + 1] = inputSlots[1];
    svDrawList.entries[appendStart + 2] = inputSlots[2];
    svDrawList.entries[appendStart + 3] = inputSlots[3];
}

/* Appends one slot copied from inputSlot. */
void drawListAppendSlotCopy(const Quadword *inputSlot)
{
    svDrawList.entries[svDrawList.end_index++] = *inputSlot;
}

/* Prints "RESET" and clears the frame every iteration until SELECT and START are held together on pad 0. */
void resetWaitForPad(void)
{
    while ((PadData[0].heldAndPressed & (PAD_SELECT | PAD_START)) != (PAD_SELECT | PAD_START)) {
        xglFontDebugPrintf(8, 8, "RESET");
        xglRenderClearFrame();
        xglSleep();
    }
}
