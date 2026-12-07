#include "common.h"

#include "main/xgl_render.h"
void xglFontFlush(void);
void njPlaneDrawMessage343(XglPacket *packet);
void njPlaneDrawMessageZTest(XglPacket *packet);
extern XglRenderStateBlock gRenderStateBlock;

typedef int s32;

/* Selects the final packet callback in slot 19 of the render state block: njPlaneDrawMessageZTest for
 * mode 1, njPlaneDrawMessage343 otherwise. The font is flushed before and after.
 * kept: the goto skips the second store; an if/else form changes the emitted code. */
void xglFontSelectFinalCallback(s32 finalCallbackMode) {
    xglFontFlush();
    if (finalCallbackMode != 0) {
        if (finalCallbackMode == 1) {
            if (gRenderStateBlock.finalPacketCallbacks[19] != njPlaneDrawMessageZTest) {
                gRenderStateBlock.finalPacketCallbacks[19] = njPlaneDrawMessageZTest;
            }
            goto done;
        }
    }
    if (gRenderStateBlock.finalPacketCallbacks[19] != njPlaneDrawMessage343) {
        gRenderStateBlock.finalPacketCallbacks[19] = njPlaneDrawMessage343;
    }
done:
    xglFontFlush();
}

typedef unsigned char u8;

extern s32 gGameLoopRuntimeFlag[];

/* Clears word 0 of the runtime flag table (gGameLoopRuntimeFlag); the game loop paths in tu065, tu066 and EventViewer call it. */
void gameClearRuntimeFlag(void) {
    gGameLoopRuntimeFlag[0] = 0;
}

s32 vmArgGet(s32 vm, s32 argIndex);
signed char doorStateGet(s32 index);
void doorStateSet(s32 index, s32 value);
s32 messageTextGet(s32 messageId);
s32 talkWindowPrintf(s32 text, s32 arg);
void seVoiceStartDefault(s32 id);

/* Native seg.addrOn: argument 1 is the Segment Address door (1..15), argument 2 the kind (1 found, 2 named, 3 decoded;
 * messages 340..342). A kind below 4 is written as the new state of the door first. The message window of the kind
 * (talkWindowPrintf plays no movie) sets *playResult (kind 1 stores the kind, kinds 2 and 3 store 1). Returns 1. */
s32 sbNativeSegAddrOn(s32 vm, s32 *playResult) {
    s32 doorKind;
    s32 doorNumber;
    s32 doorGetNumber;
    s32 oldDoorState;
    s32 doorSetNumber;
    s32 messageText;

    doorKind = vmArgGet(vm, 2);
    doorNumber = vmArgGet(vm, 1);
    doorGetNumber = vmArgGet(vm, 1);
    oldDoorState = doorStateGet(doorGetNumber - 1);
    if (doorKind < 4) {
        doorSetNumber = vmArgGet(vm, 1);
        doorStateSet(doorSetNumber - 1, doorKind);
    }
    switch (doorKind) {
    case 1:
        messageText = messageTextGet(340);
        if (talkWindowPrintf(messageText, doorNumber) != 0) {
            if (oldDoorState != doorKind) {
                seVoiceStartDefault(12);
            }
            *playResult = doorKind;
        }
        break;
    case 2:
        messageText = messageTextGet(341);
        if (talkWindowPrintf(messageText, doorNumber) != 0) {
            *playResult = 1;
        }
        break;
    case 3:
        messageText = messageTextGet(342);
        if (talkWindowPrintf(messageText, doorNumber) != 0) {
            if (oldDoorState != doorKind) {
                seVoiceStartDefault(39);
            }
            *playResult = 1;
        }
        break;
    }
    return 1;
}

/* Native seg.getAddrOn: reads the state byte of the door (argument 1) - 1 and drops the value. */
void sbNativeSegGetAddrOn(s32 vm) {
    s32 byteRow;

    byteRow = vmArgGet(vm, 1);
    doorStateGet(byteRow - 1);
}

extern u8 gDatabaseEntryFlags[];

/* Native seg.getComplete: returns 1 when bit 0x10 of gDatabaseEntryFlags[0] is set (all fifteen doors complete), else 0. */
s32 sbNativeSegGetComplete(void) {
    if ((gDatabaseEntryFlags[0] & 0x10) != 0) {
        return 1;
    }
    return 0;
}

s32 databaseEntrySetStage(s32 count, s32 index);

/* Native database.setFlag: when the entry number (argument 1) is positive, returns databaseEntrySetStage(count, index) with the index from argument 2; else 0. */
s32 sbNativeDatabaseSetFlag(s32 vm) {
    s32 callCount;
    s32 callIndex;
    s32 callResult;

    callCount = vmArgGet(vm, 1);
    callIndex = vmArgGet(vm, 2);
    callResult = 0;
    if (callCount > 0) {
        callResult = databaseEntrySetStage(callCount, callIndex);
    }
    return callResult;
}

/* Native database.getComplete: returns 2 when bit 0x4 of gDatabaseEntryFlags[0] is set, else 1 when bit 0x2 is set, else 0. */
s32 sbNativeDatabaseGetComplete(void) {
    if ((gDatabaseEntryFlags[0] & 4) != 0) {
        return 2;
    }
    if ((gDatabaseEntryFlags[0] & 2) != 0) {
        return 1;
    }
    return 0;
}

extern u8 gModelViewerSeenFlags[];

/* Native modelviewer.setFlag: when gDatabaseEntryFlags[flagIndex] is zero, marks gModelViewerSeenFlags[flagIndex] with bit 2. The second
 * argument is read and dropped. */
s32 sbNativeModelViewerSetFlag(s32 vm) {
    s32 flagIndex;

    flagIndex = vmArgGet(vm, 1);
    vmArgGet(vm, 2);
    /* kept: the signed char view keeps the flag load signed; the u8 view changes the emitted load. */
    if (((signed char *) gDatabaseEntryFlags)[flagIndex] == 0) {
        gModelViewerSeenFlags[flagIndex] |= 2;
    }
    return 1;
}

/* gRenderGlobalFadeCallback (+0x70, the global fade callback) and gRenderVideoModeBytes (+0x80, the video mode bytes) are fields of
   gRenderStateBlock (xgl_render.c). */
extern s32 gRenderGlobalFadeCallback[];
extern u8 gRenderVideoModeBytes[];
