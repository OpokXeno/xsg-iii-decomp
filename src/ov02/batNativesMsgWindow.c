/*
 * Battle overlay original TU 34: 0x00a8d0f8..0x00a8d218 (5 functions)
 */
#include "common.h"
#include "shared.h"
#include "main/battle_shared.h"

#include "main/pad_data.h"
#include "main/battleHudWidgets.h"

int battleMessageIsOpen(void);

/* Script native msgWait: sets the busy flag while the tutorial message window is open and Circle is not pressed. */
int batMsgWait(int thread, int *busyFlag)
{
    if (battleMessageIsOpen() != 0 && !(PadData[0].directionPressed & PAD_CIRCLE)) {
        *busyFlag = 1;
    }
    return 1;
}

void battleMessageClose(void);

/* Script native msgClose: closes the tutorial message window (battleMessageClose) and returns 1. */
s32 batMsgClose(void) {
    battleMessageClose();
    return 1;
}

/* Script native tutorial: returns the thread slot of the VM that was saved, or -1 when none is saved. */
s32 batTutorial(void) {
    if (!(gBattleRequest.battleFlags & BATTLE_REQUEST_SLOT_SAVED)) {
        return -1;
    }
    return gBattleRequest.enemySlot;
}

int vmArgGet(int thread, int index);
s32 pointerRingSetActive(s32);

/* Script native showCursor: sets the cursor origin of the message window from arguments 1 (x) and 2 (y), then shows it (current 1). */
int batShowCursor(int thread)
{
    PointerRingOrigin position;
    int x = vmArgGet(thread, 1);
    int y = vmArgGet(thread, 2);

    position.y = y;
    position.x = x;
    pointerRingSetOrigin(position);
    pointerRingSetActive(1);
    return 1;
}

/* Script native hideCursor: hides the message window cursor (current 0). */
void batHideCursor(void) {
    pointerRingSetActive(0);
}
