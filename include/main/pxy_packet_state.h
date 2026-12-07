/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_PXY_PACKET_STATE_H
#define INCLUDE_MAIN_PXY_PACKET_STATE_H

#include "shared.h"
#include "main/nml_model_set.h"
#include "main/xgl_direct_queue.h"

/* One quadword of a GIF packet, as four words (the tag) or as two register-data pairs. */
typedef union GifQword {
    u32 tagWords[4];
    u64 reg[2];
    float floats[4];
} GifQword;

#define SPR_CURRENT_PXY (*(PxyDrawPacket **) (SCRATCHPAD_BASE + 0x10))
#define SPR_PXY_CHANNEL (*(PxyPart **) (SCRATCHPAD_BASE + 0x1C))

/* The direct queue buffer and count are defined in pxy_packet_state.c. */

void nmlModelDirectSend(int key, void *packetData, int qwc);

extern XglDirectQueueEntry *xglDirectQueueBuffer;
extern int xglDirectQueueCount;


/* Functions of src/main/pxy_packet_state.c used by other TUs. */

void pxyPacketUploadUnpack(void *unpackData, u32 quadwordCount, s32 vifAddress);
void nmlPacketGsInit(void);
void pxyPacketSetUploadVector(const Vector4 *source);
/* Advances the break-up rotation unless paused and stores the textures-off flag (flag is the draw flag 0x40). */
void pxyPacketStepRotation(s32 flag);
void xglPacketAddVifFlushIrq(void);
void nmlPacketAddGsFlush(void);
void nmlPacketAddGsFlushWide(void);
void nmlPacketClrMatrixCache(void);
void nmlPacketClrModelCache(void);
void nmlPacketClrTextureCache(void);
void pxyPacketResetCount(void);
s32 pxyPacketGetCount(void);
void pxyPacketEnterPlainMode(void);
void pxyPacketSetModeFlagThree(s32 modeThreeEnabled);
void pxyPacketSetModeFlagFour(s32 modeFourEnabled);
void pxyPacketSelectMode(PxyDrawPacket *packet);
/* Marks the second pass (the part strength pass) with 1. */
void pxyPacketSetSecondPass(s32 cacheValue);
/* Sets the alpha test reference of the next model (default 0x75). */
void pxyPacketSetAlphaRef(s32 pendingIndex);
/* Pauses (nonzero) the break-up rotation. */
void pxyPacketSetRotationPaused(s32 pendingValue);
void pxyPacketEnablePending(void);
void pxyPacketDisablePending(void);
/* Uploads the GIF tag templates to VU1; the untextured set when alternate is nonzero. */
void pxyPacketUploadGifTemplates(s32 alternate);
void pxyDrawPartData(void);
void *xglPacketReserve(int quadwordCount);
void xglPacketAddRefFlagged(void *refDmaBytes, u32 qwc, u32 refControlBits);
float xglPacketUsedPercentBySize(void);
float xglPacketUsedPercentByCursor(void);
void pxyPacketUploadModelState(s32 mode, PxyDrawPacket *packet);
void pxyPacketUploadMatrices(void);
void pxyPacketUploadFlagsAndFade(s32 flags);
void pxyPacketUploadFlagsWithStrength(s32 flags, u8 value);
void pxyPacketUploadPartStyle(void);
s32 pxyPacketGetSecondPass(void);
void pxyPacketUploadBoneMatrices(void);
void pxyPacketUploadTextureFog(void);
void pxyPacketQueueDefaultDrawState(void);
void pxyPacketQueueCameraScissor(void);
void pxyPacketQueueShadowFade(u32 frameBase, PxyDrawPacket *packet);
void pxyDrawCircleShadowQuad(PxyDrawPacket *packet);

#endif
