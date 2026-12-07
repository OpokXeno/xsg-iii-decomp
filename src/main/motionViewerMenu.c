#include "common.h"

#include "main/xgl_pad.h"
#include "main/xgl_2.h"

typedef int s32;

typedef unsigned char u8;

typedef short s16;

/* Host file request block at gMotionViewerRequestRecord: text window at 0x10, requested file name at 0x11C. A tool on the
 * development PC would write the chosen name into it; this executable has no such tool. */
typedef struct MotionViewerTextRequest {
    s32 unk_00;
    s32 textX;
    s32 textY;
    s32 fileRequestPending;           /* 0x0C: set to 1 while a file request is pending */
    char message[0x100];        /* 0x10 */
    s32 unk_110;
    s32 unk_114;
    void *printFunction;        /* 0x118: xglFontDebugPrintf */
    char fileName[0x102];       /* 0x11C */
    s16 unk_21E;
    s16 unk_220;
} MotionViewerTextRequest;

typedef struct MotionViewerSlotRecord {
    u8 unk_00[0x2C];
} MotionViewerSlotRecord;

#define gMotionViewerTextRequest (*(MotionViewerTextRequest *) gMotionViewerRequestRecord)
/* The file name block is the fileName field of the request block (0x11C in). */
#define offsetof(type, field) ((s32) &((type *) 0)->field)
#define CONTAINER_OF(member, type, field) ((type *) ((void *) (member) - offsetof(type, field)))

typedef struct MotionViewerRequestFileName {
    char fileName[0x102];
} MotionViewerRequestFileName;

#define gMotionViewerFileName (*(MotionViewerRequestFileName *) gMotionViewerRequestFileName)

extern unsigned char gMotionViewerRequestRecord[];
extern const char gtestMapMenuHostPathText[];
extern const char gtestActorMenuText[];
extern const char gtestMotionMenuText[];
extern const char gtestBlendStartMenuText[];
s32 strcpy();
extern unsigned char xglFontDebugPrintf[];

/* Resets the host file request block (gMotionViewerRequestRecord) for a new message: text window at (20, 20), the message copied
 * from text, the debug print function and an empty file name. */
void motionViewerRequestWindowInit(const char *text)
{
  gMotionViewerTextRequest.textX = 0x14;
  gMotionViewerTextRequest.textY = 0x14;
  gMotionViewerTextRequest.unk_00 = 8;
  gMotionViewerTextRequest.fileRequestPending = 0;
  strcpy(gMotionViewerTextRequest.message, text);
  gMotionViewerTextRequest.printFunction = xglFontDebugPrintf;
  gMotionViewerTextRequest.unk_110 = 0x027B0000;
  gMotionViewerTextRequest.unk_114 = 0x100000;
  gMotionViewerTextRequest.fileName[0] = 0;
}

extern unsigned char gMotionViewerRequestFileName[];
s32 xglRenderIoBegin();
s32 xglRenderIoEnd();
s32 xglSleep();

/* Stores fileName in the file name block, marks the request pending in the enclosing request block and waits for
 * the I/O; the result is always -1, so the callers (which continue only on 1) never open a file. */
s32 motionViewerFileRequest(const char *fileName)
{
  MotionViewerTextRequest *fileRequest;

  strcpy(gMotionViewerFileName.fileName, fileName);
  fileRequest = CONTAINER_OF(&gMotionViewerFileName, MotionViewerTextRequest, fileName);
  fileRequest->unk_220 = fileRequest->unk_21E = 0;
  fileRequest->fileRequestPending = 1;
  xglRenderIoBegin();
  xglSleep();
  xglRenderIoEnd();
  xglSleep();
  return -1;
}

struct MotionViewerCycle {
    u8 unmodeled_00[0x8];
    unsigned int frameCount; /* +0x08 */
};

struct MotionViewerPlayback {
    u8 unmodeled_00[0x4F0];
    float unk_4F0; /* +0x4F0: current frame of the actor (shown as FRAME n on the info line) */
    u8 unmodeled_4F4[0x20];
    struct MotionViewerCycle *cycle; /* +0x514 */
};

typedef struct MotionViewerSlotEntry {
    char fileName[0x20];             /* +0x00 */
    struct MotionViewerPlayback *actor; /* +0x20 */
    s32 id;                          /* +0x24 */
    s32 playMode;                    /* +0x28 */
} MotionViewerSlotEntry;

extern MotionViewerSlotEntry gMotionViewerSlots[];
extern s32 gMotionViewerSelectedSlot;
void XenoActorSetBlendFrames(struct MotionViewerPlayback *actor, float value);
void XenoActorRequestLocalBlend(struct MotionViewerPlayback *actor);
void XenoActorSetMode(struct MotionViewerPlayback *actor, s32 mode);

/* Starts the actor of the selected motion viewer slot (gMotionViewerSelectedSlot): channel value 12.0, channel enabled, its play mode applied, and the
 * play mode stored as the slot id. */
void motionViewerSlotPlay(void) {
    struct MotionViewerPlayback *actor = gMotionViewerSlots[gMotionViewerSelectedSlot].actor;

    if (actor != 0) {
        XenoActorSetBlendFrames(actor, 12.0f);
        XenoActorRequestLocalBlend(actor);
        XenoActorSetMode(actor, gMotionViewerSlots[gMotionViewerSelectedSlot].playMode);
        gMotionViewerSlots[gMotionViewerSelectedSlot].id = gMotionViewerSlots[gMotionViewerSelectedSlot].playMode;
    }
}

/* Same start as motionViewerSlotPlay, then swaps the slot's id and play mode. */
void motionViewerSlotPlaySwapId(void) {
    struct MotionViewerPlayback *actor = gMotionViewerSlots[gMotionViewerSelectedSlot].actor;

    if (actor != 0) {
        XenoActorSetBlendFrames(actor, 12.0f);
        XenoActorRequestLocalBlend(actor);
        XenoActorSetMode(actor, gMotionViewerSlots[gMotionViewerSelectedSlot].playMode);
        {
            s32 previousId = gMotionViewerSlots[gMotionViewerSelectedSlot].id;

            gMotionViewerSlots[gMotionViewerSelectedSlot].id = gMotionViewerSlots[gMotionViewerSelectedSlot].playMode;
            gMotionViewerSlots[gMotionViewerSelectedSlot].playMode = previousId;
        }
    }
}

typedef struct MotionViewerSlotView {
    struct MotionViewerPlayback *playback; /* +0x00 */
    char *messageText;                  /* +0x04 */
    s32 frameIndex;                     /* +0x08 */
    char nextFileName[0x20];            /* +0x0C */
} MotionViewerSlotView;

extern unsigned short gPad0RepeatedButtons[];
extern s32 gMotionViewerSlotFrameIndex[];

/* Advances the frame index of the selected slot's view (11 words = one 0x2C-byte MotionViewerSlotRecord) through its playback
 * cycle: pad 0 repeated bit 0x2000 (RIGHT) counts forward and wraps to 0 at frameCount, 0x8000 (LEFT) counts back and
 * wraps to frameCount - 1. */
void motionViewerSlotAdvanceFrame(void) {
    s32 playingSlot = gMotionViewerSelectedSlot;
    MotionViewerSlotView *slotView =
        CONTAINER_OF(gMotionViewerSlotFrameIndex + playingSlot * 11, MotionViewerSlotView, frameIndex);
    s32 *slotFrameIndex = gMotionViewerSlotFrameIndex + playingSlot * 11;
    struct MotionViewerCycle *cycle;

    if (slotView->playback == 0) {
        return;
    }
    cycle = slotView->playback->cycle;
    if (cycle == 0) {
        return;
    }
    if (gPad0RepeatedButtons[0] & 0x2000) {
        *slotFrameIndex = *slotFrameIndex + 1;
        if (*slotFrameIndex < cycle->frameCount) {
            return;
        }
        *slotFrameIndex = 0;
    } else if (gPad0RepeatedButtons[0] & 0x8000) {
        *slotFrameIndex = *slotFrameIndex - 1;
        if (*slotFrameIndex >= 0) {
            return;
        }
        *slotFrameIndex = cycle->frameCount - 1;
    }
}

s32 xglFontPrint();
s32 xglFontPrintDirect();
s32 sprintf();

/* Draws the info line of the selected slot (ID, play mode and the last frame) when it has an actor with a cycle. */
void motionViewerSlotDrawInfo(s32 x, s32 y) {
    char infoText[0x40];

    if (gMotionViewerSlots[gMotionViewerSelectedSlot].actor != 0 && gMotionViewerSlots[gMotionViewerSelectedSlot].actor->cycle != 0) {
        sprintf(infoText, "ID %3d -> NEXT %3d / %3d", gMotionViewerSlots[gMotionViewerSelectedSlot].id,
                      gMotionViewerSlots[gMotionViewerSelectedSlot].playMode, gMotionViewerSlots[gMotionViewerSelectedSlot].actor->cycle->frameCount - 1);
        xglFontPrint(x + 0x82, y, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
        xglFontPrintDirect(infoText);
    }
}

extern char gMotionViewerFilePath[];
extern unsigned char motionViewerEmptyName[];
extern const char *gMotionViewerHostPrefix;
extern MotionViewerSlotRecord gMotionViewerSlotRecords[];
s32 strcmp();
s32 strlen();
s32 motionViewerOpenSet();
s32 motionViewerFileRequest(const char *fileName);
void motionViewerRequestWindowInit(const char *text);
s32 memset();

/* Actor row: asks the host tool for a file name through gMotionViewerFilePath; when one comes back (never in this build), cuts the
 * path after the last '/' and passes gMotionViewerHostPrefix plus the name to motionViewerOpenSet for the selected slot. */
void motionViewerActorLoad(void) {
    u8 hostFilePath[0x100];

    memset(hostFilePath, 0, 0x100);
    motionViewerRequestWindowInit(gMotionViewerHostPrefix);
    if (motionViewerFileRequest(gMotionViewerFilePath) == 1) {
        if (strcmp(gMotionViewerRequestFileName, motionViewerEmptyName) != 0) {
            char *scanStart = gMotionViewerFilePath - 1;
            char *baseNameStart;

            sprintf(hostFilePath, "%s%s", gMotionViewerHostPrefix, gMotionViewerRequestFileName);
            strcpy(gMotionViewerFilePath, gMotionViewerRequestFileName);
            baseNameStart = scanStart + strlen(gMotionViewerFilePath);
            while (baseNameStart != gMotionViewerFilePath) {
                if (*baseNameStart == '/') {
                    baseNameStart++;
                    break;
                }
                baseNameStart--;
            }
            *baseNameStart = 0;
            motionViewerOpenSet(
                &gMotionViewerSlotRecords[gMotionViewerSelectedSlot], hostFilePath,
                (MotionViewerSlotEntry *) ((char *) &gMotionViewerSlotRecords[gMotionViewerSelectedSlot] - 0x20));
        }
    }
}

extern s32 gMotionViewerMapSlot;
s32 motionViewerOpenPxyTxy();

/* Map row: asks the host tool for a file name and, when one comes back, opens the map model and texture with
 * motionViewerOpenPxyTxy into the fixed slot gMotionViewerMapSlot. */
void motionViewerMapLoad(void) {
    u8 hostFilePath[0x100];

    memset(hostFilePath, 0, 0x100);
    motionViewerRequestWindowInit(gMotionViewerHostPrefix);
    if ((motionViewerFileRequest(gMotionViewerFilePath) == 1) && (strcmp(gMotionViewerRequestFileName, motionViewerEmptyName) != 0)) {
        sprintf(hostFilePath, "%s%s", gMotionViewerHostPrefix, gMotionViewerRequestFileName);
        motionViewerOpenPxyTxy(&gMotionViewerMapSlot, hostFilePath);
    }
}

s32 motionViewerLoadMotion();

/* Motion row: asks the host tool for a file name and, when one comes back, loads it as the .xap motion of the selected slot with
 * motionViewerLoadMotion. */
void motionViewerMotionLoad(void) {
    u8 hostFilePath[0x100];

    memset(hostFilePath, 0, 0x100);
    motionViewerRequestWindowInit(gMotionViewerHostPrefix);
    if ((motionViewerFileRequest(gMotionViewerFilePath) == 1) && (strcmp(gMotionViewerRequestFileName, motionViewerEmptyName) != 0)) {
        sprintf(hostFilePath, "%s%s", gMotionViewerHostPrefix, gMotionViewerRequestFileName);
        motionViewerLoadMotion(&gMotionViewerSlotRecords[gMotionViewerSelectedSlot], hostFilePath);
    }
}

/* Moves the selected slot (gMotionViewerSelectedSlot) by one with pad 0 repeated bits 0x2000 (RIGHT: next, wraps to 0) and 0x8000 (LEFT: previous, wraps to 7). */
void motionViewerSlotStep(void) {
    s32 nextSlot;

    if (gPad0RepeatedButtons[0] & 0x2000) {
        nextSlot = gMotionViewerSelectedSlot + 1;
        gMotionViewerSelectedSlot = nextSlot;
        if (nextSlot >= 8) {
            gMotionViewerSelectedSlot = 0;
        }
    } else if (gPad0RepeatedButtons[0] & 0x8000) {
        nextSlot = gMotionViewerSelectedSlot - 1;
        if (nextSlot < 0) {
            gMotionViewerSelectedSlot = 7;
        } else {
            gMotionViewerSelectedSlot = nextSlot;
        }
    }
}

/* Draws the info line of the selected slot: its name, or Empty, and the current frame when it has an actor. */
void motionViewerSlotDrawName(s32 x, s32 y) {
    char infoText[0x40];
    struct MotionViewerPlayback *actor = gMotionViewerSlots[gMotionViewerSelectedSlot].actor;

    if (strcmp(gMotionViewerSlots[gMotionViewerSelectedSlot].fileName, motionViewerEmptyName)) {
        sprintf(infoText, "ID %3d Name %s", gMotionViewerSelectedSlot, gMotionViewerSlots[gMotionViewerSelectedSlot].fileName);
    } else {
        sprintf(infoText, "ID %3d Empty", gMotionViewerSelectedSlot);
    }
    xglFontPrint(x + 0x82, y, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
    xglFontPrintDirect(infoText);
    if (actor != 0) {
        xglFontPrint(330, 380, 0xFFFFFF, "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
        sprintf(infoText, "FRAME %4d\n", (s32) actor->unk_4F0);
        xglFontPrintDirect(infoText);
    }
}

struct MotionViewerPlaybackView {
    u8 unmodeled_00[0x20];
    float posX; /* +0x20 */
    float posY; /* +0x24 */
    float posZ; /* +0x28 */
    u8 unmodeled_2C[0x28];
    float offsetX; /* +0x54 */
    u8 unmodeled_58[0x498];
    float unk_4F0; /* +0x4F0: current frame of the actor (shown as FRAME n on the info line) */
    u8 unmodeled_4F4[0x20];
    struct MotionViewerCycle *cycle; /* +0x514 */
};

typedef struct MotionViewerSlotAlt {
    struct MotionViewerPlaybackView *playback; /* +0x00 */
    char *messageText;                         /* +0x04 */
    s32 frameIndex;                            /* +0x08 */
    char nextFileName[0x20];                   /* +0x0C */
} MotionViewerSlotAlt;

extern PadRecord PadData;
void xglCurSetRotateY(float angle);
void xglCurApplyVector(Vector4 *destination, const Vector4 *source);

/* Moves the selected slot's actor from the pad: the right stick changes offsetX, the left stick changes posX and
 * posZ, and held bits 4 and 1 move posY up and down; every step is scaled by speed. */
void motionViewerActorPadMove(void) {
    Vector4 rightStick;
    Vector4 leftStick;
    float speed = 5.0f;
    struct MotionViewerPlaybackView *actor = ((MotionViewerSlotAlt *) &gMotionViewerSlotRecords)[gMotionViewerSelectedSlot].playback;

    if (actor != 0) {
        rightStick.x = PadData.rightX;
        rightStick.y = 0.0f;
        rightStick.z = PadData.rightY;
        rightStick.w = 1.0f;
        leftStick.x = PadData.leftX;
        leftStick.y = 0.0f;
        leftStick.z = PadData.leftY;
        leftStick.w = 1.0f;
        xglCurSetRotateY(xglStudioGetCamera2(0)->travel.rotation.y);
        xglCurApplyVector(&leftStick, &leftStick);
        actor->offsetX += rightStick.x * 0.0003f * speed;
        actor->posX += leftStick.x * 0.0002f * speed;
        actor->posZ += leftStick.z * 0.0002f * speed;
        if (PadData.held & 4) {
            actor->posY += 0.002f * speed;
        }
        if (PadData.held & 1) {
            actor->posY -= 0.002f * speed;
        }
    }
}

typedef struct MotionViewerMenuItem {
    const char *label;          /* +0x00 */
    void (*onTriangle)(void);   /* +0x04 */
    void (*onCircle)(void);     /* +0x08 */
    void (*onCross)(void);      /* +0x0C */
    void (*onSquare)(void);     /* +0x10 */
    void (*update)(void);       /* +0x14 */
    void (*draw)(s32 x, s32 y); /* +0x18 */
} MotionViewerMenuItem;

extern MotionViewerMenuItem gMotionViewerMenuItems[];
extern s32 gMotionViewerMenuOpen;
extern s32 gMotionViewerMenuRow;
void *InstanceOfRgHeapById(s32 id);
void InitRgHeap(void *heap, unsigned int address, unsigned int size);
void XenoActorReleaseAll(void);
void XenoActorPoolInitDefault(void);
void XenoActorSetHoldFlag(void);
void XenoActorClearHoldFlag(void);
void xglStudioReset();
void setCurrentStudio();
void xglStudioMainCameraInit();
void xglCameraSetPadPort();
void sdvStoreValue();
void studioCameraAt();
void pxySetFieldMode();
void motionViewerDrawMessage();
void XenoActorDoit();
void XenoActorDisp();
void xglRenderClearFrame();

/* Motion viewer menu loop (the MOTION VIEWER row of the debug launcher): sets up the heaps, actor pool and studio camera,
 * then runs until the held-and-pressed combination 0x8000100. gMotionViewerMenuOpen is 1 while the four-row menu is drawn and handled, 0 otherwise; gMotionViewerMenuRow is the selected row. */
void motionViewerMenuRun(void) {
    struct XglCamera *camera;
    unsigned int i;
    s32 holdState = 0;

    InitRgHeap(InstanceOfRgHeapById(0), 0xE00000, 0x2EE000);
    InitRgHeap(InstanceOfRgHeapById(1), 0x10EE000, 0x7D0000);
    InitRgHeap(InstanceOfRgHeapById(2), 0x18BE000, 0x2EE000);
    XenoActorPoolInitDefault();
    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    camera = xglStudioGetCamera2(0);
    camera->cameraState = 2;
    xglCameraSetPadPort(camera, 0);
    memset(gMotionViewerSlots, 0, 0x160);
    sdvStoreValue(1);
    while ((PadData.heldAndPressed & 0x8000100) != 0x8000100) {
        studioCameraAt(&camera, 0);
        pxySetFieldMode(1);
        if (gMotionViewerMenuOpen == 1) {
            if (PadData.repeated & 0x1000) {
                if (--gMotionViewerMenuRow < 0) {
                    gMotionViewerMenuRow = 3;
                }
            } else if (PadData.repeated & 0x4000) {
                if (++gMotionViewerMenuRow >= 4) {
                    gMotionViewerMenuRow = 0;
                }
            } else if (PadData.pressed & 0x10) {
                if (gMotionViewerMenuItems[gMotionViewerMenuRow].onTriangle) {
                    gMotionViewerMenuItems[gMotionViewerMenuRow].onTriangle();
                }
            } else if (PadData.pressed & 0x40) {
                if (gMotionViewerMenuItems[gMotionViewerMenuRow].onCross) {
                    gMotionViewerMenuItems[gMotionViewerMenuRow].onCross();
                }
            } else if (PadData.pressed & 0x20) {
                if (gMotionViewerMenuItems[gMotionViewerMenuRow].onCircle) {
                    gMotionViewerMenuItems[gMotionViewerMenuRow].onCircle();
                }
            } else if (PadData.pressed & 0x80) {
                if (gMotionViewerMenuItems[gMotionViewerMenuRow].onSquare) {
                    gMotionViewerMenuItems[gMotionViewerMenuRow].onSquare();
                }
            }
            for (i = 0; i < 4; i++) {
                if (i == gMotionViewerMenuRow) {
                    xglFontPrint(10, i * 20 + 10, 0xFFFFFF,
                                 "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col60c000;");
                } else {
                    xglFontPrint(10, i * 20 + 10, 0xFFFFFF,
                                 "$bg3;$prop1;$han1;$xx0,36;$xx1,8;$xx2,0;$col707070;");
                }
                xglFontPrintDirect(gMotionViewerMenuItems[i].label);
                if (gMotionViewerMenuItems[i].draw) {
                    gMotionViewerMenuItems[i].draw(10, i * 20 + 10);
                }
            }
            if (gMotionViewerMenuItems[gMotionViewerMenuRow].update) {
                gMotionViewerMenuItems[gMotionViewerMenuRow].update();
            }
            camera->cameraState = 1;
            motionViewerActorPadMove();
        } else if (gMotionViewerMenuOpen == 0) {
            camera->cameraState = 2;
        }
        if (PadData.pressed & 0x800) {
            holdState = holdState != 1;
        }
        if (PadData.repeated & 0x100) {
            holdState = 2;
        }
        if (PadData.pressed & 0x10) {
            if (gMotionViewerMenuOpen == 1) {
                gMotionViewerMenuOpen = 0;
            } else if (gMotionViewerMenuOpen == 0) {
                gMotionViewerMenuOpen = 1;
            }
        }
        if (holdState == 1) {
            XenoActorSetHoldFlag();
        } else {
            XenoActorClearHoldFlag();
        }
        if (holdState == 2) {
            holdState = 1;
        }
        motionViewerDrawMessage();
        XenoActorDoit();
        XenoActorDisp();
        ((void (*)()) xglSleep)();
    }
    sdvStoreValue(0);
    XenoActorReleaseAll();
    xglRenderClearFrame();
}

/* Data of this file in address order (the labels of the menu and the host prefix are Gtest rodata). */
MotionViewerMenuItem gMotionViewerMenuItems[4] = {
    { gtestMapMenuHostPathText, 0, motionViewerMapLoad, 0, 0, 0, 0 },
    { gtestActorMenuText, 0, motionViewerActorLoad, 0, 0, motionViewerSlotStep, motionViewerSlotDrawName },
    { gtestMotionMenuText, 0, motionViewerMotionLoad, 0, 0, 0, 0 },
    { gtestBlendStartMenuText, 0, motionViewerSlotPlay, 0, motionViewerSlotPlaySwapId, motionViewerSlotAdvanceFrame, motionViewerSlotDrawInfo },
};
char gMotionViewerFilePath[256] = { 0 };
s32 gMotionViewerSelectedSlot = 0;
s32 gMotionViewerMapSlot = 0;
s32 gMotionViewerMenuOpen = 0;
s32 gMotionViewerMenuRow = 0;
const char *gMotionViewerHostPrefix = gtestMapMenuHostPathText + 8;
MotionViewerSlotEntry gMotionViewerSlots[8];
unsigned char gMotionViewerRequestRecord[0x11C];
unsigned char gMotionViewerRequestFileName[0x114];
