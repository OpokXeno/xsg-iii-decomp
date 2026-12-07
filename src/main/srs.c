#include "common.h"
#include "main/xglCdReadQueue.h"
#include "main/srs.h"
#include "main/sv_get_image_item.h"
#include "main/xglDebugFile.h"

typedef int s32;

extern char xglDebFileNameBuffer[];

char *strcpy(char *destination, const char *source);

/* Copies text into the debug file name buffer xglDebFileNameBuffer. */
void xglDebFileNameSet(const char *text) {
    strcpy(xglDebFileNameBuffer, text);
}

int xglDebFileRead(const char *name, void *fileBuffer);

int xglDebFileSize(const char *name);

/* Reads the debug file into fileBuffer; returns its size from xglDebFileSize, or -1 when the read fails. */
int xglDebFileReadSize(void *fileBuffer, const char *name)
{
    if (xglDebFileRead(name, fileBuffer) >= 0) {
        return xglDebFileSize(name);
    }
    return -1;
}

unsigned int strlen(const char *text);

/* Returns the file name stored at +0x14 of an effect file buffer (not a size), or 0 when the name is empty. */
char *srsFileBufferName(char *resource) {
    char *name;

    name = resource + 0x14;
    return (strlen(name) == 0) ? 0 : name;
}

/* Sprintf-shaped varargs callee; the link name of 0x0030E1B8 (test_050.c declares it the same way). */
int sprintf(char *destination, const char *format, ...);

/* Kind-prefix pointer table at 0x004AD6A0 (scaffold data of this TU). */
extern char *srsEffectKindPrefix[4];

/* Formats the stem of effectNo into stemBuffer: the kind prefix from srsEffectKindPrefix, the index, and _sub when
 * withSubNo is set. Kind 3 keys print a 4-digit number; negative keys print an error text. */
void srsFormatEffectStem(int effectNo, char *stemBuffer, int withSubNo)
{
    int effectKind = (effectNo >> 28) & 3;
    int effectIndex = (effectNo >> 12) & 0x3ff;
    int effectSub = effectNo & 0x3ff;

    if (effectNo < 0) {
        sprintf(stemBuffer, "bad effect no:%d", effectNo);
        return;
    }
    if (effectKind == 3) {
        sprintf(stemBuffer, "%s%04d", srsEffectKindPrefix[3], effectNo & 0x0fffffff);
        return;
    }
    if (withSubNo != 0) {
        sprintf(stemBuffer, "%s%03d_%03d", srsEffectKindPrefix[effectKind], effectIndex, effectSub);
        return;
    }
    sprintf(stemBuffer, "%s%03d", srsEffectKindPrefix[effectKind], effectIndex);
}

s32 sefMakeEffectHandle(s32 kind, s32 index, s32 sub);

s32 strcmp(signed char *text, const signed char *other);

extern const signed char gSrsEffectFileExtension[];

/* Parses an effect file name (stem pe, ce, ee or ef, then the index, and a sub number when the name has one) into an effect key. */
s32 srsParseEffectFileName(char *fileName) {
    s32 fileNameLength;
    s32 hasDotExtension;
    s32 suffixMatches;
    s32 stemStart;
    s32 effectKind;
    s32 effectIndex;
    s32 effectSub;

    if (fileName == 0) {
        return 0;
    }
    fileNameLength = strlen(fileName);
    if (fileNameLength == 0) {
        return 0;
    }
    hasDotExtension = fileName[fileNameLength - 4] == '.';
    if (hasDotExtension) {
        suffixMatches = strcmp(fileName + fileNameLength - 3, gSrsEffectFileExtension) == 0;
    } else {
        suffixMatches = fileName[fileNameLength - 4] != '_';
    }
    if (hasDotExtension) {
        stemStart = suffixMatches ? fileNameLength - 9 : fileNameLength - 13;
    } else {
        stemStart = suffixMatches ? fileNameLength - 5 : fileNameLength - 9;
    }
    if (fileName[stemStart] == 'p' && fileName[stemStart + 1] == 'e') {
        effectKind = 0;
    } else if (fileName[stemStart] == 'c' && fileName[stemStart + 1] == 'e') {
        effectKind = 1;
    } else if (fileName[stemStart] == 'e' && fileName[stemStart + 1] == 'e') {
        effectKind = 2;
    } else {
        stemStart -= 1;
        if (fileName[stemStart] == 'e' && fileName[stemStart + 1] == 'f') {
            effectKind = 3;
        } else {
            stemStart += 1;
            effectKind = 0;
        }
    }
    if (effectKind != 3) {
        effectIndex = (fileName[stemStart + 2] - '0') * 100 + (fileName[stemStart + 3] - '0') * 10 + (fileName[stemStart + 4] - '0');
        if (effectIndex < 0) {
            return 0;
        }
        effectSub = 0;
        if (!suffixMatches) {
            effectSub =
                (fileName[stemStart + 6] - '0') * 100 + (fileName[stemStart + 7] - '0') * 10 + (fileName[stemStart + 8] - '0');
        }
    } else {
        effectIndex = (fileName[stemStart + 2] - '0') * 1000 + (fileName[stemStart + 3] - '0') * 100 +
                (fileName[stemStart + 4] - '0') * 10 + (fileName[stemStart + 5] - '0');
        effectSub = 0;
    }
    return sefMakeEffectHandle(effectKind, effectIndex, effectSub);
}

typedef signed char s8;

typedef unsigned int u32;

const s8 gSrsEffectFileSuffixKindThree[8] = ".esp";

const s8 gSrsEffectFileSuffixKindBelowThree[8] = ".esd";

static s8 gSrsEffectNameBuffer[24];

s32 strcat(s8 *stemBuffer, const s8 *format);

/* Returns the file name of effectNo (its stem from srsFormatEffectStem plus .esp for kind 3, .esd otherwise)
 * in a static buffer, or 0 when effectNo is not positive. */
s8 *srsEffectNameGet(s32 effectNo) {
    if (!(effectNo > 0)) {
        return 0;
    }
    srsFormatEffectStem(effectNo, gSrsEffectNameBuffer, 1);
    if (((effectNo >> 0x1C) & 3) == 3) {
        strcat(gSrsEffectNameBuffer, gSrsEffectFileSuffixKindThree);
    } else {
        strcat(gSrsEffectNameBuffer, gSrsEffectFileSuffixKindBelowThree);
    }
    return gSrsEffectNameBuffer;
}

const s8 gSrsAssetFormatCeRepeatTag[16] = "ef\\esd\\%c%c\\%s";

const s8 gSrsAssetFormatCdChars[24] = "ef\\esd\\%c%c%c00\\%s";

const s8 gSrsAssetFormatEfPosition[16] = "ef\\map\\%c%c\\%s";

const s8 gSrsAssetFormatEfFallback[16] = "ef\\map\\%s";

const s8 gSrsAssetFormatNameOnly[16] = "ef\\esp\\%s";

static s8 gSrsAssetNameBuffer[64];

s32 xglCdGetFileSize();

/* Builds the CD path of an effect name in gSrsAssetNameBuffer. A loaded name goes to ef\esd (ce names with a
 * repeated 9 tag use the language tag form, others the first three characters). An unloaded ef name goes to
 * ef\map with the language code, or to the plain ef\map path when that file is missing. Any other name goes to ef\esp. */
char *srsBuildAssetName(char *name, s32 isLoaded)
{
    s8 nameSixthChar;
    s8 nameSeventhChar;
    u32 position;

    if (isLoaded != 0) {
        if (name[0] == 'c' && name[1] == 'e' && (nameSixthChar = name[6]) == '9' && (nameSeventhChar = name[7]) == nameSixthChar && name[8] == nameSeventhChar) {
            position = xglGetLanguageCode(0);
            sprintf(gSrsAssetNameBuffer, gSrsAssetFormatCeRepeatTag, position, (position >> 8) & 0xFFFF, name);
        } else {
            sprintf(gSrsAssetNameBuffer, gSrsAssetFormatCdChars, name[0], name[1], name[2], name);
        }
    } else if (name[0] == 'e' && name[1] == 'f') {
        position = xglGetLanguageCode(0);
        sprintf(gSrsAssetNameBuffer, gSrsAssetFormatEfPosition, position, (position >> 8) & 0xFFFF, name);
        if (xglCdGetFileSize(gSrsAssetNameBuffer) < 0) {
            sprintf(gSrsAssetNameBuffer, gSrsAssetFormatEfFallback, name);
        }
    } else {
        sprintf(gSrsAssetNameBuffer, gSrsAssetFormatNameOnly, name);
    }
    return gSrsAssetNameBuffer;
}

s8 *srsEffectNameGet(s32 effectNo);

char *srsBuildAssetName(char *name, s32 isLoaded);

s32 srsClassifyEffectKey(s32);

/* Returns the CD asset path of effectNo: its file name from srsEffectNameGet, resolved by srsBuildAssetName with
 * isLoaded set when srsClassifyEffectKey returns 0. Returns 0 when there is no file name. */
signed char *srsEffectPrepare(int effectNo) {
    s8 *effectName;
    s32 assetLoadResult;

    effectName = srsEffectNameGet(effectNo);
    if (effectName != 0) {
        assetLoadResult = srsClassifyEffectKey(effectNo);
        return (signed char *) srsBuildAssetName(effectName, assetLoadResult == 0);
    }
    return 0;
}

/* Kind-0 keys with index 300 to 340 move to the first key of their group of 16, ((key - 1) & ~0xF) + 1;
 * other keys are returned unchanged. */
s32 srsNormalizeEffectKey(s32 effectKey)
{
  u32 effectIndex;
  effectIndex = (effectKey >> 0xC) & 0x3FF;
  if ((!((effectKey >> 0x1C) & 3)) && ((effectIndex - 0x12C) < 0x29U))
  {
    effectKey = ((effectKey - 1) & (~0xF)) + 1;
  }
  return effectKey;
}

/* Maps a kind-0 key whose index is 300..340 to effectSlot (key - 1) & 0xF; any other key gives 100. */
int srsGetEffectSlot(int effectKey)
{
    u32 effectIndex = (effectKey >> 12) & 0x3ff;
    int effectSlot = 100;

    if (((effectKey >> 28) & 3) == 0 && (effectIndex - 300) < 41) {
        effectSlot = (effectKey - 1) & 0xf;
    }
    return effectSlot;
}

/* Load state of a fixed-buffer file record (type lists 2 and 3). */
typedef enum SrsFixedFileState {
    SRS_FIXED_FILE_NOT_LOADED,
    SRS_FIXED_FILE_LOADED
} SrsFixedFileState;

/* One 40-byte record of a file that srsStartEffectLoad reads into a fixed buffer; record n belongs to type list n + 2. */
typedef struct SrsFixedFileRecord {
    s32 fileLoadAddress;
    s32 effectKey;
    char name[0x14];
    s32 fileSize;
    s32 inUse;
    SrsFixedFileState loadedState;
} SrsFixedFileRecord;

/* The records of the two fixed-buffer effect files (type lists 2 and 3); nothing to do with battle windows. */
static SrsFixedFileRecord gSrsFixedFileRecords[2];

/* Index (0 or 1) of the fixed-buffer record that srsStartEffectLoad tries next. */
static s32 gSrsNextFixedRecord;

void srsResetPackage(void);

void srsReleaseFileByName(s8 *name, s32 value);

void srsReleaseFixedFileByName(s8 *name, s32 value);

void *memset(void *destination, s32 value, unsigned int size);

/* Resets the effect file loaders: clears both fixed-buffer records, sets their load addresses, restarts the record index,
 * resets the package of list 0 and the CD command flags (srsResetPackage) and releases all effects of both groups
 * (srsReleaseFileByName and srsReleaseFixedFileByName with a null name). */
void srsResetLoaders(void) {
    memset(gSrsFixedFileRecords, 0, 0x50);
    gSrsFixedFileRecords[0].fileLoadAddress = 0xA1C000;
    gSrsFixedFileRecords[1].fileLoadAddress = 0xA4E000;
    gSrsNextFixedRecord = 0;
    srsResetPackage();
    srsReleaseFileByName(0, 1);
    srsReleaseFixedFileByName(0, 1);
}

s32 xglCdReadQueuedCount(s32);

s32 xglCdControlThread();

/* Runs xglCdControlThread while xglCdReadQueuedCount(3) reports queued CD requests. */
void xglCdWaitControl(void) {
    while (xglCdReadQueuedCount(3) != 0) {
        xglCdControlThread();
    }
}

void svImageListRelease();

extern s32 gCdPrimaryCommandSent;

extern s32 gCdSecondaryCommandSent;

void svRegisterResourceFile(s32, s32 *);

/* What svRegisterResourceFile registers for a loaded file: the buffer, the name and the effect key. */
typedef struct LoadedFile {
    s32 fileBuffer;
    s32 name;
    s32 key;
} LoadedFile;

/* CD read completion: command channels 0 and 1 store the loaded buffer address (the request's ownerBuffer) in their command flag; other channels (2 and 3) mark their fixed-buffer record loaded and register it as type list 2 or 3. */
void srsFixedReadComplete(CdFileRequest *fileRequest) {
    LoadedFile loadedFile;
    s32 requestChannel;

    requestChannel = fileRequest->callbackParam;
    switch (requestChannel) {
    case 0:
        gCdPrimaryCommandSent = fileRequest->ownerBuffer;
        return;
    case 1:
        gCdSecondaryCommandSent = fileRequest->ownerBuffer;
        return;
    }
    svImageListRelease(requestChannel);
    loadedFile.fileBuffer = gSrsFixedFileRecords[fileRequest->callbackParam - 2].fileLoadAddress;
    loadedFile.name = (s32) gSrsFixedFileRecords[fileRequest->callbackParam - 2].name;
    requestChannel = fileRequest->callbackParam;
    gSrsFixedFileRecords[requestChannel - 2].loadedState = SRS_FIXED_FILE_LOADED;
    loadedFile.key = gSrsFixedFileRecords[requestChannel - 2].effectKey;
    svRegisterResourceFile(requestChannel, (s32 *) &loadedFile);
}

/* Classifies an effect key from its kind (bits 28-29) and index (bits 12-21): 0 for none, 1 and 2 for the two file kinds, 3 for kind 3. */
s32 srsClassifyEffectKey(s32 effectNo) {
    s32 effectKind;
    s32 effectIndex;

    effectKind = (effectNo >> 28) & 3;
    effectIndex = (effectNo >> 12) & 0x3FF;
    if (effectKind == 2) {
        return 0;
    }
    if (effectKind == 3) {
        return 3;
    }
    if (effectKind == 1) {
        if (effectIndex == 100) {
            return 1;
        }
        if ((unsigned int) (effectIndex - 320) < 7) {
            return 2;
        }
        if ((unsigned int) (effectIndex - 330) < 5) {
            return 2;
        }
    }
    if (effectKind == 0) {
        if ((unsigned int) (effectIndex - 300) < 100) {
            return 1;
        }
        if ((unsigned int) (effectIndex - 1) < 10) {
            return 2;
        }
        if ((unsigned int) (effectIndex - 101) < 4) {
            return 2;
        }
        if ((unsigned int) (effectIndex - 500) < 301) {
            return 2;
        }
    }
    return 0;
}

extern SvTypeList svResourceTypeLists[];

void srsFormatEffectStem(int effectNo, char *buffer, int flag);

int strncmp(const char *left, const char *right, unsigned int length);

/* Finds the entry of a type list whose name starts with the stem of effectId; *effectTypeKind receives the list's release flag (typeKind). */
SvTypeListEntry *svFindEffectEntryByStem(int typeListIndex, int effectId, int *effectTypeKind);

#define SV_TYPE_LIST_COUNT 44        /* mapper slots in svResourceTypeLists */

#define SV_TYPE_ENTRY_COUNT 140   /* entries of one SvTypeList */

/* Returns the first type list from index 2 that holds an entry for effectNo, 0 for the skipped effect kinds and -1 when none does. */
int svFindEffectMapperIndex(int effectNo) {
    int effectKind;
    unsigned int effectIndex;
    int typeListIndex;

    effectKind = (effectNo >> 28) & 3;
    effectIndex = (effectNo >> 12) & 0x3FF;
    if (effectKind == 0 && (effectIndex - 300) < 100) {
        return 0;
    }
    if (effectKind == 1 && effectIndex == 100) {
        return 0;
    }
    for (typeListIndex = 2; typeListIndex < SV_TYPE_LIST_COUNT; typeListIndex++) {
        if (svResourceTypeLists[typeListIndex].fileAddress != 0 &&
            svFindEffectEntryByStem(typeListIndex, effectNo, 0) != 0) {
            return typeListIndex;
        }
    }
    return -1;
}

/* Finds the entry of a type list whose name starts with the stem of effectId; *effectTypeKind receives the list's release flag (typeKind). */
SvTypeListEntry *svFindEffectEntryByStem(int typeListIndex, int effectId, int *effectTypeKind) {
    SvTypeList *typeList;
    SvTypeListEntry *matchedEntry;
    char stem[0x100];
    int entryIndex;

    if (effectId == 0) {
        return 0;
    }
    typeList = &svResourceTypeLists[typeListIndex];
    srsFormatEffectStem(effectId, stem, 1);
    for (entryIndex = 0; entryIndex < SV_TYPE_ENTRY_COUNT; entryIndex++) {
        if (typeList->entries[entryIndex].used != 0 &&
            typeList->entries[entryIndex].resourceKind == 5 &&
            typeList->entries[entryIndex].name != (char *) -1) {
            if (strncmp(stem, typeList->entries[entryIndex].name, strlen(stem)) ==
                0) {
                if (effectTypeKind != 0) {
                    *effectTypeKind = typeList->releaseWhenUnused;
                }
                return &typeList->entries[entryIndex];
            }
        }
    }
    return 0;
}




void srsFixedReadComplete();

/* Starts loading the named effect into the next free fixed-buffer record (type list 2 or 3); 1 when it is loaded or queued, 0 otherwise. */
s32 srsStartEffectLoad(char *effectName, s32 waitForRead) {
    CdFileRequest fileRequest;
    char *assetPath;
    s32 nextRecordNumber;
    s32 effectNo = srsParseEffectFileName(effectName);
    s32 firstRecordNumber = gSrsNextFixedRecord;

    if (srsClassifyEffectKey(effectNo) != 0) {
        return 0;
    }
    if (gSrsFixedFileRecords[0].effectKey == effectNo || gSrsFixedFileRecords[1].effectKey == effectNo) {
        return 1;
    }
    assetPath = srsBuildAssetName(effectName, 1);
    do {
        SrsFixedFileRecord *candidateRecord = &gSrsFixedFileRecords[gSrsNextFixedRecord];
        nextRecordNumber = (gSrsNextFixedRecord + 1) & 1;
        if (candidateRecord->inUse == 0 || svResourceTypeLists[gSrsNextFixedRecord + 2].userCount == 0) {
            s32 alignedFileSize = xglCdGetAlignedFileSize(assetPath);
            xglCdFileRequestClear(&fileRequest);
            fileRequest.path = assetPath;
            fileRequest.fileBuffer = (void *) candidateRecord->fileLoadAddress;
            fileRequest.callback = (void (*)(void *)) srsFixedReadComplete;
            fileRequest.callbackParam = gSrsNextFixedRecord + 2;
            fileRequest.channel = 0;
            if (!xglCdReadRecordPrepare(&fileRequest)) {
                return 0;
            }
            strcpy(candidateRecord->name, effectName);
            candidateRecord->effectKey = effectNo;
            candidateRecord->fileSize = alignedFileSize;
            candidateRecord->inUse = 1;
            candidateRecord->loadedState = 0;
            if (waitForRead) {
                xglCdWaitControl();
            }
            gSrsNextFixedRecord = (gSrsNextFixedRecord + 1) & 1;
            return 1;
        }
        gSrsNextFixedRecord = nextRecordNumber;
    } while (firstRecordNumber != nextRecordNumber);
    return 0;
}

s32 srsStartEffectLoad(char *name, s32 wait);

/* Starts loading the effect named by effectNo (srsEffectNameGet), waiting for the read when waitForRead is nonzero. */
void srsLoadEffectByKey(s32 effectNo, s32 waitForRead) {
    s8 *effectName;

    effectName = srsEffectNameGet(effectNo);
    srsStartEffectLoad((char *) effectName, waitForRead);
}

s32 srsGetEffectLoadState(s32 effectNo);

/* Returns the loaded state of the fixed-buffer record of the effect that srsParseEffectFileName names. */
s32 srsGetEffectLoadStateByName(s8 *effectName) {
    return srsGetEffectLoadState(srsParseEffectFileName(effectName));
}

/* Returns the loaded state of the fixed-buffer record of one effect, 0 when neither record holds it. */
s32 srsGetEffectLoadState(s32 effectNo) {
    if (effectNo > 0) {
        if (gSrsFixedFileRecords[0].effectKey == effectNo) {
            return gSrsFixedFileRecords[0].loadedState;
        }
        if (gSrsFixedFileRecords[1].effectKey == effectNo) {
            return gSrsFixedFileRecords[1].loadedState;
        }
    }
    return 0;
}

/* Clears one 40-byte fixed-buffer record of gSrsFixedFileRecords. */
void srsFixedRecordClear(s32 recordNumber) {
    gSrsFixedFileRecords[recordNumber].effectKey = 0;
    gSrsFixedFileRecords[recordNumber].name[0] = 0;
    gSrsFixedFileRecords[recordNumber].fileSize = 0;
    gSrsFixedFileRecords[recordNumber].inUse = 0;
}

s32 sefReleaseOwnerEffects();

/* Releases or counts the files of the two fixed-buffer lists (svResourceTypeLists 2 and 3) for effectKey (-1 means all); a shouldRelease of 1 releases them. */
s32 srsReleaseFixedFiles(s32 effectKey, s32 shouldRelease) {
    s32 recordNumber;
    if (effectKey < 0) {
        s32 summedTypeEntries = 0;
        for (recordNumber = 0; recordNumber < 2; recordNumber++) {
            if (svResourceTypeLists[recordNumber + 2].fileAddress != 0) {
                if (svResourceTypeLists[recordNumber + 2].userCount != 0) {
                    if (shouldRelease == 1) {
                        sefReleaseOwnerEffects(effectKey);
                        svImageListRelease(recordNumber + 2);
                        srsFixedRecordClear(recordNumber);
                    } else {
                        summedTypeEntries += svResourceTypeLists[recordNumber + 2].userCount;
                    }
                } else {
                    svImageListRelease(recordNumber + 2);
                    srsFixedRecordClear(recordNumber);
                }
            }
        }
        return summedTypeEntries;
    } else {
        for (recordNumber = 0; recordNumber < 2; recordNumber++) {
            if (svResourceTypeLists[recordNumber + 2].effectKey == effectKey) {
                if (svResourceTypeLists[recordNumber + 2].userCount != 0) {
                    if (shouldRelease == 1) {
                        sefReleaseOwnerEffects(effectKey);
                        svImageListRelease(recordNumber + 2);
                        srsFixedRecordClear(recordNumber);
                        break;
                    }
                    return svResourceTypeLists[recordNumber + 2].userCount;
                }
                svImageListRelease(recordNumber + 2);
                srsFixedRecordClear(recordNumber);
                break;
            }
        }
        return 0;
    }
}

s32 srsReleaseFixedFiles(s32, s32);

/* Releases (value 1) or counts the fixed-buffer files of the effect named by name, or of all of them when name
 * is null (srsReleaseFixedFiles). */
void srsReleaseFixedFileByName(s8 *name, s32 effectFlagValue) {
    s32 effectIndex;

    effectIndex = -1;
    if (name != 0) {
        effectIndex = srsParseEffectFileName(name);
    }
    srsReleaseFixedFiles(effectIndex, effectFlagValue);
}

/* Registers an already loaded effect file in a free svResourceTypeLists slot from 4 to 43 (an earlier file with the same key is released first); 1 when it is loaded or queued, 0 otherwise. */
s32 srsStartResourceLoad(s32 resourceHandle, s32 argument) {
    s32 loadedFileFields[4];
    char *assetName;
    s32 effectKey;
    s32 typeListNumber;

    if (resourceHandle != 0) {
        assetName = srsFileBufferName((char *) resourceHandle);
        if (assetName != 0) {
            effectKey = srsParseEffectFileName(assetName);
            for (typeListNumber = 0; typeListNumber < 40; typeListNumber++) {
                if (svResourceTypeLists[typeListNumber + 4].fileAddress != 0 && svResourceTypeLists[typeListNumber + 4].effectKey == effectKey) {
                    if (svResourceTypeLists[typeListNumber + 4].fileAddress == resourceHandle) {
                        return 1;
                    }
                    svImageListRelease(typeListNumber + 4);
                    break;
                }
            }
            for (typeListNumber = 0; typeListNumber < 40; typeListNumber++) {
                if (svResourceTypeLists[typeListNumber + 4].fileAddress == 0) {
                    loadedFileFields[0] = resourceHandle;
                    loadedFileFields[1] = (s32) assetName;
                    loadedFileFields[2] = effectKey;
                    loadedFileFields[3] = argument;
                    svRegisterResourceFile(typeListNumber + 4, loadedFileFields);
                    return 1;
                }
            }
        }
    }
    return 0;
}

s32 srsStartResourceLoad(s32, s32);

/* Registers the loaded file and returns the result of srsStartResourceLoad; unused_arg1 is ignored. */
s32 srsRegisterFileResult(s32 effectHandleIndex, s32 unused_arg1, s32 effectHandleValue) {
    return srsStartResourceLoad(effectHandleIndex, effectHandleValue);
}

/* Registers the loaded file like srsRegisterFileResult and discards the result; unused_arg1 is ignored. */
void srsRegisterFile(s32 effectHandleIndex, s32 unused_arg1, s32 effectHandleValue) {
    srsStartResourceLoad(effectHandleIndex, effectHandleValue);
}

/* Releases or counts the svResourceTypeLists slots 4 to 43 whose effect key (pendingCount) matches effectKey (-1 means all). */
s32 srsReleaseEffectRecordsByKey(s32 effectKey, s32 shouldRelease) {
    s32 typeListNumber;
    if (effectKey < 0) {
        s32 summedTypeEntries = 0;
        for (typeListNumber = 0; typeListNumber < 40; typeListNumber++) {
            if (svResourceTypeLists[typeListNumber + 4].fileAddress != 0) {
                if (svResourceTypeLists[typeListNumber + 4].userCount != 0) {
                    if (shouldRelease == 1) {
                        sefReleaseOwnerEffects(effectKey);
                        svImageListRelease(typeListNumber + 4);
                    } else {
                        summedTypeEntries += svResourceTypeLists[typeListNumber + 4].userCount;
                    }
                } else {
                    svImageListRelease(typeListNumber + 4);
                }
            }
        }
        return summedTypeEntries;
    } else {
        s32 idIsKindThree = ((effectKey >> 28) & 3) == 3;
        s32 summedTypeEntries = 0;
        s32 recordMatches = 0;
        for (typeListNumber = 0; typeListNumber < 40; typeListNumber++) {
            if (((svResourceTypeLists[typeListNumber + 4].effectKey >> 28) & 3) == 3 && !idIsKindThree) {
                if (svFindEffectEntryByStem(typeListNumber + 4, effectKey, 0)) {
                    recordMatches = 1;
                }
            } else {
                if (svResourceTypeLists[typeListNumber + 4].effectKey == effectKey) {
                    recordMatches = 1;
                }
            }
            if (recordMatches) {
                if (svResourceTypeLists[typeListNumber + 4].userCount != 0) {
                    if (shouldRelease == 1) {
                        sefReleaseOwnerEffects(effectKey);
                        svImageListRelease(typeListNumber + 4);
                        if (!idIsKindThree) {
                            return summedTypeEntries;
                        }
                    } else {
                        if (!idIsKindThree) {
                            return svResourceTypeLists[typeListNumber + 4].userCount;
                        }
                        summedTypeEntries += svResourceTypeLists[typeListNumber + 4].userCount;
                    }
                } else {
                    svImageListRelease(typeListNumber + 4);
                    if (!idIsKindThree) {
                        return summedTypeEntries;
                    }
                }
            }
            recordMatches = 0;
        }
        return summedTypeEntries;
    }
}

s32 srsReleaseEffectRecordsByKey(s32, s32);

/* Releases (value 1) or counts the effect records of the effect named by name, or of all of them when name
 * is null (srsReleaseEffectRecordsByKey with key -1). */
void srsReleaseFileByName(s8 *name, s32 effectFlagValue) {
    s32 effectIndex;

    effectIndex = -1;
    if (name != 0) {
        effectIndex = srsParseEffectFileName(name);
    }
    srsReleaseEffectRecordsByKey(effectIndex, effectFlagValue);
}

/* Releases or counts the svResourceTypeLists slots 4 to 43 for resourceHandle (0 means all). */
s32 srsReleaseEffectRecordsByResource(s32 resourceHandle, s32 shouldRelease) {
    s32 typeListNumber;
    if (resourceHandle == 0) {
        s32 summedTypeEntries = 0;
        for (typeListNumber = 0; typeListNumber < 40; typeListNumber++) {
            if (svResourceTypeLists[typeListNumber + 4].fileAddress != 0) {
                if (svResourceTypeLists[typeListNumber + 4].userCount != 0) {
                    if (shouldRelease == 1) {
                        sefReleaseOwnerEffects(svResourceTypeLists[typeListNumber + 4].effectKey);
                        svImageListRelease(typeListNumber + 4);
                    } else {
                        summedTypeEntries += svResourceTypeLists[typeListNumber + 4].userCount;
                    }
                } else {
                    svImageListRelease(typeListNumber + 4);
                }
            }
        }
        return summedTypeEntries;
    } else {
        for (typeListNumber = 0; typeListNumber < 40; typeListNumber++) {
            if (svResourceTypeLists[typeListNumber + 4].fileAddress == resourceHandle) {
                if (svResourceTypeLists[typeListNumber + 4].userCount != 0) {
                    if (shouldRelease == 1) {
                        sefReleaseOwnerEffects(svResourceTypeLists[typeListNumber + 4].effectKey);
                        svImageListRelease(typeListNumber + 4);
                        break;
                    }
                    return svResourceTypeLists[typeListNumber + 4].userCount;
                }
                svImageListRelease(typeListNumber + 4);
                break;
            }
        }
        return 0;
    }
}

char *srsEffectKindPrefix[4] = { "pe", "ce", "ee", "ef" };

char xglDebFileNameBuffer[256] = { 0 };

const signed char gSrsEffectFileExtension[4] = "esp";

s32 gCdPrimaryCommandSent = 0;

s32 gCdSecondaryCommandSent = 0;


typedef unsigned char u8;
typedef short s16;
extern s32 gCdPrimaryCommandSent;
extern s32 gCdSecondaryCommandSent;
void xcBlockClear(void *block);
void xcLoadToPool();
void xglCdWaitControl();

struct CdCommandRecord {
    /* 0x00 */ s32 commandStatus;
    /* 0x04 */ s32 command;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8 *commandData;
    /* 0x10 */ s32 commandMode;
};

/* Queues the primary and secondary CD read commands (completion: srsFixedReadComplete), each one only while its
 * gCd*CommandSent flag is 0, then waits with xglCdWaitControl. */
void xglCdSetupControlRecords(void) {
    struct CdCommandRecord primaryRecord;
    struct CdCommandRecord secondaryRecord;

    if (gCdPrimaryCommandSent == 0) {
        xcBlockClear(&primaryRecord.commandStatus);
        primaryRecord.command = 0x04000001;
        primaryRecord.commandData = (u8 *) srsFixedReadComplete;
        primaryRecord.commandStatus = 0;
        primaryRecord.unk08 = 0;
        primaryRecord.commandMode = 0;
        xcLoadToPool(&primaryRecord.commandStatus);
    }
    if (gCdSecondaryCommandSent == 0) {
        xcBlockClear(&secondaryRecord.commandStatus);
        secondaryRecord.command = 0x04000002;
        secondaryRecord.commandData = (u8 *) srsFixedReadComplete;
        secondaryRecord.commandMode = 1;
        secondaryRecord.commandStatus = 0;
        secondaryRecord.unk08 = 0;
        xcLoadToPool(&secondaryRecord.commandStatus);
    }
    xglCdWaitControl();
}

extern s16 gSrsPackageUserCount[];
s32 sefReleaseOwnerEffects();

/* Resets the package list: releases the owner effects while gSrsPackageUserCount[0] is nonzero (it is the user
 * count of list 0, svResourceTypeLists[0].userCount, at 0x475628), releases type list 0
 * with svImageListRelease(0) and clears both CD command-sent flags. */
void srsResetPackage(void) {
    if (gSrsPackageUserCount[0] != 0) {
        sefReleaseOwnerEffects(-1);
    }
    svImageListRelease(0);
    gCdPrimaryCommandSent = 0;
    gCdSecondaryCommandSent = 0;
}

/* Empty CD completion callback. */
void xglCdEmptyCallback(void) {

}
