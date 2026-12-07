/*
 * Original TU 96: 0x00ab6298..0x00ab6770 (11 functions)
 */
#include "common.h"

typedef int s32;

typedef struct RoboNameEntry {
    const char *name;
    float value;
} RoboNameEntry;

typedef struct RoboScriptSlot {
    s32 unk00;
    s32 unk04;
    s32 pictureIndex;
    s32 lineIndex;
} RoboScriptSlot;

typedef struct RoboIndexRow {
    s32 battleKey;
    s32 pairIndex;
    s32 pictureIndex;
    s32 lineIndex;
} RoboIndexRow;

/* Literals named by the pointer tables, defined below in address order. */
extern const char gKaoguraNameEve06[];
extern const char gKaoguraNameEve05[];
extern const char gKaoguraNameEve04[];
extern const char gKaoguraNameEve03[];
extern const char gKaoguraNameEve02[];
extern const char gKaoguraNameEve01[];
extern const char gKaoguraNameEve00[];
extern const char gKaoguraNameDinahFDead[];
extern const char gKaoguraNameDinahF[];
extern const char gKaoguraNameDinahBDead[];
extern const char gKaoguraNameDinahB[];
extern const char gKaoguraNameDinahRDead[];
extern const char gKaoguraNameDinahR[];
extern const char gKaoguraNameDinahDead[];
extern const char gKaoguraNameDinah[];
extern const char gKaoguraNameZebulunDead[];
extern const char gKaoguraNameZebulun[];
extern const char gKaoguraNameReubenDead[];
extern const char gKaoguraNameReuben[];
extern const char gKaoguraNameAsherDead[];
extern const char gKaoguraNameAsher[];
extern const char gKaoguraNameDummy[];
extern const char gKaoguraNameOpe2Din2Reu[];
extern const char gKaoguraNameOpe2Din2Zeb[];
extern const char gKaoguraNameOpe2Din2Ash[];
extern const char gKaoguraNameOpe2ReuZeb[];
extern const char gKaoguraNameOpe2ReuDin1[];
extern const char gKaoguraNameOpe2ZebDin1[];
extern const char gKaoguraNameOpe2ReuAsh[];
extern const char gKaoguraNameOpe2ZebAsh[];
extern const char gKaoguraNameOpe2Din1Ash[];
extern const char gKaoguraNameDinah2Ope[];
extern const char gKaoguraNameDinah2Dead2[];
extern const char gKaoguraNameDinah2Dead1[];
extern const char gKaoguraNameDinah2Cmb2[];
extern const char gKaoguraNameDinah2Cmb1[];
extern const char gKaoguraNameDinah1Ope[];
extern const char gKaoguraNameDinah1Dead2[];
extern const char gKaoguraNameDinah1Dead1[];
extern const char gKaoguraNameDinah1Cmb2[];
extern const char gKaoguraNameDinah1Cmb1[];
extern const char gKaoguraNameZebulunOpe[];
extern const char gKaoguraNameZebulunDead2[];
extern const char gKaoguraNameZebulunDead1[];
extern const char gKaoguraNameZebulunCmb2[];
extern const char gKaoguraNameZebulunCmb1[];
extern const char gKaoguraNameReubenOpe[];
extern const char gKaoguraNameReubenDead2[];
extern const char gKaoguraNameReubenDead1[];
extern const char gKaoguraNameReubenCmb2[];
extern const char gKaoguraNameReubenCmb1[];
extern const char gKaoguraNameAsherOpe[];
extern const char gKaoguraNameAsherDead2[];
extern const char gKaoguraNameAsherDead1[];
extern const char gKaoguraNameAsherCmb2[];
extern const char gKaoguraNameAsherCmb1[];

const RoboNameEntry gRoboKaoguraEntryTable[22] = {
    { gKaoguraNameDummy, 84.0f },
    { gKaoguraNameAsher, 80.0f },
    { gKaoguraNameAsherDead, 80.0f },
    { gKaoguraNameReuben, 84.0f },
    { gKaoguraNameReubenDead, 84.0f },
    { gKaoguraNameZebulun, 80.0f },
    { gKaoguraNameZebulunDead, 80.0f },
    { gKaoguraNameDinah, 81.0f },
    { gKaoguraNameDinahDead, 84.0f },
    { gKaoguraNameDinahR, 81.0f },
    { gKaoguraNameDinahRDead, 84.0f },
    { gKaoguraNameDinahB, 81.0f },
    { gKaoguraNameDinahBDead, 84.0f },
    { gKaoguraNameDinahF, 81.0f },
    { gKaoguraNameDinahFDead, 84.0f },
    { gKaoguraNameEve00, 80.0f },
    { gKaoguraNameEve01, 80.0f },
    { gKaoguraNameEve02, 80.0f },
    { gKaoguraNameEve03, 80.0f },
    { gKaoguraNameEve04, 80.0f },
    { gKaoguraNameEve05, 80.0f },
    { gKaoguraNameEve06, 80.0f }
};

const char gKaoguraNameEve06[8] = "eve06";

const char gKaoguraNameEve05[8] = "eve05";

const char gKaoguraNameEve04[8] = "eve04";

const char gKaoguraNameEve03[8] = "eve03";

const char gKaoguraNameEve02[8] = "eve02";

const char gKaoguraNameEve01[8] = "eve01";

const char gKaoguraNameEve00[8] = "eve00";

const char gKaoguraNameDinahFDead[16] = "dinah_f_dead";

const char gKaoguraNameDinahF[8] = "dinah_f";

const char gKaoguraNameDinahBDead[16] = "dinah_b_dead";

const char gKaoguraNameDinahB[8] = "dinah_b";

const char gKaoguraNameDinahRDead[16] = "dinah_r_dead";

const char gKaoguraNameDinahR[8] = "dinah_r";

const char gKaoguraNameDinahDead[16] = "dinah_dead";

const char gKaoguraNameDinah[8] = "dinah";

const char gKaoguraNameZebulunDead[16] = "zebulun_dead";

const char gKaoguraNameZebulun[8] = "zebulun";

const char gKaoguraNameReubenDead[16] = "reuben_dead";

const char gKaoguraNameReuben[8] = "reuben";

const char gKaoguraNameAsherDead[16] = "asher_dead";

const char gKaoguraNameAsher[8] = "asher";

const char gKaoguraNameDummy[8] = "dummy";

const char *const gRoboKaoguraNamePtrTable[36] = {
    gKaoguraNameDummy,
    gKaoguraNameAsherCmb1,
    gKaoguraNameAsherCmb2,
    gKaoguraNameAsherDead1,
    gKaoguraNameAsherDead2,
    gKaoguraNameAsherOpe,
    gKaoguraNameReubenCmb1,
    gKaoguraNameReubenCmb2,
    gKaoguraNameReubenDead1,
    gKaoguraNameReubenDead2,
    gKaoguraNameReubenOpe,
    gKaoguraNameZebulunCmb1,
    gKaoguraNameZebulunCmb2,
    gKaoguraNameZebulunDead1,
    gKaoguraNameZebulunDead2,
    gKaoguraNameZebulunOpe,
    gKaoguraNameDinah1Cmb1,
    gKaoguraNameDinah1Cmb2,
    gKaoguraNameDinah1Dead1,
    gKaoguraNameDinah1Dead2,
    gKaoguraNameDinah1Ope,
    gKaoguraNameDinah2Cmb1,
    gKaoguraNameDinah2Cmb2,
    gKaoguraNameDinah2Dead1,
    gKaoguraNameDinah2Dead2,
    gKaoguraNameDinah2Ope,
    gKaoguraNameOpe2Din1Ash,
    gKaoguraNameOpe2ZebAsh,
    gKaoguraNameOpe2ReuAsh,
    gKaoguraNameOpe2ZebDin1,
    gKaoguraNameOpe2ReuDin1,
    gKaoguraNameOpe2ReuZeb,
    gKaoguraNameOpe2Din2Ash,
    gKaoguraNameOpe2Din2Zeb,
    gKaoguraNameOpe2Din2Reu,
    0
};

const char gKaoguraNameOpe2Din2Reu[16] = "ope2_din2_reu";

const char gKaoguraNameOpe2Din2Zeb[16] = "ope2_din2_zeb";

const char gKaoguraNameOpe2Din2Ash[16] = "ope2_din2_ash";

const char gKaoguraNameOpe2ReuZeb[16] = "ope2_reu_zeb";

const char gKaoguraNameOpe2ReuDin1[16] = "ope2_reu_din1";

const char gKaoguraNameOpe2ZebDin1[16] = "ope2_zeb_din1";

const char gKaoguraNameOpe2ReuAsh[16] = "ope2_reu_ash";

const char gKaoguraNameOpe2ZebAsh[16] = "ope2_zeb_ash";

const char gKaoguraNameOpe2Din1Ash[16] = "ope2_din1_ash";

const char gKaoguraNameDinah2Ope[16] = "dinah2_ope";

const char gKaoguraNameDinah2Dead2[16] = "dinah2_dead2";

const char gKaoguraNameDinah2Dead1[16] = "dinah2_dead1";

const char gKaoguraNameDinah2Cmb2[16] = "dinah2_cmb2";

const char gKaoguraNameDinah2Cmb1[16] = "dinah2_cmb1";

const char gKaoguraNameDinah1Ope[16] = "dinah1_ope";

const char gKaoguraNameDinah1Dead2[16] = "dinah1_dead2";

const char gKaoguraNameDinah1Dead1[16] = "dinah1_dead1";

const char gKaoguraNameDinah1Cmb2[16] = "dinah1_cmb2";

const char gKaoguraNameDinah1Cmb1[16] = "dinah1_cmb1";

const char gKaoguraNameZebulunOpe[16] = "zebulun_ope";

const char gKaoguraNameZebulunDead2[16] = "zebulun_dead2";

const char gKaoguraNameZebulunDead1[16] = "zebulun_dead1";

const char gKaoguraNameZebulunCmb2[16] = "zebulun_cmb2";

const char gKaoguraNameZebulunCmb1[16] = "zebulun_cmb1";

const char gKaoguraNameReubenOpe[16] = "reuben_ope";

const char gKaoguraNameReubenDead2[16] = "reuben_dead2";

const char gKaoguraNameReubenDead1[16] = "reuben_dead1";

const char gKaoguraNameReubenCmb2[16] = "reuben_cmb2";

const char gKaoguraNameReubenCmb1[16] = "reuben_cmb1";

const char gKaoguraNameAsherOpe[16] = "asher_ope";

const char gKaoguraNameAsherDead2[16] = "asher_dead2";

const char gKaoguraNameAsherDead1[16] = "asher_dead1";

const char gKaoguraNameAsherCmb2[16] = "asher_cmb2";

const char gKaoguraNameAsherCmb1[16] = "asher_cmb1";

const RoboScriptSlot gRoboScriptSlotTable[16] = {
    { 0, 0, 1, 1 },
    { 0, 0, 1, 2 },
    { 0, 0, 2, 3 },
    { 0, 0, 2, 4 },
    { 0, 0, 5, 11 },
    { 0, 0, 5, 12 },
    { 0, 0, 6, 13 },
    { 0, 0, 6, 14 },
    { 0, 0, 7, 16 },
    { 0, 0, 7, 17 },
    { 0, 0, 8, 18 },
    { 0, 0, 8, 19 },
    { 0, 0, 3, 6 },
    { 0, 0, 3, 7 },
    { 0, 0, 4, 8 },
    { 0, 0, 4, 9 }
};

const RoboIndexRow gRoboKaoguraIndexMap[4] = {
    { 13, 0, 1, 5 },
    { 15, 1, 7, 20 },
    { 14, 2, 5, 15 },
    { 16, 3, 3, 10 }
};

const s32 gRoboKaoguraPairCodes[4][4] = {
    { 0, 26, 27, 28 },
    { 26, 0, 29, 30 },
    { 27, 29, 0, 31 },
    { 28, 30, 31, 0 }
};

const s32 gRoboKaoguraSecondArgTable[2][4] = {
    { 7, 9, 11, 9 },
    { 8, 10, 12, 10 }
};

const char gRoboKaoguraSecondArgAssertMessage[32] = "(0 <= nMode) && (nMode < 4)";

const char gRoboKaoguraSourceFile[24] = "robo_kaogura.euc.c";

const s32 gRoboKaoguraThirdArgTable[8][2] = {
    { 16, 21 },
    { 17, 22 },
    { 18, 23 },
    { 19, 24 },
    { 20, 25 },
    { 26, 32 },
    { 29, 33 },
    { 30, 34 }
};

const char gRoboKaoguraThirdArgAssertMessage[32] = "(0 <= nMode) && (nMode < 2)";

#include "ov02/robo.h"

/* Returns the index-map row whose battleKey is the actor's, or 0 when the actor is null or no row has that key. */
const RoboIndexRow *roboScriptIndexRowGet(const BattleActor *actor) {
    const RoboIndexRow *row;
    s32 i;

    if (actor != 0) {
        for (i = 0; i < 4; i++) {
            row = &gRoboKaoguraIndexMap[i];
            if (row->battleKey == actor->battleKey) {
                return row;
            }
        }
    }
    return 0;
}

#include "ov02/kaogura.h"
#include "ov02/robo_battle.h"

s32 storyProgressTierGet(void);

/* Resolves the face picture index (the second script argument): the key's row of gRoboKaoguraSecondArgTable gives the value for the save progress
 * tier. A key with no row stays as it is. */
s32 roboFacePictureIndexResolve(s32 scriptArg) {
    s32 progressTier;
    s32 i;

    progressTier = storyProgressTierGet();
    if (!((unsigned int) progressTier < 4)) {
        assertFailed(gRoboKaoguraSecondArgAssertMessage, gRoboKaoguraSourceFile, 164);
    }
    for (i = 0; i < 2; i++) {
        if (gRoboKaoguraSecondArgTable[i][0] == scriptArg) {
            scriptArg = gRoboKaoguraSecondArgTable[i][progressTier];
            break;
        }
    }
    return scriptArg;
}

/* Resolves the voice line index (the third script argument): the key's row of gRoboKaoguraThirdArgTable gives the value for the save progress
 * group (tier / 2). A key with no row stays as it is. */
s32 roboVoiceLineIndexResolve(s32 scriptArg) {
    s32 progressGroup;
    s32 i;

    progressGroup = storyProgressTierGet() / 2;
    if (!((unsigned int) progressGroup < 2)) {
        assertFailed(gRoboKaoguraThirdArgAssertMessage, gRoboKaoguraSourceFile, 195);
    }
    for (i = 0; i < 8; i++) {
        if (gRoboKaoguraThirdArgTable[i][0] == scriptArg) {
            scriptArg = gRoboKaoguraThirdArgTable[i][progressGroup];
            break;
        }
    }
    return scriptArg;
}

const FaceCutInImage *roboFacePictureGet(s32 scriptArg);
const char **roboVoiceLineGet(s32 scriptArg);

/* Plays a face cut-in of the actor: the row is (battleKey - 13) * 4 + slot in gRoboScriptSlotTable (slots 0 and 1 are
 * the combination lines _cmb1 and _cmb2, 2 and 3 the defeat lines _dead1 and _dead2), and its picture and voice line go to faceCutInStart. */
void roboFaceCutInStart(const BattleActor *actor, s32 slot) {
    s32 unitKeyIndex;
    s32 scriptSlotIndex;
    const RoboScriptSlot *scriptSlot;
    const FaceCutInImage *facePicture;
    const char **voiceLine;

    unitKeyIndex = actor->battleKey - 13;
    scriptSlotIndex = unitKeyIndex * 4 + slot;
    if ((unsigned int) scriptSlotIndex < 16) {
        scriptSlot = &gRoboScriptSlotTable[scriptSlotIndex];
        facePicture = roboFacePictureGet(scriptSlot->pictureIndex);
        voiceLine = roboVoiceLineGet(scriptSlot->lineIndex);
        faceCutInStart(0, facePicture, voiceLine, 2);
    }
}

s32 memset();

/* Finds the first two battle units among the four unit slots that have a unit handle and that are not the leader (active flag 0). The
 * outputs get the first and second of them, or 0 when there are fewer. */
void roboBattleFirstTwoFind(BattleActor **first, BattleActor **second) {
    BattleActor *candidates[4];
    BattleActor **nextCandidate;
    BattleActor *unit;
    s32 unitSlot;

    memset(candidates, 0, sizeof(candidates));
    nextCandidate = candidates;
    for (unitSlot = 0; unitSlot < 4; unitSlot++) {
        unit = roboBattleUnitGet(unitSlot, gRoboKaoguraSourceFile, 227);
        if (battleActorHasUnitHandle(unit) && unit->isLeader == 0) {
            *nextCandidate++ = unit;
        }
    }
    *first = candidates[0];
    *second = candidates[1];
}

void faceCutInSetCaptionName(s32 slot, const char **captionName);

/* Plays the strategy change lines of the one or two E.S. that were changed. With one row it plays that picture and
 * its voice line; with two, both pictures play on the two sides and the shared caption comes from the pair code. */
void roboStrategyLinesPlay(const BattleActor *first, const BattleActor *second) {
    const RoboIndexRow *firstRow;
    const RoboIndexRow *secondRow;
    const FaceCutInImage *facePicture;
    const char **voiceLine;

    firstRow = roboScriptIndexRowGet(first);
    secondRow = roboScriptIndexRowGet(second);
    if (firstRow == 0) {
        return;
    }
    if (secondRow == 0) {
        facePicture = roboFacePictureGet(firstRow->pictureIndex);
        voiceLine = roboVoiceLineGet(firstRow->lineIndex);
        faceCutInStart(0, facePicture, voiceLine, 2);
        return;
    }
    facePicture = roboFacePictureGet(firstRow->pictureIndex);
    faceCutInStart(0, facePicture, 0, 2);
    facePicture = roboFacePictureGet(secondRow->pictureIndex);
    faceCutInStart(1, facePicture, 0, 1);
    voiceLine = roboVoiceLineGet(gRoboKaoguraPairCodes[firstRow->pairIndex][secondRow->pairIndex]);
    faceCutInSetCaptionName(0, voiceLine);
}

/* Returns the entry of gRoboKaoguraEntryTable for index 1..21, or 0 when out of range. */
const RoboNameEntry *roboNameEntryGet(s32 entryIndex) {
    if ((unsigned int) (entryIndex - 1) < 21) {
        return &gRoboKaoguraEntryTable[entryIndex];
    }
    return 0;
}

/* Returns the name pointer of gRoboKaoguraNamePtrTable for index 1..34, or 0 when out of range. */
const char *const *roboNameListGet(s32 nameIndex) {
    if ((unsigned int) (nameIndex - 1) < 34) {
        return &gRoboKaoguraNamePtrTable[nameIndex];
    }
    return 0;
}

/* The size of the script buffer that roboScriptBufferClear zeroes. */
#define ROBO_SCRIPT_BUFFER_BYTES 0x44

const RoboNameEntry *roboNameEntryGet(s32 entryIndex);

/* Gets the face picture entry: resolves the index with roboFacePictureIndexResolve (it changes with the story for Dinah)
 * and passes it to roboNameEntryGet. */
const FaceCutInImage *roboFacePictureGet(s32 scriptArg) {
    return (const FaceCutInImage *) roboNameEntryGet(roboFacePictureIndexResolve(scriptArg));
}

const char *const *roboNameListGet(s32 nameIndex);

/* Gets the voice line names: resolves the index with roboVoiceLineIndexResolve (Dinah's line changes with the story)
 * and passes it to roboNameListGet. */
const char **roboVoiceLineGet(s32 scriptArg) {
    return (const char **) roboNameListGet(roboVoiceLineIndexResolve(scriptArg));
}

/* Zeroes the script buffer. */
void roboScriptBufferClear(void *scriptBuffer) {
    memset(scriptBuffer, 0, ROBO_SCRIPT_BUFFER_BYTES);
}
