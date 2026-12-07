/*
 * OV02 original TU 38: 0x00a8ddb8..0x00a8dee8 (4 functions)
 */
#include "common.h"
#include "main/sefEffectRuntime.h"
#include "shared.h"
#include "main/srs.h"
#include "main/gameLoopRuntime.h"

#include "main/xglCdReadQueue.h"

/* The effect group id of the rain effect, and the address its resource is loaded to and released from. */
#define SRS_EFFECT_GROUP_ID 0x1003200A
#define SRS_RESOURCE_ADDRESS 0xA7C000

/* Script native rainLoad: prepares the read of the rain resource for the save state indices 0xDA to 0xE5; other states return at once. */
int batRainLoad(void)
{
    struct CdFileRequest cdResourceRead;

    if ((unsigned int) (storyProgressGet() - 0xDA) >= 12) {
        return 1;
    }
    cdResourceRead.path = (const char *) srsEffectPrepare(SRS_EFFECT_GROUP_ID);
    cdResourceRead.fileBuffer = (void *) SRS_RESOURCE_ADDRESS;
    cdResourceRead.channel = 0;
    cdResourceRead.callback = 0;
    cdResourceRead.requestFlags = 0;
    xglCdReadRecordPrepare(&cdResourceRead);
    return 1;
}

s32 xglCdReadQueuedCount(s32 channel);

/* Script native rainLoadWait: sets the busy flag while CD channel 3 still has queued reads (the flag means busy, not done). */
s32 batRainLoadWait(s32 unused, s32 *channelBusyFlag) {
    if (xglCdReadQueuedCount(3) != 0) {
        *channelBusyFlag = 1;
    }
    return 1;
}

void srsStartResourceLoad(int address, int arg1);
void sefRequestInitAttached(SefSpawnRequest *request);
s32 sefSpawnEffectFromRequest(SefSpawnRequest *request);

/* Script native rain: loads the rain resource and spawns its effect group, for the save state indices 0xDA to 0xE5. */
int batRain(void)
{
    SefSpawnRequest spawnRequest;
    int effectGroupId;

    if ((unsigned int) (storyProgressGet() - 0xDA) >= 12) {
        return 1;
    }
    effectGroupId = SRS_EFFECT_GROUP_ID;
    srsStartResourceLoad(SRS_RESOURCE_ADDRESS, 0);
    sefRequestInitAttached(&spawnRequest);
    spawnRequest.effectKey = effectGroupId;
    sefSpawnEffectFromRequest(&spawnRequest);
    return 1;
}

s32 srsReleaseEffectRecordsByResource(s32 address, s32 enable);

/* Script native rainOff: releases the effect records of the rain resource. It enables nothing. */
s32 batRainOff(void) {
    srsReleaseEffectRecordsByResource(SRS_RESOURCE_ADDRESS, 1);
    return 1;
}
