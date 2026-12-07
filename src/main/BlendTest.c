#include "common.h"

#include "shared.h"
#include "main/assert_fail.h"
#include "main/xgl_pad.h"
#include "main/xenoActor.h"
#include "main/xgl_2.h"

int battleResultRunOnce(int mode);

/* Runs the result screen (battleResultRunOnce) with option 0. It touches no blend state; nothing calls it. */
void resultScreenRunDefault(void) {
    battleResultRunOnce(0);
}

/* Empty start hook (the BRAVE STORY launcher row uses the stop one); nothing calls it. */
void blendNoopStart(void) {
}

/* Empty function: the action of the BRAVE STORY row of the debug launcher. */
void blendNoopStop(void) {
}


enum BlendTestPath {
    PATH_MDL,
    PATH_TEX,
    PATH_XHR,
    PATH_XAP,
    PATH_COUNT
};

typedef struct BlendTestPathTable {
    const char *file[2][PATH_COUNT];
} BlendTestPathTable;

extern const char gTestSourceFileName[];
extern const BlendTestPathTable gBlendTestPathTable;
extern PadRecord PadData[2];
XenoActor *XenoActorAlloc(void);
int XenoActorRebuildBuffers(XenoActor *actor);
void XenoActorDoit(void);
void XenoActorDisp(void);
void XenoActorPoolInitDefault(void);
void XenoActorReleaseAll(void);
void XenoActorSetHoldFlag(void);
void XenoActorClearHoldFlag(void);
void XenoActorRequestLocalBlend(XenoActor *actor);
void XenoActorSetBlendFrames(XenoActor *actor, float value);
void XenoActorSetMode(XenoActor *actor, u32 mode);
void xglStudioReset(void);
void xglStudioMainCameraInit(void);
void xglCameraSetPadPort(XglCamera *camera, int port);
void xglCameraSetWindow(XglCamera *camera, int left, int top, int right, int bottom);
XglCamera *xglStudioSelectGetActiveCamera(int studio_index);
void xglRenderClearFrame(void);
void xglSleep(void);
u32 xglSRand(void);
void setCurrentStudio(int studio);
void studioCameraAt(XglCamera **camera, int index);
void pxySetFieldMode(int enabled);
int testLoadFile(int *loadAddr, const char *path);

const BlendTestPathTable gBlendTestPathTable = {
    {
        { gTestSourceFileName + 0x10, gTestSourceFileName + 0x38, gTestSourceFileName + 0x60, gTestSourceFileName + 0x88 },
        { gTestSourceFileName + 0xB8, gTestSourceFileName + 0xE8, gTestSourceFileName + 0x118, gTestSourceFileName + 0x88 },
    },
};

/* Blend test: loads the test map and two actors, then runs the pad loop until SELECT+START. */
void blendTestMain(void) {
    BlendTestPathTable actorPathTable;
    int loadCursor;
    XglCamera *camera;
    XenoActor *mapActor;
    XenoActor *actors[2];
    u32 i;
    int holdMode;

    loadCursor = 0xE00000;
    actorPathTable = gBlendTestPathTable;
    holdMode = 0;
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 2;
    xglCameraSetPadPort(camera, 0);

    mapActor = XenoActorAlloc();
    if (mapActor == 0) {
        assertFailed("pMap", "BlendTest.euc.c", 62);
    }
    mapActor->rsrc[XAct_Rsrc_MDL] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/E2_MOM04_EVA.pxy");
    mapActor->rsrc[XAct_Rsrc_TEX] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/E2_MOM04_EVA.txy");
    if (mapActor->rsrc[XAct_Rsrc_MDL] == 0) {
        assertFailed("pMap->rsrc[XAct_Rsrc_MDL]", "BlendTest.euc.c", 65);
    }
    if (mapActor->rsrc[XAct_Rsrc_TEX] == 0) {
        assertFailed("pMap->rsrc[XAct_Rsrc_TEX]", "BlendTest.euc.c", 66);
    }

    for (i = 0; i < 2; i++) {
        actors[i] = XenoActorAlloc();
        actors[i]->rsrc[XAct_Rsrc_MDL] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_MDL]);
        actors[i]->rsrc[XAct_Rsrc_TEX] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_TEX]);
        actors[i]->rsrc[XAct_Rsrc_XHR] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_XHR]);
        actors[i]->rsrc[XAct_Rsrc_XAP] = testLoadFile(&loadCursor, actorPathTable.file[i][PATH_XAP]);
        if (actors[i]->rsrc[XAct_Rsrc_MDL] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_MDL] != NULL", "BlendTest.euc.c", 77);
        }
        if (actors[i]->rsrc[XAct_Rsrc_TEX] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_TEX] != NULL", "BlendTest.euc.c", 78);
        }
        if (actors[i]->rsrc[XAct_Rsrc_XHR] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_XHR] != NULL", "BlendTest.euc.c", 79);
        }
        if (actors[i]->rsrc[XAct_Rsrc_XAP] == 0) {
            assertFailed("pAct[i]->rsrc[XAct_Rsrc_XAP] != NULL", "BlendTest.euc.c", 80);
        }
        ((DoublewordVector4 *) &actors[i]->position)->vector.x += (float) i;
        XenoActorRebuildBuffers(actors[i]);
    }

    if ((PadData[0].heldAndPressed & (PAD_SELECT | (PAD_START << 16))) != (PAD_SELECT | (PAD_START << 16))) {
        do {
            studioCameraAt(&camera, 0);
            pxySetFieldMode(1);
            if (PadData[0].held & 0x8000) {
                xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 0, 512, 448);
            } else {
                xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 28, 512, 348);
            }
            if (PadData[0].repeated & 0x10) {
                OffsetTable *xapModeTable = actors[0]->rsrc[XAct_Rsrc_XAP];
                XenoActorSetBlendFrames(actors[0], 10.0f);
                XenoActorRequestLocalBlend(actors[0]);
                XenoActorSetMode(actors[0], xglSRand() % xapModeTable->count);
            }
            if (PadData[0].repeated & 0x40) {
                OffsetTable *xapModeTable = actors[1]->rsrc[XAct_Rsrc_XAP];
                XenoActorSetBlendFrames(actors[1], 20.0f);
                XenoActorRequestLocalBlend(actors[1]);
                XenoActorSetMode(actors[1], xglSRand() % xapModeTable->count);
            }
            if (PadData[0].pressed & 0x1000) {
                holdMode = holdMode != 1;
            }
            if (PadData[0].repeated & 0x4000) {
                holdMode = 2;
            }
            if (holdMode != 1) {
                XenoActorDoit();
            }
            if (holdMode == 1) {
                XenoActorSetHoldFlag();
            } else {
                XenoActorClearHoldFlag();
            }
            if (holdMode == 2) {
                holdMode = 1;
            }
            XenoActorDisp();
            xglSleep();
        } while ((PadData[0].heldAndPressed & (PAD_SELECT | (PAD_START << 16))) !=
                 (PAD_SELECT | (PAD_START << 16)));
    }
    xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 0, 512, 448);
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

