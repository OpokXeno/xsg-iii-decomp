#include "common.h"
#include "shared.h"
#include "main/sb_vm.h"

typedef unsigned char u8;

typedef int s32;

typedef unsigned int u32;

typedef float f32;

/* JP: スクリCam
 * EN: most likely "script camera" (スクリプト): the name of the script shot buffer. */
const char gScriptCamNameText[16] = "\xa5" "\xb9" "\xa5" "\xaf" "\xa5" "\xea" "Cam";

extern unsigned char gBattleRecordBuffer[];
extern void *gBattleRecordBufferBaseStorage[];

/* The word at gBattleRecordBufferBaseStorage: the record base address. */
#define gBattleRecordBufferBase (*(f32 **) gBattleRecordBufferBaseStorage)

static f32 *gBattleRecordCursor;
void *memset(void *s, s32 c, u32 n);

/* Clears the 0x180-byte battle record buffer and points the record cursor at its base. */
void battleRecordReset(void) {
    memset(gBattleRecordBuffer, 0, 0x180);
    gBattleRecordCursor = gBattleRecordBufferBase;
}

/* Returns 1 once the record cursor has reached byte offset 0x16C of the buffer, else 0. */
s32 battleRecordIsFull(void)
{
  f32 *cursor;
  f32 *threshold;
  cursor = gBattleRecordCursor;
  threshold = gBattleRecordBufferBase + 0x16C / sizeof(f32);
  if (cursor < threshold)
  {
    return 0;
  }
  return 1;
}

s32 battleSetActorSlots(s32 first, s32 second);
s32 vmArgGet(s32 vm, s32 index);

/* VM native "AB" of the bcam table: sets the two actor slots of the shot (slot A, slot B) with battleSetActorSlots. */
s32 bcamSetActorSlots(s32 vm) {
    s32 actorSlotA;
    s32 actorSlotB;

    actorSlotA = vmArgGet(vm, 1);
    actorSlotB = vmArgGet(vm, 2);
    battleSetActorSlots(actorSlotA, actorSlotB);
    return 1;
}

void camShotReset(void);
void camShotSuspend(void);
void camShotSubmitRandom(s32 *candidateIds, s32 actorSlotA, s32 actorSlotB);

typedef struct BattleModeState {
    u8 battleMode;
    u8 firstActorSlot;
    u8 secondActorSlot;
    u8 unk_03[3];
} BattleModeState;

extern BattleModeState gBattleModeActors;
extern void *gBattleTextCandidateIds[];
s32 battleRecordIsFull();
f32 *battleRecordAdvance(f32 *recordCursor);

/* "Start" native of the bcam table: submits the script shot for the two actor slots, clears the record buffer, suspends other shot requests, then appends a type 2 record with the shot flags. */
s32 bcamStart(s32 vm) {
    f32 cameraArg;
    f32 *recordCursor;

    if (battleRecordIsFull() != 0) {
        return 1;
    }
    camShotReset();
    camShotSubmitRandom(gBattleTextCandidateIds, gBattleModeActors.firstActorSlot, gBattleModeActors.secondActorSlot);
    battleRecordReset();
    camShotSuspend();
    *gBattleRecordCursor = 2.0f;
    cameraArg = vmArgGet(vm, 1);
    recordCursor = gBattleRecordCursor;
    recordCursor[1] = cameraArg;
    gBattleRecordCursor = battleRecordAdvance(recordCursor);
    return 1;
}

extern s32 gBattleRecordPayloadWords[];

/* Returns the cursor past the record at recordCursor: a type id 1..9 skips the header word and gBattleRecordPayloadWords[id] payload words; other ids return the cursor unchanged. */
f32 *battleRecordAdvance(f32 *recordCursor) {
    f32 recordTypeId;

    recordTypeId = recordCursor[0];
    if (!(!(recordTypeId <= 0.0f) && !(recordTypeId >= 10.0f))) {
        return recordCursor;
    }
    return recordCursor + gBattleRecordPayloadWords[(s32) recordTypeId] + 1;
}

float dptofp(double value);
double dpmul(double lhs, double rhs);

/* "Pos" native of the bcam table: appends a type 4 record, the eye point (blend between actors A and B, x, y, z), each value scaled by 0.01. */
s32 bcamPos(s32 vm) {
    f32 cameraArg;
    f32 *recordCursor;
    f32 *recordHead;
    f32 *fieldCursor;
    double percentScale;

    if (battleRecordIsFull() != 0) {
        return 1;
    }
    recordHead = gBattleRecordCursor;
    *recordHead = 4.0f;
    cameraArg = vmArgGet(vm, 1);
    percentScale = 0.01;
    fieldCursor = gBattleRecordCursor;
    fieldCursor[1] = dptofp(dpmul(cameraArg, percentScale));
    cameraArg = vmArgGet(vm, 2);
    fieldCursor = gBattleRecordCursor;
    fieldCursor[2] = dptofp(dpmul(cameraArg, percentScale));
    cameraArg = vmArgGet(vm, 3);
    fieldCursor = gBattleRecordCursor;
    fieldCursor[3] = dptofp(dpmul(cameraArg, percentScale));
    cameraArg = vmArgGet(vm, 4);
    recordCursor = gBattleRecordCursor;
    recordCursor[4] = dptofp(dpmul(cameraArg, percentScale));
    gBattleRecordCursor = battleRecordAdvance(recordCursor);
    return 1;
}

/* "Look" native of the bcam table: appends a type 3 record, the look-at point (blend, x, y, z), each value scaled by 0.01. */
s32 bcamLook(s32 vm) {
    f32 cameraArg;
    f32 *recordCursor;
    f32 *recordHead;
    f32 *fieldCursor;
    double percentScale;

    if (battleRecordIsFull() != 0) {
        return 1;
    }
    recordHead = gBattleRecordCursor;
    *recordHead = 3.0f;
    cameraArg = vmArgGet(vm, 1);
    percentScale = 0.01;
    fieldCursor = gBattleRecordCursor;
    fieldCursor[1] = dptofp(dpmul(cameraArg, percentScale));
    cameraArg = vmArgGet(vm, 2);
    fieldCursor = gBattleRecordCursor;
    fieldCursor[2] = dptofp(dpmul(cameraArg, percentScale));
    cameraArg = vmArgGet(vm, 3);
    fieldCursor = gBattleRecordCursor;
    fieldCursor[3] = dptofp(dpmul(cameraArg, percentScale));
    cameraArg = vmArgGet(vm, 4);
    recordCursor = gBattleRecordCursor;
    recordCursor[4] = dptofp(dpmul(cameraArg, percentScale));
    gBattleRecordCursor = battleRecordAdvance(recordCursor);
    return 1;
}

/* "Cvr" native of the bcam table: appends a type 5 record, a move (curve, frames), stored as given. */
s32 bcamCvr(s32 vm) {
    f32 *recordCursor;
    f32 cameraArg;

    if (battleRecordIsFull() != 0) {
        return 1;
    }
    *gBattleRecordCursor = 5.0f;
    gBattleRecordCursor[1] = vmArgGet(vm, 1);
    cameraArg = vmArgGet(vm, 2);
    recordCursor = gBattleRecordCursor;
    recordCursor[2] = cameraArg;
    gBattleRecordCursor = battleRecordAdvance(recordCursor);
    return 1;
}

/* "RotZ" native of the bcam table: appends a type 6 record, the roll: hundredths of a degree turned into radians (x 0.01, x pi/180). */
s32 bcamRotZ(s32 vm) {
    f32 cameraArg;
    f32 *recordCursor;
    f32 *recordHead;

    if (battleRecordIsFull() != 0) {
        return 1;
    }
    recordHead = gBattleRecordCursor;
    *recordHead = 6.0f;
    cameraArg = vmArgGet(vm, 1);
    recordCursor = gBattleRecordCursor;
    recordCursor[1] = dptofp(dpmul(dpmul(cameraArg, 0.01), 0.017453279346227646));
    gBattleRecordCursor = battleRecordAdvance(recordCursor);
    return 1;
}

f32 *battleRecordAdvance(f32 *record);

/* "Wait" native of the bcam table: appends a type 1 record, the number of frames to wait, while the buffer has room. */
s32 bcamWait(s32 vm) {
    f32 cameraArg;
    f32 *recordCursor;

    if (battleRecordIsFull() == 0) {
        *gBattleRecordCursor = 1.0f;
        cameraArg = vmArgGet(vm, 1);
        recordCursor = gBattleRecordCursor;
        recordCursor[1] = cameraArg;
        gBattleRecordCursor = battleRecordAdvance(recordCursor);
    }
    /* kept: the do-while(0) decides the order of the saved-register reloads. */
    do { return 1; } while (0);
}

s32 battleCameraRecordSetScale(s32 mode, f32 pitch, f32 yaw, f32 x, f32 y, f32 z);

/* "Over" native of the bcam table: fills the closing view record with battleCameraRecordSetScale: pitch and yaw (hundredths of a degree, to radians), the position x, y, z (/ 100) and the mode from argument 6. */
s32 bcamOver(s32 vm) {
    f32 pitch;
    f32 yaw;
    f32 x;
    f32 y;
    f32 z;

    pitch = dptofp(dpmul(dpmul((f32) vmArgGet(vm, 1), 0.01), 0.017453279346227646));
    yaw = dptofp(dpmul(dpmul((f32) vmArgGet(vm, 2), 0.01), 0.017453279346227646));
    x = dptofp(dpmul((f32) vmArgGet(vm, 3), 0.01));
    y = dptofp(dpmul((f32) vmArgGet(vm, 4), 0.01));
    z = dptofp(dpmul((f32) vmArgGet(vm, 5), 0.01));
    battleCameraRecordSetScale(vmArgGet(vm, 6), pitch, yaw, x, y, z);
    return 1;
}

s32 camShotEnd();

/* "Overcam" native of the bcam table: ends the scene and enters the closing view (camShotEnd). */
s32 bcamOvercam(void) {
    camShotEnd();
    return 1;
}

void actorSlotSetRadius(s32 actorSlot, f32 radius);

/* "Def" native of the bcam table: sets the radius (argument 2, / 100) of actor slot 0..7 through actorSlotSetRadius; another slot returns 0. */
s32 bcamDef(s32 vm) {
    s32 actorSlot;
    f32 radius;

    actorSlot = vmArgGet(vm, 1);
    if (actorSlot < 0) {
        return 0;
    }
    if (actorSlot >= 8) {
        return 0;
    }
    radius = vmArgGet(vm, 2);
    radius = dptofp(dpmul(radius, 0.01));
    actorSlotSetRadius(actorSlot, radius);
    return 1;
}

unsigned char gBattleRecordBuffer[384] = { 0 };

void *gBattleRecordBufferBaseStorage[2] = { gBattleRecordBuffer, (void *) gScriptCamNameText };

void *gBattleTextCandidateIds[2] = { gBattleRecordBufferBaseStorage, 0 };

s32 gBattleRecordPayloadWords[8] = {
    0, 1, 1, 4, 4, 2, 1, 0
};



void camShotIndexEnable(void);

int bcamSetActorSlots();
int bcamStart();
int bcamPos();
int bcamLook();
int bcamCvr();
int bcamRotZ();
int bcamWait();
int bcamOver();
int bcamOvercam();
int bcamDef();

/* "SoroMode" native of the bcam table: lets the index shots play for enemy slots (camShotIndexEnable). */
s32 bcamSoroMode(void) {
    camShotIndexEnable();
    return 1;
}

SbNativeMethod gBcamNativeMethods[12] = {
    { "AB", bcamSetActorSlots, { 2, 0, 0, 0 } },
    { "Start", bcamStart, { 1, 0, 0, 0 } },
    { "Pos", bcamPos, { 4, 0, 0, 0 } },
    { "Look", bcamLook, { 4, 0, 0, 0 } },
    { "Cvr", bcamCvr, { 2, 0, 0, 0 } },
    { "RotZ", bcamRotZ, { 1, 0, 0, 0 } },
    { "Wait", bcamWait, { 1, 0, 0, 0 } },
    { "Over", bcamOver, { 6, 0, 0, 0 } },
    { "Overcam", bcamOvercam, { 0, 0, 0, 0 } },
    { "Def", bcamDef, { 2, 0, 0, 0 } },
    { "SoroMode", bcamSoroMode, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
};

s32 sbNativeOwnerAdd(const char *name, SbNativeMethod *methods);

/* Registers the "bcam" native owner with the gBcamNativeMethods table. */
void cameraRegisterBcamNatives(void) {
    sbNativeOwnerAdd("bcam", gBcamNativeMethods);
}


/* Returns the record base address word at gBattleRecordBufferBaseStorage[0]. */
s32 bcamShotBufferBase(void) {
    return gBattleRecordBufferBaseStorage[0];
}
