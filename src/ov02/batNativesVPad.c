#include "common.h"
#include "shared.h"
#include "ov02/battle_turn_order.h"

/* Script natives VPadEnable and VPadDisable: switch the battle virtual pad mode on (1) or off (0); they always return 1. */
int VPadEnable(void);
int VPadDisable(void);

int VPadEnable(void)
{
    dataVPadModeSet(1);
    return 1;
}

int VPadDisable(void)
{
    dataVPadModeSet(0);
    return 1;
}

typedef int s32;
struct SbThread;
int vmArgGet(struct SbThread *thread, int argIndex);

/* Script native VPadSet: sets the virtual pad from the first script argument (low 16 bits) and returns 1. */
s32 VPadSet(struct SbThread *thread) {
    s32 virtualPad;

    virtualPad = vmArgGet(thread, 1);
    dataVPadSet(virtualPad & 0xFFFF);
    return 1;
}
