#include "common.h"
#include "shared.h"
#include "main/soundCommand.h"
#include "main/gameLoop.h"
#include "main/stageState.h"
#include "main/xgl_2.h"
#include "main/control_entry.h"
#include "main/pxyProfile.h"
#include "main/runtime.h"
#include "main/xgl_font.h"

#include "quadword.h"
#include "vu0_macro.h"
#include "main/messageRuntime.h"
#include "main/sound_driver.h"
#include "main/xgl_pad.h"
#include "main/optionsSceneReturn.h"

/* slotSetupMode0 arguments used under LOOP_FLAG_SLOT_SETUP. */
#define GAME_LOOP_SLOT_INDEX 0xA0
#define GAME_LOOP_SLOT_SETUP_VALUE 0x22
/* GameLoopBlock.displayFlags bit: apply the GIF state timings. */
#define GAME_LOOP_DISPLAY_FLAG_TIMINGS 1

extern const char *gProfileAiLabel;
extern const char *gProfileCameraLabel;
extern const char *gProfileActorDoitLabel;
extern const char *gProfileActorDispLabel;
extern const char *gProfileEffectLabel;
extern const char *gProfileTalkLabel;
extern const char *gProfileObjLabel;
extern signed char gVsyncsPerFrame;

/* Callees of the game loop (prototypes as their owning TUs declare them, or as far as known). */
int soundWaitAndInitSlots(void);
void synopsisShow(void);
void gameRoutineStackReset(void);
s32 gameRoutineReplace(int nativeStateRoutine, int repeatRequest);
void soundCueUpdate(void);
int gameRoutineStackRun(void);
void gameLoopStartMenuUpdate(void);
void gameLoopSceneUpdate(void);
void gameLoopSceneDisplay(void);
int gameRuntimeFullReset(void);
int slotSetupMode0(int slotIndex, int setupValue, int valueCount);
void pxySetTranslucentFirstAll(void);
void XenoActorSetShadowPlanes(float a, float b);
void pxySetFieldMode(int mode);
void pxySetSyncMode(int mode);
void pxySetColorScale(Vector4 *color);
void pxyEnableFlag8(void);
void messageSystemStep(void);
void cameraActorFalloffUpdate(void);
float pxyProfileEndMs(const char *name);
void XenoActorDisp(void);
XglCamera *xglStudioGetActiveCamera(void);
void VibrationEngine(void);
Vector4 *MMathCalcDirVector(Vector4 *outVector, const Vector4 *fromPoint, const Vector4 *toPoint);
Matrix4 *MMathRotateMatrixY(Matrix4 *outMatrix, Matrix4 *matrix, float angle);
Matrix4 *MMathInvertAffineMatrix(Matrix4 *outMatrix, float *inputMatrix);
void gifStateSetTimings(int first, int second, int third);
void gifStateResetTimings(void);
void RgDispModelLatchPrevious(void);
void sbRunThreads(void);
void elevatorStepAll(void);
void slotRunCallbacks(void);
void mapUnitUpdateAll(void);
void XenoActorDoit(void);
void cameraUpdateFrame(void);
void interactTargetFrameDriver(void);
void mapUnitEffectsPass(void);
void sefFrameUpdate(void);
float pxyProfileGetMsUnchecked(const char *name);

/* Game loop: clears the loop flags and shows the synopsis, returning at once when LOOP_FLAG_ABORT is set. Otherwise
 * it resets the scheduler and runs gameRoutineStackRun once per frame: with LOOP_FLAG_FRAME_ENABLED the sound and
 * cue updates, and with LOOP_FLAG_SCENE_ENABLED the profile reset, the start menu, the scene update and the scene
 * display. After the loop it waits for the sound and initialises the slots. */
void Game(void) {
    GameLoopBlock *loopBlock;

    xglSleep();
    loopBlock = GAME_LOOP_BLOCK;
    loopBlock->loopFlags = 0;
    gVsyncsPerFrame = 2;
    synopsisShow();
    if (loopBlock->loopFlags & LOOP_FLAG_ABORT) {
        return;
    }
    gameRoutineStackReset();
    gameRoutineReplace((int) gameRuntimeFullReset, 0);
    while (xglSleep(), gameRoutineStackRun()) {
        /* Reassigned each frame; the second set also keeps the pointer's base unknown to the scheduler. */
        loopBlock = GAME_LOOP_BLOCK;
        if (loopBlock->loopFlags & LOOP_FLAG_FRAME_ENABLED) {
            musicQueueUpdate();
            soundCueUpdate();
            if (loopBlock->loopFlags & LOOP_FLAG_SCENE_ENABLED) {
                pxyProfileClearEntries();
                gameLoopStartMenuUpdate();
                gameLoopSceneUpdate();
                gameLoopSceneDisplay();
            }
        }
    }
    soundWaitAndInitSlots();
}

/* Each call keeps its VU0 result in its own 16-byte stack slot, which gives the original's frame layout. */
static inline float GameLoopSin(float angle) {
    Vector4 sinSlot;

    Vu0Sin(sinSlot.x, angle);
    return sinSlot.x;
}

/* Cosine through Vu0Cos, with the same stack slot as GameLoopSin. */
static inline float GameLoopCos(float angle) {
    Vector4 cosSlot;

    Vu0Cos(cosSlot.x, angle);
    return cosSlot.x;
}

/* Per-frame scene update: vibration, the camera-aim view setup and the draw state, then the script threads, the
 * map flags and the timed object, actor, camera and effect updates, which fill the profile fields of GameLoopBlock. */
void gameLoopSceneUpdate(void) {
    GameLoopBlock *loopBlock;
    GameLoopBlock *timings;
    XglCamera *camera;
    Vector4Elements aimPoint;
    int loopFlags;

    VibrationEngine();
    loopBlock = GAME_LOOP_BLOCK;
    loopFlags = loopBlock->loopFlags;
    /* The local and the member are mixed on purpose: using only one of the two in this test does not match. */
    if ((loopFlags & LOOP_FLAG_START_MENU_OPEN) && !(loopBlock->loopFlags & LOOP_FLAG_STEP_FRAME)) {
        return;
    }

    /* Aim point: the camera position plus the unit view vector built from its pitch (x) and yaw (y). */
    camera = xglStudioGetActiveCamera();
    loopBlock->camera = camera;
    aimPoint.component[0] = -GameLoopSin(camera->travel.rotation.y) * GameLoopCos(camera->travel.rotation.x);
    aimPoint.component[1] = GameLoopSin(camera->travel.rotation.x);
    aimPoint.component[2] = -GameLoopCos(camera->travel.rotation.y) * GameLoopCos(camera->travel.rotation.x);
    /* component[3] is never written, as in the original. */
    Vu0SefAddVectorXYZ(&aimPoint, &aimPoint, &camera->travel.position);
    MMathCalcDirVector(&loopBlock->viewDirection, &camera->travel.position, &aimPoint.vector);
    QuadwordCopyMatrixT0(loopBlock->viewMatrix, loopBlock->camera->volume[0].viewMatrix);
    MMathRotateMatrixY(&loopBlock->rotationMatrix, 0, loopBlock->camera->travel.rotation.y);
    MMathInvertAffineMatrix(&loopBlock->inverseViewMatrix, (float *) loopBlock->viewMatrix);
    pxySetFieldMode(1);
    if (loopBlock->displayFlags & GAME_LOOP_DISPLAY_FLAG_TIMINGS) {
        gifStateSetTimings(1, 0x80, 1);
    } else {
        gifStateResetTimings();
    }
    RgDispModelLatchPrevious();
    /* A second pointer taken after the draw setup: reassigning loopBlock instead changes the register allocation. */
    timings = GAME_LOOP_BLOCK;
    if (timings->loopFlags & LOOP_FLAG_RUN_SCRIPTS) {
        sbRunThreads();
    }
    elevatorStepAll();
    pxyProfileBegin(gProfileAiLabel);
    slotRunCallbacks();
    timings->aiMs = pxyProfileEndMs(gProfileAiLabel);
    pxyProfileBegin(gProfileObjLabel);
    mapUnitUpdateAll();
    timings->objMs = pxyProfileEndMs(gProfileObjLabel);
    pxyProfileBegin(gProfileActorDoitLabel);
    XenoActorDoit();
    timings->actorMs = pxyProfileEndMs(gProfileActorDoitLabel);
    pxyProfileBegin(gProfileCameraLabel);
    cameraUpdateFrame();
    timings->cameraMs = pxyProfileEndMs(gProfileCameraLabel);
    interactTargetFrameDriver();
    mapUnitEffectsPass();
    pxyProfileBegin(gProfileEffectLabel);
    sefFrameUpdate();
    timings->effectMs = pxyProfileEndMs(gProfileEffectLabel);
    timings->pxyFlushMs = pxyProfileGetMsUnchecked("pxyFlush");
}

/* Scene display: slot setup, texture drops, shadow planes, header scan, sync and colour scale state, then the movie
 * step, camera falloff and actor display, each timed into a GameLoopBlock field. */
void gameLoopSceneDisplay(void) {
    GameLoopBlock *loopBlock = GAME_LOOP_BLOCK;

    int loopFlags = loopBlock->loopFlags;

    if (loopFlags & LOOP_FLAG_SLOT_SETUP) {
        /* slotSetupMode0 takes the address of the script parameter slots as an int. */
        slotSetupMode0(GAME_LOOP_SLOT_INDEX, GAME_LOOP_SLOT_SETUP_VALUE, (int) loopBlock->scriptParamSlots);
        loopFlags = loopBlock->loopFlags;
    }
    if (loopFlags & LOOP_FLAG_DROP_TEX_MAPS) {
        pxySetTranslucentFirstAll();
    }
    XenoActorSetShadowPlanes(loopBlock->shadowPlaneTop, loopBlock->shadowPlaneBottom);
    pxySetFieldMode(1);
    pxySetSyncMode(2);
    pxySetColorScale(&stateBlockGet()->vector850);
    pxyEnableFlag8();
    pxyProfileBegin(gProfileTalkLabel);
    messageSystemStep();
    cameraActorFalloffUpdate();
    loopBlock->talkMs = pxyProfileEndMs(gProfileTalkLabel);
    pxyProfileBegin(gProfileActorDispLabel);
    XenoActorDisp();
    loopBlock->actorDispMs = pxyProfileEndMs(gProfileActorDispLabel);
}

/* Profile overlay: when LOOP_SUBFLAG_SHOW_PROFILE is set, prints the phase timings of GameLoopBlock, one line each. */
void gameLoopDrawProfile(void) {
    GameLoopBlock *loopBlock = GAME_LOOP_BLOCK;
    char text[32];

    if (loopBlock->subFlags & LOOP_SUBFLAG_SHOW_PROFILE) {
        sprintf(text, "\022\010\020actor  %4.1f", loopBlock->actorMs);
        xglFontDebugPrintf(8, 0x1E, text);
        sprintf(text, "\022\010\020disp   %4.1f", loopBlock->actorDispMs + loopBlock->pxyFlushMs);
        xglFontDebugPrintf(8, 0x28, text);
        sprintf(text, "\022\010\020camera %4.1f", loopBlock->cameraMs);
        xglFontDebugPrintf(8, 0x32, text);
        sprintf(text, "\022\010\020AI     %4.1f", loopBlock->aiMs);
        xglFontDebugPrintf(8, 0x3C, text);
        sprintf(text, "\022\010\020effect %4.1f", loopBlock->effectMs);
        xglFontDebugPrintf(8, 0x46, text);
        sprintf(text, "\022\010\020talk   %4.1f", loopBlock->talkMs);
        xglFontDebugPrintf(8, 0x50, text);
        sprintf(text, "\022\010\020obj    %4.1f", loopBlock->objMs);
        xglFontDebugPrintf(8, 0x5A, text);
    }
}

/* Profile labels in the string table of the field code (gFootstepNameFormatTable, which also holds the footstep bank format; at +0x10 "Camera", +0x18 "ActorDoit", +0x28 "ActorDisp", +0x38 "Effect",
 * +0x40 "Talk") and the "AI" label before them, then the "Obj" label of this TU. */
extern const char gFootstepNameFormatTable[];
extern char gProfileLabelAi[];

const char *gProfileAiLabel = gProfileLabelAi;
const char *gProfileCameraLabel = gFootstepNameFormatTable + 0x10;
const char *gProfileActorDoitLabel = gFootstepNameFormatTable + 0x18;
const char *gProfileActorDispLabel = gFootstepNameFormatTable + 0x28;
const char *gProfileEffectLabel = gFootstepNameFormatTable + 0x38;
const char *gProfileTalkLabel = gFootstepNameFormatTable + 0x40;
/* A profile name slot left empty; nothing reads it. */
const char *gProfileSpareLabel = 0;
char gProfileObjText[] = "Obj";
const char *gProfileObjLabel = gProfileObjText;


typedef int s32;

typedef short s16;

#define gGameLoopRuntime (*GAME_LOOP_BLOCK)

extern PadRecord PadData[];
s32 padStartAndSoftResetHeld(void);
void placeChangeRequest(s16 slotId, s16 slotIndex);
void gameAbortRequest(void);
void xglFontSelectFinalCallback(s32 flag);
void slotSetAllPaused(s32 mode);
void musicQueuePause(void);
void soundDriverSetOutputMode(s32 mode);
void soundSlotSetLevelIfStill(s32 slot, s32 level);
void gameClearRuntimeFlag(void);
void musicQueueResume(s32 mode);
void slotReleaseFixedSlots(void);
void slotReleaseSlot1(void);
void seVoiceStartDefault(unsigned int handle);


typedef struct PadHalves {
    u8 pad[0x28];
    u16 held;
    u16 pressed;
} PadHalves;

/* Per-frame start menu handler. START opens the menu once the frame countdown ends; a second START after 16 steps closes it. While the menu is open, the soft reset combo closes it and releases the fixed slots, and button 0x10 with a valid slotId requests a change to that value slot. */
void gameLoopStartMenuUpdate(void) {
    u16 held;
    u16 pressed;

    held = ((PadHalves *) PadData)[0].held;
    gGameLoopRuntime.loopFlags &= ~LOOP_FLAG_STEP_FRAME;
    pressed = ((PadHalves *) PadData)[0].pressed;
    if (gGameLoopRuntime.frameCountdown > 0) {
        gGameLoopRuntime.frameCountdown--;
        return;
    }
    if (!(gGameLoopRuntime.loopFlags & 0x80000000) && !(held & 0x100) && (pressed & PAD_START)) {
        if (!(gGameLoopRuntime.loopFlags & LOOP_FLAG_START_MENU_OPEN)) {
            gGameLoopRuntime.loopFlags |= LOOP_FLAG_START_MENU_OPEN;
            gGameLoopRuntime.stepCount = 0;
            xglFontSelectFinalCallback(gGameLoopRuntime.nextPlaceNumber > 0);
            slotSetAllPaused(1);
            xglClockSampleDayTime();
            musicQueuePause();
            soundDriverSetOutputMode(1);
            soundSlotSetLevelIfStill(1, 1);
            seVoiceStartDefault(0x1A);
            return;
        }
        if (gGameLoopRuntime.stepCount < 16) {
            return;
        }
        gGameLoopRuntime.loopFlags &= ~LOOP_FLAG_START_MENU_OPEN;
        gameClearRuntimeFlag();
        slotSetAllPaused(0);
        xglClockShiftStartTime();
        musicQueueResume(16);
        soundDriverSetOutputMode(0);
        soundSlotSetLevelIfStill(1, 0);
        seVoiceStartDefault(0x1A);
        return;
    }
    if (!(gGameLoopRuntime.loopFlags & LOOP_FLAG_START_MENU_OPEN)) {
        return;
    }
    gGameLoopRuntime.stepCount++;
    if (padStartAndSoftResetHeld() != 0) {
        gGameLoopRuntime.loopFlags &= ~LOOP_FLAG_START_MENU_OPEN;
        gameClearRuntimeFlag();
        slotSetAllPaused(0);
        slotReleaseFixedSlots();
        xglClockShiftStartTime();
        musicQueueFadeStop(0);
        soundDriverSetOutputMode(0);
        gameAbortRequest();
        return;
    }
    if (!(pressed & 0x10)) {
        return;
    }
    if (gGameLoopRuntime.nextPlaceNumber <= 0) {
        return;
    }
    gGameLoopRuntime.loopFlags &= ~(LOOP_FLAG_START_MENU_OPEN | LOOP_FLAG_RUN_SCRIPTS);
    gameClearRuntimeFlag();
    slotSetAllPaused(0);
    slotReleaseSlot1();
    xglClockShiftStartTime();
    musicQueueResume(32);
    soundDriverSetOutputMode(0);
    seVoiceStartDefault(2);
    placeChangeRequest(gGameLoopRuntime.nextPlaceNumber, gGameLoopRuntime.nextEntryMarker);
}

void poolBlockWalkReport(void);
void debugMenuLoop(void);
void battleAlwaysEnabled(void);
void cycleStepIdle(void);

/* Debug pad combos: 0x100 with pressed 1 walks the pool block report; 4 with 0x400 toggles subFlags bit 1; 1 with 0x200 opens the debug menu and with 0x400 calls battleAlwaysEnabled. While subFlags bit 1 is set, cycleStepIdle runs every frame. */
void gameLoopDebugPadUpdate(void) {
    s32 held;
    s32 pressed;

    pressed = PadData[0].pressed;
    held = PadData[0].held;
    if (held & 0x100) {
        if (pressed & 1) {
            poolBlockWalkReport();
        }
    }
    if (held & 4) {
        if (pressed & 0x400) {
            gGameLoopRuntime.subFlags ^= 2;
        }
    }
    if (held & 1) {
        if (pressed & 0x200) {
            debugMenuLoop();
        }
        if (pressed & 0x400) {
            battleAlwaysEnabled();
        }
    }
    if (gGameLoopRuntime.subFlags & 2) {
        cycleStepIdle();
    }
}

void soundWorkSource(s32, s32, s32);
s32 soundWorkBufferSize(s32);
s32 poolBlockAlloc(s32);
s32 poolBlockFindByTag(s32, s32, s32, s32);
void poolBlockTagWordSet(s32, s32, s32);
s32 soundWorkSourcesInit(void);

/* Sets up the four sound work sources: clears them, finds or allocates the 0x100000 byte pool block tagged 0xCF800000, and splits it between source 0 (size of buffer 7) and source 1 (size of buffer 8). Returns 0 when the allocation fails. */
s32 soundWorkSourcesInit(void) {
    s32 workSourceIndex;
    s32 workBufferAddress;
    s32 firstSourceSize;

    workSourceIndex = 0;
    do {
        soundWorkSource(workSourceIndex, 0, 0);
        workSourceIndex += 1;
    } while (workSourceIndex < 4);
    workBufferAddress = poolBlockFindByTag(0, 1, 0xCF800000, -1);
    if (workBufferAddress == 0) {
        workBufferAddress = poolBlockAlloc(0x100000);
        if (workBufferAddress == 0) {
            return 0;
        }
        poolBlockTagWordSet(workBufferAddress, 1, 0xCF800000);
    }
    firstSourceSize = soundWorkBufferSize(7);
    soundWorkSource(0, workBufferAddress, firstSourceSize);
    workBufferAddress += firstSourceSize;
    soundWorkSource(1, workBufferAddress, soundWorkBufferSize(8));
    return 1;
}

typedef signed char s8;

s32 soundSlotStatus(s32);
void xglSleep(void);

/* Resets the sound slots, waits until slots 0 and 1 report status 0, then clears work sources 0 to 3. Always returns 1. */
s32 soundWaitAndInitSlots(void) {
    s32 soundSlotIndex;
    s32 workSourceCount;
    s32 statusOrSource; /* kept shared: slot status in the first loop, work source in the second */

    soundSlotIndex = 0;
    soundSlotsReset();
    do {
        while ((statusOrSource = soundSlotStatus(soundSlotIndex)) != 0) {
            xglSleep();
        }
        soundSlotIndex += 1;
    } while (soundSlotIndex < 2);
    workSourceCount = 0;
    statusOrSource = 0;
    do {
        workSourceCount += 1;
        soundWorkSource(statusOrSource, 0, 0);
        statusOrSource = workSourceCount;
    } while (workSourceCount < 4);
    return 1;
}

s32 gameIdFileLoad();

/* The entry jumpPointNearest returns: the id at +0x12 is what gameIdFileLoad takes. */
typedef struct SefSlotEffectRecord {
    unsigned char unmodeled_00[0x12];
    s16 id;                             /* +0x12 */
} SefSlotEffectRecord;

struct SefSlotEffectRecord *jumpPointNearest();
typedef struct SlotActorCounters {
    unsigned char unmodeled_00[0x6C4];
    s32 groundAttribute; /* +0x6C4: attribute of the ground under the actor; 0x100 plus an exit number marks a place exit */
} SlotActorCounters;

/* The slot object RgDispModelFindByKey(kind) finds (stride 0x230, owner rg_dispmodel.c). */
typedef struct SlotObject {
    s32 flags;                 /* +0x00: bit 9 (0x200) makes playerEnemyContact return 0 */
    unsigned char unmodeled_04[0x24 - 0x04];
    SlotActorCounters *actor;  /* +0x24 */
    unsigned char unmodeled_28[0x40 - 0x28];
    f32 position[4];           /* +0x40 */
    unsigned char unmodeled_50[0x200 - 0x50];
    s32 handle;                /* +0x200 */
} SlotObject;

SlotObject *RgDispModelFindByKey();

/* Preloads the place behind the nearest exit: when loop flag 0x400000 is clear, finds the player slot object, takes the jump point nearest its position and loads that point's id with gameIdFileLoad (mode 1). */
void jumpPointPreload(void) {
    SlotObject *slotObject;
    SefSlotEffectRecord *effectRecord;

    if (!(gGameLoopRuntime.loopFlags & 0x400000)) {
        slotObject = RgDispModelFindByKey(0);
        if (slotObject != 0) {
            effectRecord = jumpPointNearest(slotObject->position);
            if (effectRecord != 0) {
                gameIdFileLoad(effectRecord->id, 1);
            }
        }
    }
}

typedef struct EntryMarkerRecord {
    unsigned char unmodeled_00[0x12];
    s16 nextPlaceNumber;    /* +0x12 */
    s16 nextEntryMarker; /* +0x14 */
} EntryMarkerRecord;

EntryMarkerRecord *jumpPointFind(s32 valueIndex);

/* Leaves the place by an exit. Standing on a ground attribute whose high bits are not 0x100 clears subFlags bit 0x10. Otherwise the jump point record of the exit (attribute low byte + 1) is looked up: none found sets subFlags bit 0x10, one found clears it and requests the place change to it. */
void playerExitTriangleCheck(void) {
    SlotObject *playerSlot;
    EntryMarkerRecord *nextMarkerRecord;
    s32 currentSubFlags;

    playerSlot = RgDispModelFindByKey(0);
    if (playerSlot == 0) {
        return;
    }
    if ((playerSlot->actor->groundAttribute & ~0xFF) != 0x100) {
        gGameLoopRuntime.subFlags &= ~0x10;
        return;
    }
    nextMarkerRecord = jumpPointFind((playerSlot->actor->groundAttribute & 0xFF) + 1);
    if (nextMarkerRecord == 0) {
        currentSubFlags = gGameLoopRuntime.subFlags;
        if ((currentSubFlags & 0x10) == 0) {
            gGameLoopRuntime.subFlags = currentSubFlags | 0x10;
        }
    } else {
        gGameLoopRuntime.subFlags &= ~0x10;
        placeChangeRequest(nextMarkerRecord->nextPlaceNumber, nextMarkerRecord->nextEntryMarker);
        return;
    }
}

typedef struct DispModelState {
    unsigned char unmodeled_00[0x10];
    s32 state; /* +0x10 */
} DispModelState;

DispModelState *RgDispModelFindByActor(s32 handle);

/* Enemy contact test: returns 1 when the player slot object exists without flag 0x200 (blinking) and the display model found from its contact field has state 4, otherwise 0. */
s32 playerEnemyContact(void) {
    SlotObject *slot;
    DispModelState *modelState;

    slot = RgDispModelFindByKey(0);
    if (slot == 0) {
        return 0;
    }
    if (slot->flags & 0x200) {
        return 0;
    }
    modelState = RgDispModelFindByActor(slot->handle);
    if (modelState == 0) {
        return 0;
    }
    return modelState->state == 4;
}

/* Returns 1 when START was pressed this frame while the soft reset combination (PAD_SOFT_RESET_HELD) is held, otherwise 0. */
s32 padStartAndSoftResetHeld(void) {
    unsigned short pressed;
    unsigned short held;

    pressed = PadData[0].pressed;
    held = PadData[0].held;
    if (pressed & PAD_START) {
        if ((held & PAD_SOFT_RESET_HELD) == PAD_SOFT_RESET_HELD) {
            return 1;
        }
    }
    return 0;
}

s32 sefSpawnEffectFromRequest(void *setup);
void sefEffectHandleRelease(s32);
s32 fieldAiWarningOn(void);
void sefRequestInitPlaced(void *setup);

/* Keeps the warning effect in step with fieldAiWarningOn(): spawns it when the bit is set and no handle is held, releases the handle when the bit is clear. */
void warningEffectUpdate(void) {
    s32 effectSetup[32];

    if (fieldAiWarningOn() != 0) {
        gGameLoopRuntime.loopFlags |= LOOP_FLAG_WARNING_EFFECT;
    } else {
        gGameLoopRuntime.loopFlags &= ~LOOP_FLAG_WARNING_EFFECT;
    }
    if (gGameLoopRuntime.loopFlags & LOOP_FLAG_WARNING_EFFECT) {
        if (gGameLoopRuntime.effectHandle == 0) {
            sefRequestInitPlaced(effectSetup);
            effectSetup[11] = 0x10064024;
            gGameLoopRuntime.effectHandle = sefSpawnEffectFromRequest(effectSetup);
        }
    } else if (gGameLoopRuntime.effectHandle != 0) {
        sefEffectHandleRelease(gGameLoopRuntime.effectHandle);
        gGameLoopRuntime.effectHandle = 0;
    }
}

/* Releases the warning effect handle, if one is held, and clears LOOP_FLAG_WARNING_EFFECT. */
void warningEffectRelease(void) {
    s32 effectHandle;

    effectHandle = gGameLoopRuntime.effectHandle;
    gGameLoopRuntime.loopFlags &= ~LOOP_FLAG_WARNING_EFFECT;
    if (effectHandle != 0) {
        sefEffectHandleRelease(effectHandle);
        gGameLoopRuntime.effectHandle = 0;
    }
}

s32 gameSceneEndEnvironment();
s32 gameSceneEndShutdown();
s32 xglRenderClearFrame();
extern s16 gPreviousPlaceNumbers[];

/* Requests a place change unless one is pending: the current slot moves to the previous fields, the new id and index are stored and LOOP_FLAG_SLOT_CHANGE_PENDING is set. The change runs through gameRoutineReplace with gameSceneEndShutdown when boot mode 2 returns to the previous slot 0, otherwise with gameSceneEndEnvironment. */
void placeChangeRequest(s16 slotId, s16 slotIndex) {
    GameLoopBlock *loopRuntime;
    s32 loopFlags;
    s32 newFlags;

    loopRuntime = &gGameLoopRuntime;
    loopFlags = loopRuntime->loopFlags;
    if (loopFlags & LOOP_FLAG_SLOT_CHANGE_PENDING) {
        return;
    }
    newFlags = (loopFlags | LOOP_FLAG_SLOT_CHANGE_PENDING) & 0xDFFFFFFF;
    loopRuntime->previousPlaceNumber = loopRuntime->placeNumber;
    loopRuntime->previousEntryMarker = loopRuntime->entryMarker;
    loopRuntime->placeNumber = slotId;
    loopRuntime->entryMarker = slotIndex;
    loopRuntime->loopFlags = newFlags;
    if (newFlags & 0x10000000) {
        loopRuntime->loopFlags = newFlags & 0xEFFFFFFF;
        xglRenderClearFrame();
    }
    if (gGameBootMode == 2 && loopRuntime->previousPlaceNumber == gPreviousPlaceNumbers[0]) {
        gameRoutineReplace(gameSceneEndShutdown, 0);
        return;
    }
    gameRoutineReplace(gameSceneEndEnvironment, 1);
}

/* Position variant of the place change request (placeChangeRequest): stores the position vector as the slot position, sets the pending flags and starts the change with gameSceneEndEnvironment. */
void placeChangeToPosition(s16 slotId, DoublewordVector4 *position) {
    GameLoopBlock *loopRuntime;
    s32 currentFlags;
    unsigned short previousSlotId;
    unsigned short previousSlotIndex;

    loopRuntime = &gGameLoopRuntime;
    currentFlags = loopRuntime->loopFlags;
    if (currentFlags & LOOP_FLAG_SLOT_CHANGE_PENDING) {
        return;
    }
    previousSlotId = loopRuntime->placeNumber;
    previousSlotIndex = loopRuntime->entryMarker;
    loopRuntime->previousPlaceNumber = previousSlotId;
    loopRuntime->loopFlags = (currentFlags | 0x800200) & 0xDFFFFFFF;
    loopRuntime->previousEntryMarker = previousSlotIndex;
    loopRuntime->placeNumber = slotId;
    loopRuntime->entryMarker = 0xFFFF;
    loopRuntime->entryPosition[0] = position->vector.x;
    loopRuntime->entryPosition[1] = position->vector.y;
    loopRuntime->entryPosition[2] = position->vector.z;
    loopRuntime->entryPosition[3] = position->vector.w;
    gameRoutineReplace(gameSceneEndEnvironment, 1);
}

/* Stores a battle request (called by the natives encount and encountBoss); it starts no effect. A positive mode sets LOOP_FLAG_BATTLE_GROUP (the request names its own enemies); an audibleFlag of 0 sets LOOP_FLAG_BATTLE_NO_GAME_OVER (a defeat does not end the game). */
void battleRequestSet(s32 effectMode, s32 first, s32 second, s32 third, s32 audibleFlag) {
    gGameLoopRuntime.loopFlags = (gGameLoopRuntime.loopFlags | 0x10000) & 0xFFFDFF7F;
    if (effectMode > 0) {
        gGameLoopRuntime.loopFlags |= LOOP_FLAG_BATTLE_GROUP;
    }
    if (audibleFlag == 0) {
        gGameLoopRuntime.loopFlags |= LOOP_FLAG_BATTLE_NO_GAME_OVER;
    }
    gGameLoopRuntime.effectMode = effectMode;
    gGameLoopRuntime.param160 = first;
    gGameLoopRuntime.param164 = second;
    gGameLoopRuntime.param168 = third;
}

/* Sets LOOP_FLAG_ABORT, the abort flag: the place shuts down and the session ends. */
void gameAbortRequest(void) {
    gGameLoopRuntime.loopFlags |= LOOP_FLAG_ABORT;
}

s32 soundLayoutModeSelect(s32);
s32 streamInstallPoll(s32);
s32 gameLoopLoadFirstStream(s32);
s32 sceneSetupPair();
s32 minigameMainLoop();
s32 xglCdLoadOverlay(s32);

/* Runs the minigame: loads overlay 4 and calls its main loop, loads overlay 2 back, clears the render frame, selects song 0, re-initialises the sound work sources, polls the stream and restores the scene pair (minigameMainLoop is the OV04 minigame loop, sceneSetupPair sets up the scene pair). */
void minigameRun(void) {
    xglCdLoadOverlay(4);
    minigameMainLoop();
    xglCdLoadOverlay(2);
    xglRenderClearFrame();
    soundLayoutModeSelect(0);
    soundWorkSourcesInit();
    streamInstallPoll(1);
    gameLoopLoadFirstStream(1);
    sceneSetupPair();
}

void poolInit(s32 a, s32 b);
void xglCdReadQueueClear(void);
void xcLoadTablesReset(void);
void memoryBanksReserve(s32 flag);
void residentFileRequest(void);
void *memset(void *destination, int value, unsigned int count);
void clearSaveTables(void);
void mapUnitTableClear(void);
void stateBlockClear(void);
void sbNativeOwnersReset(void);
void gameLoopResetRpcState(void);
void musicQueueReset(void);
void soundCueResetAtSystemReset(void);
void xglPadSetDefaults(void);
void xglRenderClearDepth(void);
void xglRenderLockClear(void);
void xglPacketSetSendMode(s32 mode);
void Vibration_Stop(void);
void sefResetEffectSystem(void);
void partyCostumesReset(void);
void battleInit(void);
void battleSendCommandAndWait(void);
void menuAtlasLoadForStoryProgress(s32 flag);
void systemMessageTableEnable(void);
extern unsigned char gameEnterPadRepeatState[];
s32 gameStartSavedPlacement();
s32 gameStartRequestedMap();
s32 gameStartDefaultMap();

/* Clears the render frame and the render lock, then starts the place change with gameEnterPadRepeatState. Returns the result of that call. */
static inline s32 clearRenderThenSlotSet(void) {
    xglRenderClearFrame();
    xglRenderLockClear();
    return gameRoutineReplace(gameEnterPadRepeatState, 0);
}

/* Full runtime reset at boot or reset: re-initialises the pool, CD queue, tables, sound, pad, render and effect systems, zeroes the game loop block, then starts the state chosen by gGameBootMode (0 default, 1 saved placement, 2 restored state, -1 and -2 clear the render and set the pad repeat slot). */
s32 gameRuntimeFullReset(void) {
    GameLoopBlock *loopRuntime;

    poolInit(0xE00000, 0x1200000);
    xglCdReadQueueClear();
    xcLoadTablesReset();
    memoryBanksReserve(1);
    soundWorkSourcesInit();
    residentFileRequest();
    loopRuntime = &gGameLoopRuntime;
    memset(loopRuntime, 0, 0x200);
    loopRuntime->colorBlue = 0;
    loopRuntime->colorGreen = 0;
    loopRuntime->unk_017 = 0x80;
    loopRuntime->colorRed = 0;
    loopRuntime->musicKey = 0;
    clearSaveTables();
    mapUnitTableClear();
    stateBlockClear();
    sbNativeOwnersReset();
    gameLoopResetRpcState();
    musicQueueReset();
    soundCueResetAtSystemReset();
    xglPadSetDefaults();
    soundLayoutModeSelect(0);
    xglRenderClearDepth();
    xglRenderLockClear();
    xglPacketSetSendMode(0);
    Vibration_Stop();
    sefResetEffectSystem();
    partyCostumesReset();
    battleInit();
    battleSendCommandAndWait();
    menuAtlasLoadForStoryProgress(1);
    systemMessageTableEnable();
    loopRuntime->displayFlags = 0;
    loopRuntime->loopFlags |= LOOP_FLAG_FRAME_ENABLED;
    loopRuntime->subFlags |= 0x10010000;
    poolBlockWalkReport();
    switch (gGameBootMode) {
    case 0:
    default:
        return gameRoutineReplace(gameStartDefaultMap, 0);
    case 1:
        return gameRoutineReplace(gameStartSavedPlacement, 0);
    case 2:
        return gameRoutineReplace(gameStartRequestedMap, 0);
    case -2:
    case -1:
        return clearRenderThenSlotSet();
    }
}

s16 gPreviousPlaceNumbers[] = { 0, 0 };
unsigned char gGameLoopRuntimeStorage[8] = { 0 };
