/*
 * Battle TU 89: 0x00ab1310..0x00ab1918 (15 functions). Disp model binding, the effect resource reference counts and the string lookups.
 */
#include "common.h"
#include "ov02/battle_text.h"
#include "ov02/robo_res.h"
#include "main/assert_fail.h"
#include "main/runtime.h"

typedef signed char s8;

typedef int s32;

extern const char gDispModelPoolFailMessage[];
extern const char gDispModelSourceFile[];

/* Binding record of a disp model: xcBlockClear zeroes it (0x18 bytes); the fields used here are 0x00..0x10. */
typedef struct DispModelBinding {
    s32 bindStatus;                                     /* 0x00 */
    s8 *name;                                       /* 0x04 */
    s32 dispModelHandle;                                     /* 0x08 */
    s32 unk_0C;                                     /* 0x0C */
    s32 unk_10;                                     /* 0x10 */
} DispModelBinding;

s32 poolBlockTagWordSet();
void xcBlockClear(void *block);
s32 xcLoadToPool();

/* Read-only strings of this file, in address order: the messages and names the functions pass to assertFailed and the table entries. */
const char gDispModelPoolFailMessage[16] = "bSuccess";

const char gDispModelSourceFile[16] = "robo_res.euc.c";

const char gDispModelNotFoundMessage[8] = "adr";

const char gRoboResLoadSizeFormat[32] = "load [%s] bufsize:%dbyte(%dKB)";

const char gRoboResLoadAddressFormat[24] = "load [%s] adr:0x%X";

const char gStringTableNullEntry[8] = "dummy";

const char gRoboResZeroString[16] = "0";

/* Creates the disp model of the name from the pool when no model of that name exists yet. */
void RgDispModelCreateIfMissing(s8 *name) {
    DispModelBinding binding;
    s32 dispModelHandle;

    if (RgDispModelFindByName(name) == 0) {
        xcBlockClear(&binding);
        binding.bindStatus = 0;
        binding.name = name;
        binding.dispModelHandle = 0;
        binding.unk_0C = 0;
        binding.unk_10 = 0;
        dispModelHandle = xcLoadToPool(&binding.bindStatus);
        if (poolBlockTagWordSet(dispModelHandle, 0, name) == 0) {
            assertFailed(gDispModelPoolFailMessage, gDispModelSourceFile, 0x46);
        }
    }
}

extern const char gDispModelNotFoundMessage[];
s32 xcLoadFile();

/* Binds the named record to the disp model handle and loads its file; asserts on a zero handle or a failed pool tag. */
void RgDispModelBindRecord(s8 *name, s32 dispModelHandle) {
    DispModelBinding binding;

    if (dispModelHandle == 0) {
        assertFailed(gDispModelNotFoundMessage, gDispModelSourceFile, 0x4F);
    }
    xcBlockClear(&binding);
    binding.bindStatus = 0;
    binding.name = name;
    binding.dispModelHandle = dispModelHandle;
    binding.unk_0C = 0;
    binding.unk_10 = 0;
    xcLoadFile(&binding.bindStatus);
    if (poolBlockTagWordSet(dispModelHandle, 0, name) == 0) {
        assertFailed(gDispModelPoolFailMessage, gDispModelSourceFile, 0x5A);
    }
}

s32 poolBlockFindByTag(s32 unit, s32 channel, const char *command, s32 timeout);
void RgDispModelBindRecord();

/* Finds the pool entry of modelName and binds it to name. */
void RgDispModelBindNamed(s8 *name, s8 *modelName) {
    s32 dispModelHandle;
    dispModelHandle = poolBlockFindByTag(0, 1, modelName, -1);
    RgDispModelBindRecord(name, dispModelHandle);
}

#include "main/xglCdReadQueue.h"

typedef struct RoboResSlot {
    s8 *name;  /* 0x00 */
    s32 count; /* 0x04 */
} RoboResSlot;

void formatCopyName(char *buffer, s32 size, s8 *dir, s8 *file);
void *bufferAllocThunk(s32 size);
static u64 gRoboResScratchBuffer[32];

/* Loads the named file into a buffer allocated for it and returns that buffer. The path is dirName/fileName, or fileName
 * alone when dirName is null. Asserts when the read request cannot be prepared. */
void *battleFileLoadNew(s8 *dirName, s8 *fileName) {
    struct CdFileRequest fileRequest;
    s32 fileSize;
    void *loadBuffer;
    s32 prepareStatus;

    if (dirName != 0) {
        formatCopyName((char *) gRoboResScratchBuffer, 256, dirName, fileName);
    } else {
        strcpy((char *) gRoboResScratchBuffer, fileName);
    }
    fileSize = xglCdGetAlignedFileSize((char *) gRoboResScratchBuffer);
    debugLogSourcePosition(gDispModelSourceFile, 113, gRoboResLoadSizeFormat, (char *) gRoboResScratchBuffer, fileSize,
                  fileSize / 1024);
    loadBuffer = bufferAllocThunk(fileSize);
    xglCdFileRequestClear(&fileRequest);
    fileRequest.channel = 0;
    fileRequest.path = (char *) gRoboResScratchBuffer;
    fileRequest.fileBuffer = loadBuffer;
    fileRequest.callback = 0;
    fileRequest.callbackParam = 0;
    fileRequest.requestFlags = 1;
    prepareStatus = xglCdReadRecordPrepare(&fileRequest);
    if (prepareStatus == 0) {
        assertFailed(gDispModelPoolFailMessage, gDispModelSourceFile, 131);
    }
    return loadBuffer;
}

/* Loads the named file into loadAddress (the path is dirName/fileName, or fileName alone when dirName is null).
 * Asserts when loadAddress is null or the read request cannot be prepared. */
void battleFileLoadInto(s8 *dirName, s8 *fileName, void *loadAddress) {
    struct CdFileRequest fileRequest;

    if (dirName != 0) {
        formatCopyName((char *) gRoboResScratchBuffer, 256, dirName, fileName);
    } else {
        strcpy((char *) gRoboResScratchBuffer, fileName);
    }
    debugLogSourcePosition(gDispModelSourceFile, 146, gRoboResLoadAddressFormat, (char *) gRoboResScratchBuffer, loadAddress);
    if (loadAddress == 0) {
        assertFailed(gDispModelNotFoundMessage, gDispModelSourceFile, 148);
    }
    xglCdGetAlignedFileSize((char *) gRoboResScratchBuffer);
    xglCdFileRequestClear(&fileRequest);
    fileRequest.channel = 0;
    fileRequest.path = (char *) gRoboResScratchBuffer;
    fileRequest.fileBuffer = loadAddress;
    fileRequest.callback = 0;
    fileRequest.callbackParam = 0;
    if (xglCdReadRecordPrepare(&fileRequest) == 0) {
        assertFailed(gDispModelPoolFailMessage, gDispModelSourceFile, 164);
    }
}

/* Returns the pool handle of the disp model with that name, or 0. */
int RgDispModelFindByName(const char *name) {
    return poolBlockFindByTag(0, 0, name, -1);
}

void poolBlockFreeIf(int dispModel);

/* Looks the disp model up by name and passes its handle to poolBlockFreeIf; asserts when it is missing. */
void RgDispModelSetLocalByName(const char *name) {
    int dispModel;

    dispModel = RgDispModelFindByName(name);
    if (dispModel == 0) {
        assertFailed(gDispModelNotFoundMessage, gDispModelSourceFile, 178);
    }
    poolBlockFreeIf(dispModel);
}

s32 xglCdReadQueuedCount(s32);

/* Nonzero while the CD read queue has entries (argument 3 of xglCdReadQueuedCount). */
s32 RgDispModelIsBusy(void) {
    return xglCdReadQueuedCount(3) != 0;
}

s32 RgDispModelIsBusy();
void xglSleep();

/* Sleeps until the CD read queue is empty. */
void RgDispModelWaitIdle(void) {
    while (RgDispModelIsBusy() != 0) {
        xglSleep();
    }
}

/* The name of the battle unit entryNumber (batUnitNameGet). */
char *battleKeyNameGet(s32 entryNumber) {
    return batUnitNameGet(entryNumber);
}

/* The string table entry, or the empty entry for a negative index. */
char *stringTableEntryGet(s32 stringIndex) {
    if (stringIndex < 0) {
        return (char *) &gStringTableNullEntry;
    }
    return stringTableGet(stringIndex);
}

static s32 gRoboEffectRefs[20];

/* Clears the effect resource reference counts (the ten RoboResSlot entries of gRoboEffectRefs, which holds no
 * battle result). */
void roboEffectRefsReset(void) {
    memset(gRoboEffectRefs, 0, sizeof(gRoboEffectRefs));
}

s32 srsStartResourceLoad();

/* Loads the effect resource of a unit's special move (the second section of its payload) and takes a reference of it. */
void roboExtEffectLoad(void *resultRecord) {
    srsStartResourceLoad(resultRecord, 1);
}

s32 srsReleaseEffectRecordsByResource(s8 *resource, s32 enable);

/* Takes one reference of the slot holding name; a name with no slot takes a free slot and starts its resource load.
 * kept: the (RoboResSlot *) cast of the buffer at each use decides the emitted address code. */
void battleResourceRetain(s8 *name) {
    s32 slotIndex;

    if (name == 0) {
        return;
    }
    for (slotIndex = 0; slotIndex < 10; slotIndex++) {
        if (((RoboResSlot *) gRoboEffectRefs)[slotIndex].count > 0 &&
            ((RoboResSlot *) gRoboEffectRefs)[slotIndex].name == name) {
            ((RoboResSlot *) gRoboEffectRefs)[slotIndex].count =
                ((RoboResSlot *) gRoboEffectRefs)[slotIndex].count + 1;
            return;
        }
    }
    for (slotIndex = 0; slotIndex < 10; slotIndex++) {
        if (((RoboResSlot *) gRoboEffectRefs)[slotIndex].count == 0) {
            ((RoboResSlot *) gRoboEffectRefs)[slotIndex].name = name;
            ((RoboResSlot *) gRoboEffectRefs)[slotIndex].count = 1;
            srsStartResourceLoad(name, 0);
            return;
        }
    }
    assertFailed(gRoboResZeroString, gDispModelSourceFile, 256);
}

/* Releases one reference of the slot holding name; when the last reference drops, releases its effect records and clears the slot. */
void battleResourceRelease(s8 *name) {
    s32 slotIndex;

    if (name == 0) {
        return;
    }
    slotIndex = 0;
    for (;;) {
        if (slotIndex >= 10) {
            return;
        }
        if (((RoboResSlot *) gRoboEffectRefs)[slotIndex].name == name) {
            if (((RoboResSlot *) gRoboEffectRefs)[slotIndex].count == 1) {
                srsReleaseEffectRecordsByResource(((RoboResSlot *) gRoboEffectRefs)[slotIndex].name, 1);
                ((RoboResSlot *) gRoboEffectRefs)[slotIndex].name = 0;
                ((RoboResSlot *) gRoboEffectRefs)[slotIndex].count = 0;
            }
            break;
        }
        slotIndex++;
    }
    if (((RoboResSlot *) gRoboEffectRefs)[slotIndex].count >= 2) {
        ((RoboResSlot *) gRoboEffectRefs)[slotIndex].count--;
    }
}
