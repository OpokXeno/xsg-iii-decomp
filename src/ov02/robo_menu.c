/*
 * Battle TU 85: 0x00aad248..0x00ab06c8 (67 functions). The entry records, the source table and the entry text templates.
 */
#include "common.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo_menu.h"
#include "main/assert_fail.h"
#include "ov02/robo.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_res.h"
#include "ov02/sound_effect.h"
#include "main/runtime.h"
#include "main/xgl_pad.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_order.h"

typedef int s32;

typedef unsigned char u8;

typedef signed char s8;

typedef unsigned int u32;

/* Table sizes: the array lengths of the source table and the source id list (offsets in the structs below). */
#define BATTLE_SOURCE_ACTIVE_MAX 11
#define ENTRY_SOURCE_ID_MAX 13
/* Words in one unit snapshot (filled by battleUnitSnapshotFill). */
#define UNIT_SNAPSHOT_WORDS 0x10
/* Bounds checked by the asserts of setBattleEntryRecord and setEntryRecordFromTemplate. */
#define BATTLE_TEXT_RECORD_COUNT 0x40
#define ENTRY_TEMPLATE_COUNT 0x18U

typedef struct EntryOwner {
    u8 unmodeled_00[0x2B0];
    BattleStats *stats;   /* +0x2B0 */
    s32 battleUnitHandle; /* +0x2B4 */
} EntryOwner;

typedef struct EntryActor {
    u8 unmodeled_00[0xA0];
    EntryOwner *owner; /* +0xA0 */
    u8 unmodeled_A4[0xB8 - 0xA4];
    const char *messageParam; /* +0xB8: the actor name its log and assert messages print */
    u8 unmodeled_BC[0xE4 - 0xBC];
    s32 entryId; /* +0xE4 */
    u8 unmodeled_E8[0x238 - 0xE8];
    s32 mode4Requested; /* +0x238 */
    s32 mode1Requested; /* +0x23C */
    u8 unmodeled_240[0x600 - 0x240];
    s32 textRecordCount; /* +0x600: the recordCount of a BattleTextRecordTable that lies past this actor (the actor is 0x2F0 bytes) */
    s32 textListKind;    /* +0x604: which list of that table is built (0: list A, else list B) */
} EntryActor;

/* The hooks at BattleSourceTable.callbacks: onActorEnter takes the current actor, onActorSecond the actor and a pad pointer. */
typedef struct BattleSourceCallbacks {
    u8 unmodeled_00[0x04];
    void (*onActorEnter)(BattleActor *actor);             /* +0x04 */
    void (*onActorSecond)(BattleActor *actor, void *pad); /* +0x08 */
} BattleSourceCallbacks;

/* The per-entry command block at BattleSourceTable.entryInfo (0xBC bytes): the unit's energy, the command queue and its slots. */
typedef struct BattleEntrySlot {
    const char *name; /* +0x00 */
    s32 cost;         /* +0x04 */
} BattleEntrySlot;

typedef struct BattleEntryInfo {
    s32 ep;                    /* +0x00: the unit's EP */
    s32 maxEp;                 /* +0x04: the unit's maximum EP */
    s32 one;                   /* +0x08 */
    s32 commandCount;          /* +0x0C */
    s32 commandIndex;          /* +0x10 */
    BattleEntrySlot slots[20]; /* +0x14: one per command of the queue (commands[20]) */
    const char *lastName;      /* +0x34: the name of the command of the entry */
    s32 lastCost;              /* +0x38 */
} BattleEntryInfo;

typedef struct BattleSourceTable {
    BattleActor *currentActor;        /* +0x00 */
    s32 entryEnabled;                 /* +0x04 */
    s32 actorSettled;                 /* +0x08 */
    s32 actorEntryStarted;            /* +0x0C */
    BattleSourceCallbacks *callbacks; /* +0x10 */
    s32 textRecordIndex;              /* +0x14: -1 when no text record is set */
    BattleSourceRecord *activeSourceRecords[BATTLE_SOURCE_ACTIVE_MAX]; /* +0x18 */
    s32 activeSourceIds[BATTLE_SOURCE_ACTIVE_MAX];                     /* +0x44 */
    s32 activeRecordCount;                                             /* +0x70 */
    s32 actionStarted;         /* +0x74: set to 1 when an action starts */
    s32 currentActionKind;     /* +0x78 */
    s32 currentActiveIndex;    /* +0x7C */
    BattleEntryInfo entryInfo; /* +0x80 */
} BattleSourceTable;

typedef struct EntrySourceIdList {
    s32 sourceIds[ENTRY_SOURCE_ID_MAX];              /* +0x00 */
    s32 sourceIdCount;                      /* +0x34 */
} EntrySourceIdList;

typedef struct BattleTextRecord {  /* 0x18-byte entries indexed by setBattleEntryRecord */
    const char *firstText;              /* +0x00 */
    const char *secondText;             /* +0x04 */
    s32 thirdValue;                      /* +0x08 */
    u8 unmodeled_0C[0x10 - 0x0C];
    s32 usesFlagValue;                       /* +0x10 */
    s32 selectedValue;                      /* +0x14 */
} BattleTextRecord;

/* A record table: BATTLE_TEXT_RECORD_COUNT entries, then the count of filled entries. */
typedef struct BattleTextRecordTable {
    BattleTextRecord records[BATTLE_TEXT_RECORD_COUNT];
    s32 recordCount; /* +0x600 */
} BattleTextRecordTable;

s32 battleTextRecordAppend(BattleTextRecordTable *table, const char *firstText, const char *secondText, s32 thirdValue, s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue);
s32 battleEntryStateFlush(EntryActor *actor);
s32 battleTextRecordAppendTemplate(BattleTextRecordTable *table, u32 templateIndex, s32 usesFlagValue);
void battleEntryHandlerSelect(s32 index);

/* 0xC-byte entries of gEntryTemplateTable (the table really has 24 rows: gEntryFrameTable follows it as its last three). */
typedef struct EntryTemplate {
    s32 firstTextIndex;                 /* +0x00: a string table index */
    s32 secondTextIndex;                     /* +0x04 */
    s32 flaggedValue;                      /* +0x08 */
} EntryTemplate;

/* .rodata: the named data of this file in address order: the tables and strings that the asm functions read. */
const EntryTemplate gEntryTemplateTable[21] = {
    { -1, -1, 0 },
    { -1, -1, 1 },
    { -1, -1, 2 },
    { -1, -1, 3 },
    { 32, 33, 4 },
    { 34, 35, 5 },
    { -1, -1, 6 },
    { -1, -1, 7 },
    { -1, -1, 8 },
    { -1, -1, 9 },
    { -1, -1, 10 },
    { -1, -1, 11 },
    { 25, 26, 12 },
    { 27, 28, 13 },
    { 29, 30, 14 },
    { -1, -1, 15 },
    { -1, -1, 16 },
    { -1, -1, 17 },
    { -1, -1, 18 },
    { 15, 16, 19 },
    { 17, 18, 20 }
};

const int gEntryFrameTable[9] = {
    19, 20, 21, 21, 22, 22, 23, 24,
    23
};

const char gEntryPadName[8] = "pPad";

const char gBattleEntrySourceFile[16] = "robo_menu.euc.c";

const char gEntryMenuInputExpr[32] = "pInput->pMenuState->input";

const char gEntryThinkName[8] = "think";

const char gEntryDefenderName[16] = "pDefender";

const char gEntryRoboName[8] = "pRobo";

/* JP: メニューが開いていないのに、メニュー操作をしようとしました %s mode:%d
 * EN: Tried to operate the menu although no menu is open: %s mode:%d */
const char gEntryMenuNotOpenFormat[72] = "\xa5" "\xe1" "\xa5" "\xcb" "\xa5" "\xe5" "\xa1" "\xbc" "\xa4" "\xac" "\xb3" "\xab" "\xa4" "\xa4" "\xa4" "\xc6" "\xa4" "\xa4" "\xa4" "\xca" "\xa4" "\xa4" "\xa4" "\xce" "\xa4" "\xcb" "\xa1" "\xa2" "\xa5" "\xe1" "\xa5" "\xcb" "\xa5" "\xe5" "\xa1" "\xbc" "\xc1" "\xe0" "\xba" "\xee" "\xa4" "\xf2" "\xa4" "\xb7" "\xa4" "\xe8" "\xa4" "\xa6" "\xa4" "\xc8" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb7" "\xa4" "\xbf" " %s mode:%d";

const char gEntryFaceCountAssert[56] = "pInput->nFaceNum < (int)NUM_OF(pInput->anFaceList)";

const int gEntryQueueDefaultBlock[6] = {
    5, 0, 0, 0, 128, 0
};

const int gEntryQueuePrimaryBlock[6] = {
    7, 0, 0, 0, 128, 0
};

const int gEntryQueueAlternateBlock[6] = {
    0, 0, 0, 0, 128, 0
};

s32 sceneEnter();

/* Clears the battle source table, then runs battleEntryHandlerSelect(0) and sceneEnter. */
void battleSourceTableInit(void) {
    extern BattleSourceTable gBattleSourceTable;
    memset(&gBattleSourceTable, 0, sizeof(BattleSourceTable));
    battleEntryHandlerSelect(0);
    sceneEnter();
}

s32 mainCallbackHookClear();

/* Clears the battle source table, then clears the main callback hook. */
void battleSourceTableInitWithCallback(void) {
    extern BattleSourceTable gBattleSourceTable;
    memset(&gBattleSourceTable, 0, sizeof(BattleSourceTable));
    mainCallbackHookClear();
}

/* Runs the battle source callbacks for the pad record padState: the enter hook, then the second hook once the actor is settled. */
void battleSourceCallbacksRun(void *padState) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 roboActorIsManual(BattleActor * actor);
    extern s32 seReleaseIfReady(void);
    extern s32 faceCutInsAllFree(void);
    extern s32 mainGetStatusB(void);

    if (gBattleSourceTable.entryEnabled == 0) {
        return;
    }
    if (padState == 0) {
        assertFailed(gEntryPadName, gBattleEntrySourceFile, 210);
    }
    if (gBattleSourceTable.currentActor == 0) {
        return;
    }
    if (roboActorIsManual(gBattleSourceTable.currentActor) == 0) {
        return;
    }
    if (gBattleSourceTable.callbacks->onActorEnter != 0) {
        gBattleSourceTable.callbacks->onActorEnter(gBattleSourceTable.currentActor);
    }
    if (gBattleSourceTable.callbacks->onActorSecond == 0) {
        assertFailed(gEntryMenuInputExpr, gBattleEntrySourceFile, 237);
    }
    if (gBattleSourceTable.currentActor->execRequested != 0) {
        return;
    }
    if (seReleaseIfReady() == 0) {
        return;
    }
    if (faceCutInsAllFree() == 0) {
        return;
    }
    if (mainGetStatusB() == 0) {
        return;
    }
    gBattleSourceTable.callbacks->onActorSecond(gBattleSourceTable.currentActor, padState);
}

s32 padPressedAll();
s32 padHeldAll();
s32 battleMessageIsOpen();
s32 battleMessageAdvance();
s32 partyPanelsSetDisplayMode();
s32 roboOrderCursorKey();

/* Reads the pad record of the message window text (the seVoice name is a leftover label: no voice plays here): while the message is enabled, a press of the 0x800, 0x20 or 0x40 buttons advances the text.
 * The playback flag is set while the held buttons 4 or 1 are down. */
void battleMessageUpdateFlags(s32 padButtonsRecord) {
    s32 voiceUnitSlot;
    voiceUnitSlot = roboOrderCursorKey();
    roboBattleUnitGet(voiceUnitSlot, gBattleEntrySourceFile, 0x107);
    if (padButtonsRecord == 0) {
        return;
    }
    if (battleMessageIsOpen() != 0) {
        if ((padPressedAll(padButtonsRecord, 0x800) != 0) || (padPressedAll(padButtonsRecord, 0x20) != 0) || (padPressedAll(padButtonsRecord, 0x40) != 0)) {
            battleMessageAdvance();
        }
    }
    if ((padHeldAll(padButtonsRecord, 4) != 0) || (padHeldAll(padButtonsRecord, 1) != 0)) {
        partyPanelsSetDisplayMode(1);
        return;
    }
    partyPanelsSetDisplayMode(0);
}

s32 mainFrameUpdate();

/* Calls mainFrameUpdate. */
void entryCancelCurrent(void) {
    mainFrameUpdate();
}

/* Enters a battle actor as the current actor. A settled actor is bound to its unit and handler 1 runs; otherwise the think routine takes it and handler 0 runs. */
void roboActorStartEntry(BattleActor *actor) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 targetPanelInfoLevelSet(s32 mode);
    extern s32 partyPanelsSetDisplayMode(s32 flag);
    extern void mainClearPackStateA(void);
    extern void mainSequenceStart(void);
    extern s32 unitGetCommandUnitIndex(BattleActor * actor);
    extern s32 battleSlotHasUnitHandle(s32 unitIndex);
    extern s32 battleActorFirstOpponentSlot(BattleActor * actor);
    extern s32 battleCameraShotSet(s32, BattleActor *, void *, const char *, s32);
    extern void roboScriptEnqueueRequest(const char *text, s32 mode, BattleActor *target, s32 firstArg, s32 secondArg);
    void *battleUnit;

    gBattleSourceTable.currentActor = actor;
    gBattleSourceTable.entryEnabled = 1;
    gBattleSourceTable.actorSettled = 0;
    gBattleSourceTable.actorEntryStarted = 0;
    publishMaskSet(1);
    targetPanelInfoLevelSet(2);
    partyPanelsSetDisplayMode(0);
    esHudSetDamageNumbersLayer(1);
    if (roboActorIsManual(actor) != 0) {
        gBattleSourceTable.actorSettled = 1;
        mainClearPackStateA();
        mainSequenceStart();
        actor->targetSlot = unitGetCommandUnitIndex(actor);
        if (battleSlotHasUnitHandle(actor->targetSlot) == 0) {
            battleActorStoreAndRefresh(actor, battleActorFirstOpponentSlot(actor));
        }
        battleUnit = roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 337);
        battleCameraShotSet(1, actor, battleUnit, gBattleEntrySourceFile, 337);
        battleEntryHandlerSelect(1);
    } else {
        roboScriptEnqueueRequest(gEntryThinkName, 1, gBattleSourceTable.currentActor, 0, 0);
        battleEntryHandlerSelect(0);
    }
}

/* Ends the battle entry: clears the playback, the entry sub-states and the actor flags of the source table, then selects handler 0. */
void battleSourceEntryEnd(void) {
    extern BattleSourceTable gBattleSourceTable;
    BattleSourceTable *sourceTable;
    extern void targetPanelInfoLevelSet(s32);
    extern void mainActorPrepare(void);
    extern void esHudSetCommandListLayer(s32);
    extern void esHudSetGaugeLayer(s32);
    extern void esHudSetEffectPoolLayer(s32);
    extern void esHudSetKeyGuideLayer(s32);
    extern void esHudSetSheetFrameLayer(s32);
    extern void esHudSetUnitPanelLayer(s32, s32);
    extern void battleEntryHandlerSelect(s32);

    targetPanelInfoLevelSet(0);
    sourceTable = &gBattleSourceTable;
    partyPanelsSetDisplayMode(0);
    mainActorPrepare();
    esHudSetCommandListLayer(0);
    esHudSetEffectPoolLayer(0);
    esHudSetKeyGuideLayer(0);
    esHudSetSheetFrameLayer(0);
    esHudSetGaugeLayer(0);
    esHudSetUnitPanelLayer(5, 0);
    sourceTable->currentActor = 0;
    sourceTable->entryEnabled = 0;
    sourceTable->actorSettled = 0;
    sourceTable->actionStarted = 0;
    battleEntryHandlerSelect(0);
}

void publishEntryRecords(void);
s32 counterBoxReset();

/* Publishes the entry records, then runs counterBoxReset. */
void publishEntryRecordsAndSync(void) {
    publishEntryRecords();
    counterBoxReset();
}

void entryTeardown(void);
s32 effectPoolResetCounters();

/* Resets the effect pool counters, then tears the entry down. */
void entryDrainThenTeardown(void) {
    effectPoolResetCounters();
    entryTeardown();
}

/* 1 when the battle menu is open: the source entry is enabled and its actor has settled, else 0. */
s32 battleMenuIsOpen(void) {
    extern BattleSourceTable gBattleSourceTable;
    BattleSourceTable *sourceTable = &gBattleSourceTable;

    if (sourceTable->entryEnabled != 0) {
        if (sourceTable->actorSettled != 0) {
            return 1;
        }
    }
    return 0;
}

s32 publishMaskSet();

/* Calls publishMaskSet. */
void entryStopWait(void) {
    publishMaskSet();
}

void battleSlotsAndVoiceClear(void);
s32 entryCaptionHide();
s32 entryLabelSlotsReset();

/* Clears the battle slots and the voice, resets the voice slots and stops the current scene entry. */
void entryTeardown(void) {
    battleSlotsAndVoiceClear();
    entryLabelSlotsReset();
    entryCaptionHide();
}

s32 entryCaptionShow();

/* Starts the entry with the text. sideMode is 2 for a player actor, 1 for an enemy actor and 0 without an actor. */
void battleEntryStartWithMode(const char *text, BattleActor *actor, s32 actionFlags) {
    s32 sideMode;

    sideMode = 0;
    if (actor != 0) {
        sideMode = 2;
        if (roboCurrentIsPlayer(actor) == 0) {
            sideMode = 1;
        }
    }
    entryCaptionShow(text, actionFlags, sideMode);
}

/* Starts the entry with the text and no actor. */
void battleEntryStartDefault(const char *text) {
    battleEntryStartWithMode(text, 0, 0);
}

s32 labelSlotBindActor(s32);

/* For an enemy actor, passes its owner's battle unit handle (0 without an owner) to labelSlotBindActor. */
void notifyOwnerHandle(EntryActor *actor) {
    s32 ownerHandle;
    EntryOwner *owner;

    if (roboCurrentIsEnemy((BattleActor *) actor) == 0) {
        return;
    }
    owner = actor->owner;
    ownerHandle = 0;
    if (owner != 0) {
        ownerHandle = owner->battleUnitHandle;
    }
    labelSlotBindActor(ownerHandle);
}

s32 hitReadoutShowTotal();
s32 hitReadoutSetTotal(s32, s32, s32);

/* Sets up the record queue and submits the queued amount and value. */
void battleUnitSubmitQueuedValue(s32 unused, s32 queuedAmount, s32 queuedValue) {
    hitReadoutShowTotal();
    hitReadoutSetTotal(queuedAmount, queuedValue, 0);
}

/* Submits the damage and recovery numbers of actor (the motion submit) at the given rate: a non-negative rate submits it plain and services the queue, a negative rate submits a release. A queued count of at least 1 is submitted last. */
void battleActorDamageNumberSubmit(BattleActor *actor, s32 modeMask, s32 queuedCount, s32 queuedValue, s32 queueSetupRequest, s32 submitRate, s32 serviceLimit) {
    extern s32 damageNumberSubmitPlain(struct XenoActor * motion, s32 rate, s32 mode);
    extern s32 hitReadoutSetPair(s32 delta, s32 limit);
    extern s32 damageNumberSubmitTeal(struct XenoActor * motion, s32 rate, s32 mode, s32 ticks);
    s32 submitMode;
    struct XenoActor *motionActor;

    if (actor == 0) {
        assertFailed(gEntryDefenderName, gBattleEntrySourceFile, 460);
    }
    submitMode = 0;
    if (modeMask & 4) {
        submitMode = 4;
    } else if (modeMask & 2) {
        submitMode = 2;
    }
    if (queueSetupRequest == 0) {
        hitReadoutShowTotal();
    }
    if (submitRate >= 0) {
        motionActor = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        damageNumberSubmitPlain(motionActor, submitRate, submitMode);
        hitReadoutSetPair(submitRate - serviceLimit, serviceLimit);
        if (queuedCount >= 1) {
            hitReadoutSetTotal(queuedCount, queuedValue, 0);
        }
    } else {
        submitRate = submitRate < 0 ? -submitRate : submitRate;
        motionActor = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        damageNumberSubmitTeal(motionActor, submitRate, submitMode, 4);
        if (queuedCount >= 1) {
            hitReadoutSetTotal(queuedCount, queuedValue, 0);
        }
    }
}

s32 ownerModeRequest(s32, s32);

/* Asks the owner for mode 1 once per actor (the mode1Requested flag); returns the flag. */
s32 requestOwnerMode1(EntryActor *actor) {
    s32 requestDone;
    s32 ownerHandle;
    EntryOwner *owner;

    requestDone = actor->mode1Requested;
    if (requestDone == 0) {
        owner = actor->owner;
        ownerHandle = 0;
        if (owner != 0) {
            ownerHandle = owner->battleUnitHandle;
        }
        ownerModeRequest(ownerHandle, 1);
        requestDone = 1;
        actor->mode1Requested = 1;
    }
    return requestDone;
}

/* Asks the owner for mode 4 once per actor (the mode4Requested flag); returns the flag. */
s32 requestOwnerMode4(EntryActor *actor) {
    s32 requestDone;
    s32 ownerHandle;
    EntryOwner *owner;

    requestDone = actor->mode4Requested;
    if (requestDone == 0) {
        owner = actor->owner;
        ownerHandle = 0;
        if (owner != 0) {
            ownerHandle = owner->battleUnitHandle;
        }
        ownerModeRequest(ownerHandle, 4);
        requestDone = 1;
        actor->mode4Requested = 1;
    }
    return requestDone;
}

s32 damageNumberSubmitTeal(s32);

/* Releases the owner's battle unit handle (0 without an owner). */
void actorOwnerHandleRelease(EntryActor *actor) {
    s32 ownerHandle;
    EntryOwner *owner;

    owner = actor->owner;
    ownerHandle = 0;
    if (owner != 0) {
        ownerHandle = owner->battleUnitHandle;
    }
    damageNumberSubmitTeal(ownerHandle);
}

s32 planeRingSetFlag2000();

/* Runs planeRingSetFlag2000 (shows the battle caption box). */
void battleCaptionBoxShow(void) {
    planeRingSetFlag2000();
}

s32 esHudSetDamageNumbersLayer(s32);
s32 hitReadoutHide();

/* Runs esHudSetDamageNumbersLayer for entry slot sets 0 and 1, then clears the voice state. */
void battleSlotsAndVoiceClear(void) {
    esHudSetDamageNumbersLayer(0);
    esHudSetDamageNumbersLayer(1);
    hitReadoutHide();
}

/* Publishes the record of one battle unit slot that holds a handle, as record 5. */
void publishEntryRecord(s32 battleUnitSlot) {
    extern s32 sceneSlotRecordApply();
    extern s32 esHudSetUnitPanelLayer();
    extern s32 battleUnitSnapshotFill();
    s32 unitSnapshot[UNIT_SNAPSHOT_WORDS];
    BattleActor *battleUnitHandle;

    if (battleUnitSlot != -1) {
        battleUnitHandle = roboBattleUnitGet(battleUnitSlot, gBattleEntrySourceFile, 0x219);
        if (battleActorHasUnitHandle(battleUnitHandle) != 0) {
            battleUnitSnapshotFill(&unitSnapshot[0], battleUnitHandle);
            sceneSlotRecordApply(5, &unitSnapshot[0]);
            esHudSetUnitPanelLayer(5, 1);
        }
    }
}

void esHudSetCounterBoxLayer();
void publishedCountSet();
s32 roboRemainingEnemiesGet();
s32 roboUnitTblIndexFind();

/* Publishes the records of the four battle unit slots that hold a handle, then the remaining enemy count. */
void publishEntryRecords(void) {
    extern void sceneSlotRecordApply();
    extern void esHudSetUnitPanelLayer();
    extern void battleUnitSnapshotFill();
    s32 unitSnapshot[UNIT_SNAPSHOT_WORDS];
    s32 unitSlotCursor;
    s32 battleUnitSlot;
    BattleActor *battleUnitHandle;
    s32 unitActorSlot;
    s32 recordId;
    s32 publishedCount;

    unitSlotCursor = 0;
    do {
        battleUnitSlot = unitSlotCursor;
        unitSlotCursor += 1;
        battleUnitHandle = roboBattleUnitGet(battleUnitSlot, gBattleEntrySourceFile, 0x22C);
        if (battleActorHasUnitHandle(battleUnitHandle) != 0) {
            unitActorSlot = roboUnitTblIndexFind(battleUnitHandle);
            battleUnitSnapshotFill(&unitSnapshot[0], battleUnitHandle);
            recordId = unitActorSlot + 1;
            sceneSlotRecordApply(recordId, &unitSnapshot[0]);
            esHudSetUnitPanelLayer(recordId, 1);
        }
    } while (unitSlotCursor < 4);
    esHudSetCounterBoxLayer(1);
    publishedCount = roboRemainingEnemiesGet();
    publishedCountSet(publishedCount);
}

/* Fills the entry info block of the battle source table from the owner's EP and maximum EP, clears the rest, then calls esEnGaugeSetup. */
void battleEntryInfoFromOwner(EntryActor *actor) {
    extern BattleSourceTable gBattleSourceTable;
    extern const char gEntryRoboName[];
    extern void esEnGaugeSetup(s32 *);
    BattleSourceTable *sourceTable = &gBattleSourceTable;
    s32 *entryInfoWords = (s32 *) &sourceTable->entryInfo;
    EntryOwner *owner;
    /* kept: the unused scratchBuffer sets the frame size of this function. */
    unsigned char scratchBuffer[32];

    if (actor == 0) {
        assertFailed(gEntryRoboName, gBattleEntrySourceFile, 582);
    }
    memset(entryInfoWords, 0, sizeof(gBattleSourceTable.entryInfo));
    owner = actor->owner;
    entryInfoWords[0] = (owner != 0 ? owner->stats : 0)->ep;
    entryInfoWords[1] = (owner != 0 ? owner->stats : 0)->maxEp;
    entryInfoWords[2] = 0;
    entryInfoWords[4] = 0;
    entryInfoWords[3] = 0;
    esEnGaugeSetup(entryInfoWords);
}

/* Fills the entry info of the battle source table from the actor's unit: EP, the command queue with its names and costs, and the last command commandId. */
void battleEntryInfoFromActor(BattleActor *actor, s32 commandId) {
    extern BattleSourceTable gBattleSourceTable;
    extern void esEnGaugeSetup(BattleEntryInfo * info);
    extern void *memset(void *dst, s32 value, u32 size);
    BattleSourceTable *sourceTable;
    BattleEntryInfo *entryInfo;
    BattleUnitSide *battleUnit;
    RoboCommandInfo commandInfo;
    s32 i;

    sourceTable = &gBattleSourceTable;
    entryInfo = &sourceTable->entryInfo;
    if (actor == 0) {
        assertFailed(gEntryRoboName, gBattleEntrySourceFile, 604);
    }
    memset(entryInfo, 0, sizeof(BattleEntryInfo));
    battleUnit = actor->battleUnit;
    entryInfo->ep = (battleUnit != 0 ? battleUnit->stats : 0)->ep;
    entryInfo->maxEp = (battleUnit != 0 ? battleUnit->stats : 0)->maxEp;
    entryInfo->one = 1;
    entryInfo->commandIndex = actor->commandIndex;
    entryInfo->commandCount = actor->commandCount;
    for (i = 0; i < actor->commandCount; i++) {
        queueGetCommandInfo(actor, actor->commands[i], &commandInfo);
        entryInfo->slots[i].name = commandInfo.name;
        entryInfo->slots[i].cost = commandInfo.cost;
    }
    queueGetCommandInfo(actor, commandId, &commandInfo);
    entryInfo->lastName = commandInfo.name;
    entryInfo->lastCost = commandInfo.cost;
    esEnGaugeSetup(entryInfo);
}

/* Runs a battle menu command for menuMode 0..3: 0 starts the actor entry, 1..3 reset to slots 2..4. Without an open menu it prints the message. */
void battleMenuCommandRun(BattleActor *actor, s32 menuMode) {
    extern void battleResetToSlot(s32 actionSlot);
    extern void startActorEntry(EntryActor * actor);

    if (battleMenuIsOpen() == 0) {
        debugLogSourcePosition(gBattleEntrySourceFile, 631, gEntryMenuNotOpenFormat, actor->name, menuMode);
        return;
    }
    if (menuMode == 0) {
        seStartDefaultVoice(8);
        startActorEntry((EntryActor *) actor);
    } else if (menuMode == 1) {
        seStartDefaultVoice(2);
        battleResetToSlot(2);
    } else if (menuMode == 2) {
        seStartDefaultVoice(2);
        battleResetToSlot(3);
    } else if (menuMode == 3) {
        seStartDefaultVoice(2);
        battleResetToSlot(4);
    }
}

/* Rebuilds the active source records from the robo order list: clears the ids, stores the id and record of every ordered battle unit, then runs esHudSetSceneGroupsLayer(1), valueTableStorePrefix and hudResetSceneGroupsAndDamageNumbers. */
void battleActiveRecordsRebuild(void) {
    extern BattleSourceTable gBattleSourceTable;
    extern const char gEntryFaceCountAssert[56];
    extern s32 roboOrderEntryKey(s32 orderEntryIndex);
    extern void esHudSetSceneGroupsLayer(s32 flag);
    extern void valueTableStorePrefix(s32 * ids);
    extern void hudResetSceneGroupsAndDamageNumbers(void);
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    BattleSourceRecord *orderedUnit;
    s32 slotIndex;
    s32 orderEntryKey;
    s32 activeCount;

    activeSourceTable->activeRecordCount = 0;
    slotIndex = 10;
    do {
        activeSourceTable->activeSourceIds[slotIndex] = 0;
        slotIndex -= 1;
    } while (slotIndex >= 0);
    for (slotIndex = 0; slotIndex < roboOrderGetCounter(); slotIndex++) {
        orderEntryKey = roboOrderEntryKey(slotIndex);
        if (orderEntryKey != -1) {
            orderedUnit = roboBattleUnitGet(orderEntryKey, gBattleEntrySourceFile, 670);
            activeCount = activeSourceTable->activeRecordCount;
            if (activeCount >= BATTLE_SOURCE_ACTIVE_MAX) {
                assertFailed(gEntryFaceCountAssert, gBattleEntrySourceFile, 672);
                activeCount = activeSourceTable->activeRecordCount;
            }
            activeSourceTable->activeSourceIds[activeCount] = orderedUnit->sourceId;
            activeSourceTable->activeSourceRecords[activeCount] = orderedUnit;
            activeSourceTable->activeRecordCount += 1;
        }
    }
    esHudSetSceneGroupsLayer(1);
    valueTableStorePrefix(activeSourceTable->activeSourceIds);
    hudResetSceneGroupsAndDamageNumbers();
}

/* Calls pendingValueCommit with the index of every active source sourceRecord that is the given sourceRecord. */
void battleSourceRecordCommitPending(BattleSourceRecord *sourceRecord) {
    extern BattleSourceTable gBattleSourceTable;
    extern void pendingValueCommit(s32);
    BattleSourceTable *sourceTable = &gBattleSourceTable;
    s32 activeIndex;

    for (activeIndex = 0; activeIndex < sourceTable->activeRecordCount; activeIndex++) {
        if (sourceTable->activeSourceRecords[activeIndex] == sourceRecord) {
            pendingValueCommit(activeIndex);
        }
    }
}

/* Marks every active source slot that holds the battle unit at unitSlot as used (slotMarkUsed). */
void battleSourceMarkUnitSlots(s32 unitSlot) {
    extern BattleSourceTable gBattleSourceTable;
    extern const char gBattleEntrySourceFile[16];
    extern void slotMarkUsed(s32);
    extern s32 slotUsedFlagsClearAll(void);
    BattleSourceTable *sourceTable = &gBattleSourceTable;
    void *battleUnit;
    s32 activeIndex;

    activeIndex = 0;
    battleUnit = roboBattleUnitGet(unitSlot, gBattleEntrySourceFile, 704);
    slotUsedFlagsClearAll();
    if (sourceTable->activeRecordCount > 0) {
        do {
            if (sourceTable->activeSourceRecords[activeIndex] == battleUnit) {
                slotMarkUsed(activeIndex);
            }
            activeIndex += 1;
        } while (activeIndex < sourceTable->activeRecordCount);
    }
}

s32 slotEntryClear();

void battleSourceRecordRelease(BattleSourceRecord *releasedRecord) {
    extern BattleSourceTable gBattleSourceTable;
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    s32 activeIndex;
    BattleSourceRecord **activeSourceSlot;

    activeIndex = 0;
    if (activeSourceTable->activeRecordCount > 0) {
        activeSourceSlot = activeSourceTable->activeSourceRecords;
        do {
            if (*activeSourceSlot == releasedRecord) {
                slotEntryClear(activeIndex, 4);
                *activeSourceSlot = 0;
            }
            activeIndex += 1;
            activeSourceSlot += 1;
        } while (activeIndex < activeSourceTable->activeRecordCount);
    }
}

/* Calls slotEntryClear(activeIndex, 2) for every active source sourceRecord that is the given sourceRecord. */
void battleSourceRecordClearSlots(BattleSourceRecord *sourceRecord) {
    extern BattleSourceTable gBattleSourceTable;
    BattleSourceTable *sourceTable = &gBattleSourceTable;
    s32 activeIndex;

    for (activeIndex = 0; activeIndex < sourceTable->activeRecordCount; activeIndex++) {
        if (sourceTable->activeSourceRecords[activeIndex] == sourceRecord) {
            slotEntryClear(activeIndex, 2);
        }
    }
}

/* Clears the source id list. */
void battleSourceIdListClear(void) {
    extern EntrySourceIdList gBattleSourceIdList;
    memset(&gBattleSourceIdList, 0, sizeof(EntrySourceIdList));
}

/* Appends the record's source id to the source id list and to the active source table. */
void appendEntryRecord(BattleSourceRecord *battleSourceRecord)
{
    extern BattleSourceTable gBattleSourceTable;
    extern EntrySourceIdList gBattleSourceIdList;
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    EntrySourceIdList *sourceIdList = &gBattleSourceIdList;
    BattleSourceRecord *appendedRecord = battleSourceRecord;
    s32 *sourceIdCountPtr;
    s32 sourceId;
    s32 newSourceIdCount;
    s32 updatedActiveCount;

    sourceIdCountPtr = &sourceIdList->sourceIdCount;
    sourceId = appendedRecord->sourceId;
    newSourceIdCount = *sourceIdCountPtr + 1;
    sourceIdList->sourceIds[*sourceIdCountPtr] = sourceId;
    *sourceIdCountPtr = newSourceIdCount;
    activeSourceTable->activeSourceRecords[activeSourceTable->activeRecordCount] = appendedRecord;
    activeSourceTable->activeSourceIds[activeSourceTable->activeRecordCount] = appendedRecord->sourceId;
    updatedActiveCount = activeSourceTable->activeRecordCount + 1;
    activeSourceTable->activeRecordCount = updatedActiveCount;
}

s32 recordListFlush(s32 *, s32);

/* Flushes the source id list when it holds entries. */
void flushRecordList(void) {
    extern EntrySourceIdList gBattleSourceIdList;

    if (gBattleSourceIdList.sourceIdCount > 0) {
        recordListFlush(gBattleSourceIdList.sourceIds, gBattleSourceIdList.sourceIdCount);
    }
}

s32 slotGlobalFadeFramesLeft();

/* 1 while slotGlobalFadeFramesLeft is positive. */
s32 entryQueueHasItems(void) {
    return slotGlobalFadeFramesLeft() > 0;
}

s32 filterGlobalFadeInStart(const s32 *);

/* Flushes the default entry queue block. */
void entryQueueFlushDefault(void) {
    filterGlobalFadeInStart(gEntryQueueDefaultBlock);
}

s32 filterGlobalFadeAwayStart(const s32 *);

/* Flushes the alternate block when alternate is nonzero, else the primary block. */
void entryQueueFlushSelected(s32 alternate) {
    if (alternate != 0) {
        filterGlobalFadeAwayStart(gEntryQueueAlternateBlock);
        return;
    }
    filterGlobalFadeAwayStart(gEntryQueuePrimaryBlock);
}

/* An empty hook. */
void entryHookNoop(void) {

}

/* Opens the action menu for actor: publishes its records, fills the menu texts of gEntryRecordTableA (19, 20, 21 or 22, 5 and 4) and steps the pack to the state of the linked entry. */
void battleActionMenuOpen(BattleActor *actor) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 gEntryRecordTableA[0x608 / 4];
    extern void seStartDefaultVoice(s32 voice);
    extern void esHudSetCommandListLayer(s32 flag);
    extern void esHudSetGaugeLayer(s32 flag);
    extern void esHudSetKeyGuideLayer(s32 flag);
    extern void esHudSetSheetFrameLayer(s32 flag);
    extern void battleActorFaceTargetUnit(BattleActor * actor, s32 mode);
    extern void battleActorRequestSlotState(BattleActor * actor);
    extern void setActorState(EntryActor * actor, s32 listKind);
    extern s32 battleAnyItemReady(BattleActor * actor);
    extern s32 battleActorIsSelectable(BattleActor * actor);
    extern s32 unitGetLinkedIndex(BattleActor * actor, s32 entryStarted);
    extern s32 roboModeIsActive(BattleActor * actor, s32 mode);
    extern s32 roboParamCanStartMode(BattleActor * actor, s32 modeNumber);
    extern void mainStepPackCurrent(s32 state);
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    BattleUnitSide *battleUnit;
    s32 modeFlag;
    u32 linkedIndex;
    s32 packState;
    s32 modeActive;
    s32 firstValue;

    publishEntryRecords();
    publishEntryRecord(actor->targetSlot);
    battleSourceMarkUnitSlots(actor->targetSlot);
    seStartDefaultVoice(4);
    esHudSetCommandListLayer(1);
    esHudSetKeyGuideLayer(1);
    esHudSetSheetFrameLayer(1);
    esHudSetGaugeLayer(1);
    activeSourceTable->actionStarted = 1;
    battleActorFaceTargetUnit(actor, 0);
    battleActorRequestSlotState(actor);
    setActorState((EntryActor *) gEntryRecordTableA, 0);
    battleTextRecordAppendTemplate(gEntryRecordTableA, 19, 1);
    activeSourceTable->textRecordIndex = -1;
    battleUnit = actor->battleUnit;
    if ((battleUnit != 0 ? battleUnit->stats : 0)->modeNumber > 0) {
        if ((battleUnit != 0 ? battleUnit->stats : 0)->activeMode > 0) {
            modeFlag = roboModeIsActive(actor, 1) != 0 || roboModeIsActive(actor, 2) != 0 ||
                       roboModeIsActive(actor, 3) != 0;
            battleTextRecordAppendTemplate(gEntryRecordTableA, 22, modeFlag);
        } else {
            modeFlag = roboParamCanStartMode(actor, 1) != 0 || roboParamCanStartMode(actor, 2) != 0 ||
                       roboParamCanStartMode(actor, 3) != 0;
            activeSourceTable->textRecordIndex = battleTextRecordAppendTemplate(gEntryRecordTableA, 21, modeFlag);
        }
    }
    firstValue = battleAnyItemReady(actor);
    battleTextRecordAppendTemplate(gEntryRecordTableA, 20, firstValue);
    battleTextRecordAppendTemplate(gEntryRecordTableA, 5, 1);
    battleTextRecordAppendTemplate(gEntryRecordTableA, 4, battleActorIsSelectable(actor));
    battleEntryStateFlush(gEntryRecordTableA);
    packState = 0;
    linkedIndex = unitGetLinkedIndex(actor, activeSourceTable->actorEntryStarted);
    modeActive = (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->modeNumber > 0;
    switch (linkedIndex) {
    case 21:
    case 22:
        if ((actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->modeNumber > 0) {
            packState = 1;
        }
        break;
    case 20:
        packState = modeActive + 1;
        break;
    case 5:
        packState = modeActive + 2;
        break;
    }
    mainStepPackCurrent(packState);
}

/* Updates the action text record of gEntryRecordTableA for actor: the first text from the frame table, the second from string 31 when the points are fixed (else 20), and the uses-flag from the mode checks. */
void battleActionTextRecordUpdate(BattleActor *actor) {
    extern BattleSourceTable gBattleSourceTable;
    extern const int gEntryFrameTable[9];
    extern s32 gEntryRecordTableA[0x608 / 4];
    extern s32 roboParamCanStartMode(BattleActor * actor, s32 modeNumber);
    extern int roboParamPointsAreFixed(BattleActor * actor);
    extern char *stringTableEntryGet(s32 stringIndex);
    extern void setBattleEntryRecord(BattleTextRecord * textRecords, s32 textRecordIndex,
                                     const char *firstText, const char *secondText, s32 thirdValue,
                                     s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue);
    extern void packAppendCallsModeA(BattleTextRecord * textRecords, s32 value);
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    BattleTextRecord *textRecords;
    s32 usesFlagValue;
    const char *firstText;
    const char *secondText;
    const int *frameTable;

    if (activeSourceTable->textRecordIndex == -1) {
        return;
    }
    usesFlagValue = 0;
    if (roboParamCanStartMode(actor, 1) != 0 || roboParamCanStartMode(actor, 2) != 0 ||
        roboParamCanStartMode(actor, 3) != 0) {
        usesFlagValue = 1;
    }
    frameTable = gEntryFrameTable;
    if (roboParamPointsAreFixed(actor) != 0) {
        secondText = stringTableEntryGet(31);
    } else {
        secondText = stringTableEntryGet(20);
    }
    firstText = stringTableEntryGet(frameTable[0]);
    textRecords = (BattleTextRecord *) gEntryRecordTableA;
    setBattleEntryRecord(textRecords, activeSourceTable->textRecordIndex, firstText, secondText, 0,
                         frameTable[2], 0, usesFlagValue);
    packAppendCallsModeA(textRecords, gEntryRecordTableA[0x600 / 4]);
}

/* Battle pad step of actor: button 0x40 steps the pack to 0; the group flags 0x80 and 0x20 and the held masks 0x1000 and 0x4000 pick a pack step.
 * The unit index then moves within its side (0x8000, 0x2000), and button 0x20 restarts the command chosen by the current pack field. */
void roboTargetSelectByPad(BattleActor *actor, u8 *padRecordBytes) {
    extern s32 padPressedAll(u8 * p, s32 mask);
    extern s32 padDirectionPressedAll(u8 * p, s32 mask);
    extern s32 padDirectionRepeatedAll(u8 * p, s32 mask);
    extern s32 mainReadPackCurrentField(void);
    extern s32 esHudSetEffectPoolLayer(s32 value);
    extern void packDispatchUpdate(s32 step);
    extern s32 battleTargetPickByDirection(s32 kind, s32 unitIndex, s32 lo, s32 hi, s32 unitIndexCopy);
    extern void mainStepPackCurrent(s32 step);
    extern void battleActorSideSlotRange(BattleActor * actor, s32 side, s32 * lo, s32 * hi);
    extern void battleActorStoreAndRefresh(BattleActor * actor, s32 unitIndex);
    extern void queueRestartWithValue(BattleActor * actor, s32 value);
    extern void actorSetOwnerMode(s32 unit, s32 mode);
    extern void unitSetLinkedIndex(BattleActor * actor, s32 linkedIndex);
    s32 sideFirstSlot;
    s32 sideEndSlot;
    s32 unitIndex;
    s32 linkedIndex;
    u16 groupRepeated;

    if (padPressedAll(padRecordBytes, 0x40) != 0) {
        mainStepPackCurrent(0);
        seStartDefaultVoice(1);
    } else {
        groupRepeated = ((PadRecord *) padRecordBytes)->groupRepeated;
        if ((groupRepeated & 0x80) != 0) {
            packDispatchUpdate(6);
            seStartDefaultVoice(1);
        } else if ((groupRepeated & 0x20) != 0) {
            packDispatchUpdate(5);
            seStartDefaultVoice(1);
        } else if (padDirectionRepeatedAll(padRecordBytes, 0x1000) != 0) {
            packDispatchUpdate(1);
            seStartDefaultVoice(1);
        } else if (padDirectionRepeatedAll(padRecordBytes, 0x4000) != 0) {
            packDispatchUpdate(2);
            seStartDefaultVoice(1);
        }
    }
    unitIndex = actor->targetSlot;
    battleActorSideSlotRange(actor, 1, &sideFirstSlot, &sideEndSlot);
    if (padDirectionPressedAll(padRecordBytes, 0x8000)) {
        unitIndex = battleTargetPickByDirection(3, unitIndex, sideFirstSlot, sideEndSlot, unitIndex);
    } else if (padDirectionPressedAll(padRecordBytes, 0x2000)) {
        unitIndex = battleTargetPickByDirection(4, unitIndex, sideFirstSlot, sideEndSlot, unitIndex);
    }
    if (actor->targetSlot != unitIndex) {
        battleActorStoreAndRefresh(actor, unitIndex);
        battleCameraShotSet(1, actor, roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 1003),
                      gBattleEntrySourceFile, 1003);
        seStartDefaultVoice(1);
        publishEntryRecords();
        publishEntryRecord(actor->targetSlot);
        battleSourceMarkUnitSlots(actor->targetSlot);
    }
    esHudSetEffectPoolLayer(1);
    actorSetOwnerMode(roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 1013), 0);
    linkedIndex = mainReadPackCurrentField();
    unitSetLinkedIndex(actor, linkedIndex);
    if (padPressedAll(padRecordBytes, 0x20)) {
        switch (linkedIndex) {
        case 19:
            seStartDefaultVoice(2);
            battleResetToSlot(2);
            break;
        case 20:
            seStartDefaultVoice(2);
            battleResetToSlot(5);
            break;
        case 21:
            seStartDefaultVoice(2);
            battleResetToSlot(3);
            break;
        case 22:
            seStartDefaultVoice(2);
            battleResetToSlot(4);
            break;
        case 23:
            seStartDefaultVoice(2);
            battleResetToSlot(7);
            break;
        case 5:
            seStartDefaultVoice(2);
            queueRestartWithValue(actor, 5);
            seStartDefaultVoice(5);
            battleSourceEntryEnd();
            break;
        case 4:
            seStartDefaultVoice(2);
            queueRestartWithValue(actor, 4);
            seStartDefaultVoice(5);
            battleSourceEntryEnd();
            break;
        default:
            seStartDefaultVoice(3);
            break;
        }
    }
}

/* Follows jtbl_00ABB2B0, the jump table of roboTargetSelectByPad. */
const char gEntryAnimaLevelAssert[64] = "0 <= RPARAM(pCurrent)->animaLv && RPARAM(pCurrent)->animaLv < 4";

const int gEntryKindTable[12] = {
    0, 4, 2, 4, 13, 1, 4, 13,
    1, 0, 4, 2
};

const char gEntryRoboZeroName[8] = "pRobo0";

/* JP: 作戦設定 %d:%d %d%d
 * EN: Strategy setting %d:%d %d%d */
const char gEntryStrategyFormat[24] = "\xba" "\xee" "\xc0" "\xef" "\xc0" "\xdf" "\xc4" "\xea" " %d:%d %d%d";

/* The handlers of the battle menu: read as eight rows of three pointers (open, per frame, pad), see battleEntryHandlerSelect;
 * the [12][2] declaration only fixes the size. */
void entryHookNoop(void);
void entryPublishCurrent(s32 battleUnitHandle);
void battleActionMenuOpen(BattleActor *actor);
void battleActionTextRecordUpdate(BattleActor *actor);
void roboTargetSelectByPad(BattleActor *actor, u8 *slot);
void battleCommandMenuBuild(BattleActor *commandUnit);
void battleCommandMenuPadStep(BattleActor *actor, s32 padButtonsRecord);
void battleAnimaMenuOpen(BattleActor *actor);
void battleRestartMenuPadStep(BattleActor *actor, s32 padButtonsRecord);
void battleSpecialMenuOpen(BattleActor *actor);
void battleQueueRestartPadStep(BattleActor *actor, s32 padButtonsRecord);
void battleItemMenuOpen(BattleActor *actor);
void battleActionKindPadStep(BattleActor *actor, PadRecord *padRecord);
void battleActionTargetPadStep(BattleActor *actor, void *flagBlock);
void battleStrategyMenuBuild(EntryActor *actor);
void battleStrategyPadStep(EntryActor *actor, s32 pad);

void (*const gEntryHandlerTable[12][2])() = {
    { 0, 0 },
    { entryHookNoop, battleActionMenuOpen },
    { battleActionTextRecordUpdate, roboTargetSelectByPad },
    { battleCommandMenuBuild, 0 },
    { battleCommandMenuPadStep, battleAnimaMenuOpen },
    { 0, battleRestartMenuPadStep },
    { battleSpecialMenuOpen, 0 },
    { battleQueueRestartPadStep, battleItemMenuOpen },
    { 0, battleActionKindPadStep },
    { entryPublishCurrent, 0 },
    { battleActionTargetPadStep, battleStrategyMenuBuild },
    { 0, battleStrategyPadStep },
};

const char gEntryMenuCountAssert[56] = "pConstructor->nNum < (int)NUM_OF(pConstructor->aMenu)";

void setActorState(EntryActor *actor, s32 listKind);
s32 battleTextRecordAppend(BattleTextRecordTable *table, const char *firstText, const char *secondText, s32 thirdValue, s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue);
s32 battleEntryStateFlush(EntryActor *actor);

/* Builds the command menu of commandUnit in gEntryRecordTableB: each command from 6 up to 12 (up to 9 for a player) that has a technique becomes a text record, then the table is finished. */
void battleCommandMenuBuild(BattleActor *commandUnit) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 gEntryRecordTableB[0x608 / 4];
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    RoboCommandInfo commandInfo;
    s32 commandId;
    s32 commandEnd;

    setActorState((EntryActor *) gEntryRecordTableB, 1);
    commandId = 6;
    commandEnd = 0xC;
    if (roboCurrentIsPlayer(activeSourceTable->currentActor) != 0) {
        commandEnd = 9;
    }
    for (; commandId < commandEnd; commandId++) {
        queueGetCommandInfo(commandUnit, commandId, &commandInfo);
        if (commandInfo.hasTech != 0) {
            battleTextRecordAppend(gEntryRecordTableB, commandInfo.name, commandInfo.secondText, commandInfo.cost, commandId,
                          0, commandInfo.affordable);
        }
    }
    battleEntryStateFlush((EntryActor *) gEntryRecordTableB);
}

/* Command menu pad step of actor: the masks 0x1000 and 0x4000 pick a pack step; button 0x20 queues the current field's command when a command is affordable;
 * button 0x8 ends the entry; button 0x40 pops the queue, or re-enters the command list when it is empty. */
void battleCommandMenuPadStep(BattleActor *actor, s32 padButtonsRecord) {
    extern void battleEntryHandlerSelect(s32 commandId);
    RoboCommandInfo commandInfo;
    u32 currentPackField;
    s32 commandIndex;
    s32 found;

    currentPackField = mainReadPackCurrentField();
    if (padDirectionRepeatedAll(padButtonsRecord, 0x1000) != 0) {
        packDispatchUpdate(1);
        seStartDefaultVoice(1);
    } else if (padDirectionRepeatedAll(padButtonsRecord, 0x4000) != 0) {
        packDispatchUpdate(2);
        seStartDefaultVoice(1);
    }
    battleEntryInfoFromActor(actor, currentPackField);
    actorSetOwnerMode(roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 0x45A), 0);
    if (padPressedAll(padButtonsRecord, 0x20) != 0) {
        if (currentPackField == 0) {
            seStartDefaultVoice(3);
            return;
        }
        seStartDefaultVoice(2);
        seStartDefaultVoice(0x26);
        queuePush(actor, currentPackField);
        found = 0;
        for (commandIndex = 6; commandIndex < 0xC; commandIndex++) {
            queueGetCommandInfo(actor, commandIndex, &commandInfo);
            if (commandInfo.affordable != 0) {
                found = 1;
                break;
            }
        }
        if (found == 0) {
            queueAssertNotEmptyAndFlag(actor);
            seStartDefaultVoice(5);
            battleSourceEntryEnd();
            return;
        }
        battleEntryHandlerSelect(2);
        return;
    }
    if (padPressedAll(padButtonsRecord, 0x8) != 0) {
        if (queueIsEmpty(actor) == 0) {
            seStartDefaultVoice(5);
            battleSourceEntryEnd();
            queueAssertNotEmptyAndFlag(actor);
        }
    } else if (padPressedAll(padButtonsRecord, 0x40) != 0) {
        seStartDefaultVoice(8);
        if (queueIsEmpty(actor) == 0) {
            battleEntryInfoFromActor(actor, 0);
            queuePop(actor);
            battleEntryHandlerSelect(2);
            return;
        }
        battleEntryInfoFromOwner(actor);
        mainActorPrepare();
        battleEntryHandlerSelect(1);
    }
}

/* Opens the Anima menu of actor (the mode menu): texts 0xC to 0xE for the modes its owner has, then the table is finished. */
void battleAnimaMenuOpen(BattleActor *actor) {
    extern void battleCameraShotSet(s32, void *, void *, const char *, s32);
    extern u8 gEntryRecordTableB[0x608];
    extern s32 roboParamCanStartMode(BattleActor * actor, s32 mode);
    void *battleUnit;

    battleUnit = roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 0x4A8);
    battleCameraShotSet(0xE, actor, battleUnit, gBattleEntrySourceFile, 0x4A8);
    battleActorFaceHome(actor, 1);
    battleActorRequestSlotState(actor);
    setActorState((EntryActor *) gEntryRecordTableB, 5);
    if ((((EntryActor *) actor)->owner != 0 ? ((EntryActor *) actor)->owner->stats : 0)->modeNumber > 0) {
        battleTextRecordAppendTemplate(gEntryRecordTableB, 0xC, roboParamCanStartMode(actor, 1));
    }
    if ((((EntryActor *) actor)->owner != 0 ? ((EntryActor *) actor)->owner->stats : 0)->modeNumber >= 2) {
        battleTextRecordAppendTemplate(gEntryRecordTableB, 0xD, roboParamCanStartMode(actor, 2));
    }
    if ((((EntryActor *) actor)->owner != 0 ? ((EntryActor *) actor)->owner->stats : 0)->modeNumber >= 3) {
        battleTextRecordAppendTemplate(gEntryRecordTableB, 0xE, roboParamCanStartMode(actor, 3));
    }
    battleEntryStateFlush((EntryActor *) gEntryRecordTableB);
}

u32 mainReadPackCurrentField(void);
s32 padDirectionRepeatedAll(s32 padButtonsRecord, s32 mask);
void packDispatchUpdate(s32 mode);
void battleSourceEntryEnd(void);
void startActorEntry(EntryActor *actor);

/* Restart menu pad step of actor: 0x1000 and 0x4000 pick a pack step; button 0x20 restarts the queue with the current pack field when it is 0xC to 0xE;
 * button 0x40 starts the actor entry. */
void battleRestartMenuPadStep(BattleActor *actor, s32 padButtonsRecord) {
    u32 currentPackField;

    currentPackField = mainReadPackCurrentField();
    if (padDirectionRepeatedAll(padButtonsRecord, 0x1000) != 0) {
        packDispatchUpdate(1);
        seStartDefaultVoice(1);
        return;
    }
    if (padDirectionRepeatedAll(padButtonsRecord, 0x4000) != 0) {
        packDispatchUpdate(2);
        seStartDefaultVoice(1);
        return;
    }
    if (padPressedAll(padButtonsRecord, 0x20) != 0) {
        if (currentPackField >= 0xF) {
            return;
        }
        if (currentPackField < 0xC) {
            return;
        }
        queueRestartWithValue(actor, currentPackField);
        seStartDefaultVoice(2);
        seStartDefaultVoice(5);
        battleSourceEntryEnd();
        return;
    }
    if (padPressedAll(padButtonsRecord, 0x40) == 0) {
        return;
    }
    seStartDefaultVoice(8);
    startActorEntry((EntryActor *) actor);
}

void mainStepPackCurrent(s32 packIndex);

/* Opens the special attack menu of actor (the key menu): the key records (three for a battleKey below 0x12, else one) are appended with their two texts, level and mode-active flag, then the pack steps to the active mode. */
void battleSpecialMenuOpen(BattleActor *actor) {
    extern s32 gEntryRecordTableB[0x608 / 4];
    extern s32 battleCameraShotSet(s32, void *, void *, const char *, s32);
    extern s32 roboKeySpecialTechGet(BattleActor * actor, s32 index);
    extern s32 roboModeIsActive(BattleActor * actor, s32 index);
    extern s32 specialAttackLevelGet(s32 battleKey, s32 record);
    extern s8 *battleSpecialEntryTextGet(s32 record, s32 which);
    BattleStats *stats;
    void *battleUnit;
    s32 keyCount;
    s32 entryIndex;
    s32 keyRecord;
    s32 level;
    s32 modeIsActive;
    s8 *firstText;
    s8 *secondText;
    s32 modeOk;

    keyCount = 1;
    battleUnit = roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 0x4EE);
    battleCameraShotSet(0xF, actor, battleUnit, gBattleEntrySourceFile, 0x4EE);
    battleActorFaceHome(actor, 1);
    battleActorRequestSlotState(actor);
    stats = 0;
    if (actor->battleUnit != 0) {
        stats = actor->battleUnit->stats;
    }
    modeOk = stats->activeMode >= 0;
    if (modeOk) {
        stats = 0;
        if (actor->battleUnit != 0) {
            stats = actor->battleUnit->stats;
        }
        modeOk = stats->activeMode < 4;
    }
    if (!modeOk) {
        assertFailed(gEntryAnimaLevelAssert, gBattleEntrySourceFile, 0x4F4);
    }
    entryIndex = 0;
    setActorState((EntryActor *) gEntryRecordTableB, 6);
    if (actor->battleKey < 0x12U) {
        keyCount = 3;
    }
    if (keyCount > 0) {
        do {
            keyRecord = roboKeySpecialTechGet(actor, entryIndex);
            if (keyRecord != 0) {
                firstText = battleSpecialEntryTextGet(keyRecord, 0);
                secondText = battleSpecialEntryTextGet(keyRecord, 1);
                level = specialAttackLevelGet(actor->battleKey, keyRecord);
                modeIsActive = roboModeIsActive(actor, entryIndex + 1);
                battleTextRecordAppend(gEntryRecordTableB, firstText, secondText, level, entryIndex + 0xF, 0,
                              modeIsActive);
            }
            entryIndex += 1;
        } while (entryIndex < keyCount);
    }
    battleEntryStateFlush((EntryActor *) gEntryRecordTableB);
    stats = 0;
    if (actor->battleUnit != 0) {
        stats = actor->battleUnit->stats;
    }
    mainStepPackCurrent(stats->activeMode - 1);
}

/* Queue restart pad step of actor: 0x1000 and 0x4000 pick a pack step; button 0x20 restarts the queue with a non-zero current pack field (else voice 3);
 * button 0x40 starts the actor entry. */
void battleQueueRestartPadStep(BattleActor *actor, s32 padButtonsRecord) {
    u32 currentPackField;

    currentPackField = mainReadPackCurrentField();
    if (padDirectionRepeatedAll(padButtonsRecord, 0x1000) != 0) {
        packDispatchUpdate(1);
        seStartDefaultVoice(1);
        return;
    }
    if (padDirectionRepeatedAll(padButtonsRecord, 0x4000) != 0) {
        packDispatchUpdate(2);
        seStartDefaultVoice(1);
        return;
    }
    if (padPressedAll(padButtonsRecord, 0x20) != 0) {
        if (currentPackField != 0) {
            queueRestartWithValue(actor, currentPackField);
            seStartDefaultVoice(2);
            seStartDefaultVoice(5);
            battleSourceEntryEnd();
            return;
        }
        seStartDefaultVoice(3);
        return;
    }
    if (padPressedAll(padButtonsRecord, 0x40) == 0) {
        return;
    }
    seStartDefaultVoice(8);
    startActorEntry((EntryActor *) actor);
}

void esHudSetCommandListLayer(s32 mode);
void esHudSetSheetFrameLayer(s32 mode);
void esHudSetKeyGuideLayer(s32 mode);
void esHudSetGaugeLayer(s32 mode);

/* Opens the item menu of actor (the ready-slot menu): every ready slot (1 to 0x40) is appended with its two texts, and the pack steps to the row of the current command. */
void battleItemMenuOpen(BattleActor *actor) {
    extern s32 battleCameraShotSet(s32, void *, void *, const char *, s32);
    extern s32 gEntryRecordTableB[0x608 / 4];
    extern s32 esHudSetUnitPanelLayer(s32, s32);
    s32 slot;
    s32 readyValue;
    s32 commandIndex;
    s32 visibleIndex;
    s32 selectedIndex;
    void *battleUnit;
    const char *name;
    const char *secondText;

    visibleIndex = 0;
    selectedIndex = 0;
    commandIndex = unitGetCommandIndex(actor);
    battleUnit = roboBattleUnitGet(actor->targetSlot, gBattleEntrySourceFile, 0x53C);
    battleCameraShotSet(0x10, actor, battleUnit, gBattleEntrySourceFile, 0x53C);
    battleActorFaceHome(actor, 1);
    battleActorRequestSlotState(actor);
    setActorState((EntryActor *) gEntryRecordTableB, 2);
    slot = 1;
    do {
        if (itemReadyCountGet(slot, &readyValue) != 0 && readyValue > 0) {
            name = battleItemRecordTextGet(slot, 0);
            secondText = battleItemRecordTextGet(slot, 1);
            battleTextRecordAppend(gEntryRecordTableB, name, secondText, readyValue, slot, 0, 1);
            if (slot == commandIndex) {
                selectedIndex = visibleIndex;
            }
            visibleIndex += 1;
        }
        slot += 1;
    } while (slot < 0x41);
    battleEntryStateFlush((EntryActor *) gEntryRecordTableB);
    mainStepPackCurrent(selectedIndex);
    esHudSetCommandListLayer(1);
    esHudSetSheetFrameLayer(1);
    esHudSetKeyGuideLayer(1);
    esHudSetGaugeLayer(0);
    esHudSetUnitPanelLayer(5, 0);
    esHudSetEffectPoolLayer(0);
}

/* Action pad step of actor: the group repeat flags 0x80 and 0x20 and the held masks 0x1000, 0x4000, 0x2000 and 0x8000 pick a pack step; button 0x40 starts the actor entry.
 * Otherwise the action kind is read from the pack field and kept in the source table; button 0x20 then selects its target. */
void battleActionKindPadStep(BattleActor *actor, PadRecord *padRecord) {
    extern BattleSourceTable gBattleSourceTable;
    extern void esHudSetCommandListLayer(s32 mode);
    extern void battleEntryHandlerSelect(s32 commandId);
    extern void unitSetCommandIndex(BattleActor * actor, s32 index);
    extern s32 unitGetCommandTarget(BattleActor * actor, s32 kind);
    BattleSourceTable *sourceTable;
    s32 actionKind;
    s32 activeIndex;

    sourceTable = &gBattleSourceTable;
    if ((padRecord->groupRepeated & 0x80) != 0) {
        packDispatchUpdate(6);
        seStartDefaultVoice(1);
        return;
    }
    if ((padRecord->groupRepeated & 0x20) != 0) {
        packDispatchUpdate(5);
        seStartDefaultVoice(1);
        return;
    }
    if (padDirectionRepeatedAll((s32) padRecord, 0x1000) != 0) {
        packDispatchUpdate(1);
        seStartDefaultVoice(1);
        return;
    }
    if (padDirectionRepeatedAll((s32) padRecord, 0x4000) != 0) {
        packDispatchUpdate(2);
        seStartDefaultVoice(1);
        return;
    }
    if (padDirectionRepeatedAll((s32) padRecord, 0x2000) != 0) {
        packDispatchUpdate(3);
        seStartDefaultVoice(1);
        return;
    }
    if (padDirectionRepeatedAll((s32) padRecord, 0x8000) != 0) {
        packDispatchUpdate(4);
        seStartDefaultVoice(1);
        return;
    }
    if (padPressedAll(padRecord, 0x40) != 0) {
        seStartDefaultVoice(8);
        startActorEntry((EntryActor *) actor);
        return;
    }
    actionKind = mainReadPackCurrentField();
    sourceTable->currentActionKind = actionKind;
    unitSetCommandIndex(actor, actionKind);
    if (padPressedAll(padRecord, 0x20) == 0) {
        return;
    }
    if (sourceTable->currentActionKind == 0) {
        seStartDefaultVoice(3);
        return;
    }
    seStartDefaultVoice(2);
    activeIndex = unitGetCommandTarget(actor, sourceTable->currentActionKind);
    sourceTable->currentActiveIndex = activeIndex;
    mainActorPrepare();
    esHudSetCommandListLayer(0);
    battleEntryHandlerSelect(6);
}

void publishEntryRecord(s32 unitIndex);
s32 esHudSetEffectPoolLayer(s32);
void battleSourceMarkUnitSlots(s32 index);
s32 battleUnitSetStatValue(s32, s32, s32);

/* Sends the unit action (0x12 for action kind 0x1A, else 0x11), publishes the records and sets the stat value of the current source. */
void entryPublishCurrent(s32 battleUnitHandle) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 esHudSetUnitPanelLayer(s32, s32);
    extern s32 battleCameraShotSet(s32, s32, s32, s32 *, s32);
    BattleSourceTable *activeSourceTable = &gBattleSourceTable;
    s32 activeIndex;
    CombatCommand *actionStat;

    actionStat = battleItemRecordGet(activeSourceTable->currentActionKind);
    activeIndex = activeSourceTable->currentActiveIndex;
    if (activeSourceTable->currentActionKind == 0x1A) {
        battleCameraShotSet(0x12, battleUnitHandle, 0, &gBattleEntrySourceFile, 0x5BC);
    } else {
        battleCameraShotSet(0x11, battleUnitHandle, 0, &gBattleEntrySourceFile, 0x5BE);
    }
    if (actionStat->flags & ITEM_TARGETS_PARTY) {
        esHudSetUnitPanelLayer(5, 0);
    }
    publishEntryRecords();
    publishEntryRecord(activeIndex);
    battleUnitSetStatValue(battleUnitHandle, activeSourceTable->currentActionKind, activeSourceTable->currentActiveIndex);
    battleSourceMarkUnitSlots(activeIndex);
    esHudSetEffectPoolLayer(1);
}

/* Moves the action target of actor by the pad flag block: a group target (0x8) sets the owner mode of each unit of the entry range; otherwise the target moves within its side (0x8000, 0x2000).
 * Button 0x40 ends the action, button 0x20 queues the chosen action. */
void battleActionTargetPadStep(BattleActor *actor, void *padFlagBlock) {
    extern BattleSourceTable gBattleSourceTable;
    BattleSourceTable *sourceTable;
    extern s32 padDirectionPressedAll(void *flagBlock, s32 mask);
    extern void battleActorSideSlotRange(BattleActor * actor, s32 advance, s32 * sideFirstSlot,
                                         s32 * sideEndSlot);
    extern s32 battleTargetPickByDirection(s32 mode, s32 index, s32 firstSlot, s32 endSlot, s32 index2);
    CombatCommand *actionCommand;
    s32 notPlayer;
    const int *entryKindRange;
    s32 side;
    s32 sideFirstSlot;
    s32 sideEndSlot;
    s32 unitIndex;
    s32 activeIndex;
    void *battleUnit;
    EntryActor *target;

    sourceTable = &gBattleSourceTable;
    actionCommand = battleItemRecordGet(sourceTable->currentActionKind);
    notPlayer = roboCurrentIsPlayer(actor) == 0;
    entryKindRange = gEntryKindTable + 6 * notPlayer + 3 * (!(actionCommand->flags & 1));
    if ((actionCommand->flags & 8) != 0) {
        unitIndex = entryKindRange[0];
        while (unitIndex < entryKindRange[1]) {
            battleUnit = roboBattleUnitGet(unitIndex++, gBattleEntrySourceFile, 0x5E1);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                actorSetOwnerMode(battleUnit, entryKindRange[2]);
            }
        }
    } else {
        activeIndex = sourceTable->currentActiveIndex;
        side = (actionCommand->flags & 2) != 0;
        battleActorSideSlotRange(actor, side, &sideFirstSlot, &sideEndSlot);
        if (padDirectionPressedAll(padFlagBlock, 0x8000) != 0) {
            activeIndex = battleTargetPickByDirection(3, activeIndex, sideFirstSlot, sideEndSlot, activeIndex);
        } else if (padDirectionPressedAll(padFlagBlock, 0x2000) != 0) {
            activeIndex = battleTargetPickByDirection(4, activeIndex, sideFirstSlot, sideEndSlot, activeIndex);
        }
        target = roboBattleUnitGet(activeIndex, gBattleEntrySourceFile, 0x5F8);
        if (sourceTable->currentActiveIndex != activeIndex) {
            seStartDefaultVoice(1);
            publishEntryRecords();
            publishEntryRecord(activeIndex);
            battleUnitSetStatValue((s32) actor, sourceTable->currentActionKind, activeIndex);
            battleSourceMarkUnitSlots(activeIndex);
        }
        sourceTable->currentActiveIndex = activeIndex;
        if (side != 0) {
            actorSetOwnerMode(target, 0);
        } else {
            actorSetOwnerMode(target, 2);
        }
    }
    if (padDirectionPressedAll(padFlagBlock, 0x40) != 0) {
        seStartDefaultVoice(8);
        battleEntryHandlerSelect(5);
    } else if (padDirectionPressedAll(padFlagBlock, 0x20) != 0) {
        seStartDefaultVoice(2);
        queueRestartWithValue(actor, 0x12);
        queueSetPair(actor, sourceTable->currentActionKind, sourceTable->currentActiveIndex);
        seStartDefaultVoice(5);
        battleSourceEntryEnd();
    }
}

s32 battleTextRecordAppendTemplate(BattleTextRecordTable *table, u32 templateIndex, s32 usesFlagValue);
void battleEntryHandlerSelect(s32 index);

typedef enum SnapshotActive {
    SNAPSHOT_INACTIVE = 0,
    SNAPSHOT_ACTIVE = 1
} SnapshotActive;

typedef struct UnitSnapshot {
    const char *messageParam; /* +0x00: the actor's messageParam */
    s32 hp;                   /* +0x04: the unit's stats hp */
    s32 maxHp;                /* +0x08 */
    s32 ep;                   /* +0x0C */
    s32 maxEp;                /* +0x10 */
    s32 currentPoints;        /* +0x14 */
    s32 modeCost;             /* +0x18: roboParamCurrentModeCost of the actor */
    s32 activeMode;           /* +0x1C */
    u8 unmodeled_20[0x24 - 0x20];
    s32 battleKey;         /* +0x24 */
    SnapshotActive active; /* +0x28: the actor's active flag */
    s32 statWord24;        /* +0x2C: the stats word at +0x24 */
    s32 rowMask1;          /* +0x30 */
    s32 rowMask0;          /* +0x34 */
    u8 resist[5];          /* +0x38 */
    u8 unmodeled_3D[0x40 - 0x3D];
} UnitSnapshot;

void roboBattleFirstTwoFind(EntryActor **first, EntryActor **second);
s32 packSetModeAndArm(s32 mode);
s32 mainSelectEntry(s32 *table);
extern s32 gEntryStateTable[0x48 / 4];

/* Builds the strategy menu (the state table) of the two entries of actor: their label texts (string table 0x2B to 0x32), their message params, and the slot index of each stat (matched against the owner's unk_8E).
 * Then mainSelectEntry runs and packSetModeAndArm(7) follows. */
void battleStrategyMenuBuild(EntryActor *actor) {
    EntryActor *actors[2];
    BattleStats *stats;
    s32 *cursor;
    s32 *stateSlots;
    s32 *stateTable;
    char **labels;
    s32 battleUnitHandle;
    s32 i;

    battleUnitHandle = roboBattleUnitGet(actor->entryId, gBattleEntrySourceFile, 0x627);
    battleCameraShotSet(0xF, actor, battleUnitHandle, gBattleEntrySourceFile, 0x627);
    battleActorFaceHome(actor, 1);
    battleActorRequestSlotState(actor);
    if ((actor->owner != 0 ? actor->owner->stats : 0)->activeMode < 0 ||
        (actor->owner != 0 ? actor->owner->stats : 0)->activeMode >= 4) {
        assertFailed(gEntryAnimaLevelAssert, gBattleEntrySourceFile, 0x62D);
    }
    roboBattleFirstTwoFind(&actors[0], &actors[1]);
    memset(gEntryStateTable, 0, 0x48);
    labels = (char **) gEntryStateTable;
    if (actors[0] == 0) {
        assertFailed(gEntryRoboZeroName, gBattleEntrySourceFile, 0x634);
    }
    labels[2] = stringTableEntryGet(0x2B);
    labels[6] = stringTableEntryGet(0x2F);
    gEntryStateTable[10] = 0;
    labels[3] = stringTableEntryGet(0x2C);
    labels[7] = stringTableEntryGet(0x30);
    gEntryStateTable[11] = 1;
    labels[4] = stringTableEntryGet(0x2D);
    labels[8] = stringTableEntryGet(0x31);
    gEntryStateTable[12] = 2;
    labels[5] = stringTableEntryGet(0x2E);
    labels[9] = stringTableEntryGet(0x32);
    gEntryStateTable[0] = (s32) actors[0]->messageParam;
    gEntryStateTable[13] = 3;
    cursor = &gEntryStateTable[10];
    for (i = 0; i < 4; i++) {
        stats = actors[0]->owner != 0 ? actors[0]->owner->stats : 0;
        stateTable = gEntryStateTable;
        if (stats->unk_8E == cursor[i]) {
            stateTable[14] = i;
            break;
        }
    }
    if (actors[1] != 0) {
        gEntryStateTable[1] = (s32) actors[1]->messageParam;
        cursor = &gEntryStateTable[10];
        for (i = 0; i < 4; i++) {
            stats = actors[1]->owner != 0 ? actors[1]->owner->stats : 0;
            stateSlots = gEntryStateTable;
            if (stats->unk_8E == cursor[i]) {
                stateSlots[15] = i;
                break;
            }
        }
    }
    mainSelectEntry(gEntryStateTable);
    packSetModeAndArm(7);
}

void roboStrategyLinesPlay(EntryActor *first, EntryActor *second);

/* Strategy pad step of actor: 0x1000, 0x4000, 0x2000 and 0x8000 pick a pack step; button 0x20 stores the chosen strategy in both entries' owners and starts the entry; button 0x40 starts the actor entry. */
void battleStrategyPadStep(EntryActor *actor, s32 padButtonsRecord) {
    EntryActor *actors[2];
    BattleStats *stats;
    EntryActor *first;
    EntryActor *second;

    mainReadPackCurrentField();
    if (padDirectionRepeatedAll(padButtonsRecord, 0x1000)) {
        packDispatchUpdate(1);
        seStartDefaultVoice(1);
    } else if (padDirectionRepeatedAll(padButtonsRecord, 0x4000)) {
        packDispatchUpdate(2);
        seStartDefaultVoice(1);
    } else if (padDirectionRepeatedAll(padButtonsRecord, 0x2000)) {
        packDispatchUpdate(3);
        seStartDefaultVoice(1);
    } else if (padDirectionRepeatedAll(padButtonsRecord, 0x8000)) {
        packDispatchUpdate(4);
        seStartDefaultVoice(1);
    } else if (padPressedAll(padButtonsRecord, 0x20)) {
        roboBattleFirstTwoFind(&actors[0], &actors[1]);
        debugLogSourcePosition(gBattleEntrySourceFile, 0x67A, gEntryStrategyFormat, gEntryStateTable[14],
                      gEntryStateTable[16], gEntryStateTable[15], gEntryStateTable[17]);
        first = actors[0];
        stats = first->owner != 0 ? first->owner->stats : 0;
        stats->unk_8E = gEntryStateTable[16];
        second = actors[1];
        if (second != 0) {
            stats = second->owner != 0 ? second->owner->stats : 0;
            stats->unk_8E = gEntryStateTable[17];
        }
        roboStrategyLinesPlay(first, second);
        startActorEntry(actor);
    } else if (padPressedAll(padButtonsRecord, 0x40)) {
        seStartDefaultVoice(8);
        startActorEntry(actor);
    }
}

typedef void (*EntryHandler)(s32);

/* Stores the slot of gEntryHandlerTable[index] in the battle source table, then calls its handler with the current actor. */
void battleEntryHandlerSelect(s32 index) {
    extern BattleSourceTable gBattleSourceTable;
    EntryHandler *handlerSlot = (EntryHandler *) gEntryHandlerTable + index * 3;

    gBattleSourceTable.callbacks = (BattleSourceCallbacks *) handlerSlot;
    if (*handlerSlot != 0) {
        (*handlerSlot)((s32) gBattleSourceTable.currentActor);
    }
}

s32 mainClearPackStateB();

/* Starts the default voice 4, clears pack state B and resets the action slot. */
void battleResetToSlot(s32 actionSlot) {
    seStartDefaultVoice(4);
    mainClearPackStateB();
    battleEntryHandlerSelect(actionSlot);
}

s32 mainActorPrepare();

/* Starts the actor's entry: prepares it, sends its unit to the entry action and resets slot 1. */
void startActorEntry(EntryActor *actor) {
    extern BattleSourceTable gBattleSourceTable;
    extern s32 battleCameraShotSet(s32, void *, void *, void *, s32);
    void *actorUnitSlot;
    gBattleSourceTable.actorEntryStarted = 1;
    mainActorPrepare();
    actorUnitSlot = roboBattleUnitGet(actor->entryId, gBattleEntrySourceFile, 0x6B8);
    battleCameraShotSet(1, actor, actorUnitSlot, gBattleEntrySourceFile, 0x6B8);
    battleEntryHandlerSelect(1);
}

/* 1 when the slot entry targets through commandArgA. */
s32 entryRecordIsMarked(s32 entryNumber) {
    return (battleItemRecordGet(entryNumber)->flags & BATTLE_SLOT_TARGETS_ARG_A) != 0;
}

/* Sets the list kind of the actor's text record table and clears its record count. */
void setActorState(EntryActor *actor, s32 listKind) {
    actor->textRecordCount = 0;
    actor->textListKind = listKind;
}

void setBattleEntryRecord(BattleTextRecord *textRecords, s32 textRecordIndex, const char *firstText, const char *secondText, s32 thirdValue, s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue);

/* Appends a text record to the table and returns its index. */
s32 battleTextRecordAppend(BattleTextRecordTable *recordTable, const char *firstText, const char *secondText, s32 thirdValue,
                  s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue) {
    s32 recordIndex;

    if (recordTable->recordCount >= BATTLE_TEXT_RECORD_COUNT) {
        assertFailed(gEntryMenuCountAssert, gBattleEntrySourceFile, 1746);
    }
    recordIndex = recordTable->recordCount++;
    setBattleEntryRecord(recordTable->records, recordIndex, firstText, secondText, thirdValue, flaggedValue,
                         fallbackValue, usesFlagValue);
    return recordIndex;
}

/* Fills text record textRecordIndex: its two texts, the third value, then the flagged value (usesFlagValue) or the fallback. */
void setBattleEntryRecord(BattleTextRecord *textRecords, s32 textRecordIndex, const char *firstText, const char *secondText, s32 thirdValue, s32 flaggedValue, s32 fallbackValue, s32 usesFlagValue) {
    BattleTextRecord *textRecord;

    if (textRecordIndex >= BATTLE_TEXT_RECORD_COUNT) {
        assertFailed("nRow < (int)NUM_OF(pConstructor->aMenu)", gBattleEntrySourceFile, 0x6DE);
    }
    textRecord = &textRecords[textRecordIndex];
    textRecord->firstText = firstText;
    textRecord->secondText = secondText;
    if (usesFlagValue != 0) {
        textRecord->selectedValue = flaggedValue;
        textRecord->thirdValue = thirdValue;
        textRecord->usesFlagValue = 1;
        return;
    }
    textRecord->thirdValue = thirdValue;
    textRecord->usesFlagValue = 0;
    textRecord->selectedValue = fallbackValue;
}

/* Forwards the text record count and list kind of the actor to the callbacks: a non-zero list kind goes through packAppendCallsModeB first. */
s32 battleEntryStateFlush(EntryActor *actor) {
    extern s32 packAppendCallsModeB(EntryActor *, s32);
    extern s32 packAppendCallsModeA(EntryActor *, s32);
    extern s32 packSetModeAndArm(s32);

    if (actor->textListKind != 0) {
        packAppendCallsModeB(actor, actor->textRecordCount);
        return packSetModeAndArm(actor->textListKind);
    }
    return packAppendCallsModeA(actor, actor->textRecordCount);
}

extern const char gEntryTemplateAssertMessage[16];

/* Appends the text record of entry template templateIndex (its two texts and flagged value, with usesFlagValue) to the table and returns its index. */
s32 battleTextRecordAppendTemplate(BattleTextRecordTable *recordTable, u32 templateIndex, s32 usesFlagValue) {
    const EntryTemplate *templateEntry;
    const char *firstText;
    const char *secondText;
    s32 recordIndex;

    if (templateIndex >= ENTRY_TEMPLATE_COUNT) {
        assertFailed(gEntryTemplateAssertMessage, gBattleEntrySourceFile, 1793);
    }
    templateEntry = &gEntryTemplateTable[templateIndex];
    if (recordTable->recordCount >= BATTLE_TEXT_RECORD_COUNT) {
        assertFailed(gEntryMenuCountAssert, gBattleEntrySourceFile, 1796);
    }
    recordIndex = recordTable->recordCount++;
    firstText = stringTableEntryGet(templateEntry->firstTextIndex);
    secondText = stringTableEntryGet(templateEntry->secondTextIndex);
    setBattleEntryRecord(recordTable->records, recordIndex, firstText, secondText, 0, templateEntry->flaggedValue, 0,
                         usesFlagValue);
    return recordIndex;
}

const char gEntryTemplateAssertMessage[16] = "eCmd < RCMD_NUM";

const char gEntryInfoCountAssert[32] = "nNum <= (int)NUM_OF(aInfo)";

const char gEntryZeroName[8] = "0";

/* Fills text record textRecordIndex from entry template templateIndex, its two texts through stringTableEntryGet. */
void setEntryRecordFromTemplate(BattleTextRecord *textRecords, s32 textRecordIndex, u32 templateIndex, s32 usesFlagValue) {
    const char *firstText;
    const EntryTemplate *templateEntry;
    const char *secondText;

    if (templateIndex >= ENTRY_TEMPLATE_COUNT) {
        assertFailed(gEntryTemplateAssertMessage, gBattleEntrySourceFile, 0x711);
    }
    templateEntry = &gEntryTemplateTable[templateIndex];
    firstText = stringTableEntryGet(templateEntry->firstTextIndex);
    secondText = stringTableEntryGet(templateEntry->secondTextIndex);
    setBattleEntryRecord(textRecords, textRecordIndex, firstText, secondText, 0, templateEntry->flaggedValue, 0, usesFlagValue);
}

void *memset(void *destination, int value, unsigned int count);
s32 roboParamCurrentModeCost(BattleActor *actor);

/* Fills the snapshot of one battle actor: its message, the unit's stats, the row masks, the resist bytes and the mode values. */
void battleUnitSnapshotFill(UnitSnapshot *snapshot, BattleActor *actor) {
    BattleUnitSide *battleUnit;
    BattleStats *modeStats;

    battleUnit = actor->battleUnit;
    memset(snapshot, 0, sizeof(UnitSnapshot));
    snapshot->messageParam = actor->name;
    snapshot->hp = battleUnit->stats->hp;
    snapshot->maxHp = battleUnit->stats->maxHp;
    snapshot->ep = battleUnit->stats->ep;
    snapshot->maxEp = battleUnit->stats->maxEp;
    snapshot->rowMask1 = calcStatRowMask(battleUnit, 1);
    snapshot->rowMask0 = calcStatRowMask(battleUnit, 0);
    snapshot->resist[0] = calcStatGet(battleUnit, 1, 0x1000) == 0 ? battleUnit->stats->resist[0] : 2;
    snapshot->resist[1] = battleUnit->stats->resist[1];
    snapshot->resist[2] = battleUnit->stats->resist[2];
    snapshot->resist[3] = battleUnit->stats->resist[3];
    snapshot->resist[4] = battleUnit->stats->resist[4];
    snapshot->statWord24 = battleUnit->stats->unk_24;
    modeStats = actor->battleUnit != 0 ? actor->battleUnit->stats : 0;
    if (modeStats->modeNumber == 0) {
        snapshot->currentPoints = 0;
        snapshot->modeCost = 0;
    } else {
        snapshot->currentPoints = battleUnit->stats->currentPoints;
        snapshot->modeCost = roboParamCurrentModeCost(actor);
    }
    snapshot->active = actor->isLeader;
    snapshot->activeMode = battleUnit->stats->activeMode;
    snapshot->battleKey = actor->battleKey;
}

s32 targetPanelInfoLevelSet();
s32 esReticlePoint();
s32 roboParamSumMatching();

/* Sets the owner mode of the actor's owner. Mode 0 plays playback mode 3 when roboParamSumMatching is set, else 2; other modes play 0. */
void actorSetOwnerMode(EntryActor *actor, s32 ownerMode) {
    s32 ownerHandle;
    EntryOwner *owner;

    owner = actor->owner;
    ownerHandle = 0;
    if (owner != 0) {
        ownerHandle = owner->battleUnitHandle;
    }
    esReticlePoint(ownerHandle, ownerMode);
    if (ownerMode == 0) {
        if (roboParamSumMatching(0xB, 2, 0) != 0) {
            targetPanelInfoLevelSet(3);
            return;
        }
        targetPanelInfoLevelSet(2);
        return;
    }
    targetPanelInfoLevelSet(0);
}

extern unsigned char entryCompareKey[];
void xglRotTransPersScreen(s32 *out, s32 unused0, void *pos, s32 unused1);
void qsort(void *base, s32 count, s32 size, void *compare);

typedef struct PairRecord {
    s32 index;
    f32 delta;
} PairRecord;

/* Picks the unit that the target moves to from startIndex in direction: 5 and 6 step through the range with wrap-around to the next or previous unit with a handle;
 * 1 to 4 pick the nearest unit on screen (1 and 2 compare Y, 3 and 4 compare X). Returns fallback when no unit fits. */
s32 battleTargetPickByDirection(u32 direction, s32 startIndex, s32 rangeStart, s32 rangeEnd, s32 fallback) {
    PairRecord candidates[11];
    f32 origin[3];
    s32 screen[3];
    f32 position[3];
    s32 candidateCount;
    s32 i;
    s32 candidateIndex;
    s32 rangeStep;
    s32 pick;
    s32 rangeCount;
    BattleActor *battleUnit;
    f32 delta;

    rangeCount = rangeEnd - rangeStart;
    if (direction == 0) {
        return fallback;
    }
    if (direction == 5 || direction == 6) {
        rangeStep = direction == 5 ? 1 : -1;
        candidateIndex = startIndex;
        for (i = 0; i < rangeCount; i++) {
            candidateIndex += rangeStep;
            if (candidateIndex >= rangeEnd) {
                candidateIndex -= rangeCount;
            }
            if (candidateIndex < rangeStart) {
                candidateIndex += rangeCount;
            }
            if (startIndex != candidateIndex &&
                battleActorHasUnitHandle(roboBattleUnitGet(candidateIndex, gBattleEntrySourceFile, 0x75F)) != 0) {
                return candidateIndex;
            }
        }
    } else {
        candidateCount = 0;
        if (rangeCount >= 0xB) {
            assertFailed(gEntryInfoCountAssert, gBattleEntrySourceFile, 0x76A);
        }
        battleUnit = roboBattleUnitGet(startIndex, gBattleEntrySourceFile, 0x76C);
        xglRotTransPersScreen(screen, 0, (u8 *) battleUnit + 0x20, 0);
        origin[0] = (f32) screen[0];
        origin[1] = (f32) screen[1];
        origin[2] = (f32) screen[2];
        for (i = rangeStart; i < rangeEnd; i++) {
            battleUnit = roboBattleUnitGet(i, gBattleEntrySourceFile, 0x774);
            if (battleActorHasUnitHandle(battleUnit) != 0 && i != startIndex) {
                xglRotTransPersScreen(screen, 0, (u8 *) battleUnit + 0x20, 0);
                position[0] = (f32) screen[0];
                position[1] = (f32) screen[1];
                position[2] = (f32) screen[2];
                delta = 0.0f;
                switch (direction) {
                case 1:
                    delta = -(position[1] - origin[1]);
                    break;
                case 2:
                    delta = position[1] - origin[1];
                    break;
                case 3:
                    delta = -(position[0] - origin[0]);
                    break;
                case 4:
                    delta = position[0] - origin[0];
                    break;
                default:
                    assertFailed(gEntryZeroName, gBattleEntrySourceFile, 0x78F);
                    break;
                }
                if (delta != 0.0f) {
                    candidates[candidateCount].index = i;
                    candidates[candidateCount].delta = delta;
                    candidateCount += 1;
                }
            }
        }
        if (candidateCount == 1) {
            return candidates[0].index;
        }
        if (candidateCount >= 2) {
            pick = -1;
            qsort(candidates, candidateCount, 8, entryCompareKey);
            for (i = 0; i < candidateCount; i++) {
                if (candidates[i].delta >= 0.0f) {
                    pick = i;
                    break;
                }
            }
            if (pick == -1) {
                pick = 0;
            }
            return candidates[pick].index;
        }
    }
    return fallback;
}

/* .bss: the uninitialized data of this file, in address order. */
BattleSourceTable gBattleSourceTable;
s32 gEntryRecordTableA[0x608 / 4];
s32 gEntryRecordTableB[0x608 / 4];
s32 gEntryStateTable[0x48 / 4];
EntrySourceIdList gBattleSourceIdList;
