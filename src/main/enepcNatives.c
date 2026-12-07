#include "common.h"
#include "main/xenoActor.h"
#include "main/sb_vm.h"
#include "main/actorMotionLength.h"
#include "main/xzSegmentBox.h"

#include "vu0_macro.h"
const char enepcNameMove[8] = "move";

const char enepcNameLookat[8] = "lookat";

const char enepcNameDefaultMotion[16] = "defaultMotion";

const char enepcNameExMotion[16] = "ExMotion";

const char enepcNameMotion[8] = "motion";

const char enepcNameAction[8] = "action";

const char enepcNamePause[8] = "pause";

const char enepcNameTalkEnd[8] = "talkEnd";

const char enepcNameTalkStart[16] = "talkStart";

const char enepcNameTalkAlgoType[16] = "talkAlgoType";

const char enepcNameSetParams[16] = "setParams";

const char enepcNameSetAlgoType[16] = "setAlgoType";

const char enepcModuleName[16] = "enepc";

typedef int s32;

typedef float f32;

typedef short s16;

/* Owner record passed to the xenoActor channel helpers: the actor pointer at +4, a 16-bit slot at +0xC. */
struct XenoChannelOwner {
    u8 pad_00[4];
    XenoActor *actor;
    u8 pad_08[4];
    s16 channelSlot;
};

void XenoActorSetBlendFrames(XenoActor *actor, f32 value);
void XenoActorRequestLocalBlend(XenoActor *actor);
void XenoActorSetModeInSlot(XenoActor *actor, u32 index, s32 slot);

/* Sets the channel value to 8, enables the channel and sets mode 0 in slot 0 of the owner's actor. */
void xenoActorActivateChannel(struct XenoChannelOwner *owner) {
    XenoActorSetBlendFrames(owner->actor, 8.0f);
    XenoActorRequestLocalBlend(owner->actor);
    XenoActorSetModeInSlot(owner->actor, 0, 0);
}

typedef struct SlotPose {
    u8 pad_00[0x14];
    f32 height;
    u8 pad_18[0x8];
    DoublewordAlignedVector4 origin;
} SlotPose;

typedef struct SlotBinding {
    u8 pad_00[4];
    SlotPose *pose;
} SlotBinding;

typedef union FloatBits {
    f32 asFloat;
    s32 asInt;
} FloatBits;

typedef struct ScriptMoveRecord {
    u16 talkFlags;
    u8 pad_02[6];
    u16 moveFlags;
    s16 lookAtTarget;
    u16 frameCount;
    u16 framesDone;
    Vector4 lookAtOffset;
    Vector4 moveTarget;
} ScriptMoveRecord;

typedef struct BindingFlagsView {
    union {
        u32 value;
        s32 signedValue;
    } flagBits;
    u8 pad_04[0x8];
    s16 slot;
} BindingFlagsView;

typedef struct ActorGroundBlock {
    u8 pad_00[0x30];
    f32 groundHeight;
} ActorGroundBlock;

typedef struct ActorModeBlock {
    u8 pad_00[0xC];
    u16 kind;
    s16 mode;
} ActorModeBlock;

typedef struct FieldAiWorkBlock {
    DoublewordAlignedVector4 position;
    Vector4 offset;
    u8 pad_20[0x20];
    f32 lengthScale;
    f32 deltaX;
    u8 pad_48[4];
    f32 deltaZ;
    f32 walkLimit;
    u8 pad_54[0x8];
    f32 stepLength;
    u8 pad_60[0x1C];
    ActorGroundBlock *groundBlock;
    ActorModeBlock *actorModeBlock;
    u8 pad_84[0x14];
    u8 *motionTable;
    SlotPose *pose;
    XenoActor *actor;
    Vector4 *direction;
    BindingFlagsView *binding;
    u8 pad_ac[4];
    s32 slotNumber;
    u8 pad_b4[4];
    ScriptMoveRecord *moveRecord;
    s16 slot;
} FieldAiWorkBlock;

struct FieldAiWorkBlock *fieldAiWorkBlockGet(void);
SlotBinding *slotBindingFetch(s32 slotNumber);
void XenoActorSetFocusTarget(XenoActor *actor, struct FieldAiWorkBlock *state);
f32 angleTurnTowardHeading(f32 x, f32 z, f32 angle, f32 extra);

typedef struct RgDispModelHeader {
    u8 pad_00[8];
    s32 flags;
} RgDispModelHeader;

f32 MMathCalcLength(Vector4 *vector);
f32 UnduCheck(Vector4 *position, Vector4 *direction, void *table);
void pathAgentSetGoal(s16 slot, XenoActor *actor, Vector4 *target, u32 flags, f32 scale);
f32 pathAgentRemainingLength(s16 slot);
void pathAgentSetScale(s16 slot, f32 scale);
RgDispModelHeader *RgDispModelFindByActor(XenoActor *actor);

// destination.xyz = minuend.xyz - subtrahend.xyz (VU0 vsub.xyz); destination.w is copied from the minuend.
static inline void actorSubXYZ(Vector4 *resultVector, Vector4 *minuendVector, Vector4 *subtrahendVector) {
    __asm__ __volatile__("lqc2 vf1, 0(%4)\n\tlqc2 vf2, 0(%5)\n\tvsub.xyz vf1, vf1, vf2\n\tsqc2 vf1, 0(%6)"
                         : "=m"(resultVector->x), "=m"(resultVector->y), "=m"(resultVector->z),
                           "=m"(resultVector->w)
                         : "r"(minuendVector), "r"(subtrahendVector), "r"(resultVector));
}

// destination.xyz = source.xyz * scaleFactor (VU0 vmulx.xyz with the scale in vf2.x); w is copied from the source.
static inline void actorScaleXYZ(Vector4 *resultVector, Vector4 *sourceVector, f32 scaleFactor) {
    __asm__ __volatile__(
        "lqc2 vf1, 0(%5)\n\tmfc1 $8, %6\n\tqmtc2 $8, vf2\n\tvmulx.xyz vf1, vf1, vf2x\n\tsqc2 vf1, 0(%4)"
        : "=m"(resultVector->x), "=m"(resultVector->y), "=m"(resultVector->z), "=m"(resultVector->w)
        : "r"(resultVector), "r"(sourceVector), "f"(scaleFactor)
        : "$8");
}

/* Script-control handler of a paused character (override handler of the slot): reads the scripted-move flags of its
   section 8 each frame. Flag 1 computes the look-at point, flags 2, 4 and 8 move the character one step toward the
   move target (straight, along a route, flat), flag 0x20 picks the standing, walking or running motion from the step
   length and flag 0x10 turns the body toward the step. */
void npcScriptedMoveUpdate(void) {
    struct FieldAiWorkBlock *work;
    ScriptMoveRecord *moveRecord;
    Vector4 *lookAtVector;
    RgDispModelHeader *dispModel;
    s32 didStep;
    s32 arrived;
    s32 motion;
    /* kept: pathValue carries both the step ratio and the ground height; one variable is shared. */
    f32 pathValue;
    f32 slotProgress;

    didStep = 0;
    arrived = 0;
    work = fieldAiWorkBlockGet();
    moveRecord = work->moveRecord;
    if (moveRecord->moveFlags & 1) {
        lookAtVector = &moveRecord->lookAtOffset;
        if (moveRecord->lookAtTarget == -1) {
            work->position.x = 0.0f;
            work->position.y = 0.0f;
            work->position.z = 0.0f;
        } else if (moveRecord->lookAtTarget == 1000) {
            work->position = work->pose->origin;
            work->position.y += work->pose->height;
        } else {
            work->position = slotBindingFetch(moveRecord->lookAtTarget)->pose->origin;
            work->position.y += slotBindingFetch(moveRecord->lookAtTarget)->pose->height;
        }
        work->position.w = 1.0f;
        work->position.x += lookAtVector->x;
        work->position.y += lookAtVector->y;
        work->position.z += lookAtVector->z;
        if (!(work->binding->flagBits.value & 0x2000000)) {
            XenoActorSetFocusTarget(work->actor, work);
        }
    }
    work->stepLength = 0.0f;
    if (moveRecord->moveFlags & 2) {
        Vector4 *moveTarget = &moveRecord->moveTarget;

        if (moveRecord->framesDone < moveRecord->frameCount) {
            if (moveRecord->framesDone == moveRecord->frameCount - 1) {
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                arrived = 1;
            } else {
                pathValue = 1.0f / (f32) (moveRecord->frameCount - moveRecord->framesDone);
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                actorScaleXYZ(&work->offset, &work->offset, pathValue);
                work->stepLength = MMathCalcLength(&work->offset);
            }
            pathValue = UnduCheck(&work->actor->position, &work->offset, work->actor->collision);
            if (pathValue != -1000.0f) {
                work->groundBlock->groundHeight = pathValue;
            }
            didStep = 1;
            moveRecord->framesDone++;
        }
    } else if (moveRecord->moveFlags & 4) {
        Vector4 *moveTarget = &moveRecord->moveTarget;

        if (moveRecord->framesDone == 0) {
            pathAgentSetGoal(work->binding->slot, work->actor, moveTarget, 0x10000011, 0.001f);
            pathAgentSetScale(work->binding->slot, 0.2f);
            moveRecord->framesDone++;
        } else if (moveRecord->framesDone <= moveRecord->frameCount) {
            slotProgress = pathAgentRemainingLength(work->binding->slot);
            pathValue = 1.0f / (f32) (moveRecord->frameCount - moveRecord->framesDone + 1);
            if (moveRecord->framesDone == moveRecord->frameCount) {
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
            } else {
                f32 stepLength = slotProgress * pathValue;
                work->stepLength = stepLength;
                actorScaleXYZ(&work->offset, work->direction, stepLength);
            }
            pathValue = UnduCheck(&work->actor->position, &work->offset, work->actor->collision);
            if (pathValue != -1000.0f) {
                work->groundBlock->groundHeight = pathValue;
            }
            if (moveRecord->framesDone == moveRecord->frameCount) {
                pathAgentSetGoal(work->binding->slot, work->actor, 0, 0x1021, 0.0f);
                arrived = 1;
            }
            didStep = 1;
            moveRecord->framesDone++;
        }
    } else if (moveRecord->moveFlags & 8) {
        Vector4 *moveTarget = &moveRecord->moveTarget;

        if (moveRecord->framesDone < moveRecord->frameCount) {
            if (moveRecord->framesDone == moveRecord->frameCount - 1) {
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                arrived = 1;
            } else {
                f32 stepScale = 1.0f / (f32) (moveRecord->frameCount - moveRecord->framesDone);
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                actorScaleXYZ(&work->offset, &work->offset, stepScale);
                work->stepLength = MMathCalcLength(&work->offset);
            }
            Vu0SefAddVectorXYZ(&work->actor->position, &work->actor->position, &work->offset);
            ((FloatBits *) &work->offset.y)->asFloat = 0.0f;
            didStep = 1;
            moveRecord->framesDone++;
        }
    } else {
        pathValue = UnduCheck(&work->actor->position, 0, work->actor->collision);
        if (pathValue != -1000.0f) {
            work->groundBlock->groundHeight = pathValue;
        }
    }
    if (moveRecord->moveFlags & 0x20) {
        dispModel = RgDispModelFindByActor(work->actor);
        if (work->binding->flagBits.value & 0x4000000) {
            work->walkLimit = 0.2f;
        } else {
            work->walkLimit = 0.06f;
        }
        if (work->stepLength <= 0.002f) {
            if (dispModel != 0) {
                dispModel->flags &= ~0x10000;
            }
            motion = work->motionTable[24];
            XenoActorSetMotion(work->actor, 10.0f, motion);
        } else if ((work->stepLength <= work->walkLimit || (moveRecord->moveFlags & 0x40)) &&
                   !(moveRecord->moveFlags & 0x80)) {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            motion = work->motionTable[25];
            XenoActorSetMotion(work->actor, 10.0f, motion);
        } else {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            XenoActorSetMotion(work->actor, 10.0f, work->motionTable[26]);
        }
        if (arrived) {
            moveRecord->moveFlags &= ~0x20;
        }
    }
    if (moveRecord->moveFlags & 0x10) {
        if (didStep) {
            work->actor->rotation.y =
                angleTurnTowardHeading(work->offset.x, work->offset.z, work->actor->rotation.y, 0.23f);
        }
    }
}

void pathAgentRequestReplan(s16 slot);

/* Clears bits 0 and 1 of the actor's resetFlags, sets the channel value to 10 and requests a new path for the owner's
   channel slot (pathAgentRequestReplan). */
void xenoActorClearResetFlags(struct XenoChannelOwner *owner) {
    s32 remainingResetFlags;
    XenoActor *actor;

    actor = owner->actor;
    remainingResetFlags = actor->resetFlags & ~3;
    actor->resetFlags = remainingResetFlags;
    XenoActorSetBlendFrames(actor, 10.0f);
    pathAgentRequestReplan(owner->channelSlot);
}

void *RgDispModelFindByKey(s32 dispModelIndex);
void mapUnitFollowGround(void *model, f32 height);
u8 *playerMotionTableGet(void);

/* The same handler for the player under script control: it reads the player's look and move block and the player's
   motion table (playerMotionTableGet()) and has no slot target in its look-at part. */
void playerScriptedMoveUpdate(void) {
    struct FieldAiWorkBlock *work;
    ScriptMoveRecord *moveRecord;
    Vector4 *lookAtVector;
    RgDispModelHeader *dispModel;
    u8 *sceneBytes;
    s32 didStep;
    s32 arrived;
    s32 motion;
    /* kept: pathValue carries both the step ratio and the ground height; one variable is shared. */
    f32 pathValue;
    f32 ratio;
    f32 slotProgress;

    didStep = 0;
    arrived = 0;
    work = fieldAiWorkBlockGet();
    moveRecord = work->moveRecord;
    if (moveRecord->moveFlags & 1) {
        lookAtVector = &moveRecord->lookAtOffset;
        if (moveRecord->lookAtTarget == -1 || moveRecord->lookAtTarget == 1000) {
            work->position.x = 0.0f;
            work->position.y = 0.0f;
            work->position.z = 0.0f;
        } else {
            work->position = slotBindingFetch(moveRecord->lookAtTarget)->pose->origin;
            work->position.y += slotBindingFetch(moveRecord->lookAtTarget)->pose->height;
        }
        work->position.w = 1.0f;
        work->position.x += lookAtVector->x;
        work->position.y += lookAtVector->y;
        work->position.z += lookAtVector->z;
        XenoActorSetFocusTarget(work->actor, work);
    }
    work->stepLength = 0.0f;
    if (moveRecord->moveFlags & 2) {
        Vector4 *moveTarget = &moveRecord->moveTarget;

        if (moveRecord->framesDone < moveRecord->frameCount) {
            if (moveRecord->framesDone == moveRecord->frameCount - 1) {
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                arrived = 1;
            } else {
                pathValue = 1.0f / (f32) (moveRecord->frameCount - moveRecord->framesDone);
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                actorScaleXYZ(&work->offset, &work->offset, pathValue);
                work->stepLength = MMathCalcLength(&work->offset);
            }
            pathValue = UnduCheck(&work->actor->position, &work->offset, work->actor->collision);
            if (pathValue != -1000.0f) {
                mapUnitFollowGround(RgDispModelFindByKey(0), pathValue);
            }
            didStep = 1;
            moveRecord->framesDone++;
        }
    } else if (moveRecord->moveFlags & 4) {
        Vector4 *moveTarget = &moveRecord->moveTarget;

        if (moveRecord->framesDone == 0) {
            pathAgentSetGoal(work->slot, work->actor, moveTarget, 0x10000011, 0.001f);
            pathAgentSetScale(work->slot, 0.2f);
            moveRecord->framesDone++;
        } else if (moveRecord->framesDone <= moveRecord->frameCount) {
            slotProgress = pathAgentRemainingLength(work->slot);
            ratio = 1.0f / (f32) (moveRecord->frameCount - moveRecord->framesDone + 1);
            if (moveRecord->framesDone == moveRecord->frameCount) {
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
            } else {
                f32 stepLength = slotProgress * ratio;
                work->stepLength = stepLength;
                actorScaleXYZ(&work->offset, work->direction, stepLength);
            }
            UnduCheck(&work->actor->position, &work->offset, work->actor->collision);
            if (moveRecord->framesDone == moveRecord->frameCount) {
                pathAgentSetGoal(work->slot, work->actor, 0, 0x1021, 0.0f);
                arrived = 1;
            }
            didStep = 1;
            moveRecord->framesDone++;
        }
    } else if (moveRecord->moveFlags & 8) {
        Vector4 *moveTarget = &moveRecord->moveTarget;

        if (moveRecord->framesDone < moveRecord->frameCount) {
            if (moveRecord->framesDone == moveRecord->frameCount - 1) {
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                arrived = 1;
            } else {
                f32 stepScale = 1.0f / (f32) (moveRecord->frameCount - moveRecord->framesDone);
                actorSubXYZ(&work->offset, moveTarget, &work->actor->position);
                actorScaleXYZ(&work->offset, &work->offset, stepScale);
                work->stepLength = MMathCalcLength(&work->offset);
            }
            Vu0SefAddVectorXYZ(&work->actor->position, &work->actor->position, &work->offset);
            ((FloatBits *) &work->offset.y)->asFloat = 0.0f;
            didStep = 1;
            moveRecord->framesDone++;
        }
    } else {
        UnduCheck(&work->actor->position, 0, work->actor->collision);
    }
    if (moveRecord->moveFlags & 0x20) {
        sceneBytes = playerMotionTableGet();
        dispModel = RgDispModelFindByActor(work->actor);
        if (moveRecord->moveFlags & 0x100) {
            work->walkLimit = 0.2f;
        } else {
            work->walkLimit = 0.07f;
        }
        if (work->stepLength <= 0.002f) {
            if (dispModel != 0) {
                dispModel->flags &= ~0x10000;
            }
            motion = sceneBytes[0];
            XenoActorSetMotion(work->actor, 10.0f, motion);
        } else if ((work->stepLength <= work->walkLimit || (moveRecord->moveFlags & 0x40)) &&
                   !(moveRecord->moveFlags & 0x80)) {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            motion = sceneBytes[1];
            XenoActorSetMotion(work->actor, 10.0f, motion);
        } else {
            if (dispModel != 0) {
                dispModel->flags |= 0x10000;
            }
            XenoActorSetMotion(work->actor, 10.0f, sceneBytes[2]);
        }
        if (arrived) {
            moveRecord->moveFlags &= ~0x20;
        }
    }
    if (moveRecord->moveFlags & 0x10) {
        if (didStep) {
            work->actor->rotation.y =
                angleTurnTowardHeading(work->offset.x, work->offset.z, work->actor->rotation.y, 0.23f);
        }
    }
}

s16 *slotSectionGet(s32 index, s32 kind, s32 slot);

/* Writes the low 16 bits of unmaskedValue as the talk flags of the slot (section 8, enepc.talkAlgoType) and returns 1. */
s32 npcSetTalkFlags(s32 entryNumber, s32 unmaskedValue) {
    s32 storedHalfword;

    storedHalfword = unmaskedValue & 0xFFFF;
    *slotSectionGet(entryNumber, 0, 8) = storedHalfword;
    return 1;
}

typedef struct TalkBlock {
    u16 talkFlags;   /* +0x00 */
    u16 partner; /* +0x02, 1000 selects the actor's own binding */
    u16 phase;       /* +0x04 */
    s16 countdown;   /* +0x06 */
} TalkBlock;

typedef struct SlotMotionState {
    unsigned char unmodeled_00[0xC];
    u16 mode;     /* +0x0C, 32 selects the copy path */
    u16 modeWord; /* +0x0E */
    unsigned char unmodeled_10[0x50 - 0x10];
    union {
        f32 f;
        s32 i;
    } savedValue; /* +0x50 */
} SlotMotionState;

typedef struct TalkMotionBytes {
    unsigned char unmodeled_00[0x18];
    u8 idleMotion; /* +0x18 */
    unsigned char unmodeled_19[0x1B - 0x19];
    u8 talkMotion; /* +0x1B */
    unsigned char unmodeled_1C[0x1D - 0x1C];
    u8 greetingMotion; /* +0x1D */
} TalkMotionBytes;

typedef struct TalkActorView {
    unsigned char unmodeled_00[0x54];
    union {
        f32 f;
        s32 i;
    } posY; /* +0x54 */
} TalkActorView;

typedef struct PartnerPose PartnerPose;

typedef struct TalkWorkBlock {
    f32 posX; /* +0x00 */
    union {
        f32 f;
        s32 i;
    } posY;   /* +0x04 */
    f32 posZ; /* +0x08 */
    unsigned char unmodeled_0C[0x58 - 0x0C];
    f32 blendValue; /* +0x58 */
    unsigned char unmodeled_5C[0x80 - 0x5C];
    SlotMotionState *motionState; /* +0x80 */
    unsigned char unmodeled_84[0x98 - 0x84];
    TalkMotionBytes *motionTable;  /* +0x98 */
    PartnerPose *ownPose; /* +0x9C */
    TalkActorView *actor;  /* +0xA0 */
    unsigned char unmodeled_A4[0xA8 - 0xA4];
    s32 *flagWordPtr; /* +0xA8 */
    unsigned char unmodeled_AC[0xB8 - 0xAC];
    TalkBlock *talkBlock; /* +0xB8 */
} TalkWorkBlock;

typedef struct SlotBindingCell {
    unsigned char unmodeled_00[0x4];
    PartnerPose *pose; /* +0x04 */
} SlotBindingCell;

struct PartnerPose {
    unsigned char unmodeled_00[0x14];
    f32 offsetY; /* +0x14 */
    unsigned char unmodeled_18[0x20 - 0x18];
    DoublewordAlignedVector4 pivot; /* +0x20 */
};

/* Talk handler of a character (override handler of the slot), run each frame from the talk flags of section 8: the
   one-shot start (flag 4), the greeting with its countdown (flag 0x10), the talk or idle motion (flag 1 or 0), turning
   toward the partner (flag 2) and looking at the partner's head (flag 8). */
void npcTalkUpdate(s32 actorHandle) {
    TalkWorkBlock *actorState;
    TalkBlock *talkBlock;
    PartnerPose *partnerPose;
    TalkActorView *actor;
    s16 countdown;

    actorState = (TalkWorkBlock *) fieldAiWorkBlockGet();
    talkBlock = actorState->talkBlock;
    if (talkBlock->partner == 1000) {
        partnerPose = actorState->ownPose;
    } else {
        partnerPose =
            ((SlotBindingCell *) slotBindingFetch(talkBlock->partner))->pose;
    }
    if ((talkBlock->talkFlags & 4) != 0 && talkBlock->phase == 0) {
        if (actorState->motionState->mode == 32) {
            actorState->motionState->savedValue.f = actorState->actor->posY.f;
            actorState->motionState->modeWord = 7;
        }
        talkBlock->phase = 1;
    }
    if ((talkBlock->talkFlags & 0x10) != 0) {
        countdown = talkBlock->countdown;
        if (countdown >= 0) {
            if (countdown == 0) {
                talkBlock->countdown = actorMotionLength((struct ActorMotionView *) actorState->actor, actorState->motionTable->greetingMotion) - 1;
                XenoActorSetMotion(
                    actorState->actor, actorMotionBlendTime((struct ActorMotionView *) actorState->actor, actorState->motionTable->greetingMotion),
                    actorState->motionTable->greetingMotion);
            } else {
                talkBlock->countdown--;
                if (talkBlock->countdown <= 0) {
                    talkBlock->countdown = -1;
                }
            }
            return;
        }
    }
    if ((talkBlock->talkFlags & 1) != 0) {
        XenoActorSetMotion(actorState->actor, 10.0f, actorState->motionTable->talkMotion);
    } else {
        XenoActorSetMotion(actorState->actor, 10.0f, actorState->motionTable->idleMotion);
    }
    if ((talkBlock->talkFlags & 2) != 0) {
        actorState->blendValue = 0.1f;
        actor = actorState->actor;
        Vu0SubVectorXYZ12(actorState, &partnerPose->pivot, (u8 *) actor + 32);
        actorState->actor->posY.f =
            angleTurnTowardHeading(actorState->posX, actorState->posZ, actor->posY.f, actorState->blendValue);
    }
    if ((talkBlock->talkFlags & 8) != 0) {
        *(DoublewordAlignedVector4 *) actorState = partnerPose->pivot;
        actorState->posY.f += partnerPose->offsetY;
        if ((*actorState->flagWordPtr & 0x2000000) == 0) {
            XenoActorSetFocusTarget(actorState->actor, actorState);
        }
    }
}

typedef struct ReactionRuleList {
    u8 pad_00[0x10];
    f32 radiusSquared;
    u8 pad_14[0x13];
    u8 motions[5];
    u8 slots[5];
    u8 count;
} ReactionRuleList;

float MMathCalcDistSquared(const Vector4 *fromPoint, const Vector4 *toPoint);
f32 xglSin(f32 angle);
f32 xglCos(f32 angle);
s32 xzDotWithinLimit(Vector4 *firstDirection, Vector4 *secondDirection, f32 walkLimit);
void slotDisarm(s32 slotNumber);

/* Reaction-rule handler (section 6 rules, action 2): plays the motion of the first rule whose slot is within range,
   looks at that slot and turns toward it. The character never chases; it stops and watches. When no rule matches any
   more, the handler disarms itself. */
void npcReactionRuleUpdate(void) {
    struct FieldAiWorkBlock *work;
    ReactionRuleList *ruleList;
    SlotPose *pose;
    s32 i;
    s32 motion;
    s32 slotId;
    s32 ruleCount;

    work = fieldAiWorkBlockGet();
    ruleList = (ReactionRuleList *) slotSectionGet(work->slotNumber, 0, 6);
    ruleCount = ruleList->count;
    for (i = 0; i < ruleCount; i++) {
        slotId = ruleList->slots[i];
        if (slotId == 0) {
            pose = work->pose;
        } else {
            pose = slotBindingFetch(slotId)->pose;
        }
        if (MMathCalcDistSquared(&pose->origin, &work->actor->position) < ruleList->radiusSquared) {
            motion = ruleList->motions[i];
            if (motion == 255) {
                motion = work->motionTable[24];
                XenoActorSetMotion(work->actor, 10.0f, motion);
            } else if (motion >= 50) {
                XenoActorSetMotion(work->actor, 10.0f, motion);
            } else {
                s32 sceneIndex = motion + 24;

                XenoActorSetMotion(work->actor, 10.0f, work->motionTable[sceneIndex]);
            }
            work->position = pose->origin;
            work->position.y += pose->height;
            if (!(work->binding->flagBits.value & 0x2000000)) {
                XenoActorSetFocusTarget(work->actor, work);
            }
            work->deltaX = pose->origin.x - work->actor->position.x;
            work->deltaZ = pose->origin.z - work->actor->position.z;
            work->lengthScale = work->deltaX * work->deltaX + work->deltaZ * work->deltaZ;
            work->lengthScale = 1.0f / __builtin_sqrtf(work->lengthScale);
            work->position.x = work->deltaX * work->lengthScale;
            work->position.z = work->deltaZ * work->lengthScale;
            work->offset.x = xglSin(work->actor->rotation.y);
            work->offset.z = xglCos(work->actor->rotation.y);
            if (!xzDotWithinLimit(&work->offset, &work->position, xglCos(1.0471976f) + 1.0f)) {
                actorSubXYZ(&work->position, &pose->origin, &work->actor->position);
                work->actor->rotation.y =
                    angleTurnTowardHeading(work->position.x, work->position.z, work->actor->rotation.y, 0.1f);
            }
            return;
        }
    }
    if (work->moveRecord->talkFlags & 4) {
        if (work->actorModeBlock->kind == 32) {
            work->actorModeBlock->mode = 7;
        }
    }
    slotDisarm(work->slotNumber);
    /* kept: the trailing i = ruleCount decides the emitted order; removing it is NOTSTRICT. */
    i = ruleCount;
}

/* Sets bits 0 and 1 of the actor's resetFlags and sets the channel value to 0. */
void xenoActorSetResetFlags(struct XenoChannelOwner *owner) {
    s32 combinedResetFlags;
    XenoActor *actor;

    actor = owner->actor;
    combinedResetFlags = actor->resetFlags | 3;
    actor->resetFlags = combinedResetFlags;
    XenoActorSetBlendFrames(actor, 0.0f);
}

typedef struct ActorSlotState {
    unsigned char unmodeled_00[0x90];
    void *slotRecord; /* +0x90 */
    unsigned char unmodeled_94[0xB0 - 0x94];
    s32 slotNumber; /* +0xB0 */
} ActorSlotState;

typedef struct SlotRecordVector {
    unsigned char unmodeled_00[0x10];
    f32 vector[3]; /* +0x10 */
} SlotRecordVector;

/* Clears the three-float vector of the slot record that slotSectionGet(slot, 0, 1) returns. */
void slotRecordClearVector(void) {
    ActorSlotState *actorSlotState;
    SlotRecordVector *slotVector;
    f32 zeroVector;

    actorSlotState = (ActorSlotState *) fieldAiWorkBlockGet();
    actorSlotState->slotRecord = slotSectionGet(actorSlotState->slotNumber, 0, 1);
    slotVector = actorSlotState->slotRecord;
    zeroVector = 0.0f;
    slotVector->vector[2] = zeroVector;
    slotVector->vector[1] = zeroVector;
    slotVector->vector[0] = zeroVector;
}

/* View of an actor: the reset flags word at +0x4EC. */
typedef struct ActorFlagsView {
    unsigned char unk_0000[0x4EC];
    s32 resetFlags;
} ActorFlagsView;

/* Object whose word at +0x04 is the actor pointer. */
typedef struct EnepcObject {
    unsigned char unk_00[0x4];
    struct ActorFlagsView *actor;
} EnepcObject;

/* Clears bits 0 and 1 of the actor's reset flags. */
void sbNativeActorClearResetFlags(EnepcObject *enepcObject) {
    ActorFlagsView *actor;

    actor = enepcObject->actor;
    actor->resetFlags &= ~3;
}

s32 VM_PLUGIN_CNT_GET(s32 index);
s32 vmArgGet(s32 vm, s32 argIndex);
s32 rgDispModelGetActorId(s32 argument);
s32 slotFindActorBinding(s32 actorId);
void sbSlotJumpRequest(s32 index, s32 mode);

typedef struct DispModelView {
    s32 modelFlags; /* +0x00 */
    unsigned char unmodeled_04[0x08 - 0x04];
    u16 sceneFlags; /* +0x08 */
    unsigned char unmodeled_0A[0x10 - 0x0A];
    s32 modelKind; /* +0x10 */
} DispModelView;

s32 slotSetBehaviour(s32 slotNumber, s32 first, s32 second, s32 mode);
void slotSetValueSelector(s32 value, s32 which);
void slotApplyPendingFlags(s32 stream);

/* Script native setAlgoType(modelKey, behaviourType, radiusPercent): gives the character a behaviour type and a territory
   radius; a failed lookup or a refused type sends jump request 2. */
s32 enepcSetAlgoType(s32 vm) {
    s32 modelKey;
    s32 behaviourType;
    s32 radiusPercent;
    s32 actorId;
    s32 instanceSlot;
    s32 emitFlags;
    DispModelView *dispModel;

    if (VM_PLUGIN_CNT_GET(vm) != 3) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    behaviourType = vmArgGet(vm, 2);
    radiusPercent = vmArgGet(vm, 3);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1) {
            dispModel = (DispModelView *) RgDispModelFindByKey(modelKey);
            emitFlags = (dispModel->modelKind == 4);
            emitFlags = (dispModel->modelFlags & 0x100) ? (emitFlags | 2) : emitFlags;
            if (slotSetBehaviour(instanceSlot, behaviourType, radiusPercent, emitFlags) == 0) {
                sbSlotJumpRequest(vm, 2);
                return 0;
            }
            slotSetValueSelector(instanceSlot, 0);
            slotApplyPendingFlags(instanceSlot);
        } else {
            sbSlotJumpRequest(vm, 2);
            return 0;
        }
    }
    return 1;
}

s32 vmArgTagGet(s32 vm, s32 index);

/* Script native setParams(modelKey, kind, ...): sets one group of behaviour parameters with the values and tags that
   follow; an argument-count mismatch sends jump request 2. */
s32 enepcSetParams(s32 vm) {
    s32 modelKey;
    s32 kind;
    s32 actorId;
    s32 instanceSlot;
    u32 expectedArgCount;
    s32 paramValues[8];
    s32 paramTags[8];
    u32 vmArgNumber;
    u32 setupArgByteOffset;

    if (VM_PLUGIN_CNT_GET(vm) >= 2) {
        modelKey = vmArgGet(vm, 1);
        kind = vmArgGet(vm, 2);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId != 0) {
            instanceSlot = slotFindActorBinding(actorId);
            if (instanceSlot != -1) {
                expectedArgCount = slotBehaviourParamsArgCount(instanceSlot, kind);
                if (VM_PLUGIN_CNT_GET(vm) == expectedArgCount) {
                    vmArgNumber = 3;
                    if (expectedArgCount >= vmArgNumber) {
                        setupArgByteOffset = 0;
                        for (; vmArgNumber <= expectedArgCount; vmArgNumber++) {
                            *(s32 *) ((u8 *) paramValues + setupArgByteOffset) = vmArgGet(vm, vmArgNumber);
                            *(s32 *) ((u8 *) paramTags + setupArgByteOffset) = vmArgTagGet(vm, vmArgNumber);
                            setupArgByteOffset += 4;
                        }
                    }
                    if (slotSetBehaviourParams(instanceSlot, kind, paramValues, paramTags) != 0) {
                        return 1;
                    }
                }
            }
        } else {
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
}


/* Script native talkAlgoType(modelKey, value): writes the 16-bit talk flags of the character's section 8. */
s32 enepcTalkAlgoType(s32 vm) {
    s32 modelKey;
    u16 halfwordValue;
    s32 actorId;
    s32 instanceSlot;

    if (VM_PLUGIN_CNT_GET(vm) != 2) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    halfwordValue = vmArgGet(vm, 2);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1) {
            npcSetTalkFlags(instanceSlot, halfwordValue);
        } else {
            sbSlotJumpRequest(vm, 2);
            return 0;
        }
    }
    return 1;
}

void slotArmTalkHandler(s32 turnTarget);
void rgDispModelSetTurnToward(s32 turnFlag, s32 argument);

/* Script native talkStart(modelKey): arms the talk handler of the character and turns the player toward it. */
s32 enepcTalkStart(s32 vm) {
    s32 jumpCode;
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;

    if (VM_PLUGIN_CNT_GET(vm) != 1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        jumpCode = 2;
        if (instanceSlot != -1) {
            slotArmTalkHandler(instanceSlot);
            rgDispModelSetTurnToward(1, modelKey);
        } else {
            sbSlotJumpRequest(vm, jumpCode);
            return 0;
        }
    }
    return 1;
}

void slotDisarmTalkHandler(s32 slotNumber);

/* Script native talkEnd(modelKey): disarms the talk handler of the character and ends the player's turn toward it. */
s32 enepcTalkEnd(s32 vm) {
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;

    if (VM_PLUGIN_CNT_GET(vm) != 1) {
        sbSlotJumpRequest(vm, 2);
        return 0;
    }
    modelKey = vmArgGet(vm, 1);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1) {
            slotDisarmTalkHandler(instanceSlot);
            rgDispModelSetTurnToward(0, modelKey);
        } else {
            sbSlotJumpRequest(vm, 2);
            return 0;
        }
    }
    return 1;
}

typedef struct RgDispModelRecord {
    s32 modelFlags;                        /* +0x00 */
    unsigned char unmodeled_04[0x8 - 0x4]; /* +0x04 */
    unsigned short stateHalf;              /* +0x08 */
} RgDispModelRecord;

void slotBeginScriptControl(s32 actorSlot);
void playerScriptControlBegin(void);
RgDispModelRecord *playerLookBlockGet(void);

/* Script native pause(thread, modelKey): puts the character under script control, or the player when the key is 0. */
s32 enepcPause(SbThread *thread) {
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    RgDispModelRecord *dispModel;
    if (VM_PLUGIN_CNT_GET(thread) == 1) {
        modelKey = vmArgGet(thread, 1);
        if (modelKey != 0) {
            actorId = rgDispModelGetActorId(modelKey);
            if (actorId != 0) {
                instanceSlot = slotFindActorBinding(actorId);
                if (instanceSlot != -1) {
                    slotBeginScriptControl(instanceSlot);
                    return 1;
                }
            } else {
                return 1;
            }
        } else {
            goto motionTable;
        }
    }
    sbSlotJumpRequest(thread, 2);
    return 0;
motionTable:
    playerScriptControlBegin();
    dispModel = (RgDispModelRecord *) RgDispModelFindByKey(0);
    dispModel->modelFlags |= 0x80000;
    if (dispModel->modelFlags & 0x100) {
        ((RgDispModelRecord *) playerLookBlockGet())->stateHalf |= 0x100;
    }
    return 1;
}

void slotEndScriptControl(s32 instanceSlot);
s32 playerActorGet(void);
void tiMRStateSetPosition(void *motionState, float position);
void playerScriptControlEnd(void);

/* Script native action(vm, modelKey): gives the character back to its behaviour (clears the 0x10000 flag of its model);
   key 0 does the same for the player. */
s32 enepcAction(s32 vm) {
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 *dispModelWords;

    if (VM_PLUGIN_CNT_GET(vm) == 1) {
        modelKey = vmArgGet(vm, 1);
        if (modelKey == 0) {
            goto no_model;
        }
        dispModelWords = RgDispModelFindByKey(modelKey);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId != 0) {
            instanceSlot = slotFindActorBinding(actorId);
            if (instanceSlot != -1) {
                slotEndScriptControl(instanceSlot);
                if (dispModelWords != 0) {
                    dispModelWords[2] &= 0xfffeffff;
                }
                return 1;
            }
        } else {
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
no_model: {
    s32 *defaultModelWords;
    s32 sceneWord;

    defaultModelWords = RgDispModelFindByKey(0);
    sceneWord = playerActorGet();
    if (defaultModelWords != 0) {
        defaultModelWords[2] &= 0xfffeffff;
        defaultModelWords[0] &= 0xfff7ffff;
    }
    if (sceneWord != 0) {
        *(s32 *) (sceneWord + 1260) &= 0xfffffffd;
        tiMRStateSetPosition((void *) (sceneWord + 1392), 0.0f);
        *(float *) (sceneWord + 1396) = 1.0f;
    }
    playerScriptControlEnd();
    return 1;
}
}

void actorApplyMotionRequest(s32 record, s32 instance, s32 *spec);

/* Script native motion(vm, ...): six arguments; plays a motion on the character or the player and clears 0x20 of the
   scripted-move flags at +8 of section 8. */
s32 enepcMotion(s32 vm) {
    s32 spec[5];
    s32 modelKey;
    s32 *dispModelWords;
    s32 instanceSlot;
    s32 *binding;
    s16 *moveBlock;

    if (VM_PLUGIN_CNT_GET(vm) == 6) {
        modelKey = vmArgGet(vm, 1);
        dispModelWords = RgDispModelFindByKey(modelKey);
        if (dispModelWords[9] != 0 || modelKey == 0) {
            instanceSlot = slotFindActorBinding(dispModelWords[9]);
            if (instanceSlot == -1 && modelKey != 0) {
                return 1;
            }
            spec[0] = vmArgGet(vm, 2);
            if (vmArgTagGet(vm, 3) != 0) {
                spec[1] = vmArgGet(vm, 3);
            } else {
                spec[1] = 100;
            }
            if (vmArgTagGet(vm, 4) != 0) {
                spec[2] = vmArgGet(vm, 4) + 1;
            } else {
                spec[2] = 0;
            }
            if (vmArgTagGet(vm, 5) != 0) {
                spec[3] = vmArgGet(vm, 5) + 1;
            } else {
                spec[3] = 0;
            }
            spec[4] = vmArgGet(vm, 6);
            if (modelKey == 0) {
                actorApplyMotionRequest(playerActorGet(), playerMotionTableGet(), spec);
                moveBlock = (s16 *) playerLookBlockGet();
            } else {
                binding = (s32 *) slotBindingFetch(instanceSlot);
                actorApplyMotionRequest(binding[1], (s32) slotSectionGet(instanceSlot, 0, 2) + 24, spec);
                moveBlock = slotSectionGet(instanceSlot, 0, 8);
            }
            *(u16 *) ((u8 *) moveBlock + 8) &= 0xffdf;
            goto request_done;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
request_done:
    return 1;
}

void npcScriptMoveFromSpec(s32 drawState, s32 *spec);

/* Script native lookat(vm, ...): five arguments; writes the look-at target and offset into section 8 of the character or
   of the player. */
s32 enepcLookAt(s32 vm) {
    s32 spec[5];
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 moveBlock;

    if (VM_PLUGIN_CNT_GET(vm) == 5) {
        modelKey = vmArgGet(vm, 1);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId == 0) {
            goto request_granted;
        }
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1 || modelKey == 0) {
            spec[0] = 0;
            if (vmArgTagGet(vm, 2) != 0) {
                spec[1] = vmArgGet(vm, 2);
            } else {
                spec[1] = -1;
            }
            spec[2] = vmArgGet(vm, 3);
            spec[3] = vmArgGet(vm, 4);
            spec[4] = vmArgGet(vm, 5);
            if (modelKey == 0) {
                moveBlock = playerLookBlockGet();
            } else {
                moveBlock = (s32) slotSectionGet(instanceSlot, 0, 8);
            }
            npcScriptMoveFromSpec(moveBlock, spec);
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
request_granted:
    return 1;
}

union FloatWordView {
    float f;
    s32 w;
};


/* Script native move(vm, ...): eight arguments; writes the move target and frame count into section 8 of the character or
   of the player; the first three floats default to the current vector at +0, +4 and +8, scaled by 100. */
s32 enepcMove(s32 vm) {
    s32 spec[8];
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 vectorAddress;
    s32 moveBlock;

    if (VM_PLUGIN_CNT_GET(vm) == 8) {
        modelKey = vmArgGet(vm, 1);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId == 0) {
            goto request_done;
        }
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot != -1 || modelKey == 0) {
            if (modelKey == 0) {
                vectorAddress = playerActorGet() + 32;
            } else {
                vectorAddress = actorId + 32;
            }
            spec[0] = 1;
            if (vmArgTagGet(vm, 2) != 0) {
                spec[1] = vmArgGet(vm, 2);
            } else {
                spec[1] = (s32) (((union FloatWordView *) (vectorAddress + 0))->f * 100.0f);
            }
            if (vmArgTagGet(vm, 3) != 0) {
                spec[2] = vmArgGet(vm, 3);
            } else {
                spec[2] = (s32) (((union FloatWordView *) (vectorAddress + 4))->f * 100.0f);
            }
            if (vmArgTagGet(vm, 4) != 0) {
                spec[3] = vmArgGet(vm, 4);
            } else {
                spec[3] = (s32) (((union FloatWordView *) (vectorAddress + 8))->f * 100.0f);
            }
            spec[4] = vmArgGet(vm, 5);
            spec[5] = vmArgGet(vm, 6);
            spec[6] = vmArgGet(vm, 7);
            spec[7] = vmArgGet(vm, 8);
            if (modelKey == 0) {
                moveBlock = playerLookBlockGet();
            } else {
                moveBlock = (s32) slotSectionGet(instanceSlot, 0, 8);
            }
            npcScriptMoveFromSpec(moveBlock, spec);
            goto request_done;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
request_done:
    return 1;
}

typedef struct ActorPayloadWords {
    s32 baseOffset;    /* +0x00 */
    s32 sectionOffset; /* +0x04 */
} ActorPayloadWords;

s32 poolBlockFindByTag(s32 unit, s32 channel, s32 command, s32 timeout);
s32 xcLocatePayload(ActorPayloadWords **out, s32 handle);

/* Script native ExMotion(thread, modelKey, payloadKey): stores the address of the first section of a loaded resource as
   the extra motion set of the actor (word +0x518). */
s32 enepcExMotion(SbThread *thread) {
    ActorPayloadWords *payloadRoot;
    ActorPayloadWords *sectionView;
    s32 modelKey;
    s32 payloadKey;
    s32 actorId;
    s32 instanceSlot;
    s32 payloadId;
    s32 storedValue;

    if (VM_PLUGIN_CNT_GET(thread) != 2) {
        goto tail;
    }
    modelKey = vmArgGet(thread, 1);
    payloadKey = vmArgGet(thread, 2);
    actorId = rgDispModelGetActorId(modelKey);
    if (actorId != 0) {
        instanceSlot = slotFindActorBinding(actorId);
        if (instanceSlot == -1 && modelKey != 0) {
            goto tail;
        }
        payloadId = poolBlockFindByTag(0, 0, payloadKey, -1);
        if (payloadId == 0) {
            goto ret;
        }
        xcLocatePayload(&payloadRoot, payloadId);
        sectionView = payloadRoot;
        if (modelKey == 0) {
            actorId = playerActorGet();
        }
        storedValue = sectionView->sectionOffset != 0 ? (s32) payloadRoot + sectionView->baseOffset : 0;
        *(s32 *) (actorId + 1304) = storedValue;
        goto ret;
    } else {
        return 1;
    }
tail:
    sbSlotJumpRequest(thread, 2);
    return 0;
ret:
    return 1;
}

struct VmSlotWordPair {
    s32 recordSlotNo;
    s32 updatedValue;
};

void actorSetMotionTableEntry(s32 playback, u8 *slotBytes, struct VmSlotWordPair *indexedByte);

/* Script native defaultMotion(vm, modelKey, entry, motion): changes one entry of the motion table of the character or
   of the player. */
s32 enepcDefaultMotion(s32 vm) {
    struct VmSlotWordPair editArgs;
    s16 *instanceWords;
    s32 modelKey;
    s32 actorId;
    s32 instanceSlot;
    s32 sceneWord;
    s32 sceneFlags;
    if (VM_PLUGIN_CNT_GET(vm) == 3) {
        modelKey = vmArgGet(vm, 1);
        actorId = rgDispModelGetActorId(modelKey);
        if (actorId != 0) {
            instanceSlot = slotFindActorBinding(actorId);
            if (instanceSlot != -1 || modelKey == 0) {
                editArgs.recordSlotNo = vmArgGet(vm, 2);
                editArgs.updatedValue = vmArgGet(vm, 3);
                if (modelKey == 0) {
                    sceneWord = playerActorGet();
                    sceneFlags = playerMotionTableGet();
                    actorSetMotionTableEntry(sceneWord, (u8 *) sceneFlags, &editArgs);
                } else {
                    instanceWords = slotSectionGet(instanceSlot, 0, 2);
                    actorSetMotionTableEntry(actorId, (u8 *) instanceWords + 0x18, &editArgs);
                }
                return 1;
            }
        } else {
            return 1;
        }
    }
    sbSlotJumpRequest(vm, 2);
    return 0;
}

extern struct SbNativeMethod enepcNativeTable[];

/* Registers the enepc native table under the module name enepc. */
void enepcRegisterNatives(void) {
    sbNativeOwnerAdd(enepcModuleName, enepcNativeTable);
}

struct SbNativeMethod enepcNativeTable[13] = {
    { enepcNameSetAlgoType, enepcSetAlgoType },
    { enepcNameSetParams, enepcSetParams },
    { enepcNameTalkAlgoType, enepcTalkAlgoType },
    { enepcNameTalkStart, enepcTalkStart },
    { enepcNameTalkEnd, enepcTalkEnd },
    { enepcNamePause, enepcPause },
    { enepcNameAction, enepcAction },
    { enepcNameMotion, enepcMotion },
    { enepcNameExMotion, enepcExMotion },
    { enepcNameDefaultMotion, enepcDefaultMotion },
    { enepcNameLookat, enepcLookAt },
    { enepcNameMove, enepcMove },
    { 0, 0 },
};
