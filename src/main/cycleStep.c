#include "common.h"
#include "main/cyclicValue.h"

typedef unsigned short u16;
typedef int s32;

/* Empty step callback for a debug channel row that has no value to step. */
void cycleStepNoop(void) {

}

/* Empty step callback for a debug channel row that has no value to step. */
void cycleStepIdle(void) {

}

extern u16 gPad0HeldButtons[];
s32 channelTableSelectedRecordGet();

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x64]. */
void cycleStepARange100(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x64);
}


/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x64]. */
void cycleStepBRange100(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x64);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x80]. */
void cycleStepARange128(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x80);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x80]. */
void cycleStepBRange128(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x80);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0xFF]. */
void cycleStepARange255(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0xFF);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0xFF]. */
void cycleStepBRange255(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0xFF);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x168]. */
void cycleStepARange360(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x168);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x168]. */
void cycleStepBRange360(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x168);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x1C0]. */
void cycleStepARange448(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x1C0);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x1C0]. */
void cycleStepBRange448(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x1C0);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x200]. */
void cycleStepARange512(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x200);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0x200]. */
void cycleStepBRange512(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, 0, 0x200);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0x200, 0x200]. */
void cycleStepASymRange512(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, -0x200, 0x200);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0x200, 0x200]. */
void cycleStepBSymRange512(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, -0x200, 0x200);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0x100, 0x100]. */
void cycleStepASymRange256(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, -0x100, 0x100);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0x100, 0x100]. */
void cycleStepBSymRange256(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, -0x100, 0x100);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0x80, 0x7F]. */
void cycleStepASymRange128(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, -0x80, 0x7F);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0xA while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0x80, 0x7F]. */
void cycleStepBSymRange128(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0xA : 1, -0x80, 0x7F);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0x10 while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0xFFF, 0xFFF]. */
void cycleStepASymRange4095(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0x10 : 1, -0xFFF, 0xFFF);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0x10 while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [-0xFFF, 0xFFF]. */
void cycleStepBSymRange4095(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0x10 : 1, -0xFFF, 0xFFF);
}

/* Decrements the cyclic value at channelTableSelectedRecordGet() + 4 by 0x20 while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0xFFFF]. */
void cycleStepARange65535(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0x20 : 1, 0, 0xFFFF);
}

/* Increments the cyclic value at channelTableSelectedRecordGet() + 4 by 0x20 while SQUARE is held on pad 0 (bit 0x80 of gPad0HeldButtons[0], the held halfword of port 0), else by 1, within [0, 0xFFFF]. */
void cycleStepBRange65535(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (gPad0HeldButtons[0] & 0x80) ? 0x20 : 1, 0, 0xFFFF);
}