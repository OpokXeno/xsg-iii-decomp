/*
 * OV02 original TU 23: 0x00a8abb0..0x00a8ac10 (3 functions)
 */
#include "common.h"
#include "main/sceneStateLayout.h"
#include "ov02/scene_layout_text.h"

/* Clears the scene layout message line (captionHide). Called by the battle sequence (tu045, tu000) and scene_load. */
void sceneLayoutTextClear(void) {
    captionHide();
}

/* Shows a string-table text as the scene layout message line (captionShow with both draw flags 0). Used by the msgOn native and scene_load. It sets no event flag. */
void sceneLayoutTextShow(char *text) {
    if (text != 0) {
        captionShow(text, 0, 0);
    }
}

/* Same body as sceneLayoutTextClear: clears the scene layout text at once; called from tu000 and scene_load. */
void sceneLayoutTextClearNow(void) {
    captionHide();
}
