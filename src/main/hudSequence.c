#include "common.h"
#include "main/helpLine.h"
#include "main/keyGuide.h"
#include "main/hudPanels.h"

typedef struct MainGlobals {
    unsigned char unk_0000[0x5044];
    int sequenceEnable;
    int sequenceFlags;
    int counterValue;
    float counterBoxX;
    float counterBoxY;
    int counterBoxFade;
    int slideInActive;
    int slideInDone;
    int running;
    int listSlideResult;
    int slideInFrames;
    int listSlideFrames;
    int textAlpha;
} MainGlobals;

extern MainGlobals gMainGlobals[];

typedef struct SceneLinkCache {
    int unk_00;
    int sceneEntryFirst;
    int unk_08;
    int sceneEntrySecond;
} SceneLinkCache;

extern SceneLinkCache gSceneLinkCache;
extern int gLayoutPointTable[32];
extern float gEsEnGaugePhase;
void commandListSystemInit(void);
int hudTextLookup(int id);
void slotSystemReset(void);
void slotLayoutPlaceAll(int value);
void esEnGaugeInit(void);
void reticlesInit(void);
void sceneStateBlockClear(void);
void keyGuideClearEntries(void);
void helpLineReset(void);
void damageNumbersReset(void);
void damageMarkerAClear(void);
void hitReadoutInit(int value);
void actionBannerInit(void);
void unitMarkersClear(void);
void analysisPanelReset(void);
void battleMessageReset(void);
void pointerRingInit(void);
void bannerStateClear(void);
void bannerSetPhase(int value);
void sceneSharedModeSet(int value);
void sineWavesReset(void);
void mainFrameUpdate(void);
void sceneDispatchFrame(void);
extern int gGameLoopCallbacks[];

/* Scene setup: clears the slot, effect, sound, sheet and cursor state, then installs sceneDispatchFrame as the frame callback. */
void sceneEnter(void) {
    SceneLinkCache *links = &gSceneLinkCache;
    MainGlobals *mainGlobals = gMainGlobals;
    int keyGuideValue;

    /* kept: the stored 4 comes from a local; a literal changes the emitted code. */
    keyGuideValue = 4;
    commandListSystemInit();
    links->unk_00 = 8;
    links->sceneEntryFirst = hudTextLookup(42);
    links->unk_08 = keyGuideValue;
    links->sceneEntrySecond = hudTextLookup(40);
    slotSystemReset();
    slotLayoutPlaceAll(1);
    esEnGaugeInit();
    reticlesInit();
    sceneStateBlockClear();
    mainGlobals->counterValue = 0;
    keyGuideReset();
    keyGuideClearEntries();
    keyGuideAddEntry(links->unk_08, links->sceneEntrySecond);
    keyGuideCommit();
    helpLineReset();
    damageNumbersReset();
    damageMarkerAClear();
    hitReadoutInit(1);
    actionBannerInit();
    unitMarkersClear();
    analysisPanelReset();
    battleMessageReset();
    pointerRingInit();
    bannerStateClear();
    bannerSetPhase(1);
    mainGlobals->sequenceEnable = 0xffff;
    mainGlobals->sequenceFlags = 0;
    sceneSharedModeSet(1);
    gEsEnGaugePhase = 0.0f;
    sineWavesReset();
    mainGlobals->slideInFrames = 0;
    mainGlobals->listSlideFrames = 0;
    mainGlobals->slideInActive = 0;
    mainGlobals->slideInDone = 0;
    mainGlobals->running = 0;
    mainGlobals->listSlideResult = 0;
    mainGlobals->textAlpha = 0;
    sineWavesReset();
    mainFrameUpdate();
    gGameLoopCallbacks[0] = (int) sceneDispatchFrame;
}

typedef float f32;

/* Clears game loop callback slot 0, the sceneEnter frame hook (sceneDispatchFrame). */
void mainCallbackHookClear(void) {
    gGameLoopCallbacks[0] = 0;
}

int effectPoolClearTails();

/* Clears the effect pool tails through effectPoolClearTails. */
void effectPoolTailsClearAll(void) {
    effectPoolClearTails();
}

/* Counter box reset: clears the counter box fade, hold, index and sequence counter B, makes the cursor active and parks it at table entries 28 and 29. */
void counterBoxReset(void) {
    volatile MainGlobals *cursorState = gMainGlobals;
    f32 startX = gLayoutPointTable[28];
    f32 startY = gLayoutPointTable[29];

    cursorState->counterBoxFade = 0;
    cursorState->slideInActive = 1;
    cursorState->slideInFrames = 0;
    gMainGlobals->counterBoxX = startX;
    gMainGlobals->counterBoxY = startY;
    /* kept: the empty do-while separates the two store groups; it decides the emitted order. */
    do {
    } while (0);
    gMainGlobals->listSlideFrames = 0;
    gMainGlobals->slideInDone = 0;
}

/* Starts the main sequence: sets running, sets sequence flag bit 0x0001 and clears both sequence reset counters. */
void mainSequenceStart(void)
{
    MainGlobals *globals = gMainGlobals;
    int nextSequenceFlags;

    globals->running = 1;
    nextSequenceFlags = globals->sequenceFlags | 1;
    globals->sequenceFlags = nextSequenceFlags;
    globals->listSlideResult = 0;
    globals->listSlideFrames = 0;
}

static int sSequenceStatusWordsA[2];

/* Returns status word A, the first entry of sSequenceStatusWordsA. */
int mainGetStatusA(void) {
    return sSequenceStatusWordsA[0];
}

static int sSequenceGateWordsB[6];

/* Returns status word B, the first entry of sSequenceGateWordsB. */
int mainGetStatusB(void) {
    return sSequenceGateWordsB[0];
}


typedef struct FloatPair {
    f32 lo;
    f32 hi;
} FloatPair;

int sceneSlotPairsUpdate(int value);
void slotLayoutUpdate(int value, int flag);
void recordWordSet(int value);
void esEnGaugeSetOrigin(FloatPair range);

/* Per-frame counter box update (counterBoxX/Y position, counterBoxFade alpha): advances the hold and sequence counters, moves the slot layout and the record word, and sets the cursor position, mode and alpha scale from the table entries 0, 28 and 29. */
void counterBoxFrameUpdate(void) {
    MainGlobals *globals = gMainGlobals;
    int *positionTable;
    FloatPair cursorRange;
    int cursorRecordValue;
    f32 xPosition;
    f32 rightEdgeX;
    f32 scaleFactor;
    f32 holdValue;
    f32 holdOffset;
    f32 positionStep;
    f32 alphaOffset;
    int scaleCap;

    if (globals->slideInActive != 0) {
        globals->slideInFrames++;
    }
    if (globals->running != 0) {
        globals->listSlideFrames++;
    }
    if (globals->listSlideFrames >= 101) {
        globals->listSlideFrames = 100;
    }
    holdOffset = 6.0f;
    slotLayoutUpdate(globals->slideInFrames, 1);
    positionStep = 10.0f;
    globals->listSlideResult = sceneSlotPairsUpdate(globals->listSlideFrames);

    positionTable = gLayoutPointTable;
    cursorRange.hi = (f32) positionTable[1];
    xPosition = (f32) positionTable[0] + ((f32) globals->listSlideFrames - holdOffset) * positionStep;
    cursorRange.lo = xPosition;
    if ((f32) positionTable[0] < xPosition) {
        cursorRange.lo = (f32) positionTable[0];
    }
    esEnGaugeSetOrigin(cursorRange);

    scaleCap = 128;
    alphaOffset = 4.0f;
    cursorRecordValue = (int) (((f32) globals->listSlideFrames - alphaOffset) * 19.166666f);
    scaleFactor = 19.166666f;
    if (cursorRecordValue >= 129) {
        cursorRecordValue = scaleCap;
    }
    if (cursorRecordValue < 0) {
        cursorRecordValue = 0;
    }
    recordWordSet(cursorRecordValue);

    rightEdgeX = (f32) positionTable[28];
    holdValue = (f32) globals->slideInFrames;
    globals->counterBoxY = (f32) positionTable[29];
    xPosition = rightEdgeX - (holdValue - holdOffset) * positionStep;
    globals->counterBoxX = xPosition;
    if (xPosition < rightEdgeX) {
        globals->counterBoxX = rightEdgeX;
    }

    globals->counterBoxFade = (int) ((holdValue - alphaOffset) * scaleFactor);
    if (globals->counterBoxFade >= 129) {
        globals->counterBoxFade = scaleCap;
    }
    if (globals->counterBoxFade < 0) {
        globals->counterBoxFade = 0;
    }

    if (holdOffset < holdValue) {
        globals->textAlpha = (int) ((holdValue - holdOffset) * scaleFactor);
    }
    if (globals->textAlpha >= 129) {
        globals->textAlpha = scaleCap;
    }

    if (cursorRecordValue >= 128 && globals->textAlpha >= 128 && globals->counterBoxFade >= 128) {
        globals->slideInActive = 0;
        globals->slideInDone = 1;
    }
}

extern f32 gEsEnGaugePhase;
int slotPulseUpdate(int);
int commandListUpdateModes();
int sceneSlotPairUpdate(int);
int reticlesTick();
int damageMarkerATick();
int damageNumbersStep(int);
int actionBannerFadeUpdate();
int hitReadoutUpdate();
int battleMessageStep();
int unitMarkersStep();
int analysisPanelStep();
int pointerRingStep();
int bannerSlideUpdate();
int sineWavesAdvance();
void counterBoxFrameUpdate(void);
int esEnGaugeUpdateSpans();

/* Per-frame update: advances the plane ring sine phase (wraps to 0 past 2*PI, 6.2831855f), then steps the wave, cursor, pack, effect, plane, sheet and sound subsystems. */
void mainFrameUpdate(void) {
    f32 advancedSinePhase;

    advancedSinePhase = gEsEnGaugePhase + 0.2f;
    if (6.2831855f < advancedSinePhase) {
        gEsEnGaugePhase = 0.0f;
    } else {
        gEsEnGaugePhase = advancedSinePhase;
    }
    sineWavesAdvance();
    counterBoxFrameUpdate();
    commandListUpdateModes();
    reticlesTick();
    slotPulseUpdate(1);
    esEnGaugeUpdateSpans();
    sceneSlotPairUpdate(1);
    helpLineSetText(commandListCurrentValue());
    helpLineUpdate();
    damageNumbersStep(0);
    damageMarkerATick();
    hitReadoutUpdate();
    unitMarkersStep();
    actionBannerFadeUpdate();
    analysisPanelStep();
    battleMessageStep();
    keyGuideUpdate();
    bannerSlideUpdate();
    pointerRingStep();
}

void xglFontFlush(void);
void xglFontSetAlphaScale(s32 alphaScale);
int xglFontGetAlphaScale(void);
void xglFontBindAtlas(void);
void slotSetWordA(int slot, int value);
void hudSlotPanelsDraw(int value);
void targetPanelDraw(int value);
void commandListTickModeBOff(void);
void commandListTickModeB(void);
void sceneDispatchGroupUpdate(void);
void effectPoolPlanePass(void);
void reticlesClearActors(void);
void damageMarkerATexts(void);
void damageNumbersDraw(void);
void hudSheetFrameDraw(void);
void hudKeyGuideDraw(int slot);
void actionBannerDraw(void);
void hitReadoutDraw(void);
void battleMessageDraw(void);
void unitMarkersDraw(void);
void analysisPanelDraw(int value);
void pointerRingDraw(void);
void bannerDraw(void);
void esEnGaugeDraw(void);
void layoutDrawCounterBox(void);
void layoutDrawCaptionBox(void);

/* Per-frame dispatch: each sequenceFlags bit runs one subsystem when sequenceEnable is set; the bits are tested in this order. */
void sceneDispatchFrame(void) {
    int savedAlphaScale;

    if ((gMainGlobals->sequenceFlags & 0x200) != 0 && gMainGlobals->sequenceEnable != 0) {
        slotSetWordA(0, 1);
    } else {
        slotSetWordA(0, 0);
    }
    if ((gMainGlobals->sequenceFlags & 0x400) != 0 && gMainGlobals->sequenceEnable != 0) {
        slotSetWordA(1, 1);
    } else {
        slotSetWordA(1, 0);
    }
    if ((gMainGlobals->sequenceFlags & 0x800) != 0 && gMainGlobals->sequenceEnable != 0) {
        slotSetWordA(2, 1);
    } else {
        slotSetWordA(2, 0);
    }
    if ((gMainGlobals->sequenceFlags & 0x1000) != 0 && gMainGlobals->sequenceEnable != 0) {
        slotSetWordA(3, 1);
    } else {
        slotSetWordA(3, 0);
    }
    xglFontBindAtlas();
    if ((gMainGlobals->sequenceFlags & 0x20) != 0 && gMainGlobals->sequenceEnable != 0) {
        sceneDispatchGroupUpdate();
    }
    if ((gMainGlobals->sequenceFlags & 8) != 0 && gMainGlobals->sequenceEnable != 0) {
        layoutDrawCounterBox();
    }
    if ((gMainGlobals->sequenceFlags & 0x10) != 0 && gMainGlobals->sequenceEnable != 0) {
        effectPoolPlanePass();
    } else {
        reticlesClearActors();
    }
    if ((gMainGlobals->sequenceFlags & 2) != 0 && gMainGlobals->sequenceEnable != 0) {
        esEnGaugeDraw();
    }
    if ((gMainGlobals->sequenceFlags & 1) != 0 && gMainGlobals->sequenceEnable != 0) {
        commandListTickModeBOff();
        commandListTickModeB();
    }
    hudSlotPanelsDraw(1);
    targetPanelDraw(1);
    actionBannerDraw();
    xglFontBindAtlas();
    if ((gMainGlobals->sequenceFlags & 0x40) != 0 && gMainGlobals->sequenceEnable != 0) {
        savedAlphaScale = xglFontGetAlphaScale();
        xglFontSetAlphaScale(*(unsigned char *) &gMainGlobals->textAlpha);
        hudKeyGuideDraw(0xB);
        xglFontSetAlphaScale(savedAlphaScale & 0xFF);
    }
    if ((gMainGlobals->sequenceFlags & 0x80) != 0 && gMainGlobals->sequenceEnable != 0) {
        hudSheetFrameDraw();
    }
    if ((gMainGlobals->sequenceFlags & 0x100) != 0 && gMainGlobals->sequenceEnable != 0) {
        damageMarkerATexts();
        damageNumbersDraw();
    }
    hitReadoutDraw();
    unitMarkersDraw();
    if ((gMainGlobals->sequenceFlags & 0x2000) != 0 && gMainGlobals->sequenceEnable != 0) {
        layoutDrawCaptionBox();
    }
    analysisPanelDraw(1);
    battleMessageDraw();
    pointerRingDraw();
    bannerDraw();
    effectPoolTailsClearAll();
    xglFontFlush();
}

int commandListGetCurrentField();

/* Reads the current pack field through commandListGetCurrentField; the value is discarded. */
void mainReadPackCurrentField(void) {
    commandListGetCurrentField();
}

typedef struct PackCall {
    int w0;
    int w4;
    int w8;
    unsigned char unmodeled_0C[4];
    int w16;
    int index;
} PackCall;

void commandListClearPendingFlag(void);
void commandListModeAAppendEntry(PackCall *call);

/* Clears the pending flag, then appends callCount pack calls to mode A. */
void packAppendCallsModeA(PackCall *calls, int callCount) {
    int i;

    commandListClearPendingFlag();
    for (i = 0; i < callCount; i++) {
        commandListModeAAppendEntry(&calls[i]);
    }
}

void commandListClearStatusLatch(void);
void commandListModeBAppendEntry(void *call);

/* Clears the status latch, then appends callCount pack calls to mode B. */
void packAppendCallsModeB(PackCall *calls, int callCount) {
    int i;

    commandListClearStatusLatch();
    for (i = 0; i < callCount; i++) {
        commandListModeBAppendEntry(&calls[i]);
    }
}

int esChoicePanelBind();

/* Binds the njState entry through esChoicePanelBind. */
void mainSelectEntry(void) {
    esChoicePanelBind();
}

void njPlanePendingSet(int kind);
void commandListArmModeB(void);

/* Sets the pending value for pack packMode 1..7 (0 for any other packMode) and arms pack packMode B. */
void packSetModeAndArm(int packMode) {
    switch (packMode) {
    case 1:
        njPlanePendingSet(1);
        commandListArmModeB();
        return;
    case 2:
        njPlanePendingSet(2);
        commandListArmModeB();
        return;
    case 3:
        njPlanePendingSet(7);
        commandListArmModeB();
        return;
    case 4:
        njPlanePendingSet(1);
        commandListArmModeB();
        return;
    case 5:
        njPlanePendingSet(8);
        commandListArmModeB();
        return;
    case 6:
        njPlanePendingSet(9);
        commandListArmModeB();
        return;
    case 7:
        njPlanePendingSet(10);
        commandListArmModeB();
        return;
    }
    if (packMode < 1 || packMode > 7) {
        njPlanePendingSet(0);
        commandListArmModeB();
    }
}

int commandListArmModeA();
int esEnGaugeResetStrings();

/* Resets the plane ring strings, then arms pack mode A. */
void mainActorPrepare(void) {
    esEnGaugeResetStrings();
    commandListArmModeA();
}

typedef struct SlotTail {
    int field00;
    int field04;
} SlotTail;

typedef struct SlotSetRecord {
    int field00;
    int field04;
    int field08;
    int field0C;
    int field10;
    int field14;
    int field18;
    int field1C;
    int field20;
    int field24;
    int field28;
    int field2C;
    int field30;
    int field34;
    SlotTail tail;
} SlotSetRecord;

void slotSetWordB(int slot, int value);
void slotSetPairA(int slot, int a, int b);
void slotSetCounterPairs(int slot, int a, int b);
void slotSetPairB(int slot, int a, int b);
void slotSetWordC(int slot, int value);
void slotSetWordE(int slot, int value);
void slotSetWordD(int slot, int value);
void slotSetWordMaskedF(int slot, int value);
void slotSetWordG(int slot, int value);
void slotSetStyleBytes(int slot, SlotTail *tail);
void slotSetWordH(int slot, int value);

/* Copies slotNumber-set record rec into slotNumber 0..3 for modes 1, 2, 3 and 5 and returns 1; other modes return 0. */
int sceneSlotRecordApply(int packMode, SlotSetRecord *rec) {
    int slotNumber;

    if (packMode == 1) {
        slotSetWordB(0, rec->field00);
        slotSetPairA(0, rec->field04, rec->field08);
        slotSetCounterPairs(0, rec->field0C, rec->field10);
        slotSetPairB(0, rec->field14, rec->field18);
        slotSetWordC(0, rec->field1C);
        slotSetWordE(0, rec->field24);
        slotSetWordD(0, rec->field28);
        slotSetWordMaskedF(0, rec->field30);
        slotSetWordG(0, rec->field34);
        slotSetStyleBytes(0, &rec->tail);
        slotNumber = 0;
    } else if (packMode == 2) {
        slotSetWordB(1, rec->field00);
        slotSetPairA(1, rec->field04, rec->field08);
        slotSetCounterPairs(1, rec->field0C, rec->field10);
        slotSetPairB(1, rec->field14, rec->field18);
        slotSetWordC(1, rec->field1C);
        slotSetWordE(1, rec->field24);
        slotSetWordD(1, rec->field28);
        slotSetWordMaskedF(1, rec->field30);
        slotSetWordG(1, rec->field34);
        slotSetStyleBytes(1, &rec->tail);
        slotNumber = 1;
    } else if (packMode == 3) {
        slotSetWordB(2, rec->field00);
        slotSetPairA(2, rec->field04, rec->field08);
        slotSetCounterPairs(2, rec->field0C, rec->field10);
        slotSetPairB(2, rec->field14, rec->field18);
        slotSetWordC(2, rec->field1C);
        slotSetWordE(2, rec->field24);
        slotSetWordD(2, rec->field28);
        slotSetWordMaskedF(2, rec->field30);
        slotSetWordG(2, rec->field34);
        slotSetStyleBytes(2, &rec->tail);
        slotNumber = 2;
    } else if (packMode == 5) {
        slotSetWordB(3, rec->field00);
        slotSetPairA(3, rec->field04, rec->field08);
        slotSetCounterPairs(3, rec->field0C, rec->field10);
        slotSetPairB(3, rec->field14, rec->field18);
        slotSetWordC(3, rec->field1C);
        slotSetWordE(3, rec->field24);
        slotSetWordD(3, rec->field28);
        slotSetWordMaskedF(3, rec->field30);
        slotSetWordG(3, rec->field34);
        slotSetStyleBytes(3, &rec->tail);
        slotNumber = 3;
    } else {
        return 0;
    }
    slotSetWordH(slotNumber, rec->field2C);
    return 1;
}

int targetPanelSetInfoLevel(signed char);

/* Sets the target panel info level through targetPanelSetInfoLevel. */
void targetPanelInfoLevelSet(signed char infoLevel) {
    targetPanelSetInfoLevel(infoLevel);
}

int slotSetDisplayModeAll(signed char);

/* Sets the display mode of all party panels through slotSetDisplayModeAll. */
void partyPanelsSetDisplayMode(signed char displayMode) {
    slotSetDisplayModeAll(displayMode);
}

int commandListClearStates();

/* Clears all pack states through commandListClearStates. */
void mainClearPackStates(void) {
    commandListClearStates();
}

int commandListClearStateA();

/* Clears pack state A through commandListClearStateA. */
void mainClearPackStateA(void) {
    commandListClearStateA();
}

int commandListClearStateB();

/* Clears pack state B through commandListClearStateB. */
void mainClearPackStateB(void) {
    commandListClearStateB();
}

int commandListTickStateA();

/* Ticks pack state A through commandListTickStateA. */
void mainTickSubsystemC(void) {
    commandListTickStateA();
}

int commandListStepCurrent();

/* Steps the current pack entry through commandListStepCurrent. */
void mainStepPackCurrent(void) {
    commandListStepCurrent();
}

void commandListUpdateByState(void);
void commandListCheckCurrentEntry(void);
void commandListUpdateModeB(void);
void commandListRefreshModeB(void);
void commandListFinishCurrent(void);
void commandListFlushCurrent(void);

/* Dispatches the pack update for packMode 1..6. */
void packDispatchUpdate(int packMode) {
    switch (packMode) {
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