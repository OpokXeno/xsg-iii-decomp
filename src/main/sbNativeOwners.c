#include "common.h"
#include "main/sb_vm.h"

typedef int s32;

typedef signed char s8;

void sbEventHandlersClear(void);
s32 sbClearVmTables();
s32 memset(s32 *, s32, s32);

/* [0] the number of the place file loaded in buffer 0, [1] the key of the battle script loaded in buffer 1 (0: empty). */
static s32 gSbLoadedFiles[2];

/* Forgets both loaded files, clears the event handler words and the VM tables (part of the full game reset). */
void sbNativeOwnersReset(void) {
    memset(gSbLoadedFiles, 0, 8);
    sbEventHandlersClear();
    sbClearVmTables();
}

extern SbNativeMethod gSbCfmapNativeTable[];
extern SbNativeMethod gSbDebugNativeTable[];
extern SbNativeMethod gSbMathNativeTable[];
extern SbNativeMethod gSbObjxNativeTable[];
extern SbNativeMethod gSbRuntimeNativeTable[];
extern SbNativeMethod gSbSoundNativeTable[];

/* Clears the event handler words and the VM tables, then registers the six base native owners (deb, runtime, objx, cfmap,
   math, sound). The loaded file numbers survive, so the buffers can be linked again. */
void sbNativeOwnersInit(void) {
    sbEventHandlersClear();
    sbClearVmTables();
    sbNativeOwnerAdd("deb", gSbDebugNativeTable);
    sbNativeOwnerAdd("runtime", gSbRuntimeNativeTable);
    sbNativeOwnerAdd("objx", gSbObjxNativeTable);
    sbNativeOwnerAdd("cfmap", gSbCfmapNativeTable);
    sbNativeOwnerAdd("math", gSbMathNativeTable);
    sbNativeOwnerAdd("sound", gSbSoundNativeTable);
}

/* Registers the deb and sound owners again. */
void sbNativeOwnersAddExtra(void) {
    sbNativeOwnerAdd("deb", gSbDebugNativeTable);
    sbNativeOwnerAdd("sound", gSbSoundNativeTable);
}

/* Returns the identity of a loaded script file: 0 the place file number, 1 the battle script key (0 when empty). Not an
   owner flag. */
s32 sbLoadedFileGet(s32 ownerIndex) {
    return gSbLoadedFiles[ownerIndex];
}

extern unsigned char gSbPlaceScriptBuffer[];
extern unsigned char gSbBattleScriptArea[];

/* Returns the native buffer of the given index: 0 is gSbPlaceScriptBuffer, 1 is gSbBattleScriptArea, others 0. */
unsigned char *sbNativeBufferGet(s32 nativeBufferId) {
    unsigned char *nativeBuffer = gSbPlaceScriptBuffer;

    switch (nativeBufferId) {
    case 0:
        break;
    case 1:
        return gSbBattleScriptArea;
    default:
        nativeBuffer = 0;
        break;
    }
    return nativeBuffer;
}

#include "main/xglCdReadQueue.h"
#include "main/xc_decode.h"


struct CdFilePath {
    char path[100];
    char fileName[28];
};

void xglCdFileRequestClear(struct CdFileRequest *fileRequest);
s32 xglCdReadRecordPrepare(struct CdFileRequest *fileRequest);
s32 sprintf(char *destination, const char *format, ...);

/* Loads the place script: builds the file name from fileNumber, reads it on the CD channel into buffer 0
 * (gSbPlaceScriptBuffer) and records the number in gSbLoadedFiles[0]; returns 1 on success. */
s32 sbPlaceScriptLoad(short fileNumber, s32 channel) {
    struct CdFileRequest placeFileRequest;
    struct CdFilePath filePath;
    s32 succeeded;

    sprintf(filePath.fileName, "%04d", fileNumber);
    xcKeyBuildNamedPath(filePath.path, 0x6000000, filePath.fileName);
    xglCdFileRequestClear(&placeFileRequest);
    placeFileRequest.channel = channel;
    placeFileRequest.path = filePath.path;
    placeFileRequest.fileBuffer = gSbPlaceScriptBuffer;
    succeeded = xglCdReadRecordPrepare(&placeFileRequest);
    if (succeeded == 0) {
        gSbLoadedFiles[0] = 0;
        return 0;
    }
    gSbLoadedFiles[0] = fileNumber;
    return 1;
}

/* Loads the battle script of fileKey through channel into buffer 1 (gSbBattleScriptArea) and records fileKey in
 * gSbLoadedFiles[1]; returns 1 on success. */
s32 sbBattleScriptLoad(s32 fileKey, s32 channel) {
    XcLoadCommand battleScriptRequest;
    s32 succeeded;

    xcBlockClear(&battleScriptRequest);
    battleScriptRequest.channel = channel;
    battleScriptRequest.key = fileKey;
    battleScriptRequest.buffer = gSbBattleScriptArea;
    succeeded = xcLoadFile(&battleScriptRequest);
    if (succeeded == 0) {
        gSbLoadedFiles[1] = 0;
        return 0;
    }
    gSbLoadedFiles[1] = fileKey;
    return 1;
}

/* Clears the seven event handler words (0x1C bytes) of the place script. */
void sbEventHandlersClear(void) {
    extern s32 gSbEventHandlers[];
    memset(gSbEventHandlers, 0, 0x1C);
}

/* Stores the entry position of the place script handler for event kind nativeSlotIndex; returns 1. */
s32 sbEventHandlerSet(s32 nativeSlotIndex, s32 nativeSlotWord) {
    extern s32 gSbEventHandlers[];

    gSbEventHandlers[nativeSlotIndex] = nativeSlotWord;
    return 1;
}

extern s32 gSbEventHandlers[];
int sbThreadEnqueue(void *key, int entryPc, SbMessage *message, SbThread *sender);

/* Posts a message of the given kind to the place script thread whose entry position is stored in
 * gSbEventHandlers[kind]; returns 0 when no handler is set. */
s32 sbEventMessagePost(s32 messageKind, s32 messageFirstWord, s32 messageSecondWord) {
    SbMessage message;
    s32 entryPc;

    entryPc = gSbEventHandlers[messageKind];
    if (entryPc == 0) {
        return 0;
    }
    message.kind = messageKind;
    message.args[0] = messageFirstWord;
    message.args[1] = messageSecondWord;
    sbThreadEnqueue(gSbPlaceScriptBuffer, entryPc, &message, 0);
    return 1;
}

unsigned char gSbPlaceScriptBuffer[0x14000];
unsigned char gSbBattleScriptArea[0x10000];
s32 gSbEventHandlers[7];
