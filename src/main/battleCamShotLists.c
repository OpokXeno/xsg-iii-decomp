#include "common.h"

typedef unsigned char u8;

typedef int s32;

typedef float f32;

extern u8 gBattleModeActors[];

extern void *gCamShotActorLists[];

/* Battle mode block (gBattleModeActors): bytes 1 and 2 are the two actor slots of the shot (same view as the CamShotActorTable of battleText). */
typedef struct CamShotActorTable {
    u8 unk_00;
    u8 firstActorSlot;
    u8 secondActorSlot;
} CamShotActorTable;

extern u8 gBattleModeActors[];
#define gCamShotActorTable (*(CamShotActorTable *) gBattleModeActors)

extern void *gCamShotActorLists[];

s32 camShotSubmitRandom(void *shotList, s32 actorSlotA, s32 actorSlotB);

/* Submits the shot list gCamShotActorLists for the two actor slots of gBattleModeActors. */
void camShotSubmitSelectedActors(void)
{
    camShotSubmitRandom(gCamShotActorLists, gCamShotActorTable.firstActorSlot, gCamShotActorTable.secondActorSlot);
}

/* Camera shot control block (gBattleCamShotControlStorage): byte 0 is shotFlags. */
typedef struct BattleCamShotControl {
    u8 shotFlags;
} BattleCamShotControl;

extern u8 gBattleCamShotControlStorage[];
#define gBattleCamShotControl (*(BattleCamShotControl *) gBattleCamShotControlStorage)

extern void *gCamShotModeLists[];

/* Submits the shot list gCamShotModeLists for the actor slot (second slot 0 when it is 3 or more, else 3), then sets
 * shotFlags bit 0x1, the bit that the submitters of battleText set and clear. */
void camShotSubmitModeAndMark(s32 actorSlot) {
    camShotSubmitRandom(gCamShotModeLists, actorSlot, (actorSlot >= 3) ? 0 : 3);
    gBattleCamShotControl.shotFlags |= 1;
}

extern void *gCamShotValueLists[];

/* Submits the shot list gCamShotValueLists with the actor slot in both slots. */
void camShotSubmitValueList(s32 actorSlot) {
    camShotSubmitRandom(gCamShotValueLists, actorSlot, actorSlot);
}

extern void *gCamShotDefaultLists[];

/* Submits the shot list gCamShotDefaultLists with actor slots 3 and 3. */
void camShotSubmitDefault(void) {
    camShotSubmitRandom(gCamShotDefaultLists, 3, 3);
}

extern void *gCamShotTableSizeALists[];

/* Submits the shot list gCamShotTableSizeALists with the actor slot in both slots. */
void camShotSubmitListA(s32 actorSlot) {
    camShotSubmitRandom(gCamShotTableSizeALists, actorSlot, actorSlot);
}

extern void *gCamShotTableSizeBLists[];

/* Submits the shot list gCamShotTableSizeBLists with the actor slot in both slots. */
void camShotSubmitListB(s32 actorSlot) {
    camShotSubmitRandom(gCamShotTableSizeBLists, actorSlot, actorSlot);
}

extern void *gCamShotTableSizeCLists[];

/* Submits the shot list gCamShotTableSizeCLists with the actor slot in both slots. */
void camShotSubmitListC(s32 actorSlot) {
    camShotSubmitRandom(gCamShotTableSizeCLists, actorSlot, actorSlot);
}

extern void *gCamShotTableSizeDLists[];

/* Submits the shot list gCamShotTableSizeDLists with the actor slot in both slots. */
void camShotSubmitListD(s32 actorSlot) {
    camShotSubmitRandom(gCamShotTableSizeDLists, actorSlot, actorSlot);
}

extern void *gCamShotTableSizeELists[];

/* Submits the shot list gCamShotTableSizeELists with the actor slot in both slots. */
void camShotSubmitListE(s32 actorSlot) {
    camShotSubmitRandom(gCamShotTableSizeELists, actorSlot, actorSlot);
}

extern void *gCamShotTableSizeFLists[];

/* Submits the shot list gCamShotTableSizeFLists with the actor slot in both slots. */
void camShotSubmitListF(s32 actorSlot) {
    camShotSubmitRandom(gCamShotTableSizeFLists, actorSlot, actorSlot);
}

void battleCameraSetPhase(s32 phase);

/* Sets the camera phase back to 0 (idle). */
void camShotIdle(void) {
    battleCameraSetPhase(0);
}

extern s32 gBattleCamShotSpecialLine[];

/* Shot list of camShotSubmitSelectedActors: the special shot of battleText, then the end marker. */
void *gCamShotActorLists[2] = { gBattleCamShotSpecialLine, 0 };
f32 gCamShotStreamR50[2][13] = {
    { 2.0f, 1536.0f, 3.0f, 0.0f, 0.0f, -2.79999995f, 0.0f, 4.0f, 0.0f, 7.0f, 0.0f, -30.0f, 5.0f },
    { 4.0f, 60.0f, 3.0f, 0.899999976f, 0.0f, -4.0f, 0.0f, 4.0f, 1.0f, 20.0f, 11.0f, -55.0f, 0.0f }
};
void *gCamShotEntryR50[2] = { gCamShotStreamR50, "r50" };
f32 gCamShotStreamR51[2][13] = {
    { 2.0f, 9728.0f, 3.0f, 0.400000006f, 0.0f, -3.0f, 0.0f, 4.0f, 0.349999994f, 30.0f, 7.0f, 70.0f, 5.0f },
    { 1.0f, 90.0f, 3.0f, 0.899999976f, 0.0f, -3.0f, 0.0f, 4.0f, 1.0f, -50.0f, 8.0f, 65.0f, 0.0f }
};
void *gCamShotEntryR51[2] = { gCamShotStreamR51, "r51" };
f32 gCamShotStreamR52[2][15] = {
    { 2.0f, 9728.0f, 3.0f, 1.0f, 0.0f, -2.0f, 0.0f, 4.0f, 1.0f, 30.0f, 2.0f, -30.0f, 6.0f, 0.0f, 5.0f },
    { 4.0f, 60.0f, 3.0f, 1.0f, 0.0f, -1.0f, 0.0f, 4.0f, 1.0f, -15.0f, 1.5f, -57.0f, 6.0f, 0.122172952f, 0.0f }
};
void *gCamShotEntryR52[2] = { gCamShotStreamR52, "r52" };
f32 gCamShotStreamR53[2][13] = {
    { 2.0f, 3584.0f, 3.0f, 1.0f, 0.0f, 1.0f, 0.0f, 4.0f, 0.0f, 8.0f, -4.0f, 25.0f, 5.0f },
    { 1.0f, 80.0f, 3.0f, 1.0f, 0.0f, 1.0f, 0.0f, 4.0f, 0.0f, -9.5f, -4.0f, 25.0f, 0.0f }
};
void *gCamShotEntryR53[2] = { gCamShotStreamR53, "r53" };
void *gCamShotModeLists[6] = { gCamShotEntryR50, gCamShotEntryR51, gCamShotEntryR52, gCamShotEntryR53, 0, 0 };
f32 gCamShotStreamR45[2][7] = {
    { 2.0f, 17408.0f, 3.0f, 0.0f, 0.0f, -4.0f, -5.0f },
    { 4.0f, 0.0f, 20.0f, 0.0f, 30.0f, 0.0f, 0.0f }
};
void *gCamShotEntryR45[2] = { gCamShotStreamR45, "r45" };
void *gCamShotValueLists[2] = { gCamShotEntryR45, 0 };
f32 gCamShotStreamR46[2][7] = {
    { 2.0f, 17408.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 4.0f, 0.0f, 0.0f, 12.0f, -50.0f, 0.0f, 0.0f }
};
void *gCamShotEntryR46[2] = { gCamShotStreamR46, "r46" };
void *gCamShotDefaultLists[2] = { gCamShotEntryR46, 0 };
f32 gCamShotStreamR40[2][13] = {
    { 2.0f, 0.0f, 3.0f, 0.0f, 0.0f, -1.79999995f, 0.0f, 4.0f, 0.0f, 10.0f, -9.0f, -20.0f, 5.0f },
    { 3.0f, 18.0f, 3.0f, 0.0f, 0.0f, -1.0f, 0.0f, 4.0f, 0.0f, 5.0f, -1.79999995f, -10.0f, 0.0f }
};
void *gCamShotEntryR40[2] = { gCamShotStreamR40, "r40" };
void *gCamShotTableSizeALists[2] = { gCamShotEntryR40, 0 };
f32 gCamShotStreamR47[2][13] = {
    { 2.0f, 512.0f, 3.0f, 0.0f, 0.0f, -2.5f, 0.0f, 4.0f, 0.0f, 1.5f, 2.0f, -15.0f, 5.0f },
    { 4.0f, 35.0f, 3.0f, 0.0f, 0.0f, -2.5f, 0.0f, 4.0f, 0.0f, 5.0f, -6.0f, -25.0f, 0.0f }
};
void *gCamShotEntryR47[2] = { gCamShotStreamR47, "r47" };
f32 gCamShotStreamR48[2][13] = {
    { 2.0f, 512.0f, 3.0f, 0.0f, 0.0f, -3.0f, 0.0f, 4.0f, 0.0f, 3.0f, 5.5f, -17.0f, 5.0f },
    { 3.0f, 50.0f, 3.0f, 0.0f, 0.0f, -3.0f, 0.0f, 4.0f, 0.0f, -6.0f, -3.0f, -25.0f, 0.0f }
};
void *gCamShotEntryR48[2] = { gCamShotStreamR48, "r48" };
void *gCamShotTableSizeBLists[4] = { gCamShotEntryR47, gCamShotEntryR48, 0, 0 };
f32 gCamShotStreamR49[2][13] = {
    { 2.0f, 75264.0f, 3.0f, 0.0f, 0.0f, -4.0f, 0.0f, 4.0f, 0.0f, 25.0f, 30.0f, -50.0f, 5.0f },
    { 4.0f, 110.0f, 3.0f, 0.0f, 0.0f, -4.0f, 0.0f, 4.0f, 0.0f, -30.0f, -7.0f, -50.0f, 0.0f }
};
void *gCamShotEntryR49[2] = { gCamShotStreamR49, "r49" };
f32 gCamShotStreamR492[2][13] = {
    { 2.0f, 75264.0f, 3.0f, 1.0f, 0.0f, -3.0f, 0.0f, 4.0f, 1.0f, 50.0f, 15.0f, -40.0f, 5.0f },
    { 4.0f, 100.0f, 3.0f, 1.0f, 0.0f, -3.0f, 0.0f, 4.0f, 1.0f, -50.0f, 15.0f, -40.0f, 0.0f }
};
void *gCamShotEntryR492[2] = { gCamShotStreamR492, "r492" };
f32 gCamShotStreamR493[2][13] = {
    { 2.0f, 75264.0f, 3.0f, 0.0f, 0.0f, -3.0f, 0.0f, 4.0f, 0.0f, 30.0f, -3.0f, -30.0f, 5.0f },
    { 4.0f, 100.0f, 3.0f, 0.0f, 0.0f, -3.0f, 0.0f, 4.0f, 0.0f, -20.0f, 20.0f, -65.0f, 0.0f }
};
void *gCamShotEntryR493[2] = { gCamShotStreamR493, "r493" };
void *gCamShotTableSizeCLists[4] = { gCamShotEntryR49, gCamShotEntryR492, gCamShotEntryR493, 0 };
f32 gCamShotStreamR90[2][13] = {
    { 2.0f, 1536.0f, 3.0f, 1.0f, 0.0f, -2.5f, 0.0f, 4.0f, 1.0f, 40.0f, -6.5f, -24.0f, 5.0f },
    { 4.0f, 120.0f, 3.0f, 1.0f, 0.0f, -2.0f, 0.0f, 4.0f, 1.0f, -25.0f, -9.0f, -40.0f, 0.0f }
};
void *gCamShotEntryR90[2] = { gCamShotStreamR90, "r90" };
f32 gCamShotStreamR91[2][13] = {
    { 2.0f, 1536.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, 37.0f, 6.0f, -33.0f, 5.0f },
    { 4.0f, 180.0f, 3.0f, 0.0f, 0.0f, -3.0f, 0.0f, 4.0f, 0.0f, -35.0f, 45.0f, -70.0f, 0.0f }
};
void *gCamShotEntryR91[2] = { gCamShotStreamR91, "r91" };
f32 gCamShotStreamR92[2][13] = {
    { 2.0f, 512.0f, 3.0f, 0.0f, 0.0f, -5.0f, 0.0f, 4.0f, 0.0f, 6.0f, 2.0f, -40.0f, 5.0f },
    { 4.0f, 50.0f, 3.0f, 0.0f, 0.0f, -2.79999995f, -0.5f, 4.0f, 1.0f, 6.5f, -6.5f, -12.0f, 0.0f }
};
void *gCamShotEntryR92[2] = { gCamShotStreamR92, "r92" };
void *gCamShotTableSizeDLists[4] = { gCamShotEntryR90, gCamShotEntryR91, gCamShotEntryR92, 0 };
f32 gCamShotStreamR95[2][13] = {
    { 2.0f, 9728.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, 30.0f, 30.0f, -30.0f, 5.0f },
    { 4.0f, 255.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, -100.0f, 160.0f, -45.0f, 0.0f }
};
void *gCamShotEntryR95[2] = { gCamShotStreamR95, "r95" };
void *gCamShotTableSizeELists[2] = { gCamShotEntryR95, 0 };
f32 gCamShotStreamR100[2][7] = {
    { 2.0f, 9216.0f, 3.0f, 0.0f, 0.0f, -1.0f, 0.0f },
    { 4.0f, 0.0f, 6.0f, -3.0f, 18.0f, 0.0f, 0.0f }
};
void *gCamShotEntryR100[2] = { gCamShotStreamR100, "r100" };
void *gCamShotTableSizeFLists[2] = { gCamShotEntryR100, 0 };
