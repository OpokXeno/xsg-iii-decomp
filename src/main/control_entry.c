#include "common.h"
#include "shared.h"
#include "main/assert_fail.h"
#include "main/xgl_font.h"

void xglSleep(void);
void xglRenderFrame(void);
void xglStudioUpdate(void);
void xglCdControlThread(void);
void sceSifInitRpc(unsigned int mode);
void sceCdInit(unsigned int mode);
int sceSifRebootIop(const char *image);
int sceSifSyncIop(void);
void sceSifInitIopHeap(void);
void sceSifLoadFileReset(void);
void sceCdMmode(int media);
void sceFsReset(void);
void xglCdInitHookNoop(void);
void xglCdSifLoadModule(const char *name, const char *args);
void soundIopDriverStart(void);
void soundIopParam(int a, int b, int c);
void xglCdInitial(void);
void soundDriverSetup(void);
void xglPadInitial(void);
void xglMcInitial(void);
void xglDmaInitial(void);
void xglIntrInit(void);
void xglGeometryInit(void);
void xglPacketInitDoubleBuffer(unsigned int base, unsigned int size, float rate);
void xglRenderInit(void);
void moviePlayerSetSize(void);
void systemStateInit(void);

const char iopRebootImagePath[32] = "cdrom0:\\IOP\\IOPRP300.IMG;1";
const char sio2manModuleName[8] = "sio2man";
const char mcmanModuleName[8] = "mcman";
const char mcservModuleName[8] = "mcserv";
const char padmanModuleName[8] = "padman";
const char libsdModuleName[8] = "libsd";
const char sdrdrvModuleName[8] = "sdrdrv";
const char adxiModuleName[16] = "cri_adxi";
const char adxiModuleArgs[24] = "sdinit=0\0spucore=2";
const char sndfiModuleName[8] = "sndfi";
const char iopsubModuleName[16] = "iopsub";

/*
 * Boots the system: reboots the IOP and waits for it, loads its SIF, CD, memory card, pad, CRI and sound modules,
 * then initialises the CD, pad, memory card, DMA, interrupt, geometry, packet, render, font and movie subsystems.
 */
void InitializeSystem(void) {
    sceSifInitRpc(0);
    sceCdInit(0);
    while (sceSifRebootIop(iopRebootImagePath) == 0) {
    }
    while (sceSifSyncIop() == 0) {
    }
    sceSifInitRpc(0);
    sceSifInitIopHeap();
    sceSifLoadFileReset();
    sceCdInit(0);
    sceCdMmode(2);
    sceFsReset();
    xglCdInitHookNoop();
    xglCdSifLoadModule(sio2manModuleName, 0);
    xglCdSifLoadModule(mcmanModuleName, 0);
    xglCdSifLoadModule(mcservModuleName, 0);
    xglCdSifLoadModule(padmanModuleName, 0);
    xglCdSifLoadModule(libsdModuleName, 0);
    xglCdSifLoadModule(sdrdrvModuleName, 0);
    soundIopDriverStart();
    soundIopParam(1, 0x8000, 0);
    xglCdSifLoadModule(adxiModuleName, adxiModuleArgs);
    xglCdSifLoadModule(sndfiModuleName, 0);
    xglCdSifLoadModule(iopsubModuleName, 0);
    xglCdInitial();
    soundDriverSetup();
    xglPadInitial();
    xglMcInitial();
    xglDmaInitial();
    xglIntrInit();
    iopSubBindRpcServer();
    xglGeometryInit();
    xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f);
    xglRenderInit();
    xglFontInitial();
    moviePlayerSetSize();
    systemStateInit();
}

extern int mainParamArgc;
extern char **mainParamArgv;
void bootRuntimeSetup(void);
void BootDisplay(void);
void xglCdOpenDevice(void);
void xglRenderScaledBegin(void);
void xglStudioInit(void);
void seLoadMasterBank(void);
void LogoFirst(void);
void xglCdLoadOverlay(unsigned int overlay);
unsigned int Title(void);

/* An overlay entry word (low 24 bits: the code address) seen as an address or as the function it names. */
typedef union TitleResultWord {
    unsigned int screenAddress;
    unsigned int (*call)(void);
} TitleResultWord;

/*
 * Program entry after the startup code: stores argc and argv, boots the display and the system, then loops over
 * the title screen. A 0 result or the title's own entry reruns it; any other result loads the overlay in its top
 * byte and calls the screen at the low 24 bits. Never returns.
 */
int gameBootAndScreenLoop(int argc, char **argv) {
    unsigned int selection;
    TitleResultWord chosenScreen;

    bootRuntimeSetup();
    mainParamArgc = argc;
    mainParamArgv = argv;
    BootDisplay();
    InitializeSystem();
    xglCdOpenDevice();
    xglRenderScaledBegin();
    xglRenderFrame();
    xglCdControlThread();
    xglStudioInit();
    xglStudioUpdate();
    seLoadMasterBank();
    xglCdLoadOverlay(1);
    LogoFirst();

    for (;;) {
        xglCdLoadOverlay(1);
        selection = Title();
        if (selection == 0) {
            continue;
        }
        chosenScreen.screenAddress = selection & 0xFFFFFF;
        if (chosenScreen.call == Title) {
            continue;
        }
        if ((selection >> 24) == 1) {
            continue;
        }
        xglCdLoadOverlay(selection >> 24);
        chosenScreen.call();
    }
}

/* Runs one frame step: renders (draw, sound settings and pad read), ticks the disc service and updates the studios. Every screen
 * loop calls it once per frame. */
void xglSleep(void) {
    xglRenderFrame();
    xglCdControlThread();
    xglStudioUpdate();
}

int mainParamArgc = 0;
char **mainParamArgv = 0;
