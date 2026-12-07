#include "common.h"
#include "main/helpLine.h"
#include "main/keyGuide.h"

void battleHudBenchOpen(void);

typedef int s32;
#include "main/hudPanels.h"

s32 databaseReturnFalse(void);
void databaseNoop(void);
void xglSleep(void);
extern void (*gRenderCallback)(void);

/* Installs battleHudBenchOpen as the pending-step hook and runs it until it returns non-zero,
   calling databaseReturnFalse/databaseNoop and xglSleep between tries. */
void sceneBattleHudBenchRun(void) {
    s32 hookResult;

    gRenderCallback = battleHudBenchOpen;
    do {
        /* kept: the slot is declared void (*)(void) but the hook returns s32 */
        hookResult = ((s32 (*)(void)) gRenderCallback)();
        if (databaseReturnFalse()) {
            databaseNoop();
        }
        xglSleep();
    } while (hookResult == 0);
}

typedef signed char s8;

typedef unsigned char u8;

typedef float f32;

typedef struct SceneWordQuad {
    s32 word0;
    s32 word1;
    s32 word2;
    s32 word3;
} SceneWordQuad;

typedef struct BattleSpoils {
    s32 headWord;                 /* 0x0000, cleared by sceneSystemsInit */
    u8 unmodeled_0004[0xE2C];
    f32 sceneFloatE30;
    f32 sceneFloatE34;
    f32 sceneFloatE38;
    SceneWordQuad quadPair[2];    /* 0xE3C, written by sceneQuadPairSet */
    u8 unmodeled_0E5C[0xF4];
    s32 sceneWordF50;
    s32 counterA;                 /* 0xF54, cleared by sceneStateCountersClear */
    s32 sceneWordF58;
    s32 sceneWordF5C;
    s32 sceneWordF60;
    s32 counterB;                 /* 0xF64, cleared by sceneStateCountersClear */
    u8 unmodeled_0F68[0x04];
    s32 mask;                     /* 0xF6C, set to 0xFFFF by sceneSystemsInit */
    s32 sceneFlags;               /* 0xF70, bit set/clear pairs below */
} BattleSpoils;

typedef struct KeyGuidePairs {
    s32 firstSelector;
    s32 firstTextId;
    s32 secondSelector;
    s32 secondTextId;
} KeyGuidePairs;

extern void (*gGameLoopCallbacks[])(void);
static unsigned char sceneLinkPairBlock[16];
extern unsigned char gHudSceneStorage[];
extern f32 gHudTimer;

#define gSceneState (*(BattleSpoils *) gHudSceneStorage)
#define gKeyGuidePairs (*(KeyGuidePairs *) sceneLinkPairBlock)

void sceneFrameUpdate(void);
void keyGuideClearEntries(void);
void sceneWordBlockReset(void);
void sceneDrawLayers(void);
void sceneFlagsClearSlots(void);
void boostGaugePlanesReset(void);
void boostGaugeGroupsReset(void);
void sceneCellPlaneReset(void);
void sceneSharedModeSet(s8 mode);
void slotSystemReset(void);
void slotLayoutPlaceAll(s32 mode);
void commandListSystemInit(void);
void sceneStateBlockClear(void);
void reticlesInit(void);
void damageMarkerAClear(void);
void damageMarkerBClear(void);
void damageNumbersReset(void);
void actionBannerInit(void);
void hitReadoutInit(s32 mode);
void battleMessageReset(void);
void unitMarkersClear(void);
void analysisPanelReset(void);
void pointerRingInit(void);
void bannerStateClear(void);
void bannerSetPhase(s32 mode);
s32 hudTextLookup(s32 index);
void sineWavesReset(void);

/* Initialises the scene: the key guide pairs (selectors 8 and 4 with the HUD text keys 0x29 and 0x28), the slot, layout, state,
   menu, effect, key guide, sheet, plane, sound and link subsystems, then clears the flags and sets
   gGameLoopCallbacks[0] to sceneDrawLayers. */
void sceneSystemsInit(void)
{
    s32 firstTextId;
    s32 secondTextId;
    commandListSystemInit();
    gKeyGuidePairs.firstSelector = 8;
    firstTextId = hudTextLookup(0x29);
    gKeyGuidePairs.firstTextId = firstTextId;
    gKeyGuidePairs.secondSelector = 4;
    secondTextId = hudTextLookup(0x28);
    gKeyGuidePairs.secondTextId = secondTextId;
    slotSystemReset();
    slotLayoutPlaceAll(0);
    sceneStateBlockClear();
    gSceneState.headWord = 0;
    boostGaugePlanesReset();
    boostGaugeGroupsReset();
    reticlesInit();
    keyGuideReset();
    keyGuideClearEntries();
    keyGuideAddEntry(gKeyGuidePairs.firstSelector, gKeyGuidePairs.firstTextId);
    firstTextId = gKeyGuidePairs.secondSelector;
    keyGuideAddEntry(firstTextId, gKeyGuidePairs.secondTextId);
    keyGuideCommit();
    helpLineReset();
    damageNumbersReset();
    damageMarkerAClear();
    damageMarkerBClear();
    hitReadoutInit(0);
    actionBannerInit();
    unitMarkersClear();
    sceneCellPlaneReset();
    analysisPanelReset();
    battleMessageReset();
    pointerRingInit();
    bannerStateClear();
    bannerSetPhase(0);
    gHudTimer = 0.0f;
    sceneFlagsClearSlots();
    gSceneState.mask = 0xFFFF;
    gSceneState.sceneFlags = 0x4100;
    sceneSharedModeSet(0);
    sineWavesReset();
    sceneFrameUpdate();
    sceneWordBlockReset();
    gGameLoopCallbacks[0] = sceneDrawLayers;
}

/* Clears the scene draw hook gGameLoopCallbacks[0]. */
void sceneHookClear(void) {
    gGameLoopCallbacks[0] = 0;
}

void effectPoolClearTails(void);

/* Runs effectPoolClearTails as the scene hook step. */
void sceneHookRunStep(void) {
    effectPoolClearTails();
}

/* Resets the scene word block at 0xF50..0xF70 to its start-of-scene values. */
void sceneWordBlockReset(void) {
    gSceneState.sceneWordF5C = 1;
    gSceneState.counterB = 0;
    gSceneState.sceneWordF50 = 0;
    gSceneState.sceneWordF60 = 0;
    gSceneState.sceneWordF58 = 0;
    /* kept: the empty do/while(0) is a scheduling barrier; removing it changes the emitted order */
    do {
    } while (0);
    gSceneState.counterA = 0;
}

extern s32 gSceneWordPairFirst[];

/* Returns the word at gSceneWordPairFirst. */
s32 sceneFirstWordGet(void) {
    return gSceneWordPairFirst[0];
}

/* Clears counterA and counterB. */
void sceneStateCountersClear(void)
{
    gSceneState.counterA = 0;
    gSceneState.counterB = 0;
}

extern s32 gSceneSecondWord[];

/* Returns the word at gSceneSecondWord. */
s32 sceneSecondWordGet(void) {
    return gSceneSecondWord[0];
}

s32 counterGetValue(void);
void commandListUpdateModes(void);
void sceneCountersResetAndUpdatePacks(void);

/* When counterGetValue is non-zero, resets both scene counters and updates the pack modes. */
void sceneCountersResetAndUpdatePacks(void) {
    if (counterGetValue() != 0) {
        gSceneState.counterA = 0;
        gSceneState.counterB = 0;
        sceneSlotPairsUpdate(0);
        commandListUpdateModes();
    }
}

void slotLayoutUpdate(s32 slot, s32 value);
void boostPromptRowSet(s32 index, f32 value);
extern f32 gBoostPromptRowMinimum[];
void sceneLevelStep(void);

/* Advances the level counters by one step: the level (sceneWordF50) rises while the
   layout is open, three floats are clamped to 0..128, and the slots take clamped levels. */
void sceneLevelStep(void) {
    BattleSpoils *scene = &gSceneState;
    f32 level;
    f32 levelMinusTwo;
    s32 raise = 0;
    f32 levelScale;

    if (scene->sceneWordF5C != 0) {
        scene->sceneWordF50 += 1;
    }
    scene->counterA += 1;
    if (scene->counterA >= 101) {
        scene->counterA = 100;
    }
    slotLayoutUpdate(scene->sceneWordF50, 0);
    scene->counterB = sceneSlotPairsUpdate(scene->counterA);

    level = (f32) scene->sceneWordF50;
    if (6.0f < level) {
        scene->sceneWordF58 = (s32) ((level - 6.0f) * 19.166666f);
    }
    if (scene->sceneWordF58 >= 129) {
        scene->sceneWordF58 = 128;
        raise = 1;
    }

    levelScale = 19.166666f;
    scene->sceneFloatE30 = level * levelScale;
    if (128.0f < scene->sceneFloatE30) {
        scene->sceneFloatE30 = 128.0f;
    }
    if (scene->sceneFloatE30 < 0.0f) {
        scene->sceneFloatE30 = 0.0f;
    }
    levelMinusTwo = level - 2.0f;
    scene->sceneFloatE34 = levelMinusTwo * levelScale;
    if (128.0f < scene->sceneFloatE34) {
        scene->sceneFloatE34 = 128.0f;
    }
    if (scene->sceneFloatE34 < 0.0f) {
        scene->sceneFloatE34 = 0.0f;
    }
    scene->sceneFloatE38 = (level - 4.0f) * levelScale;
    if (128.0f < scene->sceneFloatE38) {
        scene->sceneFloatE38 = 128.0f;
    }
    if (scene->sceneFloatE38 < 0.0f) {
        scene->sceneFloatE38 = 0.0f;
    }

    boostPromptRowSet(0, gBoostPromptRowMinimum[0] - levelMinusTwo * 10.0f);
    boostPromptRowSet(1, gBoostPromptRowMinimum[0] - ((f32) scene->sceneWordF50 - 4.0f) * 10.0f);
    boostPromptRowSet(2, gBoostPromptRowMinimum[0] - ((f32) scene->sceneWordF50 - 6.0f) * 10.0f);

    if (raise != 0) {
        if (128.0f <= scene->sceneFloatE38) {
            scene->sceneWordF5C = 0;
            scene->sceneWordF60 = 1;
        }
    }
}

void boostGaugeAnimate(void);
void boostGaugeBarsUpdate(void);
void sceneCellPlaneFollow(void);
void slotPulseUpdate(s32 mode);
void sceneSlotPairUpdate(s32 mode);
void reticlesTick(void);
void damageMarkerATick(void);
void damageMarkerBTick(void);
void damageNumbersStep(s32 mode);
void actionBannerFadeUpdate(void);
void hitReadoutUpdate(void);
void battleMessageStep(void);
void unitMarkersStep(void);
void analysisPanelStep(void);
void pointerRingStep(void);
void bannerSlideUpdate(void);
void sineWavesAdvance(void);

/* Advances the scene timer (wrapping at 2*pi) and runs the per-frame update chain. */
void sceneFrameUpdate(void) {
    f32 timer;

    timer = gHudTimer + 0.2f;
    if (6.2831855f < timer) {
        gHudTimer = 0.0f;
    } else {
        gHudTimer = timer;
    }
    sineWavesAdvance();
    sceneLevelStep();
    commandListUpdateModes();
    reticlesTick();
    slotPulseUpdate(0);
    sceneSlotPairUpdate(0);
    boostGaugeAnimate();
    boostGaugeBarsUpdate();
    actionBannerFadeUpdate();
    damageNumbersStep(1);
    damageMarkerATick();
    hitReadoutUpdate();
    damageMarkerBTick();
    unitMarkersStep();
    sceneCellPlaneFollow();
    analysisPanelStep();
    battleMessageStep();
    keyGuideUpdate();
    helpLineSetText(commandListCurrentValue());
    helpLineUpdate();
    bannerSlideUpdate();
    pointerRingStep();
    sceneCountersResetAndUpdatePacks();
}

void xglFontBindAtlas(void);
void xglFontFlush(void);
void hudSheetFrameDraw(void);
void hudKeyGuideDraw(s32 value);
s32 xglFontGetAlphaScale(void);
void xglFontSetAlphaScale(s32 alphaScale);
void slotSetWordA(s32 slot, s32 value);
s32 slotGetWordA(s32 slot);
void sceneDispatchGroupUpdate(void);
void wavePlaneDraw(void);
void boostGaugeDraw(void);
void effectPoolPlanePass(void);
void targetPanelDraw(s32 mode);
void reticlesClearActors(void);
void commandListTickModeBOff(void);
void hudSlotPanelsDraw(s32 mode);
void boostPromptDraw(void);
void breakGlowDraw(s32 slot);
void commandListModeBDraw(void);
void sceneCellUpdateIfEnabled(void);
void actionBannerDraw(void);
void damageMarkerATexts(void);
void damageNumbersDraw(void);
void damageMarkerBTexts(void);
void hitReadoutDraw(void);
void unitMarkersDraw(void);
void analysisPanelDraw(s32 mode);
void battleMessageDraw(void);
void pointerRingDraw(void);
void bannerDraw(void);
void sceneHookRunStep(void);

/* Runs the per-frame scene layers; most are gated by a sceneFlags bit and a non-zero mask. */
void sceneDrawLayers(void) {
    xglFontBindAtlas();
    if ((gSceneState.sceneFlags & 0x200) != 0 && gSceneState.mask != 0) {
        slotSetWordA(0, 1);
    } else {
        slotSetWordA(0, 0);
    }
    if ((gSceneState.sceneFlags & 0x400) != 0 && gSceneState.mask != 0) {
        slotSetWordA(1, 1);
    } else {
        slotSetWordA(1, 0);
    }
    if ((gSceneState.sceneFlags & 0x800) != 0 && gSceneState.mask != 0) {
        slotSetWordA(2, 1);
    } else {
        slotSetWordA(2, 0);
    }
    if ((gSceneState.sceneFlags & 0x1000) != 0 && gSceneState.mask != 0) {
        slotSetWordA(3, 1);
    } else {
        slotSetWordA(3, 0);
    }
    xglFontBindAtlas();
    if ((gSceneState.sceneFlags & 0x8) != 0 && gSceneState.mask != 0) {
        sceneDispatchGroupUpdate();
        wavePlaneDraw();
    }
    if ((gSceneState.sceneFlags & 0x20) != 0 && gSceneState.mask != 0) {
        boostGaugeDraw();
    }
    if ((gSceneState.sceneFlags & 0x40) != 0 && gSceneState.mask != 0) {
        effectPoolPlanePass();
        targetPanelDraw(0);
    } else {
        reticlesClearActors();
    }
    if ((gSceneState.sceneFlags & 0x1) != 0 && gSceneState.mask != 0) {
        commandListTickModeBOff();
    }
    hudSlotPanelsDraw(0);
    if ((gSceneState.sceneFlags & 0x2000) != 0 && gSceneState.mask != 0) {
        boostPromptDraw();
    }
    if (slotGetWordA(0) != 0) {
        breakGlowDraw(0);
    }
    if (slotGetWordA(1) != 0) {
        breakGlowDraw(1);
    }
    if (slotGetWordA(2) != 0) {
        breakGlowDraw(2);
    }
    if (slotGetWordA(3) != 0) {
        breakGlowDraw(3);
    }
    if ((gSceneState.sceneFlags & 0x2) != 0 && gSceneState.mask != 0) {
        commandListModeBDraw();
        hudSheetFrameDraw();
    } else if ((gSceneState.sceneFlags & 0x1) != 0 && gSceneState.mask != 0) {
        sceneCellUpdateIfEnabled();
    }
    if ((gSceneState.sceneFlags & 0x4000) != 0 && gSceneState.mask != 0) {
        actionBannerDraw();
    }
    if ((gSceneState.sceneFlags & 0x100) != 0 && gSceneState.mask != 0) {
        damageMarkerATexts();
        damageNumbersDraw();
        damageMarkerBTexts();
    }
    hitReadoutDraw();
    if ((gSceneState.sceneFlags & 0x10) != 0 && gSceneState.mask != 0) {
        s32 savedAlpha = xglFontGetAlphaScale();
        xglFontSetAlphaScale((u8) gSceneState.sceneWordF58);
        hudKeyGuideDraw(0xB);
        xglFontSetAlphaScale(savedAlpha & 0xFF);
    }
    if ((gSceneState.sceneFlags & 0x80) != 0 && gSceneState.mask != 0) {
        hudSheetFrameDraw();
    }
    unitMarkersDraw();
    analysisPanelDraw(0);
    battleMessageDraw();
    pointerRingDraw();
    bannerDraw();
    sceneHookRunStep();
    xglFontFlush();
}

extern s32 sceneMaskBits[];

/* Sets sceneMaskBits[0] to 0xFFFF when maskOn is non-zero, to 0 otherwise. */
void sceneMaskSet(s32 maskOn) {
    if (maskOn != 0) {
        sceneMaskBits[0] = 0xFFFF;
        return;
    }
    sceneMaskBits[0] = 0;
}

s32 commandListGetCurrentField(void);

/* Returns the current pack field from commandListGetCurrentField. */
s32 sceneStateTick(void) {
    return commandListGetCurrentField();
}

typedef struct PackQuad {
    s32 w0;
    s32 w4;
    s32 w8;
    s32 w12;
} PackQuad;

typedef struct PackCall {
    s32 w0;
    s32 w4;
    s32 w8;
    u8 unmodeled_0C[4];
    s32 w16;
    s32 index;
} PackCall;

void commandListClearPendingFlag(void);
void commandListModeAAppendEntry(PackCall *call);

/* Calls commandListModeAAppendEntry for each PackQuad record, passing a PackCall built from it. */
void mrPackModeAAppendRecords(PackQuad *records, s32 count) {
    PackCall call;
    s32 i;

    commandListClearPendingFlag();
    for (i = 0; i < count; i++) {
        call.index = i;
        call.w0 = records[i].w0;
        call.w4 = records[i].w4;
        call.w8 = records[i].w8;
        call.w16 = records[i].w12;
        commandListModeAAppendEntry(&call);
    }
}

void njPlanePendingSet(s32 plane);
void commandListArmModeB(void);

/* Opens a B command list: sets HUD flag 0x2; modes 2..5 and 7 pick a plane through njPlanePendingSet and call commandListArmModeB, modes 1 and 6 only set the flag. */
void hudCommandListOpen(s32 mode) {
    gSceneState.sceneFlags |= 2;
    switch (mode - 1) {
    case 0:
    case 5:
        break;
    case 1:
        njPlanePendingSet(4);
        commandListArmModeB();
        return;
    case 2:
        njPlanePendingSet(3);
        commandListArmModeB();
        return;
    case 4:
        njPlanePendingSet(2);
        commandListArmModeB();
        return;
    case 3:
        njPlanePendingSet(6);
        commandListArmModeB();
        return;
    case 6:
        njPlanePendingSet(5);
        commandListArmModeB();
        break;
    }
}

void commandListArmModeA(void);

/* Clears scene flag 0x2 and arms pack mode A through commandListArmModeA. */
void hudCommandListClose(void)
{
    gSceneState.sceneFlags &= 0xFFFD;
    commandListArmModeA();
}

typedef struct PackLatchRecord {
    void *w0;
    s32 w4;
    s32 w8;
    void *w12;
} PackLatchRecord;

typedef struct PackCallLatch {
    void *w0;
    s32 w4;
    s32 w8;
    s32 statusLatch;
    void *w16;
    s32 index;
} PackCallLatch;

void commandListClearStatusLatch(void);
void commandListModeBAppendEntry(void *call);

/* Calls commandListModeBAppendEntry for each record, passing a PackCallLatch built from it with a cleared status latch. */
void mrPackModeBAppendLatchRecords(PackLatchRecord *records, s32 count) {
    PackCallLatch call;
    s32 i;

    commandListClearStatusLatch();
    for (i = 0; i < count; i++) {
        call.index = i;
        call.w0 = records[i].w0;
        call.w4 = records[i].w4;
        call.w8 = records[i].w8;
        call.w16 = records[i].w12;
        call.statusLatch = 0;
        commandListModeBAppendEntry(&call);
    }
}

typedef struct PackRecord5 {
    void *w0;
    s32 w4;
    s32 w8;
    s32 w12;
    void *w16;
} PackRecord5;

typedef struct PackCallWide {
    void *w0;
    s32 w4;
    s32 w8;
    s32 w12;
    void *w16;
    s32 index;
} PackCallWide;

/* Calls commandListModeBAppendEntry for each PackRecord5, passing a PackCallWide built from it. */
void mrPackModeBAppendWideRecords(PackRecord5 *records, s32 count) {
    PackCallWide call;
    s32 i;

    commandListClearStatusLatch();
    for (i = 0; i < count; i++) {
        call.index = i;
        call.w0 = records[i].w0;
        call.w4 = records[i].w4;
        call.w8 = records[i].w8;
        call.w12 = records[i].w12;
        call.w16 = records[i].w16;
        commandListModeBAppendEntry(&call);
    }
}

void commandListClearStates(void);

/* Clears the pack state blocks through commandListClearStates. */
void sceneStateBlocksClear(void) {
    commandListClearStates();
}

void commandListTickStateA(void);

/* Ticks pack state A through commandListTickStateA. */
void sceneStateRelease(void) {
    commandListTickStateA();
}

void commandListStepCurrent(void);

/* Steps the current pack state through commandListStepCurrent. */
void sceneStateDispatch(void) {
    commandListStepCurrent();
}

void commandListUpdateByState(void);
void commandListCheckCurrentEntry(void);
void commandListRefreshModeB(void);
void commandListUpdateModeB(void);
void commandListFinishCurrent(void);
void commandListFlushCurrent(void);

/* Dispatches the pack update for mode 1..6. */
void mrPackDispatchMode(s32 mode) {
    switch (mode) {
    case 1:
        commandListUpdateByState();
        return;
    case 2:
        commandListCheckCurrentEntry();
        return;
    case 4:
        commandListRefreshModeB();
        return;
    case 3:
        commandListUpdateModeB();
        return;
    case 5:
        commandListFinishCurrent();
        return;
    case 6:
        commandListFlushCurrent();
        break;
    }
}

typedef struct SlotTail {
    s32 field2C;
    s32 field30;
} SlotTail;

typedef struct SlotParam {
    s32 field00;
    s32 field04;
    s32 field08;
    s32 field0C;
    s32 field10;
    s32 field14;
    s32 field18;
    s32 field1C;
    s32 field20;
    s32 field24;
    s32 field28;
    SlotTail tail;
} SlotParam;

void slotSetWordB(s32 slot, s32 value);
void slotSetPairA(s32 slot, s32 a, s32 b);
void slotSetCounterPairs(s32 slot, s32 a, s32 b);
void slotSetPairB(s32 slot, s32 a, s32 b);
void slotSetWordE(s32 slot, s32 value);
void slotSetWordH(s32 slot, s32 value);
void slotSetWordMaskedF(s32 slot, s32 value);
void slotSetWordG(s32 slot, s32 value);
void slotSetStyleBytes(s32 slot, SlotTail *tail);
void reservePanelSetName(s32 slot, s32 value);
void reservePanelSetHp(s32 slot, s32 a, s32 b);
void reservePanelSetEp(s32 slot, s32 a, s32 b);
void reservePanelSetBreak(s32 slot, s32 a, s32 b);

/* Copies the parameter record and passes its fields to the setters of slot slotIndex: 1..3 and 5 set scene slots 0..3,
   6..9 set the draw tables of slots 0..3. */
void sceneSlotParamApply(s32 slotIndex, SlotParam *params) {
    SlotParam slotParams;
    SlotParam *record;

    slotParams = *params;
    record = &slotParams;
    switch (slotIndex) {
    case 1:
        slotSetWordB(0, record->field00);
        slotSetPairA(0, record->field04, record->field08);
        slotSetCounterPairs(0, record->field0C, record->field10);
        slotSetPairB(0, record->field14, record->field18);
        slotSetWordE(0, record->field1C);
        slotSetWordMaskedF(0, record->field24);
        slotSetWordG(0, record->field28);
        slotSetStyleBytes(0, &record->tail);
        slotSetWordH(0, record->field20);
        break;
    case 2:
        slotSetWordB(1, record->field00);
        slotSetPairA(1, record->field04, record->field08);
        slotSetCounterPairs(1, record->field0C, record->field10);
        slotSetPairB(1, record->field14, record->field18);
        slotSetWordE(1, record->field1C);
        slotSetWordMaskedF(1, record->field24);
        slotSetWordG(1, record->field28);
        slotSetStyleBytes(1, &record->tail);
        slotSetWordH(1, record->field20);
        break;
    case 3:
        slotSetWordB(2, record->field00);
        slotSetPairA(2, record->field04, record->field08);
        slotSetCounterPairs(2, record->field0C, record->field10);
        slotSetPairB(2, record->field14, record->field18);
        slotSetWordE(2, record->field1C);
        slotSetWordMaskedF(2, record->field24);
        slotSetWordG(2, record->field28);
        slotSetStyleBytes(2, &record->tail);
        slotSetWordH(2, record->field20);
        break;
    case 5:
        slotSetWordB(3, record->field00);
        slotSetPairA(3, record->field04, record->field08);
        slotSetCounterPairs(3, record->field0C, record->field10);
        slotSetPairB(3, record->field14, record->field18);
        slotSetWordE(3, record->field1C);
        slotSetWordMaskedF(3, record->field24);
        slotSetWordG(3, record->field28);
        slotSetStyleBytes(3, &record->tail);
        slotSetWordH(3, record->field20);
        break;
    case 6:
        reservePanelSetName(0, record->field00);
        reservePanelSetHp(0, record->field04, record->field08);
        reservePanelSetEp(0, record->field0C, record->field10);
        reservePanelSetBreak(0, record->field14, record->field18);
        break;
    case 7:
        reservePanelSetName(1, record->field00);
        reservePanelSetHp(1, record->field04, record->field08);
        reservePanelSetEp(1, record->field0C, record->field10);
        reservePanelSetBreak(1, record->field14, record->field18);
        break;
    case 8:
        reservePanelSetName(2, record->field00);
        reservePanelSetHp(2, record->field04, record->field08);
        reservePanelSetEp(2, record->field0C, record->field10);
        reservePanelSetBreak(2, record->field14, record->field18);
        break;
    case 9:
        reservePanelSetName(3, record->field00);
        reservePanelSetHp(3, record->field04, record->field08);
        reservePanelSetEp(3, record->field0C, record->field10);
        reservePanelSetBreak(3, record->field14, record->field18);
        break;
    }
}

void targetPanelSetInfoLevel(s8 value);

/* Passes infoLevel to targetPanelSetInfoLevel. */
void sceneDataByteSet(s8 infoLevel) {
    targetPanelSetInfoLevel(infoLevel);
}

void slotSetDisplayModeAll(s8 value);

/* Passes displayMode to slotSetDisplayModeAll. */
void sceneCellBytesSet(s8 displayMode) {
    slotSetDisplayModeAll(displayMode);
}

void counterSet(s32 value);

/* Passes counterAmount to counterSet, clamped to 0 when it is negative. */
void counterSetNonNegative(s32 counterAmount) {
    counterSet((counterAmount < 0) ? 0 : counterAmount);
}

/* Opens or closes the boost prompts: sets or clears flag 0x2000 and stores bitOn in headWord. */
void hudBoostPromptsSetOpen(s32 bitOn) {
    if (bitOn != 0) {
        gSceneState.sceneFlags |= 0x2000;
    } else {
        gSceneState.sceneFlags &= 0xDFFF;
    }
    gSceneState.headWord = bitOn;
}

/* Sets or clears flag 0x1: the command menu of a unit is open. */
void hudCommandMenuSetOpen(s32 bitOn) {
    if (bitOn != 0) {
        gSceneState.sceneFlags |= 0x1;
        return;
    }
    gSceneState.sceneFlags &= 0xFFFE;
}



/* Shows or hides party panel 1..3: sets or clears the 0x200/0x400/0x800 flag for mode 1..3; mode 4 sets or clears all three. */
void hudPartyPanelSetVisible(s32 mode, s32 bitOn) {
    if (mode == 4) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0xE00;
            return;
        }
        gSceneState.sceneFlags &= 0xF1FF;
        return;
    }
    if (mode == 1) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0x200;
            return;
        }
        gSceneState.sceneFlags &= 0xFDFF;
        return;
    }
    if (mode == 2) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0x400;
            return;
        }
        gSceneState.sceneFlags &= 0xFBFF;
        return;
    }
    if (mode == 3) {
        if (bitOn != 0) {
            gSceneState.sceneFlags |= 0x800;
            return;
        }
        gSceneState.sceneFlags &= 0xF7FF;
    }
}

/* Sets or clears scene flag 0x1000 from bitOn. */
void hudTargetPanelSetVisible(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x1000;
        return;
    }
    gSceneState.sceneFlags &= 0xEFFF;
}

/* Sets or clears scene flag 0x8 from bitOn. */
void hudTurnLaneSetVisible(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 8;
        return;
    }
    gSceneState.sceneFlags &= 0xFFF7;
}

/* Sets or clears scene flag 0x10 from bitOn. */
void hudFadingTextSetVisible(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x10;
        return;
    }
    gSceneState.sceneFlags &= 0xFFEF;
}

/* Sets or clears scene flag 0x20 from bitOn. */
void hudBoostGaugesSetVisible(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x20;
        return;
    }
    gSceneState.sceneFlags &= 0xFFDF;
}

void reticleAssignActor(s32 enable);

/* Sets or clears scene flag 0x40 from bitOn; clearing it also calls reticleAssignActor. */
void hudReticlesSetVisible(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x40;
        return;
    }
    gSceneState.sceneFlags &= 0xFFBF;
    reticleAssignActor(bitOn);
}

/* Sets or clears scene flag 0x80 from bitOn. */
void hudQueuedTextSetVisible(s32 bitOn)
{
    if (bitOn != 0)
    {
        gSceneState.sceneFlags |= 0x80;
        return;
    }
    gSceneState.sceneFlags &= 0xFF7F;
}

/* Shows or hides the damage markers: sets or clears flag 0x100; clearing it also runs damageNumbersReset. */
void hudDamageMarkersSetVisible(s32 bitOn) {
    if (bitOn != 0) {
        gSceneState.sceneFlags |= 0x100;
        return;
    }
    gSceneState.sceneFlags &= 0xFEFF;
    damageNumbersReset();
}

void slotUsedFlagSet(s32 index, s32 value);

/* Sets the slot-used flag of slotNumber. */
void sceneIndexFlagSet(s32 slotNumber) {
    slotUsedFlagSet(slotNumber, 1);
}

void sceneRecordFlagWordSet(s32 index, s32 value);

/* Sets the record flag word of recordNumber to 1. */
void sceneRecordFlagSet(s32 recordNumber) {
    sceneRecordFlagWordSet(recordNumber, 1);
}

/* Clears the 32 slot-used flags and the two record flag words. */
void sceneFlagsClearSlots(void) {
    s32 i;

    for (i = 0; i < 32; i++) {
        slotUsedFlagSet(i, 0);
    }
    sceneRecordFlagWordSet(0, 0);
    sceneRecordFlagWordSet(1, 0);
}

void turnLaneIsOpening(void);

/* Polls the status flag through turnLaneIsOpening. */
void scenePollStatus(void) {
    turnLaneIsOpening();
}

/* Copies a SceneWordQuad from source into quadPair[0] (mode 0) or quadPair[1] (mode 1). */
void sceneQuadPairSet(s32 mode, SceneWordQuad *source) {
    SceneWordQuad sourceQuad;

    sourceQuad = *source;
    if (mode == 0) {
        gSceneState.quadPair[0].word0 = sourceQuad.word0;
        gSceneState.quadPair[0].word1 = sourceQuad.word1;
        gSceneState.quadPair[0].word2 = sourceQuad.word2;
        gSceneState.quadPair[0].word3 = sourceQuad.word3;
    } else if (mode == 1) {
        gSceneState.quadPair[1].word0 = sourceQuad.word0;
        gSceneState.quadPair[1].word1 = sourceQuad.word1;
        gSceneState.quadPair[1].word2 = sourceQuad.word2;
        gSceneState.quadPair[1].word3 = sourceQuad.word3;
    }
}

/* The HUD scene block. This file reads it as BattleSpoils up to 0xF74, although the object is declared 0xE60 bytes here
   (the symbol continues into the next object); boostGauge.c reads it as the slot menu state with its plane records
   and level table inside. */
unsigned char gHudSceneStorage[0xE60];

const s32 gBoostSparkOffsets[18] = {
    -2, 0, -1, -1,
    0, -2, 1, -1,
    2, 0, 1, 1,
    0, 2, -1, 1,
    0, 0,
};