#include "common.h"
#include "main/xgl_pad.h"

typedef int s32;
typedef unsigned int u32;

extern PadRecord PadData[];
void assertFailed(const char *message, const char *file, int line);

#define PAD_PORT_COUNT 8U

/* Returns the pad record of controller port `port`; the assert allows ports 0 to 7. */
PadRecord *padGetPortData(u32 port) {
    if (port >= PAD_PORT_COUNT) {
        assertFailed("(0<= nPort) && (nPort < 8)", "pad.euc.c", 0x19A);
    }
    return &PadData[port];
}

/* Nonzero when every bit of buttons was pressed this frame (pad->pressed). */
s32 padPressedAll(PadRecord *pad, s32 buttons) {
    return (~pad->pressed & buttons) == 0;
}

/* Nonzero when every bit of buttons is held (pad->held). */
s32 padHeldAll(PadRecord *pad, s32 buttons) {
    return (~pad->held & buttons) == 0;
}
