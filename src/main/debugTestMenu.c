#include "common.h"
#include "shared.h"
#include "main/gifState.h"

#include "main/xgl_pad.h"

extern GifStatusBlock gifStatus;
/* Scaffold data without a config name (splat names): the per-mode table of pointer-sized entries, and the
 * word the selected entry is copied into. */
extern void *gifStateEffectDraws[];
void gifStateDrawRadialBlur();
void gifStateDrawRing();
void gifStateDrawCameraQuad();
void gifStateDrawJitterGrid();
void gifStateDrawFadeQuad();
void gifStateDrawNone();
extern void *gifStateModeHook[];

/* Selects effect mode effectMode (0 to 5): the mode hook gets its draw routine, gifStatus records the mode and resets the ratio to 1.0. Other values are ignored. */
void gifStateSetMode(int effectMode)
{
    if (effectMode < 6) {
        gifStateModeHook[0] = gifStateEffectDraws[effectMode];
        gifStatus.state = effectMode;
        gifStatus.ratio = 1.0f;
    }
}

/* Clears the mode hook so that no effect draw runs (sdv.c calls it on reset). */
void gifStateClearModeHook(void) {
    gifStateModeHook[0] = 0;
}

/* Empty callback: a menu step that does nothing (debugTestMenuMain runs it before and after a menu entry). */
void gifStateNoOp(void)
{
}

void eventViewerFileMenu(void);
void movieListScreen(void);
void motionViewerMenuRun(void);
void glowRunScene(void);
void tiWaterSceneLoop(void);
void blendTestMain(void);
void cullingTestMain(void);
void blendNoopStop(void);
void XstAnimTestMain(void);
void scisTestRun(void);
void narrEvCatPictureTest(void);
void gtestAmuroScene(void);
void gtestAmuroTwoScene(void);
void gtestGundamScene(void);
void motionViewerNoOp(void);
void cflLightTestMainLoop(void);
void xglFontPrint(int x, int y, unsigned int color, const char *text);
void xglFontPrintDirect(const char *text);
void xglFontDebugPrefixSet(int *debugPrefix);
int xglFontLoad(int, int);
extern PadRecord PadData[];
void xglSleep(void);
extern int gifStateTravelAlpha;
extern int *gFontDebugPrefix;

/*
 * Debug test-menu loop: lists the sixteen test scenes, moves the cursor with the d-pad and runs the
 * highlighted one with CIRCLE (0x20); SELECT held with START pressed leaves the loop.
 * The rows BRAVE STORY (blendNoopStop) and MODEL VIEWER (motionViewerNoOp) run empty functions: their
 * labels name programs that are not in this build.
 */
void debugTestMenuMain(void) {
    void (*menuActions[16])(void) = {eventViewerFileMenu,    movieListScreen, motionViewerMenuRun,    glowRunScene,
                               tiWaterSceneLoop, blendTestMain, cullingTestMain,  blendNoopStop,
                               XstAnimTestMain,    scisTestRun, narrEvCatPictureTest,    gtestAmuroScene,
                               gtestAmuroTwoScene,    gtestGundamScene, motionViewerNoOp, cflLightTestMainLoop};
    const char *menuLabels[16] = {
        /* JP: ・ＥＶＥＮＴ　ＶＩＥＷＥＲ
         * EN: - EVENT VIEWER */
        "\xa1\xa6\xa3\xc5\xa3\xd6\xa3\xc5\xa3\xce\xa3\xd4\xa1\xa1\xa3\xd6\xa3\xc9\xa3\xc5\xa3\xd7\xa3\xc5\xa3\xd2" /* ・ＥＶＥＮＴ　ＶＩＥＷＥＲ */
        ,
        /* JP: ・ＭＯＶＩＥ　ＶＩＥＷＥＲ
         * EN: - MOVIE VIEWER */
        "\xa1\xa6\xa3\xcd\xa3\xcf\xa3\xd6\xa3\xc9\xa3\xc5\xa1\xa1\xa3\xd6\xa3\xc9\xa3\xc5\xa3\xd7\xa3\xc5\xa3\xd2" /* ・ＭＯＶＩＥ　ＶＩＥＷＥＲ */
        ,
        /* JP: ・ＭＯＴＩＯＮ　ＶＩＥＷＥＲ
         * EN: - MOTION VIEWER */
        "\xa1\xa6\xa3\xcd\xa3\xcf\xa3\xd4\xa3\xc9\xa3\xcf\xa3\xce\xa1\xa1\xa3\xd6\xa3\xc9\xa3\xc5\xa3\xd7\xa3\xc5\xa3\xd2" /* ・ＭＯＴＩＯＮ　ＶＩＥＷＥＲ */
        ,
        /* JP: ・ＧＬＯＷ
         * EN: - GLOW */
        "\xa1\xa6\xa3\xc7\xa3\xcc\xa3\xcf\xa3\xd7" /* ・ＧＬＯＷ */,
        /* JP: ・ＷＡＴＥＲ
         * EN: - WATER */
        "\xa1\xa6\xa3\xd7\xa3\xc1\xa3\xd4\xa3\xc5\xa3\xd2" /* ・ＷＡＴＥＲ */,
        /* JP: ・ＢＬＥＮＤ
         * EN: - BLEND */
        "\xa1\xa6\xa3\xc2\xa3\xcc\xa3\xc5\xa3\xce\xa3\xc4" /* ・ＢＬＥＮＤ */,
        /* JP: ・ＣＵＬＬＩＮＧ
         * EN: - CULLING */
        "\xa1\xa6\xa3\xc3\xa3\xd5\xa3\xcc\xa3\xcc\xa3\xc9\xa3\xce\xa3\xc7" /* ・ＣＵＬＬＩＮＧ */,
        /* JP: ・ＢＲＡＶＥ　ＳＴＯＲＹ
         * EN: - BRAVE STORY */
        "\xa1\xa6\xa3\xc2\xa3\xd2\xa3\xc1\xa3\xd6\xa3\xc5\xa1\xa1\xa3\xd3\xa3\xd4\xa3\xcf\xa3\xd2\xa3\xd9" /* ・ＢＲＡＶＥ　ＳＴＯＲＹ */
        ,
        /* JP: ・ＸＳＴ　ＡＮＩＭ
         * EN: - XST ANIM */
        "\xa1\xa6\xa3\xd8\xa3\xd3\xa3\xd4\xa1\xa1\xa3\xc1\xa3\xce\xa3\xc9\xa3\xcd" /* ・ＸＳＴ　ＡＮＩＭ */,
        /* JP: ・ＳＣＩＳ
         * EN: - SCIS */
        "\xa1\xa6\xa3\xd3\xa3\xc3\xa3\xc9\xa3\xd3" /* ・ＳＣＩＳ */,
        /* JP: ・ＮＡＲＲ
         * EN: - NARR */
        "\xa1\xa6\xa3\xce\xa3\xc1\xa3\xd2\xa3\xd2" /* ・ＮＡＲＲ */,
        /* JP: ・ＡＭＵＲＯ
         * EN: - AMURO */
        "\xa1\xa6\xa3\xc1\xa3\xcd\xa3\xd5\xa3\xd2\xa3\xcf" /* ・ＡＭＵＲＯ */,
        /* JP: ・ＡＭＵＲＯ２
         * EN: - AMURO 2 */
        "\xa1\xa6\xa3\xc1\xa3\xcd\xa3\xd5\xa3\xd2\xa3\xcf\xa3\xb2" /* ・ＡＭＵＲＯ２ */,
        /* JP: ・ＧＵＮＤＡＭ
         * EN: - GUNDAM */
        "\xa1\xa6\xa3\xc7\xa3\xd5\xa3\xce\xa3\xc4\xa3\xc1\xa3\xcd" /* ・ＧＵＮＤＡＭ */,
        /* JP: ・ＭＯＤＥＬ　ＶＩＥＷＥＲ
         * EN: - MODEL VIEWER */
        "\xa1\xa6\xa3\xcd\xa3\xcf\xa3\xc4\xa3\xc5\xa3\xcc\xa1\xa1\xa3\xd6\xa3\xc9\xa3\xc5\xa3\xd7\xa3\xc5\xa3\xd2" /* ・ＭＯＤＥＬ　ＶＩＥＷＥＲ */
        ,
        /* JP: ・ＣＦ　ＬＩＧＨＴ
         * EN: - CF LIGHT */
        "\xa1\xa6\xa3\xc3\xa3\xc6\xa1\xa1\xa3\xcc\xa3\xc9\xa3\xc7\xa3\xc8\xa3\xd4" /* ・ＣＦ　ＬＩＧＨＴ */
    };
    int selectedIndex;
    int row;
    unsigned short repeatedButtons;

    selectedIndex = 0;
    gifStateNoOp();
    xglFontLoad(1, 0);
    for (;;) {
        xglFontDebugPrefixSet(gFontDebugPrefix);
        if ((PadData[0].heldAndPressed & 0x08000100) == 0x08000100) {
            break;
        }
        repeatedButtons = PadData[0].repeated;
        /* kept: the net-zero -- ++ steps below decide the emitted order (removing them is NOTSTRICT) */
        if (repeatedButtons & PAD_UP) {
            selectedIndex--;
            selectedIndex++;
            selectedIndex--;
        }
        if (repeatedButtons & PAD_DOWN) {
            selectedIndex++;
            selectedIndex--;
            selectedIndex++;
        }
        if (selectedIndex < 0) {
            selectedIndex = 15;
        }
        if (selectedIndex >= 16) {
            selectedIndex = 0;
        }
        if ((PadData[0].pressed & 0x20) && menuActions[selectedIndex] != 0) {
            menuActions[selectedIndex]();
            gifStateNoOp();
        }
        for (row = 0; row < 16; row++) {
            if (selectedIndex == row) {
                xglFontPrint(20, row * 20 + 20, 0xFFFFFF,
                             "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col60c000;");
                xglFontPrintDirect(menuLabels[row]);
            } else {
                xglFontPrint(20, row * 20 + 20, 0xFFFFFF,
                             "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
                xglFontPrintDirect(menuLabels[row]);
            }
        }
        xglSleep();
    }
}

void *gifStateEffectDraws[16] = {
    gifStateDrawRadialBlur,
    gifStateDrawRing,
    gifStateDrawCameraQuad,
    gifStateDrawJitterGrid,
    gifStateDrawFadeQuad,
    gifStateDrawNone,
};

int *gFontDebugPrefix = &gifStateTravelAlpha + 1;
