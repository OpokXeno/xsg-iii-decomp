/*
 * OV02 original TU 71: 0x00aa2268..0x00aa4a50 (50 functions)
 */
#include "common.h"
#include "quadword.h"
#include "shared.h"
#include "main/assert_fail.h"
#include "main/runtime.h"
#include "main/characterResourceTable.h"
#include "main/xgl_camera.h"
#include "ov02/robo.h"
#include "ov02/calc_hit.h"
#include "ov02/robo_motion.h"
#include "ov02/robo_cmd.h"
#include "ov02/robo_battle.h"
#include "ov02/robo_battle_table.h"
#include "ov02/unit_cmd.h"
#include "main/xc_decode.h"
#include "main/sefEffectRuntime.h"
#include "vu0_macro.h"
#include "ov02/boost_gauge.h"
#include "ov02/battle_stat_flags.h"
#include "ov02/unit_side_table.h"
#include "ov02/unit_tbl.h"
#include "ov02/calc.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/robo_menu.h"
#include "ov02/robo_res.h"
#include "ov02/sound_effect.h"
#include "main/xgl_matrix_stack.h"
#include "main/xeno_actor_motion.h"
#include "ov02/battle_data_records.h"
#include "ov02/robo_deadseq.h"
#include "ov02/robo_param.h"

typedef signed char s8;

typedef int s32;

typedef short s16;

typedef long long s64;

typedef unsigned long long u64;

typedef unsigned int u32;

typedef float f32;

typedef unsigned char u8;

/* Effect ids of the status effects: the first set bit of each stat group's table, and the 0x4000 bit (0x1A, posted at
 * start). */
#define ROBO_EFFECT_STATUS_GROUP0 0x1C
#define ROBO_EFFECT_STATUS_GROUP1 0x1D
#define ROBO_EFFECT_STATUS_BIT_4000 0x1A
/* The effect group id packs the category above this shift and the event below it. */
#define SEF_GROUP_ID_CATEGORY_SHIFT 0xC
/* The share of max HP, in percent, that the end of the countdown status (0x4000, value 1) takes from the unit. */
#define COUNTDOWN_HP_PERCENT 0x50

/* True when the actor has a battle unit whose motion actor exists. */
s32 battleActorHasUnitHandle(BattleActor *actor) {
    s32 hasUnitActor;
    BattleUnitSide *unitSide;

    hasUnitActor = 0;
    if (actor != 0) {
        unitSide = actor->battleUnit;
        if (unitSide != 0) {
            hasUnitActor = unitSide->motionActor != 0;
        }
    }
    return hasUnitActor;
}

/* Status effect bit tables: the first set bit of each stat group shows an effect. */
const s32 gStatusEffectBits0[6] = { 8, 16, 32, 64, 128, 256 };

const s32 gStatusEffectBits1[6] = { 0x40, 0x80, 0x100, 0x200, 0x400, 0x136 };

const char gBattleSourceFile[16] = "robo.euc.c";

/* True when the battle slot holds a battle actor with a unit handle; slot -1 is none. */
s32 battleSlotHasUnitHandle(s32 battleSlotIndex) {
    /* One combined guard: an early return for -1 followed by returning the comparison differs by 7 words, nested ifs by 1. */
    if (battleSlotIndex == -1 || battleActorHasUnitHandle(roboBattleUnitGet(battleSlotIndex, gBattleSourceFile, 0x31)) == 0) {
        return 0;
    }
    return 1;
}

/* Initialises the battle actor of the given key from its table entry. */
void battleActorInit(BattleActor *actor, s32 battleKey) {
    CharacterResourceEntry *gameOverEntry;

    gameOverEntry = characterResourceGet(battleKey);
    if (gameOverEntry == 0) {
        /* JP: BIC:%dは無効なインデックスです
         * EN: BIC:%d is an invalid index */
        assertFailedWithFormat("pBICInfo", gBattleSourceFile, 0x3F, "BIC:%d\244\317\314\265\270\372\244\312\245\244\245\363\245\307\245\303\245\257\245\271\244\307\244\271", battleKey);
    }
    memset(actor, 0, sizeof(BattleActor));
    actor->battleKey = battleKey;
    actor->entryKey = gameOverEntry->modelKey;
    actor->secondRecordKey = gameOverEntry->battleMotionPackKey;
    actor->name = battleKeyNameGet(battleKey);
    actor->delay = 1;
    queueReset(actor);
    actor->actorState = 0;
    actor->endAction = 0;
    actor->motionEndMargin = 0;
    actor->chainMotion = 0;
    actor->motionEnded = 1;
    QuadwordCopy(&actor->position, &gDefaultSpringOffset);
    QuadwordCopy(&actor->targetPosition, &gDefaultSpringOffset);
    QuadwordCopy(&actor->homePosition, &gDefaultSpringOffset);
    QuadwordCopy(&actor->rotation, &gDefaultSpringOffset);
    QuadwordCopy(&actor->targetRotation, &gDefaultSpringOffset);
    QuadwordCopy(&actor->homeRotation.vector, &gDefaultSpringOffset);
    actor->targetAlpha = 1.0f;
    actor->alpha = 1.0f;
    actor->distanceMargin = 15.0f;
    actor->turnCount = 1;
    actor->targetSlot = 0;
    actor->actorFlags = 1;
    roboDeadseqSetFirstMotion(actor);
    vectorRowsZero(&actor->vectorRows);
}

/* Callees defined further down this file. */
void battleActorReleaseWeapon(BattleActor *actor, s32 index);
void battleActorReleaseUnit(BattleActor *actor);
void battleActorDetachUnitSide(BattleActor *actor);

/* Removes the actor from the battle: its weapons and unit are released. With activateNext set and the actor active, the
 * next living player slot after its own is set active. */
void battleActorRemove(BattleActor *actor, s32 activateNext) {
    s32 handOverSlot;
    s32 i;
    BattleActor *candidateUnit;
    BattleStats *candidateStats;

    if (battleActorHasUnitHandle(actor) == 0) {
        return;
    }
    roboActorModeEnd(actor);
    battleActorHide(actor);
    for (i = 0; i < WPN_EQU_MAX; i++) {
        battleActorReleaseWeapon(actor, i);
    }
    battleActorReleaseUnit(actor);
    if (activateNext != 0) {
        actor->actorFlags |= 0x400;
        if (actor->isLeader != 0) {
            handOverSlot = roboBattleUnitSlot(actor) + 1;
            for (i = 0; i < ROBO_BATTLE_PLAYER_COUNT; i++) {
                if (handOverSlot >= ROBO_BATTLE_PLAYER_COUNT) {
                    handOverSlot -= ROBO_BATTLE_PLAYER_COUNT;
                }
                candidateUnit = roboBattleUnitGet(handOverSlot, gBattleSourceFile, 0x9B);
                if (battleActorHasUnitHandle(candidateUnit) != 0) {
                    candidateStats = ROBO_ACTOR_STATS(candidateUnit);
                    if (candidateStats->hp > 0) {
                        roboParamSetActive(candidateUnit, 1);
                        break;
                    }
                }
            }
        }
    }
    roboParamSetActive(actor, 0);
    battleActorDetachUnitSide(actor);
}

s32 roboActorModeClear(void *, void *);

/* Claims a unit side for the actor and gives it the actor's battle entry; asserts when either is missing. */
void battleActorAttachUnitSide(BattleActor *actor) {
    BattleStats *entryForKey;
    BattleStats *acquiredEntry;
    BattleUnitSide *unitSide;
    BattleStats *resetBattleEntry;

    unitSide = unitSideClaim();
    actor->battleUnit = unitSide;
    if (unitSide == 0) {
        assertFailed("pRobo->pObjUnit", gBattleSourceFile, 0xB5);
    }
    unitSide->targetingFlags = 0;
    commandQueueInit(&unitSide->commandQueue, unitSide->commandQueueStorage, 0x20);
    entryForKey = battleEntryFindByKey(actor->battleKey);
    acquiredEntry = battleEntryAcquire(actor->battleUnit, actor->battleKey);
    actor->battleUnit->stats = acquiredEntry;
    if (acquiredEntry == 0) {
        assertFailed("pRobo->pObjUnit->pUnitData", gBattleSourceFile, 0xBD);
    }
    if (entryForKey == 0) {
        unitSideInitEntry(actor->battleUnit, actor->battleKey);
    }
    ROBO_ACTOR_STATS(actor)->waitWeight = 1;
    resetBattleEntry = ROBO_ACTOR_STATS(actor);
    resetBattleEntry->soundSlot = -1;
    roboActorModeClear(actor, resetBattleEntry);
}

/* Releases the actor's unit side; an enemy also releases its battle entry. */
void battleActorDetachUnitSide(BattleActor *actor) {
    battleActorApplyPendingHalfTurn(actor);
    if (roboCurrentIsEnemy(actor) != 0) {
        battleEntryRelease(actor->battleUnit);
    }
    unitSideRelease(actor->battleUnit);
    actor->battleUnit = 0;
}

const char gBattleImageTypeName[8] = "image";

/* JP: リソース取得に失敗 %s chr:0x%X
 * EN: Resource acquisition failed %s chr:0x%X */
const char gBattleResourceFailedFormat[32] = "\245\352\245\275\241\274\245\271\274\350\306\300\244\313\274\272\307\324 %s chr:0x%X";

const char gBattleMdlAssertMessage[32] = "pAct->rsrc[XAct_Rsrc_MDL]";

/* JP: PXYが見つかりません %s
 * EN: PXY not found %s */
const char gBattlePxyNotFoundFormat[24] = "PXY\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 %s";

const char gBattleTexAssertMessage[32] = "pAct->rsrc[XAct_Rsrc_TEX]";

/* JP: TXYが見つかりません %s
 * EN: TXY not found %s */
const char gBattleTxyNotFoundFormat[24] = "TXY\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 %s";

const char gBattleXhrAssertMessage[32] = "pAct->rsrc[XAct_Rsrc_XHR]";

/* JP: XHRが見つかりません %s
 * EN: XHR not found %s */
const char gBattleXhrNotFoundFormat[24] = "XHR\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 %s";

const char gBattleEpfAssertMessage[32] = "pAct->rsrc[XAct_Rsrc_EPF]";

/* JP: EPFが見つかりません %s
 * EN: EPF not found %s */
const char gBattleEpfNotFoundFormat[24] = "EPF\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 %s";

const char gBattlePayloadAssert[16] = "bSuccess";

const char gBattlePvSoundName[8] = "pvSound";

/* JP: キャラ常駐SEが見つかりません %s
 * EN: Character-resident SE not found %s */
const char gBattleCharSeNotFoundFormat[32] = "\245\255\245\343\245\351\276\357\303\363SE\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 %s";

const char gBattleXapAssertMessage[32] = "pAct->rsrc[XAct_Rsrc_XAP]";

/* JP: XAPが見つかりません %s
 * EN: XAP not found %s */
const char gBattleXapNotFoundFormat[24] = "XAP\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 %s";

const char gBattleUnoAssertMessage[16] = "uno != - 1";

/* JP: ユニットに空きがありません %s
 * EN: No free unit slot %s */
const char gBattleNoFreeUnitFormat[32] = "\245\346\245\313\245\303\245\310\244\313\266\365\244\255\244\254\244\242\244\352\244\336\244\273\244\363 %s";

const char gBattlePDeadName[8] = "pDead";

const char gBattleWeaponKeyFormat[24] = "wpn:0x%X key:0x%X";

/* Callees of the actor builders that this file does not declare yet (their return values are unused here). */
struct XenoActor *XenoActorAlloc(void);
int xcLocatePayload(XcPayloadLinks **payload, u8 *source);
void seBindObjectSound(BattleActor *actor, void *section);
void battleResourceRetain(s32 sectionAddress);
void roboActorMountWeapon(BattleActor *actor, s32 slot);

/* Builds the battle actor's motion actor from its table entries: the chr resources, the payload sections and the sound,
 * then loads the weapon slots of the unit. */
void roboActorLoadModelResources(BattleActor *actor) {
    s32 slot;
    s32 chrResource;
    s32 secondRecordChr;
    s32 firstSectionAddress;
    s32 secondSectionAddress;
    s32 thirdSectionAddress;
    s32 secondMissing;
    s32 thirdMissing;
    void *unitSectionAddress;
    XenoActor *motionActor;
    XcPayloadLinks *payloadBlock;
    XcPayloadLinks *payload;

    motionActor = XenoActorAlloc();
    chrResource = RgDispModelFindByName(actor->entryKey);
    if (chrResource == 0) {
        assertFailedWithFormat(gBattleImageTypeName, gBattleSourceFile, 0xED, gBattleResourceFailedFormat,
                      actor->name, actor->entryKey);
    }
    actor->battleUnit->motionActor = motionActor;
    actor->actorFlags |= 2;
    itemLinksLoadFromChr(motionActor, chrResource);
    if (motionActor->rsrc[XAct_Rsrc_MDL] == 0) {
        assertFailedWithFormat(gBattleMdlAssertMessage, gBattleSourceFile, 0xF5, gBattlePxyNotFoundFormat,
                      actor->name);
    }
    if (motionActor->rsrc[XAct_Rsrc_TEX] == 0) {
        assertFailedWithFormat(gBattleTexAssertMessage, gBattleSourceFile, 0xF6, gBattleTxyNotFoundFormat,
                      actor->name);
    }
    if (motionActor->rsrc[XAct_Rsrc_XHR] == 0) {
        assertWarnFormatted(gBattleXhrAssertMessage, gBattleSourceFile, 0xF8, gBattleXhrNotFoundFormat,
                      actor->name);
    }
    if (motionActor->rsrc[XAct_Rsrc_EntryTableC] == 0) {
        assertWarnFormatted(gBattleEpfAssertMessage, gBattleSourceFile, 0xF9, gBattleEpfNotFoundFormat,
                      actor->name);
    }
    if (actor->secondRecordKey != 0) {
        secondRecordChr = RgDispModelFindByName(actor->secondRecordKey);
        if (xcLocatePayload(&payloadBlock, (u8 *) secondRecordChr) == 0) {
            assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x101);
        }
        payload = payloadBlock;
        if (payload->firstPresent != 0) {
            firstSectionAddress = (s32) payload + payload->firstOffset;
        } else {
            firstSectionAddress = 0;
        }
        secondMissing = payload->secondPresent == 0;
        motionActor->rsrc[XAct_Rsrc_XAP] = (void *) firstSectionAddress;
        if (secondMissing == 0) {
            secondSectionAddress = (s32) payload + payload->secondOffset;
        } else {
            secondSectionAddress = 0;
        }
        thirdMissing = payload->thirdPresent == 0;
        actor->unitSefHandle = (void *) secondSectionAddress;
        if (thirdMissing == 0) {
            thirdSectionAddress = (s32) payload + payload->thirdOffset;
        } else {
            thirdSectionAddress = 0;
        }
        if (thirdSectionAddress == 0) {
            assertWarnFormatted(gBattlePvSoundName, gBattleSourceFile, 0x108, gBattleCharSeNotFoundFormat,
                          actor->name);
        } else {
            seBindObjectSound(actor, (void *) thirdSectionAddress);
        }
    }
    if (motionActor->rsrc[XAct_Rsrc_XAP] == 0) {
        assertWarnFormatted(gBattleXapAssertMessage, gBattleSourceFile, 0x10F, gBattleXapNotFoundFormat,
                      actor->name);
    }
    XenoActorRebuildBuffers(motionActor);
    xenoActorSetMotionStateBit80(motionActor);
    motionActor->shadowKind = 0;
    unitSectionAddress = actor->unitSefHandle;
    motionActor->unmodeled_0a0 = 0.5f;
    motionActor->drawFlags &= ~4;
    battleResourceRetain(unitSectionAddress);
    slot = 0;
    do {
        if (ROBO_ACTOR_STATS(actor)->weapons[slot] != 0) {
            roboActorMountWeapon(actor, slot);
        }
        slot = slot + 1;
    } while (slot < 4);
    if (roboCurrentIsPlayer(actor) != 0) {
        unitTblSet(0, actor->battleUnit);
        return;
    }
    unitTblSet(1, actor->battleUnit);
}

void XenoActorRelease(struct XenoActor *);
s32 battleResourceRelease(s32);

/* Releases the actor's unit: its sound slot for a player, its unit table entry, its sef handle and its motion actor. */
void battleActorReleaseUnit(BattleActor *actor) {
    s32 releasedSefHandle;
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    if (roboCurrentIsPlayer(actor) != 0) {
        unitSoundSlotRelease(actor->battleUnit);
    }
    unitTblRemove(actor->battleUnit);
    releasedSefHandle = (s32) actor->unitSefHandle;
    if (releasedSefHandle != 0) {
        battleResourceRelease(releasedSefHandle);
        actor->unitSefHandle = 0;
    }
    unitSide = actor->battleUnit;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
        if (unitActor != 0) {
            XenoActorRelease(unitActor);
            actor->battleUnit->motionActor = 0;
        }
    }
    actor->actorFlags &= ~2;
}

void RgDispModelBindNamed(s32 modelKey, s32 bindKey);

/* Binds the actor's model, the payloads and the weapon models of its unit slot, then copies the home position and rotation of the found unit. */
void roboActorBindGameOverEntry(BattleActor *actor) {
    CharacterResourceEntry *gameOverEntry;
    BattleActor *candidate;
    BattleActor *deadUnit;
    s32 freeSlot;
    s32 i;

    deadUnit = 0;
    gameOverEntry = characterResourceGet(actor->battleKey);
    battleActorAttachUnitSide(actor);
    if (roboCurrentIsPlayer(actor) != 0) {
        freeSlot = -1;
        for (i = 0; i < 3; i++) {
            if (unitTblEntryGet(i) == 0) {
                freeSlot = i;
                break;
            }
        }
        if (freeSlot == -1) {
            assertFailedWithFormat(gBattleUnoAssertMessage, gBattleSourceFile, 356, gBattleNoFreeUnitFormat,
                          actor->name);
        }
        for (i = 0; i < 4; i++) {
            candidate = roboBattleUnitGet(i, gBattleSourceFile, 360);
            if ((*(s64 *) &candidate->name & ((s64) 0x8800 << 27)) == ((s64) 0x8000 << 27)) {
                deadUnit = candidate;
                break;
            }
        }
        if (deadUnit == 0) {
            assertFailed(gBattlePDeadName, gBattleSourceFile, 369);
        }
        RgDispModelBindNamed(gameOverEntry->modelKey, 0xCF010100 + freeSlot);
        RgDispModelBindNamed(gameOverEntry->battleMotionPackKey, 0xCF020000 + freeSlot);
        if (ROBO_ACTOR_STATS(actor)->weapons[0] != 0) {
            debugLogSourcePosition(gBattleSourceFile, 376, gBattleWeaponKeyFormat,
                          weaponModelFileKeyGet(ROBO_ACTOR_STATS(actor)->weapons[0]), 0xCF010200 + freeSlot * 16);
            RgDispModelBindNamed(weaponModelFileKeyGet(ROBO_ACTOR_STATS(actor)->weapons[0]),
                                 0xCF010200 + freeSlot * 16);
        }
        if (ROBO_ACTOR_STATS(actor)->weapons[1] != 0) {
            debugLogSourcePosition(gBattleSourceFile, 381, gBattleWeaponKeyFormat,
                          weaponModelFileKeyGet(ROBO_ACTOR_STATS(actor)->weapons[1]), 0xCF010201 + freeSlot * 16);
            RgDispModelBindNamed(weaponModelFileKeyGet(ROBO_ACTOR_STATS(actor)->weapons[1]),
                                 0xCF010201 + freeSlot * 16);
        }
    } else {
        for (i = 4; i < 13; i++) {
            candidate = roboBattleUnitGet(i, gBattleSourceFile, 390);
            if ((*(s64 *) &candidate->name & ((s64) 0x8800 << 27)) == ((s64) 0x8000 << 27)) {
                deadUnit = candidate;
                break;
            }
        }
        if (deadUnit == 0) {
            assertFailed(gBattlePDeadName, gBattleSourceFile, 399);
        }
    }
    deadUnit->actorFlags |= 0x40;
    QuadwordCopy(&actor->homePosition, &deadUnit->homePosition);
    QuadwordCopy(&actor->homeRotation, &deadUnit->homeRotation);
    battleActorSetPosition(actor, &deadUnit->homePosition);
    battleActorFaceHome(actor, 1);
    actor->targetSlot = deadUnit->targetSlot;
    actor->targetAlpha = 1.0f;
    actor->alpha = 1.0f;
    actor->actorFlags |= 0x20;
}

/* Resets the actor to its first motion, clears its commands and sets state 1. */
void battleActorResetToStart(BattleActor *actor) {
    roboDeadseqSetFirstMotion(actor);
    vectorRowsZero(&actor->vectorRows);
    roboActorModeEnd(actor);
    queueClearCommands(actor);
    actor->turnCount = 1;
    actor->targetAlpha = 1.0f;
    actor->alpha = 1.0f;
    battleActorStateSet(actor, 1, 0, 0);
    battleActorRequestSlotState(actor);
}

s64 sefActorFlagsGet(struct XenoActor *);
s32 unitClearStatusBits(void *, s32);

/* Applies the sef flags of the unit's motion actor: 0x10 sets status bit 1, 0x8 clears status bits, 0x10000000 sets
 * unk_230[0]. */
void battleActorApplyEntryFlags(BattleActor *actor)
{
  struct XenoActor *unitActor;
  u64 unitSefFlags;
  BattleUnitSide *unitSide;
  BattleUnitSide *checkedUnitSide;
  unitSide = actor->battleUnit;
  unitActor = 0;
  if (unitSide != 0)
  {
    unitActor = unitSide->motionActor;
  }
  unitSefFlags = ((u64) (sefActorFlagsGet(unitActor) << 0x20)) >> 0x20;
  checkedUnitSide = actor->battleUnit;
  if ((checkedUnitSide != 0) && (checkedUnitSide->motionActor != 0))
  {
    if (unitSefFlags & 0x10)
    {
      unitSetStatusBits(actor, 1);
      debugLogSourcePosition(gBattleSourceFile, 0x1D7, "%s MOTOFF", actor->name);
    }
    if (unitSefFlags & 8)
    {
      unitClearStatusBits(actor, -2);
      debugLogSourcePosition(gBattleSourceFile, 0x1DB, "%s MOTON", actor->name);
    }
    if (unitSefFlags & 0x10000000)
    {
      actor->unk_230[0] = 1;
    }
  }
}

/* The alias-set-0 view of a vector of the unit's motion actor: the stores through it make cc1 reload the unit pointer. */
#define UNIT_ACTOR_VIEW(unitActor, field) ((DoublewordVector4 *) &(unitActor)->field)
/* The motion actor of the actor's unit, null without a unit. */
#define ROBO_UNIT_ACTOR(actor) ((actor)->battleUnit != 0 ? (actor)->battleUnit->motionActor : 0)

float xglWrapAngleSigned(float angle);
float xglWrapAnglePositive(float angle);
s32 xglWithinTolerance(float value, float reference, float tolerance);
float dptofp(double value);
double dpmul(double lhs, double rhs);
s32 vectorRowsUpdate(Vector4 *rows, Vector4 *push, float scale);
void battleActorHandleMotionEnd(BattleActor *actor);
void battleActorSetTargetRotation(BattleActor *actor, const Vector4 *newTargetRotation);
void xglVectorLength(float *length, const Vector4 *vector);
s32 scWaterCrossingSample(struct XenoActor *actor, s32 key);

/* Largest turn per frame of the facing angle, 20 degrees. */
#define BATTLE_ACTOR_TURN_LIMIT 0.34906587f

/* Moves the actor's rotation and position one frame towards their targets, copies them to the unit's motion actor and
 * smooths ratio towards ratioShadow */
void roboActorSteerTowardTarget(BattleActor *actor) {
    Vector4 pushOffset;
    Vector4 stepVector;
    float distanceToTarget;
    float turnStep;
    float ratioStep;
    BattleActor *targetActor;
    struct XenoActor *positionXActor;
    struct XenoActor *positionYActor;
    struct XenoActor *positionZActor;
    struct XenoActor *rotationXActor;
    struct XenoActor *rotationYActor;
    s32 i;

    roboBattleUnitSlot(actor);
    if (actor->battleUnit == 0) {
        return;
    }
    if (actor->battleUnit->motionActor == 0) {
        return;
    }
    if ((actor->actorFlags & 4) != 0 && actor->targetSlot != -1) {
        targetActor = roboBattleUnitGet(actor->targetSlot, gBattleSourceFile, 0x1EE);
        if (battleActorHasUnitHandle(targetActor) != 0) {
            xglVectorLookRotation(&pushOffset, &actor->position, &targetActor->position);
            QuadwordCopy(&stepVector, &actor->targetRotation);
            stepVector.y = pushOffset.y;
            battleActorSetTargetRotation(actor, &stepVector);
        }
    }
    turnStep = dptofp(dpmul(
        dptofp(dpmul(xglWrapAngleSigned(actor->targetRotation.y - actor->rotation.y), 0.3)), 0.3));
    if (turnStep < -BATTLE_ACTOR_TURN_LIMIT) {
        turnStep = -BATTLE_ACTOR_TURN_LIMIT;
    } else if (BATTLE_ACTOR_TURN_LIMIT < turnStep) {
        turnStep = BATTLE_ACTOR_TURN_LIMIT;
    }
    actor->rotation.y = xglWrapAnglePositive(actor->rotation.y + turnStep);
    Vu0SubVectorXYZ(&stepVector, &actor->targetPosition, &actor->position);
    stepVector.w = 1.0f;
    xglVectorLength(&distanceToTarget, &stepVector);
    xglVectorScaleXYZ(&stepVector, &stepVector, 0.3f);
    Vu0AddVectorXYZ(&actor->position, &stepVector, &actor->position);
    if (vectorRowsUpdate(&actor->vectorRows, &pushOffset, xglCameraGetFrameStep()) != 0) {
        Vu0AddVectorXYZ(&actor->position, &actor->position, &pushOffset);
        Vu0AddVectorXYZ(&actor->targetPosition, &actor->targetPosition, &pushOffset);
    }
    if ((actor->actorFlags & 8) == 0) {
        moveScriptClampHeight(&actor->position);
        moveScriptClampHeight(&actor->targetPosition);
    }
    positionXActor = ROBO_UNIT_ACTOR(actor);
    UNIT_ACTOR_VIEW(positionXActor, position)->vector.x = actor->position.x;
    positionYActor = ROBO_UNIT_ACTOR(actor);
    UNIT_ACTOR_VIEW(positionYActor, position)->vector.y = actor->position.y;
    positionZActor = ROBO_UNIT_ACTOR(actor);
    UNIT_ACTOR_VIEW(positionZActor, position)->vector.z = actor->position.z;
    rotationXActor = ROBO_UNIT_ACTOR(actor);
    UNIT_ACTOR_VIEW(rotationXActor, rotation)->vector.x = actor->rotation.x;
    rotationYActor = ROBO_UNIT_ACTOR(actor);
    UNIT_ACTOR_VIEW(rotationYActor, rotation)->vector.y = actor->rotation.y;

    ratioStep = 0.15f;
    battleActorHandleMotionEnd(actor);
    if (xglWithinTolerance(actor->targetAlpha, actor->alpha, ratioStep) != 0) {
        actor->alpha = actor->targetAlpha;
    } else if (actor->targetAlpha < actor->alpha) {
        actor->alpha -= ratioStep;
        if (actor->alpha < actor->targetAlpha) {
            actor->alpha = actor->targetAlpha;
        }
    } else {
        actor->alpha += ratioStep;
        if (actor->targetAlpha < actor->alpha) {
            actor->alpha = actor->targetAlpha;
        }
    }
    if (xglWithinTolerance(actor->alpha, 1.0f, 0.1f) != 0) {
        ROBO_UNIT_ACTOR(actor)->drawFlags &= ~0x10000;
        ROBO_UNIT_ACTOR(actor)->alpha = actor->alpha;
        for (i = 0; i < WPN_EQU_MAX; i++) {
            if (actor->members[i] != 0) {
                actor->members[i]->drawFlags &= ~0x10000;
                actor->members[i]->alpha = actor->alpha;
            }
        }
    } else {
        ROBO_UNIT_ACTOR(actor)->drawFlags |= 0x10000;
        ROBO_UNIT_ACTOR(actor)->alpha = actor->alpha;
        for (i = 0; i < WPN_EQU_MAX; i++) {
            if (actor->members[i] != 0) {
                actor->members[i]->drawFlags |= 0x10000;
                actor->members[i]->alpha = actor->alpha;
            }
        }
    }
    scWaterCrossingSample(ROBO_UNIT_ACTOR(actor), actor->battleKey);
}

const char gBattleTurnDebugFormat[48] = "Turn:%d Tar:%d Act:%d Mot:%d/%d F:%g(%d/%d)";
const char gBattleAnimPackNullFormat[40] = "Turn:%d Tar:%d Act:%d AnimPack==NULL";
const char gBattleEnAnDebugFormat[32] = "EN:%d/%d AN:%d/%d use:%d";

/* Runs the actor's motion callback while its unit has a motion actor. */
void battleActorRunCallback(BattleActor *actor) {
    if (actor->battleUnit != 0 && actor->battleUnit->motionActor != 0) {
        actor->callback(actor);
    }
}

void roboDeadListAdd(void *battleUnit);

/* Removes an actor whose dead sequence is done (ROBO_ACTOR_FLAG_DEAD_SEQ_DONE), adds it to the dead list again and clears the flag. */
void battleActorRetireDeadSeq(BattleActor *actor)
{
    if ((actor->actorFlags & ROBO_ACTOR_FLAG_DEAD_SEQ_DONE) != 0) {
        battleActorRemove(actor, 1);
        roboDeadListAdd(actor);
        actor->actorFlags &= ~ROBO_ACTOR_FLAG_DEAD_SEQ_DONE;
    }
}

static u64 gBattleDebugTextBuffer[32];

/* Formats the debug text of the actor into gBattleDebugTextBuffer: its motion slot and keys when the unit has keys, otherwise the animation pack line, then the energy and cost line. */
void roboActorDrawTurnDebug(BattleActor *actor) {
    s32 rangeStart;
    s32 rangeEnd;
    XenoActor *unitMotion;
    XenoActor *rangeMotion;
    XenoActor *slotMotion;
    XenoActor *currentSlotMotion;
    XenoActor *keyMotion;
    XenoActor *frameMotion;
    s32 keyBits;
    s32 updateCount;
    s32 unitIndex;
    s32 actorState;
    s16 currentSlot;
    s32 cost;
    char *debugText;
    char *debugBuffer;
    const char *turnFormat;

    if (battleActorHasUnitHandle(actor) == 0) {
        return;
    }
    unitMotion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
    if (unitMotion->motionKeys[1] != 0) {
        rangeMotion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        slotMotion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        XenoActorGetSlotRange(rangeMotion, 0, slotMotion->currentMotionSlot, &rangeStart, &rangeEnd);
        debugText = (char *) gBattleDebugTextBuffer;
        turnFormat = gBattleTurnDebugFormat;
        updateCount = actor->turnCount;
        unitIndex = actor->targetSlot;
        actorState = actor->actorState;
        currentSlotMotion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        currentSlot = currentSlotMotion->currentMotionSlot;
        keyMotion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        keyBits = *(s32 *) &keyMotion->motionKeys[1]->rangeMin;
        frameMotion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        sprintf(debugText, turnFormat, updateCount, unitIndex, actorState, currentSlot, keyBits,
                frameMotion->frame, rangeStart, rangeEnd);
    } else {
        sprintf(gBattleDebugTextBuffer, gBattleAnimPackNullFormat, actor->turnCount, actor->targetSlot,
                actor->actorState);
    }
    cost = roboParamCurrentModeCost(actor);
    debugBuffer = (char *) gBattleDebugTextBuffer;
    sprintf(debugBuffer, gBattleEnAnDebugFormat, (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->ep,
            (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->maxEp,
            (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->currentPoints, cost,
            (actor->battleUnit != 0 ? actor->battleUnit->stats : 0)->activeMode);
}

static char gBattleLabelBuffer[32];

/* Formats the actor's slot and battle key into gBattleLabelBuffer and returns it. */
char *battleActorLabel(BattleActor *actor) {
    s32 labelSlot;
    labelSlot = roboBattleUnitSlot(actor);
    sprintf(gBattleLabelBuffer, "index:%d BIC:%d", labelSlot, actor->battleKey);
    return gBattleLabelBuffer;
}

s32 XenoActorSetSolverPasses(struct XenoActor *, s32);

/* Sets the first word of the unit's motion actor to 0x1E. */
void battleActorRequestSlotState(BattleActor *actor) {
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    unitActor = 0;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
    }
    XenoActorSetSolverPasses(unitActor, 0x1E);
}

/* Copies the new position to the actor's position and target position. */
void battleActorSetPosition(BattleActor *actor, const Vector4 *newPosition) {
    QuadwordCopy(&actor->position, newPosition);
    QuadwordCopy(&actor->targetPosition, newPosition);
}

/* Copies the new position to the actor's target position. */
void battleActorSetTargetPosition(BattleActor *actor, const Vector4 *newTargetPosition) {
    QuadwordCopy(&actor->targetPosition, newTargetPosition);
}

/* Copies the new rotation to the actor's rotation and target rotation. */
void battleActorSetRotation(BattleActor *actor, const Vector4 *newRotation) {
    QuadwordCopy(&actor->rotation, newRotation);
    QuadwordCopy(&actor->targetRotation, newRotation);
}

/* Copies the new rotation to the actor's target rotation. */
void battleActorSetTargetRotation(BattleActor *actor, const Vector4 *newTargetRotation) {
    QuadwordCopy(&actor->targetRotation, newTargetRotation);
}

/* Sets actorFlags bit 0x4; with turnToTarget, turns the rotation's y towards the battle actor at the actor's unitIndex. */
void battleActorFaceTargetUnit(BattleActor *actor, s32 turnToTarget)
{
    Vector4 rotation;
    Vector4 vector;
    BattleActor *targetActor;

    actor->actorFlags |= 4;
    if (turnToTarget != 0) {
        targetActor = roboBattleUnitGet(actor->targetSlot, gBattleSourceFile, 0x2E2);
        xglVectorLookRotation(&rotation, &actor->position, &targetActor->position);
        QuadwordCopy(&vector, &actor->targetRotation);
        vector.y = rotation.y;
        battleActorSetRotation(actor, &vector);
    }
}

/* Clears actorFlags bit 0x4 and makes the actor face home: at once (isStarting) or by turning towards the home
 * rotation. */
void battleActorFaceHome(BattleActor *actor, s32 isStarting) {
    actor->actorFlags &= ~4;
    if (isStarting != 0) {
        battleActorSetRotation(actor, &actor->homeRotation.vector);
        return;
    }
    battleActorSetTargetRotation(actor, &actor->homeRotation.vector);
}

/* Minimum length of a battle actor's offset vector, the xglVectorLength threshold. */
#define BATTLE_ACTOR_MOVE_EPSILON 0.1f

/* True while the position or the rotation is further than BATTLE_ACTOR_MOVE_EPSILON from its target. */
s32 battleActorIsMoving(BattleActor *actor) {
    Vector4 delta;
    float length;

    Vu0SubVectorXYZ(&delta, &actor->targetPosition, &actor->position);
    delta.w = 1.0f;
    xglVectorLength(&length, &delta);
    if (length > BATTLE_ACTOR_MOVE_EPSILON) {
        return 1;
    }
    Vu0SubVectorXYZ(&delta, &actor->targetRotation, &actor->rotation);
    delta.x = xglWrapAngleSigned(delta.x);
    delta.y = xglWrapAngleSigned(delta.y);
    delta.z = xglWrapAngleSigned(delta.z);
    delta.w = 1.0f;
    xglVectorLength(&length, &delta);
    if (length > BATTLE_ACTOR_MOVE_EPSILON) {
        return 1;
    }
    return 0;
}

/* True for actorState 1 or 2. */
s32 battleActorIsStateActive(BattleActor *actor) {
    return actor->actorState - 1 < 2U;
}

/* Players first, then enemies. */
const RoboSlotRange gRoboSideSlotRanges[2] = { { 0, 4 }, { 4, 13 } };

/* Writes the slot range of the actor's side; advance selects the other side. */
void battleActorSideSlotRange(BattleActor *actor, s32 advance, s32 *sideFirstSlot, s32 *sideEndSlot) {
    s32 side;
    s32 sideIndex;

    side = roboCurrentIsEnemy(actor) != 0;
    if (advance) {
        side++;
    }
    /* Separate variable: masking side in place differs by 6 words. */
    sideIndex = side & 1;
    *sideFirstSlot = gRoboSideSlotRanges[sideIndex].firstSlot;
    *sideEndSlot = gRoboSideSlotRanges[sideIndex].endSlot;
}

/* The first slot of the opposing side that holds a battle actor with a unit handle, or -1. */
s32 battleActorFirstOpponentSlot(BattleActor *actor) {
    s32 opponentFirstSlot;
    s32 opponentEndSlot;
    s32 opponentSlot;
    s32 found;

    found = -1;
    battleActorSideSlotRange(actor, 1, &opponentFirstSlot, &opponentEndSlot);
    for (opponentSlot = opponentFirstSlot; opponentSlot < opponentEndSlot; opponentSlot++) {
        if (battleActorHasUnitHandle(roboBattleUnitGet(opponentSlot, gBattleSourceFile, 0x338)) != 0) {
            found = opponentSlot;
            break;
        }
    }
    return found;
}

/* Same as battleActorFirstOpponentSlot with advance 0 and the 0x34C source line. */
s32 battleActorFirstAllySlot(BattleActor *actor) {
    s32 allyFirstSlot;
    s32 allyEndSlot;
    s32 allySlot;
    s32 found;

    found = -1;
    battleActorSideSlotRange(actor, 0, &allyFirstSlot, &allyEndSlot);
    for (allySlot = allyFirstSlot; allySlot < allyEndSlot; allySlot++) {
        if (battleActorHasUnitHandle(roboBattleUnitGet(allySlot, gBattleSourceFile, 0x34C)) != 0) {
            found = allySlot;
            break;
        }
    }
    return found;
}

/* The stagger of the enemies' start frames: the slot ring, the frames between two enemies and the share of the
 * motion's range they are spread over. */
#define ENEMY_STAGGER_SLOTS 5
#define ENEMY_STAGGER_FRAMES 4.0f
#define ENEMY_STAGGER_RANGE_SHARE 0.4f

/* Resets the actor for a turn: command queue, state, slot and dispatch. An enemy also starts its motion at a stagger
 * offset within the motion's range. */
void battleActorResetForTurn(BattleActor *actor) {
    struct XenoActor *motion;
    float staggerSpan;
    float staggerOffset;

    roboBattleUnitSlot(actor);
    if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0) {
        return;
    }
    actor->unk_240 = 0;
    unitCommandQueueReset(actor->battleUnit);
    vectorRowsZero(&actor->vectorRows);
    battleActorStateReset(actor, 0);
    if (battleSlotHasUnitHandle(actor->targetSlot) == 0) {
        battleActorStoreAndRefresh(actor, battleActorFirstOpponentSlot(actor));
    }
    battleActorSetPosition(actor, &actor->homePosition);
    battleActorFaceHome(actor, 1);
    battleActorStateSet(actor, 1, 0, 0);
    if (roboCurrentIsEnemy(actor) != 0) {
        motion = actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
        staggerSpan = (motion->motionKeys[0]->rangeMax - motion->motionKeys[0]->rangeMin) * ENEMY_STAGGER_RANGE_SHARE;
        staggerOffset = (float) ((roboBattleUnitSlot(actor) - ROBO_BATTLE_PLAYER_COUNT) % ENEMY_STAGGER_SLOTS)
                 * ENEMY_STAGGER_FRAMES;
        if (staggerOffset < staggerSpan) {
            motion->frame = motion->motionKeys[0]->rangeMin + staggerOffset;
            /* XenoActor.stateFlags is the start of motion state A, a TiMRState. */
            tiMRStateSetPosition((TiMRState *) &motion->stateFlags, motion->frame);
        }
    }
    actor->targetAlpha = 1.0f;
    actor->alpha = 1.0f;
    battleActorApplyModeFlags(actor, 3);
    battleActorRequestSlotState(actor);
    battleActorFaceHome(actor, 0);
}

/* Turns the home rotation half a turn when the unit faces away (BATTLE_UNIT_FACING_AWAY), then clears that bit. */
void battleActorApplyPendingHalfTurn(BattleActor *actor) {
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    if (unitSide->targetingFlags & BATTLE_UNIT_FACING_AWAY) {
        actor->homeRotation.vector.y += PI_F;
        unitSide->targetingFlags &= ~BATTLE_UNIT_FACING_AWAY;
    }
}

void battleEpAddClamped(BattleActor *actor, s32 delta);
s32 battleEntryInfoFromOwner();
s32 battleSourceRecordCommitPending();
s32 battleSourceMarkUnitSlots();

/* Begins the actor's entry: faces its target, clears targetingFlags bit 0x2000, adds its max EP, clears the commands and
 * publishes the entry records. */
void battleActorBeginEntry(BattleActor *actor) {
    s32 unitFlagsCleared;
    BattleUnitSide *unitSide;
    BattleStats *battleEntry;

    battleActorFaceTargetUnit(actor, 0);
    unitSide = actor->battleUnit;
    actor->delay = 1;
    unitFlagsCleared = unitSide->targetingFlags & ~0x2000;
    unitSide->targetingFlags = unitFlagsCleared;
    battleEntry = ROBO_ACTOR_STATS(actor);
    battleEpAddClamped(actor, battleEntry->maxEp);
    queueClearCommands(actor);
    publishEntryRecords();
    battleEntryInfoFromOwner(actor);
    battleSourceRecordCommitPending(actor);
    battleSourceMarkUnitSlots(actor->targetSlot);
}

void battleSourceRecordClearSlots(void *);

/* End of the actor's action (it runs once, not per frame): counts down the running mode's wait, shows the member
 * actors 0 and 1, faces the unit home, sets actorFlags 0x8000 and counts the turn. */
void battleActorEndAction(BattleActor *actor) {
    s32 waitCount;
    struct XenoActor *childActorA;
    struct XenoActor *childActorB;

    if (actor == 0) {
        assertFailed("pRobo", gBattleSourceFile, 0x3BF);
    }
    if (ROBO_ACTOR_STATS(actor)->activeMode > 0) {
        waitCount = actor->modeWaitCount;
        if (waitCount >= 2) {
            actor->modeWaitCount = waitCount - 1;
        } else if (waitCount == 1) {
            roboActorModeEnd(actor);
        }
    }
    soundSlotReleaseCurrent();
    battleActorReleaseWeapon(actor, 3);
    childActorA = actor->members[0];
    if (childActorA != 0) {
        childActorA->drawFlags &= ~ACTOR_STATE_HIDDEN;
    }
    childActorB = actor->members[1];
    if (childActorB != 0) {
        childActorB->drawFlags &= ~ACTOR_STATE_HIDDEN;
    }
    battleActorFaceHome(actor, 0);
    battleSourceRecordClearSlots(actor);
    actor->actorFlags |= 0x8000;
    publishEntryRecords();
    actor->turnCount += 1;
}

const char gBattleMountDebugFormat[16] = "%s MOUNT:%d";

const char gBattleRweaponAssertMessage[40] = "RWEAPON(pParent,nActorIndex) == NULL";

/* JP: リソース取得に失敗 %s biw:0x%X
 * EN: Resource acquisition failed %s biw:0x%X */
const char gBattleBiwResourceFailedFormat[32] = "\245\352\245\275\241\274\245\271\274\350\306\300\244\313\274\272\307\324 %s biw:0x%X";

/* JP: PXYが見つかりません biw:0x%X
 * EN: PXY not found biw:0x%X */
const char gBattleBiwPxyNotFoundFormat[32] = "PXY\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 biw:0x%X";

/* JP: TXYが見つかりません biw:0x%X
 * EN: TXY not found biw:0x%X */
const char gBattleBiwTxyNotFoundFormat[32] = "TXY\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 biw:0x%X";

/* JP: XHRが見つかりません biw:0x%X
 * EN: XHR not found biw:0x%X */
const char gBattleBiwXhrNotFoundFormat[32] = "XHR\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 biw:0x%X";

/* JP: EPFが見つかりません biw:0x%X
 * EN: EPF not found biw:0x%X */
const char gBattleBiwEpfNotFoundFormat[32] = "EPF\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 biw:0x%X";

const char gBattleXapExt1AssertMessage[32] = "pAct->rsrc[XAct_Rsrc_XAP_Ext1]";

/* JP: XAPが見つかりません biw:0x%X
 * EN: XAP not found biw:0x%X */
const char gBattleBiwXapNotFoundFormat[32] = "XAP\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363 biw:0x%X";

void battleActorPostStartEvent(BattleActor *actor);
s32 roboEffectsCleanup(s32);
s32 battleCameraShotSet(s32, void *, void *, const char *, s32);
s32 entryTeardown();
s32 battleUnitSubmitQueuedValue(void *, s32, s32);

/* Checks the countdown status (stat 0x4000) of the actor at the end of its turn: when it is positive the countdown line
 * is shown, and at value 1 the countdown ends and takes COUNTDOWN_HP_PERCENT of the
 * unit's max HP. Returns whether the status was set. */
s32 battleActorCountdownCheck(BattleActor *actor) {
    BattleStats *battleEntry;
    s32 countdownValue;
    s32 scaledAmount;
    s32 started;
    BattleUnitSide *unitSide;
    void *targetRoboUnit;
    const char *countdownText;

    started = 0;
    countdownValue = calcStatGet(actor->battleUnit, 0, 0x4000);
    if (countdownValue > 0) {
        entryTeardown();
        roboEffectsCleanup(1);
        battleActorApplyModeFlags(actor, 3);
        battleActorSetPosition(actor, &actor->homePosition);
        battleActorFaceHome(actor, 1);
        targetRoboUnit = roboBattleUnitGet(actor->targetSlot, gBattleSourceFile, 0x3F6);
        battleCameraShotSet(0x10, actor, targetRoboUnit, gBattleSourceFile, 0x3F6);
        countdownText = stringTableEntryGet(countdownValue + 0x32);
        battleEntryStartDefault(countdownText);
        if (countdownValue == 1) {
            battleActorStateSet(actor, 0x1E, 0, 0);
            seStartDefaultVoice(0x29);
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, 0xD);
            unitSide = actor->battleUnit;
            battleEntry = ROBO_ACTOR_STATS(actor);
            scaledAmount = (battleEntry->maxHp * COUNTDOWN_HP_PERCENT) / 100;
            calcHp(unitSide, -scaledAmount);
            publishEntryRecords();
            battleUnitSubmitQueuedValue(actor, scaledAmount, 1);
            battleActorPostStartEvent(actor);
        } else {
            battleActorStateSet(actor, 1, 0, 0);
        }
        started = 1;
        battleActorRequestSlotState(actor);
    }
    calcStatTurn(actor->battleUnit);
    return started;
}

/* True when the current mode is 1 or 2, or the actor is not below height 0.4. */
s32 battleActorIsReady(BattleActor *actor) {
    s32 isReady;
    RoboBattleState *battleState;

    battleState = roboBattleStateBlockGet();
    isReady = roboMapIsAirField(battleState);
    if ((isReady != 0) || !(actor->position.y < 0.4f)) {
        isReady = 1;
    }
    return isReady;
}

s32 weaponModelFileKeyGet(s32 id);
void xenoActorSetMotionStateBit80(struct XenoActor *actor);
void XenoActorAttachChildToJoint(XenoActor *parent, XenoActor *child, s32 joint);

/* Builds the weapon motion actor of one slot from the weapon chr model and its payload sections (slot 3 uses the fixed payload at 0x00A19000) and stores it in members[slot]. */
void roboActorMountWeapon(BattleActor *actor, s32 slot) {
    XenoActor *weaponMotionActor;
    BattleUnit *battleUnit;
    BattleStats *jointStats;
    BattleStats *weaponStats;
    XenoActor *unitMotion;
    XcPayloadLinks *payloadBlock;
    XcPayloadLinks *payload;
    s16 jointId;
    s16 weaponId;
    s32 altTexBase;
    s32 chrResource;
    s32 payloadFound;
    s32 firstSectionAddress;
    s32 secondSectionAddress;
    s32 thirdSectionAddress;
    s32 entrySectionAddress;
    s32 xapSectionAddress;
    s32 drawFlags;

    weaponMotionActor = XenoActorAlloc();
    battleUnit = actor->battleUnit;
    jointStats = 0;
    if (battleUnit != 0) {
        jointStats = battleUnit->stats;
    }
    jointId = jointStats->joints[slot];
    weaponStats = battleUnit != 0 ? battleUnit->stats : 0;
    weaponId = weaponStats->weapons[slot];
    debugLogSourcePosition(gBattleSourceFile, 0x42A, gBattleMountDebugFormat, actor->name, slot);
    if (actor->members[slot] != 0) {
        assertFailed(gBattleRweaponAssertMessage, gBattleSourceFile, 0x42B);
    }
    if (slot == 3) {
        payloadFound = xcLocatePayload(&payloadBlock, (u8 *) 0x00A19000);
    } else {
        altTexBase = weaponModelFileKeyGet(weaponId);
        chrResource = RgDispModelFindByName(altTexBase);
        if (chrResource == 0) {
            assertFailedWithFormat(gBattleImageTypeName, gBattleSourceFile, 0x435, gBattleBiwResourceFailedFormat,
                          actor->name, weaponId);
        }
        payloadFound = xcLocatePayload(&payloadBlock, (u8 *) chrResource);
    }
    if (payloadFound == 0) {
        assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x43A);
    }
    payload = payloadBlock;
    if (payload->firstPresent != 0) {
        firstSectionAddress = (s32) payload + payload->firstOffset;
    } else {
        firstSectionAddress = 0;
    }
    weaponMotionActor->rsrc[XAct_Rsrc_MDL] = (void *) firstSectionAddress;
    if (payload->secondPresent != 0) {
        secondSectionAddress = (s32) payload + payload->secondOffset;
    } else {
        secondSectionAddress = 0;
    }
    weaponMotionActor->rsrc[XAct_Rsrc_TEX] = (void *) secondSectionAddress;
    if (payload->thirdPresent != 0) {
        thirdSectionAddress = (s32) payload + payload->thirdOffset;
    } else {
        thirdSectionAddress = 0;
    }
    weaponMotionActor->rsrc[XAct_Rsrc_XHR] = (void *) thirdSectionAddress;
    if (payload->fourthPresent != 0) {
        entrySectionAddress = (s32) payload + payload->fourthOffset;
    } else {
        entrySectionAddress = 0;
    }
    weaponMotionActor->rsrc[XAct_Rsrc_EntryTableC] = (void *) entrySectionAddress;
    if (weaponMotionActor->rsrc[XAct_Rsrc_MDL] == 0) {
        assertFailedWithFormat(gBattleMdlAssertMessage, gBattleSourceFile, 0x441, gBattleBiwPxyNotFoundFormat,
                      weaponId);
    }
    if (weaponMotionActor->rsrc[XAct_Rsrc_TEX] == 0) {
        assertFailedWithFormat(gBattleTexAssertMessage, gBattleSourceFile, 0x442, gBattleBiwTxyNotFoundFormat,
                      weaponId);
    }
    if (weaponMotionActor->rsrc[XAct_Rsrc_XHR] == 0) {
        assertWarnFormatted(gBattleXhrAssertMessage, gBattleSourceFile, 0x443, gBattleBiwXhrNotFoundFormat,
                      weaponId);
    }
    if (weaponMotionActor->rsrc[XAct_Rsrc_EntryTableC] == 0) {
        assertWarnFormatted(gBattleEpfAssertMessage, gBattleSourceFile, 0x444, gBattleBiwEpfNotFoundFormat,
                      weaponId);
    }
    payload = payloadBlock;
    if (slot == 3) {
        weaponMotionActor->rsrc[XAct_Rsrc_XAP] = 0;
        unitMotion = 0;
        if (actor->battleUnit != 0) {
            unitMotion = actor->battleUnit->motionActor;
        }
        weaponMotionActor->rsrc[XAct_Rsrc_5] = unitMotion->rsrc[XAct_Rsrc_5];
        if (weaponMotionActor->rsrc[XAct_Rsrc_5] == 0) {
            assertWarnFormatted(gBattleXapExt1AssertMessage, gBattleSourceFile, 0x44A, gBattleBiwXapNotFoundFormat,
                          weaponId);
        }
    } else {
        if (payload->fifthPresent != 0) {
            xapSectionAddress = (s32) payload + payload->fifthOffset;
        } else {
            xapSectionAddress = 0;
        }
        weaponMotionActor->rsrc[XAct_Rsrc_XAP] = (void *) xapSectionAddress;
        weaponMotionActor->rsrc[XAct_Rsrc_5] = 0;
        if (xapSectionAddress == 0) {
            assertWarnFormatted(gBattleXapAssertMessage, gBattleSourceFile, 0x44E, gBattleBiwXapNotFoundFormat,
                          weaponId);
        }
    }
    XenoActorRebuildBuffers(weaponMotionActor);
    xenoActorSetMotionStateBit80(weaponMotionActor);
    weaponMotionActor->shadowKind = 0;
    drawFlags = weaponMotionActor->drawFlags & ~4;
    weaponMotionActor->unmodeled_0a0 = 0.5f;
    weaponMotionActor->drawFlags = drawFlags;
    actor->members[slot] = weaponMotionActor;
    XenoActorAttachChildToJoint(actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0,
                                (XenoActor *) ((s32 *) actor->members)[slot], jointId);
}

/* The unit's motion actor, or 0 while the actor has no unit. */
static inline struct XenoActor *battleActorMotionActor(BattleActor *actor) {
    return actor->battleUnit != 0 ? actor->battleUnit->motionActor : 0;
}

int XenoActorReleaseChild(struct XenoActor *parent, struct XenoActor *child);
void roboModeEffectRelease(BattleActor *actor);
void battleActorPostResetEvents(BattleActor *actor);

/* Releases the weapon member at weaponIndex (0 to WPN_EQU_MAX - 1). */
void battleActorReleaseWeapon(BattleActor *actor, s32 weaponIndex) {
    if (weaponIndex < 0 || weaponIndex >= WPN_EQU_MAX) {
        assertFailed("0 <= nActorIndex && nActorIndex < WPN_EQU_MAX", gBattleSourceFile, 0x466);
    }
    if (actor->members[weaponIndex] != 0) {
        XenoActorReleaseChild(battleActorMotionActor(actor), actor->members[weaponIndex]);
        XenoActorRelease(actor->members[weaponIndex]);
        actor->members[weaponIndex] = 0;
    }
}

/* Ends the dispatch mode, hides the motion actor and resets the actor's events. The flags are
 * written as two accessor reads: `|= ACTOR_STATE_HIDDEN` evaluates the accessor once (29 words instead of 33). */
void battleActorHide(BattleActor *actor) {
    if (actor->battleUnit != 0 && actor->battleUnit->motionActor != 0) {
        battleActorFaceHome(actor, 0);
        battleActorMotionActor(actor)->drawFlags = battleActorMotionActor(actor)->drawFlags | ACTOR_STATE_HIDDEN;
        roboModeEffectRelease(actor);
        battleActorPostResetEvents(actor);
    }
}

/* Applies the mode flags: bit 2 re-spawns the mode effect (event 0x15) when the unit's activeMode is positive; bit 1
 * spawns the status effects; the motion actor is shown. */
void battleActorApplyModeFlags(BattleActor *actor, s32 actionFlags)
{
    BattleUnitSide *checkedUnitSide;
    BattleUnitSide *unitSide;
    struct XenoActor *unitActor;
    struct XenoActor *checkedUnitActor;

    unitSide = actor->battleUnit;
    if ((unitSide != 0) && (unitSide->motionActor != 0))
    {
        if (actionFlags & 2)
        {
            if (unitSide->stats->activeMode > 0)
            {
                roboModeEffectRelease(actor);
                actor->modeSefHandle = battleActorSpawnEvent(actor, 0, ROBO_EFFECT_CATEGORY, 0x15);
            }
        }
        if ((actionFlags & 1) != 0)
        {
            battleActorSpawnStatusEffects(actor);
        }
        checkedUnitActor = 0;
        checkedUnitSide = actor->battleUnit;
        actor->targetAlpha = 1.0f;
        actor->alpha = 1.0f;
        if (checkedUnitSide != 0)
        {
            checkedUnitActor = checkedUnitSide->motionActor;
        }
        unitActor = 0;
        if (checkedUnitSide != 0)
        {
            unitActor = checkedUnitSide->motionActor;
        }
        checkedUnitActor->drawFlags = unitActor->drawFlags & ~ACTOR_STATE_HIDDEN;
    }
}

/* Clears the shadow ratio, releases the mode effect and posts the reset events. */
void battleActorReset(BattleActor *actor) {
    actor->targetAlpha = 0;
    roboModeEffectRelease(actor);
    battleActorPostResetEvents(actor);
}

extern const char gBattlePayloadAssert[];

/* Fixed address of the payload handed to xcLocatePayload. */
#define BATTLE_PAYLOAD_ADDRESS 0x00980000

/* the assert's format: no extended motion, with the BIC key and name */
/* Applies the action entry's weapon data to the actor and attaches the sections of the fixed payload: the first is
 * the extended motion, the second the result data, the third is the extended sound.
 * extMotion and resultData are pointers: stored as ints the function differs by 17 words, because the next section's
 * load cannot move above the store. */
void battleActorAttachActionPayload(BattleActor *actor, s32 actionNumber) {
    CombatCommand *actionEntry;
    EquipRecord *weapon;
    s32 templateNo;
    XcPayloadLinks *payloadLinks;
    u8 *extSound;

    actionEntry = battleSpecialEntryGet(actionNumber);
    templateNo = actionEntry->templateId;
    if (templateNo != 0) {
        ROBO_ACTOR_STATS(actor)->weapons[3] = templateNo;
        weapon = battleWeaponEntryGet(templateNo);
        ROBO_ACTOR_STATS(actor)->joints[3] = weapon->joint;
    }
    if (xcLocatePayload(&payloadLinks, (u8 *) BATTLE_PAYLOAD_ADDRESS) == 0) {
        assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x4B6);
    }
    actor->extEffect = payloadLinks->secondPresent != 0 ? (u8 *) payloadLinks + payloadLinks->secondOffset : 0;
    actor->extMotion = payloadLinks->firstPresent != 0 ? (u8 *) payloadLinks + payloadLinks->firstOffset : 0;
    extSound = payloadLinks->thirdPresent != 0 ? (u8 *) payloadLinks + payloadLinks->thirdOffset : 0;
    if (actor->battleUnit == 0 || actor->battleUnit->motionActor == 0) {
        assertFailed("RACTOR(pRobo)", gBattleSourceFile, 0x4BC);
    }
    if (battleActorMotionActor(actor)->rsrc[XAct_Rsrc_XHR] == 0) {
        /* JP: XHRが無い bic:%d name:%s
         * EN: XHR missing bic:%d name:%s */
        assertFailedWithFormat("RACTOR(pRobo)->rsrc[XAct_Rsrc_XHR]", gBattleSourceFile, 0x4BD, "XHR\244\254\314\265\244\244 bic:%d name:%s",
                      actor->battleKey, actor->name);
    }
    if (actor->extMotion == 0) {
        /* JP: 拡張モーションが無い bic:%d name:%s
         * EN: Extended motion missing bic:%d name:%s */
        assertFailedWithFormat("pRobo->pExtMotion", gBattleSourceFile, 0x4BE, "\263\310\304\245\245\342\241\274\245\267\245\347\245\363\244\254\314\265\244\244 bic:%d name:%s",
                      actor->battleKey, actor->name);
    }
    if (extSound == 0) {
        /* JP: サウンドが見つかりません
         * EN: Sound not found */
        assertWarnFormatted("pExtSound", gBattleSourceFile, 0x4C1, "\245\265\245\246\245\363\245\311\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363");
    } else {
        seCurrentBankSet(extSound);
    }
}

extern const char gRoboExtEffectNotFoundFormat[];

/* Hides the member actors 0 and 1, stores the extended motion in the motion actor's rsrc[5] and loads the extended
 * effect (resultData). */
void battleActorFinishEntry(BattleActor *actor) {
    BattleUnitSide *unitSide;
    struct XenoActor *childActorA;
    struct XenoActor *childActorB;
    struct XenoActor *unitActor;

    unitSide = actor->battleUnit;
    unitActor = 0;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
    }
    childActorA = actor->members[0];
    unitActor->rsrc[5] = actor->extMotion;
    if (childActorA != 0) {
        childActorA->drawFlags |= ACTOR_STATE_HIDDEN;
    }
    childActorB = actor->members[1];
    if (childActorB != 0) {
        childActorB->drawFlags |= ACTOR_STATE_HIDDEN;
    }
    if (actor->extEffect == 0) {
        assertWarnFormatted("pRobo->pExtEffect", gBattleSourceFile, 0x4DB, gRoboExtEffectNotFoundFormat, actor->name);
    }
    roboExtEffectLoad(actor->extEffect);
}

/* Loads the second section of the fixed payload as the extended (special-move) effect and hands the third to the sound
 * state. */
/* Format text, then four words (0, 1, 2, 3) that no code reads. */
/* JP: %s 必殺技エフェクトが見つかりません
 * EN: %s special-move effect not found */
const char gRoboExtEffectNotFoundFormat[64] = "%s \311\254\273\246\265\273\245\250\245\325\245\247\245\257\245\310\244\254\270\253\244\304\244\253\244\352\244\336\244\273\244\363\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\001\000\000\000\002\000\000\000\003";

void roboExtEffectPayloadLoad(void) {
    XcPayloadLinks *payloadLinks;
    u8 *resultSection;
    u8 *soundSection;

    if (xcLocatePayload(&payloadLinks, (u8 *) BATTLE_PAYLOAD_ADDRESS) == 0) {
        assertFailed(gBattlePayloadAssert, gBattleSourceFile, 0x4E9);
    }
    resultSection = payloadLinks->secondPresent != 0 ? (u8 *) payloadLinks + payloadLinks->secondOffset : 0;
    soundSection = payloadLinks->thirdPresent != 0 ? (u8 *) payloadLinks + payloadLinks->thirdOffset : 0;
    roboExtEffectLoad(resultSection);
    if (soundSection != 0) {
        seCurrentBankSet(soundSection);
    }
}

void sefRequestInitAttached(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);

/* Spawns effect event of category on the actor's motion actor; the children are its members 0, 1 and 3, and the target
 * is the target actor's motion actor (or none). Returns the handle. */
s32 battleActorSpawnEvent(BattleActor *actor, BattleActor *targetActor, s32 category, s32 event) {
    SefSpawnRequest spawnRequest;
    struct XenoActor *motionActor;

    sefRequestInitAttached(&spawnRequest);
    /* The motion actor is read into a local before groupId is stored: calling the accessor in the actor store
     * differs by 2 words, and by 13 with groupId stored first. */
    motionActor = battleActorMotionActor(actor);
    spawnRequest.effectKey = (category << SEF_GROUP_ID_CATEGORY_SHIFT) | event;
    spawnRequest.sourceActor = (s32) motionActor;
    spawnRequest.children[0] = (s32) actor->members[0];
    spawnRequest.children[1] = (s32) actor->members[1];
    spawnRequest.children[2] = (s32) actor->members[3];
    if (targetActor != 0) {
        spawnRequest.target = (s32) battleActorMotionActor(targetActor);
        spawnRequest.spawnCounter = ROBO_ACTOR_STATS(targetActor)->percent / 2;
    } else {
        spawnRequest.target = 0;
        spawnRequest.spawnCounter = 0;
    }
    return sefSpawnEffectFromRequest(&spawnRequest);
}

s32 sefReleaseGroupMatches(struct XenoActor *, s32);

/* Releases the effect group of category and event on the unit's motion actor. */
void battleActorPostEvent(BattleActor *actor, s32 category, s32 event) {
    struct XenoActor *unitActor;
    BattleUnitSide *unitSide;

    unitSide = actor->battleUnit;
    unitActor = 0;
    if (unitSide != 0) {
        unitActor = unitSide->motionActor;
    }
    sefReleaseGroupMatches(unitActor, (category << SEF_GROUP_ID_CATEGORY_SHIFT) | event);
}

#define STATUS_EFFECT_BITS0_COUNT 6
#define STATUS_EFFECT_BITS1_COUNT 5

/* Starts the status effects of the unit: one for the first set bit of each table, and one for bit 0x4000. */
void battleActorSpawnStatusEffects(BattleActor *actor) {
    s32 i;

    for (i = 0; i < STATUS_EFFECT_BITS0_COUNT; i++) {
        if (calcStatGet(actor->battleUnit, 0, gStatusEffectBits0[i]) != 0) {
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_GROUP0);
            break;
        }
    }
    if (calcStatGet(actor->battleUnit, 0, 0x4000) != 0) {
        battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_BIT_4000);
    }
    for (i = 0; i < STATUS_EFFECT_BITS1_COUNT; i++) {
        if (calcStatGet(actor->battleUnit, 1, gStatusEffectBits1[i]) != 0) {
            battleActorSpawnEvent(actor, actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_GROUP1);
            break;
        }
    }
}

void battleActorPostEvent(BattleActor *actor, s32 category, s32 event);

/* Posts the status events 0x1C, 0x1D and 0x1A. */
void battleActorPostResetEvents(BattleActor *actor) {
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_GROUP0);
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_GROUP1);
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_BIT_4000);
}

/* Posts the start event (0x1A). */
void battleActorPostStartEvent(BattleActor *actor) {
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_BIT_4000);
}

/* Posts the end event (0x1C). */
void battleActorPostEndEvent(BattleActor *actor) {
    battleActorPostEvent(actor, ROBO_EFFECT_CATEGORY, ROBO_EFFECT_STATUS_GROUP0);
}

/* Starts sound soundNumber of the actor's unit. */
void battleActorSoundStart(BattleActor *actor, s32 soundNumber) {
    unitSoundSlotStart(actor->battleUnit, soundNumber);
}

/* Plays voice 0x25 for command sound code 0x62; any other command records its sound. */
void battleActorHandleCommand(BattleActor *actor, CombatCommand *command) {
    if (command->soundCode == 0x62) {
        seStartDefaultVoice(0x25);
        return;
    }
    unitSoundStartRecord(actor->battleUnit, command);
}
