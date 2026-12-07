/*
 * Battle overlay original TU 33: 0x00a8d018..0x00a8d0f8 (3 functions)
 */
#include "common.h"
#include "ov02/scene_layout_text.h"

struct SbThread;
int vmArgGet(struct SbThread *thread, int argIndex);
int vmStringGet(struct SbThread *thread, int key);

/* Script native msgOn: shows the message line whose text is the keyed entry named by argument 1 (captionShow). It sets no flag. */
int batMsgOn(struct SbThread *call)
{
    sceneLayoutTextShow((char *) vmStringGet(call, vmArgGet(call, 1)));
    return 1;
}

typedef int s32;

/* Script native msgOff: clears the message line at once and returns 1. */
s32 batMsgOff(void) {
    sceneLayoutTextClearNow();
    return 1;
}

s32 battleMessageStart(s32, s32, s32);
s32 battleMessageOpen();

/* Script native msgOpen: opens the tutorial message window at (argument 1, argument 2) with the text of the keyed entry named by argument 3, then enables it. No voice is played. */
s32 batMsgOpen(struct SbThread *thread) {
    s32 textX;
    s32 textY;
    int entryKey;
    int textSource;

    textX = vmArgGet(thread, 1);
    textY = vmArgGet(thread, 2);
    entryKey = vmArgGet(thread, 3);
    textSource = vmStringGet(thread, entryKey);
    battleMessageStart(textX, textY, textSource);
    battleMessageOpen();
    return 1;
}
