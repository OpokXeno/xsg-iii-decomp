#include "common.h"
#include "main/sceneStateLayout.h"

s32 hitReadoutReset();

/* Resets the scene tail state through hitReadoutReset (tu373.c). Called by src/ov02/battle_action_state.c. */
void turnLaneTailReset(void) {
    hitReadoutReset();
}

void damageMarkerARegisterActor(struct XenoActor *actor, s32 channelMask);

/* Registers actor in the damage marker table with channelMask (damageMarkerARegisterActor, tu362.c). Called by src/ov02/battle_scene.c and actionSession.c. */
void damageMarkerAdd(struct XenoActor *actor, s32 channelMask) {
    damageMarkerARegisterActor(actor, channelMask);
}

s32 damageMarkerBRegisterActor();

/* Registers a marker of table B (damageMarkerBRegisterActor, tu362.c); its own arguments pass through unchanged. */
void damageMarkerBAdd(void) {
    damageMarkerBRegisterActor();
}

s32 actionBannerInit();
s32 actionBannerSetText();
s32 actionBannerSetColour(s32);
s32 actionBannerSetIcon(s32);

/* Shows text as the caption line: resets the draw block, sets draw flag A then B, then the layout text. Called by
 * src/ov02/scene_layout_text.c and battle_menu.c. */
void captionShow(char *text, s32 drawFlagB, s32 drawFlagA) {
    actionBannerInit();
    actionBannerSetColour(drawFlagA);
    actionBannerSetIcon(drawFlagB);
    actionBannerSetText(text);
}

/* Hides the caption line: resets the draw block and sets the layout text to none. Called by
 * src/ov02/scene_layout_text.c. */
void captionHide(void) {
    actionBannerInit();
    actionBannerSetText(0);
}

void unitMarkerBind(struct XenoActor *actor);

/* Binds actor to a label slot (unitMarkerBind, tu374.c). Called by src/ov02/actionSession.c. */
void labelSlotBind(struct XenoActor *actor) {
    unitMarkerBind(actor);
}

s32 unitMarkersReset();

/* Resets the label slots (unitMarkersReset, tu374.c). Called by src/ov02/actionSession.c. */
void labelSlotsReset(void) {
    unitMarkersReset();
}

static s32 gCellMarker[65]; /* the cell marker word of gHudSceneStorage (name kept: config symbol) */

/* Stores actor as the first word of gCellMarker, which is the cell marker word at 0xE60 of gHudSceneStorage (cellUpdateEnabled below). Called by src/ov02/battle_advance.c and data_vpad.c. */
void cellMarkerSetActor(s32 actor) {
    gCellMarker[0] = actor;
}

/* The state block at gHudSceneStorage: only the cell marker actor (cellUpdateEnabled) and the cell plane are laid out here.
 * Its size is part of the object: keep it at 0xE80. */
typedef struct BattleSpoils {
    u8 unk_0000[0xE60];
    s32 cellUpdateEnabled;          /* 0xE60 */
    u8 unk_E64[0xC];
    u8 cell[0x10];                  /* 0xE70, only its address is used */
} BattleSpoils;

/* kept apart: the float plane position at 0xF30..0xF44 (not part of BattleSpoils, see above). */
typedef struct ScenePlanePosition {
    u8 unk_0000[0xF30];
    float planeX;                   /* 0xF30 */
    float planeY;                   /* 0xF34 */
    u8 unk_F38[0x8];
    float planeLastX;               /* 0xF40 */
    float planeLastY;               /* 0xF44 */
} ScenePlanePosition;

#define scenePlaneView (*(ScenePlanePosition *) &gHudSceneStorage)

struct Vec2 {
    float x;
    float y;
};

union PlanePos {
    double align;
    struct Vec2 v;
};

struct XenoActor {
    u8 unk_0000[0x20];
    float posX; /* 0x20 */
    u8 unk_24[0x4];
    float posZ; /* 0x28 */
};

/* kept apart: the field types decide the emitted order (an actor pointer and a union plane). */
typedef struct SceneStateActorView {
    u8 unk_0000[0xE60];
    struct XenoActor *cellUpdateEnabled; /* 0xE60 */
    u8 unk_E64[0xC];
    u8 cell[0x10]; /* 0xE70, only its address is used */
    u8 unk_E80[0xB0];
    union PlanePos plane; /* 0xF30 */
    u8 unk_F38[0x8];
    union PlanePos planeLast; /* 0xF40 */
} SceneStateActorView;

#define sceneCellActorView (*(SceneStateActorView *) &gHudSceneStorage)

extern BattleSpoils gHudSceneStorage;
void njPlaneInit(void *plane);
void njPlaneSetMode(void *plane, s32 mode);

/* Clears the cell: the enable flag and the plane position, then re-inits the cell plane in mode 2. */
void sceneCellPlaneReset(void) {
    /* kept: one float zero local, not four literals, keeps a single zero register */
    float zeroPlaneCoord = 0.0f;

    gHudSceneStorage.cellUpdateEnabled = 0;
    scenePlaneView.planeY = zeroPlaneCoord;
    scenePlaneView.planeX = zeroPlaneCoord;
    scenePlaneView.planeLastY = zeroPlaneCoord;
    scenePlaneView.planeLastX = zeroPlaneCoord;
    njPlaneInit(gHudSceneStorage.cell);
    njPlaneSetMode(gHudSceneStorage.cell, 2);
}

s32 XenoActorMulVector(struct XenoActor *actor, s32 kind, float *out, s32 flag);
void *xglStudioSelectGetActiveCamera(s32 index);
void _CurMatrixSet(void *matrix);
void _CurSetViewScaleTrans(void *scale, void *trans);
s32 _CurRotTransPersClipScreen(s32 *screen, float *vec);
void njPlaneSetOffset(void *plane, float x, float y);
s32 sineWaveFastGet(void);
void njPlaneSetLevel(void *plane, float level);

/* Moves the cell plane to follow the enabled actor: projects its position to the screen,
 * snaps a move under 30 units on either axis back to the last position, and sets the level from the wave.
 * With the cell disabled it resets the cell through sceneCellPlaneReset. */
void sceneCellPlaneFollow(void) {
    float worldPos[4];
    s32 screenPos[2];
    u8 *camera;
    float targetX;
    float targetY;
    float delta;
    float planeY;

    if (gHudSceneStorage.cellUpdateEnabled != 0) {
        XenoActorMulVector(gHudSceneStorage.cellUpdateEnabled, 2, worldPos, 1);
        worldPos[0] = sceneCellActorView.cellUpdateEnabled->posX;
        worldPos[2] = sceneCellActorView.cellUpdateEnabled->posZ;
        camera = xglStudioSelectGetActiveCamera(0);
        _CurMatrixSet(camera + 1136);
        _CurSetViewScaleTrans(camera + 128, camera + 112);
        if (_CurRotTransPersClipScreen(screenPos, worldPos) == 0) {
            targetX = (float) (screenPos[0] / 16 - 1792);
            targetY = (float) (screenPos[1] / 16 - 1824);
            delta = targetX - sceneCellActorView.planeLast.v.x;
            sceneCellActorView.plane.v.x = targetX;
            sceneCellActorView.plane.v.y = targetY;
            if (delta < 0.0f) {
                delta = -delta;
            }
            if (delta < 30.0f) {
                sceneCellActorView.plane.v.x = sceneCellActorView.planeLast.v.x;
            }
            delta = sceneCellActorView.plane.v.y - sceneCellActorView.planeLast.v.y;
            if (delta < 0.0f) {
                delta = -delta;
            }
            if (delta < 30.0f) {
                sceneCellActorView.plane.v.y = sceneCellActorView.planeLast.v.y;
            }
            planeY = sceneCellActorView.plane.v.y;
            njPlaneSetOffset(gHudSceneStorage.cell,
                             sceneCellActorView.plane.v.x - 30.0f, planeY - 16.0f);
            njPlaneSetLevel(gHudSceneStorage.cell, (float) (128 - sineWaveFastGet() * 2));
            sceneCellActorView.planeLast = sceneCellActorView.plane;
        }
    } else {
        sceneCellPlaneReset();
    }
}

s32 njPlaneDrawGlyph(void *, s32, s32);

/* Draws the cell glyph 0x2A at the cell plane while gHudSceneStorage.cellUpdateEnabled is set. Called by tu357.c. */
void sceneCellUpdateIfEnabled(void) {
    if (gHudSceneStorage.cellUpdateEnabled != 0) {
        njPlaneDrawGlyph(gHudSceneStorage.cell, 0x2A, 0);
    }
}

s32 gSceneSecondWord[2];
s32 sceneMaskBits[5];

/* .bss, autobss: the uninitialized data of this file, in address order. */