/*
 * OV04 original TU 14: 0x00a9d408..0x00a9dd40 (8 functions)
 */
#include "common.h"
#include "main/sound_driver.h"
#include "ov04/board.h"
#include "ov04/voice.h"
#include "ov04/main_calls.h"
#include "main/gameLoopRuntime.h"
#include "ov04/options.h"
#include "ov04/minigame_main.h"

/* Stage groups: ten stages each, six groups. */
#define MAIN_STAGE_GROUP_COUNT 6

/* gVoiceStartCounts: 48 halfwords, indexed by voice - VOICE_START_COUNT_BASE. */
#define VOICE_START_COUNTS 48
#define VOICE_START_COUNT_LAST 47
#define VOICE_START_COUNT_BASE 0x40
#define VOICE_START_LIMIT 2              /* a voice starts at most twice */
#define VOICE_LIMITED_BANKS 4            /* banks 0 to 3 are counted */

/* The first voice of each bank: voice = BASE + track (banks 0 to 4). */
#define VOICE_BANK_BASE_0 0x3F
#define VOICE_BANK_BASE_1 0x4B
#define VOICE_BANK_BASE_2 0x5F
#define VOICE_BANK_BASE_3 0x65
#define VOICE_BANK_BASE_4 0x70

/* The first voice of each actor kind and cue group: voice = BASE + sound (0 to 3). */
#define VOICE_KIND_BASE_0 0xBF
#define VOICE_KIND_BASE_1 0xCF
#define VOICE_KIND_BASE_2 0xDF
#define VOICE_KIND_BASE_3 0xEF

/* gActorSoundStartCounts: one row of 11 halfwords for each of the 4 actor kinds. */
#define ACTOR_SOUND_ROWS 4
#define ACTOR_SOUND_COUNT 11
#define ACTOR_SOUND_LAST 10
#define ACTOR_SOUND_CHANNELS 2           /* sound handles per actor, one per channel */

/* Stage group `stage / 10` (six groups of ten stages): once all ten are cleared, plays the reward movie of the group
   (itemNotice, which forwards its two message texts to the movie player) and adds its reward item (not sure which item each one is). */
void stageGroupClearReward(s16 stage)
{
    s32 stageGroup = stage / STAGES_PER_GROUP;
    s16 firstStage;

    if (stageGroup >= MAIN_STAGE_GROUP_COUNT || !(gScreenModeControlStorage.modeBits & 0x400000)) {
        return;
    }
    firstStage = stage / STAGES_PER_GROUP * STAGES_PER_GROUP;
    if (optionStageBitRangeAllSet(firstStage, firstStage + STAGES_PER_GROUP - 1) != 0) {
        switch (stageGroup) {
        case 0:
            itemNotice(TEXT_ENTRY(0x370), TEXT_ENTRY(0x36A), 1);
            itemCountSet(0, 0x25, itemCountGet(0, 0x25) + 1);
            itemCountSet(8, 6, 1);
            break;
        case 1:
            itemNotice(TEXT_ENTRY(0x371), TEXT_ENTRY(0x36B), 1);
            itemCountSet(0, 0x26, itemCountGet(0, 0x26) + 1);
            break;
        case 2:
            itemNotice(TEXT_ENTRY(0x372), TEXT_ENTRY(0x36C), 1);
            itemCountSet(0, 0x27, itemCountGet(0, 0x27) + 1);
            break;
        case 3:
            itemNotice(TEXT_ENTRY(0x373), TEXT_ENTRY(0x36D), 1);
            itemCountSet(2, 0x44, itemCountGet(2, 0x44) + 1);
            break;
        case 4:
            itemNotice(TEXT_ENTRY(0x374), TEXT_ENTRY(0x36E), 1);
            itemCountSet(1, 0x5F, itemCountGet(1, 0x5F) + 1);
            break;
        case 5:
            itemNotice(TEXT_ENTRY(0x375), TEXT_ENTRY(0x36F), 1);
            itemCountSet(3, 0x72, itemCountGet(3, 0x72) + 1);
            break;
        }
    }
}

extern s16 gVoiceStartCounts[];
extern s16 gActorSoundStartCounts[ACTOR_SOUND_ROWS][ACTOR_SOUND_COUNT];

/* Clears the 48 halfwords of gVoiceStartCounts and the four 11-halfword rows of gActorSoundStartCounts (row stride 0x16). */
void voiceStartCountsReset(void)
{
    s32 i;
    s32 row;
    s32 columnIndex;
    s16 *cell;
    s16 *rowBase;

    cell = gVoiceStartCounts;
    cell = cell + VOICE_START_COUNT_LAST;
    for (i = 0; i < VOICE_START_COUNTS; i++) {
        *cell = 0;
        cell -= 1;
    }

    row = 0;
    rowBase = gActorSoundStartCounts[0];
    do {
        columnIndex = ACTOR_SOUND_LAST;
        cell = rowBase + ACTOR_SOUND_LAST;
        do {
            columnIndex -= 1;

            *cell = 0;
            cell -= 1;
        } while (columnIndex >= 0);
        row += 1;
        rowBase += ACTOR_SOUND_COUNT;
    } while (row < ACTOR_SOUND_ROWS);
}

/* Plays a sound through voicePlay; banks 0 and 1 stay silent while modeBits 0x200 is set. */
int soundPlay(s16 actorIndex, s16 bank, int track)
{
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_TITLE_DEMO) && (bank == 0 || bank == 1)) {
        return -1;
    }
    return voicePlay(actorIndex, bank, track);
}

extern s16 gVoiceChannels[];

/* Starts a voice of one of the six banks. Banks 0 to 3 start at most two of each voice (gVoiceStartCounts). Bank 0 also
   keeps its handle as the actor's sound handle of channel track - 1. */
int voicePlay(s16 actorIndex, s16 bank, int track)
{
    s32 voice = -1;
    s32 voiceHandle;

    switch (bank) {
    case 0:
        voice = track + VOICE_BANK_BASE_0;
        break;
    case 1:
        voice = track + VOICE_BANK_BASE_1;
        break;
    case 2:
        voice = track + VOICE_BANK_BASE_2;
        break;
    case 3:
        voice = track + VOICE_BANK_BASE_3;
        break;
    case 4:
        voice = track + VOICE_BANK_BASE_4;
        break;
    case 5:
        voice = track;
        break;
    }
    if (bank >= 0 && bank < VOICE_LIMITED_BANKS) {
        if (gVoiceStartCounts[voice - VOICE_START_COUNT_BASE] >= VOICE_START_LIMIT) {
            return -1;
        }
        gVoiceStartCounts[voice - VOICE_START_COUNT_BASE]++;
    }
    if (voice == -1) {
        return -1;
    }
    if (bank == 0) {
        if (gVoiceChannels[track - 1] != 0) {
            if (gMovingActorSlots.slots[actorIndex].soundHandles[gVoiceChannels[track - 1]] > 0) {
                soundIdVoicesReset(gMovingActorSlots.slots[actorIndex].soundHandles[gVoiceChannels[track - 1]]);
            }
        }
        gMovingActorSlots.slots[actorIndex].soundHandles[gVoiceChannels[track - 1]] = voiceHandle = seVoiceStartDriver(voice);
        actorSoundReleaseChannel(actorIndex, track - 1);
    } else {
        voiceHandle = seVoiceStartDriver(voice);
        actorSoundReleaseHandle(voiceHandle);
    }
    return voiceHandle;
}

/* Forgets the sound handle of channel `channel` of actor `actorIndex`: every voice and sound handle equal to it becomes -1. */
void actorSoundReleaseChannel(s16 actorIndex, s16 channel)
{
    MovingActorSlot *actor;
    MovingActorSlot *ownerSlot;
    s32 i;
    s32 j;

    ownerSlot = &gMovingActorSlots.slots[actorIndex];
    actor = gMovingActorSlots.slots;
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++, actor++) {
        if (actor->voiceHandle == ownerSlot->soundHandles[channel]) {
            actor->voiceHandle = -1;
        }
    }
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++) {
        for (j = 0; j < ACTOR_SOUND_CHANNELS; j++) {
            if (actorIndex == i && j == channel) {
                continue;
            }
            if (gMovingActorSlots.slots[i].soundHandles[j] == ownerSlot->soundHandles[channel]) {
                gMovingActorSlots.slots[i].soundHandles[j] = -1;
            }
        }
    }
}

/* Forgets sound handle `voiceHandle` in every actor: each voice and sound handle equal to it becomes -1. */
void actorSoundReleaseHandle(s16 voiceHandle)
{
    MovingActorSlot *actor;
    s32 i;
    s32 j;

    actor = gMovingActorSlots.slots;
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++, actor++) {
        if (actor->voiceHandle == voiceHandle) {
            actor->voiceHandle = -1;
        }
    }
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++) {
        for (j = 0; j < ACTOR_SOUND_CHANNELS; j++) {
            if (gMovingActorSlots.slots[i].soundHandles[j] == voiceHandle) {
                gMovingActorSlots.slots[i].soundHandles[j] = -1;
            }
        }
    }
}

/* Starts voice `sound` of actor `actorIndex`, whose kind is actor->id (0 to 3). The count of each kind and sound in
   gActorSoundStartCounts refuses a third start; the previous voice handle of the actor goes to soundIdVoicesReset first, and the new
   handle is cleared from the other actors. */
void actorVoicePlay(s16 actorIndex, s16 sound)
{
    MovingActorSlot *actor;
    s32 voice;
    s32 i;
    s32 j;

    actor = &gMovingActorSlots.slots[actorIndex];
    voice = -1;
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_TITLE_DEMO) {
        return;
    }
    if (actor->id < 0) {
        return;
    }
    switch (actor->id) {
    case 0:
        voice = sound + VOICE_KIND_BASE_0;
        break;
    case 1:
        voice = sound + VOICE_KIND_BASE_1;
        break;
    case 2:
        voice = sound + VOICE_KIND_BASE_2;
        break;
    case 3:
        voice = sound + VOICE_KIND_BASE_3;
        break;
    }
    if (gActorSoundStartCounts[actor->id][sound] >= VOICE_START_LIMIT) {
        return;
    }
    gActorSoundStartCounts[actor->id][sound]++;
    if (voice == -1) {
        return;
    }
    if (actor->voiceHandle != -1) {
        soundIdVoicesReset(actor->voiceHandle);
    }
    actor->voiceHandle = seVoiceStartDriver(voice);
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++) {
        if (actorIndex != i && gMovingActorSlots.slots[i].voiceHandle == actor->voiceHandle) {
            gMovingActorSlots.slots[i].voiceHandle = -1;
        }
    }
    for (i = 0; i < MOVING_ACTOR_SLOT_COUNT; i++) {
        for (j = 0; j < ACTOR_SOUND_CHANNELS; j++) {
            if (gMovingActorSlots.slots[i].soundHandles[j] == actor->voiceHandle) {
                gMovingActorSlots.slots[i].soundHandles[j] = -1;
            }
        }
    }
}

/* Plays voice line voiceOffset of the character slot cueGroup (0 to 3; base 0xBF, 0xCF, 0xDF or 0xEF plus the line);
   other values start nothing. Unlike actorVoicePlay it keeps no start count and no handle. */
void characterVoicePlay(s16 cueGroup, s16 voiceOffset)
{
    s32 voiceHandle;

    voiceHandle = -1;
    switch (cueGroup) {
    case 0:
        voiceHandle = voiceOffset + VOICE_KIND_BASE_0;
        break;
    case 1:
        voiceHandle = voiceOffset + VOICE_KIND_BASE_1;
        break;
    case 2:
        voiceHandle = voiceOffset + VOICE_KIND_BASE_2;
        break;
    case 3:
        voiceHandle = voiceOffset + VOICE_KIND_BASE_3;
        break;
    }
    if (voiceHandle != -1) {
        seVoiceStartDriver(voiceHandle);
    }
}

/* The voice channel of each track; gVoiceChannels[track - 1] (gVoiceChannels is element 2). */
s16 gVoiceChannelTable[14] = {
    0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0
};
/* Bank and track pairs of the sound test, first part: with gVoiceTrackPairs below it forms one table of 54 pairs for
   voicePlay (the source splits it into two arrays that follow each other in memory). */
s16 gSoundTestTracks[22][2] = {
    { 0, 1 },
    { 0, 2 },
    { 0, 3 },
    { 0, 4 },
    { 0, 5 },
    { 0, 6 },
    { 3, 5 },
    { 0, 7 },
    { 0, 8 },
    { 0, 9 },
    { 0, 10 },
    { 0, 11 },
    { 0, 12 },
    { 1, 1 },
    { 1, 2 },
    { 1, 3 },
    { 1, 4 },
    { 1, 5 },
    { 1, 6 },
    { 1, 7 },
    { 1, 8 },
    { 1, 9 }
};
/* Second part of the table of bank and track pairs: bank -1 entries are the character voice lines 1 to 10 of
   characterVoicePlay. */
s16 gVoiceTrackPairs[64] = {
    1, 10, 1, 11, 1, 12, 1, 13, 1, 14, 1, 15,
    1, 16, 1, 17, 1, 18, 1, 19, 1, 20, 2, 1,
    2, 2, 2, 3, 2, 4, 2, 5, 2, 6, 3, 1,
    3, 2, 3, 3, 3, 4, -1, 1, -1, 2, -1, 3,
    -1, 4, -1, 5, -1, 6, -1, 7, -1, 8, -1, 9,
    -1, 10, 0, 0
};
s16 gVoiceStartCounts[48] = { 0 };
s16 gActorSoundStartCounts[ACTOR_SOUND_ROWS][ACTOR_SOUND_COUNT] = { 0 };
