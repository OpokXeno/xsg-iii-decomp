/*
 * Battle formation records: the party and enemy formation tables, the pick of the next enemy entry and the placement of both
 * sides. The file also holds the native method table of the battle scripts (the "bat" module).
 */
#include "common.h"
#include "main/gameLoop.h"
#include "ov02/formation_records.h"
#include "ov02/battle_turn_order.h"
#include "ov02/battleMapRecord.h"
#include "ov02/battle_advance.h"
#include "shared.h"
#include "main/partyRoster.h"
#include "main/battle_shared.h"
#include "ov02/battle_data_records.h"
#include "main/find_native_method.h"

extern SbNativeMethod gBatNativeTable[];
extern const char gBatModuleName[8];
s32 sbNativeOwnerAdd(const char *, SbNativeMethod *);

/* Registers the "bat" native module of the battle scripts (name and native table) with sbNativeOwnerAdd, then resets the
 * background music state. */
void batNativesInit(void) {
    sbNativeOwnerAdd(gBatModuleName, gBatNativeTable);
    battleMapStateReset();
}

/* Entry of the battle script natives set-up (see batNativesInit). */
void batNativesRegister(void) {
    batNativesInit();
}

extern f32 gBattleMapAngle;
extern s32 gMapFieldType;

/* Zeroes the battle map angle and the map field type. */
void battleMapStateReset(void) {
    gBattleMapAngle = 0.0f;
    gMapFieldType = 0;
}

/* Returns the party formation record table. */
FormationRecord *partyRecordTableGet(void) {
    return (FormationRecord *) partyRecordTable;
}

/* Returns the enemy formation record table. */
FormationRecord *enemyRecordTableGet(void) {
    return (FormationRecord *) enemyRecordTable;
}

/* The whole tables, copied from their defaults. The enemy copy is large enough that GCC emits a loop with an alignment test
 * (ld/sd fast path, ldl/ldr fallback). */
typedef struct PartyRecordTable {
    FormationRecord partyRecords[PARTY_RECORD_COUNT];
} PartyRecordTable;

typedef struct EnemyRecordTable {
    FormationRecord enemyRecords[ENEMY_RECORD_COUNT];
} EnemyRecordTable;

extern PartyRecordTable gPartyRecordDefaults;

extern EnemyRecordTable gEnemyRecordDefaults;

/* Copies the default party and enemy records into the two formation tables. */
void formationTablesInit(void) {
    *(PartyRecordTable *)partyRecordTableGet() = gPartyRecordDefaults;
    *(EnemyRecordTable *)enemyRecordTableGet() = gEnemyRecordDefaults;
}

/* Scan and candidate limits of formationPickEntry. */
#define BLOCK_ENTRY_ID_COUNT 5
#define BLOCK_ENTRY_SCAN_END 0x191
#define FORMATION_CANDIDATE_MAX 0x40
#define FORMATION_CANDIDATE_BYTES 0x100
/* Party slots placed by formationBuild, and the party size from which only FORMATION_PARTY_SLOTS are kept. */
#define FORMATION_PARTY_SLOTS 3

static s32 gFormationCandidates[64];

void *memset(void *destination, int value, unsigned int count);

/* Picks the formation entry of the next enemy: a block whose lead key matches gBattleRequest and whose unit keys are all
 * listed in gBattleRequest, chosen at random from the candidates. Returns the entry's unk_05, or 0 without a candidate. */
s32 formationPickEntry(void)
{
    FormationRecord *enemyRecords;
    BlockEntry *candidateBlock;
    s32 candidateCount;
    s32 rank;
    s32 i;
    s32 j;
    s32 k;
    s32 allIdsListed;
    s32 entryNumber;

    candidateCount = 0;
    enemyRecords = enemyRecordTableGet();
    memset(gFormationCandidates, 0, FORMATION_CANDIDATE_BYTES);
    for (i = 0; i < 5; i++) {
        enemyRecords[i].entryId = 0;
    }
    rank = 0;
    if ((u32) GAME_LOOP_BLOCK->activeHandle > 0x1010000) {
        rank = GAME_LOOP_BLOCK->activeHandle - 0x1010000;
    }
    for (i = 1; i < BLOCK_ENTRY_SCAN_END; i++) {
        candidateBlock = battleFormationEntryGet(i);
        allIdsListed = 1;
        if (candidateBlock->ids[0] == gBattleRequest.unk_00 && (candidateBlock->unk_06 == 0 || candidateBlock->unk_06 == rank)) {
            for (j = 0; j < BLOCK_ENTRY_ID_COUNT && allIdsListed; j++) {
                if (candidateBlock->ids[j] != 0) {
                    for (k = 0; k < gBattleRequest.unk_04; k++) {
                        if (candidateBlock->ids[j] == gBattleRequest.unk_08[k]) {
                            break;
                        }
                    }
                    if (k >= gBattleRequest.unk_04) {
                        allIdsListed = 0;
                    }
                }
            }
            if (allIdsListed && candidateCount < FORMATION_CANDIDATE_MAX) {
                gFormationCandidates[candidateCount++] = i;
            }
        }
    }
    if (candidateCount <= 0) {
        /* An empty loop, as in the original. */
        for (i = 0; i < gBattleRequest.unk_04; i++) {
        }
        enemyRecords[0].entryId = gBattleRequest.unk_00;
        return 0;
    }
    entryNumber = gFormationCandidates[rnd(candidateCount - 1)];
    candidateBlock = battleFormationEntryGet(entryNumber);
    for (i = 0; i < BLOCK_ENTRY_ID_COUNT; i++) {
        enemyRecords[i].entryId = candidateBlock->ids[i];
    }
    advanceBlockGet()->blockEntryNumber = entryNumber;
    return candidateBlock->unk_05;
}

void formationPlaceRecords(FormationRecord *sideRecords, s32 side, s32 sideCount);

/* Fills the party and enemy records from the roster, then places both sides. */
void formationBuild(void)
{
    FormationRecord *partyRecords;
    s32 rosterCount;
    s32 i;

    partyRecords = partyRecordTableGet();
    rosterCount = battleRosterEntryIdCountGet(0);
    if (rosterCount < 0) {
        rosterCount = 0;
    } else {
        rosterCount = (rosterCount >= PARTY_RECORD_COUNT) ? FORMATION_PARTY_SLOTS : rosterCount;
    }
    for (i = 0; i < rosterCount; i++) {
        partyRecords[i].entryId = battleRosterEntryIdGet(i, 0);
    }
    formationPlaceRecords(partyRecordTableGet(), 0, FORMATION_PARTY_SLOTS);
    formationPlaceRecords(enemyRecordTableGet(), 1, 5);
}

/* Places the records of one side: x steps out by the previous width and gap, the facing and z follow the side and the
 * battle start mode, and entry 0xAA gets x 0 and z -2000. side 0 is the party, 1 the enemies. */
void formationPlaceRecords(FormationRecord *sideRecords, s32 side, s32 sideCount)
{
    s32 previous;
    s32 widest;
    s32 centerOffset;
    s32 i;
    s32 gap;
    float facing;

    previous = 0;
    widest = 0;
    centerOffset = 0;
    for (i = 0; i < sideCount; i++) {
        if (sideRecords[i].entryId != 0 && sideRecords[i].entryId != 0xAA) {
            s32 width = batUnitRecordGet(sideRecords[i].entryId)->percent;
            if (previous == 0) {
                sideRecords[i].x = 0;
            } else {
                gap = formationEntryGap(sideRecords[i].entryId);
                gap += centerOffset;
                gap += width + previous;
                sideRecords[i].x = gap;
                centerOffset = gap;
            }
            previous = width;
            if (widest < previous) {
                widest = previous;
            }
        }
    }
    if (side == 0) {
        facing = (battleStartModeGet() & 2) ? 0.0f : PI_F;
        widest += 250;
    } else {
        facing = (battleStartModeGet() & 1) ? PI_F : 0.0f;
        widest = -widest - 250;
    }
    centerOffset /= 2;
    for (i = 0; i < sideCount; i++) {
        if (sideRecords[i].entryId != 0) {
            sideRecords[i].facing = facing;
            if (sideRecords[i].entryId != 0xAA) {
                sideRecords[i].z = widest;
                sideRecords[i].x -= centerOffset;
            } else {
                sideRecords[i].x = 0;
                sideRecords[i].z = -2000;
            }
        }
    }
}

/* Returns the gap that formationPlaceRecords adds before an entry, by the size bits (0x300) of its motion flags. */
s32 formationEntryGap(s32 entryId)
{
    s32 gap;

    switch (batUnitRecordGet(entryId)->motionFlags & 0x300) {
    case 0x100:
        gap = 0x15E;
        break;
    case 0x200:
        gap = 0x1C2;
        break;
    case 0x300:
        gap = 0x258;
        break;
    default:
        gap = 0x96;
        break;
    }
    return gap;
}

/* Native method table of the battle scripts (the "bat" module, not music): name, function, argument count; a null name
 * ends it. */
int VPadDisable();
int VPadEnable();
int VPadSet();
int batScale();
int batSetLight();
int batEneSet();
int batMapFieldTypeSet();
int batRainLoadWait();
int batInitLight();
int batRainOff();
int partsHide();
int partsShow();
int batCaption();
int batCaptionWait();
int batSetFog();
int batTecParaGet();
int batPartyParaGet();
int batUnitParaGet();
int batUnitParaSet();
int batPartyParaSet();
int batThinkChk();
int batTgtBicGet();
int batMsgOff();
int batMsgOn();
int batLearnSPSet();
int batTgtGet();
int batRnd();
int batMapAngle();
int batSpAdd();
int batMsgOpen();
int batMsgClose();
int batMapColor();
int batTgtBicOnlyChk();
int batLearnElSet();
int batBgm();
int batAdxPlay();
int batAdxWait();
int batRainLoad();
int batRain();
int batCinemaOn();
int batCinemaOff();
int batThinkSet();
int batBoostAct();
int batLiveGet();
int batThinkG();
int batMotGet();
int batThinkDmgG();
int batMotSet();
int batFaceSet();
int batStatSet();
int batStatBadProtect();
int batStatClr();
int batStatGet();
int batBoost();
int batBoostChk();
int batSndMode();
int batMsgWait();
int batShowCursor();
int batTutorial();
int batHideCursor();

SbNativeMethod gBatNativeTable[61] = {
    { "thinkG", batThinkG, 1 },
    { "thinkDmgG", batThinkDmgG, 1 },
    { "thinkSet", batThinkSet, 4 },
    { "tgtGet", batTgtGet, 2 },
    { "tgtBicGet", batTgtBicGet, 3 },
    { "tgtBicOnlyChk", batTgtBicOnlyChk, 2 },
    { "unitParaGet", batUnitParaGet, 2 },
    { "unitParaSet", batUnitParaSet, 3 },
    { "tecParaGet", batTecParaGet, 2 },
    { "partyParaGet", batPartyParaGet, 2 },
    { "partyParaSet", batPartyParaSet, 3 },
    { "thinkChk", batThinkChk, 3 },
    { "statGet", batStatGet, 2 },
    { "statSet", batStatSet, 3 },
    { "statClr", batStatClr, 3 },
    { "boost", batBoost, 2 },
    { "boostChk", batBoostChk, 2 },
    { "boostAct", batBoostAct, 1 },
    { "statBadProtect", batStatBadProtect, 3 },
    { "spAdd", batSpAdd, 2 },
    { "rnd", batRnd, 1 },
    { "VPadEnable", VPadEnable, 0 },
    { "VPadDisable", VPadDisable, 0 },
    { "VPadSet", VPadSet, 1 },
    { "msgOn", batMsgOn, 1 },
    { "msgOff", batMsgOff, 0 },
    { "msgOpen", batMsgOpen, 3 },
    { "msgWait", batMsgWait, 0 },
    { "msgClose", batMsgClose, 0 },
    { "tutorial", batTutorial, 0 },
    { "showCursor", batShowCursor, 2 },
    { "hideCursor", batHideCursor, 0 },
    { "setFog", batSetFog, 8 },
    { "initLight", batInitLight, 0 },
    { "setLight", batSetLight, 1 },
    { "mapAngle", batMapAngle, 2 },
    { "mapColor", batMapColor, 3 },
    { "learnSPset", batLearnSPSet, 1 },
    { "learnElset", batLearnElSet, 1 },
    { "mapFieldType", batMapFieldTypeSet, 1 },
    { "sndMode", batSndMode, 1 },
    { "bgm", batBgm, 1 },
    { "adxPlay", batAdxPlay, 1 },
    { "adxWait", batAdxWait, 0 },
    { "caption", batCaption, 1 },
    { "captionWait", batCaptionWait, 0 },
    { "scale", batScale, 2 },
    { "rainLoad", batRainLoad, 0 },
    { "rainLoadWait", batRainLoadWait, 0 },
    { "rain", batRain, 0 },
    { "rainOff", batRainOff, 0 },
    { "faceSet", batFaceSet, 2 },
    { "eneSet", batEneSet, 0 },
    { "partsHide", partsHide, 2 },
    { "partsShow", partsShow, 2 },
    { "cinemaOn", batCinemaOn, 0 },
    { "cinemaOff", batCinemaOff, 0 },
    { "motSet", batMotSet, 2 },
    { "motGet", batMotGet, 1 },
    { "liveGet", batLiveGet, 1 },
    { 0, 0, 0 },
};

/* Name of the battle script native module. */
const char gBatModuleName[8] = "bat";

/* Default party formation records, copied by formationTablesInit. */
PartyRecordTable gPartyRecordDefaults = {
    {
        { 5, 0, 0, 0.0f },
        { 7, 0, 0, 0.0f },
        { 4, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
    }
};

/* Default enemy formation records, copied by formationTablesInit. */
EnemyRecordTable gEnemyRecordDefaults = {
    {
        { 20, 0, 0, 0.0f },
        { 21, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
        { 0, 0, 0, 0.0f },
    }
};

/* .bss: the uninitialized data of this file, in address order. */
static s32 gFormationCandidates[64];
