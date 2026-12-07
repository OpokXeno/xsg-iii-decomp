#include "common.h"
#include "shared.h"

#include "main/xgl_pad.h"
#include "main/xenoActor.h"

extern struct PadRecord PadData[2];
extern void *gifStateModeHook[];
struct XglCamera;
float xglAtan2Angle(float x, float y);
void assertFailed(const char *message, const char *file, int line);
void xglRenderClearFrame(void);
void xglSleep(void);
void XenoActorReleaseAll(void);
void studioCameraAt(struct XglCamera **camera, int index);
void pxyEnableFlag8(void);
void XenoActorDoit(void);
void XenoActorDisp(void);
void XenoActorPoolInitDefault(void);
struct XenoActor *XenoActorAlloc(void);
int testLoadFile(int *loadCursor, const char *path);

/* Moves the actor with the left stick (x and z) and the up and down buttons (y), and turns it to the stick direction. */
void glowUpdateFromPad(struct XenoActor *actor)
{
    actor->position.x += PadData[0].leftX * 0.001f;
    actor->position.z += PadData[0].leftY * 0.001f;
    if (PadData[0].held & PAD_UP) {
        actor->position.y += 0.1f;
    }
    if (PadData[0].held & PAD_DOWN) {
        actor->position.y -= 0.1f;
    }
    if (PadData[0].leftX != 0 || PadData[0].leftY != 0) {
        actor->rotation.y = xglAtan2Angle(PadData[0].leftY, PadData[0].leftX);
    }
}

/* Empty update step: nothing is moved (no caller). */
void glowUpdateEmpty(void)
{
}

/* Glow test scene: loads the landscape (nep.pxy and nep.txy) and Chaos (shionH00.pxy and shionH00.txy) as actors, lets the pad move Chaos until SELECT and START are pressed together, then releases the actors and clears gifStateModeHook. */
void glowRunScene(void)
{
    struct XenoActor *pLandscape;
    int loadCursor;
    struct XglCamera *camera;
    struct XenoActor *pChaos;

    loadCursor = 0x00e00000;
    XenoActorPoolInitDefault();
    pLandscape = XenoActorAlloc();
    if (pLandscape == 0) {
        assertFailed("pLandscape", "glow.euc.c", 167);
    }
    pLandscape->rsrc[XAct_Rsrc_MDL] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/nep.pxy");
    pLandscape->rsrc[XAct_Rsrc_TEX] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/nep.txy");
    if (pLandscape->rsrc[XAct_Rsrc_MDL] == 0) {
        assertFailed("pLandscape->rsrc[XAct_Rsrc_MDL]", "glow.euc.c", 170);
    }
    if (pLandscape->rsrc[XAct_Rsrc_TEX] == 0) {
        assertFailed("pLandscape->rsrc[XAct_Rsrc_TEX]", "glow.euc.c", 171);
    }

    pChaos = XenoActorAlloc();
    if (pChaos == 0) {
        assertFailed("pChaos", "glow.euc.c", 174);
    }
    pChaos->rsrc[XAct_Rsrc_MDL] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/shionH00.pxy");
    pChaos->rsrc[XAct_Rsrc_TEX] = testLoadFile(&loadCursor, "host0:/home/xeno/work/iwase/shionH00.txy");
    if (pChaos->rsrc[XAct_Rsrc_MDL] == 0) {
        assertFailed("pChaos->rsrc[XAct_Rsrc_MDL]", "glow.euc.c", 177);
    }
    if (pChaos->rsrc[XAct_Rsrc_TEX] == 0) {
        assertFailed("pChaos->rsrc[XAct_Rsrc_TEX]", "glow.euc.c", 178);
    }
    pChaos->position.x = 2.0f;

    while ((PadData[0].heldAndPressed & (PAD_SELECT | (PAD_START << 16))) != (PAD_SELECT | (PAD_START << 16))) {
        xglRenderClearFrame();
        glowUpdateFromPad(pChaos);
        studioCameraAt(&camera, 0);
        pxyEnableFlag8();
        XenoActorDoit();
        XenoActorDisp();
        xglSleep();
    }
    XenoActorReleaseAll();
    xglRenderClearFrame();
    gifStateModeHook[0] = 0;
}
