#include "common.h"
#include "main/xgl_pad.h"
#include "main/xgl_render.h"
#include "ov02/unit_tbl.h"
#include "ov02/unit_side_table.h"
#include "ov02/kaogura.h"
#include "ov02/unit_cmd.h"
#include "ov02/battle_counters.h"
#include "ov02/actionSession.h"
#include "ov02/battle_model_load.h"
#include "ov02/unit_target_submit.h"
#include "ov02/formation_records.h"
#include "ov02/scene_layout_text.h"
#include "ov02/cursor_memory.h"
#include "ov02/exp_record.h"
#include "ov02/battle_drops.h"
#include "ov02/battle_unit_slots.h"
#include "ov02/target_queue.h"
#include "ov02/battle_noop_callbacks.h"
#include "ov02/battle_roster.h"
#include "ov02/battle_advance.h"
#include "ov02/scene_load.h"
#include "ov02/battleSoundNatives.h"
#include "ov02/battleStepStack.h"
#include "ov02/battleMapRecord.h"
#include "ov02/data_vpad.h"
#include "ov02/calc.h"
#include "ov02/boost_gauge.h"
#include "ov02/battle_slot.h"
#include "ov02/combat_session_place.h"
#include "ov02/battle_sound_slots.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "main/control_entry.h"
#include "main/sefSystemReset.h"
#include "main/saveScreen.h"
#include "main/sb_vm.h"
#include "ov02/battle_turn_order.h"
#include "ov02/battle_sef.h"
#include "ov02/battle_think.h"
#include "ov02/battle_text.h"
#include "ov02/unit_motion.h"

struct XenoActor;
void gifStateEnableEffect(void);
void nmlModelEnableSubWindow0(void);
int sefCheckLoad(void);

struct SaveStack;

struct DataFileRecord {
    int loadedIndex;
    char *fileBuffer;
    int fileSize;
};

/* Two adjacent 0x0c-byte file records: the .prj and .vsf of a sound bank (the battle bank bts_se,
 * and the voice of a slot). */
struct DataFileRecordPair {
    struct DataFileRecord prj;
    struct DataFileRecord vsf;
};

/* First two words of every file table (slot, stream entry, entry block): the cursor the next file is read to
 * (dataFileSlotLoad advances it) and the heap block the table owns (the same address, the heap block
 * of battleHeapBlockOf). */
struct DataFileHead {
    char *nextFileCursor;
    union {
        char *heapBuffer;
    } heapBlock;
};

/* The four files of a model: pxy, txy, xhr, epf (0x30 bytes). */
struct DataModelFiles {
    struct DataFileRecord pxy;
    struct DataFileRecord txy;
    struct DataFileRecord xhr;
    struct DataFileRecord epf;
};

/* A motion file record and the 0x0c bytes after it that nothing reads. */
struct DataMotionFile {
    struct DataFileRecord file;
    unsigned char unmodeled_0C[0xC];
};

/* The voice files of a slot at +0x130: the prj record (loadedIndex is the voice) and the vsf record. */
struct BattleUnitFiles {
    struct DataFileHead head;
    int id;
    int handle;
    /* Up to four models, one DataModelFiles from +0x10 (index 0 is the unit itself) and one motion file from +0xD0. */
    struct DataModelFiles models[4];
    struct DataMotionFile motions[4];
    struct DataFileRecordPair voiceFiles;
};

/* One map of a stream: the pxy and txy files (0x18 bytes). */
struct DataMapFiles {
    struct DataFileRecord pxy;
    struct DataFileRecord txy;
};

/* A stream: the file table head, its key and its maps from +0x0C. */
struct DataStreamEntry {
    struct DataFileHead head;
    int key;
    struct DataMapFiles maps[1];
};

void dataBattleSeLoad(void);
void dataBattleSeRelease(void);
void dataFaceFileLoad(void);
void dataSlotUnload(struct BattleUnitFiles *slot);
void dataStatFileLoad(void);
struct DataStreamEntry *dataStreamOpen(int count, int small_buffer);
int unitEffectSlotAcquire(int key);
struct BattleUnitFiles *dataUnitFileLoad(int id);
void dataCdArenaOpen(void);
struct BattleUnit;
int dataCdSync(void);
int battleHeapProbeLargeAlloc(void);
struct BattleUnitFiles;
int unitBindActors(BattleUnit *unit, struct BattleUnitFiles *slot);

/* Unit command-table indices that the unit move and mode handlers store as step status. */
enum {
    UNIT_CMD_MODE_DISPATCH = 0x0A,
    UNIT_CMD_JUMP_EFFECT = 0x0B,    /* unitCmdEva: issues UNIT_CMD_MOVE_CHA_JUMP and effect 0xB */
    UNIT_CMD_HOVER_EFFECT = 0x0C,   /* unitCmdDef: issues UNIT_CMD_MOVE_CHA_HOVER and effect 0xC */
    UNIT_CMD_CODE_WAIT = 0x0E,      /* unitCmdMot */
    UNIT_CMD_MOVE_CHA = 0x10,       /* unitCmdMoveCha */
    UNIT_CMD_MOVE_POS = 0x11,       /* unitCmdMovePos */
    UNIT_CMD_PHASE_0E_WAIT = 0x12,  /* unitCmdSoundWaitRefresh */
    UNIT_CMD_POSE_ARRIVE = 0x14,    /* unitCmdPoseArrive */
    UNIT_CMD_POSE_ARRIVE_WAIT = 0x15, /* unitCmdPoseArriveWait */
    UNIT_CMD_MOVE_CHA_RUN = 0x16,
    UNIT_CMD_MOVE_POS_JUMP = 0x17,
    UNIT_CMD_MOVE_CHA_JUMP = 0x18,
    UNIT_CMD_MOVE_CHA_HOVER = 0x19,
    UNIT_CMD_MOVE_POS_HOVER = 0x1A,
    UNIT_CMD_MODE_RAMP = 0x1B,
    UNIT_CMD_MOVE_RATIO = 0x1C,
    UNIT_CMD_MOVE_RAMP = 0x1D,      /* unitCmdMoveRamp */
    UNIT_CMD_FINISH = 0x1E,         /* unitCmdFinish */
    UNIT_CMD_PHASE_2C_WAIT = 0x1F,  /* unitCmdBted */
    UNIT_CMD_CLEAR_ACTIVE = 0x20,
    UNIT_CMD_PHASE_2B_WAIT = 0x21,
    UNIT_CMD_DEACTIVATE = 0x22,     /* unitCmdStat: clears UNIT_FLAG_ACTIVE */
    UNIT_CMD_TURN_AIM = 0x23,       /* unitCmdTurn */
    UNIT_CMD_STREAM_PLAY = 0x24,    /* unitCmdStreamPlay */
    UNIT_CMD_FINISH_REFRESH = 0x26, /* unitCmdFinishRefresh */
    UNIT_CMD_MODE_START = 0x27
};

struct FadeTask;
struct FadeTask *unitFadeIn(BattleUnit *object);
BattleUnit *unitPlCreate(int id);
BattleUnit *unitEnCreate(int id);
void unitLoadSnapshot(BattleUnit *object, int id);
void unitSetAngleDegrees(BattleUnit *object, int degrees);
void unitCmdSet(BattleUnit *object, BattleUnitCommand *command);
struct BattleMapRecord;
struct DataStreamEntry;
int monsSlotCopyParams(struct BattleMapRecord *slot, struct DataStreamEntry *stream);
void objEnCurCreateAtOrigin(void);

/* One 0x14-byte record of battlePartyTable (one per party slot; tgtSelectInit sets up three). The record doubles as the
 * party spawn record: scene_load spawns the unit charaId at position and turns it to direction, and the debug config and
 * the plPosInit/plDirInit natives edit the same words. */
typedef struct BattleSpawnRecord BattleSpawnRecord;

struct BattleSpawnRecord {
    int charaId;                            /* +0x00: party member id of the slot (the PLAYERn row of the debug config) */
    int position;                           /* +0x04: spawn position index; tgtSelectInit numbers the slots 0 to 2 */
    int direction;                          /* +0x08: facing in degrees 0..360; starts at 180 */
    int spawnArgC;                          /* +0x0C */
    int spawnArgD;                          /* +0x10 */
};

int cfEventGet(void);
BattleSpawnRecord *battlePartyListGet(void);
void battleStartBonusApply(void);
BattleUnit *selectPL(BattleUnit *keep);
int battleLoadIsDone(void);
void battleLoadRequest(struct BattleUnitFiles *owner);
void battleStepRunCombat(struct SaveStack *saveStack);
struct SbImageHeader;
struct SbImageHeader *battleScriptKeyGet(void);
struct SbImageHeader *battleScriptImageGet(void);
struct EffectPosRecord;
void effectPosTableSet(struct EffectPosRecord *table);
int sbLibraryLink(struct SbImageHeader *image, struct SbImageHeader *library);
void sbStartImage(struct SbImageHeader *image);
void *monsTblGet(void);
struct EffectPosRecord *posDataGet(void);
void runtimeInit(void);
void menuStatPreObjCreate(void);
void menuStockObjCreate(void);
void menuBoostObjCreate(void);
void menuKeyGuideObjCreate(void);
void menuBoostGaugeCreate(void);
void menuStatRecordsCreate(void);
void actStepIconCreate(void);
void menuWepSpPanelNew(void);
void menuTargetListNew(void);
void menuTgtStatusNew(void);
void menuUnitPanelNew(void);
void menuIconListNew(void);
void menuComboPanelNew(void);
void menuPanelCreate(void);
int handleStateGet(unsigned int handle);
void seVoiceStartTagged(int tag, int id);
void bgmPlayTrack(int track);
void streamPlayByKey(BattleUnit *unit, int mode);

void monsSlotShow(struct BattleMapRecord *slot);
int monsTblMapNoGet(void);

/* ptStatusBlock (0x24 bytes) as ptResetStatusBlock resets it and ptRefresh fills
 * it: the ids of the three members on screen and of the leader; memberMask, a
 * copy of ptProgressRecord.memberMask (one bit per member who joined the party);
 * presentMask, one bit per member of the group on screen (front slots 0-6,
 * or back slots 7-9 in split mode); and the ptGetClothId cloth id of each of the
 * seven members. */
typedef struct PartyStatusBlock {
    unsigned char memberIds[3];
    unsigned char leaderId;
    unsigned short memberMask;
    unsigned short presentMask;
    int clothIds[7];
} PartyStatusBlock;

PartyStatusBlock *ptGetStatusBlock(void);
/* Handles of the battle setup: the stream buffer and the sound/monster slot handle (battleStepOpenHandles). */
extern struct DataStreamEntry *battleStreamBuffer[1];
extern struct BattleMapRecord *monsSlotHandle;
/* The unit being spawned and its data slot (dataUnitFileLoad), kept between the spawn, load and await steps. */
extern struct BattleUnitFiles *battleCurSlot;
extern BattleUnit *battleCurUnit;
/* Party and enemy spawn cursors and their record lists (battlePartyListGet, monsTblGet; both lists hold BattleSpawnRecord spawn records). */
extern int battlePartyIndex;
extern int battleEnemyIndex;
extern BattleSpawnRecord *battleEnemyList;
extern BattleSpawnRecord *battlePartyList;
/* Declarations of the loading side of the engine (battle-engine.md): a load stack, a load-done flag and the owner of a
 * pending load. This file does not use them, and the game creates no threads. */
extern unsigned char loadThreadStack[0x1000];
extern int battleLoadDone;
extern struct BattleUnitFiles *battleLoadOwner;
void ExitDeleteThread(void);
void battleLoadBlockStart(void);
void battleStepLoadPartyMember(struct SaveStack *saveStack);
void battleStepNextEnemy(struct SaveStack *saveStack);
void battleStepStartBlockLoad(struct SaveStack *saveStack);
void battleStepAwaitBlockLoad(struct SaveStack *saveStack);
void battleStepOpenHandles(struct SaveStack *saveStack);
void battleStepBindAndShow(struct SaveStack *saveStack);
void battleStepLoadPartyIds(struct SaveStack *saveStack);
void battleStepSpawnPartyMember(struct SaveStack *saveStack);
void battleStepNextPartyMember(struct SaveStack *saveStack);
void battleStepStartEnemies(struct SaveStack *saveStack);
void battleStepSpawnEnemy(struct SaveStack *saveStack);
void battleStepLoadEnemy(struct SaveStack *saveStack);
void battleStepAwaitEnemyLoad(struct SaveStack *saveStack);
void battleStepAwaitLoads(struct SaveStack *saveStack);

/*
 * The EE kernel's ThreadParam, declared for CreateThread (syscall 0x20) and StartThread (syscall 0x22). Nothing in this
 * file calls them, and the game creates no threads.
 */
typedef struct ThreadParam {
    int status;
    void (*entry)(void);      /* +0x04 */
    void *stack;              /* +0x08 */
    int stackSize;            /* +0x0C */
    void *gpReg;              /* +0x10 */
    int initPriority;         /* +0x14 */
    int currentPriority;      /* +0x18 */
    unsigned int attr;        /* +0x1C */
    unsigned int option;      /* +0x20 */
    int waitType;             /* +0x24 */
    int waitId;               /* +0x28 */
    int wakeupCount;          /* +0x2C */
} ThreadParam;

/* Stack size and priority declared for the unused load thread declarations above. */
#define BATTLE_LOAD_THREAD_STACK_SIZE 0x1000
#define BATTLE_LOAD_THREAD_PRIORITY 8

extern unsigned char mainGpBase[];
int CreateThread(ThreadParam *param);
int StartThread(int thread, void *arg);
void battleLoadComplete(void);
void battleLoadCompleteForOwner(void);
static int battleSceneDone;
void battleStepSceneScript(struct SaveStack *saveStack);
void battleStepLoadUnitFiles(struct SaveStack *saveStack);
void battleStepAwaitPartyLoad(struct SaveStack *saveStack);

/* Enemies in an enemy list at most; the list ends early at a record with id 0. */
#define BATTLE_ENEMY_MAX 5
/* streamPlayByKey key of the line a party member says when the battle starts. */
#define BATTLE_START_STREAM 6

/* Party slots of the formation: tgtSelectInit sets up three party records. */
#define BATTLE_PARTY_SLOT_COUNT 3
/* battleStepAwaitReadyThreshold waits for the ready count to reach its starting count plus this step. */
#define BATTLE_READY_COUNT_STEP 0x2D
/* Frames battleStepStartFrameWait waits before it sends the scratchpad parameters. */
#define BATTLE_START_WAIT_FRAMES 60

void battleEntriesLoadFromRecords(void);

void sbNativeTablesReset(void);

void sbClearVmTables(void);

extern int gSavedBoostStock;

extern int gSavedBoostProgress;

/* Resets the battle: its tables, counters, sound and actor table, then clears the saved boost stock and progress. */
void battleInit(void) {
    battleResetCallbacksAndTables();
    sceneScriptNoOp();
    soundSlotTableClear();
    battleDataSectionsLoad();
    battleSceneDone = 0;
    expRecordsInit();
    battleEntriesLoadFromRecords();
    battleCountersClear();
    sbClearVmTables();
    sbNativeTablesReset();
    batNativesRegister();
    formationTablesInit();
    gSavedBoostStock = gSavedBoostProgress = 0;
    unitActorTableBuild();
}

/* Resets the scene script no-op and the sound slot table. */
void sceneSetupPair(void) {
    sceneScriptNoOp();
    soundSlotTableClear();
}

/* Starts the battle step chain: a new save stack (battleStackNew), the first step battleStepSceneScript,
 * and the scene done flag battleSceneDone cleared. */
void battleStepChainStart(void)
{
    battleStackSetSuccessorStep(battleStackNew(), battleStepSceneScript);
    battleSceneDone = 0;
}

/* Non-zero once the battle scene is done (battleStepRelease sets battleSceneDone). */
s32 battleSceneIsDone(void) {
    return battleSceneDone;
}

s32 sefSetSceneMode(s32);
void gifStateResetTimings(void);
void battleEnterModeZero(void);
void sceneSystemsInit(void);
/* Resets every battle subsystem, then starts the step chain (battleStepChainStart). */
void battleSceneInit(void) {
    battleEnterModeZero();
    sceneSystemsInit();
    sefSetSceneMode(0);
    gifStateResetTimings();
    battleResetCallbacksAndTables();
    battleSceneFrameCountReset();
    battleVPadReset();
    targetQueueNoOp();
    boostGaugeTableInit();
    battleEntryClearPools();
    battleMapReset();
    unitInit();
    battleTablesReset();
    sbScriptImageInit();
    advanceInit();
    actionCommandQueuesInit();
    targetQueueClear();
    cursorMemoryReset();
    battleSpoilsReset();
    battleStepChainStart();
}

/* Runs the battle scene loop (battleSceneLoop). */
void sceneStartSubsystem(void) {
    battleSceneLoop();
}

s32 srsReleaseEffectRecordsByKey(s32, s32);
void sceneHookClear(void);
s32 sbThreadsRelease(void *);

/* Tears the battle scene down: releases the effect records under key 0x1003200A (kept as a number: its meaning is not
 * proven), the script threads, the units and the monster slots, then the task and slot tables, and the boost save. */
void battleSceneTeardown(void) {
    BattleUnit **activeUnits;
    struct BattleMapRecord **monsterSlotList;
    BattleUnit *activeUnit;
    struct BattleMapRecord *monsterSlot;
    s32 activeCount;
    s32 activeIndex;
    void *threadTable;

    activeIndex = 0;
    srsReleaseEffectRecordsByKey(0x1003200A, 1);
    sefSetFogOverride(0, 0);
    threadTable = sbScriptImageGet();
    sbThreadsRelease(threadTable);
    activeCount = unitTblGet(2, &activeUnits);
    if (activeCount > 0) {
        do {
            activeUnit = activeUnits[activeIndex];
            activeIndex += 1;
            if (activeUnit != 0) {
                unitReleaseResources(activeUnit);
            }
        } while (activeIndex < activeCount);
    }
    activeIndex = 0;
    activeCount = battleMapActiveGet(&monsterSlotList);
    if (activeCount > 0) {
        do {
            monsterSlot = monsterSlotList[activeIndex];
            activeIndex += 1;
            if (monsterSlot != 0) {
                battleMapRelease(monsterSlot);
            }
        } while (activeIndex < activeCount);
    }
    battleClearTaskAndSlotTables();
    sceneHookClear();
    calcPara2Org();
    boostGaugeSave();
    xglSleep();
    xglSleep();
}

/* Busy wait of as many iterations as the battle result record holds dropped items (itemCount); a short delay run before
 * the result screen, kept as written. */
void battleSpoilsSpinWait(void) {
    s32 spinCount;

    spinCount = battleSpoilsGet()->itemCount;
    if (spinCount > 0) {
        do {
            spinCount -= 1;
        } while (spinCount != 0);
    }
}

s32 xglCdReadQueuedCount(s32);

/* Pops once the CD queue of kind 3 (xglCdReadQueuedCount) is empty. */
void battleStepAwaitSoundIdle(struct SaveStack *saveStack) {
    if (xglCdReadQueuedCount(3) == 0) {
        battleStackPop(saveStack);
    }
}

/* Pops once the sound slots are idle (soundSlotCurrentBankReady). */
void battleStepAwaitLoads(struct SaveStack *saveStack) {
    if (soundSlotCurrentBankReady()) {
        battleStackPop(saveStack);
    }
}

void battleStepWaitFrames(struct SaveStack *saveStack);

/* Counts down the frames kept in cell 0 of the step stack, one per call, and pops once none are left. */
void battleStepWaitFrames(struct SaveStack *saveStack) {
    s32 framesLeft;

    framesLeft = battleStackGetSlot(saveStack, 0);
    if (framesLeft <= 0) {
        battleStackPop(saveStack);
        return;
    }
    battleStackSetSlot(saveStack, 0, framesLeft - 1);
}

void faceCutInsDraw(void);
int sbImageLinkImports(void *key);
void battleStepBuildFormation(struct SaveStack *saveStack);

/* Resets the sound slots, installs faceCutInsDraw as the script handler and starts the battle script image. The
 * step never leaves when the script imports do not link. */
void battleStepSceneScript(struct SaveStack *saveStack) {
    void *scriptKey;

    soundSlotSystemReset();
    faceCutInsInit();
    gSceneScriptHandlerBlock->scriptHandler = faceCutInsDraw;
    scriptKey = sbScriptImageGet();
    if (sbImageLinkImports(scriptKey) == 0) {
        for (;;) {
        }
    }
    sbStartImage(scriptKey);
    battleStackSetSuccessorStep(saveStack, battleStepBuildFormation);
}

void battleStepPlaceUnits(struct SaveStack *saveStack);

/* Waits until the monster model binds, then builds the formation and goes to battleStepPlaceUnits. */
void battleStepBuildFormation(struct SaveStack *saveStack) {
    if (battleMapModelBind(battleMapRecordCreate((void *) battleMapNumberGet())) == 0) {
        return;
    }
    formationBuild();
    battleStackSetSuccessorStep(saveStack, battleStepPlaceUnits);
}

void battleStepShowUnits(struct SaveStack *saveStack);

/* Spawns the party members (the first BATTLE_PARTY_SLOT_COUNT party records) and the enemies (up to BATTLE_ENEMY_MAX
 * enemy records) that have a character id, places them, then refreshes the boost gauge maxima. */
void battleStepPlaceUnits(struct SaveStack *saveStack) {
    s32 partyCharaId;
    s32 enemyCharaId;
    BattleUnit *partyUnit;
    BattleUnit *enemyUnit;
    s32 partyIndex;
    s32 enemyIndex;
    FormationRecord *partyRecord;
    FormationRecord *enemyRecord;

    partyRecord = partyRecordTableGet();
    for (partyIndex = 0; partyIndex < BATTLE_PARTY_SLOT_COUNT; partyIndex++) {
        partyCharaId = partyRecord->entryId;
        if (partyCharaId != 0) {
            partyUnit = unitPlayerCreate(partyCharaId);
            unitSetTargetPercent(partyUnit, partyRecord->x, partyRecord->z);
            unitSetPositionPercent(partyUnit, partyRecord->x, partyRecord->z);
            unitSetFacing(partyUnit, partyRecord->facing);
            if (unitModelBind(partyUnit, partyCharaId) != 0) {
                unitRefreshPhase(partyUnit);
                unitSetDrawFlagTree(partyUnit);
            }
        }
        partyRecord += 1;
    }
    enemyRecord = enemyRecordTableGet();
    for (enemyIndex = 0; enemyIndex < BATTLE_ENEMY_MAX; enemyIndex++) {
        enemyCharaId = enemyRecord->entryId;
        if (enemyCharaId != 0) {
            enemyUnit = unitEnemyCreate(enemyCharaId);
            unitSetTargetPercent(enemyUnit, enemyRecord->x, enemyRecord->z);
            unitSetPositionPercent(enemyUnit, enemyRecord->x, enemyRecord->z);
            unitSetFacing(enemyUnit, enemyRecord->facing);
            if (unitModelBind(enemyUnit, enemyCharaId) != 0) {
                unitRefreshPhase(enemyUnit);
                unitSetDrawFlagTree(enemyUnit);
            }
        }
        enemyRecord += 1;
    }
    sbThreadPostValue(3, 0);
    boostGaugeUpdateMax(0);
    boostGaugeUpdateMax(1);
    battleStackSetSuccessorStep(saveStack, battleStepShowUnits);
}

void sceneWordBlockReset(void);

void battleStepAwaitSounds(struct SaveStack *saveStack);

static s32 gBattleReadyCountBase;

/* Shows the monster actors and the units, plays the start-mode event message (the string id is 0x3A for start mode
 * bit 4, 0x3B for bit 1, 0x3C for bit 2; the ids are kept as numbers), then goes to battleStepAwaitSounds. */
void battleStepShowUnits(struct SaveStack *saveStack) {
    struct BattleMapRecord **monsterSlots;
    BattleUnit **activeUnits;
    s32 activeUnitTotal;
    s32 i;
    s32 eventFlag;

    gBattleReadyCountBase = battleSceneFrameCountGet();
    vpadSceneFlagsSet();
    sceneWordBlockReset();

    if (battleStartModeGet() & 4) {
        eventFlag = 0x3A;
    } else if (battleStartModeGet() & 1) {
        eventFlag = 0x3B;
    } else {
        eventFlag = (battleStartModeGet() & 2) ? 0x3C : 0;
    }
    if (eventFlag != 0) {
        sceneLayoutTextShow(stringTableGet(eventFlag));
    }

    i = 0;
    battleMapActiveGet(&monsterSlots);
    battleMapShowActor(monsterSlots[0]);
    activeUnitTotal = unitTblGet(2, &activeUnits);
    if (activeUnitTotal > 0) {
        for (; i < activeUnitTotal; i++) {
            if (activeUnits[i] != 0) {
                battleUnitRefreshActionCode(activeUnits[i]);
                unitClearDrawFlagTree(activeUnits[i]);
            }
        }
    }

    unitCamShotFinish();
    battleStackSetSuccessorStep(saveStack, battleStepAwaitSounds);
}

void battleStepAwaitReadyThreshold(struct SaveStack *saveStack);

/* Starts the next sound slot each call. Plays a random unit sound unless the start mode has bit 2 or threadFlags bit
 * 4 is set; with no sound left it pushes battleStepAwaitLoads. */
void battleStepAwaitSounds(struct SaveStack *saveStack) {
    if (soundSlotLoadNext() != 0) {
        soundSlotStartIfFlag();
        if ((gBattleRequest.battleFlags & 4) == 0) {
            if ((battleStartModeGet() & 2) == 0) {
                unitSoundPlayRandom(1);
            }
        }
        battleStackSetSuccessorStep(saveStack, battleStepAwaitReadyThreshold);
    } else {
        battleStackPush(saveStack, battleStepAwaitLoads);
    }
}

s32 shatterTransitionDone(void);
void battleStepFirstTurn(struct SaveStack *saveStack);
/* Goes to battleStepFirstTurn once the monster ready count has risen by BATTLE_READY_COUNT_STEP. */
void battleStepAwaitReadyThreshold(struct SaveStack *saveStack) {
    s32 readyCountBase;

    if (shatterTransitionDone() != 0) {
        readyCountBase = gBattleReadyCountBase;
        if (battleSceneFrameCountGet() >= (readyCountBase + BATTLE_READY_COUNT_STEP)) {
            battleStackSetSuccessorStep(saveStack, battleStepFirstTurn);
        }
    }
}

void startBonusBannerShow(s32 value);

void battleStepAwaitContextUpdate(struct SaveStack *saveStack);

/* Resets the event flags, awards the start boost, and sets up the turn order and the pad before the context update. */
void battleStepFirstTurn(struct SaveStack *saveStack) {
    s32 boostAward;

    sceneLayoutTextClearNow();
    boostAward = battleStartBoostAward();
    if (boostAward > 0) {
        startBonusBannerShow(boostAward);
    }
    battleTurnOrderInit();
    dataVPadReset();
    gBattleRequest.resumeAction = 0;
    battleTextSceneEnd();
    battleStackSetSuccessorStep(saveStack, battleStepAwaitContextUpdate);
}

void battleStepAwaitUnitsIdle(struct SaveStack *saveStack);

/* Goes to battleStepAwaitUnitsIdle once advanceUpdate reports the context is updated. */
void battleStepAwaitContextUpdate(struct SaveStack *saveStack) {
    if (advanceUpdate() != 0) {
        battleStackSetSuccessorStep(saveStack, battleStepAwaitUnitsIdle);
    }
}

void battleStepStartFrameWait(struct SaveStack *saveStack);

void battleStepCheckUnitsReady(struct SaveStack *saveStack);

/* Waits for the flagged units and the primary sound slot to be idle, then goes to battleStepStartFrameWait when
 * threadFlags bit 4 is set, else to battleStepCheckUnitsReady. */
void battleStepAwaitUnitsIdle(struct SaveStack *saveStack) {
    if (unitCountCommandActive(2) != 0)
        return;
    if (soundSlotPrimaryActive() != 0)
        return;
    advanceQueueResultMotion();
    if (gBattleRequest.battleFlags & 4) {
        battleStackSetSuccessorStep(saveStack, battleStepStartFrameWait);
        return;
    }
    battleStackSetSuccessorStep(saveStack, battleStepCheckUnitsReady);
}

void battleStepLoadScratchpadParams(struct SaveStack *saveStack);

/* Waits BATTLE_START_WAIT_FRAMES frames, then goes to battleStepLoadScratchpadParams. */
void battleStepStartFrameWait(struct SaveStack *saveStack) {
    battleStackSetSuccessorStep(saveStack, battleStepLoadScratchpadParams);
    battleStackPush(saveStack, battleStepWaitFrames);
    battleStackSetSlot(saveStack, 0, BATTLE_START_WAIT_FRAMES);
}

extern s32 gSceneScratchpadParams[];
s32 filterGlobalFadeInStart(s32 *);
void battleStepAwaitPendingCount(struct SaveStack *saveStack);

/* Sends the scene scratchpad parameters (command 23, mode 1), then goes to battleStepAwaitPendingCount. */
void battleStepLoadScratchpadParams(struct SaveStack *saveStack) {
    filterGlobalFadeInStart(&gSceneScratchpadParams);
    battleStackSetSuccessorStep(saveStack, battleStepAwaitPendingCount);
}

s32 slotGlobalFadeFramesLeft(void);
void battleStepRelease(struct SaveStack *saveStack);

/* Goes to battleStepRelease once the slot record count difference is below 3. */
void battleStepAwaitPendingCount(struct SaveStack *saveStack) {
    if (slotGlobalFadeFramesLeft() < 3) {
        battleStackSetSuccessorStep(saveStack, battleStepRelease);
    }
}

/* Goes to battleStepRelease when no unit is flagged (side 2), or when the advance status is 1 and circle or cross is
 * pressed. */
void battleStepCheckUnitsReady(struct SaveStack *saveStack) {
    if ((unitCountCommandActive(2) == 0) || ((advanceStatusGet() == 1) && ((dataVPadReadButtons(1) == PAD_CIRCLE) || (dataVPadReadButtons(1) == PAD_CROSS)))) {
        battleStackSetSuccessorStep(saveStack, battleStepRelease);
    }
}

void filterGlobalFadeAwayStart(s32 *params);

extern s32 gBattleEndScratchpadCommand[];

extern XglRenderStateBlock gRenderStateBlock;

/* Ends the battle scene: releases the callback slot, marks battleSceneDone, keeps the advance status as the resume
 * action, clears the battle final packet callback and stops the sound. Runs the end scratchpad command when threadFlags
 * bit 4 is set. */
void battleStepRelease(struct SaveStack *saveStack) {
    battleCallbackSlotRelease(saveStack);
    battleSceneDone = 1;
    gBattleRequest.resumeAction = advanceStatusGet();
    gRenderStateBlock.finalPacketCallbacks[RENDER_FINAL_CALLBACK_BATTLE] = 0;
    faceCutInsShutdown();
    soundSlotStopEvent();
    if (gBattleRequest.battleFlags & 4) {
        filterGlobalFadeAwayStart(gBattleEndScratchpadCommand);
    }
}

/* .bss: the uninitialized data of this file, in address order. */
static int battleSceneDone;
static s32 gBattleReadyCountBase;

/* Scratchpad command parameters of the scene start (command 23, mode 1) and the battle end command (mode 0). */
s32 gSceneScratchpadParams[6] = {
    30, 0, 0, 0, 128, 0
};
s32 gBattleEndScratchpadCommand[5] = {
    1, 0, 0, 0, 128
};
