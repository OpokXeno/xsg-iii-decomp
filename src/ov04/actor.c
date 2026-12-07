#include "common.h"
#include "shared.h"
#include "ov04/board.h"
#include "ov04/option_state.h"

#include "main/xgl_2.h"
#include "main/cur_matrix_asm.h"
#include "ov04/get.h"
#include "ov04/libc.h"
#include "ov04/actor.h"
#include "ov04/board_play.h"
#include "ov04/transform_pool.h"
#include "ov04/hud.h"
#include "ov04/voice.h"
#include "ov04/lights.h"
#include "ov04/text_util.h"
#include "ov04/minigame_main.h"
#include "ov04/pad.h"
#include "ov04/cd_read.h"
#include "ov04/main_calls.h"


/* The light-blend arrays of MovingActorSlot have three entries; the reset clears four of them, as the original does. */
#define ACTOR_BLEND_RESET_ENTRIES 4
/* gMovingActorSlots holds the four moving actors (their transforms are MOVING_ACTOR_TRANSFORM_FIRST + 0..3). */

/*
 * Puts the four MovingActorSlot entries of gMovingActorSlots in the idle state: identity -1, no model,
 * ACTOR_STATE_IDLE, zero positions and no sound handles.
 */
void actorTableReset(void)
{
    MovingActorSlot *movingActors = gMovingActorSlots.slots;
    MovingActorSlot *actor;
    s16 movingActor;
    s32 arrayEntry;
    s32 noSoundHandle;

    for (movingActor = 0; movingActor < MOVING_ACTOR_COUNT; movingActor++) {
        actor = &movingActors[movingActor];
        actor->position.vector.x = actor->position.vector.y = actor->position.vector.z = 0.0f;
        actor->position.vector.w = 1.0f;
        actor->rotation.vector.x = actor->rotation.vector.y = actor->rotation.vector.z = 0.0f;
        actor->rotation.vector.w = 1.0f;
        actor->scale.vector.x = actor->scale.vector.y = actor->scale.vector.z = 0.0f;
        actor->scale.vector.w = 1.0f;
        actor->eventFlags = 10;
        actor->positionFrom = actor->position;
        actor->rotationFrom = actor->rotation;
        actor->scaleFrom = actor->scale;
        actor->id = -1;
        actor->model = 0;
        actor->positionFrom = actor->positionTo = actor->position;
        actor->rotationFrom = actor->rotationTo = actor->rotation;
        actor->scaleFrom = actor->scaleTo = actor->scale;
        actor->previousPosition.vector.x = actor->previousPosition.vector.y
            = actor->previousPosition.vector.z = 0.0f;
        actor->previousPosition.vector.w = 1.0f;
        actor->fadeAlpha = actor->alphaFrom = actor->alphaTo = 1.0f;
        /* The loops clear four entries of each three-arrayEntry array, as the original does (see MovingActorSlot). */
        for (arrayEntry = 0; arrayEntry < ACTOR_BLEND_RESET_ENTRIES; arrayEntry = (s16) (arrayEntry + 1)) {
            actor->startA[arrayEntry].vector.x = actor->startA[arrayEntry].vector.y
                = actor->startA[arrayEntry].vector.z = actor->startA[arrayEntry].vector.w = 0.0f;
            actor->followA[arrayEntry].vector.x = actor->followA[arrayEntry].vector.y
                = actor->followA[arrayEntry].vector.z = actor->followA[arrayEntry].vector.w = 0.0f;
            actor->startB[arrayEntry].vector.x = actor->startB[arrayEntry].vector.y
                = actor->startB[arrayEntry].vector.z = actor->startB[arrayEntry].vector.w = 0.0f;
            actor->followB[arrayEntry].vector.x = actor->followB[arrayEntry].vector.y
                = actor->followB[arrayEntry].vector.z = actor->followB[arrayEntry].vector.w = 0.0f;
        }
        actor->startC.vector.x = actor->startC.vector.y
            = actor->startC.vector.z = actor->startC.vector.w = 0.0f;
        actor->startD.vector.x = actor->startD.vector.y
            = actor->startD.vector.z = actor->startD.vector.w = 0.0f;
        actor->followC = actor->startC;
        actor->followD = actor->startD;
        actor->blendStart = actor->blendEnd = 0.0f;
        actor->screenPosition.x = actor->screenPosition.y = 0;
        actor->targetPitch = 0.0f;
        actor->targetHeading = 0.0f;
        actor->positionStep = -1;
        actor->positionDuration = 0;
        actor->rotationStep = -1;
        actor->rotationDuration = 0;
        actor->scaleStep = -1;
        actor->scaleDuration = 0;
        actor->alphaStep = -1;
        actor->alphaDuration = 0;
        for (arrayEntry = 0; arrayEntry < ACTOR_BLEND_RESET_ENTRIES; arrayEntry = (s16) (arrayEntry + 1)) {
            actor->cursorA[arrayEntry] = -1;
            actor->countA[arrayEntry] = 0;
            actor->cursorB[arrayEntry] = -1;
            actor->countB[arrayEntry] = 0;
        }
        actor->cursorD = -1;
        actor->countD = 0;
        actor->cursorE = -1;
        actor->totalE = 0;
        actor->cursorC = -1;
        actor->countC = 0;
        actor->stillFrames = 0;
        actor->extent.vector.x = actor->extent.vector.y = actor->extent.vector.z = actor->extent.vector.w = 0.0f;
        actor->lightArea = 0;
        actor->motionState = ACTOR_STATE_IDLE;
        actor->timer = 0;
        actor->walkTarget.vector.x = actor->walkTarget.vector.y = actor->walkTarget.vector.z = 0.0f;
        actor->direction = -1;
        actor->frameCount = 0;
        actor->liftIndex = -1;
        actor->voiceHandle = -1;
        noSoundHandle = -1;
        for (arrayEntry = 1; arrayEntry > -1; arrayEntry--) {
            actor->soundHandles[arrayEntry] = noSoundHandle;
        }
    }
}

/* Data table installed as the face (second channel) table, rsrc[9], of every character model. */
extern unsigned char gCharacterFaceTable[];

/* Removing an actor bursts this many effects from its transform. */
#define ACTOR_BURST_EFFECT_COUNT 3

/* Loads the two files of actor `actorIndex` (fileNumberA into modelBuffers[actorIndex], fileNumberB into
   motionBuffers[actorIndex]), or, when `preloaded` is set, takes them from CD read slots 0 and 1, and records them in
   gActorFiles[actorIndex]. */
void actorFilesLoad(s16 actorIndex, int fileNumberA, int fileNumberB, signed char preloaded)
{
    XcLoadCommand loadCommand;
    void *fileData;
    void *loadedPayload;
    ActorFileHeaderA *fileHeaderA;
    ActorFileHeaderB *fileHeaderB;

    if (!preloaded) {
        loadCommand.channel = 0;
        loadCommand.key = fileNumberA;
        loadCommand.buffer = gScreenModeControlStorage.modelBuffers[actorIndex];
        loadCommand.completionCallback = 0;
        xcLoadFile(&loadCommand);
        fileData = loadCommand.buffer;
        while (xglCdReadQueuedCount(0) != 0) {
            xglSleep();
        }
    } else {
        xglCdReadFileTable[0].state = 0;
        fileData = xglCdReadFileTable[0].result;
        fileNumberA = xglCdReadFileTable[0].load.key;
    }
    xcLocatePayload(&loadedPayload, fileData);
    fileHeaderA = loadedPayload;
    gActorFiles[actorIndex].headerACopy = *fileHeaderA;
    gActorFiles[actorIndex].headerA = fileHeaderA;
    gActorFiles[actorIndex].dataA = fileData;
    if (!preloaded) {
        loadCommand.channel = 0;
        loadCommand.key = fileNumberB;
        loadCommand.buffer = gScreenModeControlStorage.motionBuffers[actorIndex];
        loadCommand.completionCallback = 0;
        xcLoadFile(&loadCommand);
        fileData = loadCommand.buffer;
        while (xglCdReadQueuedCount(0) != 0) {
            xglSleep();
        }
    } else {
        xglCdReadFileTable[1].state = 0;
        fileData = xglCdReadFileTable[1].result;
        fileNumberB = xglCdReadFileTable[1].load.key;
    }
    xcLocatePayload(&loadedPayload, fileData);
    fileHeaderB = loadedPayload;
    gActorFiles[actorIndex].headerBCopy = *fileHeaderB;
    gActorFiles[actorIndex].dataB = fileData;
    gActorFiles[actorIndex].fileNumberB = fileNumberB;
    gActorFiles[actorIndex].fileNumberA = fileNumberA;
    gActorFiles[actorIndex].headerB = fileHeaderB;
}

/* Creates an actor model and initializes its transform, motion and interpolation state. */
void actorTableCreateEntry(s16 actorIndex, s16 character)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    ActorFileSet *fileSet = &gActorFiles[character];
    XenoActor *model = XenoActorAlloc();
    unsigned char *resource;
    int present;

    actor->model = model;
    /* The file offsets are in bytes. */
    resource = fileSet->headerACopy.words[1] ? ((unsigned char *) fileSet->headerA + fileSet->headerACopy.words[0]) : 0;
    present = fileSet->headerACopy.words[3];
    model->rsrc[0] = resource;
    resource = present ? ((unsigned char *) fileSet->headerA + fileSet->headerACopy.words[2]) : 0;
    present = fileSet->headerACopy.words[5];
    model->rsrc[1] = resource;
    resource = present ? ((unsigned char *) fileSet->headerA + fileSet->headerACopy.words[4]) : 0;
    present = fileSet->headerACopy.words[7];
    model->rsrc[2] = resource;
    resource = present ? ((unsigned char *) fileSet->headerA + fileSet->headerACopy.words[6]) : 0;
    present = fileSet->headerBCopy.words[1];
    model->rsrc[11] = resource;
    model->rsrc[4] = present ? ((unsigned char *) fileSet->headerB + fileSet->headerBCopy.words[0]) : 0;
    model->rsrc[9] = gCharacterFaceTable;
    XenoActorRebuildBuffers(model);
    XenoActorSetBlendFrames(model, 0.0f);
    XenoActorSetMode(model, 0);
    XenoActorPushMatrix(model);
    model->drawFlags = (model->drawFlags | 0x80020008) & ~1;
    model->unmodeled_12c = 0.0f;
    model->unmodeled_0a0 = 0.0f;
    model->unmodeled_0f8 = 0;
    model->shadowKind = 0;
    actor->position.vector.w = 1.0f;
    actor->rotation.vector.w = 1.0f;
    actor->scale.vector.x = actor->scale.vector.y = 1.0f;
    actor->position.vector.x = actor->position.vector.y = actor->position.vector.z = 0.0f;
    actor->rotation.vector.x = actor->rotation.vector.y = actor->rotation.vector.z = 0.0f;
    actor->eventFlags = ACTOR_EVENT_SHOWN | 0x400;
    /* kept: the order of these copies decides the emitted load/store order. */
    actor->positionFrom = actor->positionTo = actor->position;
    actor->rotationFrom = actor->rotationTo = actor->rotation;
    actor->id = character;
    actor->scale.vector.z = 1.0f;
    actor->scale.vector.w = 1.0f;
    actor->scaleFrom = actor->scaleTo = actor->scale;
    actor->velocity.w = 1.0f;
    actor->fadeAlpha = 1.0f;
    actor->positionStep = -1;
    actor->rotationStep = -1;
    actor->scaleStep = -1;
    actor->alphaStep = -1;
    actor->extent.vector.x = actor->extent.vector.z = 0.2f;
    actor->extent.vector.y = 1.2f;
    /* kept: liftIndex is reset after the step resets; the store order is part of the match. */
    actor->liftIndex = -1;
    actor->position.vector.y = 10.0f;
    actor->velocity.x = actor->velocity.y = actor->velocity.z = 0.0f;
    actor->targetPitch = 0.0f;
    actor->targetHeading = 0.0f;
    actor->targetRoll = 0.0f;
    actor->motionState = ACTOR_STATE_IDLE;
    actor->timer = 0;
    actor->direction = 0;
    actor->frameCount = 0;
    actorTableStartBodyMotion(actorIndex, 1, 1.0f);
    transformSlotSetup(actorIndex + MOVING_ACTOR_TRANSFORM_FIRST, character + 39, &actor->position.vector, 0.0f);
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->flags |= TRANSFORM_FLAG_SPINNING;
}

/* Removes actor `actorIndex`: three effects burst from its transform (if shown), the transform is hidden and the
   actor's XenoActor released. */
void actorTableRemoveEntry(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    s32 i;

    if (gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST].kind != -1) {
        for (i = 0; i < ACTOR_BURST_EFFECT_COUNT; i++) {
            f32 x = Get_Rnd(-250, 250) / 1000.0f;
            f32 z = Get_Rnd(-250, 250) / 1000.0f;

            transformParticleSpawn(actor->id + 39,
                &gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST].position.vector, x, 0.25f, z, 0.3f);
        }
    }
    gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST].kind = -1;
    XenoActorRelease(actor->model);
    actor->id = -1;
    actor->model = 0;
}

struct XglCamera;

/* Array sizes of the floor and stand tests: the four corners of an actor's footprint and the directions. */
#define FOOTPRINT_CORNER_COUNT 4
#define DIRECTION_COUNT 4
#define VECTOR_COMPONENT_COUNT 4

/* Sound bank of each character, reloaded with the character files. */
#define CHARACTER_SOUND_BANK_0 10
#define CHARACTER_SOUND_BANK_1 11
#define CHARACTER_SOUND_BANK_2 12
#define CHARACTER_SOUND_BANK_3 13

/* Particle model of a character: CHARACTER_PARTICLE_FIRST + character id. */
#define CHARACTER_PARTICLE_FIRST 39

/* Particle bursts: counts and the random spread in thousandths of a unit (Get_Rnd(-250, 250) / 1000.0f). */
#define ACTOR_LAND_PARTICLE_COUNT 3
#define ACTOR_APPEAR_PARTICLE_COUNT 3
#define ACTOR_REMOVE_PARTICLES 6
#define ACTOR_PARTICLE_SPREAD 250
#define ACTOR_APPEAR_PARTICLE_SPREAD 100

/* Moving actor timings in frames (the timer of MovingActorSlot). */
#define ACTOR_SPAWN_FRAMES 240             /* a spawning actor's marker reaches its spawn point after this many frames */
#define ACTOR_SPAWN_RAMP_FRAMES 48         /* the marker grows over this many frames at the start and shrinks at the end */
#define ACTOR_HURRY_TIMER 15               /* a spawning actor this old is hurried to its spawn point */
#define ACTOR_HURRY_APPEAR_FRAMES 10       /* a hurried spawn appears after this many frames */
#define ACTOR_APPEAR_FRAMES 30             /* an appearing actor grows over this many frames */
#define ACTOR_CRUSH_FRAMES 60              /* a crushed actor shrinks for this many frames, then fades */
#define ACTOR_FADE_FRAMES 15               /* a fallen or swapped actor fades out over this many frames */
#define ACTOR_FADE_REMOVE_FRAMES 60        /* a fading-out actor is removed after this many frames */
#define ACTOR_GOAL_FRAMES 60               /* an actor in the goal shrinks for this many frames, then it is removed */
#define ACTOR_LONG_FALL_FRAMES 8           /* a fall of this many frames plays the landing sound and particles */

/* Stage numbers: the edited boards are group 8, and stage 9 of a group ends it (the world clear texts). */
#define STAGE_GROUP_EDITED 8
#define STAGE_LAST_IN_GROUP 9

/* The magnitude of a coordinate change, compared in double precision. */
static inline double actorDeltaMagnitude(f32 coordinate)
{
    double delta = coordinate;
    double doubleZero = 0.0;

    if (delta < doubleZero) {
        delta = doubleZero - delta;
    }
    return delta;
}

#define RADIANS_TO_DEGREES(angle) ((angle) / 3.1415927f * 180.0f)

/* Moves the board camera: the left stick moves the focus, the right stick turns and tilts the camera, and the
   direction buttons snap it to the next view. kept: the do/while (0) blocks decide the emitted branch order. */
void boardCameraUpdate(void)
{
    s32 firstAxis;
    s32 secondAxis;
    f32 magnitude = 0.0f;
    f32 focusStep = 0.0f;
    f32 heading = 0.0f;
    f32 baseHeading = gScreenModeControlStorage.cameraMoveHeading;
    f32 angleStep;
    f32 padX;
    f32 padY;
    f32 pitchStep;
    f32 yawStep;
    Vector4 orbitPoint;

    firstAxis = PadData[0].leftX * 2;
    secondAxis = PadData[0].leftY * 2;
    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_CAMERA_INPUT_OFF)
        && gScreenModeControlStorage.cameraDistanceHome < 0.0f) {
        /* Quantize the stick heading to one of 256 directions. */
        angleStep = 0.024543693f;
        padX = I2F(firstAxis);
        padY = I2F(secondAxis);
        magnitude = __builtin_sqrtf(padX * padX + padY * padY);
        if (magnitude > 256.0f) {
            magnitude = 256.0f;
        }
        heading = Get_Decimal_Surplus_for_Radius(
            floorf((atan2f(padX, padY) + angleStep * 0.5f) / angleStep) * angleStep + baseHeading);
    }
    focusStep = magnitude * 0.001f;
    gScreenModeControlStorage.cameraFocus.vector.x += xglSin(heading) * focusStep;
    gScreenModeControlStorage.cameraFocus.vector.z += xglCos(heading) * focusStep;
    if (gScreenModeControlStorage.screenMode == 13) {
        if (PadData[0].held & PAD_L1) {
            gScreenModeControlStorage.cameraFocus.vector.y += 0.075f;
        }
        if (PadData[0].held & PAD_L2) {
            gScreenModeControlStorage.cameraFocus.vector.y -= 0.075f;
        }
    }
    if (gScreenModeControlStorage.cameraFocus.vector.x < -0.5f) {
        gScreenModeControlStorage.cameraFocus.vector.x = -0.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.x > 19.5f) {
        gScreenModeControlStorage.cameraFocus.vector.x = 19.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.z < -0.5f) {
        gScreenModeControlStorage.cameraFocus.vector.z = -0.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.z > 19.5f) {
        gScreenModeControlStorage.cameraFocus.vector.z = 19.5f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.y < 0.0f) {
        gScreenModeControlStorage.cameraFocus.vector.y = 0.0f;
    }
    if (gScreenModeControlStorage.cameraFocus.vector.y > 16.0f) {
        gScreenModeControlStorage.cameraFocus.vector.y = 16.0f;
    }
    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_CAMERA_INPUT_OFF) && (PadData[0].pressed & PAD_L3)) {
        gScreenModeControlStorage.cameraFocus = gScreenModeControlStorage.cameraFocusTarget;
        gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitchTarget;
        gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYawTarget;
        gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistanceTarget;
    }
    /* The same two variables hold the left stick (x, y) above and the right stick (y, x) from here on. */
    firstAxis = (PadData[0].rightY * 2) * (gOptionWords.reverseCameraY == 1 ? -1.0f : 1.0f);
    secondAxis = (PadData[0].rightX * 2) * (gOptionWords.reverseCameraX == 1 ? -1.0f : 1.0f);
    if (!(gScreenModeControlStorage.cameraDistanceHome >= 0.0f) && (gScreenModeControlStorage.modeBits & 0x40)) {
        secondAxis = 32;
    }
    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_CAMERA_INPUT_OFF)
        && gScreenModeControlStorage.cameraDistanceHome < 0.0f) {
        if (PadData[0].pressed & PAD_R3) {
            messageLogAddEntry(0x1BC);
        }
        if (PadData[0].held & PAD_R3) {
            gScreenModeControlStorage.cameraDistance += I2F(firstAxis) * 0.001f;
            if (gScreenModeControlStorage.cameraDistance < 3.5f) {
                gScreenModeControlStorage.cameraDistance = 3.5f;
            }
            if (gScreenModeControlStorage.cameraDistance > 30.3f) {
                gScreenModeControlStorage.cameraDistance = 30.3f;
            }
        } else {
            pitchStep = I2F(firstAxis) * 0.0001f * (gOptionWords.cameraSpeed + 1.0f);
            yawStep = I2F(secondAxis) * 0.0001f * (gOptionWords.cameraSpeed + 1.0f);
            gScreenModeControlStorage.cameraPitch += pitchStep;
            gScreenModeControlStorage.cameraYaw = angleApproach(gScreenModeControlStorage.cameraYaw,
                gScreenModeControlStorage.cameraYaw + yawStep, 1.0f);
            if (gScreenModeControlStorage.cameraPitch < -1.4137167f) {
                gScreenModeControlStorage.cameraPitch = -1.4137167f;
            }
            if (gScreenModeControlStorage.cameraPitch > 0.09424778f) {
                gScreenModeControlStorage.cameraPitch = 0.09424778f;
            }
        }
    }
    if (gScreenModeControlStorage.screenMode == SCREEN_PLAY && !(gOptionWords.flags & 0x1000)) {
        if (PadData[0].pressed & PAD_RIGHT) {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_CAMERA_SNAPPING;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitch;
            soundPlay(-1, 3, 3);
            do {
                if (60.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 150.0f) {
                    gScreenModeControlStorage.cameraYawHome = 2.7052603f;
                    break;
                }
                if (150.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 240.0f) {
                    gScreenModeControlStorage.cameraYawHome = 4.2760568f;
                    break;
                }
                if (240.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 330.0f) {
                    gScreenModeControlStorage.cameraYawHome = 5.8468533f;
                    break;
                }
                gScreenModeControlStorage.cameraYawHome = 1.134464f;
            } while (0);
        }
        if (PadData[0].pressed & PAD_LEFT) {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_CAMERA_SNAPPING;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitch;
            soundPlay(-1, 3, 3);
            do {
                if (70.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 160.0f) {
                    gScreenModeControlStorage.cameraYawHome = 1.134464f;
                    break;
                }
                if (160.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 250.0f) {
                    gScreenModeControlStorage.cameraYawHome = 2.7052603f;
                    break;
                }
                if (250.0f <= RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome)
                    && RADIANS_TO_DEGREES(gScreenModeControlStorage.cameraYawHome) < 340.0f) {
                    gScreenModeControlStorage.cameraYawHome = 4.2760568f;
                    break;
                }
                gScreenModeControlStorage.cameraYawHome = 5.8468533f;
            } while (0);
        }
        if (PadData[0].pressed & PAD_UP) {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_CAMERA_SNAPPING;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYaw;
            soundPlay(-1, 3, 3);
            do {
                if (gScreenModeControlStorage.cameraPitchHome > -0.28274333f) {
                    gScreenModeControlStorage.cameraPitchHome = -0.6597344f;
                    break;
                }
                gScreenModeControlStorage.cameraPitchHome = -1.4137167f;
            } while (0);
        }
        if (PadData[0].pressed & PAD_DOWN) {
            gScreenModeControlStorage.modeBits |= SCREEN_MODE_CAMERA_SNAPPING;
            gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistance;
            gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYaw;
            soundPlay(-1, 3, 3);
            do {
                if (gScreenModeControlStorage.cameraPitchHome < -1.0367255f) {
                    gScreenModeControlStorage.cameraPitchHome = -0.6597344f;
                    break;
                }
                gScreenModeControlStorage.cameraPitchHome = 0.09424778f;
            } while (0);
        }
    }
    if (gScreenModeControlStorage.cameraDistanceHome >= 0.0f) {
        if (gScreenModeControlStorage.modeBits & SCREEN_MODE_CAMERA_SNAPPING) {
            gScreenModeControlStorage.cameraDistance = floatApproach(gScreenModeControlStorage.cameraDistance,
                gScreenModeControlStorage.cameraDistanceHome, 16.0f / (gOptionWords.cameraSpeed + 1));
            gScreenModeControlStorage.cameraPitch = floatApproach(gScreenModeControlStorage.cameraPitch,
                gScreenModeControlStorage.cameraPitchHome, 16.0f / (gOptionWords.cameraSpeed + 1));
            gScreenModeControlStorage.cameraYaw = angleApproach(gScreenModeControlStorage.cameraYaw,
                gScreenModeControlStorage.cameraYawHome, 16.0f / (gOptionWords.cameraSpeed + 1));
        } else {
            gScreenModeControlStorage.cameraDistance = floatApproach(gScreenModeControlStorage.cameraDistance,
                gScreenModeControlStorage.cameraDistanceHome, 16.0f);
            gScreenModeControlStorage.cameraPitch = floatApproach(gScreenModeControlStorage.cameraPitch,
                gScreenModeControlStorage.cameraPitchHome, 16.0f);
            gScreenModeControlStorage.cameraYaw = angleApproach(gScreenModeControlStorage.cameraYaw,
                gScreenModeControlStorage.cameraYawHome, 16.0f);
        }
        if (actorDeltaMagnitude(gScreenModeControlStorage.cameraDistance
                - gScreenModeControlStorage.cameraDistanceHome) < 0.15f
            && actorDeltaMagnitude(gScreenModeControlStorage.cameraPitch
                - gScreenModeControlStorage.cameraPitchHome) < 0.15f
            && actorDeltaMagnitude(gScreenModeControlStorage.cameraYaw
                - Get_Decimal_Surplus_for_Radius(gScreenModeControlStorage.cameraYawHome)) < 0.15f) {
            gScreenModeControlStorage.cameraDistanceHome = -1.0f;
        }
    }
    Get_Point_By_Rotation(&gScreenModeControlStorage.cameraSmoothedFocus.vector, &orbitPoint,
        gScreenModeControlStorage.cameraPitch, gScreenModeControlStorage.cameraYaw,
        gScreenModeControlStorage.cameraDistance);
    gScreenModeControlStorage.cameraPosition.x = floatApproach(gScreenModeControlStorage.cameraPosition.x,
        orbitPoint.x, 11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraPosition.y = floatApproach(gScreenModeControlStorage.cameraPosition.y,
        orbitPoint.y, 11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraPosition.z = floatApproach(gScreenModeControlStorage.cameraPosition.z,
        orbitPoint.z, 11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraSmoothedFocus.vector.x = floatApproach(
        gScreenModeControlStorage.cameraSmoothedFocus.vector.x, gScreenModeControlStorage.cameraFocus.vector.x,
        11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraSmoothedFocus.vector.y = floatApproach(
        gScreenModeControlStorage.cameraSmoothedFocus.vector.y, gScreenModeControlStorage.cameraFocus.vector.y,
        11.5f / (gOptionWords.cameraSpeed + 1));
    gScreenModeControlStorage.cameraSmoothedFocus.vector.z = floatApproach(
        gScreenModeControlStorage.cameraSmoothedFocus.vector.z, gScreenModeControlStorage.cameraFocus.vector.z,
        11.5f / (gOptionWords.cameraSpeed + 1));
    cameraSetPosition(&gScreenModeControlStorage.cameraPosition);
    cameraComputeAngles(&gScreenModeControlStorage.cameraSmoothedFocus.vector);
    lightSetTargetDirection(0, gScreenModeControlStorage.cameraPosition.x
        - gScreenModeControlStorage.cameraSmoothedFocus.vector.x,
        gScreenModeControlStorage.cameraPosition.y - gScreenModeControlStorage.cameraSmoothedFocus.vector.y,
        -(gScreenModeControlStorage.cameraPosition.z - gScreenModeControlStorage.cameraSmoothedFocus.vector.z));
    gScreenModeControlStorage.cameraMoveHeading = Get_Angle(&gScreenModeControlStorage.cameraPosition,
        &gScreenModeControlStorage.cameraSmoothedFocus.vector) - 3.1415927f;
}

/* A spawning actor: its marker spirals down to the spawn point over 240 frames, then the actor appears. */
s32 actorTableStepSpawn(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    TransformSlot *transform = &gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST];
    f32 radius = (ACTOR_SPAWN_FRAMES - actor->timer) * 1.5f / 240.0f;
    f32 rise = (ACTOR_SPAWN_FRAMES - actor->timer) * 2.3f / 240.0f;
    f32 wave;
    f32 spiralX;

    transform->position = actor->position;
    wave = sinf(actor->timer * 3.1415927f * 20.0f / 240.0f);
    spiralX = transform->position.vector.x + wave * radius;
    transform->position.vector.y += rise + 0.3f;
    transform->position.vector.x = spiralX;
    transform->position.vector.z += cosf(actor->timer * 3.1415927f * 20.0f / 240.0f) * radius;
    if (actor->timer <= ACTOR_SPAWN_RAMP_FRAMES) {
        transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z
            = actor->timer * 0.2f / 48.0f;
    }
    if (actor->timer >= (ACTOR_SPAWN_FRAMES - ACTOR_SPAWN_RAMP_FRAMES)) {
        transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z
            = (ACTOR_SPAWN_FRAMES - actor->timer) * 0.2f / 48.0f;
    }
    if (actor->timer++ >= ACTOR_SPAWN_FRAMES) {
        actorTableStartAppear(actorIndex);
    }
    return 1;
}

/* A hurried spawn: the marker moves straight to the actor's position, then the actor appears after 10 frames. */
s32 actorTableStepSpawnHurried(s16 actorIndex)
{
    TransformSlot *transform;
    MovingActorSlot *actor;

    actor = gMovingActorSlots.slots + actorIndex;
    transform = gTransformPool->slots + actorIndex + MOVING_ACTOR_TRANSFORM_FIRST;
    transform->position.vector.x = floatApproach(transform->position.vector.x, actor->position.vector.x, 4.0f);
    transform->position.vector.y = floatApproach(transform->position.vector.y, actor->position.vector.y - 0.5f, 4.0f);
    transform->position.vector.z = floatApproach(transform->position.vector.z, actor->position.vector.z, 4.0f);
    if (actor->timer++ >= ACTOR_HURRY_APPEAR_FRAMES) {
        actorTableStartAppear(actorIndex);
    }
    return 1;
}

/* The crushed actor shrinks for 60 frames, then fades out. Returns 0 once it starts fading. */
s32 actorTableStepCrushed(s16 actorIndex)
{
    MovingActorSlot *actor = gMovingActorSlots.slots + actorIndex;
    f32 scale = 0.2f - actor->timer * 0.2f / 60.0f;

    /* kept: (&slots[i])-> rather than a local pointer decides the original address arithmetic. */
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.w = 1.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.z = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.y = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.x = scale;
    if (actor->timer++ >= ACTOR_CRUSH_FRAMES) {
        actor->timer = 0;
        actor->motionState = ACTOR_STATE_FADING_OUT;
        return 0;
    }
    return 1;
}

/* A fading-out actor: its alpha falls over 30 frames; after 60 frames its entry is removed. */
s32 actorTableStepFadingOut(s16 actorIndex)
{
    MovingActorSlot *actor;
    f32 elapsedFrames;
    f32 alpha;
    s16 timer;
    s16 actorTableIndex;
    s32 stillFading;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    timer = actor->timer;
    elapsedFrames = timer;
    stillFading = timer < ACTOR_FADE_REMOVE_FRAMES;
    actor->timer = actor->timer + 1;
    alpha = 1.0f - (elapsedFrames / 30.0f);
    actor->fadeAlpha = alpha;
    if (stillFading == 0) {
        actorTableRemoveEntry(actorTableIndex);
        return 0;
    }
    return 1;
}

/* A fallen actor sinks and fades out over 15 frames, then its entry is removed. With the 0x200 mode bit set, a new
   actor is spawned when none is left. */
s32 actorTableStepFellOff(s16 actorIndex)
{
    MovingActorSlot *actor = gMovingActorSlots.slots + actorIndex;

    actor->fadeAlpha = 1.0f - actor->timer / 15.0f;
    if (actor->position.vector.y <= 0.0f) {
        actor->targetPitch = 3.1415927f;
        actor->position.vector.y += actor->velocity.y;
        actor->velocity.y -= 0.02f;
        if (actor->velocity.y < -0.5f) {
            actor->velocity.y = -0.5f;
        }
    }
    if (actor->timer++ >= ACTOR_FADE_FRAMES) {
        actorTableRemoveEntry(actorIndex);
        if (gScreenModeControlStorage.modeBits & SCREEN_MODE_TITLE_DEMO) {
            if (actorTableCountActive() <= 0) {
                actorTableSpawn(-1, 1);
            }
        }
        return 0;
    }
    return 1;
}

/* A swapped actor rises and fades out; once the new files are read it is spawned again with them. */
s32 actorTableStepCharacterSwap(s16 actorIndex)
{
    MovingActorSlot *actor;
    s16 character;
    void *resource;

    actor = &gMovingActorSlots.slots[actorIndex];
    actor->position.vector.y += actor->velocity.y;
    actor->fadeAlpha = 1.0f - actor->timer / 15.0f;
    actor->velocity.y += 0.05f;
    if (actor->timer++ >= ACTOR_FADE_FRAMES) {
        if (xglCdReadFileTable[0].state != CD_READ_STATE_DONE || xglCdReadFileTable[1].state != CD_READ_STATE_DONE ||
            xglCdReadFileTable[2].state != CD_READ_STATE_DONE) {
            actor->timer--;
            return 1;
        }
        character = actor->id;
        actorTableRemoveEntry(actorIndex);
        resource = poolBlockFindByTag(0, 0, gActorFiles[character].fileNumberA, -1);
        if (resource != 0) {
            poolBlockFree(resource);
        }
        resource = poolBlockFindByTag(0, 0, gActorFiles[character].fileNumberB, -1);
        if (resource != 0) {
            poolBlockFree(resource);
        }
        actorFilesLoad(character, -1, -1, 1);
        switch (character) {
        case 0:
            soundBankLoad(CHARACTER_SOUND_BANK_0, -1, 1);
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_APPEAR_VOICE_0;
            break;
        case 1:
            soundBankLoad(CHARACTER_SOUND_BANK_1, -1, 1);
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_APPEAR_VOICE_1;
            break;
        case 2:
            soundBankLoad(CHARACTER_SOUND_BANK_2, -1, 1);
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_APPEAR_VOICE_2;
            break;
        case 3:
            soundBankLoad(CHARACTER_SOUND_BANK_3, -1, 1);
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_APPEAR_VOICE_3;
            break;
        }
        actorTableSpawn(character, 1);
        poolBlockWalkReport();
        return 0;
    }
    return 1;
}

extern f32 gWalkSpeedByLevel[];
extern f32 gWalkChannelByLevel[];
extern f32 gWalkChannelValueByLevel[];
f32 actorTableFloorHeight(s16 actorIndex, EntryCoord *floorCell);
void actorTableMoveEntry(s16 actorIndex, f32 deltaX, f32 deltaY, f32 deltaZ);

/* An actor walking on: settles it on the floor height, picks the next walk target and slope pitch, and moves it. */
void actorTableStepSlope(s16 actorIndex)
{
    EntryCoord cell;
    EntryCoord floorCell;
    MovingActorSlot *actor = gMovingActorSlots.slots + actorIndex;
    f32 floorHeight;
    f32 previousHeight;
    double heightDifference;
    f32 angle;
    f32 velocityX;
    s16 cellValue = -1;

    actorTableQueryPosition(actorIndex, &cell, 0.0f, 0.0f, 0.0f);
    floorHeight = actorTableFloorHeight(actorIndex, &floorCell);
    previousHeight = actor->position.vector.y;
    heightDifference = previousHeight - floorHeight;
    if (heightDifference < 0.0) {
        heightDifference = 0.0 - heightDifference;
    }
    if (heightDifference >= 0.5 ||
        (floorCell.cellGroupIndex == -1 && floorCell.rowIndex == -1)) {
        actor->targetPitch = 0.0f;
        actor->motionState = ACTOR_STATE_WALKING;
        floorHeight = previousHeight;
    } else {
        cellValue = gBoardTable->cells[BOARD_CELL_INDEX(floorCell.cellGroupIndex, floorCell.rowIndex, floorCell.columnIndex)];
        if (cellValue >= CELL_KIND_SLOPE_DIRECTION_0 && cellValue <= CELL_KIND_SLOPE_DIRECTION_3) {
            actor->direction = cellValue - CELL_KIND_SLOPE_DIRECTION_0;
            actor->targetPitch = 0.47123894f;
        } else {
            actor->targetPitch = 0.0f;
            actor->motionState = ACTOR_STATE_WALKING;
        }
    }
    if (floorCell.cellGroupIndex == -1 && floorCell.rowIndex == -1 && floorCell.columnIndex == -1) {
        return;
    }
    if (floorCell.cellGroupIndex != -1 && floorCell.rowIndex != -1) {
        cell = floorCell;
        cell.cellGroupIndex += gDirectionCellStepX[actor->direction];
        cell.columnIndex += gDirectionCellStepZ[actor->direction];
        boardCellCenter(&cell, &actor->walkTarget);
    } else {
        actor->walkTarget = (&gTransformPool->slots[floorCell.columnIndex + LIFT_FIRST_SLOT])->position;
    }
    angle = Get_Angle(&actor->position.vector, &actor->walkTarget.vector);
    velocityX = sinf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel];
    actorTableMoveEntry(actorIndex, velocityX, 0.0f,
                       cosf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel]);
    actor->position.vector.y = floorHeight;
    /* kept: stored through the union view, which orders them against the other memory accesses. */
    ((TransformPosition *) &actor->velocity)->vector.z = 0.0f;
    ((TransformPosition *) &actor->velocity)->vector.y = 0.0f;
    ((TransformPosition *) &actor->velocity)->vector.x = 0.0f;
    actor->targetHeading = angle;
    actorTableStartBodyMotion(actorIndex, gWalkChannelByLevel[gScreenModeControlStorage.speedLevel],
                               gWalkChannelValueByLevel[gScreenModeControlStorage.speedLevel]);
}

/* A spawned actor appearing: it grows from the ground while its marker spirals up and grows, over 30 frames. */
void actorTableStepAppear(s16 actorIndex)
{
    f32 scale;
    MovingActorSlot *actor;
    TransformSlot *xTransform;
    TransformSlot *yzTransform; /* the same slot, addressed again after sinf: kept, the original does the same */

    actor = &gMovingActorSlots.slots[actorIndex];

    actor->scale.vector.y = actor->timer / 30.0f;
    actor->timer++;
    xTransform = transformSlotAt(actorIndex) + MOVING_ACTOR_TRANSFORM_FIRST;
    xTransform->position.vector.x = actor->position.vector.x
        + sinf(actor->timer * 3.1415927f / 30.0f) * ((ACTOR_APPEAR_FRAMES - actor->timer) * 2.0f / 30.0f);
    yzTransform = transformSlotAt(actorIndex) + MOVING_ACTOR_TRANSFORM_FIRST;
    yzTransform->position.vector.y = actor->position.vector.y
        + actor->timer * 1.95f / 30.0f;
    yzTransform->position.vector.z = actor->position.vector.z
        + cosf(actor->timer * 3.1415927f / 30.0f) * ((ACTOR_APPEAR_FRAMES - actor->timer) * 2.0f / 30.0f);
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->position.vector.w = 1.0f;
    scale = actor->timer * 0.2f / 30.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.w = 1.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.z = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.y = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.x = scale;
    if (actor->timer >= ACTOR_APPEAR_FRAMES) {
        actor->motionState = ACTOR_STATE_IDLE;
        actor->timer = -1;
    }
    XenoActorResetSolverBodies(actor->model);
}

/* An actor in the goal: spins and shrinks it for 60 frames, then removes it and, on the last one of a stage,
   shows the clear texts. */
void actorTableStepEnterGoal(s16 actorIndex)
{
    char stageText[17] = "STAGE 0-0 CLEAR!";
    char editStageText[17] = " STAGE 0 CLEAR! ";
    char worldText[17] = "WORLD 0 CLEAR!!!";
    char editWorldText[17] = "EDIT WORLD CLEAR";
    f32 scale;
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];

    actor->rotation.vector.y = actor->targetHeading = actor->targetHeading + actor->timer * 0.03125f;
    actor->fadeAlpha = actor->scale.vector.y = 1.0f - actor->timer / 60.0f;
    actor->position.vector.x = floatApproach(actor->position.vector.x, actor->walkTarget.vector.x, 16.0f);
    actor->position.vector.z = floatApproach(actor->position.vector.z, actor->walkTarget.vector.z, 16.0f);
    actor->timer++;
    scale = 0.2f - actor->timer * 0.2f / 60.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.w = 1.0f;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.z = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.y = scale;
    (&gTransformPool->slots[actorIndex + MOVING_ACTOR_TRANSFORM_FIRST])->scale.vector.x = scale;
    if (actor->timer >= ACTOR_GOAL_FRAMES) {
        hudAddProgress(1);
        actorTableRemoveEntry(actorIndex);
        if (gScreenModeControlStorage.screenMode == SCREEN_PLAY
            && gScreenModeControlStorage.quota <= gScreenModeControlStorage.progressCount) {
            gScreenModeControlStorage.screenMode = SCREEN_STAGE_CLEAR;
            gScreenModeControlStorage.countdownTicks = 0;
            soundPlay(-1, 2, 2);
            placedRecordFadeOutRange(42, 73);
            if (gScreenModeControlStorage.stageNumber / 10 != STAGE_GROUP_EDITED) {
                stageText[6] = '1' + (gScreenModeControlStorage.stageNumber + 1) / 10;
                stageText[8] = '0' + (gScreenModeControlStorage.stageNumber + 1) % 10;
                worldText[6] = '0' + (gScreenModeControlStorage.stageNumber + 1) / 10;
                recordTextShow(gScreenModeControlStorage.stageNumber % 10 == STAGE_LAST_IN_GROUP ? worldText : stageText,
                    42, 31, 320, 30, 1.0f, 0, -1);
            } else {
                editStageText[7] = '0' + (gScreenModeControlStorage.stageNumber + 1) % 10;
                recordTextShow(gScreenModeControlStorage.stageNumber % 10 == STAGE_LAST_IN_GROUP ? editWorldText : editStageText,
                    42, 31, 320, 30, 1.0f, 0, -1);
            }
            placedRecordFadeOutRange(74, 83);
            recordTextShowEntry(905, 58, 408, 378, 16, 0.5f, 0, -1);
            recordTextShowEntry(906, 63, 408, 398, 16, 0.5f, 0, -1);
            recordTextShowEntry(907, 68, 400, 418, 16, 0.5f, 0, -1);
        }
    }
}

f32 actorTableCeilingHeight(s16 actorIndex);
f32 liftTopAtPoint(Vector4 *point, s16 liftIndex);
s32 actorTableCanWalk(s16 actorIndex, s16 direction);

/* One frame of a moving actor: the special states run their own handler; otherwise it falls, lands, slows
   down, picks the next cell in its direction (turning when the cell is closed) and walks there. */
s32 actorTableStepMotion(s16 actorIndex)
{
    EntryCoord cell;
    EntryCoord floorCell;
    EntryCoord standCell;
    EntryCoord destinationCell;
    s32 blocked;
    MovingActorSlot *actor;
    f32 floorHeight;
    f32 ceilingHeight;
    double absVelocityX;
    double absVelocityZ;
    f32 angle;
    s32 grounded;
    s32 moving;
    s32 i;
    s16 cellValue;
    s32 cellIndex;
    s32 floorCellIndex;

    actor = gMovingActorSlots.slots + actorIndex;
    grounded = 0;
    moving = 0;
    blocked = 0;
    cellValue = -1;
    actor->liftIndex = cellValue;
    actor->frameCount++;
    switch (actor->motionState) {
    case ACTOR_STATE_SPAWNING:
        return actorTableStepSpawn(actorIndex);
    case ACTOR_STATE_SPAWN_HURRIED:
        return actorTableStepSpawnHurried(actorIndex);
    }
    actor->rotation.vector.x = floatApproach(actor->rotation.vector.x, actor->targetPitch, 8.0f);
    actor->rotation.vector.y = angleApproach(actor->rotation.vector.y, actor->targetHeading, 3.0f);
    actor->rotation.vector.z = floatApproach(actor->rotation.vector.z, actor->targetRoll, 8.0f);
    (gTransformPool->slots + MOVING_ACTOR_TRANSFORM_FIRST + actorIndex)->position = actor->position;
    (gTransformPool->slots + MOVING_ACTOR_TRANSFORM_FIRST + actorIndex)->position.vector.y += 1.95f;
    switch (actor->motionState) {
    case ACTOR_STATE_CRUSHED:
        return actorTableStepCrushed(actorIndex);
    case ACTOR_STATE_FADING_OUT:
        return actorTableStepFadingOut(actorIndex);
    case ACTOR_STATE_FELL_OFF:
        return actorTableStepFellOff(actorIndex);
    case ACTOR_STATE_SWAPPING:
        return actorTableStepCharacterSwap(actorIndex);
    case ACTOR_STATE_SLOPE:
        actorTableStepSlope(actorIndex);
        return 1;
    case ACTOR_STATE_APPEARING:
        actorTableStepAppear(actorIndex);
        return 1;
    case ACTOR_STATE_ENTERING_GOAL:
        actorTableStepEnterGoal(actorIndex);
        return 1;
    }
    if (actor->position.vector.y <= 1.5f && !(actor->eventFlags & ACTOR_EVENT_BELOW_SURFACE)) {
        actorTableQueryPosition(actorIndex, &cell, 0.0f, 0.0f, 0.0f);
        backgroundNetImpulse(cell.cellGroupIndex + 1, cell.columnIndex + 1, 1.0f);
        soundPlay(actorIndex, 3, 5);
        actor->eventFlags |= ACTOR_EVENT_BELOW_SURFACE;
        actor->targetPitch = 3.1415927f;
    }
    if (actor->position.vector.y <= 0.0f && !(actor->eventFlags & ACTOR_EVENT_LANDING_SOUND)) {
        actorVoicePlay(actorIndex, 7);
        actor->eventFlags |= ACTOR_EVENT_LANDING_SOUND;
    }
    if (actor->position.vector.y <= -5.0f && actor->motionState != ACTOR_STATE_FELL_OFF) {
        actor->motionState = ACTOR_STATE_FELL_OFF;
        actor->timer = 0;
        return 1;
    }
    floorHeight = actorTableFloorHeight(actorIndex, &floorCell);
    ceilingHeight = actorTableCeilingHeight(actorIndex);
    if (floorHeight != -1000.0f && ceilingHeight != -1000.0f && ceilingHeight < floorHeight + actor->extent.vector.y) {
        actor->motionState = ACTOR_STATE_CRUSHED;
        actor->extent.vector.x = 0.0f;
        actor->scale.vector.y = 0.0f;
        actor->timer = 0;
        actor->model->stateSpeed = 0.0f;
        actorVoicePlay(actorIndex, 10);
        return 1;
    }
    if (floorHeight < actor->position.vector.y) {
        actor->velocity.y -= 0.02f;
        if (actor->velocity.y < -0.5f) {
            actor->velocity.y = -0.5f;
        }
        if (actor->velocity.y < 0.0f) {
            actor->fallFrames++;
        }
        if (actor->fallFrames == ACTOR_LONG_FALL_FRAMES) {
            soundPlay(actorIndex, 0, 6);
            actorTableStartFaceEntry(actorIndex, 10);
        }
    } else {
        if (actor->velocity.y < 0.0f) {
            actor->velocity.y = 0.0f;
        }
        actor->position.vector.y = floorHeight;
        grounded = 1;
        actor->fallFrames = 0;
    }
    actor->position.vector.y += actor->velocity.y;
    if (actor->position.vector.y < floorHeight && floorHeight <= actor->position.vector.y - actor->velocity.y) {
        grounded = 1;
        actor->position.vector.y = floorHeight;
        actor->motionState = ACTOR_STATE_IDLE;
        if (actor->fallFrames >= ACTOR_LONG_FALL_FRAMES) {
            soundPlay(-1, 0, 1);
            for (i = 0; i < ACTOR_LAND_PARTICLE_COUNT; i++) {
                transformParticleSpawn(actor->id + CHARACTER_PARTICLE_FIRST, &actor->position.vector, Get_Rnd(-ACTOR_PARTICLE_SPREAD, ACTOR_PARTICLE_SPREAD) / 1000.0f, 0.25f,
                              Get_Rnd(-ACTOR_PARTICLE_SPREAD, ACTOR_PARTICLE_SPREAD) / 1000.0f, 0.3f);
            }
        }
        actorTableStartFaceEntry(actorIndex, 0);
    }
    if (ceilingHeight != -1000.0f && ceilingHeight <= actor->position.vector.y + actor->extent.vector.y) {
        actor->velocity.y = 0.0f;
        actor->position.vector.y = ceilingHeight - actor->extent.vector.y;
    }
    if (!(actor->eventFlags & ACTOR_EVENT_BELOW_SURFACE)) {
        if (actor->velocity.y == 0.0f) {
            actor->targetPitch = 0.0f;
        }
        if (actor->velocity.y < 0.0f) {
            actor->targetPitch = -0.19634955f;
            actorTableStartBodyMotion(actorIndex, 2, 0.25f);
        }
        if (0.0f < actor->velocity.y) {
            actor->targetPitch = -0.3926991f;
            actorTableStartBodyMotion(actorIndex, 2, 0.25f);
        }
    }
    actorTableMoveEntry(actorIndex, actor->velocity.x, 0.0f, actor->velocity.z);
    if (grounded == 1) {
        actor->velocity.x *= 0.75f;
        actor->velocity.z *= 0.75f;
    } else {
        actor->velocity.x *= 0.95f;
        actor->velocity.z *= 0.95f;
    }
    absVelocityX = actor->velocity.x;
    if (absVelocityX < 0.0) {
        absVelocityX = -absVelocityX;
    }
    if (absVelocityX <= 0.01f) {
        actor->velocity.x = 0.0f;
    }
    absVelocityZ = actor->velocity.z;
    if (absVelocityZ < 0.0) {
        absVelocityZ = -absVelocityZ;
    }
    if (absVelocityZ <= 0.01f) {
        actor->velocity.z = 0.0f;
    }
    if (actor->velocity.x != 0.0f || actor->velocity.z != 0.0f) {
        moving = 1;
    }
    if (moving == 1) {
        actor->motionState = ACTOR_STATE_IDLE;
    }
    for (i = 0; i < LIFT_COUNT; i++) {
        if (actor->position.vector.y == liftTopAtPoint(&actor->position.vector, i)) {
            actor->liftIndex = i;
            break;
        }
    }
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_RECORDING) {
        gScreenModeControlStorage.demoButtons = 0;
        if (actor->liftIndex != -1) {
            cellValue = gBoardTable->cells[BOARD_CELL_INDEX(gBoardTable->liftCoords[actor->liftIndex].cellGroupIndex,
                gBoardTable->liftCoords[actor->liftIndex].rowIndex,
                gBoardTable->liftCoords[actor->liftIndex].columnIndex)] - CELL_KIND_GIMMICK_FIRST;
            switch (cellValue) {
            case 0:
                gScreenModeControlStorage.demoButtons = PAD_CIRCLE;
                break;
            case 1:
                gScreenModeControlStorage.demoButtons = PAD_CROSS;
                break;
            case 2:
                gScreenModeControlStorage.demoButtons = PAD_TRIANGLE;
                break;
            case 3:
                gScreenModeControlStorage.demoButtons = PAD_SQUARE;
                break;
            }
        }
    }
    if (grounded == 1) {
        /* Keep the direction while its next cell is open, else turn right, left, then back. */
        for (;;) {
            if (actor->motionState == ACTOR_STATE_IDLE && moving == 0) {
                if (actorTableCanWalk(actorIndex, actor->direction) == 1) {
                    break;
                }
                if (actorTableCanWalk(actorIndex, (actor->direction + 1) % DIRECTION_COUNT) == 1) {
                    actor->direction = (actor->direction + 1) % DIRECTION_COUNT;
                    break;
                }
                if (actorTableCanWalk(actorIndex, (actor->direction + 3) % DIRECTION_COUNT) == 1) {
                    actor->direction = (actor->direction + 3) % DIRECTION_COUNT;
                    break;
                }
                if (actorTableCanWalk(actorIndex, (actor->direction + 2) % DIRECTION_COUNT) == 1) {
                    actor->direction = (actor->direction + 2) % DIRECTION_COUNT;
                    break;
                }
            }
            blocked = 1;
            break;
        }
        if (!blocked) {
            if (actor->direction == -1) {
                actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
                boardCellCenter(&cell, &actor->walkTarget);
            } else {
                actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
                cell.cellGroupIndex += gDirectionCellStepX[actor->direction];
                cell.columnIndex += gDirectionCellStepZ[actor->direction];
                boardCellCenter(&cell, &actor->walkTarget);
            }
            actor->motionState = ACTOR_STATE_WALKING;
        } else if (grounded == 1 && actor->stillFrames > 0) {
            boardCellCenter(&floorCell, &actor->walkTarget);
            actor->motionState = ACTOR_STATE_WALKING;
            actor->stillFrames = 0;
            actor->direction = -1;
        }
        actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
    } else {
        actor->motionState = ACTOR_STATE_IDLE;
    }
    debugDrawLine(&actor->position, &actor->walkTarget, 4);
    if (actor->motionState == ACTOR_STATE_WALKING) {
        angle = Get_Angle(&actor->position.vector, &actor->walkTarget.vector);
        if (grounded == 1) {
            actorTableQueryPosition(actorIndex, &standCell, 0.0f, 0.0f, 0.0f);
            boardCellAtPosition(&actor->walkTarget, &destinationCell);
            if ((standCell.cellGroupIndex != destinationCell.cellGroupIndex
                 || standCell.columnIndex != destinationCell.columnIndex)
                && actor->direction != -1 && actorTableCanWalk(actorIndex, actor->direction) == 0) {
                actor->motionState = ACTOR_STATE_IDLE;
            }
            if (actor->motionState == ACTOR_STATE_WALKING) {
                actorTableMoveEntry(actorIndex, sinf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel], 0.0f,
                                    cosf(angle) * gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel]);
                if (actor->direction != -1) {
                    actor->targetHeading = angle;
                }
                if (Get_Distance(&actor->position.vector, &actor->walkTarget.vector)
                    <= gWalkSpeedByLevel[gScreenModeControlStorage.speedLevel]) {
                    actor->motionState = ACTOR_STATE_IDLE;
                    if (actor->direction == -1) {
                        if (gDirectionFacingYaw[0] - 0.7853982f <= angle && angle <= gDirectionFacingYaw[0] + 0.7853982f) {
                            actor->direction = 0;
                        } else {
                            actor->direction =
                                (gDirectionFacingYaw[1] - 0.7853982f <= angle && angle <= gDirectionFacingYaw[1] + 0.7853982f) ? 1
                                : (gDirectionFacingYaw[3] - 0.7853982f <= angle && angle <= gDirectionFacingYaw[3] + 0.7853982f) ? 3
                                : 2;
                        }
                    }
                }
            }
        }
    }
    if (grounded == 1 && !(gScreenModeControlStorage.modeBits & 0x100)) {
        actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
        if ((u16) cell.cellGroupIndex < BOARD_CELL_GROUPS && (u16) cell.rowIndex < BOARD_ROWS
            && (u16) cell.columnIndex < BOARD_COLUMNS) {
            cellIndex = BOARD_CELL_INDEX(cell.cellGroupIndex, cell.rowIndex, cell.columnIndex);
            cellValue = *entryCellAt(cellIndex);
            if (cellValue == CELL_KIND_GOAL || cellValue == actor->id + CELL_KIND_GOAL_FIRST_CHARACTER) {
                /* kept: the single-iteration loop decides the original branch layout. */
                do {
                    actorTableEnterGoal(actorIndex, &cell);
                    return 1;
                } while (0);
            }
        }
    }
    if (grounded == 1 && floorCell.cellGroupIndex != -1 && floorCell.rowIndex != -1 && floorCell.columnIndex != -1) {
        floorCellIndex = BOARD_CELL_INDEX(floorCell.cellGroupIndex, floorCell.rowIndex, floorCell.columnIndex);
        cellValue = *entryCellAt(floorCellIndex);
        if (cellValue >= CELL_KIND_SLOPE_DIRECTION_0 && cellValue <= CELL_KIND_SLOPE_DIRECTION_3) {
            actor->timer = 0;
            actor->motionState = ACTOR_STATE_SLOPE;
        }
    }
    if (grounded == 1) {
        actorTableStartBodyMotion(actorIndex, gWalkChannelByLevel[gScreenModeControlStorage.speedLevel],
                                    gWalkChannelValueByLevel[gScreenModeControlStorage.speedLevel]);
    }
    return 1;
}

/* Moves an actor one axis at a time; an axis that ends inside a collision is undone and its velocity damped. */
void actorTableMoveEntry(s16 actorIndex, f32 deltaX, f32 deltaY, f32 deltaZ)
{
    MovingActorSlot *actor;
    s16 actorTableIndex;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    actor->position.vector.x += deltaX;
    if (actorTableFindCollision(actorTableIndex) != -1) {
        actor->position.vector.x -= deltaX;
        actor->velocity.x *= 0.75f;
    }
    actor->position.vector.y += deltaY;
    if (actorTableFindCollision(actorTableIndex) != -1) {
        actor->position.vector.y -= deltaY;
        actor->velocity.y *= 0.75f;
    }
    actor->position.vector.z += deltaZ;
    if (actorTableFindCollision(actorTableIndex) != -1) {
        actor->position.vector.z -= deltaZ;
        actor->velocity.z *= 0.75f;
    }
}

/* Starts a character swap: the actor enters SWAPPING and takes the words of its new character. */
void actorTableStartCharacterSwap(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    s16 characterWordOffset;

    /* kept: stored through the union view, as in actorTableStepSlope. */
    ((TransformPosition *) &actor->velocity)->vector.y = 0.0f;
    actor->motionState = ACTOR_STATE_SWAPPING;
    actor->timer = 0;
    /* Stride of two words per character, although the gCharacterFiles records are three words; the copied words are never read afterwards. */
    characterWordOffset = gOptionWords.characterIndex[actor->id] * 2;
    actor->characterWords[0] = gCharacterFiles[characterWordOffset];
    actor->characterWords[1] = gCharacterFiles[characterWordOffset + 1];
    actorTableStartBodyMotion(actorIndex, 2, 2.0f);
    actorTableStartFaceEntry(actorIndex, 8);
}

/* Removes the actors in slots firstIndex..lastIndex (-1 means the first or last slot). Each one that is not spawning
   throws six particles first. */
void actorTableRemoveRange(s16 rangeFirstActor, s16 rangeLastActor)
{
    s32 i;
    s32 j;
    f32 x;
    f32 z;

    if (rangeFirstActor == -1) rangeFirstActor = 0;
    if (rangeLastActor == -1) rangeLastActor = MOVING_ACTOR_SLOT_COUNT - 1;
    for (i = rangeFirstActor; i <= rangeLastActor; i++) {
        if (gMovingActorSlots.slots[i].id != -1) {
            if (gMovingActorSlots.slots[i].motionState != ACTOR_STATE_SPAWNING
                && gMovingActorSlots.slots[i].motionState != ACTOR_STATE_SPAWN_HURRIED) {
                for (j = 0; j < ACTOR_REMOVE_PARTICLES; j++) {
                    x = Get_Rnd(-ACTOR_PARTICLE_SPREAD, ACTOR_PARTICLE_SPREAD) / 1000.0f;
                    z = Get_Rnd(-ACTOR_PARTICLE_SPREAD, ACTOR_PARTICLE_SPREAD) / 1000.0f;
                    transformParticleSpawn(gMovingActorSlots.slots[i].id + CHARACTER_PARTICLE_FIRST, &gMovingActorSlots.slots[i].position.vector,
                                 x, 0.25f, z, 0.3f);
                }
            }
            actorTableRemoveEntry(i);
        }
    }
}

/* Spawns an actor in a free entry at the next spawn point (of character, or any with -1). Returns 0 when none is
   left to spawn. */
int actorTableSpawn(s16 character, signed char playSound)
{
    s32 i;
    s16 spawnCharacter;
    XenoActor *model;
    ScreenModeControl *screenControl;
    EntryCoord *spawnPoint;

    if (gScreenModeControlStorage.characterStock <= 0) {
        return 0;
    }
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++) {
        if (gMovingActorSlots.slots[i].id != -1) {
            continue;
        }
        for (;;) {
            gScreenModeControlStorage.spawnCursor = (gScreenModeControlStorage.spawnCursor + 1) % SPAWN_POINT_COUNT;
            if (gScreenModeControlStorage.spawnPoints[gScreenModeControlStorage.spawnCursor].cellGroupIndex == -1
                || gScreenModeControlStorage.spawnPoints[gScreenModeControlStorage.spawnCursor].rowIndex == -1
                || gScreenModeControlStorage.spawnPoints[gScreenModeControlStorage.spawnCursor].columnIndex == -1) {
                continue;
            }
            if (character != -1
                && gScreenModeControlStorage.spawnCharacters[gScreenModeControlStorage.spawnCursor] != character) {
                continue;
            }
            break;
        }
        spawnCharacter = gScreenModeControlStorage.spawnCharacters[gScreenModeControlStorage.spawnCursor];
        /* A spawn character of 4 picks one of the first four characters at random. kept: a conditional expression, not
           an if statement, decides the register of the spawnCharacters address reused below. */
        spawnCharacter = (spawnCharacter == SPAWN_CHARACTER_RANDOM) ? Get_Rnd(0, SPAWN_CHARACTER_RANDOM_LAST) : spawnCharacter;
        actorTableCreateEntry(i, spawnCharacter);
        screenControl = &gScreenModeControlStorage;
        gMovingActorSlots.slots[i].motionState = ACTOR_STATE_SPAWNING;
        gMovingActorSlots.slots[i].timer = 0;
        /* kept: the pointer is set in two statements, which decides the register of the spawn cursor address. */
        spawnPoint = screenControl->spawnPoints;
        spawnPoint += screenControl->spawnCursor;
        boardCellCenter(spawnPoint, &gMovingActorSlots.slots[i].position);
        /* kept: the model is read before the union store of y, which orders it against every later access. */
        model = gMovingActorSlots.slots[i].model;
        gMovingActorSlots.slots[i].eventFlags &= ~ACTOR_EVENT_SHOWN;
        gMovingActorSlots.slots[i].position.vector.y += 0.5f;
        model->drawFlags |= 4;
        if (!(screenControl->modeBits & 0x100)) {
            screenControl->spawnedCount++;
            hudChangeCharacterStock(-1);
        }
        if (playSound == 1) {
            soundPlay(-1, 0, 9);
        }
        return 1;
    }
    return 1;
}
/* Makes a spawned actor appear, facing a random direction it can walk in. */
void actorTableStartAppear(s16 actorIndex)
{
    MovingActorSlot *actor;
    char directions[DIRECTION_COUNT] = {-1, -1, -1, -1};
    s16 directionCount = 0;
    s32 i;
    f32 x;
    f32 z;

    actor = gMovingActorSlots.slots + actorIndex;
    switch (actor->id) {
    case 0:
        if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_APPEAR_VOICE_0)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_APPEAR_VOICE_0;
        break;
    case 1:
        if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_APPEAR_VOICE_1)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_APPEAR_VOICE_1;
        break;
    case 2:
        if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_APPEAR_VOICE_2)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_APPEAR_VOICE_2;
        break;
    case 3:
        if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_APPEAR_VOICE_3)) {
            actorVoicePlay(actorIndex, 1);
        }
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_APPEAR_VOICE_3;
        break;
    }
    actor->motionState = ACTOR_STATE_APPEARING;
    actor->timer = 0;
    actor->eventFlags |= ACTOR_EVENT_SHOWN;
    actor->scale.vector.y = 0.0f;
    if (actorTableCanWalk(actorIndex, 0) == 1) directions[directionCount++] = 0;
    if (actorTableCanWalk(actorIndex, 1) == 1) directions[directionCount++] = 1;
    if (actorTableCanWalk(actorIndex, 2) == 1) directions[directionCount++] = 2;
    if (actorTableCanWalk(actorIndex, 3) == 1) directions[directionCount++] = 3;
    if (directionCount != 0) {
        actor->direction = directions[Get_Rnd(0, directionCount - 1)];
    } else {
        actor->direction = 0;
    }
    actor->rotation.vector.y = actor->targetHeading = gDirectionFacingYaw[actor->direction];
    soundPlay(actorIndex, 0, 2);
    actorTableStartBodyMotion(actorIndex, 0, 1.0f);
    actorTableStartFaceEntry(actorIndex, 0);
    for (i = 0; i < ACTOR_APPEAR_PARTICLE_COUNT; i++) {
        x = Get_Rnd(-ACTOR_APPEAR_PARTICLE_SPREAD, ACTOR_APPEAR_PARTICLE_SPREAD) / 1000.0f;
        z = Get_Rnd(-ACTOR_APPEAR_PARTICLE_SPREAD, ACTOR_APPEAR_PARTICLE_SPREAD) / 1000.0f;
        transformParticleSpawn(actor->id + CHARACTER_PARTICLE_FIRST, &actor->position.vector, x, 0.4f, z, 0.5f);
    }
}

s16 actorTableFindLongestTimer(void);

/* Hurries the longest-waiting spawning actor to its spawn point once its timer reaches 15. */
void actorTableHurryLongestSpawn(void)
{
    s32 longestIndex;

    longestIndex = actorTableFindLongestTimer();
    if (longestIndex != -1) {
        if (gMovingActorSlots.slots[longestIndex].timer >= ACTOR_HURRY_TIMER) {
            gMovingActorSlots.slots[longestIndex].timer = 0;
            gMovingActorSlots.slots[longestIndex].motionState = ACTOR_STATE_SPAWN_HURRIED;
            soundPlay(-1, 3, 3);
        }
    }
}

/* Sends an actor into the goal at cell: counts the combo and plays its voice and sound. */
void actorTableEnterGoal(s16 actorIndex, EntryCoord *cell)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    char text[256] = "0";

    strcat(text, TEXT_ENTRY(0x1BE));
    actor->motionState = ACTOR_STATE_ENTERING_GOAL;
    actor->timer = 0;
    actor->walkTarget.vector.x = cell->cellGroupIndex + 0.5f;
    actor->walkTarget.vector.y = actor->position.vector.y;
    actor->walkTarget.vector.z = cell->columnIndex + 0.5f;
    actorTableStartBodyMotion(actorIndex, 0, 1.0f);
    actorTableStartFaceEntry(actorIndex, 7);
    gScreenModeControlStorage.comboCount++;
    if (gScreenModeControlStorage.screenMode != SCREEN_PLAY && gScreenModeControlStorage.screenMode != SCREEN_STAGE_CLEAR) {
        gScreenModeControlStorage.comboCount = 0;
    }
    gScreenModeControlStorage.comboTimer = 30;
    if (gScreenModeControlStorage.screenMode == SCREEN_PLAY) {
        hudChangeCharacterStock(gScreenModeControlStorage.comboCount - 1);
    }
    if (gScreenModeControlStorage.comboCount >= 2) {
        text[0] = gScreenModeControlStorage.comboCount + '0';
        messageLogAdd(text);
    }
    hudShowComboCount(gScreenModeControlStorage.comboCount, &actor->position.vector,
        gScreenModeControlStorage.screenMode == SCREEN_PLAY);
    if (gScreenModeControlStorage.comboCount == 1) {
        actorVoicePlay(actorIndex, 2);
        soundPlay(actorIndex, 0, 7);
    } else if (gScreenModeControlStorage.comboCount == 2) {
        actorVoicePlay(actorIndex, 3);
        soundPlay(actorIndex, 0, 10);
    } else if (gScreenModeControlStorage.comboCount == 3) {
        actorVoicePlay(actorIndex, 4);
        soundPlay(actorIndex, 0, 11);
    } else if (gScreenModeControlStorage.comboCount >= 4) {
        actorVoicePlay(actorIndex, 5);
        soundPlay(actorIndex, 0, 12);
    }
}

/* Counts the actor entries in use (id is not -1). */
s16 actorTableCountActive(void)
{
    MovingActorSlot *actor = gMovingActorSlots.slots;
    s16 activeCount = 0;
    s32 i;

    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++, actor++) {
        if (actor->id != -1) {
            activeCount++;
        }
    }
    return activeCount;
}

/* Not sure: the text buffer of the end-of-game message. */
extern char gGameOverText[];

/* Opens the game over screen (17) when no actor is left to spawn or on the board; 1 when the game is over. */
s32 stageCheckGameOver(void)
{
    char digit[2] = "0";
    s32 gameOver = 0;
    s16 remaining;
    int divisor;
    char *message;

    /* kept: the do/while (0) is not part of the logic; it gives the original code layout. */
    do {
        if (gScreenModeControlStorage.characterStock <= 0) {
            gameOver = actorTableCountActive() < 1;
        }
        if (gameOver == 0) {
            return 0;
        }
        if (gScreenModeControlStorage.screenMode != SCREEN_GAME_OVER) {
            divisor = 10;
            soundPlay(-1, 2, 3);
            recordTextShowEntry(0x37F, 42, 128, 320, 32, 1.0f, 0, -1);
            recordTextShowEntry(0x389, 58, 408, 378, 16, 0.5f, 0, -1);
            recordTextShowEntry(0x38A, 63, 408, 398, 16, 0.5f, 0, -1);
            recordTextShowEntry(0x38B, 68, 400, 418, 16, 0.5f, 0, -1);
            for (;;) {
                if (gScreenModeControlStorage.progressCount == 0) {
                    if (gScreenModeControlStorage.quota < 2) {
                        messageLogAddEntry(0x23A);
                    } else {
                        messageLogAddEntry(0x23B);
                    }
                    break;
                }
                message = gGameOverText;
                message[0] = 0;
                strcat(message, TEXT_ENTRY(0x23C));
                strcat(message, " ");
                remaining = gScreenModeControlStorage.quota - gScreenModeControlStorage.progressCount;
                if (remaining < 0) {
                    break;
                }
                if (remaining < 10) {
                    digit[0] = remaining + '0';
                    strcat(message, digit);
                } else {
                    digit[0] = remaining / divisor + '0';
                    strcat(message, digit);
                    digit[0] = remaining % divisor + '0';
                    strcat(message, digit);
                }
                strcat(gGameOverText, TEXT_ENTRY(0x23D));
                messageLogAdd(gGameOverText);
                break;
            }
        }
        gScreenModeControlStorage.screenMode = SCREEN_GAME_OVER;
        gScreenModeControlStorage.countdownTicks = 0;
        soundDefaultSlotReset();
    } while (0);
    return gameOver;
}

/* The index of the spawning actor with the largest timer, -1 when none is spawning. */
s16 actorTableFindLongestTimer(void)
{
    MovingActorSlot *actor;
    s16 longestTimer;
    s16 longestIndex;
    s32 actorIndex;

    longestTimer = -1;
    actor = gMovingActorSlots.slots;
    longestIndex = -1;
    for (actorIndex = 0; actorIndex < MOVING_ACTOR_SLOT_COUNT; actorIndex++) {
        if (actor->id != -1 && actor->motionState == ACTOR_STATE_SPAWNING) {
            if (longestTimer < actor->timer) {
                longestTimer = actor->timer;
                longestIndex = actorIndex;
            }
        }
        actor += 1;
    }
    return longestIndex;
}

/* Pushes every actor in use out of the lifts and cells it overlaps. */
void actorTablePushOutAll(void)
{
    s32 i;
    MovingActorSlot *actor;

    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++) {
        actor = gMovingActorSlots.slots + i;
        if (actor->id != -1) {
            actorTablePushOut(i);
        }
    }
}

/* Pushes an actor that has moved into a lift or cell (actorTableFindCollision) back out along the axis it moved
   most on; restores the old position if it is still inside something. */
void actorTablePushOut(s16 actorIndex)
{
    TransformPosition originalPosition;
    TransformPosition adjustedPosition;
    MovingActorSlot *actor;
    TransformSlot *obstacle;
    s32 obstacleIndex;
    f32 dx;
    f32 dy;
    f32 dz;

    obstacleIndex = actorTableFindCollision(actorIndex);
    actor = gMovingActorSlots.slots + actorIndex;
    obstacle = gTransformPool->slots + obstacleIndex;
    if (obstacleIndex == -1) {
        return;
    }
    dx = actor->position.vector.x - actor->previousPosition.vector.x;
    dy = actor->position.vector.y - actor->previousPosition.vector.y;
    dz = actor->position.vector.z - actor->previousPosition.vector.z;
    originalPosition = actor->position;
    adjustedPosition = originalPosition;
    if (actorDeltaMagnitude(dx) < actorDeltaMagnitude(dy)
        && actorDeltaMagnitude(dz) < actorDeltaMagnitude(dy)) {
        /* kept: an int zero keeps the comparison float register reused for the reset. */
        s32 clearedWord = 0;
        if (!(dy > clearedWord)) {
            adjustedPosition.vector.y = obstacle->position.vector.y + 0.5f + 0.01f;
        } else {
            adjustedPosition.vector.y = obstacle->position.vector.y - 0.5f - actor->extent.vector.y - 0.01f;
        }
        actor->velocity.y = clearedWord;
    } else if (actorDeltaMagnitude(dx) < actorDeltaMagnitude(dz)) {
        if (!(dz > 0.0f)) {
            adjustedPosition.vector.z = obstacle->position.vector.z + 0.5f + actor->extent.vector.z + 0.01f;
        } else {
            adjustedPosition.vector.z = obstacle->position.vector.z - 0.5f - actor->extent.vector.z - 0.01f;
        }
    } else {
        if (dx > 0.0f) {
            adjustedPosition.vector.x = obstacle->position.vector.x - 0.5f - actor->extent.vector.x - 0.01f;
        } else {
            adjustedPosition.vector.x = obstacle->position.vector.x + 0.5f + actor->extent.vector.x + 0.01f;
        }
    }
    actor->position = adjustedPosition;
    if (actorTableFindCollision(actorIndex) != -1) {
        actor->position = originalPosition;
    }
}

/* A vector whose components are read by index: components[0] is x, [1] y, [2] z. */
typedef struct IndexedFloatVector {
    f32 components[VECTOR_COMPONENT_COUNT];
} IndexedFloatVector;

/* The height of the highest floor under the actor's box (cells, slopes, lifts), -1000 for none. floorCell gets its
   cell, or (-1, -1, lift). */
f32 actorTableFloorHeight(s16 actorIndex, EntryCoord *floorCell)
{
    EntryCoord cell;
    IndexedFloatVector center;
    TransformPosition corner;
    TransformPosition tickWalkFrom;
    TransformPosition tickWalkTo;
    s16 slopes[FOOTPRINT_CORNER_COUNT];
    EntryCoord slopeCells[FOOTPRINT_CORNER_COUNT];
    IndexedFloatVector slopeCenters[FOOTPRINT_CORNER_COUNT];
    f32 startX[DIRECTION_COUNT] = {-1.0f, -1.0f, 1.0f, 1.0f};
    f32 startZ[DIRECTION_COUNT] = {1.0f, -1.0f, -1.0f, 1.0f};
    f32 endX[DIRECTION_COUNT] = {1.0f, -1.0f, -1.0f, 1.0f};
    f32 endZ[DIRECTION_COUNT] = {1.0f, 1.0f, -1.0f, -1.0f};
    TransformPosition lineStart;
    TransformPosition lineEnd;
    Vector4 footprint[FOOTPRINT_CORNER_COUNT];
    s16 i;
    s16 lift;
    f32 standHeight;
    s32 scanRow;
    s16 row;
    s16 cellKind;
    f32 highest = 0.0f;
    f32 height;
    f32 fractionX;
    f32 fractionZ;
    s32 crosses;

    if (floorCell != 0) {
        floorCell->columnIndex = floorCell->rowIndex = floorCell->cellGroupIndex = -1;
    }
    for (i = 0; i < FOOTPRINT_CORNER_COUNT; i++) {
        slopes[i] = -1;
        corner = gMovingActorSlots.slots[actorIndex].position;
        switch (i) {
        case 0:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x - gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z - gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        case 1:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x + gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z - gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        case 2:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x - gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z + gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        case 3:
            corner.vector.x = gMovingActorSlots.slots[actorIndex].position.vector.x + gMovingActorSlots.slots[actorIndex].extent.vector.x;
            corner.vector.z = gMovingActorSlots.slots[actorIndex].position.vector.z + gMovingActorSlots.slots[actorIndex].extent.vector.z;
            break;
        }
        boardCellAtPosition(&corner, &cell);
        height = -1000.0f;
        scanRow = cell.rowIndex < BOARD_ROWS ? cell.rowIndex : BOARD_ROWS - 1;
        if ((u16) cell.cellGroupIndex < BOARD_CELL_GROUPS && (u16) cell.columnIndex < BOARD_COLUMNS) {
            for (row = scanRow; row >= 0; row--) {
                cellKind = gBoardTable->cells[BOARD_CELL_INDEX(cell.cellGroupIndex, row, cell.columnIndex)];
                if (cellKind == 0 || cellKind == 24 || (cellKind >= CELL_KIND_GIMMICK_FIRST && cellKind <= CELL_KIND_GIMMICK_LAST)) {
                    continue;
                }
                if (cellKind >= CELL_KIND_SLOPE_DIRECTION_0 && cellKind <= CELL_KIND_SLOPE_DIRECTION_3) {
                    cell.rowIndex = row;
                    boardCellCenter(&cell, (TransformPosition *) &center);
                    fractionX = corner.vector.x - (s32) corner.vector.x;
                    fractionZ = corner.vector.z - (s32) corner.vector.z;
                    slopeCells[i] = cell;
                    slopeCenters[i] = center;
                    switch (cellKind) {
                    case CELL_KIND_SLOPE_DIRECTION_0:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + fractionZ + cell.rowIndex;
                        slopes[i] = 0;
                        break;
                    case CELL_KIND_SLOPE_DIRECTION_1:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionX + cell.rowIndex;
                        slopes[i] = 1;
                        break;
                    case CELL_KIND_SLOPE_DIRECTION_2:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionZ + cell.rowIndex;
                        slopes[i] = 2;
                        break;
                    case CELL_KIND_SLOPE_DIRECTION_3:
                        height = gScreenModeControlStorage.boardOrigin.vector.y + fractionX + cell.rowIndex;
                        slopes[i] = 3;
                        break;
                    }
                } else {
                    height = gScreenModeControlStorage.boardOrigin.vector.y + row + 1.0f;
                }
                break;
            }
            if (highest < height) {
                highest = height;
                if (floorCell != 0) {
                    floorCell->cellGroupIndex = cell.cellGroupIndex;
                    floorCell->rowIndex = row;
                    floorCell->columnIndex = cell.columnIndex;
                }
            }
        }
    }
    for (i = 0; i < FOOTPRINT_CORNER_COUNT; i++) {
        footprint[i] = gMovingActorSlots.slots[actorIndex].position.vector;
    }
    footprint[0].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[0].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    footprint[1].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[1].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    footprint[2].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[2].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    footprint[3].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    footprint[3].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    for (i = 0; i < FOOTPRINT_CORNER_COUNT; i++) {
        if (slopes[i] == -1) {
            continue;
        }
        lineStart.vector.x = slopeCenters[i].components[0] + startX[slopes[i]] * 0.5f;
        lineStart.vector.z = slopeCenters[i].components[2] + startZ[slopes[i]] * 0.5f;
        lineEnd.vector.x = slopeCenters[i].components[0] + endX[slopes[i]] * 0.5f;
        lineEnd.vector.z = slopeCenters[i].components[2] + endZ[slopes[i]] * 0.5f;
        /* The slope's edge line crosses the footprint when it crosses any of its four sides.
           kept: the do/while (0) with break decides the emitted branch order. */
        do {
            if (Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[0], &footprint[1])) {
                crosses = 1;
            } else if (Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[2], &footprint[3])) {
                crosses = 1;
                break;
            } else if (Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[0], &footprint[2])) {
                crosses = 1;
            } else {
                crosses = Check_CrossingOver(&lineStart.vector, &lineEnd.vector, &footprint[1], &footprint[3]) != 0;
            }
        } while (0);
        if (crosses == 1) {
            height = gScreenModeControlStorage.boardOrigin.vector.y + slopeCells[i].rowIndex + 1.0f;
            if (highest < height) {
                highest = height;
                if (floorCell != 0) {
                    *floorCell = slopeCells[i];
                }
            }
            break;
        }
    }
    for (lift = 0; lift < LIFT_COUNT; lift++) {
        if (gBoardTable->liftTravel[lift] == -1) {
            continue;
        }
        standHeight = actorTableStandHeight(actorIndex, lift);
        if (highest < standHeight) {
            highest = standHeight;
            if (floorCell != 0) {
                floorCell->cellGroupIndex = -1;
                floorCell->rowIndex = -1;
                floorCell->columnIndex = lift;
            }
        }
    }
    if (floorCell != 0 && highest > 0.0f && floorCell->cellGroupIndex != -1 && floorCell->rowIndex != -1) {
        tickWalkFrom = corner;
        tickWalkFrom.vector.y = gMovingActorSlots.slots[actorIndex].position.vector.y;
        tickWalkTo = tickWalkFrom;
        tickWalkTo.vector.x = floorCell->cellGroupIndex + 0.5f;
        tickWalkTo.vector.z = floorCell->columnIndex + 0.5f;
        tickWalkTo.vector.y = highest;
        debugDrawLine(&tickWalkFrom, &tickWalkTo, 3);
    }
    if (highest != 0.0f) {
        return highest;
    }
    return -1000.0f;
}

/* The address of cell cellIndex, computed as byte offset plus board address (entryCellAt is the other operand order).
   kept: the operand order decides the emitted addu. */
static inline s16 *entryCellAtOffset(s32 cellIndex)
{
    return (s16 *) (cellIndex * sizeof(s16) + (u32) gBoardTable);
}

/* The height of the lowest cell or lift bottom over the actor, -1000 for none. */
f32 actorTableCeilingHeight(s16 actorIndex)
{
    EntryCoord cell;
    s16 row;
    s16 i;
    s16 *cellEntry;
    s16 cellValue;
    f32 height = -1000.0f;
    f32 lowest = 1000.0f;

    actorTableQueryPosition(actorIndex, &cell, 0.0f, gMovingActorSlots.slots[actorIndex].extent.vector.y, 0.0f);
    if (cell.cellGroupIndex < 0 || cell.cellGroupIndex >= BOARD_CELL_GROUPS) {
        return height;
    }
    if (cell.rowIndex >= BOARD_ROWS) {
        return height;
    }
    if (cell.columnIndex < 0 || cell.columnIndex >= BOARD_COLUMNS) {
        return height;
    }
    row = cell.rowIndex;
    cellEntry = entryCellAtOffset(BOARD_CELL_INDEX(cell.cellGroupIndex, row, cell.columnIndex));
    for (; row < BOARD_ROWS; row++, cellEntry += BOARD_COLUMNS) {
        cellValue = *cellEntry;
        if (cellValue != 0 && cellValue != 24 && (cellValue < CELL_KIND_GIMMICK_FIRST || cellValue > CELL_KIND_GIMMICK_LAST)) {
            return gScreenModeControlStorage.boardOrigin.vector.y + row - 0.5f;
        }
    }
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gBoardTable->liftTravel[i] != -1) {
            height = liftBottomAtPoint(&gMovingActorSlots.slots[actorIndex].position.vector, i);
            if (height < lowest) {
                lowest = height;
            }
        }
    }
    if (lowest != 1000.0f) {
        return lowest;
    }
    return -1000.0f;
}

/* The cell at the actor's position plus the given offset. */
void actorTableQueryPosition(s16 actorIndex, EntryCoord *cell, f32 deltaX, f32 deltaY, f32 deltaZ)
{
    TransformPosition queryPosition;
    MovingActorSlot *actor;
    s16 actorTableIndex;

    actorTableIndex = actorIndex;
    actor = gMovingActorSlots.slots + actorTableIndex;
    queryPosition.vector.x = actor->position.vector.x + deltaX;
    queryPosition.vector.y = actor->position.vector.y + deltaY;
    queryPosition.vector.z = actor->position.vector.z + deltaZ;
    boardCellAtPosition(&queryPosition, cell);
}

/* The cell of a world position: its offset from the board origin, truncated. */
void boardCellAtPosition(TransformPosition *position, EntryCoord *cell)
{
    cell->cellGroupIndex = position->vector.x - gScreenModeControlStorage.boardOrigin.vector.x;
    cell->rowIndex = position->vector.y - gScreenModeControlStorage.boardOrigin.vector.y;
    cell->columnIndex = position->vector.z - gScreenModeControlStorage.boardOrigin.vector.z;
}

/* 1 when the actor can walk to the next cell in direction: it has a floor and two free cells above it. */
s32 actorTableCanWalk(s16 actorIndex, s16 direction)
{
    TransformPosition point;
    EntryCoord cell;
    EntryCoord raised;
    EntryCoord floorCell;
    /* kept: the halfword cell cellKind keeps the original register lifetimes. */
    s16 cellKind;
    s32 i;
    double difference;
    TransformSlot *lift;

    actorTableFloorHeight(actorIndex, &floorCell);
    actorTableQueryPosition(actorIndex, &cell, 0.0f, -0.1f, 0.0f);
    cellKind = gBoardTable->cells[
        BOARD_CELL_INDEX(cell.cellGroupIndex, cell.rowIndex, cell.columnIndex)
    ];
    if (cellKind >= CELL_KIND_SLOPE_DIRECTION_0 && cellKind <= CELL_KIND_SLOPE_DIRECTION_3) {
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_0 && direction == 0) {
            return 1;
        }
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_1 && direction == 1) {
            return 1;
        }
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_2 && direction == 2) {
            return 1;
        }
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_3 && direction == 3) {
            return 1;
        }
    }
    cellKind = gBoardTable->cells[
        BOARD_CELL_INDEX(floorCell.cellGroupIndex, floorCell.rowIndex, floorCell.columnIndex)
    ];
    if (cellKind >= CELL_KIND_SLOPE_DIRECTION_0 && cellKind <= CELL_KIND_SLOPE_DIRECTION_3) {
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_0 && direction == 0) {
            return 1;
        }
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_1 && direction == 1) {
            return 1;
        }
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_2 && direction == 2) {
            return 1;
        }
        if (cellKind == CELL_KIND_SLOPE_DIRECTION_3 && direction == 3) {
            return 1;
        }
    }
    if (direction != -1) {
        cell.cellGroupIndex += gDirectionCellStepX[direction];
        cell.columnIndex += gDirectionCellStepZ[direction];
    }
    /* kept: the signed row test stays separate from the unsigned cell-range loads. */
    if (cell.rowIndex + 1 < BOARD_ROWS) {
        s32 rowBase;
        s32 groupCellOffset;
        rowBase = cell.rowIndex * BOARD_COLUMNS;
        groupCellOffset = cell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS);
        cellKind = gBoardTable->cells[rowBase + groupCellOffset + cell.columnIndex + BOARD_COLUMNS];
        if (cellKind != 0
            && ((u16) gBoardTable->cells[
                    rowBase + groupCellOffset + cell.columnIndex + BOARD_COLUMNS
                ] < CELL_KIND_GIMMICK_FIRST
                || (u16) gBoardTable->cells[
                    rowBase + groupCellOffset + cell.columnIndex + BOARD_COLUMNS
                ] > CELL_KIND_GIMMICK_LAST)
            && cellKind != 24) {
            return 0;
        }
    }
    if (cell.rowIndex + 2 < BOARD_ROWS) {
        s32 rowBase;
        s32 groupCellOffset;
        rowBase = cell.rowIndex * BOARD_COLUMNS;
        groupCellOffset = cell.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS);
        cellKind = gBoardTable->cells[rowBase + groupCellOffset + cell.columnIndex + 2 * BOARD_COLUMNS];
        if (cellKind != 0
            && ((u16) gBoardTable->cells[
                    rowBase + groupCellOffset + cell.columnIndex + 2 * BOARD_COLUMNS
                ] < CELL_KIND_GIMMICK_FIRST
                || (u16) gBoardTable->cells[
                    rowBase + groupCellOffset + cell.columnIndex + 2 * BOARD_COLUMNS
                ] > CELL_KIND_GIMMICK_LAST)
            && cellKind != 24) {
            return 0;
        }
    }
    raised = cell;
    raised.rowIndex += 1;
    boardCellCenter(&raised, &point);
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gBoardTable->liftTravel[i] != -1) {
            lift = &gTransformPool->slots[i + LIFT_FIRST_SLOT];
            if (lift->position.vector.x + 0.5f < point.vector.x
                || point.vector.x < lift->position.vector.x - 0.5f
                || lift->position.vector.z + 0.5f < point.vector.z
                || point.vector.z < lift->position.vector.z - 0.5f
                || lift->position.vector.y + 0.5f < point.vector.y
                || point.vector.y < lift->position.vector.y - 0.5f) {
                continue;
            }
            return 0;
        }
    }
    raised = cell;
    raised.rowIndex += 2;
    boardCellCenter(&raised, &point);
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gBoardTable->liftTravel[i] != -1) {
            lift = &gTransformPool->slots[i + LIFT_FIRST_SLOT];
            if (lift->position.vector.x + 0.5f < point.vector.x
                || point.vector.x < lift->position.vector.x - 0.5f
                || lift->position.vector.z + 0.5f < point.vector.z
                || point.vector.z < lift->position.vector.z - 0.5f
                || lift->position.vector.y + 0.5f < point.vector.y
                || point.vector.y < lift->position.vector.y - 0.5f) {
                continue;
            }
            return 0;
        }
    }
    cellKind = gBoardTable->cells[
        BOARD_CELL_INDEX(cell.cellGroupIndex, cell.rowIndex, cell.columnIndex)
    ];
    if (cellKind == 1) {
        return 1;
    }
    if (cellKind >= CELL_KIND_FLOOR_FIRST && cellKind <= CELL_KIND_FLOOR_LAST) {
        return 1;
    }
    if (cellKind == CELL_KIND_SLOPE_DIRECTION_0 && direction == 0) {
        return 1;
    }
    if (cellKind == CELL_KIND_SLOPE_DIRECTION_1 && direction == 1) {
        return 1;
    }
    if (cellKind == CELL_KIND_SLOPE_DIRECTION_2 && direction == 2) {
        return 1;
    }
    if (cellKind == CELL_KIND_SLOPE_DIRECTION_3 && direction == 3) {
        return 1;
    }
    point = gMovingActorSlots.slots[actorIndex].position;
    point.vector.x += gDirectionCellStepX[direction];
    point.vector.z += gDirectionCellStepZ[direction];
    for (i = 0; i < LIFT_COUNT; i++) {
        if (gBoardTable->liftTravel[i] != -1) {
            difference = gMovingActorSlots.slots[actorIndex].position.vector.y - liftTopAtPoint(&point.vector, i);
            if (difference < 0.0) {
                difference = 0.0 - difference;
            }
            if (difference <= 0.1f) {
                return 1;
            }
        }
    }
    return 0;
}

/* The highest lift top under the four corners of the actor's footprint, -1000 for none. */
f32 actorTableStandHeight(s16 actorIndex, s16 standIndex)
{
    Vector4 corners[FOOTPRINT_CORNER_COUNT];
    f32 height = -1000.0f;
    f32 candidate;
    s32 i;

    for (i = 0; i < FOOTPRINT_CORNER_COUNT; i++) {
        corners[i] = gMovingActorSlots.slots[actorIndex].position.vector;
    }
    corners[0].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[0].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    corners[1].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[1].z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    corners[2].x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[2].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    corners[3].x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    corners[3].z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    for (i = 0; i < FOOTPRINT_CORNER_COUNT; i++) {
        candidate = liftTopAtPoint(&corners[i], standIndex);
        if (height < candidate) {
            height = candidate;
        }
    }
    return height;
}

/* The transform slot of a lift (LIFT_FIRST_SLOT + liftIndex). kept: it is read through this expression at every use,
   since a local pointer changes the address arithmetic. */
#define LIFT_SLOT(liftIndex) (&gTransformPool->slots[(s16) ((liftIndex) + LIFT_FIRST_SLOT)])

/* The top of lift liftIndex when point is over its cell and no more than 0.1 below its top, else -1000. */
f32 liftTopAtPoint(Vector4 *point, s16 liftIndex)
{
    f32 top;

    if (LIFT_SLOT(liftIndex)->position.vector.x + 0.5f < point->x
        || point->x < LIFT_SLOT(liftIndex)->position.vector.x - 0.5f
        || LIFT_SLOT(liftIndex)->position.vector.z + 0.5f < point->z
        || point->z < LIFT_SLOT(liftIndex)->position.vector.z - 0.5f) {
        return -1000.0f;
    }
    top = LIFT_SLOT(liftIndex)->position.vector.y + 0.5f;
    if (point->y < top - 0.1f) {
        return -1000.0f;
    }
    if (top - 0.1f <= point->y) {
        return top;
    }
    return -1000.0f;
}

/* The bottom of lift liftIndex when point is over its cell and below its top, else -1000. */
f32 liftBottomAtPoint(Vector4 *point, s16 liftIndex)
{
    f32 centerY;
    f32 top;

    if (LIFT_SLOT(liftIndex)->position.vector.x + 0.5f < point->x
        || point->x < LIFT_SLOT(liftIndex)->position.vector.x - 0.5f
        || LIFT_SLOT(liftIndex)->position.vector.z + 0.5f < point->z
        || point->z < LIFT_SLOT(liftIndex)->position.vector.z - 0.5f) {
        return -1000.0f;
    }
    centerY = LIFT_SLOT(liftIndex)->position.vector.y;
    top = centerY + 0.5f;
    if (top + 0.1f < point->y) {
        return -1000.0f;
    }
    if (point->y <= top - 0.1f) {
        return centerY - 0.5f;
    }
    return -1000.0f;
}

/* Empty debug-drawing hook (resets the debug lines); the OV04 main loop in minigame_main.c still calls it. */
void debugDrawReset(void)
{
}

/* Empty debug-drawing hook (debug lines); kept: its 16-byte local keeps the original frame size. */
void debugDrawFrame16(void)
{
    unsigned char unused[16];
}

/* Empty debug-drawing hook (debug points); kept: its 64-byte local keeps the original frame size. */
void debugDrawFrame64(void)
{
    unsigned char unused[64];
}

/* Empty debug-drawing hook (a debug line from startPosition to endPosition); called with a tick interval of 3 (actorTableFloorHeight) and 4 (actorTableStepMotion). */
void debugDrawLine(TransformPosition *startPosition, TransformPosition *endPosition, s32 tickInterval)
{
}

/* Empty debug-drawing hook (a debug marker, e.g. a hit marker); called from board_play.c with probe kind 5 and scale 0.2f. */
void debugDrawMarker(TransformPosition *point, s32 probeKind, f32 scale)
{
}

/* Empty debug-drawing hook (debug points joined to an end point); kept: its 128-byte local keeps the original frame size. */
void debugDrawPoints(TransformPosition *points, TransformPosition *endPoint, s32 pointCount)
{
    unsigned char unused[128];
}

/* Empty debug-drawing hook (debug markers); kept: its 96-byte local keeps the original frame size. */
void debugDrawFrame96(void)
{
    unsigned char unused[96];
}

/* Projects query with the active camera into position: two screen coordinates, scaled by 16 before they are halved.
   A point that _CurRotTransPersClipScreen rejects (nonzero result) gets 0x1000 for both. */
void boardProjectToScreen(const Vector4 *query, ScreenVector4 *position)
{
    XglCamera *camera;

    camera = xglStudioSelectGetActiveCamera(0);
    _CurMatrixSet(&camera->volume[0].viewMatrix);
    _CurSetViewScaleTrans(&camera->screen.screenScale, &camera->screen.screenOffset);
    if (_CurRotTransPersClipScreen(position, query) != 0) {
        position->x = 0x1000;
        position->y = 0x1000;
        return;
    }
    position->x = ((position->x >> 4) - 0x700) >> 1;
    position->y = ((position->y >> 4) - 0x720) >> 1;
}

/* OV04 data of this TU, in address order. */
/* Unused spare word at the start of the data of this TU. */
s32 gActorSpareWord = 0;
s16 gDirectionCellStepX[6] = {
    0, 1, 0, -1, 0, 0
};
s16 gDirectionCellStepY[6] = {
    0, 0, 0, 0, -1, 1
};
s16 gDirectionCellStepZ[6] = {
    -1, 0, 1, 0, 0, 0
};
f32 gDirectionFacingYaw[4] = {
    3.14159274f, 1.57079637f, 0.0f, -1.57079637f
};
/* Direction index of the opposite direction (0 <-> 2, 1 <-> 3, 4 <-> 5); the last two entries are padding, and nothing in the minigame reads the table. */
s16 gDirectionOppositeTable[8] = {
    2, 3, 0, 1, 5, 4, 0, 0
};
f32 gWalkSpeedByLevel[6] = {
    0.0399999991f, 0.0799999982f, 0.104999997f, 0.150000006f, 0.200000003f, 0.0f
};
f32 gWalkChannelByLevel[6] = {
    1.0f, 1.0f, 2.0f, 2.0f, 2.0f, 0.0f
};
f32 gWalkChannelValueByLevel[6] = {
    1.0f, 2.0f, 1.0f, 1.5f, 2.0f, 0.0f
};
/* Pairs of signed halfwords (column, row steps of the four directions, repeated); nothing reads the table. */
u32 gActorStepPairs[8] = {
    0x00010000, 0x00010001, 0xFFFF0000, 0xFFFFFFFF, 0xFFFFFFFF, 0x00010000, 0x00010001, 0xFFFF0000
};
int gCharacterFiles[64] = {
    33554441, 268500993, 15, 33554458, 268500994, 4, 33554456, 268500995,
    2, 33554468, 268500996, 2, 33554462, 268500997, 3, 33554465,
    268500998, 3, 33554450, 268500999, 8, 33554451, 268500999, 7,
    33554470, 268501000, 3, 33620022, 268501001, 1, 33620020, 268501002,
    1, 33620021, 268501003, 1, 33620026, 268501004, 1, 33620027,
    268501005, 1, 33554474, 268501006, 2, 33619981, 268501007, 2,
    33685545, 268500995, 1, 33620010, 268501008, 4, 33554473, 268501009,
    1, 33620016, 268501010, 1, 33620017, 268501011, 1, 0
};
char gGameOverText[384] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -128, 0, 0, 0,
    -1, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, -128, 0, 0, 0,
    0, 0, 0, 0, -1, 0, 0, 0,
    0, 0, 0, 0, -128, 0, 0, 0,
    -1, 0, 0, 0, -1, 0, 0, 0,
    0, 0, 0, 0, -128, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    -1, 0, 0, 0, -128, 0, 0, 0,
    -1, 0, 0, 0, 0, 0, 0, 0,
    -1, 0, 0, 0, -128, 0, 0, 0,
    0, 0, 0, 0, -1, 0, 0, 0,
    -1, 0, 0, 0, -128, 0, 0, 0,
    -1, 0, 0, 0, -1, 0, 0, 0,
    -1, 0, 0, 0, -128, 0, 0, 0
};
/* Unread in this TU: a 1792-byte block of EUC-JP text, no reader found. */
const unsigned char gActorDebugTextBlock[1792] = {
    61, 32, 80, 97, 103, 101, 32, 37,
    49, 100, 91, 37, 51, 100, 58, 37,
    50, 100, 40, 37, 50, 100, 44, 37,
    50, 100, 41, 37, 50, 100, 93, 32,
    61, 32, 165, 173, 165, 227, 165, 185,
    165, 200, 0, 0, 0, 0, 0, 0,
    184, 189, 186, 223, 195, 207, 40, 37,
    56, 102, 44, 37, 56, 102, 44, 37,
    56, 102, 41, 0, 0, 0, 0, 0,
    176, 220, 198, 176, 192, 232, 40, 37,
    56, 102, 44, 37, 56, 102, 44, 37,
    56, 102, 41, 0, 0, 0, 0, 0,
    178, 195, 194, 174, 197, 217, 40, 37,
    56, 102, 44, 37, 56, 102, 44, 37,
    56, 102, 41, 0, 0, 0, 0, 0,
    206, 228, 161, 161, 197, 224, 32, 37,
    51, 100, 0, 0, 0, 0, 0, 0,
    178, 243, 197, 190, 179, 209, 40, 37,
    56, 102, 44, 37, 56, 102, 44, 37,
    56, 102, 41, 0, 0, 0, 0, 0,
    179, 200, 189, 204, 206, 168, 40, 37,
    56, 102, 44, 37, 56, 102, 44, 37,
    56, 102, 41, 0, 0, 0, 0, 0,
    176, 220, 198, 176, 91, 37, 52, 100,
    32, 47, 32, 37, 52, 100, 93, 161,
    161, 179, 200, 189, 204, 91, 37, 52,
    100, 32, 47, 32, 37, 52, 100, 93,
    0, 0, 0, 0, 0, 0, 0, 0,
    178, 243, 197, 190, 91, 37, 52, 100,
    32, 47, 32, 37, 52, 100, 93, 161,
    161, 164, 230, 164, 171, 91, 37, 102,
    93, 0, 0, 0, 0, 0, 0, 0,
    198, 169, 204, 192, 91, 37, 52, 100,
    32, 47, 32, 37, 52, 100, 93, 161,
    161, 161, 161, 161, 161, 37, 56, 102,
    0, 0, 0, 0, 0, 0, 0, 0,
    40, 37, 56, 102, 44, 37, 56, 102,
    44, 37, 56, 102, 41, 0, 0, 0,
    200, 189, 196, 234, 32, 37, 49, 100,
    32, 58, 32, 37, 56, 102, 0, 0,
    37, 56, 102, 44, 37, 56, 102, 44,
    37, 56, 102, 44, 37, 56, 102, 10,
    0, 0, 0, 0, 0, 0, 0, 0,
    49, 0, 0, 0, 0, 0, 0, 0,
    48, 0, 0, 0, 0, 0, 0, 0,
    61, 32, 80, 97, 103, 101, 32, 37,
    49, 100, 91, 37, 51, 100, 58, 37,
    53, 100, 93, 32, 61, 32, 165, 174,
    165, 223, 165, 195, 165, 175, 0, 0,
    32, 32, 32, 186, 194, 201, 184, 32,
    32, 32, 32, 32, 181, 247, 206, 165,
    32, 202, 253, 184, 254, 32, 179, 209,
    197, 217, 0, 0, 0, 0, 0, 0,
    37, 50, 100, 91, 37, 50, 100, 44,
    37, 50, 100, 44, 37, 50, 100, 93,
    37, 51, 100, 32, 37, 51, 100, 0,
    61, 32, 80, 97, 103, 101, 32, 37,
    49, 100, 91, 37, 51, 100, 58, 37,
    53, 100, 93, 32, 61, 32, 165, 185,
    165, 215, 165, 233, 165, 164, 165, 200,
    0, 0, 0, 0, 0, 0, 0, 0,
    165, 171, 161, 188, 165, 189, 165, 235,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 174, 165, 223, 165, 195, 165, 175,
    165, 171, 161, 188, 165, 189, 165, 235,
    32, 43, 32, 37, 51, 100, 0, 0,
    186, 194, 201, 184, 188, 180, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    186, 194, 201, 184, 188, 180, 161, 167,
    165, 171, 165, 225, 165, 233, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    163, 194, 163, 199, 161, 161, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 193, 165, 195, 165, 215, 161, 167,
    165, 214, 165, 237, 165, 195, 165, 175,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 193, 165, 195, 165, 215, 161, 167,
    165, 174, 165, 223, 165, 195, 165, 175,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 193, 165, 195, 165, 215, 161, 167,
    165, 185, 165, 191, 161, 188, 165, 200,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 193, 165, 195, 165, 215, 161, 167,
    165, 235, 161, 188, 165, 200, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    198, 172, 190, 229, 165, 183, 165, 243,
    165, 220, 165, 235, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 209, 161, 188, 165, 198, 165, 163,
    165, 175, 165, 235, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    184, 181, 186, 194, 40, 37, 50, 100,
    44, 37, 50, 100, 44, 37, 50, 100,
    41, 0, 0, 0, 0, 0, 0, 0,
    186, 194, 201, 184, 40, 37, 56, 102,
    44, 37, 56, 102, 44, 37, 56, 102,
    41, 0, 0, 0, 0, 0, 0, 0,
    179, 209, 197, 217, 40, 37, 56, 102,
    44, 37, 56, 102, 44, 37, 56, 102,
    41, 0, 0, 0, 0, 0, 0, 0,
    199, 220, 206, 168, 40, 37, 56, 102,
    44, 37, 56, 102, 44, 37, 56, 102,
    41, 0, 0, 0, 0, 0, 0, 0,
    176, 220, 198, 176, 40, 37, 56, 102,
    44, 37, 56, 102, 44, 37, 56, 102,
    41, 0, 0, 0, 0, 0, 0, 0,
    198, 169, 204, 192, 32, 37, 56, 102,
    0, 0, 0, 0, 0, 0, 0, 0,
    61, 32, 80, 97, 103, 101, 32, 37,
    49, 100, 91, 37, 51, 100, 58, 37,
    53, 100, 93, 32, 61, 32, 163, 178,
    163, 196, 165, 185, 165, 215, 165, 233,
    165, 164, 165, 200, 0, 0, 0, 0,
    184, 171, 189, 208, 164, 183, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 191, 165, 164, 165, 200, 165, 235,
    165, 237, 165, 180, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 185, 165, 198, 161, 188, 165, 184,
    191, 244, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 225, 165, 195, 165, 187, 161, 188,
    165, 184, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 179, 165, 225, 165, 243, 165, 200,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 179, 165, 243, 165, 220, 201, 189,
    188, 168, 161, 202, 191, 244, 161, 203,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 179, 165, 243, 165, 220, 201, 189,
    188, 168, 161, 202, 193, 253, 161, 203,
    32, 43, 32, 37, 51, 100, 0, 0,
    182, 216, 187, 223, 161, 167, 193, 224,
    186, 238, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    182, 216, 187, 223, 161, 167, 165, 171,
    165, 225, 165, 233, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    187, 196, 164, 234, 191, 205, 191, 244,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    162, 170, 161, 161, 161, 161, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    195, 166, 189, 208, 191, 205, 191, 244,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    161, 191, 161, 161, 161, 161, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 206, 165, 235, 165, 222, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    187, 254, 183, 215, 165, 222, 161, 188,
    165, 175, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 191, 165, 164, 165, 224, 161, 167,
    202, 172, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    161, 167, 163, 177, 161, 161, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 191, 165, 164, 165, 224, 161, 167,
    201, 195, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    161, 167, 163, 178, 161, 161, 161, 161,
    161, 161, 161, 161, 161, 161, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    165, 191, 165, 164, 165, 224, 161, 167,
    201, 195, 176, 202, 178, 188, 161, 161,
    32, 43, 32, 37, 51, 100, 0, 0,
    186, 194, 201, 184, 163, 216, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    161, 161, 161, 161, 163, 217, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    199, 220, 206, 168, 161, 161, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    166, 193, 161, 161, 161, 161, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    191, 167, 163, 210, 161, 161, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    161, 161, 163, 199, 161, 161, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    161, 161, 163, 194, 161, 161, 58, 37,
    51, 100, 162, 170, 37, 51, 100, 40,
    37, 102, 41, 0, 0, 0, 0, 0,
    190, 195, 204, 199, 161, 161, 58, 37,
    51, 100, 32, 32, 32, 32, 32, 32,
    32, 32, 32, 0, 0, 0, 0, 0,
    188, 247, 204, 191, 161, 161, 58, 37,
    51, 100, 32, 32, 32, 32, 32, 32,
    32, 32, 32, 0, 0, 0, 0, 0,
    61, 32, 80, 97, 103, 101, 32, 37,
    49, 100, 91, 37, 51, 100, 58, 37,
    53, 100, 93, 32, 61, 32, 87, 73,
    78, 68, 79, 87, 0, 0, 0, 0,
    186, 194, 201, 184, 161, 161, 40, 37,
    56, 102, 44, 37, 56, 102, 41, 0,
    165, 181, 165, 164, 165, 186, 40, 37,
    56, 102, 44, 37, 56, 102, 41, 0,
    191, 172, 200, 248, 161, 167, 165, 173,
    165, 227, 165, 185, 165, 200, 161, 161,
    32, 37, 51, 100, 0, 0, 0, 0,
    191, 172, 200, 248, 161, 167, 165, 185,
    165, 215, 165, 233, 165, 164, 165, 200,
    32, 37, 51, 100, 0, 0, 0, 0,
    61, 32, 80, 97, 103, 101, 32, 37,
    49, 100, 91, 37, 51, 100, 58, 37,
    53, 100, 93, 32, 61, 32, 165, 173,
    165, 227, 165, 185, 165, 200, 161, 202,
    200, 214, 185, 230, 161, 203, 0, 0,
    162, 173, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};
