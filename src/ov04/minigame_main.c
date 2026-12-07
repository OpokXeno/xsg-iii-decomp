/*
 * OV04 original TU 20: 0x00aa0c00..0x00aa3d40 (17 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/minigame_main.h"
#include "ov04/best_records.h"
#include "ov04/cd_read.h"
#include "ov04/main_calls.h"
#include "main/xgl_2.h"
#include "main/xgl_cd.h"
#include "main/xgl_render.h"
#include "ov04/effect_record.h"
#include "ov04/get.h"
#include "ov04/libc.h"
#include "ov04/option_state.h"
#include "ov04/pad.h"
#include "ov04/placed_record.h"
#include "ov04/actor.h"
#include "ov04/board_setup.h"
#include "ov04/board_play.h"
#include "ov04/screen_modes.h"
#include "ov04/menus.h"
#include "ov04/transform_pool.h"
#include "ov04/hud.h"
#include "ov04/lights.h"
#include "ov04/helpers.h"
#include "ov04/options.h"
#include "ov04/work_area.h"
#include "ov04/voice.h"
#include "main/sound_driver.h"
#include "main/gameLoop.h"
#include "main/xglDebugFile.h"
#include "main/xgl_font.h"
#include "ov04/backgroundModel.h"
#include "ov04/board_script.h"

/* The values the messages show: "PHOTO MODE!" sets the photo bit of the options, "DEBUG MODE!" is master code 1. */
#define OPTION_PHOTO_MODE 0x100
#define MASTER_CODE_RETAIL 0
#define MASTER_CODE_DEBUG 1

/* Initialized data of OV04, in address order: first the buffers in the fixed work area. */
TransformPool *gTransformPool = (TransformPool *) MINIGAME_WORK_AREA->transformPool;
PlacedRecord *gPlacedRecordTable = (PlacedRecord *) MINIGAME_WORK_AREA->placedRecords;
BoardImage *gBoardTable = (BoardImage *) MINIGAME_WORK_AREA->boardTable;
unsigned char *gPasswordData = MINIGAME_WORK_AREA->passwordData;
char *gPasswordTextBuffer = MINIGAME_WORK_AREA->passwordTextBuffers[0];
char *gPasswordTextBuffer1 = MINIGAME_WORK_AREA->passwordTextBuffers[1]; /* no reader */
unsigned char *gPasswordText = (unsigned char *) MINIGAME_WORK_AREA->passwordText;
char *gPasswordTextCopy = MINIGAME_WORK_AREA->passwordTextCopy;
char *gWrappedPasswordText = MINIGAME_WORK_AREA->wrappedPasswordText;
s8 gCheatCodesEnabled = 1;
s8 gMasterCodeActive = 0;
const char *gResourcePaths[RESOURCE_COUNT] = {
    "mg1\\xx\\Message.Dat",
    "mg1\\xx\\Picture.xtx",
    "mg1\\com\\Stage\\World.Dat",
    "mg1\\com\\ModelExt\\nulblock.pxy",
    "mg1\\com\\ModelExt\\nulblock.txy",
    "mg1\\com\\ModelExt\\brok_Ts01.pxy",
    "mg1\\com\\ModelExt\\brok_Ts01.txy",
    "mg1\\com\\ModelExt\\brok_As01.pxy",
    "mg1\\com\\ModelExt\\brok_As01.txy",
    "mg1\\com\\ModelExt\\brok_Bs01.pxy",
    "mg1\\com\\ModelExt\\brok_Bs01.txy",
    "mg1\\com\\ModelExt\\brok_Cs01.pxy",
    "mg1\\com\\ModelExt\\brok_Cs01.txy",
    "mg1\\com\\ModelExt\\brok_Ds01.pxy",
    "mg1\\com\\ModelExt\\brok_Ds01.txy",
    "mg1\\com\\ModelExt\\brok_Es01.pxy",
    "mg1\\com\\ModelExt\\brok_Es01.txy",
    "mg1\\com\\ModelExt\\brok_Fs01.pxy",
    "mg1\\com\\ModelExt\\brok_Fs01.txy",
    "mg1\\com\\ModelExt\\brok_Ts02.pxy",
    "mg1\\com\\ModelExt\\brok_Ts02.txy",
    "mg1\\com\\ModelExt\\brok_As02.pxy",
    "mg1\\com\\ModelExt\\brok_As02.txy",
    "mg1\\com\\ModelExt\\brok_Bs02.pxy",
    "mg1\\com\\ModelExt\\brok_Bs02.txy",
    "mg1\\com\\ModelExt\\brok_Cs02.pxy",
    "mg1\\com\\ModelExt\\brok_Cs02.txy",
    "mg1\\com\\ModelExt\\brok_Ds02.pxy",
    "mg1\\com\\ModelExt\\brok_Ds02.txy",
    "mg1\\com\\ModelExt\\brok_Es02.pxy",
    "mg1\\com\\ModelExt\\brok_Es02.txy",
    "mg1\\com\\ModelExt\\brok_Fs02.pxy",
    "mg1\\com\\ModelExt\\brok_Fs02.txy",
    "mg1\\com\\ModelExt\\brok_Tt01.pxy",
    "mg1\\com\\ModelExt\\brok_Tt01.txy",
    "mg1\\com\\ModelExt\\brok_At01.pxy",
    "mg1\\com\\ModelExt\\brok_At01.txy",
    "mg1\\com\\ModelExt\\brok_Bt01.pxy",
    "mg1\\com\\ModelExt\\brok_Bt01.txy",
    "mg1\\com\\ModelExt\\brok_Ct01.pxy",
    "mg1\\com\\ModelExt\\brok_Ct01.txy",
    "mg1\\com\\ModelExt\\brok_Dt01.pxy",
    "mg1\\com\\ModelExt\\brok_Dt01.txy",
    "mg1\\com\\ModelExt\\brok_Et01.pxy",
    "mg1\\com\\ModelExt\\brok_Et01.txy",
    "mg1\\com\\ModelExt\\brok_Ft01.pxy",
    "mg1\\com\\ModelExt\\brok_Ft01.txy",
    "mg1\\com\\ModelExt\\gimic02.pxy",
    "mg1\\com\\ModelExt\\gimic02.txy",
    "mg1\\com\\ModelExt\\gimic03.pxy",
    "mg1\\com\\ModelExt\\gimic03.txy",
    "mg1\\com\\ModelExt\\gimic01.pxy",
    "mg1\\com\\ModelExt\\gimic01.txy",
    "mg1\\com\\ModelExt\\gimic04.pxy",
    "mg1\\com\\ModelExt\\gimic04.txy",
    "mg1\\com\\ModelExt\\start01.pxy",
    "mg1\\com\\ModelExt\\start01.txy",
    "mg1\\com\\ModelExt\\start02.pxy",
    "mg1\\com\\ModelExt\\start02.txy",
    "mg1\\com\\ModelExt\\start03.pxy",
    "mg1\\com\\ModelExt\\start03.txy",
    "mg1\\com\\ModelExt\\start04.pxy",
    "mg1\\com\\ModelExt\\start04.txy",
    "mg1\\com\\ModelExt\\start05.pxy",
    "mg1\\com\\ModelExt\\start05.txy",
    "mg1\\com\\ModelExt\\goal01.pxy",
    "mg1\\com\\ModelExt\\goal01.txy",
    "mg1\\com\\ModelExt\\goal02.pxy",
    "mg1\\com\\ModelExt\\goal02.txy",
    "mg1\\com\\ModelExt\\goal03.pxy",
    "mg1\\com\\ModelExt\\goal03.txy",
    "mg1\\com\\ModelExt\\goal04.pxy",
    "mg1\\com\\ModelExt\\goal04.txy",
    "mg1\\com\\ModelExt\\goal05.pxy",
    "mg1\\com\\ModelExt\\goal05.txy",
    "mg1\\com\\ModelExt\\cursor.pxy",
    "mg1\\com\\ModelExt\\cursor.txy",
    "mg1\\com\\ModelExt\\cursor01.pxy",
    "mg1\\com\\ModelExt\\cursor01.txy",
    "mg1\\com\\ModelExt\\cursor02.pxy",
    "mg1\\com\\ModelExt\\cursor02.txy",
    "mg1\\com\\ModelExt\\sym01.pxy",
    "mg1\\com\\ModelExt\\sym01.txy",
    "mg1\\com\\ModelExt\\sym02.pxy",
    "mg1\\com\\ModelExt\\sym02.txy",
    "mg1\\com\\ModelExt\\sym03.pxy",
    "mg1\\com\\ModelExt\\sym03.txy",
    "mg1\\com\\ModelExt\\sym04.pxy",
    "mg1\\com\\ModelExt\\sym04.txy",
    "mg1\\com\\ModelExt\\sym05.pxy",
    "mg1\\com\\ModelExt\\sym05.txy",
    "mg1\\com\\ModelExt\\yajirusi.pxy",
    "mg1\\com\\ModelExt\\yajirusi.txy",
    "mg1\\com\\ModelExt\\bgTt.pxy",
    "mg1\\com\\ModelExt\\bgTt.txy",
    "mg1\\com\\ModelExt\\bg01.pxy",
    "mg1\\com\\ModelExt\\bg01.txy",
    "mg1\\com\\ModelExt\\bg02.pxy",
    "mg1\\com\\ModelExt\\bg02.txy",
    "mg1\\com\\ModelExt\\bg03.pxy",
    "mg1\\com\\ModelExt\\bg03.txy",
    "mg1\\com\\ModelExt\\bg04.pxy",
    "mg1\\com\\ModelExt\\bg04.txy",
    "mg1\\com\\ModelExt\\bg05.pxy",
    "mg1\\com\\ModelExt\\bg05.txy",
    "mg1\\com\\ModelExt\\bg06.pxy",
    "mg1\\com\\ModelExt\\bg06.txy"
};
const char *gSoundFilePaths[] = {
    "mg1\\com\\Sound\\system\\MINI_SYS.dap",
    "mg1\\com\\Sound\\voice\\MINI_shi.dat",
    "mg1\\com\\Sound\\voice\\MINI_jr.dat",
    "mg1\\com\\Sound\\voice\\MINI_mom.dat",
    "mg1\\com\\Sound\\voice\\MINI_zig.dat",
    "mg1\\com\\Sound\\voice\\MINI_jin.dat",
    "mg1\\com\\Sound\\voice\\MINI_cha.dat",
    "mg1\\com\\Sound\\voice\\MINI_kos.dat",
    "mg1\\com\\Sound\\voice\\MINI_kos.dat",
    "mg1\\com\\Sound\\voice\\MINI_all.dat",
    "mg1\\com\\Sound\\voice\\MINI_mat.dat",
    "mg1\\com\\Sound\\voice\\MINI_ton.dat",
    "mg1\\com\\Sound\\voice\\MINI_ham.dat",
    "mg1\\com\\Sound\\voice\\MINI_hak.dat",
    "mg1\\com\\Sound\\voice\\MINI_sco.dat",
    "mg1\\com\\Sound\\voice\\MINI_miy.dat",
    "mg1\\com\\Sound\\voice\\MINI_alb.dat",
    "mg1\\com\\Sound\\voice\\MINI_hya.dat",
    "mg1\\com\\Sound\\voice\\MINI_gai.dat",
    "mg1\\com\\Sound\\voice\\MINI_can.dat",
    "mg1\\com\\Sound\\voice\\MINI_mar.dat",
    "mg1\\com\\Sound\\voice\\MINI_she.dat"
};
s16 gSpawnRateLevels[SPAWN_RATE_LEVEL_COUNT] = {
    0, 1, 2, 3, 5, 6, 7, 9,
    2, 3, 4, 5, 6, 7, 8, 9,
    5, 5, 6, 6, 7, 7, 8, 9,
    0, 1, 2, 4, 6, 7, 8, 9
};
s16 gSpawnDelayMinimums[SPAWN_DELAY_TABLE_COUNT] = {
    250, 230, 215, 200, 190, 150, 100, 75,
    50, 25, 0, 0
};
s16 gSpawnDelayMaximums[SPAWN_DELAY_TABLE_COUNT] = {
    300, 290, 280, 250, 200, 200, 120, 100,
    60, 30, 0, 0
};

/* Entry of the overlay: the memory pool at 0x00E00000 (0x01200000 bytes), the CD read queue and the load
 * tables are cleared, then minigameMainLoop runs. */
void minigameStart(void) {
    poolInit(MINIGAME_POOL_BASE, MINIGAME_POOL_SIZE);
    xglCdReadQueueClear();
    xcLoadTablesReset();
    minigameMainLoop();
}

/* The game: loads everything, then runs the title and one screen function per frame until screen mode 38. */
void minigameMainLoop(void)
{
    XglCamera *camera;
    s32 i;
    s32 studioIndex;
    s32 resourceIndex;

    gCheatCodesEnabled = 0;
    xglPadSetRepeat(-1, 0xF00F, 5, 1);
    xglPacketInitDoubleBuffer(0x01B00000, 0x200000, 50.0f);
    XenoActorPoolInitDefault();
    tiGlobalCollClearHandle();
    xglRenderLockClear();
    xglCullingMapClear();
    xglRenderIoBegin();
    xglCdReadFileTableClear();
    boardClear(-1);
    for (i = 0; i < STAGE_COUNT; i++) {
        gScreenModeControlStorage.stageCacheLoaded[i] = 0;
    }
    optionStateLoad();
    messageSystemBegin();
    gsLetterboxFadeClear();
    gsMenuDimFadeClear();
    soundLayoutModeSelect(3);
    soundEffectReturnSet(0x8000);
    messageLogInit();
    initPlacedRecordTable();
    soundBankLoad(4, 0, 0);
    soundPlay(-1, 4, 0);
    loadingScreenRun();
    for (i = 0; i < PAD_AXIS_COUNT; i++) {
        PadData[0].axisDeadZone[i] = PAD_AXIS_DEAD_ZONE;
        PadData[1].axisDeadZone[i] = PAD_AXIS_DEAD_ZONE;
    }

    do {
        xglRenderClearDepth();
        gEnvFlags.color.red = 0;
        gEnvFlags.color.green = 0;
        gEnvFlags.color.blue = 0;
        gEnvFlags.color.alpha = 0x80;
        xglRenderDispEnvFlagSet();
        xglStudioReset();
        for (studioIndex = 0; studioIndex < 4; studioIndex++) {
            setCurrentStudio(studioIndex);
            xglStudioMainCameraInit();
            camera = xglStudioGetCamera2(0);
            camera->cameraState = 2;
            xglCameraSetPadPort(camera, 0);
            camera = xglStudioGetCamera2(1);
            xglCameraInit(camera);
            xglCameraMove(camera);
            xglCameraSetPadPort(camera, 0);
            camera->cameraState = 2;
        }

        xglRenderIoBegin();
        stateExchangeOn();
        xglStudioGetCamera2(0)->cameraState = 4;
        gScreenModeControlStorage.elapsedFrames = 0;
        gScreenModeControlStorage.modeBits = 0;
        gScreenModeControlStorage.unk_2246[0] = 0;
        gScreenModeControlStorage.unk_2246[1] = 0;
        gScreenModeControlStorage.unk_2246[2] = 0;
        gScreenModeControlStorage.unk_2246[3] = 0;
        gScreenModeControlStorage.unk_2246[4] = 0;
        gScreenModeControlStorage.boardOrigin.vector.x = 0.0f;
        gScreenModeControlStorage.boardOrigin.vector.y = 0.0f;
        gScreenModeControlStorage.boardOrigin.vector.z = 0.0f;
        gScreenModeControlStorage.boardOrigin.vector.w = 1.0f;
        gScreenModeControlStorage.cameraFocus.vector.x = 9.5f;
        gScreenModeControlStorage.cameraFocus.vector.y = gScreenModeControlStorage.boardOrigin.vector.y;
        gScreenModeControlStorage.cameraFocus.vector.z = 9.5f;
        gScreenModeControlStorage.cameraFocus.vector.w = 1.0f;
        gScreenModeControlStorage.cameraSmoothedFocus = gScreenModeControlStorage.cameraFocus;
        gScreenModeControlStorage.liftStrokeFrames = 7;
        gScreenModeControlStorage.cameraFocusTarget.vector.x = 9.5f;
        gScreenModeControlStorage.cameraFocusTarget.vector.y = 3.5f;
        gScreenModeControlStorage.cameraFocusTarget.vector.z = 9.5f;
        gScreenModeControlStorage.cameraFocusTarget.vector.w = 1.0f;
        gScreenModeControlStorage.cameraDistanceTarget = 30.0f;
        gScreenModeControlStorage.cameraPitchTarget = -0.5f;
        gScreenModeControlStorage.cameraYawTarget = 0.28f;
        gScreenModeControlStorage.cameraDistance = 30.0f;
        gScreenModeControlStorage.cameraDistanceHome = -1.0f;
        gScreenModeControlStorage.cameraPitch = -0.7853982f;
        gScreenModeControlStorage.cameraYaw = 0.0f;
        gScreenModeControlStorage.cachedCellEntry = 0;
        gScreenModeControlStorage.boardLoadState = 0;
        gScreenModeControlStorage.boardLoadTimer = 0;
        gScreenModeControlStorage.music = gScreenModeControlStorage.soundHandle = gScreenModeControlStorage.nextKind
            = gScreenModeControlStorage.fadeFrame = -1;
        gScreenModeControlStorage.unk_0128 = 0;
        gScreenModeControlStorage.speedLevel = 0;
        gScreenModeControlStorage.spawnDelayTicks = 0;
        messageLogInit();
        messageTableClear();
        actorTableReset();
        transformPoolInit();
        initPlacedRecordTable();
        Vibration_Stop();
        backgroundNetColorReset();
        boardLoadStageFile(0, 99);
        boardModelsCreate(0);
        backgroundNetReset();
        savedMenuCursorsClear();
        edgeBuffersReset();
        screenFadeFromBlack(60);
        soundWorkSource(0, 0xA2E392, soundWorkBufferSize(2));
        poolBlockWalkReport();
        screenModeClear();

        do {
            if ((PadData[0].heldAndPressed & (PAD_SELECT | PAD_PRESSED(PAD_START)))
                == (PAD_SELECT | PAD_PRESSED(PAD_START))) {
                if ((PadData[0].held & PAD_L2) && (PadData[0].held & PAD_R2)
                    && gMasterCodeActive == MASTER_CODE_DEBUG) {
                    PadData[0].pressed = 0;
                    messageSlotsReset(-1);
                    placedRecordFadeOutRange(0, PLACED_RECORD_FADE_LAST);
                    screenCountdownStart(10);
                    gScreenModeControlStorage.boardLoadState = 0;
                }
            }
            if ((PadData[0].heldAndPressed & PAD_SOFT_RESET) == PAD_SOFT_RESET) {
                PadData[0].pressed = 0;
                messageSlotsReset(-1);
                placedRecordFadeOutRange(0, PLACED_RECORD_FADE_LAST);
                gScreenModeControlStorage.screenMode = SCREEN_END;
                gScreenModeControlStorage.modeBits |= SCREEN_MODE_SOFT_RESET;
            }
            if (gMasterCodeActive == MASTER_CODE_DEBUG && (PadData[1].pressed & PAD_SELECT)) {
                if (gOptionWords.flags & OPTION_PHOTO_MODE) {
                    gOptionWords.flags &= ~OPTION_PHOTO_MODE;
                    recordTextShow("NORMAL MODE!", 91, 86, 256, 31, 1.0f, 0, 120);
                } else {
                    gOptionWords.flags |= OPTION_PHOTO_MODE;
                    recordTextShow("PHOTO MODE!", 91, 96, 256, 31, 1.0f, 0, 120);
                }
            }
            if ((PadData[0].held & PAD_L2) && (PadData[0].held & PAD_R2)) {
                if ((PadData[0].pressed & PAD_CROSS) && gCheatCodesEnabled == 1) {
                    switch (gMasterCodeActive) {
                    case MASTER_CODE_DEBUG:
                        gMasterCodeActive = MASTER_CODE_RETAIL;
                        gOptionWords.flags |= OPTION_MASTER_CODE;
                        recordTextShow("RETAIL MODE!", 91, 86, 256, 31, 1.0f, 0, 120);
                        break;
                    case MASTER_CODE_RETAIL:
                        gMasterCodeActive = MASTER_CODE_DEBUG;
                        gOptionWords.flags |= OPTION_MASTER_CODE;
                        optionUnlocksUpdate(1);
                        recordTextShow("DEBUG MODE!", 91, 96, 256, 31, 1.0f, 0, 120);
                        break;
                    }
                }
            }
            switch (gMasterCodeActive) {
            case MASTER_CODE_DEBUG:
                xglFontSetFlags(xglFontGetFlags() & 0xFFFD);
                stateExchangeOn();
                break;
            case MASTER_CODE_RETAIL:
                xglFontSetFlags(xglFontGetFlags() & 0xFFFD);
                stateExchangeOn();
                break;
            }
            xglRenderLockClear();
            pxyEnableFlag8();
            voiceStartCountsReset();
            switch (gScreenModeControlStorage.screenMode) {
            case SCREEN_TITLE_DELAY:
                screenTitleDelayTick();
                break;
            case SCREEN_EXITING:
                screenExitUpdate();
                break;
            case SCREEN_COUNTDOWN:
                screenCountdownTick();
                break;
            case SCREEN_TITLE:
                titleScreenUpdate();
                break;
            case SCREEN_MAIN_MENU:
                mainMenuUpdate();
                break;
            case SCREEN_HELP_MENU:
                helpMenuUpdate();
                break;
            case 6:
            case 11:
            case 15:
            case 19:
            case 28:
            case 30:
                stageGroupMenuUpdate();
                break;
            case 7:
            case 12:
            case 16:
            case 20:
            case 29:
            case 31:
                stageMenuUpdate();
                break;
            case SCREEN_PAUSE_MENU:
                pauseMenuUpdate();
                break;
            case SCREEN_STAGE_READY:
                stageReadyUpdate();
                break;
            case SCREEN_STAGE_START_MENU:
                stageStartMenuUpdate();
                break;
            case SCREEN_RESULT_MENU:
                resultMenuUpdate();
                break;
            case SCREEN_PLAY:
            case SCREEN_GAME_OVER:
            case SCREEN_STAGE_CLEAR:
                boardPlayUpdate();
                break;
            case SCREEN_CHARACTER_SELECT:
                characterSelectUpdate();
                break;
            case SCREEN_OPTIONS:
                optionMenuUpdate();
                break;
            case SCREEN_EDITOR:
                boardEditorUpdate();
                break;
            case SCREEN_EDITOR_MENU:
                editorMenuUpdate();
                break;
            case SCREEN_EDITOR_TOOLS_MENU:
                editorToolsMenuUpdate();
                break;
            case SCREEN_PASSWORD:
                boardPasswordUpdate();
                break;
            case SCREEN_EDITOR_NOTICE:
                editorNoticeUpdate();
                break;
            case SCREEN_BOARD_TITLE_INPUT:
                boardTitleInputUpdate();
                break;
            case SCREEN_EDITOR_HELP:
                editorHelpUpdate();
                break;
            case SCREEN_HELP_PAGES:
                helpPagesUpdate();
                break;
            case SCREEN_MILESTONE:
                screenContinueOnButton();
                break;
            }
            if ((gScreenModeControlStorage.modeBits & 0x20) && !(gScreenModeControlStorage.previousModeBits & 0x20)) {
                placedRecordSetup(106, 77, 470, 32, 1.0f, 0, -1);
                placedRecordSetAlpha(106, 127.0f, 8.0f);
            }
            if (!(gScreenModeControlStorage.modeBits & 0x20) && (gScreenModeControlStorage.previousModeBits & 0x20)) {
                placedRecordFadeOutRange(106, 106);
            }
            if (gScreenModeControlStorage.elapsedFrames == 60) {
                placedRecordFadeOutRange(26, 41);
            }
            switch (gScreenModeControlStorage.backgroundEnabled) {
            case -1:
                if (gScreenModeControlStorage.backgroundFrame-- <= 0) {
                    gScreenModeControlStorage.backgroundEnabled = 0;
                }
                break;
            case 1:
                if (gScreenModeControlStorage.backgroundFrame++ >= 60) {
                    gScreenModeControlStorage.backgroundEnabled = 0;
                }
                break;
            }
            gBackgroundNetColor[0] = floatApproach(gBackgroundNetColor[0], gBackgroundNetColorTarget[0], 12.0f);
            gBackgroundNetColor[1] = floatApproach(gBackgroundNetColor[1], gBackgroundNetColorTarget[1], 12.0f);
            gBackgroundNetColor[2] = floatApproach(gBackgroundNetColor[2], gBackgroundNetColorTarget[2], 12.0f);
            boardLoadUpdate();
            lightSetApproachTarget();
            backgroundFadeUpdate();
            boardCameraUpdate();
            if (gMasterCodeActive == MASTER_CODE_DEBUG) {
                debugDrawReset();
            }
            backgroundNetDraw();
            transformPoolUpdateDraw();
            actorTableUpdate();
            XenoActorDoit();
            XenoActorDisp();
            messageSystemStep();
            gRenderStateBlock.finalPacketCallbacks[FINAL_PACKET_CALLBACK_PLACED_RECORDS] = (XglRenderFadeCallback) placedRecordsDraw;
            cdReadSlotsUpdate();
            messageLogUpdate();
            messageTableUpdate();
            cameraSyncMove();
            xglSleep();
            gScreenModeControlStorage.previousModeBits = gScreenModeControlStorage.modeBits;
            gScreenModeControlStorage.frameParity = (gScreenModeControlStorage.frameParity + 1) % 2;
        } while (gScreenModeControlStorage.screenMode != SCREEN_END);

        optionStateSave();
        soundSlotsReset();
        soundChannelsReset();
        xglSleep();
    } while (gScreenModeControlStorage.screenMode != SCREEN_END);

    for (resourceIndex = 0; resourceIndex < CHARACTER_BUFFER_COUNT; resourceIndex++) {
        poolBlockFree(gScreenModeControlStorage.modelBuffers[resourceIndex]);
        poolBlockFree(gScreenModeControlStorage.motionBuffers[resourceIndex]);
    }
    for (resourceIndex = 0; resourceIndex < RESOURCE_COUNT; resourceIndex++) {
        poolBlockFree(gLoadedResources[resourceIndex]);
    }
    gRenderStateBlock.finalPacketCallbacks[FINAL_PACKET_CALLBACK_PLACED_RECORDS] = 0;
    xglRenderGlobalFadeReset();
    tiGlobalCollClearHandle();
    stateExchangeOff();
    XenoActorPoolInitDefault();
    xglCullingMapClear();
    xglRenderLockClear();
    xglPacketInitDoubleBuffer(0xB00000, 0x180000, 50.0f);
    xglSleep();
    xglSleep();
    messageSystemShutdown();
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_SOFT_RESET) {
        gameAbortRequest();
    }
}

/* Loads the OV04 files, the four characters and, when stages stay in memory, the stages, showing the messages that are
   unlocked so far. */
void loadingScreenRun(void)
{
    struct CdFileRequest fileRequest;
    char stagePath[] = "mg1\\com\\Stage\\Stage_0000.BMP";
    s16 characterOrder[LOADING_VOICE_COUNT];
    s16 fileIndex = 2;
    s16 loadSection = 0;
    s16 readWait = 0;
    s16 boardEntry = -1;
    unsigned char *stageFileBoard = (unsigned char *) gSpareBoard;
    BoardImage *stageBoard;
    s16 voicesPlayed;
    s32 keepLoading;
    s32 i;
    s32 unlockReady;

    globalFadeStart(0);
    gOptionWords.flags |= 0x200;
    xglCdFileRequestClear(&fileRequest);
    voicesPlayed = 0;
    for (i = 0; i < RESOURCE_COUNT; i++) {
        gLoadedResources[i] = 0;
    }
    stageFileBoard += STAGE_FILE_BOARD_OFFSET;
    stageBoard = gSpareBoard;
    for (i = 0; i < CHARACTER_BUFFER_COUNT; i++) {
        gScreenModeControlStorage.modelBuffers[i] = poolBlockAlloc(CHARACTER_MODEL_BUFFER_SIZE);
        gScreenModeControlStorage.motionBuffers[i] = poolBlockAlloc(CHARACTER_MOTION_BUFFER_SIZE);
    }
    gScreenModeControlStorage.elapsedFrames = 0;
    gScreenModeControlStorage.unlockStep = 0;
    fileRequest.path = gResourcePaths[0];
    xglGetLanguageCode((char *) fileRequest.path + 4);
    gLoadedResources[0] = xglCdReadRecordAllocate(&fileRequest);
    xglFontDebugPrintf(4, 4, "Load:%s", fileRequest.path);
    while (xglCdReadQueuedCount(0) != 0) {
        xglSleep();
    }
    gTextOffsets = gLoadedResources[0];
    gTextAlignments = (s16 *) (gTextOffsets + TEXT_ALIGNMENTS_OFFSET);
    gTextDefaultX = (s16 *) (gTextOffsets + TEXT_DEFAULT_X_OFFSET);
    gTextDefaultY = (s16 *) (gTextOffsets + TEXT_DEFAULT_Y_OFFSET);
    gTextData = (unsigned char *) (gTextOffsets + TEXT_DATA_OFFSET);
    stageTextTemplatesInit();
    fileRequest.path = gResourcePaths[1];
    xglGetLanguageCode((char *) fileRequest.path + 4);
    gLoadedResources[1] = xglCdReadRecordAllocate(&fileRequest);
    xglFontDebugPrintf(4, 4, "Load:%s", fileRequest.path);
    while (xglCdReadQueuedCount(0) != 0) {
        xglSleep();
    }
    for (i = 0; i < LOADING_VOICE_COUNT; i++) {
        characterOrder[i] = i;
    }
    for (i = 0; i < LOADING_VOICE_COUNT; i++) {
        s16 pickA = Get_Rnd(0, 3);
        s16 pickB = Get_Rnd(0, 3);
        s16 swapValue = characterOrder[pickA];

        characterOrder[pickA] = characterOrder[pickB];
        characterOrder[pickB] = swapValue;
    }
    keepLoading = 1;
    messageLogAddEntry(0x1BB);
    recordTextShowEntry(0x37B, 16, 64, 128, 32, 0.8f, 0, -1);
    do {
        switch (readWait) {
        case 0:
            switch (loadSection) {
            case LOAD_SECTION_RESOURCES:
                fileRequest.path = gResourcePaths[fileIndex];
                readWait = 1;
                gLoadedResources[fileIndex] = xglCdReadRecordAllocate(&fileRequest);
                break;
            case LOAD_SECTION_CHARACTERS:
                readWait = 1;
                cdReadSlotStart(0, CHARACTER_FILES(gOptionWords.characterIndex[fileIndex]).modelFile,
                    gScreenModeControlStorage.modelBuffers[fileIndex]);
                cdReadSlotStart(1, CHARACTER_FILES(gOptionWords.characterIndex[fileIndex]).motionFile,
                    gScreenModeControlStorage.motionBuffers[fileIndex]);
                cdReadSlotStart(2, gOptionWords.characterIndex[fileIndex] + 1, 0);
                break;
            case LOAD_SECTION_STAGES:
                if (gScreenModeControlStorage.stageCacheLoaded[fileIndex] == 1) {
                    fileIndex++;
                } else {
                    boardEntry = fileIndex + 2;
                    stagePath[20] = fileIndex / 100 + '0';
                    stagePath[21] = fileIndex / 10 % 10 + '0';
                    stagePath[23] = fileIndex % 10 + '0';
                    if (fileIndex % 45 == 0 && voicesPlayed < LOADING_VOICE_COUNT) {
                        characterVoicePlay(characterOrder[voicesPlayed], Get_Rnd(1, 10));
                        voicesPlayed++;
                    }
                    if (xglCdGetFileSize(stagePath) <= 0) {
                        fileIndex++;
                    } else {
                        xglCdReadFile(stagePath, gSpareBoard, 2, (CdCompletionCallback *) 1);
                        readWait = 1;
                    }
                }
                break;
            }
        case 1:
            switch (loadSection) {
            case LOAD_SECTION_RESOURCES:
                xglFontDebugPrintf(4, 4, "Load:%s", fileRequest.path);
                if (xglCdReadQueuedCount(0) == 0) {
                    fileIndex++;
                    readWait = 0;
                    if (fileIndex >= RESOURCE_COUNT) {
                        loadSection++;
                        fileIndex = 0;
                        keepLoading = loadSection < LOAD_SECTION_DONE;
                    }
                }
                break;
            case LOAD_SECTION_CHARACTERS:
                xglFontDebugPrintf(4, 4, "Load Char:%8d", gOptionWords.characterIndex[fileIndex]);
                cdReadSlotsUpdate();
                if (xglCdReadFileTable[0].state == 3 && xglCdReadFileTable[1].state == 3
                    && xglCdReadFileTable[2].state == 3) {
                    actorFilesLoad(fileIndex, -1, -1, 1);
                    switch (fileIndex) {
                    case 0:
                        soundBankLoad(10, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x1000;
                        break;
                    case 1:
                        soundBankLoad(11, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x2000;
                        break;
                    case 2:
                        soundBankLoad(12, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x4000;
                        break;
                    case 3:
                        soundBankLoad(13, -1, 1);
                        gScreenModeControlStorage.modeBits &= ~0x8000;
                        break;
                    }
                    fileIndex++;
                    readWait = 0;
                    if (fileIndex >= SELECTED_CHARACTER_COUNT) {
                        loadSection++;
                        fileIndex = 0;
                        /* kept: the goto reaches the loadSection test after the last case, as in the original. */
                        if (gOptionWords.flags & OPTION_STAGE_ONMEMORY) {
                            goto checkRunning;
                        }
                        loadSection = LOAD_SECTION_DONE;
                        keepLoading = 0;
                    }
                }
                break;
            case LOAD_SECTION_STAGES:
                xglFontDebugPrintf(4, 4, "Load Stage:%s", stagePath);
                if (xglCdServiceIfPending() == 0) {
                    memmove(gSpareBoard, stageFileBoard, sizeof(BoardImage));
                    gBoardTable[boardEntry] = *stageBoard;
                    gScreenModeControlStorage.stageCacheLoaded[fileIndex] = 1;
                    fileIndex++;
                    readWait = 0;
                    if (fileIndex >= STAGE_COUNT) {
                        loadSection++;
                        fileIndex = 0;
                        keepLoading = loadSection < LOAD_SECTION_DONE;
                    }
                }
                break;
            checkRunning:
                keepLoading = loadSection < LOAD_SECTION_DONE;
                break;
            }
            break;
        }
        if (loadSection > 0 || (loadSection == 0 && fileIndex >= 16)) {
            if (gScreenModeControlStorage.elapsedFrames % 30 == 0) {
                unlockReady = 0;
                for (; gScreenModeControlStorage.unlockStep < 24; gScreenModeControlStorage.unlockStep++) {
                    switch (gScreenModeControlStorage.unlockStep) {
                    case 0:
                        if (!(gOptionWords.flags & 0x80)) {
                            unlockReady = 1;
                        }
                        break;
                    case 1:
                    case 2:
                        if (gOptionWords.flags & 0x80) {
                            unlockReady = 1;
                        }
                        break;
                    case 3:
                    case 4:
                        if (gScreenModeControlStorage.unlockedStages == 1) {
                            unlockReady = 1;
                        }
                        break;
                    case 5:
                        if (gScreenModeControlStorage.unlockedStages == 2) {
                            unlockReady = 1;
                        }
                        break;
                    case 6:
                        if (gScreenModeControlStorage.unlockedStages == 3) {
                            unlockReady = 1;
                        }
                        break;
                    case 7:
                        if (gScreenModeControlStorage.unlockedStages == 4) {
                            unlockReady = 1;
                        }
                        break;
                    case 8:
                        if (gScreenModeControlStorage.unlockedStages == 5) {
                            unlockReady = 1;
                        }
                        break;
                    case 9:
                        if (gScreenModeControlStorage.unlockedStages == 6) {
                            unlockReady = 1;
                        }
                        break;
                    case 10:
                        if (gScreenModeControlStorage.unlockedStages == 1) {
                            unlockReady = 1;
                        }
                        break;
                    case 11:
                        if (gScreenModeControlStorage.unlockedStages == 2) {
                            unlockReady = 1;
                        }
                        break;
                    case 12:
                        if (gScreenModeControlStorage.unlockedStages == 3) {
                            unlockReady = 1;
                        }
                        break;
                    case 13:
                        if (gScreenModeControlStorage.unlockedStages == 4) {
                            unlockReady = 1;
                        }
                        break;
                    case 14:
                        if (gScreenModeControlStorage.unlockedStages == 5) {
                            unlockReady = 1;
                        }
                        break;
                    default:
                        unlockReady = 1;
                        break;
                    }
                    if (unlockReady == 1) {
                        messageLogAddEntry(0x1BF + gScreenModeControlStorage.unlockStep++);
                        voicePlay(-1, 1, intMaxCapped(20.0 - __builtin_fabs(20 - gScreenModeControlStorage.unlockStep), 0, 20));
                        break;
                    }
                }
            }
            gScreenModeControlStorage.elapsedFrames++;
        }
        /* Get_Rnd(0, 0) is always 0: the placed record is rescaled on every frame of the loading screen. */
        if (Get_Rnd(0, 0) == 0) {
            placedRecordSetScale(Get_Rnd(0, 12) + 16, Get_Rnd(70, 200) / 200.0f, 4.0f);
        }
        messageLogUpdate();
        placedRecordsDraw();
        messageSystemStep();
        xglSleep();
    } while (keepLoading);
    gWorldTable = gLoadedResources[2]; /* World.Dat, the stage group table */
}

/* Loads sound bank `bank` + 0x100 from OV04 file `fileNumber` (or, when `useLoadedBank` is set, from the data already at
   xglCdReadFileTable[2].result) and waits until the sound driver has taken it. */
void soundBankLoad(int bank, s16 fileNumber, signed char useLoadedBank)
{
    struct CdFileRequest fileRequest;
    void *bankData;

    if (!useLoadedBank) {
        xglCdFileRequestClear(&fileRequest);
        fileRequest.path = gSoundFilePaths[fileNumber];
        bankData = xglCdReadRecordAllocate(&fileRequest);
        while (xglCdReadQueuedCount(0) != 0) {
            xglSleep();
        }
    } else {
        bankData = xglCdReadFileTable[2].result;
    }
    seBankInstall(bank + SE_BANK_ID_BASE, bankData);
    while (seBankBusy(bank + SE_BANK_ID_BASE) > 0) {
        xglSleep();
    }
    poolBlockFree(bankData);
}


/* One frame of a board being played: the spawns, the lift speed, the cheats and the pause and result menus. */
void boardPlayUpdate(void)
{
    s32 port;

    hudUpdateTimer();
    boardScriptUpdate();
    if (gScreenModeControlStorage.inputDelayTicks > 0) {
        gScreenModeControlStorage.inputDelayTicks--;
    }
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_PAUSED) || gScreenModeControlStorage.inputDelayTicks > 0) {
        return;
    }
    if (gMasterCodeActive == MASTER_CODE_DEBUG && (PadData[1].pressed & PAD_UP)) {
        actorTableSpawn(-1, 1);
    }
    if (gScreenModeControlStorage.screenMode != SCREEN_GAME_OVER && gScreenModeControlStorage.screenMode != SCREEN_RESULT_MENU
        && !(gScreenModeControlStorage.modeBits & 8)) {
        if (--gScreenModeControlStorage.spawnDelayTicks <= 0 || actorTableCountActive() <= 0) {
            actorTableSpawn(-1, 1);
            gScreenModeControlStorage.spawnRateIndex = gScreenModeControlStorage.spawnedCount;
            if (gScreenModeControlStorage.spawnRateIndex >= SPAWN_RATE_LEVEL_COUNT) {
                gScreenModeControlStorage.spawnRateIndex = SPAWN_RATE_LEVEL_COUNT - 1;
            }
            gScreenModeControlStorage.spawnDelayTicks = Get_Rnd(gSpawnDelayMinimums[gSpawnRateLevels[gScreenModeControlStorage.spawnRateIndex]],
                gSpawnDelayMaximums[gSpawnRateLevels[gScreenModeControlStorage.spawnRateIndex]]);
        }
    }
    if (gScreenModeControlStorage.screenMode != SCREEN_STAGE_CLEAR) {
        stageCheckGameOver();
    }
    gScreenModeControlStorage.speedLevel = 0;
    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_DEMO_INPUT)) {
        for (port = 0; port < 2; port++) {
            if (PadData[port].held & PAD_L1) {
                gScreenModeControlStorage.speedLevel++;
            }
            if (PadData[port].held & PAD_L2) {
                gScreenModeControlStorage.speedLevel++;
            }
            if ((PadData[port].pressed & PAD_R1) || (PadData[port].pressed & PAD_R2)
                || ((gOptionWords.flags & 0x1000)
                    && ((PadData[port].pressed & PAD_UP) || (PadData[port].pressed & PAD_DOWN)
                        || (PadData[port].pressed & PAD_LEFT) || (PadData[port].pressed & PAD_RIGHT)))) {
                actorTableHurryLongestSpawn();
            }
        }
    }
    if (gScreenModeControlStorage.demoButtons & PAD_L2) {
        gScreenModeControlStorage.speedLevel += 2;
    }
    if (gScreenModeControlStorage.speedLevel > SPEED_LEVEL_MAX) {
        gScreenModeControlStorage.speedLevel = SPEED_LEVEL_MAX;
    }
    if (gScreenModeControlStorage.comboTimer != -1) {
        if (gScreenModeControlStorage.comboTimer-- <= 0) {
            hudShowComboMessage();
        }
    }
    if (gMasterCodeActive == MASTER_CODE_DEBUG && (PadData[0].held & PAD_L1) && (PadData[0].held & PAD_L2)
        && (PadData[0].heldAndPressed & (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_TRIANGLE)))
               == (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_TRIANGLE))) {
        gScreenModeControlStorage.screenMode = SCREEN_STAGE_CLEAR;
        gScreenModeControlStorage.countdownTicks = 0;
        soundPlay(-1, 2, 2);
        placedRecordFadeOutRange(42, 73);
        recordTextShow("CHEAT CLEAR", 42, 96, 320, 30, 1.0f, 0, -1);
        recordTextShowEntry(0x389, 58, 408, 378, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38A, 63, 408, 398, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38B, 68, 400, 418, 16, 0.5f, 0, -1);
    }
    if (gMasterCodeActive == MASTER_CODE_DEBUG && (PadData[0].held & PAD_L1) && (PadData[0].held & PAD_L2)
        && (PadData[0].heldAndPressed & (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_SQUARE)))
               == (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_SQUARE))) {
        gScreenModeControlStorage.countdownTicks = 0;
        soundPlay(-1, 2, 3);
        placedRecordFadeOutRange(42, 73);
        recordTextShow("CHEAT OVER", 42, 111, 320, 30, 1.0f, 0, -1);
        recordTextShowEntry(0x389, 58, 408, 378, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38A, 63, 408, 398, 16, 0.5f, 0, -1);
        recordTextShowEntry(0x38B, 68, 400, 418, 16, 0.5f, 0, -1);
        hudChangeCharacterStock(-gScreenModeControlStorage.characterStock);
        actorTableRemoveRange(-1, -1);
        stageCheckGameOver();
    }
    if (gMasterCodeActive == MASTER_CODE_DEBUG && (PadData[0].held & PAD_L1) && (PadData[0].held & PAD_L2)
        && (PadData[0].heldAndPressed & (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_CIRCLE)))
               == (PAD_R1 | PAD_R2 | PAD_PRESSED(PAD_CIRCLE))) {
        hudAddProgress(1);
    }
    if (gScreenModeControlStorage.screenMode != SCREEN_STAGE_CLEAR && gScreenModeControlStorage.screenMode != SCREEN_GAME_OVER) {
        if ((PadData[0].pressed & PAD_START) || (PadData[1].pressed & PAD_START)) {
            messageLogAddEntry(0x1BD);
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_PAUSED;
            stageReadyOpen();
        } else if (PadData[0].pressed & PAD_SELECT) {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_PAUSED;
            pauseMenuOpen();
            menuCursorInit(0);
        }
    }
    switch (gScreenModeControlStorage.screenMode) {
    case SCREEN_GAME_OVER:
        if ((PadData[0].pressed & PAD_START) || gScreenModeControlStorage.countdownTicks++ >= 120) {
            if (gScreenModeControlStorage.modeBits & 4) {
                boardEditorOpen(1);
                menuCursorInit(0);
                break;
            }
            stageStartMenuOpen();
            menuCursorInit(0);
        }
        placedRecordSetScale(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        placedRecordSetScale(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        break;
    case SCREEN_STAGE_CLEAR:
        gScreenModeControlStorage.countdownTicks++;
        if (PadData[0].pressed & PAD_START) {
            if (gScreenModeControlStorage.modeBits & 4) {
                boardEditorOpen(1);
                menuCursorInit(0);
                break;
            }
            gScreenModeControlStorage.resultRows[0] = bestTimeInsert(gScreenModeControlStorage.stageNumber, gScreenModeControlStorage.elapsedFrames);
            gScreenModeControlStorage.resultRows[1] = bestScoreInsert(gScreenModeControlStorage.stageNumber,
                gScreenModeControlStorage.characterStock + gScreenModeControlStorage.progressCount);
            messageCloseKind(0x1D);
            resultMenuOpen();
            menuCursorInit(0);
        }
        placedRecordSetScale(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        placedRecordSetScale(Get_Rnd(0, 16) + 58, Get_Rnd(25, 75) / 100.0f, 4.0f);
        break;
    default:
        gScreenModeControlStorage.elapsedFrames++;
        break;
    }
}

/* The screen state at a byte offset. kept: the offset is added to the struct address before the array index, which
   decides the emitted address computation. */
static inline ScreenModeControl *screenModeControlByteAt(s32 byteShift)
{
    return (ScreenModeControl *) ((u8 *) &gScreenModeControlStorage + byteShift);
}

/* Places the open messages at their actor, transform or position and draws them, except in photo mode. */
void messageTableUpdate(void)
{
    s32 messageSlot;

    if (!(gOptionWords.flags & OPTION_PHOTO_MODE)) {
        for (messageSlot = 0; messageSlot < MESSAGE_COUNT; messageSlot++) {
            s16 actor = gScreenModeControlStorage.messageTable.messageActor[messageSlot];

            if (actor != -1 && gMovingActorSlots.slots[actor].id != -1) {
                TransformPosition position;

                position = gMovingActorSlots.slots[actor].position;
                position.vector.y += gMovingActorSlots.slots[actor].extent.vector.y;
                textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[messageSlot].step,
                    &position.vector);
            } else {
                s16 transform = screenModeControlByteAt(messageSlot * sizeof(s16))->messageTable.messageTransform[0];

                if (transform != -1) {
                    textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[messageSlot].step,
                        &gTransformPool->slots[transform].position.vector);
                } else if (screenModeControlByteAt(messageSlot * sizeof(MessagePosition))->messageTable.messagePosition[0].vector.w == MESSAGE_POSITION_WORLD) {
                    textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[messageSlot].step,
                        &gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector);
                } else if (screenModeControlByteAt(messageSlot * sizeof(MessagePosition))->messageTable.messagePosition[0].vector.w == MESSAGE_POSITION_SCREEN) {
                    textStepSetPosition(&gScreenModeControlStorage.messageTable.messages[messageSlot].step,
                        &gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector);
                }
            }
            stepStateSetRectFixed(&gScreenModeControlStorage.messageTable.messages[messageSlot].step,
                gScreenModeControlStorage.textX[messageSlot], gScreenModeControlStorage.textY[messageSlot],
                gScreenModeControlStorage.textX[messageSlot] + gScreenModeControlStorage.textWidth[messageSlot],
                gScreenModeControlStorage.textY[messageSlot] + gScreenModeControlStorage.textHeight[messageSlot]);
            textStepUpdateFrame(&gScreenModeControlStorage.messageTable.messages[messageSlot].step);
        }
    }
}

/* Opens a message in a free slot and returns the slot, -1 when there is none. With an actor, a transform, a world or a
   screen position the message follows it. messageFlags: 1 and 2 not sure, 4 centred. */
int messageShow(char *text, s16 messageKind, s16 x, s16 y, s16 actor, s16 transform, Vector4 *world,
                  Vector4 *screen, f32 scale, signed char messageFlags, int color)
{
    s16 messageSlot;

    for (messageSlot = 0; messageSlot < MESSAGE_COUNT; messageSlot++) {
        if (gScreenModeControlStorage.messageTable.messageActive[messageSlot] == 0) {
            break;
        }
    }
    if (messageSlot == MESSAGE_COUNT) {
        return -1;
    }
    if (color == -1) {
        color = 0x6C2F4F5F;
    }
    textStepInitDefaults(&gScreenModeControlStorage.messageTable.messages[messageSlot].step);
    if (messageFlags & 2) {
        blendStateSetModeFlag(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, 1);
    } else {
        blendStateSetModeFlag(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, 0);
    }
    /* kept: the address of the step is taken explicitly; it decides the emitted address computation. */
    (&gScreenModeControlStorage.messageTable.messages[messageSlot].step)->textFlags |= 1;
    if (messageFlags & 1) {
        (&gScreenModeControlStorage.messageTable.messages[messageSlot].step)->textFlags |= 0x300;
    }
    stepStateSetup(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, text, 0);
    textStepSetSortKey(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, scale);
    if (color != -1) {
        textStepSetColourText(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, color);
    }
    if (actor == -1 && transform == -1 && world == 0 && screen == 0) {
        (&gScreenModeControlStorage.messageTable.messages[messageSlot].step)->textFlags |= 2;
    }
    gScreenModeControlStorage.messageTable.messageActor[messageSlot] = -1;
    gScreenModeControlStorage.messageTable.messageTransform[messageSlot] = -1;
    gScreenModeControlStorage.messageTable.messagePosition[messageSlot].components[3] = 0.0f;
    if (actor != -1) {
        gScreenModeControlStorage.messageTable.messageActor[messageSlot] = actor;
        gScreenModeControlStorage.messageTable.messageTransform[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].components[3] = 0.0f;
    }
    if (transform != -1) {
        gScreenModeControlStorage.messageTable.messageActor[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[messageSlot] = transform;
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].components[3] = 0.0f;
    }
    if (world != 0) {
        gScreenModeControlStorage.messageTable.messageActor[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector = *world;
        gScreenModeControlStorage.messageTable.messageTransform[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].components[3] = MESSAGE_POSITION_WORLD;
    }
    if (screen != 0) {
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector = *screen;
        gScreenModeControlStorage.messageTable.messageActor[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].components[3] = MESSAGE_POSITION_SCREEN;
        (&gScreenModeControlStorage.messageTable.messages[messageSlot].step)->textFlags |= 0x400;
    }
    gScreenModeControlStorage.messageTable.messageActive[messageSlot] = 1;
    gScreenModeControlStorage.messageTable.messageKind[messageSlot] = messageKind;
    gScreenModeControlStorage.textX[messageSlot] = x;
    gScreenModeControlStorage.textY[messageSlot] = y;
    textStepGetScaledOffset(&gScreenModeControlStorage.textWidth[messageSlot], &gScreenModeControlStorage.textHeight[messageSlot],
                            &gScreenModeControlStorage.messageTable.messages[messageSlot].step);
    if (messageFlags & MESSAGE_FLAG_CENTRED) {
        gScreenModeControlStorage.textX[messageSlot] = (512.0f - gScreenModeControlStorage.textWidth[messageSlot]) * 0.5f;
    }
    return messageSlot;
}

/* Shows the OV04 text entry (TEXT_ENTRY). A default position of the entry replaces x and y, and its alignment moves
   the message left, up or both by its size. */
int messageShowEntry(s16 entryId, s16 messageKind, s16 x, s16 y, s16 actor, s16 transform,
    Vector4 *world, Vector4 *screen, f32 scale, signed char messageFlags, int color)
{
    s32 textOffset = gTextOffsets[entryId];
    s32 messageSlot;

    if (gTextDefaultX[entryId] >= TEXT_DEFAULT_LIMIT) {
        x = gTextDefaultX[entryId];
    }
    if (gTextDefaultY[entryId] >= TEXT_DEFAULT_LIMIT) {
        y = gTextDefaultY[entryId];
    }
    messageSlot = messageShow(gTextData + textOffset, messageKind, x, y, actor, transform,
        world, screen, scale, messageFlags, color);
    if (gTextDefaultX[entryId] == TEXT_DEFAULT_CENTRED) {
        gScreenModeControlStorage.textX[messageSlot] = (512.0f - gScreenModeControlStorage.textWidth[messageSlot]) * 0.5f;
        return messageSlot;
    }
    switch (gTextAlignments[entryId]) {
    case TEXT_ALIGN_RIGHT:
        gScreenModeControlStorage.textX[messageSlot] -= gScreenModeControlStorage.textWidth[messageSlot];
        break;
    case TEXT_ALIGN_BOTTOM_RIGHT:
        gScreenModeControlStorage.textX[messageSlot] -= gScreenModeControlStorage.textWidth[messageSlot];
        gScreenModeControlStorage.textY[messageSlot] -= gScreenModeControlStorage.textHeight[messageSlot];
        break;
    case TEXT_ALIGN_BOTTOM:
        gScreenModeControlStorage.textY[messageSlot] -= gScreenModeControlStorage.textHeight[messageSlot];
        break;
    }
    return messageSlot;
}

/* Resets one message slot, or all 32 when selection is -1. */
void messageSlotsReset(s16 selection)
{
    s32 selectedFrom;
    s32 selectedTo;
    s32 messageSlot;

    if (selection == -1) {
        selectedFrom = 0;
        selectedTo = MESSAGE_COUNT - 1;
    } else {
        selectedFrom = selection;
        selectedTo = selection;
    }
    for (messageSlot = selectedFrom; messageSlot <= selectedTo; messageSlot++) {
        textStepBeginClose(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, 0);
        gScreenModeControlStorage.messageTable.messageActive[messageSlot] = 0;
    }
}

/* Closes every open message of the kind. */
void messageCloseKind(s16 messageKind)
{
    s32 messageSlot;

    for (messageSlot = 0; messageSlot <= 32; messageSlot++) {
        if (gScreenModeControlStorage.messageTable.messageKind[messageSlot] == messageKind
            && gScreenModeControlStorage.messageTable.messageActive[messageSlot] == 1) {
            textStepBeginClose(&gScreenModeControlStorage.messageTable.messages[messageSlot].step, 0);
            gScreenModeControlStorage.messageTable.messageActive[messageSlot] = 0;
        }
    }
}

/* Returns the first open message of the kind, -1 when there is none. The scan runs to index 32, one past the table. */
s16 messageFindKind(s16 messageKind)
{
    s32 messageSlot;

    for (messageSlot = 0; messageSlot <= 32; messageSlot++) {
        if (gScreenModeControlStorage.messageTable.messageKind[messageSlot] == messageKind
            && gScreenModeControlStorage.messageTable.messageActive[messageSlot] == 1) {
            return messageSlot;
        }
    }
    return -1;
}

/* Clears every message slot: inactive, no actor or transform, position zero. */
void messageTableClear(void)
{
    s32 messageSlot;

    for (messageSlot = 0; messageSlot < MESSAGE_COUNT; messageSlot++) {
        gScreenModeControlStorage.messageTable.messageActive[messageSlot] = 0;
        gScreenModeControlStorage.messageTable.messageActor[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messageTransform[messageSlot] = -1;
        gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector.x =
            gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector.y =
            gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector.z =
            gScreenModeControlStorage.messageTable.messagePosition[messageSlot].vector.w = 0.0f;
    }
}

/* Moves and draws the lines of the message log, except in photo mode. */
void messageLogUpdate(void)
{
    s32 i;
    s16 newestLine;
    s32 rank;
    s32 lowerLine;
    MessageLogLine *line;
    f32 position[2];
    f32 width;
    f32 height;
    f32 fade;
    s16 rowFrame;

    if (gOptionWords.flags & OPTION_PHOTO_MODE) {
        return;
    }
    gScreenModeControlStorage.messageLogX = floatApproach(gScreenModeControlStorage.messageLogX, gScreenModeControlStorage.messageLogTargetX, 8.0f);
    gScreenModeControlStorage.messageLogY = floatApproach(gScreenModeControlStorage.messageLogY, gScreenModeControlStorage.messageLogTargetY, 8.0f);
    gScreenModeControlStorage.messageLogScale = floatApproach(gScreenModeControlStorage.messageLogScale, gScreenModeControlStorage.messageLogTargetScale, 4.0f);
    gScreenModeControlStorage.unk_170 = floatApproach(gScreenModeControlStorage.unk_170, gScreenModeControlStorage.unk_174, 4.0f);
    if (gScreenModeControlStorage.messageLogTimer-- <= 1) {
        gScreenModeControlStorage.messageLogTimer = 0;
        gScreenModeControlStorage.messageLogTargetY = 512.0f;
    }
    for (i = 0; i < MESSAGE_LOG_LINES; i++) {
        line = &gScreenModeControlStorage.messageLog[i];
        if (line->state == -1) {
            continue;
        }
        if (line->rowStep != -1) {
            rowFrame = line->rowStep;
            line->rowStep++;
            line->extent.z = line->extent.w + (line->rowTo - line->extent.w) * rowFrame / line->rowDuration;
            if (rowFrame >= line->rowDuration) {
                line->rowStep = line->rowDuration = -1;
            }
        }
        if (line->scaleStep != -1) {
            line->scaleX = Get_ParaboraValue(1.0f, 1.0f, line->scaleStep, line->scaleDuration, 1.25f);
            line->scaleY = Get_ParaboraValue(1.0f, 1.0f, line->scaleStep, line->scaleDuration, 1.25f);
            if (line->scaleStep++ >= line->scaleDuration) {
                line->scaleStep = line->scaleDuration = -1;
            }
        }
        if (line->extent.z + line->scaleY < 0.0f) {
            line->state = -1;
        }
    }
    newestLine = (gScreenModeControlStorage.messageLogNext + MESSAGE_LOG_LINES - 1) % MESSAGE_LOG_LINES;
    gScreenModeControlStorage.messageLog[newestLine].top = gScreenModeControlStorage.messageLog[newestLine].extent.z - gScreenModeControlStorage.messageLog[newestLine].scaleY;
    for (rank = 1; rank < MESSAGE_LOG_LINES; rank++) {
        i = (gScreenModeControlStorage.messageLogNext - rank + MESSAGE_LOG_LINES - 1) % MESSAGE_LOG_LINES;
        lowerLine = (gScreenModeControlStorage.messageLogNext - rank + MESSAGE_LOG_LINES) % MESSAGE_LOG_LINES;
        line = &gScreenModeControlStorage.messageLog[i];
        line->top = gScreenModeControlStorage.messageLog[lowerLine].top - gScreenModeControlStorage.messageLog[i].scaleY;
    }
    for (i = 0; i < MESSAGE_LOG_LINES; i++) {
        line = &gScreenModeControlStorage.messageLog[i];
        if (line->state == -1) {
            continue;
        }
        if (line->top + line->scaleY <= gScreenModeControlStorage.messageLogScroll) {
            continue;
        }
        if (gScreenModeControlStorage.messageLogScroll + gScreenModeControlStorage.messageLogRows <= line->top) {
            continue;
        }
        position[0] = gScreenModeControlStorage.messageLogX;
        position[1] = gScreenModeControlStorage.messageLogY
            - gScreenModeControlStorage.messageLogRows * gScreenModeControlStorage.messageLogScale * 30.0f * 0.5f
            + line->top * 30.0f * gScreenModeControlStorage.messageLogScale - gScreenModeControlStorage.messageLogScroll;
        width = line->extent.x * line->scaleX * gScreenModeControlStorage.messageLogScale * 0.75f;
        height = line->extent.y * line->scaleY * gScreenModeControlStorage.messageLogScale - 8.0f;
        fade = 1.0f;
        if (line->top + line->scaleY < gScreenModeControlStorage.messageLogScroll + 1.0f) {
            fade = 1.0f - (gScreenModeControlStorage.messageLogScroll + 1.0f - (line->top + line->scaleY));
        }
        textStepSetVisibility(&line->step, fade);
        stepStateSetRectFixed(&line->step, position[0], position[1], position[0] + width, position[1] + height);
        if (gOptionWords.flags & 0x200) {
            if (gOptionWords.flags & 0x400) {
                textStepSetColourText(&line->step, 0x363F3F5F);
            } else {
                textStepSetColourText(&line->step, 0x6C3F3F5F);
            }
            textStepUpdateFrame(&line->step);
        }
    }
}

/* Adds text (up to the first backslash) to the message log and moves the other lines up by one row. */
void messageLogAdd(char *text)
{
    MessageLogLine *line = &gScreenModeControlStorage.messageLog[gScreenModeControlStorage.messageLogNext];
    s16 length = strlen(text) / 2;
    s32 i;
    f32 row;

    if (length <= 0) {
        return;
    }
    strcpy(line->text, text);
    textStepInitDefaults(&line->step);
    line->state = 0;
    blendStateSetModeFlag(&line->step, 0);
    for (i = 0; i < strlen(line->text); i++) {
        if (line->text[i] == '\\') {
            line->text[i] = 0;
            break;
        }
    }
    line->step.textFlags |= 1;
    stepStateSetup(&line->step, line->text, 0);
    textStepSetSortKey(&line->step, 4.0f);
    textStepGetScaledOffset(&line->extent.x, &line->extent.y, &line->step);
    textStepSetColourText(&line->step, 0x6C3F3F5F);
    line->extent.w = 4.0f;
    line->rowTo = 3.0f;
    line->rowStep = 0;
    line->rowDuration = MESSAGE_LOG_ROW_FRAMES;
    line->scaleStep = 0;
    line->scaleDuration = MESSAGE_LOG_SCALE_FRAMES;
    row = 3.0f;
    for (i = 1; i < MESSAGE_LOG_LINES; i++) {
        s32 olderIndex = (gScreenModeControlStorage.messageLogNext - i + MESSAGE_LOG_LINES) % MESSAGE_LOG_LINES;

        if (gScreenModeControlStorage.messageLog[olderIndex].state != -1) {
            row -= 1.0f;
            gScreenModeControlStorage.messageLog[olderIndex].extent.w = gScreenModeControlStorage.messageLog[olderIndex].extent.z;
            gScreenModeControlStorage.messageLog[olderIndex].rowTo = row;
            gScreenModeControlStorage.messageLog[olderIndex].rowStep = 0;
            gScreenModeControlStorage.messageLog[olderIndex].rowDuration = MESSAGE_LOG_ROW_FRAMES;
        }
    }
    messageLogDefaultsSet();
    gScreenModeControlStorage.messageLogNext = (gScreenModeControlStorage.messageLogNext + 1) % MESSAGE_LOG_LINES;
    messageLogUpdate();
}

/* Adds the OV04 text entry entryId to the message log. */
void messageLogAddEntry(s16 entryId) {
    messageLogAdd(TEXT_ENTRY(entryId));
}

/* Gives the message log its resting timer and target position. */
void messageLogDefaultsSet(void)
{
    gScreenModeControlStorage.messageLogTimer = MESSAGE_LOG_TIMER_FRAMES;
    gScreenModeControlStorage.messageLogTargetX = 8.0f;
    gScreenModeControlStorage.messageLogTargetY = 408.0f;
}

/* Empties the message log. */
void messageLogInit(void)
{
    MessageLogLine *line;
    s16 lineIndex;

    gScreenModeControlStorage.unk_170 = 0.0f;
    line = gScreenModeControlStorage.messageLog;
    gScreenModeControlStorage.messageLogX = 512.0f;
    gScreenModeControlStorage.messageLogY = 448.0f;
    gScreenModeControlStorage.messageLogTargetX = 8.0f;
    gScreenModeControlStorage.messageLogTargetY = 408.0f;
    gScreenModeControlStorage.messageLogScale = 3.0f;
    gScreenModeControlStorage.messageLogRows = 4.0f;
    gScreenModeControlStorage.unk_130 = 0;
    gScreenModeControlStorage.messageLogNext = 0;
    gScreenModeControlStorage.messageLogTargetScale = 1.0f;
    gScreenModeControlStorage.unk_174 = 0.0f;
    gScreenModeControlStorage.messageLogScroll = 0.0f;
    for (lineIndex = 0; lineIndex < MESSAGE_LOG_LINES; lineIndex++, line++) {
        line->state = -1;
        line->extent.x = 0.0f;
        line->extent.y = 0.0f;
        line->extent.w = line->rowTo = 0.0f;
        line->rowStep = line->rowDuration = -1;
        line->scaleStep = line->scaleDuration = -1;
        line->scaleX = line->scaleY = 1.0f;
        line->text[0] = 0;
    }
}


/* Zero-initialized storage of OV04 (0xAA9320..0xABD110), in address order. */
ScreenModeControl gScreenModeControlStorage = { 0 };
WorldTable *gWorldTable = 0;
OptionState gOptionWords = { 0 };
CdFileReadSlot xglCdReadFileTable[4] = { 0 };
int *gTextOffsets = 0;
s16 *gTextAlignments = 0;
s16 *gTextDefaultX = 0;
s16 *gTextDefaultY = 0;
unsigned char *gTextData = 0;
void *gLoadedResources[RESOURCE_COUNT] = { 0 };
unsigned char gMinigameSpareBuffer[188] = { 0 };
