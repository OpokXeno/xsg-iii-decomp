/*
 * OV02 original TU 69: 0x00aa00f8..0x00aa1908 (41 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "ov02/robo_battle_table.h"
#include "ov02/robo_battle.h"
#include "ov02/unit_tbl.h"
#include "main/assert_fail.h"
#include "ov02/robo.h"
#include "ov02/robo_state.h"
#include "ov02/robo_order.h"
#include "ov02/robo_script.h"
#include "ov02/robo_param.h"
#include "ov02/robo_attackseq.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_map.h"
#include "main/partyRoster.h"
#include "main/xenoActor.h"
#include "ov02/formation_records.h"
#include "main/battleMode.h"
#include "main/runtime.h"

const char gRoboBattleAdrTag[8] = "adr";

const char gRoboBattleSourceFile[24] = "robo_battle.euc.c";

/* JP: バトルマップのメモリが確保されていません
 * EN: The battle map memory is not allocated. */
const char gRoboBattleMapMemoryMissingText[48] = "\245\320\245\310\245\353\245\336\245\303\245\327\244\316\245\341\245\342\245\352\244\254\263\316\312\335\244\265\244\354\244\306\244\244\244\336\244\273\244\363";

/* JP: リーダーを確認 %s
 * EN: Check the leader %s */
const char gRoboBattleCheckLeaderFormat[24] = "\245\352\241\274\245\300\241\274\244\362\263\316\307\247 %s";

const char gRoboBattleLeaderSettingName[16] = "bLeaderSetting";

/* JP: バトル突入時にリーダーが設定されていません
 * EN: The leader is not set when entering battle. */
const char gRoboBattleLeaderNotSetText[48] = "\245\320\245\310\245\353\306\315\306\376\273\376\244\313\245\352\241\274\245\300\241\274\244\254\300\337\304\352\244\265\244\354\244\306\244\244\244\336\244\273\244\363";

const char gRoboBattleMainLoopName[16] = "mainLoop";

void faceCutInsDraw(void);
/* Unprototyped: it takes a unit index, which roboCurrentBattleUnitGet leaves in $a0 from its own caller. */
void sefResetEffectWorld();
void sefReleaseUnlistedEffects();
s32 battleSourceEntryEnd(void);
void roboPosLayoutBattle(void);
/* void here: declared s32 roboBattleTurnBegin differs by 2 words. */
void roboBattleFlowSetState(s32 kind, const char *file, s32 line);

#include "main/xgl_pad.h"
#include "vu0_macro.h"

extern s32 gSoftResetPressed;
extern RoboBattleState gRoboBattleStateBlock;
extern s32 gRoboStartupStage;
extern s32 battleMapNumberGet(void);
extern s32 mapModelKeyMake(s32 v);
extern s32 poolBlockFindByTag(s32 a, s32 b, s32 c, s32 d);
extern void *xglStudioSelectGetActiveCamera(s32 a);
extern void xglCameraSetWindow(void *camera, s32 a, s32 b, s32 c, s32 d);
extern void assertFailedWithFormat(const char *expr, const char *file, s32 line, const char *fmt, ...);
extern void debugLogSourcePosition(const char *file, s32 line, const char *fmt, ...);
extern void assertWarnFormatted(const char *expr, const char *file, s32 line, const char *fmt, ...);
extern void poolBlockTagWordSet(s32 a, s32 b, s32 c);
extern void roboMapInit(void *a, s32 b);
extern void sefSetSceneMode(s32 a);
extern void scSampleEnableClear(void);
extern s32 battleCurrentRosterEntryCountGet(void);
extern s32 battleCurrentRosterEntryIdGet(s32 i);
extern s32 battleCurrentRosterCursorEntryIdGet(void);
extern void *memset(void *dst, s32 val, u32 n);
extern void roboMapSetPosition(void *actor, void *pos);
extern s32 batMapFieldTypeGet(void);
extern s32 sefSetFieldType(s32 a);
extern void roboMapSetFieldType(void *actor, s32 mode);
extern float batMapAngleGet(void);
extern void roboMapSetYaw(void *actor, float y);
extern s32 lightBlockGet(void);
extern void xglLightSetDefaults(s32 a);
extern u8 gSceneScriptHandlerBlock[];

void roboSceneHookCall(void);
void battleActorAttachUnitSide(BattleActor *actor);
extern int gRoboSceneHookTable[];

/* Battle startup: prepares the scene and the camera, counts the enemy and player rosters, initializes the units, starts the
 * script and the main loop thread, and hooks the scene callback. */
void roboBattleStartup(void) {
    s32 i;
    s32 rosterCount;
    s32 monsRecordHandle;
    s32 battlePoolBlock;
    s32 threadStatus;
    s32 *threadWords;
    s32 entryId;
    s32 enemyIndex;
    s32 playerCount;
    s32 currentWord;
    s32 cursorEntryId;
    s32 found;
    s32 gMapFieldType;
    BattleActor *actor;
    struct XenoActor *motionActor;
    float rotationY;
    f32 slotPositions[16];

    monsRecordHandle = mapModelKeyMake(battleMapNumberGet());
    battlePoolBlock = poolBlockFindByTag(0, 1, 0xCF010001, -1);
    gSceneScriptHandlerBlock[64] = 0;
    gSceneScriptHandlerBlock[65] = 0;
    gSceneScriptHandlerBlock[66] = 0;
    gSceneScriptHandlerBlock[67] = 0x80;
    xglCameraSetWindow(xglStudioSelectGetActiveCamera(0), 0, 0, 512, 448);
    gRoboBattleTable.startMode = 0;
    threadWords = (s32 *) &gBattleRequest;
    threadStatus = threadWords[6];
    if ((threadStatus & 0x20) != 0) {
        gRoboBattleTable.startMode = 5;
    } else if (threadWords[8] == 3) {
        gRoboBattleTable.startMode = 2;
    } else if (threadWords[8] == 2) {
        gRoboBattleTable.startMode = 1;
    } else if ((threadStatus & 0x8) != 0 && threadWords[8] == 0) {
        gRoboBattleTable.startMode = 3;
    }
    roboEnemyListBuild();
    if (battlePoolBlock == 0) {
        assertFailedWithFormat(gRoboBattleAdrTag, gRoboBattleSourceFile, 214, gRoboBattleMapMemoryMissingText);
    }
    poolBlockTagWordSet(battlePoolBlock, 0, monsRecordHandle);
    roboMapInit(&gRoboBattleStateBlock, monsRecordHandle);
    sefSetSceneMode(0);
    scSampleEnableClear();
    /* The enemies start at unit slot ROBO_BATTLE_PLAYER_COUNT; the first five of them attach to a unit side. */
    for (enemyIndex = 0; enemyIndex < gRoboEnemyList.count; enemyIndex++) {
        actor = roboBattleUnitGet(enemyIndex + ROBO_BATTLE_PLAYER_COUNT, gRoboBattleSourceFile, 226);
        battleActorInit(actor, gRoboEnemyList.ids[enemyIndex]);
        if (enemyIndex < 5) {
            battleActorAttachUnitSide(actor);
            roboActorLoadModelResources(actor);
        }
    }
    if (gRoboEnemyList.count >= 6) {
        gRoboBattleTable.enemyResult = 5;
    } else {
        gRoboBattleTable.enemyResult = gRoboEnemyList.count;
    }
    playerCount = 0;
    i = 0;
    roboRemainingEnemiesSet(gRoboEnemyList.count);
    rosterCount = battleCurrentRosterEntryCountGet();
    if (rosterCount > 0) {
        do {
            entryId = battleCurrentRosterEntryIdGet(i);
            i++;
            if (entryId != 0) {
                actor = roboBattleUnitGet(playerCount, gRoboBattleSourceFile, 261);
                battleActorInit(actor, entryId);
                if (playerCount < 3) {
                    battleActorAttachUnitSide(actor);
                    roboActorLoadModelResources(actor);
                }
                playerCount++;
            }
        } while (i < rosterCount);
    }
    if (playerCount >= 4) {
        gRoboBattleTable.playerResult = 3;
    } else {
        gRoboBattleTable.playerResult = playerCount;
    }
    /* The leader is the unit whose battleKey is the roster cursor entry; it is marked active. */
    cursorEntryId = battleCurrentRosterCursorEntryIdGet();
    found = 0;
    for (i = 0; i < ROBO_BATTLE_PLAYER_COUNT; i++) {
        actor = roboBattleUnitGet(i, gRoboBattleSourceFile, 290);
        if (battleActorHasUnitHandle(actor) && actor->battleKey == cursorEntryId) {
            debugLogSourcePosition(gRoboBattleSourceFile, 292, gRoboBattleCheckLeaderFormat, actor->name);
            actor->isLeader = 1;
            found = 1;
            break;
        }
    }
    if (found == 0) {
        assertWarnFormatted(gRoboBattleLeaderSettingName, gRoboBattleSourceFile, 299, gRoboBattleLeaderNotSetText);
    }
    roboScriptStart();
    roboScriptEnqueueRequest(gRoboBattleMainLoopName, 3, 0, 0, 0);
    roboScriptRunThreads();
    /* Each of the four order bits places the state block at a height: 0x4 at +15, 0x80 at -10, 0x100 at -20, 0x200 at -30. */
    currentWord = roboSpecialFlagsGet();
    if ((currentWord & 0x4) != 0) {
        memset(slotPositions, 0, 16);
        slotPositions[1] = 15.0f;
        roboMapSetPosition(&gRoboBattleStateBlock, slotPositions);
    }
    currentWord = roboSpecialFlagsGet();
    if ((currentWord & 0x80) != 0) {
        memset(&slotPositions[4], 0, 16);
        slotPositions[5] = -10.0f;
        roboMapSetPosition(&gRoboBattleStateBlock, &slotPositions[4]);
    }
    currentWord = roboSpecialFlagsGet();
    if ((currentWord & 0x100) != 0) {
        memset(&slotPositions[8], 0, 16);
        slotPositions[9] = -20.0f;
        roboMapSetPosition(&gRoboBattleStateBlock, &slotPositions[8]);
    }
    currentWord = roboSpecialFlagsGet();
    if ((currentWord & 0x200) != 0) {
        memset(&slotPositions[12], 0, 16);
        slotPositions[13] = -30.0f;
        roboMapSetPosition(&gRoboBattleStateBlock, &slotPositions[12]);
    }
    gMapFieldType = batMapFieldTypeGet();
    sefSetFieldType(gMapFieldType);
    roboMapSetFieldType(&gRoboBattleStateBlock, gMapFieldType);
    rotationY = batMapAngleGet();
    roboMapSetYaw(&gRoboBattleStateBlock, rotationY);
    if (roboMapIsAirField(&gRoboBattleStateBlock) == 0) {
        i = 0;
        do {
            actor = roboBattleUnitGet(i, gRoboBattleSourceFile, 352);
            i++;
            if (battleActorHasUnitHandle(actor)) {
                motionActor = (actor->battleUnit != 0) ? actor->battleUnit->motionActor : 0;
                motionActor->shadowKind = 2;
            }
        } while (i < ROBO_BATTLE_UNIT_COUNT);
    }
    xglLightSetDefaults(lightBlockGet());
    gRoboSceneHookTable[0] = (int) roboSceneHookCall;
}

/* The records of enemyRecordTableGet that are listed; entryId is 0 if the slot is unused. The table has
 * ENEMY_RECORD_COUNT (6) records, but a formation holds at most five enemies (BlockEntry.ids[5]): formationPickEntry
 * clears records 0..4 and formationBuild places five (formationPlaceRecords(..., 5)), so the sixth record is never
 * filled and the list stops at five. */
#define ENEMY_RECORD_SLOTS 5

/* The type of its definition in main/xgl_2.c; not declared in xgl_2.h: that header redefines the struct XglCamera of
 * main/battleMode.h (included above), and main/filter.c needs a u32 declaration (1 byte differs with this one). */
unsigned short xglSRand(void);

/* Collects the enemy ids of the enemy record table, then adds copies of randomly chosen ones as formationPickEntry asks. */
void roboEnemyListBuild(void) {
    s32 i;
    s32 pending = 0;
    s32 listedCount;
    FormationRecord *enemyRecords;

    memset(&gRoboEnemyList, 0, sizeof(gRoboEnemyList));
    /* Empty delay loops (unk_04 here, one per listed enemy at the end). */
    for (i = 0; i < gBattleRequest.unk_04; i++) {
    }
    if (gBattleRequest.unk_00 != 0) {
        pending = formationPickEntry();
    }
    enemyRecords = enemyRecordTableGet();
    /* Pointer walk: compiled with the table indexed by i, 4 words differ. */
    for (i = 0; i < ENEMY_RECORD_SLOTS; i++, enemyRecords++) {
        if (enemyRecords->entryId != 0) {
            gRoboEnemyList.ids[gRoboEnemyList.count++] = enemyRecords->entryId;
        }
    }
    listedCount = gRoboEnemyList.count;
    for (i = 0; i < pending; i++) {
        gRoboEnemyList.ids[gRoboEnemyList.count++] = gRoboEnemyList.ids[xglSRand() % listedCount];
    }
    for (i = 0; i < gRoboEnemyList.count; i++) {
    }
}

/* Runs once at the start of the battle (not per round): starts the turn order, resets the flow, the attack sequence and
 * every actor, and enters flow state 1. */
void roboBattleStart(void) {
    s32 battleSlot;
    s32 orderFlag;
    s32 orderCounter;
    BattleActor *actor;

    roboOrderStart(gRoboBattleTable.startMode);
    roboPosLayoutBattle();
    /* unk_2840 is cleared first: with resumeRequested first, 4 words differ. */
    gRoboBattleTable.unk_2840 = 0;
    gRoboBattleTable.resumeRequested = 0;
    roboBattleFlowInit();
    battleSourceEntryEnd();
    roboAttackSeqClear();
    for (battleSlot = 0; battleSlot < ROBO_BATTLE_UNIT_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x1BF);
        if (battleActorHasUnitHandle(actor) != 0) {
            battleActorResetToStart(actor);
        }
    }
    for (battleSlot = 0; battleSlot < ROBO_BATTLE_UNIT_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x1CA);
        if (battleActorHasUnitHandle(actor) != 0 && roboParamPointsAreFixed(actor) != 0) {
            ROBO_ACTOR_STATS(actor)->currentPoints = 0;
        }
    }
    orderFlag = roboOrderGetCursor();
    orderCounter = roboOrderGetCounter();
    if (orderFlag >= orderCounter) {
        assertFailed("RBOrderGetCurrentPos() < RBOrderGetNum()", gRoboBattleSourceFile, 0x1D3);
    }
    roboBattleFlowSetState(1, gRoboBattleSourceFile, 0x1D5);
}

void battleActorApplyEntryFlags(BattleActor *actor);
void battleActorRunCallback(BattleActor *actor);
void roboActorSteerTowardTarget(BattleActor *actor);
void roboSoftResetAllowSet(void);
void xglSleep(void);

/* Battle main loop thread: starts the round, then updates every unit each frame until a resume is requested. Once the battle
 * has ended, the pad buttons 0x4, 0x8 and 0x100 held with 0x800 pressed request the exit. */
void roboBattleMainLoop(void) {
    PadRecord *pad;
    s32 i;

    pad = padGetPortData(0);
    roboBattleStart();
    for (;;) {
        if (gRoboBattleTable.resumeRequested != 0) {
            break;
        }
        if (gRoboBattleTable.openingSoundStarted == 0 && seReleaseIfReady() != 0) {
            soundSlotStartIfFlag();
            roboSoftResetAllowSet();
            gRoboBattleTable.openingSoundStarted = 1;
        }
        pxyEnableFlag8();
        pxySetFieldMode(1);
        if (roboIsEnabled(pad) != 0) {
            faceCutInVoiceSetPaused(0);
            faceCutInsUpdate();
            for (i = 0; i < ROBO_BATTLE_UNIT_COUNT;) {
                battleActorApplyEntryFlags(roboBattleUnitGet(i++, gRoboBattleSourceFile, 0x202));
            }
            for (i = 0; i < ROBO_BATTLE_UNIT_COUNT;) {
                battleActorRunCallback(roboBattleUnitGet(i++, gRoboBattleSourceFile, 0x207));
            }
            roboBattleFlowStep(pad);
            roboAttackSeqUpdate();
            for (i = 0; i < ROBO_BATTLE_UNIT_COUNT;) {
                roboActorSteerTowardTarget(roboBattleUnitGet(i++, gRoboBattleSourceFile, 0x212));
            }
            roboMapApplyTransform(&gRoboBattleTable.state);
            XenoActorDoit();
            roboAttackSeqResetKeyRanges();
            sefFrameUpdate();
            battleCameraShotUpdate();
            entryCancelCurrent();
            /* The flag counter stops at 0xFFFFFFFF. */
            if ((u32) gRoboBattleTable.frameCounter < 0xFFFFFFFFU) {
                gRoboBattleTable.frameCounter++;
            }
        } else {
            faceCutInVoiceSetPaused(1);
        }
        pxyEnableFlag80000();
        pxyLoadCurrentLight(&gRoboBattleTable.state);
        XenoActorDisp();
        xglSleep();
        if (gRoboBattleTable.softResetAllowed != 0 && padHeldAll(pad, 4) != 0 && padHeldAll(pad, 8) != 0 &&
            padHeldAll(pad, 0x100) != 0 && padPressedAll(pad, 0x800) != 0) {
            gRoboBattleTable.exitRequested = 1;
        }
        if (gRoboBattleTable.softResetAllowed != 0 && gRoboBattleTable.exitRequested != 0) {
            gameAbortRequest();
            gSoftResetPressed = 1;
            gRoboStartupStage = 0;
            roboResumeRequest(3);
            roboBattleFlowSetState(4, gRoboBattleSourceFile, 0x252);
        }
    }
}

/* Calls the scene hook faceCutInsDraw. */
void roboSceneHookCall(void) {
    faceCutInsDraw();
}

/* Returns the number of enemies still standing. */
s32 roboRemainingEnemiesGet(void) {
    return gRoboBattleTable.remainingEnemies;
}

/* Stores the enemy count, clamped at zero. */
void roboRemainingEnemiesSet(s32 remainingEnemies) {
    gRoboBattleTable.remainingEnemies = remainingEnemies;
    if (remainingEnemies < 0) {
        gRoboBattleTable.remainingEnemies = 0;
    }
}

/* Returns the start mode of the robo battle table (secondaryCounter, the argument of roboOrderStart). */
s32 roboStartModeGet(void) {
    return gRoboBattleTable.startMode;
}

/* Requests the exit that roboBattleMainLoop carries out once battleEnded is set. No caller found. */
void roboBattleExitRequest(void) {
    gRoboBattleTable.exitRequested = 1;
}

/* Sets battleEnded, the flag that allows the soft reset. */
void roboSoftResetAllowSet(void) {
    gRoboBattleTable.softResetAllowed = 1;
}

/* Clears battleEnded: no soft reset while reserves load. */
void roboSoftResetAllowClear(void) {
    gRoboBattleTable.softResetAllowed = 0;
}

void battleActiveRecordsRebuild(void);
void roboParamEnsureActive(void);
void roboEffectsCleanup(s32 active);
void roboFacingOffsetClear(RoboBattleState *object);
void entryTeardown(void);
s32 roboOrderCursorKey(void);
void battleActorBeginEntry(BattleActor *actor);
s32 roboActorStartEntry(BattleActor *actor);

/* Resets every battle actor, begins the entry of the order's current unit and sets battle flow state 0. */
void roboBattleTurnBegin(void) {
    s32 actorBattleSlot;
    BattleActor *actor;

    if (roboOrderGetCursor() == 0) {
        battleActiveRecordsRebuild();
    }
    roboParamEnsureActive();
    roboEffectsCleanup(0);
    roboAttackSeqClear();
    roboFacingOffsetClear(roboBattleStateBlockGet());
    entryTeardown();
    for (actorBattleSlot = 0; actorBattleSlot < ROBO_BATTLE_UNIT_COUNT; actorBattleSlot++) {
        battleActorResetForTurn(roboBattleUnitGet(actorBattleSlot, gRoboBattleSourceFile, 0x2B2));
    }
    actor = roboBattleUnitGet(roboOrderCursorKey(), gRoboBattleSourceFile, 0x2B5);
    battleActorBeginEntry(actor);
    roboScriptEnqueueRequest("think", 4, actor, 0, 0);
    roboActorStartEntry(actor);
    roboBattleFlowSetState(0, gRoboBattleSourceFile, 0x2BE);
    gRoboBattleTable.deadListCount = 0;
}

/* Appends a unit to the dead list (apDeadList of the assert), after the assert that the list has room. */
void roboDeadListAdd(BattleActor *battleUnit) {
    RoboBattleTable *battleTable = &gRoboBattleTable;
    s32 *deadListCounter;

    if (battleTable->deadListCount >= ROBO_BATTLE_UNIT_COUNT) {
        assertFailed("s_RB.nDeadListNum < (int)NUM_OF(s_RB.apDeadList)", gRoboBattleSourceFile, 0x2C7);
    }
    debugLogSourcePosition(gRoboBattleSourceFile, 0x2C9, "DEAD LIST ADD %s", battleUnit->name);
    deadListCounter = &battleTable->deadListCount;
    battleTable->deadList[*deadListCounter] = battleUnit;
    *deadListCounter += 1;
}

/* BattleActor.actorFlags: a reserve member is to take the place of a dead unit ("RESERVER REPLASE"). */
#define ROBO_ACTOR_FLAG_RESERVE_REPLACE 0x20

void roboActorLoadModelResources(BattleActor *actor);

/* Brings in the reserve actor if it is flagged: takes a dead unit of its side out of the registered units
   (players also swap roster entries) and appends the actor to the order. */
void roboBattleReserveReplace(BattleActor *actor) {
    BattleActor *dead;
    BattleActor *candidate;
    struct XenoActor *motion;
    s32 deadRosterIndex;
    s32 actorRosterIndex;
    s32 i;

    if (actor->actorFlags & ROBO_ACTOR_FLAG_RESERVE_REPLACE) {
        debugLogSourcePosition(gRoboBattleSourceFile, 0x2D5, "RESERVER REPLASE new:%s", actor->name);
        roboActorLoadModelResources(actor);
        dead = 0;
        if (!roboMapIsAirField(roboBattleStateBlockGet())) {
            motion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
            motion->shadowKind = 2;
        }
        battleActorStateSet(actor, 1, 0, 0);
        if (roboCurrentIsPlayer(actor)) {
            for (i = 0; i < gRoboBattleTable.deadListCount; i++) {
                candidate = gRoboBattleTable.deadList[i];
                if (candidate != 0 && roboCurrentIsPlayer(candidate)) {
                    gRoboBattleTable.deadList[i] = 0;
                    dead = candidate;
                    break;
                }
            }
            if (dead == 0) {
                assertFailed("pDead", gRoboBattleSourceFile, 0x2EA);
            }
            deadRosterIndex = battleRosterEntryIdIndexGet(dead->battleKey);
            actorRosterIndex = battleRosterEntryIdIndexGet(actor->battleKey);
            battleRosterEntrySwap(deadRosterIndex, actorRosterIndex, 1);
        } else {
            for (i = 0; i < gRoboBattleTable.deadListCount; i++) {
                candidate = gRoboBattleTable.deadList[i];
                if (candidate != 0 && roboCurrentIsEnemy(candidate)) {
                    gRoboBattleTable.deadList[i] = 0;
                    dead = candidate;
                    break;
                }
            }
        }
        if (dead == 0) {
            assertFailed("pDead", gRoboBattleSourceFile, 0x2FB);
        }
        roboOrderAppend(roboBattleUnitSlot(actor));
        battleActorSlotsClearFlags();
        actor->actorFlags &= ~ROBO_ACTOR_FLAG_RESERVE_REPLACE;
    }
}

/* Empty step: does nothing. */
void roboNoopStep(void) {
}

extern const DoublewordAlignedVector4 gRoboMoveStartVelocity;
extern float cameraYawOpposite(void);
extern void xglPadGetAnalog(Vector4 *src, float *x, float *z, s32 flag);
extern void xglVectorLength(Vector4 *dst, Vector4 *src);
extern void xglDirectionToRotation(Vector4 *dst, Vector4 *src);
extern void xglMatrixStackUnit(void);
extern void xglMatrixStackRotY(float value);
extern void xglMatrixStackMulVector(Vector4 *dst, Vector4 *src);
extern float xglWrapAngleSigned(float angle);

/* Turn angle limits of the stick move: pi/4 walks forward, 3*pi/4 turns the unit around. */
#define ROBO_TURN_FORWARD_LIMIT 0.7853982f
#define ROBO_TURN_AROUND_LIMIT 2.3561945f

/* Per-frame movement of a player unit from the pad record: the button 0x4 lifts it by 0.6 and the button 0x1 lowers it, and
 * the stick moves it along the camera's opposite yaw and turns it toward the stick. The move state is 7 forward or rising,
 * 10 turning around or lowering, 8 and 9 for the two turn sides, 2 idle. */
void roboPlayerMoveFromPad(BattleActor *actor, PadRecord *pad) {
    float cameraYaw;
    float lift;
    float turn;
    float absTurn;
    Vector4 dir;
    DoublewordAlignedVector4 velocity;
    Vector4 stickAngles;
    Vector4 nextPosition;
    Vector4 stickLength;

    cameraYaw = cameraYawOpposite();
    velocity = gRoboMoveStartVelocity;
    lift = 0.0f;
    if (padHeldAll(pad, 4) != 0) {
        lift = 0.6f;
    } else if (padHeldAll(pad, 1) != 0) {
        lift = -0.6f;
    }
    xglPadGetAnalog((Vector4 *) pad, &dir.x, &dir.z, 1);
    dir.y = 0.0f;
    dir.w = 1.0f;
    xglVectorLength(&stickLength, &dir);
    if (0.1f < stickLength.x) {
        dir.x = -dir.x;
        dir.z = -dir.z;
        xglDirectionToRotation(&stickAngles, &dir);
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        velocity.z = stickLength.x;
        xglMatrixStackUnit();
        xglMatrixStackRotY(stickAngles.y + cameraYaw);
        xglMatrixStackMulVector(&velocity, &velocity);
        turn = xglWrapAngleSigned(stickAngles.y + cameraYaw - actor->rotation.y);
        absTurn = __builtin_fabsf(turn);
        if (absTurn < ROBO_TURN_FORWARD_LIMIT) {
            if (actor->actorState != 7) {
                battleActorStateSet(actor, 7, 0, 0);
            }
        } else if (ROBO_TURN_AROUND_LIMIT < absTurn) {
            if (actor->actorState != 10) {
                battleActorStateSet(actor, 10, 0, 0);
            }
        } else if (turn < 0.0f) {
            if (actor->actorState != 8) {
                battleActorStateSet(actor, 8, 0, 0);
            }
        } else {
            if (actor->actorState != 9) {
                battleActorStateSet(actor, 9, 0, 0);
            }
        }
    } else {
        if (0.1f <= lift) {
            if (actor->actorState != 7) {
                battleActorStateSet(actor, 7, 0, 0);
            }
        } else if (lift < 0.0f) {
            if (actor->actorState != 10) {
                battleActorStateSet(actor, 10, 0, 0);
            }
        } else {
            if (actor->actorState != 2) {
                battleActorStateSet(actor, 2, 0, 0);
            }
        }
    }
    Vu0AddVectorXYZ(&nextPosition, &actor->position, &velocity);
    nextPosition.y += lift;
    battleActorSetPosition(actor, &nextPosition);
}

/* Address of the unit slot battleSlotIndex, with an assert on the index and the caller's file and line. */
void *roboBattleUnitGet(u32 battleSlotIndex, const char *callerFile, s32 callerLine) {
    if (battleSlotIndex >= ROBO_BATTLE_UNIT_COUNT) {
        /* JP: 何を指定した？ %s:%d index:%d
         * EN: What was specified? %s:%d index:%d */
        assertFailedWithFormat("0 <= nIndex && nIndex < RINST_NUM", gRoboBattleSourceFile, 0x393, "\262\277\244\362\273\330\304\352\244\267\244\277\241\251 %s:%d index:%d", callerFile, callerLine, battleSlotIndex);
    }
    return &gRoboBattleTable.units[battleSlotIndex];
}

/* Index of the unit slot whose address is actor, or -1 when no slot holds it. */
int roboBattleUnitSlot(struct BattleActor *actor) {
    s32 unitSlot;

    for (unitSlot = 0; unitSlot < ROBO_BATTLE_UNIT_COUNT; unitSlot++) {
        if (actor == roboBattleUnitGet(unitSlot, gRoboBattleSourceFile, 0x39D)) {
            return unitSlot;
        }
    }
    return -1;
}

/* The battle actor whose battleUnit is unitSide, or 0. */
BattleActor *roboBattleActorFindByUnit(BattleUnitSide *unitSide) {
    s32 battleSlot;
    BattleActor *actor;

    for (battleSlot = 0; battleSlot < ROBO_BATTLE_UNIT_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x3A8);
        if (battleActorHasUnitHandle(actor) != 0 && actor->battleUnit == unitSide) {
            return actor;
        }
    }
    return 0;
}

/* The battle actor of the unit at index of the unit table. */
void *roboCurrentBattleUnitGet(s32 battleSlot) {
    BattleUnitSide *unitSide;

    unitSide = unitTblEntryGet(battleSlot);
    return roboBattleActorFindByUnit(unitSide);
}

/* Index of the unit's battle unit in the unit table 2, or -1. */
s32 roboUnitTblIndexFind(BattleActor *actor) {
    BattleUnit **battleUnitPtrs;
    s32 battleUnitPtrCount;
    s32 battleSlot;

    if (actor != 0) {
        battleUnitPtrCount = unitTblGet(2, &battleUnitPtrs);
        for (battleSlot = 0; battleSlot < battleUnitPtrCount; battleSlot++) {
            if (battleUnitPtrs[battleSlot] == actor->battleUnit) {
                return battleSlot;
            }
        }
    }
    return -1;
}

/* The state block of the robo battle table. */
RoboBattleState *roboBattleStateBlockGet(void) {
    return &gRoboBattleTable.state;
}

/* Whether the unit's slot is one of the player slots. */
s32 roboCurrentIsPlayer(BattleActor *actor) {
    s32 actorBattleSlot = roboBattleUnitSlot(actor);

    return actorBattleSlot >= 0 && actorBattleSlot < ROBO_BATTLE_PLAYER_COUNT;
}

/* Whether the unit's slot is one of the enemy slots. */
s32 roboCurrentIsEnemy(BattleActor *actor) {
    s32 actorBattleSlot = roboBattleUnitSlot(actor);

    return actorBattleSlot >= ROBO_BATTLE_PLAYER_COUNT && actorBattleSlot < ROBO_BATTLE_PLAYER_COUNT + ROBO_ENEMY_SLOT_COUNT;
}

/* First unit slot of a side: the player slots start at 0, the enemy slots after them. */
s32 roboFirstSlotForSide(s32 isPlayer) {
    return (isPlayer != 0) ? 0 : ROBO_BATTLE_PLAYER_COUNT;
}

/* Slot after the last unit slot of a side. */
s32 roboEndSlotForSide(s32 isPlayer) {
    return (isPlayer != 0) ? ROBO_BATTLE_PLAYER_COUNT : ROBO_BATTLE_UNIT_COUNT;
}

/* Number of unit slots of a side: the player slots or the enemy slots. */
s32 roboSlotCountForSide(s32 isPlayer) {
    return (isPlayer != 0) ? ROBO_BATTLE_PLAYER_COUNT : ROBO_ENEMY_SLOT_COUNT;
}

/* Slot range of the side of actor, or of the other side when sameSide is 0. */
void roboGetSideRange(BattleActor *actor, s32 sameSide, s32 *sideFirstSlot, s32 *sideEndSlot) {
    if (roboCurrentIsPlayer(actor) != 0) {
        if (sameSide != 0) {
            *sideFirstSlot = 0;
            *sideEndSlot = ROBO_BATTLE_PLAYER_COUNT;
        } else {
            *sideFirstSlot = ROBO_BATTLE_PLAYER_COUNT;
            *sideEndSlot = ROBO_BATTLE_UNIT_COUNT;
        }
    } else if (sameSide != 0) {
        *sideFirstSlot = ROBO_BATTLE_PLAYER_COUNT;
        *sideEndSlot = ROBO_BATTLE_UNIT_COUNT;
    } else {
        *sideFirstSlot = 0;
        *sideEndSlot = ROBO_BATTLE_PLAYER_COUNT;
    }
}

/* Always reports that no query is pending. */
s32 roboQueryDisabled(void) {
    return 0;
}

/* Returns the flag word of the robo battle table. */
s32 roboBattleFrameCountGet(void) {
    return gRoboBattleTable.frameCounter;
}

/* Returns the serial of the robo battle table (see roboUnitTableSerialBump). */
s32 roboSerialGet(void) {
    return gRoboBattleTable.serial;
}

/* Increments the serial of the robo battle table. */
void roboUnitTableSerialBump(void) {
    RoboBattleTable *battleTable = &gRoboBattleTable;

    battleTable->serial += 1;
}

/* Counts the living player units into aliveCount and returns the player result. */
s32 roboPlayerAliveScan(s32 *aliveCount) {
    s32 playerIndex;
    void *battleUnit;

    if (aliveCount != 0) {
        *aliveCount = 0;
        for (playerIndex = 0; playerIndex < ROBO_BATTLE_PLAYER_COUNT; playerIndex++) {
            battleUnit = roboBattleUnitGet(playerIndex, gRoboBattleSourceFile, 0x427);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                *aliveCount += 1;
            }
        }
    }
    return gRoboBattleTable.playerResult;
}

/* Counts the living enemy units into aliveCount and returns the enemy result. */
s32 roboEnemyAliveScan(s32 *aliveCount) {
    s32 enemyIndex;
    void *battleUnit;

    if (aliveCount != 0) {
        *aliveCount = 0;
        for (enemyIndex = ROBO_BATTLE_PLAYER_COUNT; enemyIndex < ROBO_BATTLE_UNIT_COUNT; enemyIndex++) {
            battleUnit = roboBattleUnitGet(enemyIndex, gRoboBattleSourceFile, 0x438);
            if (battleActorHasUnitHandle(battleUnit) != 0) {
                *aliveCount += 1;
            }
        }
    }
    return gRoboBattleTable.enemyResult;
}

/* Motion actor of the current unit at index, or 0. */
void *roboCurrentMotionActorGet(s32 battleSlot) {
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet(battleSlot);
    if (currentBattleActor != 0) {
        /* Ternary: nested ifs or a combined guard with separate returns differ by 6 words (13 words instead of 14). */
        return currentBattleActor->battleUnit != 0 ? currentBattleActor->battleUnit->motionActor : 0;
    }
    return 0;
}

/* Returns the battle key of the current unit at index; kept: the null path returns nothing, as in the original. */
s32 roboCurrentBattleKeyGet(s32 battleSlot) {
    BattleActor *currentBattleActor;

    currentBattleActor = roboCurrentBattleUnitGet(battleSlot);
    if (currentBattleActor != 0) {
        return currentBattleActor->battleKey;
    }
}

/* Percent of the current unit at index as a ratio, or 5.0 when it has no stats; limit is always 10.0. */
void roboCurrentPercentRatio(s32 battleSlot, f32 *ratio, f32 *limit) {
    BattleActor *currentBattleActor;
    BattleUnitSide *battleUnit;
    BattleStats *battleStats;

    currentBattleActor = roboCurrentBattleUnitGet(battleSlot);
    if ((currentBattleActor != 0) && (battleUnit = currentBattleActor->battleUnit, (battleUnit != 0)) && (battleStats = battleUnit->stats, (battleStats != 0))) {
        if (ratio != 0) {
            *ratio = battleStats->percent / 100.0f;
        }
    } else if (ratio != 0) {
        *ratio = 5.0f;
    }
    if (limit != 0) {
        *limit = 10.0f;
    }
}

/* Effect cleanup: resets the effect world when active is set, otherwise releases the effect records of unlisted
 * owners. */
void roboEffectsCleanup(s32 active) {
    if (active != 0) {
        sefResetEffectWorld();
        return;
    }
    sefReleaseUnlistedEffects();
}

/* Stores the resume action of the thread block and sets resumeRequested. */
void roboResumeRequest(s32 resumeAction) {
    gBattleRequest.resumeAction = resumeAction;
    gRoboBattleTable.resumeRequested = 1;
}

/* Always reports that the robo battle is enabled. */
s32 roboIsEnabled(void) {
    return 1;
}

/* Activates the first player unit that is already active, or else the first one with a handle. */
void roboParamEnsureActive(void) {
    s32 battleSlot;
    s32 foundIndex;
    BattleActor *actor;

    foundIndex = -1;
    for (battleSlot = 0; battleSlot < ROBO_BATTLE_PLAYER_COUNT; battleSlot++) {
        actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x4AD);
        if (battleActorHasUnitHandle(actor) != 0 && actor->isLeader != 0) {
            foundIndex = battleSlot;
            break;
        }
    }
    if (foundIndex == -1) {
        for (battleSlot = 0; battleSlot < ROBO_BATTLE_PLAYER_COUNT; battleSlot++) {
            actor = roboBattleUnitGet(battleSlot, gRoboBattleSourceFile, 0x4B8);
            if (battleActorHasUnitHandle(actor) != 0) {
                roboParamSetActive(actor, 1);
                break;
            }
        }
    }
}

/* .bss: the uninitialized data of this file, in address order. */
RoboBattleTable gRoboBattleTable;
RoboEnemyList gRoboEnemyList;
