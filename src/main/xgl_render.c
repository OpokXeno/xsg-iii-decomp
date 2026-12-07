#include "common.h"
#include "main/sce_libgraph.h"
#include "shared.h"
#include "main/Packet.h"
#include "main/xgl_render.h"
#include "gs.h"
#include "main/xgl_dma.h"
#include "main/nml_model_set.h"

/* One value of the scratchpad block at 0x70000000 (the effect work area). */
#define SEF_SCRATCHPAD(type, offset) (*(type *) (0x70000000 + (offset)))

/* The render state block at 0x004C8390 (X3 scaffold label). */
extern XglRenderStateBlock gRenderStateBlock;

typedef signed char s8;

typedef unsigned char u8;

typedef int s32;

extern u8 gStateExchangeEnabled;
extern s8 gStateExchangeOverride;

/* Turns the state exchange off and clears its override; returns whether it was on. */
u8 stateExchangeOff(void) {
    s32 wasEnabled;

    wasEnabled = gStateExchangeEnabled;
    gStateExchangeOverride = 0;
    gStateExchangeEnabled = 0;
    return wasEnabled;
}

/* Turns the state exchange on and sets its override; returns whether it was on before. */
u8 stateExchangeOn(void) {
    s32 wasEnabled;

    wasEnabled = gStateExchangeEnabled;
    gStateExchangeOverride = 1;
    gStateExchangeEnabled = 1;
    return wasEnabled;
}

/* Clears the state exchange override flag. */
void stateExchangeOverrideClear(void) {
    gStateExchangeOverride = 0;
}

/* Sets the state exchange override flag. */
void stateExchangeOverrideSet(void) {
    gStateExchangeOverride = 1;
}

/* Nonzero while the render state is in the scaled display mode (scaledDisplayMode set by xglRenderScaledBegin or the mode switch). */
s32 xglRenderScaledModeIsOn(void) {
    return gRenderStateBlock.scaledDisplayMode != 0;
}

int FlushCache(int);

/* A scratchpad A+D record as the display-to-work copy packet writes it: the pair, or its two doublewords. */
typedef union GsAdRecord {
    GsAdPair pair;
    u64 words[2];
} GsAdRecord;

/* Sends a GIF packet that copies the 512x448 display page to the work page (BITBLTBUF, TRXPOS, TRXREG and a
 * local-to-local TRXDIR), after a cache flush, on the GIF DMA channel. */
void xglRenderCopyDisplayToWork(void) {
    GsAdRecord *packet = &SEF_SCRATCHPAD(GsAdRecord, 0x0);
    int count = 0;

    packet[count++].pair.reg = GIF_AD;
    packet[count].pair.reg = GS_TEXFLUSH;
    packet[count++].pair.data = 0;
    packet[count].pair.data =
        GS_SET_BITBLTBUF(gRenderStateBlock.display_buffer_base << 5, 8, gRenderStateBlock.psm,
                         gRenderStateBlock.work_buffer_base << 5, 8, gRenderStateBlock.psm);
    packet[count++].pair.reg = GS_BITBLTBUF;
    packet[count].pair.reg = GS_TRXPOS;
    packet[count++].pair.data = 0;
    packet[count].pair.data = GS_SET_TRXREG(512, 448);
    packet[count++].pair.reg = GS_TRXREG;
    packet[count].pair.data = GS_TRXDIR_LOCAL_TO_LOCAL;
    packet[count++].pair.reg = GS_TRXDIR;
    packet[0].pair.data = GIF_SET_TAG(count - 1, 1, 0, 0, 0, 1);
    /* sync: the packet stores must reach memory before the DMAC reads the scratchpad. */
    __asm__ volatile("sync" ::: "memory");
    FlushCache(0);
    xglDmaDirectNormal(2, (unsigned int) packet, count);
}

/* The EE scratchpad (16 KB), where the GS queue and talk packets are built before they are sent. */
#define SCRATCHPAD_BASE 0x70000000

void soundApplySettings(void);
extern GsDispEnv DispEnv;
/* Small-data scalars of xgl_render.c (.sdata): the pxy tick scale (1 doubles the tick), the VSync interval, the render loop count and
 * the scan line interpolation mode. */
extern signed char pxyTickScaleDouble;
extern signed char xglRenderVSyncInterval;
extern int LoopCount;
/* frames rendered (X2 name) */
extern int ScanLineInterpolate;
/* Glyph digit strokes of the pxy debug draw (.data after the hooks). */
extern unsigned char pxyGlyphDigitTable[252];
void xglRenderClearDepth(void);
void xglRenderClearFrame(void);
void xglRenderFrame(void);
struct XglPacket;
extern XglRenderState sRender;
void xglPacketMove(void);
void xglPacketSend(void);
XglPacket *xglPacketGetCurrent(void);
void xglPacketInterpolate(void);
void sceVif1PkCnt(XglPacket *packet, unsigned int count);
void sceVif1PkOpenDirectHLCode(XglPacket *packet, unsigned int count);
void sceVif1PkAddDirectDataN(XglPacket *packet, const void *data, unsigned int qwc);
void sceVif1PkCloseDirectHLCode(XglPacket *packet);
void xglPadRead(void);
void xglFontFlush(void);
void gifStateUpdateDrawHook(void);
void nmlModelFlushClear(void);
void pxyBeginFrame(void);
void xglRenderFrameBeginFlushEIrq(void);
void xglRenderFrameEndFlushEIrq(void);
void sefDrawEffect(void);

typedef unsigned int XglQuadword __attribute__((mode(TI)));

#define GIF_REG_RGBAQ 1
#define GIF_REG_AD 14
#define SCE_GS_TEST_1 0x47
#define XGL_DMA_CHANNEL_GIF 2
/* EE hardware registers (GS privileged, DMAC, VIF). */
#define GS_DISPFB1 0x12000070
#define GS_DISPLAY1 0x12000080
#define GS_EXTBUF 0x120000B0
#define GS_EXTDATA 0x120000C0
#define GS_EXTWRITE 0x120000D0
#define GS_CSR 0x12001000
/* A 64-bit GS privileged register, written through its address. */
#define GS_REG(address) (*(volatile u64 *) (address))
#define D1_CHCR ((volatile u32 *) 0x10009000)
#define D2_CHCR ((volatile u32 *) 0x1000A000)
#define D_ENABLEW ((volatile u32 *) 0x1000F590)
#define GS_TEST_CLEAR_DEPTH 0x00032001 /* alpha test never passes but writes Z only */
#define GS_TEST_CLEAR_FRAME 0x00030003
#define RENDER_CLEAR_QWORDS 6

/*
 * Packed GS registers of the draw-environment block below, laid out as
 * the GS manual defines them (bit positions from the first field).
 */
typedef struct GsFrame {
    u64 fbp : 9;
    u64 unmodeled_09 : 7;
    u64 fbw : 6;
    u64 unmodeled_22 : 2;
    u64 psm : 6;
    u64 unmodeled_30 : 2;
    u64 fbmsk : 32;
} GsFrame;

typedef struct GsZbuf {
    u64 zbp : 9;
    u64 unmodeled_09 : 15;
    u64 psm : 4;
    u64 unmodeled_28 : 4;
    u64 zmsk : 1;
    u64 unmodeled_33 : 31;
} GsZbuf;

typedef struct GsXyoffset {
    u64 ofx : 16;
    u64 unmodeled_16 : 16;
    u64 ofy : 16;
    u64 unmodeled_48 : 16;
} GsXyoffset;

typedef struct GsScissor {
    u64 scissorMinX : 11;
    u64 unmodeled_11 : 5;
    u64 scissorMaxX : 11;
    u64 unmodeled_27 : 5;
    u64 scissorMinY : 11;
    u64 unmodeled_43 : 5;
    u64 scissorMaxY : 11;
    u64 unmodeled_59 : 5;
} GsScissor;

typedef struct GsAlphaDepthTest {
    u64 ate : 1;
    u64 atst : 3;
    u64 aref : 8;
    u64 afail : 2;
    u64 date : 1;
    u64 datm : 1;
    u64 zte : 1;
    u64 ztst : 2;
    u64 unmodeled_19 : 45;
} GsAlphaDepthTest;

typedef struct GsTexa {
    u64 texelAlphaForZero : 8;
    u64 unmodeled_08 : 7;
    u64 aem : 1;
    u64 unmodeled_16 : 16;
    u64 texelAlphaForOne : 8;
    u64 unmodeled_40 : 24;
} GsTexa;

typedef struct GsDimx {
    u64 dm00 : 3;
    u64 unmodeled_03 : 1;
    u64 dm01 : 3;
    u64 unmodeled_07 : 1;
    u64 dm02 : 3;
    u64 unmodeled_11 : 1;
    u64 dm03 : 3;
    u64 unmodeled_15 : 1;
    u64 dm10 : 3;
    u64 unmodeled_19 : 1;
    u64 dm11 : 3;
    u64 unmodeled_23 : 1;
    u64 dm12 : 3;
    u64 unmodeled_27 : 1;
    u64 dm13 : 3;
    u64 unmodeled_31 : 1;
    u64 dm20 : 3;
    u64 unmodeled_35 : 1;
    u64 dm21 : 3;
    u64 unmodeled_39 : 1;
    u64 dm22 : 3;
    u64 unmodeled_43 : 1;
    u64 dm23 : 3;
    u64 unmodeled_47 : 1;
    u64 dm30 : 3;
    u64 unmodeled_51 : 1;
    u64 dm31 : 3;
    u64 unmodeled_55 : 1;
    u64 dm32 : 3;
    u64 unmodeled_59 : 1;
    u64 dm33 : 3;
    u64 unmodeled_63 : 1;
} GsDimx;

typedef struct GsPrmodecont {
    u64 ac : 1;
    u64 unmodeled_01 : 63;
} GsPrmodecont;

typedef struct GsColclamp {
    u64 clamp : 1;
    u64 unmodeled_01 : 63;
} GsColclamp;

typedef struct GsDthe {
    u64 dthe : 1;
    u64 unmodeled_01 : 63;
} GsDthe;

typedef struct GsGifRegisters {
    u64 firstRegisterDescriptor : 4;
    u64 unmodeled_04 : 60;
} GsGifRegisters;

typedef struct GsGifTagControl {
    u64 nloop : 15;
    u64 eop : 1;
    u64 unmodeled_16 : 30;
    u64 pre : 1;
    u64 prim : 11;
    u64 flg : 2;
    u64 nreg : 4;
} GsGifTagControl;

/*
 * GS draw-environment block (0x004A8F00, size 0x100): a GIF A+D packet of
 * fifteen register writes, each an 8-byte value followed by its register
 * address, as sceGsPutDrawEnv sends it.
 */
typedef struct GsDrawEnv {
    GsGifTagControl gif_tag;
    GsGifRegisters gif_registers;
    GsFrame firstFrame;
    u64 firstFrameAddress;
    GsZbuf firstZbuf;
    u64 firstZbufAddress;
    GsXyoffset firstXyoffset;
    u64 firstXyoffsetAddress;
    GsScissor firstScissor;
    u64 firstScissorAddress;
    GsAlphaDepthTest firstAlphaDepthTest;
    u64 firstAlphaDepthTestAddress;
    GsFrame secondFrame;
    u64 secondFrameAddress;
    GsZbuf secondZbuf;
    u64 secondZbufAddress;
    GsXyoffset secondXyoffset;
    u64 secondXyoffsetAddress;
    GsScissor secondScissor;
    u64 secondScissorAddress;
    GsAlphaDepthTest secondAlphaDepthTest;
    u64 secondAlphaDepthTestAddress;
    GsPrmodecont prmodecont;
    u64 prmodecont_address;
    GsTexa texa;
    u64 texa_address;
    GsColclamp colclamp;
    u64 colclamp_address;
    GsDthe dthe;
    u64 dthe_address;
    GsDimx dimx;
    u64 dimx_address;
} GsDrawEnv;

typedef union GsDrawPacket {
    GsDrawEnv env;
    XglQuadword quadwords[16];
} GsDrawPacket;

extern GsDrawPacket DrawEnv;
extern void SyncDCache(void *start, void *end);
extern void sceGsPutDrawEnv(GsDrawEnv *env);
extern int xglRenderGlobalFadeColor;
/* 0 by xglRenderCpUDispOff, 1 by xglRenderCpUDispOn */
extern unsigned char xglRenderClearSkip;
/* set: the next render move sends neither the clear nor the packet */
extern int xglRenderMoveCount;
/* The GS VSync interrupt callback increments this counter while
 * xglRenderSyncMove polls it on the render thread. */
extern volatile u32 VSyncCount;
extern s16 sRenderPsm;
extern u16 sRenderDisplayBase;
extern u16 sRenderFlipBase;
extern int xglRenderVSyncTickCount[];
void xglRenderSyncMove(void);
void xglRenderDrawEnvMove(void);
/*
 * dispEnvDispfb1..dispEnvExtwrite are fields of DispEnv (0x00645740, GsDispEnv above):
 * firstDispfb (+0x10), firstDisplay (+0x18), secondDispfb (+0x28), secondDisplay (+0x30),
 * extbuf (+0x38), extdata (+0x40), extwrite (+0x48). dispEnvTailWork lies just past
 * the 0x50 bytes of GsDispEnv.
 */
extern GsDispfbRegister dispEnvDispfb1;
extern GsDisplayRegister dispEnvDisplay1;
extern GsDispfbRegister dispEnvDispfb2;
extern GsDisplayRegister dispEnvDisplay2;
extern u64 dispEnvExtbuf;
extern u64 dispEnvExtdata;
extern u64 dispEnvExtwrite;
extern u64 dispEnvCacheEnd[];
extern u16 sRenderDispfbBase;
void sceGsPutDispEnv(GsDispEnv *env);
void xglRenderDispEnvMove(void);
void xglRenderClearEnvMove(void);
extern s16 sRenderPrevDispfbBase;
extern int xglRenderStatus[];
extern int xglRenderFrameDelta[];
extern int xglRenderFrameCount[];
void xglRenderSwapBase(void);
extern int sceGsResetGraph(int, int, int, int);
extern int xglRenderSkippedFrameCount[];
void sceGsResetPath(void);
void sceGsSyncV(int);
void xglRenderFinalPacket(void);
/* xglRenderGlobalFadeCallback: cleared by xglRenderGlobalFadeInit; referenced by xglRenderGlobalFade (the fade draw). */
extern int xglRenderGlobalFadeCallback[];
void xglRenderGlobalFade(void);
void xglRenderMove(void);

/* Contiguous .sdata definitions of xgl_render (0x005511FC..0x0055121B). Defining gVsyncsPerFrame
 * and gVsyncsSinceFlip here before xglRenderVSyncCallback gives them their typed alias sets under fsv18. */
s32 xglRenderGlobalFadeValue = 0;
u8 gStateExchangeEnabled = 0;
unsigned char xglRenderLocked = 0;
unsigned char xglRenderClearSkip = 0;
s8 gStateExchangeOverride = 0;
unsigned char xglRenderHeld = 0;
static unsigned char sStretchFrameParity = 0;
signed char gVsyncsPerFrame = 0;
int xglRenderMoveCount = 0;
int LoopCount = 0;
int ScanLineInterpolate = 0;
/* Counter incremented in the VSync INTC handler and polled by xglRenderSyncWait. */
volatile unsigned int gVsyncsSinceFlip = 0;
s32 xglRenderIoActive = 0;

/* .data of xgl_render (0x004C7E40..0x004C83A8, the GS packet templates and the render state), in address order. */
u64 gXglRenderCopyDisplayPacket[12] = {
    0x1000000000008004ULL, 14, 0x80E0000081C00ULL, 80, 0, 81, 0x1C000000200ULL, 82,
    2, 83, 0, 0
};
/* The line-blend TEX0 packet (13 quadwords): xglRenderLineBlendSend sends the first 4, then 7 from quadword 6. */
u64 gXglRenderLineBlendPacket[13][2] = {
    { 0xB0AB400000008001ULL, 0x53531EEEEEEULL },
    { 0, 63 },
    { 0x6FC007FC00AULL, 8 },
    { 96, 20 },
    { 0, 6 },
    { 0x101000000ULL, 78 },
    { 0x31001ULL, 71 },
    { 0x4000000064ULL, 66 },
    { 0x8000000080ULL, 0x8000000080ULL },
    { 0x1000000000ULL, 0 },
    { 0x71F700006FF8ULL, 0 },
    { 0x1C1000002000ULL, 0 },
    { 0x8DF700008FF8ULL, 0 },
};

/* The global fade packet (0x15 quadwords, sent by reference): its ALPHA value's FIX byte is xglRenderFadeGifWord
   (+0x44), which xglRenderGlobalFade sets before sending the packet from xglRenderFadeGifWord - 0x44. */
u64 xglRenderFadePacket[21][2] = {
    { 0, 0x5100001400000000ULL },
    { 0x1000000000008013ULL, 14 },
    { 70, 0 },
    { 0x33001ULL, 71 },
    { 0xFF000000A9ULL, 66 },
    { 0x72007000ULL, 4 },
    { 0x8E007400ULL, 4 },
    { 0x72007400ULL, 4 },
    { 0x8E007800ULL, 4 },
    { 0x72007800ULL, 4 },
    { 0x8E007C00ULL, 4 },
    { 0x72007C00ULL, 4 },
    { 0x8E008000ULL, 4 },
    { 0x72008000ULL, 4 },
    { 0x8E008400ULL, 4 },
    { 0x72008400ULL, 4 },
    { 0x8E008800ULL, 4 },
    { 0x72008800ULL, 4 },
    { 0x8E008C00ULL, 4 },
    { 0x72008C00ULL, 4 },
    { 0x8E009000ULL, 4 },
};
GsDrawPacket gXglRenderDrawPacket = { 0 };
GsDispEnv xglRenderDispEnvBlock = { 0 };
u64 dispEnvTailWork[5] = { 0 };
XglClearPacket gEnvFlags = { 0 };
XglRenderStateBlock gRenderStateBlock = { 0 };

/* GIF and VIF1 status registers (EE hardware, PS2 GS/VIF map). */
#define GIF_STAT ((volatile u32 *) 0x10003020)
#define VIF1_STAT ((volatile u32 *) 0x10003C00)
#define GIF_STAT_APATH_MASK 0xC00
#define VIF1_STAT_VPS_MASK 0x3

void ADXM_ExecVint(int value);

/* VSync INTC callback: increments the flip and tick counters, records whether the GIF/VIF1 path
 * is still busy once the frame interval has elapsed, advances ADXM VInt, and exits the handler. */
int xglRenderVSyncCallback(void) {
    gVsyncsSinceFlip++;
    gRenderStateBlock.vsync_tick_count++;
    if (gVsyncsSinceFlip >= (u32) gVsyncsPerFrame &&
        ((*GIF_STAT & GIF_STAT_APATH_MASK) != 0 || (*VIF1_STAT & VIF1_STAT_VPS_MASK) != 0)) {
        gRenderStateBlock.path_busy_flag = 1;
    } else {
        gRenderStateBlock.path_busy_flag = 0;
    }
    ADXM_ExecVint(0);
    /* The end of an INTC handler (SDK eekernel.h ExitHandler): sync, then re-enable interrupts. */
    __asm__ volatile("sync\n\tei" ::: "memory");
    return 0;
}

extern volatile unsigned int gVsyncsSinceFlip;
/* VSync INTC callback: increments the flip and tick counters, records whether the GIF/VIF1 path * is still busy once the frame interval has elapsed, advances ADXM VInt, and exits the handler. */ int xglRenderVSyncCallback(void);

/* Installs xglRenderVSyncCallback as the VSync callback and clears the VSync flip counter. */
void xglRenderSyncInit(void) {
    sceGsSyncVCallback(xglRenderVSyncCallback);
    gVsyncsSinceFlip = 0;
}

extern signed char gVsyncsPerFrame;
/* Scaffold labels of the callees (config has no name for them). */
void mwPlyExecServer(void);
void xglRenderResetPath(void);
void xglRenderResetGraph(int, int, int, int);
int sceGsSyncPath(int, int);

/* Waits for the render path to drain and for the VSync count to reach the frame interval. When the path is still busy
 * after the poll limit, it resets the DMAC channels and the path, sends a 7-quadword GIF packet built in the scratchpad
 * (display base, previous display base, PSM), then clears the VSync count. */
void xglRenderSyncWait(void)
{
    u64 *packet;
    int pathIdleSeen;
    int pollCount;
    int pathBusy;

    if ((unsigned int) gVsyncsPerFrame < gVsyncsSinceFlip) {
        gRenderStateBlock.frame_delta = 1;
    } else {
        gRenderStateBlock.frame_delta = 0;
    }

    pathIdleSeen = 0;
    pathBusy = 0;
    gRenderStateBlock.syncBacklogFull = 0;
    for (pollCount = 0; pollCount < 0x80; pollCount++) {
        pathBusy = sceGsSyncPath(1, 0);
        if (pathBusy == 0) {
            if (gVsyncsSinceFlip >= 3 && pathIdleSeen == 0) {
                gRenderStateBlock.syncBacklogFull = 1;
            }
            pathIdleSeen = 1;
            if (gVsyncsSinceFlip == gVsyncsPerFrame || (unsigned int) gVsyncsPerFrame < gVsyncsSinceFlip) {
                break;
            }
        }
        mwPlyExecServer();
    }

    if (pathBusy != 0) {
        *D_ENABLEW = 0x10000;
        *D1_CHCR = 0;
        *D2_CHCR = 0;
        *D_ENABLEW = 0;
        xglRenderResetPath();
        xglRenderResetGraph(1, 0, 0, 0);
        sceGsSyncPath(0, 0);

        packet = (u64 *) SCRATCHPAD_BASE;
        packet[0] = 0x1000000000008006ULL;
        packet[1] = GIF_REG_AD;
        packet[2] = 0;
        packet[3] = 0x3F;
        packet[4] = ((gRenderStateBlock.dispfb_base << 5) | 0x80000)
            | ((u64) (gRenderStateBlock.prev_dispfb_base << 5) << 32) | (0x8000ULL << 36)
            | ((u64) gRenderStateBlock.psm << 24) | ((u64) gRenderStateBlock.psm << 56);
        packet[5] = 0x50;
        packet[6] = 0;
        packet[7] = 0x51;
        packet[8] = (0x1C0ULL << 32) | 0x200;
        packet[9] = 0x52;
        packet[10] = 2;
        packet[11] = 0x53;
        packet[12] = 0;
        packet[13] = 0x3F;

        /* sync: the packet stores must reach memory before the DMAC reads the scratchpad. */
        __asm__ volatile("sync" ::: "memory");
        FlushCache(0);
        xglDmaDirectNormal(2, (unsigned int) packet, 7);
        sceGsSyncPath(0, 0);
        sceGsSyncV(0);
    }

    gVsyncsSinceFlip = 0;
}

extern GsDrawPacket gXglRenderDrawPacket;

#define GS_XYOFFSET_1 0x18
#define GS_XYOFFSET_2 0x19
#define GS_PRMODECONT 0x1A
#define GS_SCISSOR_2 0x41
#define GS_DIMX 0x44
#define GS_DTHE 0x45
#define GS_SET_TEXA(ta0, aem, ta1) ((u64)(ta0) | ((u64)(aem) << 15) | ((u64)(ta1) << 32))
/* GS 4x4 dither matrix (DIMX) for the draw environment. */
#define GS_DIMX_DEFAULT 0x6071243571603524ULL

/* Builds the 15-register GIF A+D draw-environment packet (context 1, context 2 copy,
 * PRMODECONT, TEXA, COLCLAMP, DTHE and DIMX) from gRenderStateBlock. */
void xglRenderBuildDrawEnv(void) {
    GsDrawEnv *env = &gXglRenderDrawPacket.env;

    *(u64 *) &env->gif_tag = GIF_SET_TAG(15, 1, 0, 0, 0, 1);
    *(u64 *) &env->gif_registers = GIF_AD;
    *(u64 *) &env->firstFrame = GS_SET_FRAME(gRenderStateBlock.prev_dispfb_base,
                                             gRenderStateBlock.frame_width / 64, gRenderStateBlock.psm, 0);
    env->firstFrameAddress = GS_FRAME_1;
    *(u64 *) &env->firstZbuf = GS_SET_ZBUF(gRenderStateBlock.zbuf_base, gRenderStateBlock.depth_psm, 0);
    env->firstZbufAddress = GS_ZBUF_1;
    env->firstXyoffset.ofx = (2048 - (gRenderStateBlock.frame_width >> 1)) << 4;
    env->firstXyoffset.ofy = (2048 - (gRenderStateBlock.frame_height >> 1)) << 4;
    env->firstXyoffsetAddress = GS_XYOFFSET_1;
    if (gRenderStateBlock.palMode == 0) {
        *(u64 *) &gXglRenderDrawPacket.env.firstScissor =
            GS_SET_SCISSOR(0, gRenderStateBlock.frame_width - 1, 0, gRenderStateBlock.frame_height - 1);
    } else {
        *(u64 *) &gXglRenderDrawPacket.env.firstScissor =
            GS_SET_SCISSOR(0, gRenderStateBlock.frame_width - 1, 0, gRenderStateBlock.frame_height + 63);
    }
    gXglRenderDrawPacket.env.firstScissorAddress = GS_SCISSOR_1;
    *(u64 *) &gXglRenderDrawPacket.env.firstAlphaDepthTest = GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, GS_ZTST_GEQUAL);
    gXglRenderDrawPacket.env.firstAlphaDepthTestAddress = GS_TEST_1;
    gXglRenderDrawPacket.env.secondFrame = gXglRenderDrawPacket.env.firstFrame;
    gXglRenderDrawPacket.env.secondFrameAddress = GS_FRAME_2;
    gXglRenderDrawPacket.env.secondZbuf = gXglRenderDrawPacket.env.firstZbuf;
    gXglRenderDrawPacket.env.secondZbufAddress = GS_ZBUF_2;
    gXglRenderDrawPacket.env.secondXyoffset = gXglRenderDrawPacket.env.firstXyoffset;
    gXglRenderDrawPacket.env.secondXyoffsetAddress = GS_XYOFFSET_2;
    gXglRenderDrawPacket.env.secondScissor = gXglRenderDrawPacket.env.firstScissor;
    gXglRenderDrawPacket.env.secondScissorAddress = GS_SCISSOR_2;
    *(u64 *) &gXglRenderDrawPacket.env.secondAlphaDepthTest =
        GS_SET_TEST(0, 0, 0, 0, 0, 0, 1, GS_ZTST_GEQUAL);
    gXglRenderDrawPacket.env.secondAlphaDepthTestAddress = GS_TEST_2;
    *(u64 *) &gXglRenderDrawPacket.env.prmodecont = 1;
    gXglRenderDrawPacket.env.prmodecont_address = GS_PRMODECONT;
    *(u64 *) &gXglRenderDrawPacket.env.texa = GS_SET_TEXA(0x80, 0, 0x80);
    gXglRenderDrawPacket.env.texa_address = GS_TEXA;
    *(u64 *) &gXglRenderDrawPacket.env.colclamp = 1;
    gXglRenderDrawPacket.env.colclamp_address = GS_COLCLAMP;
    *(u64 *) &gXglRenderDrawPacket.env.dthe = 0;
    gXglRenderDrawPacket.env.dthe_address = GS_DTHE;
    *(u64 *) &gXglRenderDrawPacket.env.dimx = GS_DIMX_DEFAULT;
    gXglRenderDrawPacket.env.dimx_address = GS_DIMX;
}

/* Scaffold labels of the two callees (config has no name for them, and the sync and put calls keep them). */
void cacheWritebackRange(void *start, void *end);
void xglRenderPutDrawEnv(GsDrawEnv *env);

/* Points both draw contexts at the previous display base and the z-buffer base, then syncs the data cache over the
 * packet and sends it with sceGsPutDrawEnv. */
void xglRenderDrawEnvMove(void)
{
    gXglRenderDrawPacket.env.firstFrame.fbp = gRenderStateBlock.prev_dispfb_base;
    gXglRenderDrawPacket.env.secondFrame.fbp = gRenderStateBlock.prev_dispfb_base;
    gXglRenderDrawPacket.env.firstZbuf.zbp = gRenderStateBlock.zbuf_base;
    gXglRenderDrawPacket.env.secondZbuf.zbp = gRenderStateBlock.zbuf_base;
    cacheWritebackRange(&gXglRenderDrawPacket, &gXglRenderDrawPacket + 1);
    xglRenderPutDrawEnv(&gXglRenderDrawPacket.env);
}

/* The scaled display mode, the normal mode of the game: 640x448 (NTSC) or 640x512 (PAL) in PSMCT16. */

#define RENDER_SCALED_DISPLAY_WIDTH 0x280
#define RENDER_PAGE_TEXTURE 0x1C0
#define RENDER_DISPLAY_HEIGHT 0x1C0
#define GS_PSMCT16 2
#define RENDER_DEFAULT_VSYNCS 2

#define RENDER_SCALED_DISPLAY_HEIGHT_PAL 0x200
/* PMODE bits cleared after the default setup: the second circuit and the blend source (ALP from PMODE). */
#define RENDER_PMODE_SECOND_CIRCUIT 0x2
#define RENDER_PMODE_ALPHA_FROM_PMODE 0x40
/* 480p moves the picture down by 16 scan lines. */
#define RENDER_PROGRESSIVE_DISPLAY_DY 0x10

/* Sets up the display environment from the render state (or the scaled mode),
 * enables only the first circuit, and copies its DISPFB/DISPLAY into the second circuit and the base display. */
void xglRenderDispEnvInit(void)
{
    if (gRenderStateBlock.scaledDisplayMode) {
        if (gRenderStateBlock.palMode == 0) {
            sceGsSetDefDispEnv(&xglRenderDispEnvBlock, GS_PSMCT16, RENDER_SCALED_DISPLAY_WIDTH,
                               RENDER_DISPLAY_HEIGHT, 0, 0);
        } else {
            sceGsSetDefDispEnv(&xglRenderDispEnvBlock, GS_PSMCT16, RENDER_SCALED_DISPLAY_WIDTH,
                               RENDER_SCALED_DISPLAY_HEIGHT_PAL, 0, 0);
        }
    } else {
        sceGsSetDefDispEnv(&xglRenderDispEnvBlock, gRenderStateBlock.psm, gRenderStateBlock.frame_width, gRenderStateBlock.frame_height,
                           0, 0);
    }
    xglRenderDispEnvBlock.pmodeWord &= ~RENDER_PMODE_SECOND_CIRCUIT;
    xglRenderDispEnvBlock.pmodeWord &= ~RENDER_PMODE_ALPHA_FROM_PMODE;
    if (gRenderStateBlock.progressiveMode) {
        xglRenderDispEnvBlock.firstDisplay.displayFields.dy += RENDER_PROGRESSIVE_DISPLAY_DY;
    }
    xglRenderDispEnvBlock.baseDisplay.packed = xglRenderDispEnvBlock.firstDisplay.packed;
    xglRenderDispEnvBlock.secondDispfb.packed = xglRenderDispEnvBlock.firstDispfb.packed;
    xglRenderDispEnvBlock.secondDisplay.packed = xglRenderDispEnvBlock.firstDisplay.packed;
    xglRenderDispEnvBlock.extbuf = 0;
    xglRenderDispEnvBlock.extdata.packed = 0;
    xglRenderDispEnvBlock.extwrite = 0;
}

void xglRenderPutDispEnv(GsDispEnv *env);

/* Points the first display frame at the flip base, applies the ScanLineInterpolate mode to the second circuit, then syncs
 * the display environment, puts it and writes the display registers (DISPFB1 to EXTWRITE, then CSR). */
void xglRenderDispEnvMove(void)
{
    xglRenderDispEnvBlock.firstDispfb.dispfbFields.fbp = sRender.vram.flip_base;
    switch (ScanLineInterpolate) {
    case 0:
        xglRenderDispEnvBlock.pmode.firstCircuitEnable = 0;
        break;
    case 1:
        xglRenderDispEnvBlock.secondDispfb.dispfbFields.fbp = sRender.vram.flip_base;
        xglRenderDispEnvBlock.pmode.firstCircuitEnable = xglRenderDispEnvBlock.pmode.secondCircuitEnable;
        xglRenderDispEnvBlock.pmode.alp = 0x80;
        xglRenderDispEnvBlock.secondDisplay.displayFields.dx = xglRenderDispEnvBlock.firstDisplay.displayFields.dx;
        xglRenderDispEnvBlock.secondDisplay.displayFields.dy = xglRenderDispEnvBlock.firstDisplay.displayFields.dy - 1;
        break;
    case 2:
        break;
    }
    cacheWritebackRange(&xglRenderDispEnvBlock, (u8 *) &xglRenderDispEnvBlock + 88);
    xglRenderPutDispEnv(&xglRenderDispEnvBlock);
    GS_REG(GS_DISPFB1) = xglRenderDispEnvBlock.secondDispfb.packed;
    GS_REG(GS_DISPLAY1) = xglRenderDispEnvBlock.secondDisplay.packed;
    GS_REG(GS_EXTBUF) = xglRenderDispEnvBlock.extbuf;
    GS_REG(GS_EXTDATA) = xglRenderDispEnvBlock.extdata.packed;
    GS_REG(GS_EXTWRITE) = xglRenderDispEnvBlock.extwrite;
    GS_REG(GS_CSR) = 16;
}

/* Selects the depth-clear test in the clear environment. */
void xglRenderClearDepth(void)
{
    gEnvFlags.test = GS_TEST_CLEAR_DEPTH;
}

/* Selects the frame-clear test in the clear environment. */
void xglRenderClearFrame(void)
{
    gEnvFlags.test = GS_TEST_CLEAR_FRAME;
}

/* Sets the clear colour of the clear environment from one 0xAABBGGRR word, one byte per channel. */
void xglRenderClearColor(u32 color)
{
    gEnvFlags.color.red = color;
    gEnvFlags.color.green = color >> 8;
    gEnvFlags.color.blue = color >> 16;
    gEnvFlags.color.alpha = color >> 24;
}

/* VIF DIRECT code; its low half is the quadword count that follows. */
#define VIF_DIRECTHL_CODE 0x51000000
/* The GIF part of the clear packet: the GIF tag and its 0x13 A+D writes. */
#define RENDER_CLEAR_GIF_QWORDS 0x14
/* GIF tag of the clear packet: NLOOP 0x13 A+D writes, end of packet, one register descriptor. */
#define GIF_TAG_CLEAR_PACKET 0x1000000000008013ULL
#define RENDER_CLEAR_COLOR_DEFAULT 0x80000000
/* The clear sprites cover 512 x 448 pixels around the GS centre, in strips of 64 pixels. */
#define RENDER_CLEAR_CENTER 2048
#define RENDER_CLEAR_HALF_WIDTH 256
#define RENDER_CLEAR_HALF_HEIGHT 224
#define RENDER_CLEAR_STRIP_WIDTH 64
#define RENDER_CLEAR_LEFT (RENDER_CLEAR_CENTER - RENDER_CLEAR_HALF_WIDTH)
/* GS XYZ coordinates are 12.4 fixed point; Y sits in the high half of the low word. */
#define GS_XY_FIXED(v) ((v) << 4)
#define RENDER_CLEAR_TOP (GS_XY_FIXED(RENDER_CLEAR_CENTER - RENDER_CLEAR_HALF_HEIGHT) << 16)
#define RENDER_CLEAR_BOTTOM ((u64) GS_XY_FIXED(RENDER_CLEAR_CENTER + RENDER_CLEAR_HALF_HEIGHT) << 16)

/* Builds the clear packet (TEST from xglRenderClearFrame, a sprite primitive, the
 * default colour and the sprites over the frame). */
void xglRenderClearEnvInit(void)
{
    int i;
    int left;
    u64 right;

    gEnvFlags.vifCodes[1] = VIF_DIRECTHL_CODE | RENDER_CLEAR_GIF_QWORDS;
    gEnvFlags.gifTag[0] = GIF_TAG_CLEAR_PACKET;
    gEnvFlags.gifTag[1] = GIF_AD;
    gEnvFlags.vifCodes[0] = 0;
    xglRenderClearFrame();
    gEnvFlags.testRegister = GS_TEST_1;
    gEnvFlags.prim = GS_PRIM_SPRITE;
    gEnvFlags.primRegister = GS_PRIM;
    xglRenderClearColor(RENDER_CLEAR_COLOR_DEFAULT);
    gEnvFlags.colorRegister = GS_RGBAQ;
    for (i = 0; i < RENDER_CLEAR_SPRITES; i++) {
        left = GS_XY_FIXED(RENDER_CLEAR_LEFT + i * RENDER_CLEAR_STRIP_WIDTH);
        right = GS_XY_FIXED(RENDER_CLEAR_LEFT + (i + 1) * RENDER_CLEAR_STRIP_WIDTH);
        gEnvFlags.corners[i][0].data = left | RENDER_CLEAR_TOP;
        gEnvFlags.corners[i][0].reg = GS_XYZF2;
        gEnvFlags.corners[i][1].data = right | RENDER_CLEAR_BOTTOM;
        gEnvFlags.corners[i][1].reg = GS_XYZF2;
    }
}

void xglRenderSyncInit();

/* Sets up the scan line interpolation: ScanLineInterpolate becomes 1, the GS reset mode depends on the PAL and progressive
 * modes, then the sync is initialised. */
void xglRenderScanLineInit(void)
{
  *((volatile s32 *) 0x10003820) = 0;
  *((volatile s32 *) 0x10003C20) = 0;
  ScanLineInterpolate = 1;
  sceGsSyncV(0);
  if (gRenderStateBlock.palMode == 0)
  {
    if (!(gRenderStateBlock.progressiveMode != 0))
    {
      xglRenderResetGraph(0, 1, 2, 0);
    }
    else
    {
      xglRenderResetGraph(0, 0, 0x50, 1);
    }
  }
  else
  {
    xglRenderResetGraph(0, 1, 3, 0);
  }
  xglRenderSyncInit();
}

void xglRenderScanLineInit();
void xglRenderDispEnvFlagSet();
s32 xglIntcEnable();

/* Starts rendering in the given progressive mode: sets the scan line setup, enables the interrupts, the display
 * environment and its second-circuit flag. */
void xglRenderStart(s32 renderStartMode) {
    gRenderStateBlock.progressiveMode = renderStartMode;
    xglRenderScanLineInit();
    xglIntcEnable(5);
    xglRenderDispEnvInit();
    xglRenderDispEnvFlagSet();
}

/* Builds the 15-register GIF A+D draw-environment packet (context 1, context 2 copy, * PRMODECONT, TEXA, COLCLAMP, DTHE and DIMX) from gRenderStateBlock. */ void xglRenderBuildDrawEnv(void);
void xglStudioReset(void);
void xglStudioMainCameraInit(void);

/* The fixed display geometry of this build: a 512x448 frame, 32-bit colour, 24-bit depth, in 2048-word
 * GS pages (one frame is 0x70 pages). */
#define RENDER_DEPTH_PSM 0x31 /* PSMZ24 */
#define RENDER_FRAME_PSM 0    /* PSMCT32 */
#define RENDER_FRAME_WIDTH 512
#define RENDER_FRAME_HEIGHT 448
#define RENDER_FRAME_PAGES 0x70
#define RENDER_PAGE_WORK (RENDER_FRAME_PAGES * 3)
#define RENDER_PAGE_AUX 0xC0

#define RENDER_PAGE_AUX2 0x1E0

/* The XS3 xglRenderSetReso: one fixed geometry (resolution is not read); the display page is the second
 * frame in the scaled mode (scaledDisplayMode), else the first. Then the environments and the studio cameras. */
void xglRenderSetReso(int resolution)
{
    gRenderStateBlock.depth_psm = RENDER_DEPTH_PSM;
    gRenderStateBlock.psm = RENDER_FRAME_PSM;
    gRenderStateBlock.frame_width = RENDER_FRAME_WIDTH;
    gRenderStateBlock.frame_height = RENDER_FRAME_HEIGHT;
    gRenderStateBlock.zbuf_base = 0;
    gRenderStateBlock.dispfb_base = RENDER_FRAME_PAGES;
    gRenderStateBlock.prev_dispfb_base = RENDER_FRAME_PAGES * 2;
    gRenderStateBlock.work_buffer_base = RENDER_PAGE_WORK;
    gRenderStateBlock.aux_page = RENDER_PAGE_AUX;
    gRenderStateBlock.texture_base = RENDER_PAGE_TEXTURE;
    gRenderStateBlock.aux_page2 = RENDER_PAGE_AUX2;
    if (gRenderStateBlock.scaledDisplayMode != 0) {
        gRenderStateBlock.display_buffer_base = RENDER_FRAME_PAGES * 2;
    } else {
        gRenderStateBlock.display_buffer_base = RENDER_FRAME_PAGES;
    }
    gRenderStateBlock.flip_base = gRenderStateBlock.prev_dispfb_base;
    xglRenderBuildDrawEnv();
    xglRenderDispEnvInit();
    xglRenderClearEnvInit();
    xglStudioReset();
    xglStudioMainCameraInit();
}

/* Fade alpha: the fade level times the fade gain (shift 7), clamped to 0xFF at the top. */
s32 xglRenderFadeAlpha(void)
{
  s32 scaled;
  scaled = (gRenderStateBlock.fade_level * gRenderStateBlock.fade_gain) >> 7;
  return (scaled >= 0x100) ? (0xFF) : (scaled);
}

/* Scratchpad A+D record union (alias set 0) used by the stretch pass packet builder. */

/* Builds the stretch pass GS packet (copies the 0xE0 page into the 0x70 display page) in the scratchpad and returns its quadword count. */
int xglRenderBuildStretchPass(void *scratch) {
    GsAdRecord *start;
    GsAdRecord *cursor;
    s32 fadeAlpha;
    s32 parity;
    s32 i;
    s32 row;
    s32 uvSlotOffset;
    s32 rowBase;
    s32 count;
    u64 uvReg;

    start = (GsAdRecord *) scratch;
    fadeAlpha = xglRenderFadeAlpha();

    start[0].pair.data = 0;
    start[0].pair.reg = VIF_DIRECTHL_CODE;
    start[1].pair.data = 0x1000000000008000ULL;
    start[1].pair.reg = GIF_AD;
    start[2].pair.data = 0;
    start[2].pair.reg = GS_TEXFLUSH;
    if (gRenderStateBlock.stretchFullColor != 0) {
        start[3].pair.data = 0;
    } else {
        start[3].pair.data = 1;
    }
    start[3].pair.reg = GS_DTHE;

    parity = sStretchFrameParity + 1;
    sStretchFrameParity = parity;
    if ((u8) parity & 1) {
        start[4].pair.data = 0x6071243571603524ULL;
    } else {
        start[4].pair.data = 0x7160352460712435ULL;
    }
    start[4].pair.reg = GS_DIMX;

    if (gRenderStateBlock.stretchFullColor != 0) {
        start[5].pair.data = (u64) gRenderStateBlock.dispfb_base | 0xA0000;
    } else {
        start[5].pair.data = (u64) gRenderStateBlock.dispfb_base | 0x20A0000;
    }
    start[5].pair.reg = GS_FRAME_1;

    start[6].pair.data = GS_TEST_ZTE_ALWAYS;
    start[6].pair.reg = GS_TEST_1;
    start[7].pair.data = gRenderStateBlock.zbuf_base | (0x8080ULL << 17);
    start[7].pair.reg = GS_ZBUF_1;
    start[8].pair.data = ((0x01FF0000ULL << 16) | 0x27F) << 16;
    start[8].pair.reg = GS_SCISSOR_1;
    start[9].pair.data = (((0x802ULL << 16) | 0x8000) << 16) | 5;
    start[9].pair.reg = GS_RGBAQ;
    start[10].pair.data =
        (0x24020000 | (gRenderStateBlock.prev_dispfb_base << 5)) | (((0x20000006ULL << 16) | 0x4000) << 16);
    start[10].pair.reg = GS_TEX0_1;
    start[11].pair.data = 96;
    start[11].pair.reg = GS_TEX1_1;
    start[13].pair.reg = GS_RGBAQ;
    start[12].pair.data = 278;
    start[12].pair.reg = GS_PRIM;
    start[13].pair.data = fadeAlpha | ((u64) fadeAlpha << 8) | ((u64) fadeAlpha << 16) | (0x8000ULL << 16);

    cursor = start + 14;
    uvReg = GS_UV;
    for (i = 0, uvSlotOffset = 0x400, row = 0; i < 8; i++) {
        rowBase = row << 8;
        row += 5;
        cursor[0].pair.data = (u64) (i << 10);
        cursor[0].pair.reg = uvReg;
        cursor[1].pair.data = (u64) (rowBase + 0x6FF8) | 0x71F70000ULL;
        cursor[1].pair.reg = GS_XYZF2;
        cursor[2].pair.data = (u64) uvSlotOffset | 0x1C000000ULL;
        uvSlotOffset += 0x400;
        cursor[2].pair.reg = uvReg;
        if (gRenderStateBlock.palMode == 0) {
            cursor[3].pair.data = (u64) (rowBase + 0x74F8) | ((u64) 0x8DF7 << 16);
        } else {
            cursor[3].pair.data = (u64) (rowBase + 0x74F8) | ((u64) 0x91F7 << 16);
        }
        cursor[3].pair.reg = GS_XYZF2;
        cursor += 4;
    }

    cursor[0].pair.data = ((0x01BF0000ULL << 16) | 0x1FF) << 16;
    cursor[0].pair.reg = GS_SCISSOR_1;
    cursor[1].pair.data = (u64) gRenderStateBlock.prev_dispfb_base | 0x80000;
    cursor[1].pair.reg = GS_FRAME_1;
    cursor[2].pair.data = 0x50000;
    cursor[2].pair.reg = GS_TEST_1;
    cursor[3].pair.data = (u64) gRenderStateBlock.zbuf_base | 0x01000000;
    cursor[3].pair.reg = GS_ZBUF_1;
    cursor[4].pair.data = 0;
    cursor[4].pair.reg = GS_DTHE;
    cursor += 5;

    count = cursor - start;
    start[0].pair.reg += count - 1;
    start[1].pair.data += count - 2;
    return count;
}

extern unsigned char xglRenderLocked;
static unsigned char sScaledModeRequested;
/* Builds the stretch pass GS packet (copies the 0xE0 page into the 0x70 display page) in the scratchpad and returns its quadword count. */ int xglRenderBuildStretchPass(void *scratch);

/* Swaps the display and flip pages and makes the old draw page the previous one;
 * in the scaled mode (scaledDisplayMode set) the stretch pass packet goes out instead, followed by the clear
 * environment unless rendering is locked. Then clears the render status and advances the frame count. */
void xglRenderSwapBase(void)
{
    XglPacket *packet;
    int quadwords;
    unsigned short previousDisplayBase;

    if (gRenderStateBlock.scaledDisplayMode != 0) {
        if (sScaledModeRequested != 0) {
            packet = xglPacketGetCurrent();
            quadwords = xglRenderBuildStretchPass((void *) SCRATCHPAD_BASE);
            sceVif1PkCnt(packet, 0);
            sceVif1PkOpenDirectHLCode(packet, 0);
            sceVif1PkAddDirectDataN(packet, (void *) SCRATCHPAD_BASE, quadwords);
            sceVif1PkCloseDirectHLCode(packet);
            if (xglRenderLocked == 0) {
                XglPacket *envPacket;

                envPacket = xglPacketGetCurrent();
                sceVif1PkOpenDirectHLCode(envPacket, 0);
                sceVif1PkAddDirectDataN(envPacket, &gEnvFlags, sizeof(gEnvFlags) / 16);
                sceVif1PkCloseDirectHLCode(envPacket);
            }
        }
    } else {
        gRenderStateBlock.prev_dispfb_base = gRenderStateBlock.dispfb_base;
        previousDisplayBase = gRenderStateBlock.display_buffer_base;
        gRenderStateBlock.dispfb_base = gRenderStateBlock.flip_base;
        gRenderStateBlock.display_buffer_base = gRenderStateBlock.flip_base;
        gRenderStateBlock.flip_base = previousDisplayBase;
    }
    gRenderStateBlock.render_status = 0;
    gRenderStateBlock.frame_count += gRenderStateBlock.frame_delta;
}

/* Clears PMODE bit RENDER_PMODE_SECOND_CIRCUIT of the display environment (the second circuit enable). */
void xglRenderDispEnvFlagClear(void) {
    xglRenderDispEnvBlock.pmodeWord &= ~RENDER_PMODE_SECOND_CIRCUIT;
}

/* Sets PMODE bit RENDER_PMODE_SECOND_CIRCUIT of the display environment (the second circuit enable). */
void xglRenderDispEnvFlagSet(void) {
    xglRenderDispEnvBlock.pmodeWord |= RENDER_PMODE_SECOND_CIRCUIT;
}

/* Locks the frame: while xglRenderLocked is set the clear environment packet is not sent. */
void xglRenderLockSet(void) {
    xglRenderLocked = 1;
}

/* Unlocks the frame: the clear environment packet is sent again. */
void xglRenderLockClear(void) {
    xglRenderLocked = 0;
}

extern unsigned char xglRenderHeld;

/* Releases the hold of the page swap (xglRenderHeld cleared). */
void xglRenderHoldClear(void) {
    xglRenderHeld = 0;
}

/* Holds the page swap: while xglRenderHeld is set, xglRenderMove does not swap the display pages. */
void xglRenderHoldSet(void) {
    xglRenderHeld = 1;
}

/* Sets the requested scaled-mode flag from the argument; PAL or progressive mode forces it on. */
void xglRenderScaledModeSet(s32 active)
{
    /* kept: the two byte tests load as one lhu of +0x80; the emitted order depends on it. */
    if (gRenderStateBlock.palMode != 0 || gRenderStateBlock.progressiveMode != 0) {
        active = 1;
    }
    sScaledModeRequested = active;
}

/* Switches the render page pair when the requested scaled-mode flag changes: entering sends the stretch pass packet,
 * otherwise a clear and a page swap are sent, then the display registers are copied to the second display. */
void xglRenderScaledModeSwitch(void) {
    u8 scaledRequested;
    s32 scaledRequestedRaw;
    s32 quadwords;

    scaledRequestedRaw = sScaledModeRequested;
    scaledRequested = scaledRequestedRaw;
    if (gRenderStateBlock.scaledDisplayMode == scaledRequested) {
        return;
    }
    if (gRenderStateBlock.scaledDisplayMode == 0 && gRenderStateBlock.dispfb_base != RENDER_FRAME_PAGES) {
        return;
    }
    gRenderStateBlock.scaledDisplayMode = scaledRequestedRaw;
    if (scaledRequested != 0) {
        *(u64 *) &xglRenderDispEnvBlock.firstDispfb = 0x11470;
        xglRenderDispEnvBlock.firstDisplay.packed =
            (xglRenderDispEnvBlock.firstDisplay.packed & 0xFFFFFFFFF87FFFFFULL) | 0x01800000ULL;
        quadwords = xglRenderBuildStretchPass((void *) SCRATCHPAD_BASE);
        xglDmaDirectNormal(2, SCRATCHPAD_BASE, quadwords);
        gRenderStateBlock.dispfb_base = RENDER_FRAME_PAGES;
        gRenderStateBlock.prev_dispfb_base = RENDER_FRAME_PAGES * 2;
    } else {
        *(u64 *) &xglRenderDispEnvBlock.firstDispfb = 4320;
        xglRenderDispEnvBlock.firstDisplay.packed =
            (xglRenderDispEnvBlock.firstDisplay.packed & 0xFFFFFFFFF87FFFFFULL) | 0x02000000ULL;
        xglDmaDirectNormal(2, gXglRenderCopyDisplayPacket, 6);
        xglRenderClearSkip = 1;
        gRenderStateBlock.dispfb_base = RENDER_FRAME_PAGES * 2;
        gRenderStateBlock.prev_dispfb_base = RENDER_FRAME_PAGES;
    }
    *(u64 *) &xglRenderDispEnvBlock.secondDispfb = *(u64 *) &xglRenderDispEnvBlock.firstDispfb;
    *(u64 *) &xglRenderDispEnvBlock.secondDisplay = *(u64 *) &xglRenderDispEnvBlock.firstDisplay;
    gRenderStateBlock.display_buffer_base = RENDER_FRAME_PAGES * 2;
    gRenderStateBlock.flip_base = gRenderStateBlock.prev_dispfb_base;
}

void xglRenderGlobalFadeReset(void);
u8 stateExchangeOff(void);

#define RENDER_FADE_NEUTRAL 0x80

/* The render reset: neutral fade, scan line setup, the fixed display geometry
 * (xglRenderSetReso; the resolution argument is 0), cleared counters and per-frame state, no final-packet
 * callbacks, fade and state exchange reset, VSync interrupt on, unlocked and not held. */
void xglRenderInit(void)
{
    int i;

    gRenderStateBlock.fade_gain = RENDER_FADE_NEUTRAL;
    gRenderStateBlock.fade_level = RENDER_FADE_NEUTRAL;
    gRenderStateBlock.palMode = 0;
    gRenderStateBlock.progressiveMode = 0;
    gRenderStateBlock.stretchFullColor = 0;
    xglRenderScanLineInit();
    xglRenderSetReso(0);
    xglRenderMoveCount = 0;
    LoopCount = 0;
    gVsyncsPerFrame = RENDER_DEFAULT_VSYNCS;
    gRenderStateBlock.render_status = 0;
    gRenderStateBlock.frame_count = 0;
    gRenderStateBlock.frame_delta = 0;
    gRenderStateBlock.path_busy_flag = 0;
    gRenderStateBlock.vsync_tick_count = 0;
    gRenderStateBlock.skipped_frame_count = 0;
    for (i = 0; i < RENDER_FINAL_CALLBACK_COUNT; i++) {
        gRenderStateBlock.finalPacketCallbacks[i] = 0;
    }
    xglRenderGlobalFadeReset();
    nmlModelConstruct();
    stateExchangeOff();
    xglIntcEnable(5);
    xglRenderLocked = 0;
    xglRenderHoldClear();
}

/* Calls every registered final-packet callback with the current packet. */
void xglRenderFinalPacket(void)
{
    XglPacket *packet;
    XglRenderFadeCallback function;
    int i;

    packet = xglPacketGetCurrent();
    for (i = 0; i < RENDER_FINAL_CALLBACK_COUNT; i++) {
        function = gRenderStateBlock.finalPacketCallbacks[i];
        if (function != 0) {
            function(packet);
        }
    }
}

extern s32 xglRenderGlobalFadeValue;

/* Clears the global fade value and its callback. */
void xglRenderGlobalFadeReset(void) {
    xglRenderGlobalFadeValue = 0;
    gRenderStateBlock.globalFadeCallback = 0;
}

/* Returns the packed global fade colour (0xAABBGGRR). */
s32 xglRenderGlobalFadeValueGet(void) {
    return xglRenderGlobalFadeValue;
}

/* Sets the packed global fade colour (0xAABBGGRR). */
void xglRenderGlobalFadeValueSet(s32 fadeValue) {
    xglRenderGlobalFadeValue = fadeValue;
}

/* Clamps the four components to 0..1, then packs red, green and blue (x255) and alpha (x128) bytes into
 * xglRenderGlobalFadeValue as 0xAABBGGRR. */
void xglRenderGlobalFadeSet(float red, float green, float blue, float alpha)
{
    if (red < 0.0f) {
        red = 0.0f;
    }
    if (green < 0.0f) {
        green = 0.0f;
    }
    if (blue < 0.0f) {
        blue = 0.0f;
    }
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    if (1.0f < red) {
        red = 1.0f;
    }
    if (1.0f < green) {
        green = 1.0f;
    }
    if (1.0f < blue) {
        blue = 1.0f;
    }
    if (1.0f < alpha) {
        alpha = 1.0f;
    }
    xglRenderGlobalFadeValue = ((int) (red * 255.0f) & 0xff) + (((int) (green * 255.0f) & 0xff) << 8) + (((int) (blue * 255.0f) & 0xff) << 16) + (((int) (alpha * 128.0f) & 0xff) << 24);
}

/* Global fade draw: runs the fade callback, then queues a GIF packet in the scratchpad that draws the fade quad (colour
 * from xglRenderGlobalFadeValue while the fade is on, a fixed colour otherwise). */
void xglRenderGlobalFadeDraw(void) {
    int alpha;
    XglPacket *packet;

    alpha = ((xglRenderGlobalFadeValue >> 24) & 0xff);
    packet = xglPacketGetCurrent();
    if (gRenderStateBlock.globalFadeCallback != 0) {
        gRenderStateBlock.globalFadeCallback(packet);
    }
    if (alpha != 0 && xglRenderGlobalFadeValue != 0) {
        GsAdRecord *fadeRecords;
        int fadeRecordCount;
        int i;

        fadeRecords = (GsAdRecord *) SCRATCHPAD_BASE;
        fadeRecordCount = 0;
        fadeRecords[fadeRecordCount].pair.data = 0x1000000000008000ULL;
        fadeRecords[fadeRecordCount++].pair.reg = GIF_REG_AD;
        fadeRecords[fadeRecordCount].pair.data = gRenderStateBlock.zbuf_base | (0x8080ULL << 17);
        fadeRecords[fadeRecordCount++].pair.reg = GS_ZBUF_1;
        fadeRecords[fadeRecordCount].pair.data = ((u64) alpha << 32) | 0x64;
        fadeRecords[fadeRecordCount++].pair.reg = 0x42;
        fadeRecords[fadeRecordCount].pair.data = 0x30000;
        fadeRecords[fadeRecordCount++].pair.reg = SCE_GS_TEST_1;
        fadeRecords[fadeRecordCount].pair.data = ((u64) ((unsigned int) xglRenderGlobalFadeValue & 0xff)) |
                                   ((u64) (((unsigned int) xglRenderGlobalFadeValue >> 8) & 0xff) << 8) |
                                   ((u64) (((unsigned int) xglRenderGlobalFadeValue >> 16) & 0xff) << 16) |
                                   (0xFE00ULL << 46);
        fadeRecords[fadeRecordCount++].pair.reg = GIF_REG_RGBAQ;
        fadeRecords[fadeRecordCount].pair.data = 0x46;
        fadeRecords[fadeRecordCount++].pair.reg = 0;
        fadeRecords[fadeRecordCount].pair.data = 0x72007000ULL;
        fadeRecords[fadeRecordCount++].pair.reg = 4;
        fadeRecords[fadeRecordCount].pair.data = 0x8E009000ULL;
        fadeRecords[fadeRecordCount++].pair.reg = 4;
        for (i = 0; i < 80; i++) {
            fadeRecords[fadeRecordCount].pair.data = 0x68;
            fadeRecords[fadeRecordCount++].pair.reg = 0x42;
        }
        fadeRecords[0].pair.data += fadeRecordCount - 1;
        sceVif1PkCnt(packet, 0);
        sceVif1PkOpenDirectHLCode(packet, 0);
        sceVif1PkAddDirectDataN(packet, fadeRecords, fadeRecordCount);
        sceVif1PkCloseDirectHLCode(packet);
    } else {
        GsAdRecord *fadeRecords;
        int fadeRecordCount;
        int i;

        fadeRecords = (GsAdRecord *) SCRATCHPAD_BASE;
        fadeRecordCount = 0;
        fadeRecords[fadeRecordCount].pair.data = 0x1000000000008000ULL;
        fadeRecords[fadeRecordCount++].pair.reg = GIF_REG_AD;
        fadeRecords[fadeRecordCount].pair.data = gRenderStateBlock.zbuf_base | (0x8080ULL << 17);
        fadeRecords[fadeRecordCount++].pair.reg = GS_ZBUF_1;
        fadeRecords[fadeRecordCount].pair.data = 0x68;
        fadeRecords[fadeRecordCount++].pair.reg = 0x42;
        fadeRecords[fadeRecordCount].pair.data = 0x30000;
        fadeRecords[fadeRecordCount++].pair.reg = SCE_GS_TEST_1;
        fadeRecords[fadeRecordCount].pair.data = 0x3F80000080808500ULL;
        fadeRecords[fadeRecordCount++].pair.reg = GIF_REG_RGBAQ;
        fadeRecords[fadeRecordCount].pair.data = 0x46;
        fadeRecords[fadeRecordCount++].pair.reg = 0;
        fadeRecords[fadeRecordCount].pair.data = 0x72007000ULL;
        fadeRecords[fadeRecordCount++].pair.reg = 4;
        fadeRecords[fadeRecordCount].pair.data = 0x8E009000ULL;
        fadeRecords[fadeRecordCount++].pair.reg = 4;
        for (i = 0; i < 80; i++) {
            fadeRecords[fadeRecordCount].pair.data = 0x68;
            fadeRecords[fadeRecordCount++].pair.reg = 0x42;
        }
        fadeRecords[0].pair.data += fadeRecordCount - 1;
        sceVif1PkCnt(packet, 0);
        sceVif1PkOpenDirectHLCode(packet, 0);
        sceVif1PkAddDirectDataN(packet, fadeRecords, fadeRecordCount);
        sceVif1PkCloseDirectHLCode(packet);
    }
}

#define VIF_CODE_FLUSH 0x11000000

void sceVif1PkAddCode(XglPacket *packet, unsigned int code);
void sceVif1PkCloseDirectCode(XglPacket *packet);
/* The packet template xglRenderLineBlendSend (scan line mode 2 half-blend) sends: four quadwords, the TEX0 slot, then seven more from +0x60. */
extern u64 gXglRenderLineBlendPacket[][2];

/* Scan line mode 2: sends the gXglRenderLineBlendPacket packet with a TEX0 register that points at the display buffer page,
 * to blend the frame half onto itself one line down. */
void xglRenderLineBlendSend(void)
{
    XglPacket *packet = xglPacketGetCurrent();
    u64 *scratch;

    sceVif1PkCnt(packet, 0);
    sceVif1PkAddCode(packet, VIF_CODE_FLUSH);
    sceVif1PkOpenDirectHLCode(packet, 0);
    sceVif1PkAddDirectDataN(packet, gXglRenderLineBlendPacket, 4);
    scratch = (u64 *)SCRATCHPAD_BASE;
    scratch[0] = 0x24020000 | (gRenderStateBlock.display_buffer_base << 5) | ((u64)0xc800 << 19);
    scratch[1] = GS_TEX0_1;
    sceVif1PkAddDirectDataN(packet, (void *)SCRATCHPAD_BASE, 1);
    sceVif1PkAddDirectDataN(packet, gXglRenderLineBlendPacket[6], 7);
    sceVif1PkCloseDirectCode(packet);
}

extern s32 xglRenderFadeGifWord[];
s32 xglRenderFadeAlpha();
s32 sceVif1PkRef();

/* Outside the scaled mode: stores the fade alpha in the FIX word of the fade packet and sends the 21-quadword fade packet. */
void xglRenderGlobalFadeSend(void) {
    s32 alpha;
    XglPacket *packet;

    if (gRenderStateBlock.scaledDisplayMode == 0) {
        alpha = xglRenderFadeAlpha();
        xglRenderFadeGifWord[0] = alpha;
        packet = xglPacketGetCurrent();
        /* the GIF packet starts 0x44 bytes (17 words) before the fade word */
        sceVif1PkRef(packet, &xglRenderFadeGifWord[-0x11], 0x15, 0, 0, 0);
    }
}

/* Whole-byte view of the clear-skip flag. */
typedef struct XglRenderSkipFlag {
    u8 isSet;
} XglRenderSkipFlag;

/* Advances one frame: drains the effect and packet builders, runs the final-packet callbacks and the fade, waits for
 * VSync, swaps the display pages and resends the environments unless the clear is skipped. The skipped frame count
 * comes from the VSync ticks of the frame. */
void xglRenderMove(void) {
    XglRenderSkipFlag skipCleared;

    pxyVif1EmptyPacketStart();
    sefDrawEffectRecords3D();
    pxyFlush();
    gifStateUpdateGlowCallback();
    xglRenderFinalPacket();
    pxyStateConsumeDirty();
    xglFontUpdateState();
    xglRenderGlobalFadeDraw();
    if (ScanLineInterpolate == 2) {
        xglRenderLineBlendSend();
    }
    xglRenderGlobalFadeSend();
    pxyVif1EmptyPacketRestart();
    xglPacketMove();
    xglRenderSyncWait();
    xglRenderMoveCount++;
    LoopCount++;
    xglRenderResetGraph(1, 0, 0, 0);
    if (xglRenderHeld == 0) {
        xglRenderSwapBase();
    }
    xglRenderScaledModeSwitch();
    xglRenderDrawEnvMove();
    xglRenderDispEnvMove();
    if (xglRenderClearSkip == 0) {
        if (gRenderStateBlock.scaledDisplayMode == 0 && xglRenderLocked == 0) {
            cacheWritebackRange(&gEnvFlags, (u8 *) &gEnvFlags + 336);
            xglDmaDirectNormal(2, (unsigned int) &gEnvFlags + 16, 20);
        }
        xglPacketSend();
    }
    /* kept: a whole-struct store (own alias set); the emitted schedule depends on it. */
    skipCleared.isSet = 0;
    *(XglRenderSkipFlag *) &xglRenderClearSkip = skipCleared;
    gRenderStateBlock.skipped_frame_count = (short) gRenderStateBlock.vsync_tick_count / 2 - 1;
    if (gRenderStateBlock.skipped_frame_count < 0) {
        gRenderStateBlock.skipped_frame_count = 0;
    }
    gRenderStateBlock.vsync_tick_count = 0;
    pxyResetAndDisablePending();
}

s32 moviePlayerInit();

/* Enters the scaled mode (called at boot): sets scaledDisplayMode and the requested scaled-mode flag, then initialises the render state and starts the movie player (moviePlayerInit). */
void xglRenderScaledBegin(void) {
    gRenderStateBlock.scaledDisplayMode = 1;
    sScaledModeRequested = 1;
    xglRenderInit();
    moviePlayerInit();
}

/* Renders one frame: the move, the sound settings, then the pad read. */
void xglRenderFrame(void) {
    xglRenderMove();
    soundApplySettings();
    xglPadRead();
}

extern s32 xglRenderIoActive;

/* Marks an I/O transfer as started (xglRenderIoActive set). */
void xglRenderIoBegin(void) {
    xglRenderIoActive = 1;
}

/* Marks the I/O transfer as finished (xglRenderIoActive cleared). */
void xglRenderIoEnd(void) {
    xglRenderIoActive = 0;
}

/* .sbss, autobss: the uninitialized data of this file, in address order. */
static unsigned char sScaledModeRequested;
