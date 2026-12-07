#include "common.h"
#include "main/messageRuntime.h"
#include "main/xenoActor.h"
#include "main/textStep.h"
#include "main/xgl_pad.h"
#include "main/xgl_render.h"
#include "main/systemMessageTable.h"

/* .rodata: the named constants that precede the literal of moneyNoticeBuild in address order. */
const unsigned char gDebugValueEditorFormat[24] = "$colc0c0c0;$bg1;%04d";

/* JP: $col2000c0;▽
 * EN: Down-pointing triangle marker (cursor), colour tag $col2000c0; */
const unsigned char gDebugCursorDownText[16] = "$col2000c0;\xa2" "\xa6" "";

/* JP: $col2000c0;△
 * EN: Up-pointing triangle marker (cursor), colour tag $col2000c0; */
const unsigned char gDebugCursorUpText[16] = "$col2000c0;\xa2" "\xa4" "";

const unsigned char gNativeNameScaleReserve[16] = "ScaleReserve";

const unsigned char gNativeNameHearReserve[16] = "HearReserve";

const unsigned char gNativeNameNpclenGet[16] = "NpclenGet";

const unsigned char gNativeNameKeyWait[8] = "KeyWait";

const unsigned char gNativeNameMsgWait[8] = "MsgWait";

const unsigned char gNativeNameExit[8] = "Exit";

const unsigned char gNativeNameSlot[8] = "Slot";

const unsigned char gNativeNameDebSlot[8] = "DebSlot";

const unsigned char gNativeNameEvtEnd[8] = "EvtEnd";

const unsigned char gNativeNameEvtScr[8] = "EvtScr";

const unsigned char gNativeNameEvtMsg[8] = "EvtMsg";

const unsigned char gNativeNamePosReserve[16] = "PosReserve";

const unsigned char gNativeNameSelResult[16] = "SelResult";

const unsigned char gNativeNameThink[8] = "Think";

const unsigned char gOwnerNameExtalk[8] = "extalk";

const unsigned char gTalkOwnerBlock[56] = {
    116, 97, 108, 107, 0, 0, 0, 0,
    11, 25, 2, 13, 2, 12, 56, 56,
    112, 15, 68, 1, 255, 36, 115, 104,
    97, 100, 111, 119, 43, 48, 44, 43,
    50, 44, 48, 48, 48, 48, 48, 48,
    59, 36, 112, 114, 111, 112, 49, 59,
    0, 0, 0, 0, 0, 0, 0, 0
};

/* JP: <s0>%s%s:\n\014誓\300%s%s%s\014誓\300%s
 * EN: subtitle header <s0>%s%s: newline, glyph mark, %s%s%s, glyph mark, %s */
const unsigned char gNoticeFormatFull[32] = "<s0>%s%s:\\n\x0c" "\xc0" "\xc0" "\xc0" "%s%s%s\x0c" "\xc0" "\xc0" "\xc0" "%s";

const unsigned char gNoticeColorHeader[16] = "$col509030;";

const unsigned char gNoticeColorBody[16] = "$col404080;";

/* JP: <s0>%s%s:\n\014誓\300%s
 * EN: subtitle header <s0>%s%s: newline, glyph mark, %s */
const unsigned char gNoticeFormatShort[24] = "<s0>%s%s:\\n\x0c" "\xc0" "\xc0" "\xc0" "%s";

/* JP: %s%s\014誓\300
 * EN: %s%s followed by a glyph mark */
const unsigned char gNoticeItemNameFormat[16] = "%s%s\x0c" "\xc0" "\xc0" "\xc0" "";

typedef int s32;

void balloonsCloseForOwner(s32 owner, s32 blendResetMode);
s32 vmArgGet(void *thread, s32 argIndex);
s32 vmStringGet();
s32 VM_PLUGIN_CNT_GET();
s32 balloonOwnerState(s32 ownerId);
void balloonStart(s32 startArg, s32 stepMode, s32 slotParamValue, s32 blendMode);
s32 sbNativeBalloonOpen();

/* Script native "Msg" of module extalk (gExtalkNativeTable[0]): argument 1 is the owner key (a person). It opens a balloon with the text of argument 2 over that owner; when the owner already has a balloon, its slots are closed first (balloonsCloseForOwner). */
s32 sbNativeBalloonOpen(void *thread) {
    s32 ownerKey;
    s32 slotParam;
    s32 argCount;

    if (VM_PLUGIN_CNT_GET(thread) < 2 || VM_PLUGIN_CNT_GET(thread) >= 4) {
        return 0;
    }
    ownerKey = vmArgGet(thread, 1);
    argCount = VM_PLUGIN_CNT_GET(thread);
    if (argCount >= 3) {
        slotParam = vmArgGet(thread, 3);
    } else {
        slotParam = 0;
    }
    if (balloonOwnerState(ownerKey) == 0) {
        balloonStart(ownerKey, vmStringGet(thread, vmArgGet(thread, 2)), slotParam, 0);
    } else {
        balloonsCloseForOwner(ownerKey, 1);
        balloonStart(ownerKey, vmStringGet(thread, vmArgGet(thread, 2)), slotParam, 1);
    }
    return 1;
}

/* Script native "Exit" (gExtalkNativeTable[0] tag): clears the owner slots with balloonsCloseForOwner and blend mode 0. */
s32 sbNativeStopOwnedEntries(void *thread) {
    s32 ownerId;

    ownerId = vmArgGet(thread, 1);
    balloonsCloseForOwner(ownerId, 0);
    return 1;
}

/* Script native "MsgWait" (gExtalkNativeTable[1]): stores 1 in *waitStatus when the owner slot state is 1. */
s32 sbNativeQueryOwnedEntry(void *thread, s32 *waitStatus) {
    s32 ownedEntryFound;
    s32 ownerId;

    ownerId = vmArgGet(thread, 1);
    ownedEntryFound = balloonOwnerState(ownerId);
    if (ownedEntryFound == 1) {
        *waitStatus = ownedEntryFound;
    }
    return 1;
}

s32 keywordLabelAnyActive(s32 entry);
s32 fieldAiTalkRunning();
s32 talkPartnerAcceptByName(s32 ownerArg);
s32 sbNativeKeyWait();

/* Script native "KeyWait" (gExtalkNativeTable[1] tag): sets *waitStatus when the keyed entry is active and neither scene bit 1 nor talkPartnerAcceptByName holds. */
s32 sbNativeKeyWait(void *thread, s32 *waitStatus) {
    s32 keyedEntry;

    keyedEntry = vmStringGet(thread, vmArgGet(thread, 1));
    if (keyedEntry == 0) {
        return 0;
    }
    if (keywordLabelAnyActive(keyedEntry) == 0) {
        return 0;
    }
    if (fieldAiTalkRunning() != 0) {
        *waitStatus = 1;
    } else if (talkPartnerAcceptByName(keyedEntry) == 0) {
        *waitStatus = 1;
    }
    return 1;
}

s32 rgDispModelGetActorId(s32 actorId);

typedef float f32;

s32 sbNativeNpcDistance();

/* Script native "NpclenGet" (gExtalkNativeTable[2]): the distance between actor 0 and the actor named by argument 1, times 100. Returns 0 when that actor is missing. */
s32 sbNativeNpcDistance(void *thread) {
    XenoActor *actors[2];
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;

    /* actors[0] is the actor of id 0, actors[1] the actor named by the script argument. */
    actors[0] = (XenoActor *) rgDispModelGetActorId(0);
    actors[1] = (XenoActor *) rgDispModelGetActorId(vmArgGet(thread, 1));
    if (actors[1] == 0) {
        return 0;
    }
    dx = actors[1]->position.x - actors[0]->position.x;
    dy = actors[1]->position.y - actors[0]->position.y;
    dz = actors[1]->position.z - actors[0]->position.z;
    distance = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    return (s32) (distance * 100.0f);
}

double dpmul(double a, double b);
float dptofp(double a);
void nextWindowHearSet(f32 auxLevel);
s32 sbNativeHearReserve();

/* Script native "HearReserve" (gExtalkNativeTable[2] tag): argument 1, through dpmul and dptofp, becomes aux value A. */
s32 sbNativeHearReserve(void *thread) {
    float reserveValue;

    reserveValue = vmArgGet(thread, 1);
    nextWindowHearSet(dptofp(dpmul(reserveValue, 0.01)));
    return 1;
}

void nextWindowScaleSet(f32 auxAlpha);
s32 sbNativeScaleReserve();

/* Script native "ScaleReserve" (gExtalkNativeTable[3]): argument 1, through dpmul and dptofp, becomes aux value B. */
s32 sbNativeScaleReserve(void *thread) {
    float reserveValue;

    reserveValue = vmArgGet(thread, 1);
    nextWindowScaleSet(dptofp(dpmul(reserveValue, 0.01)));
    return 1;
}

s32 talkWindowStart(s32 path, s32 playMode, s32 channel, s32 playParam);
s32 sbNativeTalkWindowOpen();

/* Script native "Msg" of module talk (gTalkNativeTable[0]): opens the talk window (talkWindowStart) with the text of argument 1, the play mode of argument 2, and bits 0 and 1 of argument 3 as the channel and the play parameter. Waits while the window is open. */
s32 sbNativeTalkWindowOpen(void *thread, s32 *waitStatus) {
    s32 playMode;
    s32 channel;
    s32 playParam;

    playMode = 0;
    channel = 0;
    playParam = 0;
    if (VM_PLUGIN_CNT_GET(thread) <= 0 || VM_PLUGIN_CNT_GET(thread) >= 4) {
        return 0;
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 2) {
        playMode = vmArgGet(thread, 2);
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 3) {
        channel = vmArgGet(thread, 3) & 1;
        playParam = vmArgGet(thread, 3) & 2;
    }
    if (talkWindowStart(vmStringGet(thread, vmArgGet(thread, 1)), playMode, channel, playParam) != 0) {
        *waitStatus = 1;
    }
    return 1;
}

s32 thoughtWindowStart(s32 path, s32 playMode);
s32 vmArgGet();

/* Script native "Think" (gTalkNativeTable[0] tag): opens the thought window (thoughtWindowStart) with the text of argument 1 and sets *waitStatus when that returns nonzero. */
s32 sbNativeThoughtWindowOpen(s32 thread, s32 *waitStatus) {
    s32 testOperand;
    s32 entryKey;
    s32 keyedEntry;

    testOperand = 0;
    if ((VM_PLUGIN_CNT_GET() <= 0) || (VM_PLUGIN_CNT_GET(thread) >= 3)) {
        return 0;
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 2) {
        testOperand = vmArgGet(thread, 2);
    }
    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmStringGet(thread, entryKey);
    if (thoughtWindowStart(keyedEntry, testOperand) != 0) {
        *waitStatus = 1;
    }
    return 1;
}

s32 systemWindowStart(s32 path, s32 playMode);

/* Script native "Sys" (gTalkNativeTable[1]): as the "Think" native, but opens the system window (systemWindowStart, playFlag 2). */
s32 sbNativeSystemWindowOpen(s32 thread, s32 *waitStatus) {
    s32 testOperand;
    s32 entryKey;
    s32 keyedEntry;

    testOperand = 0;
    if ((VM_PLUGIN_CNT_GET() <= 0) || (VM_PLUGIN_CNT_GET(thread) >= 3)) {
        return 0;
    }
    if (VM_PLUGIN_CNT_GET(thread) >= 2) {
        testOperand = vmArgGet(thread, 2);
    }
    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmStringGet(thread, entryKey);
    if (systemWindowStart(keyedEntry, testOperand) != 0) {
        *waitStatus = 1;
    }
    return 1;
}

void selectBoxOpen();

/* Script native "Sel" (gTalkNativeTable[1] tag): opens the selection box with the choice text of argument 1 (selectBoxOpen sets it up). */
s32 sbNativeSelectBoxOpen(s32 thread) {
    s32 entryKey;
    s32 keyedEntry;

    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmStringGet(thread, entryKey);
    selectBoxOpen(keyedEntry);
    return 1;
}

s32 selectBoxChoicePoll();

/* Script native "SelResult" (gTalkNativeTable[2]): sets *waitStatus while the choice poll (selectBoxChoicePoll) returns 0, and returns the chosen row plus one. */
s32 sbNativeSelectResult(s32 unusedThread, s32 *waitStatus) {
    s32 nativeCheckResult;

    nativeCheckResult = selectBoxChoicePoll();
    if (nativeCheckResult == 0) {
        *waitStatus = 1;
    }
    return nativeCheckResult;
}

void nextWindowPositionSet(f32, f32);

/* Script native "PosReserve" (gTalkNativeTable[2] tag): arguments 1 and 2 become aux values C and D through nextWindowPositionSet. */
s32 vmArgSetFloatPair(s32 thread) {
    f32 nextWindowX;
    s32 nextWindowY;

    nextWindowX = vmArgGet(thread, 1);
    nextWindowY = vmArgGet(thread, 2);
    nextWindowPositionSet(nextWindowX, nextWindowY);
    return 1;
}

s32 eventMessageStart(s32 channel, s32 faceKey, s32 voiceName, s32 textSource, s32 textFlagSwitch, s32 holdFrames);
s32 sbNativeEvtMsgPlay();

/* Script native "EvtMsg" (gTalkNativeTable[3]): shows an event message with eventMessageStart: the channel (argument 1), face key (argument 2), voice name (argument 3), text (argument 4), auto-advance switch (argument 5) and hold frames (argument 6). */
s32 sbNativeEvtMsgPlay(void *thread, s32 *channelStarted) {
    s32 voiceName;
    s32 textFlagSwitch;
    s32 holdFrames;
    s32 channel;
    s32 faceKey;
    s32 textSource;
    s32 voiceNameArg;
    s32 argCount;

    if (VM_PLUGIN_CNT_GET(thread) < 4 || VM_PLUGIN_CNT_GET(thread) >= 7) {
        return 0;
    }
    voiceNameArg = vmArgGet(thread, 3);
    voiceName = 0;
    if (voiceNameArg != 0) {
        voiceName = vmStringGet(thread, vmArgGet(thread, 3));
    }
    argCount = VM_PLUGIN_CNT_GET(thread);
    if (argCount >= 5) {
        textFlagSwitch = vmArgGet(thread, 5);
    } else {
        textFlagSwitch = 0;
    }
    argCount = VM_PLUGIN_CNT_GET(thread);
    if (argCount >= 6) {
        holdFrames = vmArgGet(thread, 6);
    } else {
        holdFrames = 0;
    }
    channel = vmArgGet(thread, 1);
    faceKey = vmArgGet(thread, 2);
    textSource = vmStringGet(thread, vmArgGet(thread, 4));
    if (eventMessageStart(channel, faceKey, voiceName, textSource, textFlagSwitch, holdFrames) != 0) {
        *channelStarted = 1;
    }
    return 1;
}

void eventPictureSet();

/* Script native "EvtScr" (gTalkNativeTable[3] tag): fades in the full-screen event picture named by argument 1 (eventPictureSet). */
s32 sbNativeEventPictureShow(s32 thread) {
    s32 entryKey;
    s32 keyedEntry;

    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmStringGet(thread, entryKey);
    eventPictureSet(keyedEntry);
    return 1;
}

s32 eventMessagesEnd();

/* Script native "EvtEnd" (gTalkNativeTable[4]): ends an event conversation; sets *waitStatus while eventMessagesEnd (which closes the event windows and the picture) returns 0. */
s32 sbNativeEventEnd(s32 unusedThread, s32 *waitStatus) {
    if (eventMessagesEnd() == 0) {
        *waitStatus = 1;
    }
    return 1;
}

u8 gDebugValueEditorActive = 0;

signed char gDebugValueDigit = 0;

s16 gDebugValue = 0;

typedef struct PadInputView {
    u8 unk_00[0x2A];
    unsigned short unk_2A;
    u8 unk_2C[8];
    unsigned short pressed;
} PadInputView;

extern PadInputView PadData[];
void xglFontDebugPrintAt(s32 x, s32 y, const unsigned char *fmt, ...);

/* Script native "DebSlot" (gTalkNativeTable[4] tag): a debug value editor on pad 0. The up and down buttons move the digit cursor, left and right add or subtract the digit step, and button 0x20 ends the editor with the value. */
s32 sbNativeDebugValueEdit(void *thread, s32 *runningFlag) {
    s16 digitStep;
    s32 i;

    digitStep = 1;
    if (!gDebugValueEditorActive) {
        if (VM_PLUGIN_CNT_GET() != 0) {
            gDebugValue = vmArgGet(thread, 1);
        } else {
            gDebugValue = 0;
        }
        gDebugValueDigit = 0;
        gDebugValueEditorActive = 1;
    }
    if (((PadRecord *) PadData)[0].repeated & 0x8000) {
        if (++gDebugValueDigit >= 4) {
            gDebugValueDigit = 0;
        }
    }
    if (((PadRecord *) PadData)[0].repeated & 0x2000) {
        if (--gDebugValueDigit < 0) {
            gDebugValueDigit = 3;
        }
    }
    for (i = gDebugValueDigit; i != 0; i--) {
        digitStep *= 10;
    }
    if (((PadRecord *) PadData)[0].repeated & 0x1000) {
        gDebugValue += digitStep;
    }
    if (((PadRecord *) PadData)[0].repeated & 0x4000) {
        gDebugValue -= digitStep;
    }
    if (gDebugValue >= 10000) {
        gDebugValue = 0;
    }
    if (gDebugValue < 0) {
        gDebugValue = 9999;
    }
    xglFontDebugPrintAt(230, 200, gDebugValueEditorFormat, gDebugValue);
    xglFontDebugPrintAt(((3 - gDebugValueDigit) << 4) + 228, 178, gDebugCursorDownText);
    xglFontDebugPrintAt(((3 - gDebugValueDigit) << 4) + 228, 214, gDebugCursorUpText);
    if (((PadRecord *) PadData)[0].pressed & 0x20) {
        gDebugValueEditorActive = 0;
        return gDebugValue;
    }
    *runningFlag = 1;
    return 1;
}

s32 debugTextSelect(char *text);
s32 sbNativeSlotSelect();

/* Script native "Slot" (gTalkNativeTable[5]): runs the test text selector debugTextSelect on the text of argument 1; sets *waitStatus and returns 0 when the selector reports -1, otherwise returns its result. */
s32 sbNativeSlotSelect(void *thread, s32 *waitStatus) {
    s32 entryKey;
    s32 keyedEntry;
    s32 nativeResult;

    entryKey = vmArgGet(thread, 1);
    keyedEntry = vmStringGet(thread, entryKey);
    nativeResult = debugTextSelect(keyedEntry);
    if (nativeResult == -1) {
        *waitStatus = 1;
        return 0;
    }
    return nativeResult;
}

typedef unsigned char u8;

typedef signed char s8;

/* The flag block at gGameLoopRuntimeStorage (the leading words of the game loop runtime block; include/main/sefEffectRuntime.h views the same words, that header is not included here). */
typedef struct GameLoopRuntime {
    s32 loopFlags;                          /* +0x00 */
} GameLoopRuntime;

/* A message window (0x60 bytes): a flags word whose bit 0 enables the layer, the setup kind, the origin and position, the scale, fade and scroll state. */
struct DrawListWindow {
    s32 windowFlags;
    s32 drawKind;
    u8 unmodeled_08[0x8];
    f32 originX;
    f32 originY;
    u8 unmodeled_18[0x8];
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 posW;
    u8 unmodeled_30[0x4];
    f32 scale;
    f32 fadeLevel;
    s32 labelWord0;
    s32 labelWord1;
    s32 id;
    signed char firstRow;
    signed char rowCount;
    signed char middleRow;
    signed char lastRow;
    f32 scroll;
    f32 scrollTarget;
    u8 unmodeled_54[0xC];
};

typedef struct MessageWindowBlock {
    struct DrawListWindow talkWindow; /* +0x000 */
    u8 unk_060[0x50];
    struct DrawListWindow selectBox; /* +0x0B0 */
    struct DrawListWindow debugSelector; /* +0x110 */
    u8 unk_170[0x50];
    u8 stateFlags; /* +0x1C0: bit 0 set by the layer setup of talkWindowStart, cleared on its 0x800 exit */
    u8 unk_1C1[0x0F];
    struct DrawListWindow eventWindow0; /* +0x1D0 */
    u8 unk_230[0x50];
    struct DrawListWindow eventWindow1; /* +0x280 */
    u8 unk_2E0[0x80];
    struct DrawListWindow noticeWindow; /* +0x360 */
} MessageWindowBlock;

/* gEventWindows: layers at +0x000 and +0x0B0; the sub-blocks at +0x160, +0x174 and +0x188 are passed by address. */
typedef struct EventWindowBlock {
    struct DrawListWindow eventWindow0;     /* +0x000 */
    u8 unk_060[0x50];
    struct DrawListWindow eventWindow1;     /* +0x0B0 */
    u8 unk_110[0x50];
    u8 unk_160[0x14];                   /* +0x160 */
    u8 unk_174[0x14];                   /* +0x174 */
    u8 unk_188[0x14];                   /* +0x188: extent not measured */
} EventWindowBlock;

/* One 0xD0-byte slot of gNpcBalloonRecords (24 slots): an active word at 0x00, flags at 0x10 (bit 0 enables,
 * bit 2 gates the call on the threshold), a threshold float at 0x48 and an owner word at 0xC0. */
typedef struct TalkBalloon {
    s32 active;                         /* +0x00 */
    u8 unk_04[0x0C];
    s32 tagFlags;                          /* +0x10 */
    u8 unk_14[0x34];
    f32 threshold;                      /* +0x48 */
    u8 unk_4C[0x74];
    s32 owner;                          /* +0xC0 */
    u8 unk_C4[0x0C];
} TalkBalloon;

typedef struct TalkBalloonTable {
    TalkBalloon effectSlots[24];
    u8 slotParam[0x18]; /* +0x1380: one byte per slot */
    s8 playFlag;    /* +0x1398 */
    s8 playChannel; /* +0x1399 */
    u8 unk_139A[0x06];
    MessageWindowBlock windows; /* +0x13A0: the layer block that follows the slots in gNpcBalloonRecords */
} TalkBalloonTable;

/* gNextWindow: three enable bytes and four floats (0x14 bytes). */
typedef struct NextWindowSettings {
    s8 enabledA;                        /* +0x00 */
    s8 enabledB;                        /* +0x01 */
    u8 enabledC;                        /* +0x02 */
    u8 unk_03;                          /* +0x03 */
    f32 valueA;                         /* +0x04 */
    f32 valueB;                         /* +0x08 */
    f32 valueC;                         /* +0x0C */
    f32 valueD;                         /* +0x10 */
} NextWindowSettings;

/* The block returned by stateBlockGet: a phase word at 0x314. */
typedef struct GamePhaseBlock {
    u8 unk_000[0x314];
    s32 gameState;                          /* +0x314 */
} GamePhaseBlock;

/* The request of the face cache load callback: the face key at 0x18 and the loaded picture at 0x1C. */
typedef struct FaceCacheAssignment {
    u8 unk_00[0x18];
    s32 faceKey;                            /* +0x18 */
    s32 picture;                          /* +0x1C */
} FaceCacheAssignment;

/* One six-word native table entry: a name, a handler, a flag, a second name, a second handler and a second flag. */
typedef struct TalkNativeRow {
    char *name;
    void *handler;
    s32 flags;
    char *tag;
    void *handler2;
    s32 flags2;
} TalkNativeRow;

s32 sbNativeStopOwnedEntries();
s32 sbNativeQueryOwnedEntry();
s32 sbNativeSystemWindowOpen();
s32 sbNativeSelectResult();
s32 sbNativeEventEnd();
s32 vmArgSetFloatPair();
s32 sbNativeEventPictureShow();
s32 sbNativeDebugValueEdit(void *thread, s32 *out);

/* Typed views of the untyped data blobs (their externs stay unsized: a sized one changes the object). */
#define gTalkBalloons (*(TalkBalloonTable *) gNpcBalloonRecords)
#define gMessageWindows (*(MessageWindowBlock *) gTalkWindowStepBlock)
#define gEventWindows (*(EventWindowBlock *) gEventTopWindowStepArea)
#define gNextWindow (*(NextWindowSettings *) gNextWindowSetup)
#define gGameLoopRuntime (*(GameLoopRuntime *) gGameLoopRuntimeStorage)

extern TalkNativeRow gExtalkNativeTable[];
extern TalkNativeRow gTalkNativeTable[];
extern const unsigned char gTalkOwnerBlock[];
s32 sbNativeOwnerAdd();

/* Registers the two script native tables: gExtalkNativeTable under the owner name gOwnerNameExtalk and gTalkNativeTable under gTalkOwnerBlock. */
void messageNativesRegister(void) {
    sbNativeOwnerAdd(gOwnerNameExtalk, gExtalkNativeTable);
    sbNativeOwnerAdd(gTalkOwnerBlock, gTalkNativeTable);
}

s32 memset();
extern unsigned char gNpcBalloonRecords[];
void nextWindowClear(void);
static void messageBlockClear(void);

/* Clears the balloon slots and the next-window settings. */
void messageBlockReset(void) {
    messageBlockClear();
}

/* Clears the whole message block and the next-window settings. */
static void messageBlockClear(void) {
    memset(gNpcBalloonRecords, 0, 0x17B0);
    nextWindowClear();
}

void messageModeToggle(void);
void eventWindowsUpdate();
void balloonNearestSelect(void);
void messageWindowsUpdate();
void messageFrameDimUpdate(void);

/* Per-frame update of the message system: mode toggle, event windows, nearest balloon, frame fade and balloons, in that order. */
void messageUpdateAll(void) {
    messageModeToggle();
    eventWindowsUpdate();
    balloonNearestSelect();
    messageFrameDimUpdate();
    messageWindowsUpdate();
}

extern unsigned char gEventPictureFadePair[];
struct EventPictureFadeView;
void eventPictureFadeDraw(struct EventPictureFadeView *fade);

/* Runs eventPictureFadeDraw on gEventPictureFadePair. */
void eventPictureDraw(void) {
    eventPictureFadeDraw(gEventPictureFadePair);
}

typedef struct MessageModeLabelRef {
    unsigned char *text;
} MessageModeLabelRef;

extern MessageModeLabelRef gMessageModeLabelRef;
s32 facePictureDraw();
s32 gameStateIsPlace(void);
u8 messageModeGet(void);
void xglFontPrint();
void xglFontPrintDirect();
extern unsigned char gEventTopWindowStepArea[];

/* Draws the face pictures of the two event windows of gEventTopWindowStepArea while their window is enabled, and, in game state phase 3 while the mode label timer runs, the message mode label (text 25 + mode at (375, 405)). */
s32 messageModeLabelDraw(void) {
    EventWindowBlock *overlayBlock = (EventWindowBlock *) gEventTopWindowStepArea;
    struct DrawListWindow *eventWindow1 = &overlayBlock->eventWindow1;
    unsigned char *debugBlock;

    if (overlayBlock->eventWindow0.windowFlags & 1) {
        facePictureDraw(overlayBlock->unk_160);
    }
    if (eventWindow1->windowFlags & 1) {
        facePictureDraw(overlayBlock->unk_174);
    }
    if (gameStateIsPlace()) {
        debugBlock = (unsigned char *) overlayBlock - 5488;
        if (*(short *) (debugBlock + 5474) != 0) {
            gMessageModeLabelRef.text[12] = debugBlock[5474];
            xglFontPrint(375, 405, 0x00FFFFFF, gMessageModeLabelRef.text);
            xglFontPrintDirect(messageTextGet(messageModeGet() + 25));
        }
    }
}

/* Shuts the message windows down: clears the message block and the next-window settings. */
void messageBlockShutdown(void) {
    messageBlockClear();
}

/* kept apart from TalkBalloon: the same slot read from +0x10 (tagFlags at +0x00 here), so the field offsets differ. The entry = gNpcBalloonRecords + 0x10 + k * 0xD0. */
typedef struct TalkBalloonView {
    s32 tagFlags;                       /* +0x00 (effectSlot +0x10) */
    u8 unk_04[0x34];
    f32 threshold;                      /* +0x38 (effectSlot +0x48) */
    u8 unk_3C[0x08];
    s32 stepFlags;                      /* +0x44 (effectSlot +0x54) */
    u8 unk_48[0x68];
    s32 owner;                          /* +0xB0 (effectSlot +0xC0) */
    u8 unk_B4[0xC];
    s32 nextActive;                     /* +0xC0 (next effectSlot +0x00) */
    u8 unk_C4[0xC];
} TalkBalloonView;

extern unsigned char gNextWindowSetup[];
extern unsigned char gNpcBalloonRecords[];
s32 balloonSlotFindFree(void);
void npcBalloonStart(TalkBalloon *slot, s32 startArg);
void textStepInitDefaults(TalkBalloonView *view);
void stepStateSetAuxValue(TalkBalloonView *view, s32 startArg);
void npcBalloonSetHearRange(TalkBalloon *slot, f32 level);
void stepStateSetup(TalkBalloonView *view, s32 stepMode, s32 zero);
void npcBalloonSetScale(TalkBalloon *slot, f32 alpha);
void blendStateSetModeFlag(TalkBalloonView *view, s32 blendMode);
s32 memset();

/* Starts a balloon: takes the first free slot (balloonSlotFindFree), starts its effect, sets the level and alpha from the aux block when enabled, applies the blend mode and clears the aux block. */
void balloonStart(s32 effectStartArg, s32 effectStepMode, s32 effectParamByte, s32 blendMode) {
    s32 freeSlotIndex;
    TalkBalloon *effectSlot;
    TalkBalloonView *slotView;

    freeSlotIndex = balloonSlotFindFree();
    if (freeSlotIndex == -1) {
        return;
    }
    effectSlot = &gTalkBalloons.effectSlots[freeSlotIndex];
    slotView = (TalkBalloonView *) &effectSlot->tagFlags;
    npcBalloonStart(effectSlot, effectStartArg);
    textStepInitDefaults(slotView);
    slotView->stepFlags |= 5;
    stepStateSetAuxValue(slotView, effectStartArg);
    gTalkBalloons.slotParam[freeSlotIndex] = effectParamByte;
    if (gNextWindow.enabledA != 0) {
        npcBalloonSetHearRange(effectSlot, gNextWindow.valueA);
    }
    stepStateSetup(slotView, effectStepMode, 0);
    if (gNextWindow.enabledB != 0) {
        npcBalloonSetScale(effectSlot, gNextWindow.valueB);
    }
    blendStateSetModeFlag(slotView, blendMode);
    memset(&gNextWindow, 0, 0x14);
}

s32 textStepBeginClose();

/* Resets the blend mode of the active tagged slots of owner. A slot with flag 4 is reset only when its threshold is 1.0 or more. */
void balloonsCloseForOwner(s32 owner, s32 blendResetMode)
{
  s32 slotTagFlags;
  s32 effectSlotIndex;
  TalkBalloon *effectSlot;
  TalkBalloonView *effectSlotView;
  effectSlot = gTalkBalloons.effectSlots;
  effectSlotView = (TalkBalloonView *) &effectSlot->tagFlags;
  for (effectSlotIndex = 0; effectSlotIndex < 24; effectSlotIndex++)
  {
    if (effectSlotView[-1].nextActive != 0)
    {
      slotTagFlags = effectSlotView->tagFlags;
      if ((slotTagFlags & 1) && (owner == effectSlotView->owner))
      {
        if (!(slotTagFlags & 4) || !(effectSlotView->threshold < 1.0f))
        {
          textStepBeginClose(effectSlotView, blendResetMode);
        }
      }
    }
    effectSlotView++;
  }
}

/* Owner lookup: returns 1 when a tagged effectSlot of ownerId is active without flag 4, -1 when only flagged ones match, and 0 when none does. */
s32 balloonOwnerState(s32 ownerId) {
    s32 ownerState;
    s32 slotIndex;

    ownerState = 0;
    for (slotIndex = 0; slotIndex < 24; slotIndex++) {
        if (gTalkBalloons.effectSlots[slotIndex].active != 0) {
            if (gTalkBalloons.effectSlots[slotIndex].tagFlags & 1) {
                if (ownerId == gTalkBalloons.effectSlots[slotIndex].owner) {
                    if (!(gTalkBalloons.effectSlots[slotIndex].tagFlags & 4)) {
                        return 1;
                    }
                    ownerState = -1;
                }
            }
        }
    }
    return ownerState;
}

typedef struct DispModelHeader {
    u8 unk_00[0x08];
    s32 modelFlags; /* +0x08 */
} DispModelHeader;

extern unsigned char gGameLoopRuntimeStorage[];
DispModelHeader *RgDispModelFindByKey(s32 key);
s32 talkPartnerTakeByName();
void seVoiceStartDefault(unsigned int voice);
void Vibration_Set_Strong(u8 startValue, u8 endValue, s32 framesTotal);

/* Releases the tagged slots of the owner key found for ownerArg (talkPartnerTakeByName), unless game loop flag 0x8 or the model flag 0x2 blocks it; then it plays SE 0x17 with a strong vibration. Returns 0 when blocked, else 1. */
s32 talkPartnerAcceptByName(s32 ownerArg) {
    DispModelHeader *model;
    s32 ownerKey;
    s32 slotIndex;
    s32 releaseResult;
    TalkBalloonView *view;
    TalkBalloon *slotArray;

    model = RgDispModelFindByKey(0);
    releaseResult = 0;
    if (gGameLoopRuntime.loopFlags & 8) {
        return releaseResult;
    }
    if (model != 0 && (model->modelFlags & 2)) {
        return releaseResult;
    }
    releaseResult = talkPartnerTakeByName(&ownerKey, ownerArg);
    if (releaseResult == 0) {
        return 0;
    }
    slotArray = gTalkBalloons.effectSlots;
    view = (TalkBalloonView *) &slotArray->tagFlags;
    for (slotIndex = 0; slotIndex < 24; slotIndex++) {
        if (view[-1].nextActive != 0) {
            if ((view->tagFlags & 1) && ownerKey == view->owner && !(view->tagFlags & 4)) {
                textStepBeginClose(view, 2);
            }
        }
        view++;
    }
    seVoiceStartDefault(0x17U);
    Vibration_Set_Strong(0x90, 0, 8);
    return 1;
}

s32 messageWindowStart(s32 path, s32 blendMode, s32 playParam);

/* Opens the talk window (playFlag 0) on the text path: stores the channel, then starts the window with blend mode 0x10 when playMode is set, else 0. Returns nonzero while the window is open. */
s32 talkWindowStart(s32 path, s32 playMode, s32 channel, s32 playParam)
{
  gTalkBalloons.playFlag = 0;
  gTalkBalloons.playChannel = channel;
  return messageWindowStart(path, (playMode == 0) ? 0 : 0x10, playParam);
}

/* gNpcBalloonRecords: the 24 slots, then two bytes at +0x1398 (playFlag, cleared by talkWindowStart) and +0x1399 (playChannel). */
/* The slot part of gNpcBalloonRecords: one 0x13A0-byte block, so the layer block is the next block (gMessageWindows). */
typedef struct TalkBalloonBlock {
    TalkBalloon effectSlots[24];
    u8 unk_1380[0x18];
    s8 playFlag;    /* +0x1398 */
    s8 playChannel; /* +0x1399 */
    u8 unk_139A[0x06];
} TalkBalloonBlock;

extern unsigned char gTalkWindowStepBlock[];
void messageWindowTextSetup(TextStep *textStep, s32 textSource, s32 textMode);
void textStepStartPageChange(TextStep *textStep, s32 mode);

/* Opens a message window in the talk window block: its text step is set up unless bit 0 of stateFlags is set, the selection box after it gets its colour words when playParam is set, and the 0x800 exit clears the bit again. */
s32 messageWindowStart(s32 path, s32 blendMode, s32 playParam) {
    TextStep *textStep;
    TalkBalloonTable *slotTable;

    if (!(gTalkBalloons.windows.stateFlags & 1)) {
        textStep = (TextStep *) &gTalkBalloons.windows;
        if (!(textStep->statusBits & 1)) {
            messageWindowTextSetup(textStep, path, blendMode);
            blendStateSetModeFlag(&textStep->statusBits, 0);
        } else {
            stepStateResetToPending(textStep);
            messageWindowTextSetup(textStep, path, blendMode);
            textStepStartPageChange(textStep, 0);
        }
        if (playParam != 0) {
            textStep = (TextStep *) &gMessageWindows;
            textStepSetColourText(textStep, 0x6E2F2F2F);
            textStepSetColourBox(textStep, 0x78744D4F);
        }
        gTalkBalloons.windows.stateFlags |= 1;
    }
    if (!(((TextStep *) &gMessageWindows)->statusBits & 0x800)) {
        return 1;
    }
    slotTable = (TalkBalloonTable *) ((TalkBalloonBlock *) &gMessageWindows - 1);
    slotTable->windows.stateFlags &= 0xFE;
    return 0;
}

typedef struct NextWindowSettingsAlt {
    u8 enabledA; /* +0x00 */
    u8 enabledB; /* +0x01 */
    s8 enabledC; /* +0x02 */
    u8 unk_03;   /* +0x03 */
    f32 valueA;  /* +0x04 */
    f32 valueB;  /* +0x08 */
    f32 valueC;  /* +0x0C */
    f32 valueD;  /* +0x10 */
} NextWindowSettingsAlt;

#define gNextWindowAlt (*(NextWindowSettingsAlt *) gNextWindowSetup)

unsigned char gMessageWindowKindData[8];
void stepStateSetOrigin(TextStep *textStep, f32 originX, f32 originY);
void stepStateFetchOffset(f32 *offsetX, f32 *offsetY, TextStep *textStep);
void messageWindowOriginCentre(f32 *dst, f32 *src);

/* Sets up one text step for the message text textSource: text flags 0x108 | textMode, the step setup, the origin from the aux block (or from messageWindowOriginCentre when gMessageWindowKindData is set), then the aux block is cleared. */
void messageWindowTextSetup(TextStep *textStep, s32 textSource, s32 textMode) {
    f32 offset[2];
    f32 origin[2];

    textStepInitDefaults(textStep);
    textMode |= 0x108;
    textStep->textFlags |= textMode;
    stepStateSetup(textStep, textSource, 0);
    stepStateFetchOffset(&offset[0], &offset[1], textStep);
    if (gNextWindowAlt.enabledC != 0) {
        stepStateSetOrigin(textStep, gNextWindowAlt.valueC, gNextWindowAlt.valueD);
    } else if (((s8 *) gMessageWindowKindData)[0] != 0) {
        messageWindowOriginCentre(origin, offset);
        stepStateSetOrigin(textStep, origin[0], origin[1]);
    }
    memset(&gNextWindowAlt, 0, 0x14);
}

unsigned char gNoticeWindowStepBlock[176];
void textStepSetHoldFrames(TextStep *textStep, s32 frames);
void noticeWindowShow(unsigned char *textSource);

/* Shows the notice text textSource (item or money notice) in the fixed notice window gNoticeWindowStepBlock at origin (20, 20) for 90 frames. */
void noticeWindowShow(unsigned char *textSource) {
    TextStep *textStep;

    textStep = (TextStep *) gNoticeWindowStepBlock;
    textStepInitDefaults(textStep);
    textStep->textFlags |= 0x84;
    stepStateSetup(textStep, (s32) textSource, 0);
    stepStateSetOrigin(textStep, 20.0f, 20.0f);
    textStepSetHoldFrames(textStep, 90);
    blendStateSetModeFlag(&textStep->statusBits, 0);
}

/* Stores the HearReserve value as aux level A and enables it; balloonStart applies it as the slot level. */
void nextWindowHearSet(f32 auxLevel)
{
  f32 storedValueA;
  storedValueA = auxLevel;
  gNextWindow.enabledA = 1;
  gNextWindow.valueA = storedValueA;
}

/* Stores the ScaleReserve value as aux alpha B and enables it; balloonStart applies it as the slot alpha. */
void nextWindowScaleSet(f32 auxAlpha)
{
  f32 storedValueB;
  storedValueB = auxAlpha;
  gNextWindow.enabledB = 1;
  gNextWindow.valueB = storedValueB;
}

/* Stores the pair as aux origin X and Y and enables C; messageWindowTextSetup uses it as the step origin. */
void nextWindowPositionSet(f32 auxOriginX, f32 auxOriginY)
{
  f32 storedValueC;
  f32 storedValueD;
  storedValueC = auxOriginX;
  gNextWindow.enabledC = 1;
  storedValueD = auxOriginY;
  gNextWindow.valueC = storedValueC;
  gNextWindow.valueD = storedValueD;
}

/* Shows the text path as a thought window with playFlag 1 (channel 1); mode 64, or 80 when playMode is set.
 * kept: the unconditional first store of mode decides the emitted code (removing it is NOTSTRICT). */
s32 thoughtWindowStart(s32 path, s32 playMode) {
    s32 mode;

    mode = 64;
    if (playMode == 0) {
        mode = 64;
    } else {
        mode = 80;
    }
    gTalkBalloons.playFlag = 1;
    gTalkBalloons.playChannel = 1;
    return messageWindowStart(path, mode, 0);
}

/* Shows the text path as a system window with playFlag 2 (channel 1); mode 128, or 144 when playMode is set.
 * kept: the unconditional first store of mode decides the emitted code (removing it is NOTSTRICT). */
s32 systemWindowStart(s32 path, s32 playMode) {
    s32 mode;

    mode = 128;
    if (playMode == 0) {
        mode = 128;
    } else {
        mode = 144;
    }
    gTalkBalloons.playFlag = 2;
    gTalkBalloons.playChannel = 1;
    return messageWindowStart(path, mode, 0);
}

extern unsigned char gNoticeTextBufferArea[];
s32 sprintf();
extern char gNoticeAmountFormat[];

/* Builds the item notice text from the label, the message texts (ids 20 to 22) and the item name, then shows it in the notice window (noticeWindowShow). For an amount of 2 and up the staged template is copied while its %D (amount) and %S (coloured item name) escapes are expanded. */
void itemNoticeBuild(const char *label, s32 itemName, u8 amount) {
    char staged[256];
    char *stagedRead;
    char *pathWrite;
    char currentChar;
    const char *firstText;
    const char *secondText;

    if (amount < 2) {
        firstText = messageTextGet(20);
        secondText = messageTextGet(21);
        sprintf(gNoticeTextBufferArea, gNoticeFormatFull, gNoticeColorHeader, label, firstText,
                gNoticeColorBody, itemName, secondText);
    } else {
        secondText = messageTextGet(22);
        sprintf(staged, gNoticeFormatShort, gNoticeColorHeader, label, secondText);
        stagedRead = staged;
        pathWrite = gNoticeTextBufferArea;
        currentChar = *stagedRead;
        while (currentChar != 0) {
            if (*stagedRead == '%') {
                switch (stagedRead[1] & 0x5f) {
                case 'D':
                    sprintf(pathWrite, gNoticeAmountFormat, amount);
                    break;
                case 'S':
                    sprintf(pathWrite, gNoticeItemNameFormat, gNoticeColorBody, itemName);
                    break;
                }
                while (*pathWrite != 0) {
                    pathWrite++;
                }
                stagedRead += 2;
            } else {
                *pathWrite = *stagedRead;
                pathWrite++;
                stagedRead++;
            }
            currentChar = *stagedRead;
        }
        *pathWrite = 0;
    }
    noticeWindowShow(gNoticeTextBufferArea);
}

extern const unsigned char gNoticeColorHeader[];
extern const unsigned char gNoticeColorBody[];

/* Builds the money notice text from the label, the message texts 0x17 and 0x18 and the amount (with the G sign), and shows it in the notice window (noticeWindowShow). */
void moneyNoticeBuild(s32 label, s32 amount) {
    const char *firstText;
    const char *secondText;

    firstText = messageTextGet(0x17);
    secondText = messageTextGet(0x18);
    /* JP: <s0>%s%s:\n\014誓\300%s%s%dG\014誓\300%s
     * EN: subtitle header <s0>%s%s: newline, glyph mark, %s%s%dG, glyph mark, %s */
    sprintf(gNoticeTextBufferArea, "<s0>%s%s:\\n\014\300\300\300%s%s%dG\014\300\300\300%s", gNoticeColorHeader, label, firstText,
            gNoticeColorBody, amount, secondText);
    noticeWindowShow(gNoticeTextBufferArea);
}

double fptodp(float value);
double dpsub(double a, double b);
void selectBoxSetup(struct DrawListWindow *layer, s32 keyedEntry);
void objectPositionGetOrigin(f32 *originX, f32 *originY, struct ObjectPosition *position);
void objectPositionSetLocal(struct ObjectPosition *position, f32 originX, f32 originY);
void textStepBeginOpening(struct TextStepRecord *font);
unsigned char gSelectBoxStep[288];

/* Opens the selection box gSelectBoxStep with the choice text keyedEntry: its X comes from originX through dpmul and dpsub, and its Y is 224, reduced by the span of the range fields when the layer 176 bytes earlier is enabled. */
void selectBoxOpen(s32 keyedEntry) {
    f32 originX;
    f32 originY;
    struct DrawListWindow *layer;
    f32 *rangeBlock;
    f32 rangeSpan;

    layer = (struct DrawListWindow *) gSelectBoxStep;
    selectBoxSetup(layer, keyedEntry);
    objectPositionGetOrigin(&originX, &originY, (struct ObjectPosition *) layer);
    objectPositionSetLocal((struct ObjectPosition *) layer, dptofp(dpsub(256.0, dpmul(fptodp(originX), 0.5))), 224.0f);
    if (((struct DrawListWindow *) ((u8 *) layer - 176))->windowFlags & 1) {
        rangeBlock = (f32 *) ((u8 *) layer - 5200);
        rangeSpan = (*(f32 *) ((u8 *) rangeBlock + 5244) - *(f32 *) ((u8 *) rangeBlock + 5060)) + 20.0f;
        if (0.0f < rangeSpan) {
            objectPositionSetLocal((struct ObjectPosition *) layer, dptofp(dpsub(256.0, dpmul(fptodp(originX), 0.5))),
                                   224.0f - rangeSpan);
        }
    }
    textStepBeginOpening((struct TextStepRecord *) gSelectBoxStep);
}

extern unsigned short gPadDataPressed[];
void textStepBeginClosing();

/* Reads the choice of the selection box: when both the box and the talk window are closed it returns the chosen row plus one; otherwise it returns 0. When CIRCLE (0x20) is pressed and the cursor bar has settled, it closes the talk window, plays sound effect 2 and starts the fade out of the box. */
s32 selectBoxChoicePoll(void) {
    struct DrawListWindow *layer;
    struct DrawListWindow *layer00;
    f32 *rangeBlock;
    s32 layerWord;
    f32 diff;

    if (((((struct DrawListWindow *) gSelectBoxStep)->windowFlags & 1) == 0) &&
        (((((struct DrawListWindow *) (gSelectBoxStep - 176))->windowFlags) & 1) == 0)) {
        return (s8) gSelectBoxStep[75] + 1;
    }
    layer = (struct DrawListWindow *) gSelectBoxStep;
    if (layer->windowFlags & 2) {
        return 0;
    }
    if ((gPadDataPressed[0] & 0x20) == 0) {
        return 0;
    }
    rangeBlock = (f32 *) ((u8 *) layer - 5200);
    diff = __builtin_fabsf(*(f32 *) ((u8 *) rangeBlock + 5280) - *(f32 *) ((u8 *) rangeBlock + 5276));
    if (1.0f < diff) {
        return 0;
    }
    layer00 = (struct DrawListWindow *) ((u8 *) layer - 176);
    if ((*(unsigned long long *) layer00 & 5) == 1) {
        textStepBeginClose(layer00, 0);
    }
    layerWord = layer->windowFlags;
    if ((layerWord & 4) == 0) {
        seVoiceStartDefault(2);
        textStepBeginClosing(layer);
    }
    return 0;
}

typedef struct EventWindowStep {
    s32 windowFlags; /* +0x00: bit 0 enables the layer, bit 1 and bits 4/5 gate the sound start */
    u8 unk_04[0x40];
    s32 layerWord44; /* +0x44: bit 0x800 is the object type, bit 0x100 and bit 4 are cleared and set here */
    u8 unk_48[0x68];
} EventWindowStep;

typedef struct EventFaceEntry {
    u8 unk_00[3];
    s8 flag03;  /* +0x03 */
    s32 *ptr04; /* +0x04 */
    s32 *ptr08; /* +0x08 */
    u8 unk_0C[8];
} EventFaceEntry;

typedef struct EventWindowView {
    EventWindowStep layer[2]; /* +0x000 and +0x0B0 */
    EventFaceEntry entry[3]; /* +0x160, +0x174, +0x188 */
} EventWindowView;

typedef struct EventVoiceView {
    u8 unk_0000[0x1560];
    u8 soundFlags; /* +0x1560: bit 2 (channel 0) or bit 1 (channel 1) marks the slot as started */
    s8 soundState; /* +0x1561: 0 idle, 1 started, 2 paused */
    u8 unk_1562[0xE];
    EventWindowView overlay; /* +0x1570: gEventTopWindowStepArea */
} EventVoiceView;

typedef struct WindowOrigin {
    f32 x;
    f32 y;
} WindowOrigin;

#define gEventVoice (*(EventVoiceView *) gNpcBalloonRecords)

extern unsigned char gEventVoicePath[];
void stepStateResetToPending(void *textStep);
void textStepSetColourText(void *textStep, s32 firstTag);
void textStepSetColourBox(void *textStep, s32 secondTag);
void facePictureSet(void *blendChannel, s32 blendMode, s32 blendLevel);
void faceEntrySetType(void *object, s32 type);
void faceEntryResetScale(void *object);
void faceCacheTick(void);
void soundSlotStop(s32 soundSlotNumber);
void soundSlotSetVolume(s32 soundSlotNumber, s32 level, s32 rampStep);
void soundSlotSetPause(s32 soundSlotNumber, s32 level);
s32 soundSlotStatus(s32 soundSlotNumber);
void soundSlotStartNumbered(s32 soundSlotNumber, void *voiceName);
void xglCdWaitQueueDrain(s32, s32, s32);
void faceEntrySetEnabled(void *block, s32 mode);
s32 *faceCacheGet(s32 faceKey);
void eventWindowOriginGet();
void eventVoicePathBuild();
void faceCacheRelease(void *slotKey);

/* Event message start (channel 0 to 3): the event window is channel >> 1, its voice bit starts the voice (voiceName is the voice name) when free, and the other window is dimmed when it is busy. Returns 0 for a bad channel or when the window has flag 0x800, else 1. */
s32 eventMessageStart(s32 channel, s32 faceKey, s32 voiceName, s32 textSource, s32 textFlagSwitch, s32 holdFrames) {
    s32 soundMask;
    EventVoiceView *sound;
    EventWindowView *overlay;
    EventWindowStep *layer;
    EventWindowStep *otherLayer;
    EventFaceEntry *layerEntry;
    EventFaceEntry *otherLayerEntry;
    EventFaceEntry *entries;
    WindowOrigin origin;
    s32 layerIndex;
    s32 wasEnabled;
    s32 blendLevel;
    s32 textMode;

    layerIndex = channel >> 1;
    overlay = (EventWindowView *) gEventTopWindowStepArea;
    layer = &overlay->layer[layerIndex];
    entries = overlay->entry;
    layerEntry = &entries[layerIndex];
    if ((unsigned int) channel >= 4) {
        return 0;
    }
    sound = (EventVoiceView *) (gEventTopWindowStepArea - 0x1570);
    soundMask = (layerIndex != 0) ? 2 : 4;
    if (!(sound->soundFlags & soundMask)) {
        wasEnabled = layer->windowFlags & 1;
        otherLayer = (layerIndex == 0) ? &overlay->layer[1] : &overlay->layer[0];
        otherLayerEntry = (layerIndex == 0) ? &entries[1] : entries;
        blendLevel = 0;
        textMode = 16;
        if (textFlagSwitch == 0) {
            textMode = blendLevel;
        }
        if (faceKey > 0) {
            blendLevel = (s32) faceCacheGet(faceKey);
        }
        if (wasEnabled) {
            stepStateResetToPending(layer);
        }
        messageWindowTextSetup(layer, textSource, textMode);
        if (holdFrames != 0) {
            textStepSetHoldFrames(layer, holdFrames);
        }
        eventWindowOriginGet(&origin, channel);
        stepStateSetOrigin(layer, origin.x, origin.y);
        facePictureSet(layerEntry, channel, blendLevel);
        faceCacheTick();
        faceCacheRelease(sound->overlay.entry[0].ptr04);
        faceCacheRelease(sound->overlay.entry[0].ptr08);
        faceCacheRelease(sound->overlay.entry[1].ptr04);
        faceCacheRelease(sound->overlay.entry[1].ptr08);
        if (!wasEnabled) {
            blendStateSetModeFlag(&layer->windowFlags, 0);
            faceEntrySetEnabled(layerEntry, 1);
        } else {
            textStepStartPageChange(layer, 0);
            if (layerEntry->ptr04 != layerEntry->ptr08) {
                faceEntryResetScale(layerEntry);
            }
        }
        textStepSetColourText(layer, 0x735F5A5A);
        textStepSetColourBox(layer, 0x73463232);
        layer->layerWord44 &= ~0x800;
        faceEntrySetType(layerEntry, 0);
        if (otherLayer->windowFlags & 1) {
            if (!(otherLayer->windowFlags & 0x12)) {
                textStepSetColourText(otherLayer, 0x73231E1E);
                textStepSetColourBox(otherLayer, 0x73463232);
                otherLayer->layerWord44 |= 0x800;
                faceEntrySetType(otherLayerEntry, 1);
            } else {
                xglCdWaitQueueDrain(2, 0, 0);
            }
        }
        gEventVoice.soundState = 0;
        gEventVoice.soundFlags |= soundMask;
        soundSlotStop(1);
        soundSlotSetVolume(1, 127, 0);
    }
    if (voiceName != 0 && (faceKey == 0 || (layerEntry->ptr04 != 0 && *layerEntry->ptr04 != 0))) {
        if (gEventVoice.soundState == 0) {
            eventVoicePathBuild(gEventVoicePath, voiceName);
            soundSlotSetPause(1, 0);
            soundSlotStartNumbered(1, gEventVoicePath);
            gEventVoice.soundState = 1;
        }
        if (gEventVoice.soundState == 1) {
            if (!(layer->windowFlags & 2)) {
                if (soundSlotStatus(1) == 0) {
                    soundSlotSetPause(1, 1);
                    gEventVoice.soundState = 2;
                }
            }
        }
    }
    if (messageModeGet() != 0 && (voiceName == 0 || soundSlotStatus(1) == 5)) {
        layer->layerWord44 |= 4;
    }
    if ((layer->windowFlags & 4) && layerEntry->flag03 != 0) {
        faceEntrySetEnabled(layerEntry, 0);
    }
    if (!(layer->windowFlags & 0x800)) {
        return 1;
    }
    {
        s32 layerWordMask = ~0x100;

        gEventVoice.soundFlags &= ~soundMask;
        /* kept: the empty do-while(0) orders the soundFlags store before the next store (NOTSTRICT without it). */
        do {
        } while (0);
        layer->layerWord44 &= layerWordMask;
    }
    if (voiceName != 0) {
        soundSlotSetVolume(1, 0, 16);
    }
    return 0;
}

s32 eventPictureRequest(s32);
struct EventPictureSwitch;
void eventPictureFadeEnable(struct EventPictureSwitch *pictureFade, s32 switchIndex);

/* Shows the event picture file id: requests the file (eventPictureRequest) and enables the picture fade gEventPictureFadePair for it; id 0 disables the fade. */
void eventPictureSet(s32 id) {
    void *switchTable;
    s32 switchIndex;

    if (id != 0) {
        switchTable = gEventPictureFadePair;
        switchIndex = eventPictureRequest(id);
        eventPictureFadeEnable(switchTable, switchIndex);
        return;
    }
    eventPictureFadeEnable(gEventPictureFadePair, 0);
}

unsigned char gEventBottomWindowStepArea[216];
void faceCacheClear(void);
void eventPictureReset();

/* Closes the event windows: resets the overlay layers and the gEventBottomWindowStepArea block, clears the switch table and the face cache, and returns 1. Returns 0 while a flag in the switch table is still set. */
s32 eventMessagesEnd(void) {
    EventWindowBlock *overlayBlock;

    overlayBlock = &gEventWindows;
    if ((*(unsigned long long *) overlayBlock & 5) == 1) {
        textStepBeginClose(overlayBlock, 0);
        if ((s8) overlayBlock->unk_160[3] != 0) {
            faceEntrySetEnabled(overlayBlock->unk_160, 0);
        }
    }
    if ((*(unsigned long long *) gEventBottomWindowStepArea & 5) == 1) {
        textStepBeginClose(gEventBottomWindowStepArea, 0);
        if ((s8) gEventBottomWindowStepArea[199] != 0) {
            faceEntrySetEnabled(gEventBottomWindowStepArea + 196, 0);
        }
    }
    eventPictureFadeEnable(gEventPictureFadePair, 0);
    if (*(s32 *) ((u8 *) gEventPictureFadePair - 392) & 1) {
        return 0;
    }
    if (*(s32 *) ((u8 *) gEventPictureFadePair - 216) & 1) {
        return 0;
    }
    faceCacheClear();
    eventPictureReset();
    return 1;
}

u8 gDebugTextListBuffer[11];
u8 gDebugTextDrawBuffer[117];
extern const unsigned char gDebugTextListFormat[48];
extern const unsigned char gDebugCursorMarkerText[32];
/* Start of the chosen entry in gDebugTextListBuffer (debug text selector). */
static s32 sDebugTextStart;
/* Cursor index of the debug text selector inside gDebugTextListBuffer. */
static s32 sDebugTextCursor;

typedef struct DebugCursorMarker24 {
    u8 bytes[24];
} DebugCursorMarker24;

s32 packetSlotWord(s32 value);
s32 textFindCharOrEnd();
s32 stringFindLastChar();
s32 strlen();

/* Debug text selector over the ';'-separated list written into gDebugTextListBuffer (format gDebugTextListFormat, from text): the pad moves between entries (up and down) and changes the digit under the cursor (left and right). It draws the list as the text step at gNpcBalloonRecords + 0x14B0 and returns -1 while it runs; when the step is waitStatus it returns packetSlotWord of the chosen entry start. */
s32 debugTextSelect(char *text) {
    f32 offsetX;
    f32 offsetY;
    s32 result;
    s32 *textState;
    u8 *slotTableBase;
    long long *layerBlockWord;

    if (!(gNpcBalloonRecords[0x1560] & 8)) {
        sprintf(gDebugTextListBuffer, gDebugTextListFormat, text, text);
        sDebugTextStart = stringFindLastChar(gDebugTextListBuffer, ';') + 1;
        sDebugTextCursor = textFindCharOrEnd(gDebugTextListBuffer, 0) - 1;
    }
    if ((*(s32 *) (gNpcBalloonRecords + 0x14B0) & 6) == 0) {
        if (PadData[0].pressed & 0x2000) {
            sDebugTextCursor += 1;
            if (*(char *) sDebugTextCursor == 0) {
                sDebugTextCursor = stringFindLastChar(gDebugTextListBuffer, ';') + 1;
            }
        }
        if (PadData[0].pressed & 0x8000) {
            sDebugTextCursor -= 1;
            if (*(char *) sDebugTextCursor == ';') {
                sDebugTextCursor = textFindCharOrEnd(gDebugTextListBuffer, 0) - 1;
            }
        }
        if (PadData[0].pressed & 0x1000) {
            {
                s32 digitValue = *(u8 *) sDebugTextCursor;

                digitValue += 1;
                *(u8 *) sDebugTextCursor = digitValue;
            }
            if (*(char *) sDebugTextCursor >= 58) {
                *(u8 *) sDebugTextCursor = '0';
            }
        }
        if (PadData[0].pressed & 0x4000) {
            {
                s32 digitValue = *(u8 *) sDebugTextCursor;

                digitValue -= 1;
                *(u8 *) sDebugTextCursor = digitValue;
            }
            if (*(char *) sDebugTextCursor < 48) {
                *(u8 *) sDebugTextCursor = '9';
            }
        }
    }
    result = strlen(text);
    slotTableBase = gNpcBalloonRecords;
    memset(gDebugTextDrawBuffer, 32, result + 23);
    *(DebugCursorMarker24 *) (gDebugTextDrawBuffer + (sDebugTextCursor - sDebugTextStart)) =
        *(DebugCursorMarker24 *) gDebugCursorMarkerText;
    if (!(slotTableBase[0x1560] & 8)) {
        textStepInitDefaults(slotTableBase + 0x14B0);
        textState = (s32 *) (slotTableBase + 0x14B0);
        textState[17] |= 0x88;
        stepStateSetup(textState, gDebugTextDrawBuffer - 11, 0);
        stepStateFetchOffset(&offsetX, &offsetY, textState);
        stepStateSetOrigin(textState, 256.0f - offsetX * 0.5f, 224.0f - offsetY * 0.5f);
        blendStateSetModeFlag(textState, 0);
        slotTableBase[0x1560] |= 8;
    }
    textState = (s32 *) (slotTableBase + 0x14B0);
    if (!(textState[0] & 1)) {
        result = slotTableBase[0x1560] & 0xF7;
        slotTableBase[0x1560] = result;
        return packetSlotWord(sDebugTextStart);
    }
    if (textState[0] & 2) {
        return -1;
    }
    if (!(PadData[0].unk_2A & 0x20)) {
        return -1;
    }
    layerBlockWord = (long long *) (slotTableBase + 0x13A0);
    if ((*layerBlockWord & 5) == 1) {
        textStepBeginClose(gNpcBalloonRecords + 0x13A0, 0);
    }
    if (!(textState[0] & 4)) {
        textStepBeginClose(textState, 0);
    }
    return -1;
}

/* Clears the next-window settings gNextWindow (0x14 bytes). */
void nextWindowClear(void) {
    memset(&gNextWindow, 0, 0x14);
}

typedef struct TalkBalloonTableAlt {
    TalkBalloon effectSlots[24];
    u8 unk_1380[0x18];
    s8 playFlag;    /* +0x1398 */
    s8 playChannel; /* +0x1399 */
    u8 unk_139A[0x1C8];
    short modeFadeTimer; /* +0x1562: armed by the pad toggle, counted down per frame */
} TalkBalloonTableAlt;

#define gTalkBalloonsAlt (*(TalkBalloonTableAlt *) gNpcBalloonRecords)

void messageModeSet(s32 newMode);

/* Message mode toggle during game state phase 3: pad button 0x100 flips the message mode and arms the fade timer at 255, which counts down by 7 per frame. */
void messageModeToggle(void) {
    if (gameStateIsPlace()) {
        if (((PadRecord *) &PadData)[0].pressed & 0x100) {
            if (messageModeGet()) {
                messageModeSet(0);
            } else {
                messageModeSet(1);
            }
            gTalkBalloonsAlt.modeFadeTimer = 255;
        }
        if (gTalkBalloonsAlt.modeFadeTimer != 0) {
            gTalkBalloonsAlt.modeFadeTimer -= 7;
            if (gTalkBalloonsAlt.modeFadeTimer < 0) {
                gTalkBalloonsAlt.modeFadeTimer = 0;
            }
        }
    }
}

s32 facePictureStep();
struct EventPictureFade;
void eventPictureFadeStep(struct EventPictureFade *fade);

/* Per-frame update of the overlay layers and their fade, unless game loop flag 0x4000 is set. */
void eventWindowsUpdate(void) {
    if (!(gGameLoopRuntime.loopFlags & 0x4000)) {
        if (gEventWindows.eventWindow0.windowFlags & 1) {
            facePictureStep(gEventWindows.unk_160);
        }
        if (gEventWindows.eventWindow1.windowFlags & 1) {
            facePictureStep(gEventWindows.unk_174);
        }
        eventPictureFadeStep(gEventWindows.unk_188);
    }
}

typedef struct TalkBalloonAlt {
    s32 active; /* +0x00 */
    u8 unk_04[0x0C];
    s32 tagFlags; /* +0x10 */
    u8 unk_14[0x34];
    f32 threshold; /* +0x48 */
    u8 unk_4C[0x08];
    s32 renderFlags; /* +0x54 */
    u8 unk_58[0x14];
    s32 modelId; /* +0x6C */
    u8 unk_70[0x50];
    s32 owner; /* +0xC0 */
    u8 unk_C4[0x0C];
} TalkBalloonAlt;

typedef struct TalkBalloonTableLocal {
    TalkBalloonAlt effectSlots[24];
    s8 slotFlags[0x18]; /* +0x1380: one signed flag per slot */
    s8 playFlag;        /* +0x1398 */
    s8 playChannel;     /* +0x1399 */
} TalkBalloonTableLocal;

typedef struct TalkBalloonTail {
    u8 unk_0000[0x1370];
    s8 slotFlags[0x18]; /* gNpcBalloonRecords +0x1380 */
} TalkBalloonTail;

#define gTalkBalloonsLocal (*(TalkBalloonTableLocal *) gNpcBalloonRecords)
#define gTalkBalloonTail (*(TalkBalloonTail *) ((unsigned char *)&gBalloonSlots))

unsigned char gBalloonSlots[5000];

typedef struct TalkBalloonViewAlt {
    s32 tagFlags; /* +0x00 (slot +0x10) */
    u8 unk_04[0x34];
    f32 threshold; /* +0x38 (slot +0x48) */
    u8 unk_3C[0x08];
    s32 renderFlags; /* +0x44 (slot +0x54) */
    u8 unk_48[0x14];
    s32 modelId; /* +0x5C (slot +0x6C) */
    u8 unk_60[0x50];
    s32 owner; /* +0xB0 (slot +0xC0) */
    u8 unk_B4[0xC];
    s32 nextActive; /* +0xC0 (next slot +0x00) */
    u8 unk_C4[0xC];
} TalkBalloonViewAlt;

s32 balloonLoopFlagTest(void);
f32 xglPointLength(f32 *segmentStartPoint, f32 *segmentEndPoint);

/* Chooses the balloon slot nearest to actor 0 among the active slots that do not have flag 4, marks it with render flag 0x10 and 0x8 (and 0x4 cleared when within 2.5 units), and sets the render flags of every active slot. */
void balloonNearestSelect(void) {
    TalkBalloonViewAlt *slotView;
    s32 playerActor;
    s32 modelActor;
    s32 loopFlag800;
    s32 renderFlags;
    s32 i;
    s32 bestIndex;
    f32 bestDistance;
    f32 distance;
    s8 *tailFlags;

    bestIndex = 0;
    playerActor = rgDispModelGetActorId(0);
    loopFlag800 = balloonLoopFlagTest();
    bestDistance = 9999.0f;
    for (i = 0; i < 24; i++) {
        if (gTalkBalloonsLocal.effectSlots[i].active == 0) {
            continue;
        }
        slotView = (TalkBalloonViewAlt *) &gTalkBalloonsLocal.effectSlots[i].tagFlags;
        renderFlags = slotView->renderFlags & ~0x10;
        slotView->renderFlags = renderFlags;
        if (loopFlag800 == 0) {
            slotView->renderFlags = (renderFlags | 4) & ~8;
        } else {
            slotView->renderFlags = (renderFlags & ~4) | 8;
            if (gTalkBalloonsLocal.slotFlags[i] != 0) {
                slotView->renderFlags = (renderFlags & ~4) | 0x18;
            }
        }
        modelActor = rgDispModelGetActorId(slotView->modelId);
        distance = xglPointLength((void *) (playerActor + 0x20), (void *) (modelActor + 0x20));
        if (bestDistance < distance) {
            continue;
        }
        if (slotView->tagFlags & 4) {
            continue;
        }
        bestDistance = distance;
        bestIndex = i;
    }
    if (bestDistance != 9999.0f) {
        slotView = &((TalkBalloonViewAlt *) gBalloonSlots)[bestIndex];
        tailFlags = gTalkBalloonTail.slotFlags;
        if (tailFlags[bestIndex] != 0) {
            slotView->renderFlags |= 0x10;
        }
        slotView->renderFlags |= 8;
        if (bestDistance < 2.5f) {
            slotView->renderFlags &= ~4;
        }
    }
}

s32 npcBalloonUpdate();
s32 npcBalloonRelease();
s32 textStepUpdateFrame();
s32 selectBoxUpdate();

/* Per-frame update of the active effect slots (released when tag bit 1 is clear) and of the enabled layers of gMessageWindows. */
void messageWindowsUpdate(void) {
    s32 effectSlotIndex;
    TalkBalloon *effectSlot;
    MessageWindowBlock *windowBlock;
    struct DrawListWindow *layer;

    effectSlot = gTalkBalloons.effectSlots;
    for (effectSlotIndex = 0; effectSlotIndex < 24; effectSlotIndex++) {
        if (effectSlot->active != 0) {
            npcBalloonUpdate(effectSlot);
            if (!(effectSlot->tagFlags & 1)) {
                npcBalloonRelease(effectSlot);
            }
        }
        effectSlot++;
    }
    windowBlock = &gMessageWindows;
    if (windowBlock->talkWindow.windowFlags & 1) {
        textStepUpdateFrame(windowBlock);
    }
    layer = &windowBlock->selectBox;
    if (layer->windowFlags & 1) {
        selectBoxUpdate(layer);
    }
    layer = &windowBlock->debugSelector;
    if (layer->windowFlags & 1) {
        textStepUpdateFrame(layer);
    }
    layer = &windowBlock->eventWindow0;
    if (layer->windowFlags & 1) {
        textStepUpdateFrame(layer);
    }
    layer = &windowBlock->eventWindow1;
    if (layer->windowFlags & 1) {
        textStepUpdateFrame(layer);
    }
    layer = &windowBlock->noticeWindow;
    if (layer->windowFlags & 1) {
        textStepUpdateFrame(layer);
    }
}

typedef struct TalkBalloonTableOther {
    TalkBalloonAlt effectSlots[24];
    s8 slotFlags[0x18]; /* +0x1380: one signed flag per slot */
    s8 playFlag;        /* +0x1398 */
    s8 playChannel;     /* +0x1399 */
    s8 fadeStep;        /* +0x139A: frame alpha is fadeStep / 10 */
    u8 unk_139B[5];
    s32 fadeFlags; /* +0x13A0: bit 0 selects fade in */
} TalkBalloonTableOther;

#define gTalkBalloonsOther (*(TalkBalloonTableOther *) gNpcBalloonRecords)

void messageFrameDimSet(f32 alpha);

/* Frame fade: fadeStep moves one step per frame up to 10 while the play channel is 0 and fadeFlags bit 0 is set, else down to 0; the frame alpha is fadeStep / 10 when it is not zero. */
void messageFrameDimUpdate(void) {
    f32 frameAlpha;
    s32 fadeIn;

    if (gTalkBalloonsOther.playChannel == 0 && (gTalkBalloonsOther.fadeFlags & 1)) {
        fadeIn = 1;
    } else {
        fadeIn = 0;
    }
    if (fadeIn != 0) {
        if (gTalkBalloonsOther.fadeStep < 10) {
            gTalkBalloonsOther.fadeStep++;
        }
    } else {
        if (gTalkBalloonsOther.fadeStep > 0) {
            gTalkBalloonsOther.fadeStep--;
        }
    }
    frameAlpha = gTalkBalloonsOther.fadeStep / 10.0f;
    if (frameAlpha != 0.0f) {
        messageFrameDimSet(frameAlpha);
    }
}

/* Returns the index of the first free balloon slot (active == 0), or -1 when all 24 are in use. */
s32 balloonSlotFindFree(void) {
    s32 index;

    for (index = 0; index < 24; index++) {
        if (gTalkBalloons.effectSlots[index].active == 0) {
            return index;
        }
    }
    return -1;
}

/* Returns 1 when game loop runtime flag 0x800 is set, else 0. */
s32 balloonLoopFlagTest(void)
{
  if ((gGameLoopRuntime.loopFlags & 0x800) != 0)
  {
    return 1;
  }
  return 0;
}

GamePhaseBlock *stateBlockGet();

/* Returns 1 while the game state word of stateBlockGet is 3. */
s32 gameStateIsPlace(void) {
    return stateBlockGet()->gameState == 3;
}

/* Maps the source origin to the screen origin for the layout mode in gMessageWindowKindData: mode 1 maps X only and sets Y to 50; mode 2 maps both axes. */
void messageWindowOriginCentre(f32 *originOut, f32 *originIn) {
    switch (*(s8 *) gMessageWindowKindData) {
    case 1:
        originOut[0] = dptofp(dpsub(256.0, dpmul(fptodp(originIn[0]), 0.5)));
        originOut[1] = 50.0f;
        break;
    case 2:
        originOut[0] = dptofp(dpsub(256.0, dpmul(fptodp(originIn[0]), 0.5)));
        originOut[1] = dptofp(dpsub(224.0, dpmul(fptodp(originIn[1]), 0.5)));
        break;
    }
}

extern unsigned char gEventWindowOrigins[32];

/* Copies the origin pair at gEventWindowOrigins + originIndex * 8 into *origin. */
void eventWindowOriginGet(WindowOrigin *origin, s32 originIndex) {
    *origin = *(WindowOrigin *) (gEventWindowOrigins + originIndex * 8);
}

typedef struct VoicePrefixText5 {
    unsigned char text[5];
} VoicePrefixText5;

extern const unsigned char gEventVoicePrefixText[8];
char *strcat(char *destination, const char *source);

/* Writes the 5-byte literal of gEventVoicePrefixText at pathBuffer, then appends pathSuffix (strcat). */
void eventVoicePathBuild(char *pathBuffer, const char *pathSuffix) {
    *(VoicePrefixText5 *) pathBuffer = *(VoicePrefixText5 *) gEventVoicePrefixText;
    strcat(pathBuffer, pathSuffix);
}

extern unsigned char gMessageMode[];

/* Returns the message mode byte gMessageMode[0]. */
u8 messageModeGet(void) {
    return gMessageMode[0];
}

/* Sets the message mode byte gMessageMode[0]. */
void messageModeSet(s32 newMode) {
    gMessageMode[0] = newMode;
}

/* One 0xC-byte row of the face cache table (nine rows): the face key at 0x0, the picture word at 0x4 and a use count at 0x8. */
typedef struct FaceCacheSlot {
    s32 faceKey;
    s32 picture; /* +0x4: the picture word, gFaceCachePictures[3 * row] */
    s8 useCount;
} FaceCacheSlot;

extern FaceCacheSlot gFaceCacheSlots[];

/* Empties the nine rows of the face cache. */
void faceCacheClear(void) {
    memset(gFaceCacheSlots, 0, 0x6C);
}

extern s32 gFaceCachePictures[];
s32 faceCacheRowFind(s32 faceKey);
s32 faceCacheFindMostUsed(void);
s32 xcBlockClear();
s32 xcLoadFile();
void faceCacheSetPicture(FaceCacheAssignment *assignment);

/* Returns the picture word of the face with faceKey. When the face has no row yet, it takes a free row (key 0) or the most used row and starts loading the picture with xcLoadFile into 0x00980000 + row * 0x19800. */
s32 *faceCacheGet(s32 faceKey) {
    s32 callArgs[8];
    s32 row;

    row = faceCacheRowFind(faceKey);
    if (row >= 0) {
        return &gFaceCachePictures[row * 3];
    }
    row = faceCacheRowFind(0);
    if (row < 0) {
        row = faceCacheFindMostUsed();
    }
    xcBlockClear(callArgs);
    callArgs[0] = 2;
    callArgs[1] = faceKey;
    callArgs[2] = 0x00980000 + ((row * 3 * 17) << 11);
    callArgs[3] = (s32) faceCacheSetPicture;
    xcLoadFile(callArgs);
    gFaceCacheSlots[row].faceKey = faceKey;
    gFaceCacheSlots[row].picture = 0;
    gFaceCacheSlots[row].useCount = 1;
    return &gFaceCacheSlots[row].picture;
}

s32 faceCacheRowFind();

/* Load callback: stores the loaded face picture in the picture word of its row. */
void faceCacheSetPicture(FaceCacheAssignment *assignment)
{
  s32 row;
  row = faceCacheRowFind(assignment->faceKey);
  gFaceCachePictures[row * 3] = assignment->picture;
}

/* Returns the row of faceKey among the nine face cache rows, or -1 when it has none. */
s32 faceCacheRowFind(s32 faceKey) {
    s32 index;

    for (index = 0; index < 9; index++) {
        if (gFaceCacheSlots[index].faceKey == faceKey) {
            return index;
        }
    }
    return -1;
}

/* Adds one to the use count of every row that holds a face. */
void faceCacheTick(void) {
    s32 rowIndex;
    FaceCacheSlot *cacheRow;

    cacheRow = gFaceCacheSlots;
    for (rowIndex = 0; rowIndex < 9; rowIndex++) {
        if (cacheRow->faceKey != 0) {
            cacheRow->useCount += 1;
        }
        cacheRow++;
    }
}

/* Clears the use count of the row whose picture word is at slotKey, so that row is the last to be replaced. */
void faceCacheRelease(void *slotKey) {
    s32 index;

    for (index = 0; index < 9; index++) {
        if (&gFaceCacheSlots[index].picture == slotKey) {
            gFaceCacheSlots[index].useCount = 0;
            return;
        }
    }
}

/* Returns the face cache row with the highest use count (the first one on a tie), the next to be replaced. */
s32 faceCacheFindMostUsed(void)
{
  s32 rowIndex;
  s32 bestIndex;
  s32 slotUseCount;
  s32 bestCount;
  FaceCacheSlot *cacheRow;
  bestIndex = 0;
  rowIndex = 1;
  bestCount = gFaceCacheSlots[0].useCount;
  cacheRow = &gFaceCacheSlots[1];
  do
  {
    slotUseCount = cacheRow->useCount;
    cacheRow++;
    if (bestCount < slotUseCount)
    {
      bestCount = slotUseCount;
      bestIndex = rowIndex;
    }
    rowIndex += 1;
  }
  while (rowIndex < 9);
  return bestIndex;
}

char gNativeTagMsg[] = "Msg";

char gNativeTagSel[] = "Sel";

char gNativeTagSys[] = "Sys";

MessageModeLabelRef gMessageModeLabelRef = { &gTalkOwnerBlock[8] };

char gNoticeAmountFormat[] = "%d";

char gStreamNameReu[] = "reu";

char gStreamNameDin[] = "din";

char gStreamNameZeb[] = "zeb";

char gStreamNameAsh[] = "ash";

char gStreamNameAll[] = "all";

char gStreamNameCan[] = "can";

char gStreamNameMiy[] = "miy";

char gStreamNameJrr[] = "jrr";

char gStreamNameCha[] = "cha";

char gStreamNameKos[] = "kos";

char gStreamNameZig[] = "zig";

char gStreamNameMom[] = "mom";

char gStreamNameJin[] = "jin";

char gStreamNameShi[] = "shi";

short gGameBootMode = 0;

/* .rodata: the named constants after that literal, in address order. */
const unsigned char gEventVoicePrefixText[8] = "mev\\";

const unsigned char gDebugTextListFormat[48] = "$prop0;<s0>%s                       \\n$prop0;%s";

/* JP: $colc0c020;▽$colc0c0c0;
 * EN: Down-pointing triangle marker (cursor) in colour $colc0c020;, then colour reset $colc0c0c0; */
const unsigned char gDebugCursorMarkerText[32] = "$colc0c020;\xa2" "\xa6" "$colc0c0c0;";

TalkNativeRow gExtalkNativeTable[4] = {
    { gNativeTagMsg, sbNativeBalloonOpen, 0, gNativeNameExit, sbNativeStopOwnedEntries, 1 },
    { gNativeNameMsgWait, sbNativeQueryOwnedEntry, 1, gNativeNameKeyWait, sbNativeKeyWait, 1 },
    { gNativeNameNpclenGet, sbNativeNpcDistance, 1, gNativeNameHearReserve, sbNativeHearReserve, 1 },
    { gNativeNameScaleReserve, sbNativeScaleReserve, 1, 0, 0, 0 },
};

TalkNativeRow gTalkNativeTable[6] = {
    { gNativeTagMsg, sbNativeTalkWindowOpen, 0, gNativeNameThink, sbNativeThoughtWindowOpen, 0 },
    { gNativeTagSys, sbNativeSystemWindowOpen, 0, gNativeTagSel, sbNativeSelectBoxOpen, 1 },
    { gNativeNameSelResult, sbNativeSelectResult, 0, gNativeNamePosReserve, vmArgSetFloatPair, 2 },
    { gNativeNameEvtMsg, sbNativeEvtMsgPlay, 0, gNativeNameEvtScr, sbNativeEventPictureShow, 1 },
    { gNativeNameEvtEnd, sbNativeEventEnd, 0, gNativeNameDebSlot, sbNativeDebugValueEdit, 0 },
    { gNativeNameSlot, sbNativeSlotSelect, 1, 0, 0, 0 },
};

/* .data: the byte block of eventWindowOriginGet and the face cache table (its inner label stays an address). */
unsigned char gEventWindowOrigins[32] = {
    0, 0, 52, 67, 0, 0, 0, 66,
    0, 0, 160, 65, 0, 0, 0, 66,
    0, 0, 52, 67, 0, 128, 172, 67,
    0, 0, 160, 65, 0, 128, 172, 67
};

FaceCacheSlot gFaceCacheSlots[9] = { 0 };

unsigned char gNpcBalloonRecords[16];
unsigned char gTalkWindowStepBlock[176];
unsigned char gEventTopWindowStepArea[176];
unsigned char gEventPictureFadePair[8];
unsigned char gNextWindowSetup[24];
unsigned char gNoticeTextBufferArea[264];
unsigned char gEventVoicePath[32];



typedef struct EventPictureRecord {
    unsigned char unk_00[8];
    s32 textureSet; /* +0x08: texture set word of the loaded picture file */
} EventPictureRecord;

static s32 gEventPictureTextureSet;

/* Clears the texture set word of the current event picture (gEventPictureTextureSet). */
void eventPictureReset(void) {
    gEventPictureTextureSet = 0;
}

typedef struct EventPictureCdRequest {
    s32 channel;
    s32 recordId;
    s32 fileLoadAddress;
    void (*callback)();
    unsigned char unmodeled_10[112];
} EventPictureCdRequest;

void xglCdFileRequestClear(EventPictureCdRequest *request);
s32 xglCdReadRecordPrepare(EventPictureCdRequest *request);
void eventPictureLoaded(EventPictureRecord *pictureRecord);

/*
 * Queues a CD read of the picture file recordId into address 0x9FF800 on channel 1. eventPictureLoaded is the
 * read callback. Returns the address of gEventPictureTextureSet.
 */
s32 eventPictureRequest(s32 recordId) {
    EventPictureCdRequest pictureReadRequest;

    xglCdFileRequestClear(&pictureReadRequest);
    pictureReadRequest.channel = 1;
    pictureReadRequest.recordId = recordId;
    pictureReadRequest.callback = eventPictureLoaded;
    pictureReadRequest.fileLoadAddress = 0x9FF800;
    xglCdReadRecordPrepare(&pictureReadRequest);
    gEventPictureTextureSet = 0;
    return (s32) &gEventPictureTextureSet;
}

/* CD read callback of eventPictureRequest: stores the texture set word (+0x08) of the picture file that was read. */
void eventPictureLoaded(EventPictureRecord *pictureRecord) {
    gEventPictureTextureSet = pictureRecord->textureSet;
}

typedef short s16;

typedef struct EventPictureSwitch {
    s16 enabled;
    s16 disabled;
    s32 activeSwitchIndex;
} EventPictureSwitch;

/* Enables or disables the event picture fade: a nonzero switchIndex enables it and records the picture word; zero disables it. */
void eventPictureFadeEnable(EventPictureSwitch *pictureFade, s32 switchIndex) {
    if (switchIndex != 0) {
        pictureFade->activeSwitchIndex = switchIndex;
        pictureFade->enabled = 1;
        pictureFade->disabled = 0;
        return;
    }
    pictureFade->enabled = 0;
    pictureFade->disabled = 1;
}

typedef struct EventPictureHandle {
    s32 textureSet;
} EventPictureHandle;

typedef struct EventPictureFade {
    s16 enabled;
    s16 level;
    EventPictureHandle *fadeObject;
} EventPictureFade;

/*
 * One step of the event picture fade: while enabled the level rises by 8 up to 128, otherwise it falls by 8 down to 0.
 * Nothing changes until the picture file has arrived (its textureSet is set).
 */
void eventPictureFadeStep(EventPictureFade *fade) {
    if (fade->fadeObject == 0) {
        return;
    }
    if (fade->fadeObject->textureSet == 0) {
        return;
    }
    if (fade->enabled != 0) {
        if (fade->level < 128) {
            fade->level += 8;
            if (fade->level > 128) {
                fade->level = 128;
            }
        }
        return;
    }
    if (fade->level > 0) {
        fade->level -= 8;
        if (fade->level < 0) {
            fade->level = 0;
        }
    }
}

typedef struct EventPictureHandleView {
    void *textureSet;
} EventPictureHandleView;

typedef struct EventPictureFadeView {
    s16 enabled;
    union {
        s16 fadeLevel;
    } level;
    EventPictureHandleView *fadeObject;
} EventPictureFadeView;

extern s32 gEventPictureFadePacket[36];

extern u16 gFontClutBase[];
void xglPacketTextureTrans(void *textureSet);
void xglPacketScratchBegin(void);
void xglPacketScratchGetBatch(GsAdPair **quadsOut, s32 **countOut);
void xglPacketScratchFlush(void);

typedef struct GsAdPacket9 {
    GsAdPair pairs[9];
} GsAdPacket9;

/*
 * Draws one fade sprite: uploads the fade's texture set, then appends a 9-pair packet built from the gEventPictureFadePacket
 * template (grey 0x808080 with the fade level as alpha) to the scratchpad batch.
 */
void eventPictureFadeDraw(EventPictureFadeView *fade) {
    GsAdPair *scratchQuads;
    s32 *batchQuadCount;
    GsAdPair *scratchTemplate;

    if (fade->fadeObject == 0) {
        return;
    }
    if (fade->fadeObject->textureSet == 0) {
        return;
    }
    xglPacketTextureTrans(fade->fadeObject->textureSet);
    xglPacketScratchBegin();
    xglPacketScratchGetBatch(&scratchQuads, &batchQuadCount);
    scratchTemplate = (GsAdPair *) gEventPictureFadePacket;
    scratchTemplate[4].data = (fade->level.fadeLevel << 24) | 0x808080;
    scratchTemplate[0].data = 0x24220000 | (gFontClutBase[0] << 5) | ((u64) 0xC800 << 19);
    *(GsAdPacket9 *) (scratchQuads + *batchQuadCount) = *(GsAdPacket9 *) scratchTemplate;
    *batchQuadCount += 9;
    xglPacketScratchFlush();
}

/* Template of the fade packet read by eventPictureFadeDraw (pairs of words, 8 bytes each). */
s32 gEventPictureFadePacket[36] = {
    0, 0, 6, 0, 68, 0, 66, 0,
    822083584, 1, 78, 0, 350, 0, 0, 0,
    0, 0, 1, 0, 0, 0, 3, 0,
    1912631296, -1, 12, 0, 469770240, 0, 3, 0,
    -1912565760, -1, 4, 0
};
