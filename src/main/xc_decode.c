#include "common.h"
#include "main/xglDebugFile.h"
#include "main/runtime.h"
#include "main/poolBlock.h"
#include "main/xglCdReadQueue.h"
#include "main/xc_decode.h"
#include "main/assert_fail.h"
#include "shared.h"

void *memset(void *s, int c, unsigned int n);

#define XC_HEADER_MAGIC 0x6358

/* The header of one XC block: the magic word, a version word that must be 1, and a flag at +0x0C that selects the long payload at +0x40. */
typedef struct XcBlockEnvelope {
    u16 magic;                          /* +0x00: XC_HEADER_MAGIC */
    u16 version;                        /* +0x02 */
    s32 copyLength;                 /* +0x04: copied to the stream length */
    unsigned char unmodeled_08[4];
    s16 useLongForm;                  /* +0x0C: nonzero selects longFormPayload */
    unsigned char unmodeled_0E[2];
    unsigned char shortFormPayload[0x30];        /* +0x10: the short payload */
    unsigned char longFormPayload[0];       /* +0x40: the long payload */
} XcBlockEnvelope;

/* A stream copy request: source and destination pointers, the byte count, and the copied count written back at +0x10. */
typedef struct XcStream {
    u8 *sourceAddress;                            /* +0x00 */
    s32 copyLength;                          /* +0x04 */
    u8 *destinationAddress;                            /* +0x08 */
    s32 unk_0C; /* copied from the request to the decoder's stream; no decoder reads it */
    s32 copied;                         /* +0x10 */
} XcStream;

/* One 0x14-byte entry of the key table at gXcKeyRecords: a masked key, a string table indexed by the low 16 bits of a key, and the largest valid index. */
typedef struct XcKeyRecord {
    u32 key;                        /* +0x00: key bits selected by XC_KEY_ID_MASK */
    const char **indexedTable;      /* +0x04: string table; entry 0 is the key's prefix */
    const char *suffix;             /* +0x08: appended after the name; returned by xcKeyRecordSuffix */
    s16 maxIndex;                   /* +0x0C: xcKeyRecordName accepts it, xcKeyFindByName's search stops before it */
    unsigned char unmodeled_0E[2];  /* +0x0E */
    s32 appendText;                    /* +0x10: nonzero appends the packed text in xcKeyRecordBaseName */
} XcKeyRecord;

extern XcKeyRecord gXcKeyRecords[];

#define XC_KEY_RECORD_COUNT 0x26
#define XC_KEY_ID_MASK 0x7FFF0000
#define XC_KEY_INDEX_MASK 0xFFFF

extern const char *gXcMdlMapCfNames[];
extern const char *gXcMdlMapCfTstNames[];
extern const char *gXcMdlMapCfChkNames[];

#define XC_TABLE_END 284

static char sXcLabelBuffer[64];
extern const char gXcEmptyText[];

const char gXcEmptyText[4] = "";
const char gXcTSuffixText[4] = ".t";


/* Copies the table at gXcMdlMapCfNames into gXcMdlMapCfTstNames and gXcMdlMapCfChkNames, skipping entry 0. */
void xcLoadTablesReset(void) {
    u32 i;

    for (i = 1; i < XC_TABLE_END; i++) {
        gXcMdlMapCfTstNames[i] = gXcMdlMapCfNames[i];
        gXcMdlMapCfChkNames[i] = gXcMdlMapCfNames[i];
    }
}

/* Prints the debug label of a key (any key, not only movies: a yellow "$XXXXXXXX[name suffix]") into sXcLabelBuffer via sprintf (the table string at the key and the suffix, with defaults for missing entries) and returns the buffer. */
char *xcFormatKeyLabel(u32 key) {
    char *name = (char *)xcKeyRecordName(key);
    char *suffixText = (char *)xcKeyRecordSuffix(key);

    sprintf(sXcLabelBuffer, "\033[33m$%08X[%s%s]\033[m", key, name ? name : "Unknown", suffixText ? suffixText : gXcEmptyText);
    return sXcLabelBuffer;
}


/* Searches the key-table records (every record when key is 0, else the one whose key matches) for a table string at index 1 or later equal to name, and returns that record key plus the index; 0 when none is found or the "NULL" check fails. */
int xcKeyFindByName(const char *name, unsigned int key) {
    XcKeyRecord *record;
    s32 i;
    u32 recordIndex;

    if (name == 0) {
        return 0;
    }
    if (strcasecmp(name, "NULL") == 0) {
        return 0;
    }
    for (recordIndex = 0; recordIndex < XC_KEY_RECORD_COUNT; recordIndex++) {
        record = &gXcKeyRecords[recordIndex];
        if (key == 0 || record->key == key) {
            for (i = 1; i < record->maxIndex; i++) {
                if (strcmp(record->indexedTable[i], name) == 0) {
                    return record->key + i;
                }
            }
        }
    }
    return 0;
}

/* Looks up the record whose key matches the id bits of key and returns its table string at the index in the low 16 bits; 0 when key is 0, unmatched or past maxIndex. */
char *xcKeyRecordName(int key) {
    u32 recordId = key & XC_KEY_ID_MASK;
    s32 index = key & XC_KEY_INDEX_MASK;
    u32 i;
    XcKeyRecord *record;

    if (key == 0) {
        return 0;
    }
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        record = &gXcKeyRecords[i];
        if (record->key == recordId) {
            if (record->maxIndex < index) {
                return 0;
            }
            return (char *)record->indexedTable[index];
        }
    }
    return 0;
}

static char sXcNameBuffer[64];
char *strcpy(char *destination, const char *source);
char *strcat(char *destination, const char *source);
void *xcLanguageFolder(void);

/* Copies the first string of the key record's table into sXcNameBuffer and appends the packed text when the record flag at +0x10 is set; returns the buffer, or 0 when key is 0 or unmatched. */
char *xcKeyRecordBaseName(unsigned int key) {
    u32 recordId = key & XC_KEY_ID_MASK;
    u32 i;
    XcKeyRecord *record = gXcKeyRecords;
    char *result = 0;
    char *nameBuffer;

    if (key == 0) {
        return result;
    }
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == recordId) {
            nameBuffer = sXcNameBuffer;
            strcpy(nameBuffer, record->indexedTable[0]);
            if (record->appendText != 0) {
                strcat(nameBuffer, (char *)xcLanguageFolder());
            }
            return nameBuffer;
        }
        record++;
    }
    return result;
}

/* Returns the suffix word of the key-table record whose key matches the id bits of key; 0 when key is 0 or unmatched. */
int xcKeyRecordSuffix(unsigned int key) {
    u32 recordId = key & XC_KEY_ID_MASK;
    u32 i;
    XcKeyRecord *record;

    if (key == 0) {
        return 0;
    }
    record = gXcKeyRecords;
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == recordId) {
            return (int)record->suffix;
        }
        record++;
    }
    return 0;
}

/* Writes the name for key into buffer: the record's first string, the packed text when its flag at +0x10 is set, the table string at the key's low 16 bits, then the record's suffix string. Returns buffer, or 0 when key is 0, unmatched or past maxIndex. */
s32 xcKeyBuildFilePath(char *buffer, s32 key) {
    s32 index = key & XC_KEY_INDEX_MASK;
    u32 i;
    XcKeyRecord *record;

    buffer[0] = 0;
    if (key == 0) {
        return 0;
    }
    record = gXcKeyRecords;
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == (key & XC_KEY_ID_MASK)) {
            if (record->maxIndex < index) {
                return 0;
            }
            strcpy(buffer, record->indexedTable[0]);
            if (record->appendText != 0) {
                strcat(buffer, (char *)xcLanguageFolder());
            }
            strcat(buffer, record->indexedTable[index]);
            strcat(buffer, record->suffix);
            return (s32)buffer;
        }
        record++;
    }
    return 0;
}

/* Writes the name for key into buffer: the record's first string, the packed text when its flag at +0x10 is set, then suffix and the record's suffix string. Returns buffer, or 0 when key is 0 or unmatched or past maxIndex. */
int xcKeyBuildNamedPath(char *buffer, int key, char *suffix) {
    u32 recordId = key & XC_KEY_ID_MASK;
    s32 index = key & XC_KEY_INDEX_MASK;
    u32 i;
    XcKeyRecord *record;

    buffer[0] = 0;
    if (key == 0) {
        return 0;
    }
    record = gXcKeyRecords;
    for (i = 0; i < XC_KEY_RECORD_COUNT; i++) {
        if (record->key == recordId) {
            if (record->maxIndex < index) {
                return 0;
            }
            strcpy(buffer, record->indexedTable[0]);
            if (record->appendText != 0) {
                strcat(buffer, (char *)xcLanguageFolder());
            }
            strcat(buffer, suffix);
            strcat(buffer, record->suffix);
            return (s32)buffer;
        }
        record++;
    }
    return 0;
}

/* Clears the 0x18-byte command block at clearedBlock. */
void xcBlockClear(void *clearedBlock) {
    memset(clearedBlock, 0, 0x18);
}

void xcTagBlockAndNotify(CdFileRequest *request);
void xcRunCompletionCallback(CdFileRequest *request);

/* Queues a read of the file named by command->key into command->buffer. Returns 0 when the key has no name, else the
 * result of xglCdReadRecordPrepare. */
int xcLoadFile(XcLoadCommand *command) {
    char name[0x80];
    CdFileRequest fileRequest;

    if (xcKeyBuildFilePath(name, command->key) == 0) {
        return 0;
    }
    xglCdFileRequestClear(&fileRequest);
    fileRequest.channel = command->channel;
    fileRequest.path = name;
    fileRequest.fileBuffer = command->buffer;
    fileRequest.callback = (command->flags & XC_LOAD_FLAG_TAG_BLOCK) ? (void (*)(void *))xcTagBlockAndNotify
                                              : (void (*)(void *))xcRunCompletionCallback;
    fileRequest.callbackParam = command->callbackParam;
    fileRequest.requestFlags = command->flags;
    fileRequest.requestKey = command->key;
    fileRequest.ownerBuffer = (s32)command->buffer;
    fileRequest.completionCallback = command->completionCallback;
    return xglCdReadRecordPrepare(&fileRequest);
}

/* Like xcLoadFile, but into a pool block allocated for the file. Returns the block, or 0 when the name, size,
 * allocation or queueing fails. */
void *xcLoadToPool(XcLoadCommand *command) {
    char name[0x80];
    CdFileRequest fileRequest;
    void *fileBuffer;
    s32 fileSize;

    if (xcKeyBuildFilePath(name, command->key) == 0) {
        return 0;
    }
    fileSize = xglCdGetAlignedFileSize(name);
    if (fileSize < 0) {
        return 0;
    }
    fileBuffer = poolBlockAlloc(fileSize);
    if (fileBuffer == 0) {
        return 0;
    }
    xglCdFileRequestClear(&fileRequest);
    fileRequest.channel = command->channel;
    fileRequest.path = name;
    fileRequest.fileBuffer = fileBuffer;
    fileRequest.callback = (void (*)(void *))xcTagBlockAndNotify;
    fileRequest.callbackParam = command->callbackParam;
    fileRequest.requestFlags = command->flags;
    fileRequest.requestKey = command->key;
    fileRequest.ownerBuffer = (s32)fileBuffer;
    fileRequest.completionCallback = command->completionCallback;
    if (xglCdReadRecordPrepare(&fileRequest) == 0) {
        poolBlockFree(fileBuffer);
        return 0;
    }
    return fileBuffer;
}

static unsigned char gXcLanguageFolderText[8];

/* Formats the language folder prefix (e.g. "us\") of a file name into gXcLanguageFolderText (a language folder buffer, no
 * MPEG involved): the two code bytes of xglGetLanguageCode(0), then a backslash. Returns the buffer. */
void *xcLanguageFolder(void) {
    u32 packed;

    packed = xglGetLanguageCode(0);
    sprintf(gXcLanguageFolderText, "%c%c\\", packed, (packed >> 8) & 0xFFFF);
    return gXcLanguageFolderText;
}

/* Read-completion handler: calls the request's completion callback when one is set. */
void xcRunCompletionCallback(CdFileRequest *request) {
    void (*completionCallback)();

    completionCallback = request->completionCallback;
    if (completionCallback != 0) {
        completionCallback();
    }
}

/* Read-completion handler for pool-backed loads: tags the owner pool block with the request key (tag word 0; it
 * releases nothing), then calls the completion callback with the request. */
void xcTagBlockAndNotify(CdFileRequest *request) {
    void (*completionCallback)();

    poolBlockTagWordSet((void *)request->ownerBuffer, 0, request->requestKey);
    completionCallback = request->completionCallback;
    if (completionCallback != 0) {
        completionCallback(request);
    }
}

s32 xcDecodeLzShortStream(XcStream *stream);

s32 xcLocatePayload(void **selectedPayload, XcBlockEnvelope *envelope);
s32 xcStreamCopy(XcStream *stream);
s32 xcDecodeLz12BitB(XcStream *stream);
s32 xcDecodeLzLongStream(XcStream *stream);
s32 xcDecodeLzTwoBitStream(XcStream *stream);

#define XC_VERSION_COPY 0x0001
#define XC_VERSION_LZ_12BIT 0x0101
#define XC_VERSION_LZ_12BIT_B 0x0201
#define XC_VERSION_LZ_16BIT 0x0301
#define XC_VERSION_LZ_TWO_BIT 0x0401
#define XC_LZ_LITERAL_FLAG 0x80 /* flag-byte bit (MSB first) that marks a literal byte; also selects a short form */

/* XC header dispatcher: validates the envelope at request->sourceAddress, builds a local stream (payload, length, destination) and runs the decoder selected by the envelope version; the copied count goes to request->copied and the decoder's result is returned (0 for a bad header or unknown version). */
s32 xcBlockDecode(XcStream *request) {
    XcBlockEnvelope *envelope;
    XcStream stream;
    s32 result;

    envelope = (XcBlockEnvelope *)request->sourceAddress;
    if (envelope->magic != XC_HEADER_MAGIC) {
        return 0;
    }
    xcLocatePayload((void **)&stream.sourceAddress, envelope);
    stream.copyLength = envelope->copyLength;
    stream.destinationAddress = request->destinationAddress;
    stream.unk_0C = request->unk_0C;
    stream.copied = 0;
    switch (envelope->version) {
    case XC_VERSION_COPY:
        result = xcStreamCopy(&stream);
        break;
    case XC_VERSION_LZ_12BIT:
        result = xcDecodeLzShortStream(&stream);
        break;
    case XC_VERSION_LZ_12BIT_B:
        result = xcDecodeLz12BitB(&stream);
        break;
    case XC_VERSION_LZ_16BIT:
        result = xcDecodeLzLongStream(&stream);
        break;
    case XC_VERSION_LZ_TWO_BIT:
        result = xcDecodeLzTwoBitStream(&stream);
        break;
    default:
        return 0;
    }
    request->copied = stream.copied;
    return result;
}

/* Version-1 block: copies stream->copyLength bytes from the source to the destination and sets stream->copied to that count. Returns 1. */
s32 xcStreamCopy(XcStream *stream) {
    s32 copyLength;
    s32 bytesRemaining;
    u8 *destinationCursor;
    u8 *sourceCursor;
    s32 copiedByte;

    copyLength = stream->copyLength;
    sourceCursor = stream->sourceAddress;
    destinationCursor = stream->destinationAddress;
    bytesRemaining = copyLength - 1;
    if (copyLength != 0) {
        do {
            copiedByte = *sourceCursor;
            sourceCursor += 1;
            bytesRemaining -= 1;
            *destinationCursor = copiedByte;
            destinationCursor += 1;
        } while (bytesRemaining != -1);
    }
    stream->copied = stream->copyLength;
    return 1;
}

/* LZ-style stream decoder with 12-bit back offsets: each flag byte gives eight items (MSB first). A set bit copies one literal byte; a clear bit reads two bytes holding a 4-bit length (high nibble, plus 3) and a 12-bit offset (0 ends the stream), then copies that many bytes from offset bytes back. The number of bytes written is stored at stream->copied. */
s32 xcDecodeLzShortStream(XcStream *stream) {
    u8 *source = stream->sourceAddress;
    u8 *destination = stream->destinationAddress;
    u32 flags;
    s32 offset;
    u8 *backSource;
    s32 written = 0;
    s32 bit;
    s32 length;

    for (;;) {
        flags = *source++;
        for (bit = 7; bit != -1; bit--) {
            if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                *destination++ = *source++;
                written++;
            } else {
                /* The first byte holds the length (high nibble) and the top four offset bits. */
                offset = *source++;
                length = (offset >> 4) + 3;
                offset = ((offset & 0xF) << 8) | *source++;
                if (offset == 0) {
                    stream->copied = written;
                    return 1;
                }
                written += length;
                backSource = destination - offset;
                while (length-- != 0) {
                    *destination++ = *backSource++;
                }
            }
            flags <<= 1;
        }
    }
}

/* Version 0x0201 block: the same 12-bit LZ decoder as version 0x0101 (xcDecodeLzShortStream). */
s32 xcDecodeLz12BitB(XcStream *stream) {
    return xcDecodeLzShortStream(stream);
}

/* LZ-style stream decoder with 16-bit back offsets: each flag byte gives eight items (MSB first). A set bit copies one literal byte; a clear bit reads a count byte (0 ends the stream, otherwise length - 1) and a little-endian 16-bit offset, then copies count + 1 bytes from offset + 1 bytes back. The number of bytes written is stored at stream->copied. */
s32 xcDecodeLzLongStream(XcStream *stream) {
    u8 *source = stream->sourceAddress;
    u8 *destination = stream->destinationAddress;
    u32 flags;
    u32 offset;
    u8 *backSource;
    s32 written = 0;
    s32 bit;
    s32 length;

    for (;;) {
        flags = *source++;
        for (bit = 7; bit != -1; bit--) {
            if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                *destination++ = *source++;
                written++;
            } else {
                length = *source++;
                if (length == 0) {
                    stream->copied = written;
                    return 1;
                }
                offset = *source++;
                offset |= *source++ << 8;
                offset += 1;
                length++;
                written += length;
                backSource = destination - offset;
                while (length-- != 0) {
                    *destination++ = *backSource++;
                }
            }
            flags <<= 1;
        }
    }
}


/* LZ-style stream decoder with two-bit codes: each flag byte gives eight bits (MSB first). A set bit copies one literal byte. A clear bit is followed by a type bit: a set type bit reads two bytes whose high nibble plus 3 is the copy length and whose low 12 bits are the offset; a clear type bit reads a count byte (0 ends the stream, otherwise length - 1) and a little-endian 16-bit offset. The copy source is offset + 1 bytes back. The number of bytes written is stored at stream->copied. */
s32 xcDecodeLzTwoBitStream(XcStream *stream) {
    u8 *source = stream->sourceAddress;
    u8 *destination = stream->destinationAddress;
    u32 flags;
    s32 offset;
    u8 *backSource;
    s32 written = 0;
    s32 bit;
    s32 length;

    for (;;) {
        flags = *source++;
        for (bit = 7; bit != -1; bit--) {
            if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                *destination++ = *source++;
                written++;
            } else {
                /* The next flag bit selects the short (12-bit offset) form. */
                flags <<= 1;
                bit--;
                if ((flags & XC_LZ_LITERAL_FLAG) != 0) {
                    /* The first byte holds the length (high nibble) and the top four offset bits. */
                    offset = *source++;
                    length = offset >> 4;
                    offset = (offset & 0xF) << 8;
                    offset |= *source++;
                    length += 3;
                } else {
                    length = *source++;
                    if (length == 0) {
                        stream->copied = written;
                        return 1;
                    }
                    offset = *source++;
                    offset |= *source++ << 8;
                    length++;
                }
                offset += 1;
                written += length;
                backSource = destination - offset;
                while (length-- != 0) {
                    *destination++ = *backSource++;
                }
            }
            flags <<= 1;
        }
    }
}


/* Selects the payload of an XC block envelope: the long form when useLongForm is set, else the short form. Returns 1 when the version word is 1. A bad magic clears the payload and returns 0; a null envelope asserts. */
s32 xcLocatePayload(void **selectedPayload, XcBlockEnvelope *envelope) {
    if (envelope == 0) {
        assertFailed("h", "xc_decode.euc.c", 0x17F);
    }
    if (envelope->magic != XC_HEADER_MAGIC) {
        *selectedPayload = 0;
        return 0;
    }
    *selectedPayload = (envelope->useLongForm != 0) ? envelope->longFormPayload : envelope->shortFormPayload;
    return envelope->version == 1;
}

/* Uninitialized data of this file, in address order. */
static char sXcLabelBuffer[64];
static char sXcNameBuffer[64];
static unsigned char gXcLanguageFolderText[8];

/* .data: the name tables (pointers into the string pool of the other TUs) and the key records (XcKeyRecord). */
extern const char gXcNameMdlMapCf[];
extern const char gXcNameE3CIT01[];
extern const char gXcNameE3CIT02[];
extern const char gXcNameE3CIT03[];
extern const char gXcNameE3CIT04[];
extern const char gXcNameE3CIT05[];
extern const char gXcNameE3CIT06[];
extern const char gXcNameE3CIT07[];
extern const char gXcNameE3CIT08[];
extern const char gXcNameE3CIT09[];
extern const char gXcNameE3CIT10[];
extern const char gXcNameE3CIT11[];
extern const char gXcNameE3DOU01[];
extern const char gXcNameE3DOU02[];
extern const char gXcNameE3DOU03[];
extern const char gXcNameE3DOU04[];
extern const char gXcNameE3DOU05[];
extern const char gXcNameE3DOU06[];
extern const char gXcNameE3DOU07[];
extern const char gXcNameE3DOU08[];
extern const char gXcNameE3DOU09[];
extern const char gXcNameE3DOU10[];
extern const char gXcNameE3DOU11[];
extern const char gXcNameE3DOU12[];
extern const char gXcNameE3DYU01[];
extern const char gXcNameE3DYU02[];
extern const char gXcNameE3DYU03[];
extern const char gXcNameE3DYU04[];
extern const char gXcNameE3DYU05[];
extern const char gXcNameE3DYU06[];
extern const char gXcNameE3DYU07[];
extern const char gXcNameE3DYU08[];
extern const char gXcNameE3DYU09[];
extern const char gXcNameE3DYU10[];
extern const char gXcNameE3DYU11[];
extern const char gXcNameE3DYU12[];
extern const char gXcNameE3DYU13[];
extern const char gXcNameE3ELS01[];
extern const char gXcNameE3ELS02[];
extern const char gXcNameE3ELS03[];
extern const char gXcNameE3ELS04[];
extern const char gXcNameE3ELS05[];
extern const char gXcNameE3ELS06[];
extern const char gXcNameE3ELS07[];
extern const char gXcNameE3ELS08[];
extern const char gXcNameE3ELS09[];
extern const char gXcNameE3ELS10[];
extern const char gXcNameE3HAK01[];
extern const char gXcNameE3HAK02[];
extern const char gXcNameE3HAK03[];
extern const char gXcNameE3HAK04[];
extern const char gXcNameE3HAK05[];
extern const char gXcNameE3HAK06[];
extern const char gXcNameE3HAK07[];
extern const char gXcNameE3HAK08[];
extern const char gXcNameE3HAK09[];
extern const char gXcNameE3HAK10[];
extern const char gXcNameE3HAK11[];
extern const char gXcNameE3HAK12[];
extern const char gXcNameE3HAK13[];
extern const char gXcNameE3HAK14[];
extern const char gXcNameE3HAK15[];
extern const char gXcNameE3HAK16[];
extern const char gXcNameE3HAK17[];
extern const char gXcNameE3HAK18[];
extern const char gXcNameE3HAK19[];
extern const char gXcNameE3HAK20[];
extern const char gXcNameE3HAK21[];
extern const char gXcNameE3HAK22[];
extern const char gXcNameE3HOS01[];
extern const char gXcNameE3HOS02[];
extern const char gXcNameE3HOS03[];
extern const char gXcNameE3HOS04[];
extern const char gXcNameE3HOS05[];
extern const char gXcNameE3HOS06[];
extern const char gXcNameE3HOS07[];
extern const char gXcNameE3HOS08[];
extern const char gXcNameE3HOS09[];
extern const char gXcNameE3HOS10[];
extern const char gXcNameE3HOS11[];
extern const char gXcNameE3HOS12[];
extern const char gXcNameE3HOS13[];
extern const char gXcNameE3HOS14[];
extern const char gXcNameE3HOS15[];
extern const char gXcNameE3HOS16[];
extern const char gXcNameE3HOS17[];
extern const char gXcNameE3HOS18[];
extern const char gXcNameE3HOS19[];
extern const char gXcNameE3HOS20[];
extern const char gXcNameE3HOS21[];
extern const char gXcNameE3HOS22[];
extern const char gXcNameE3HOS23[];
extern const char gXcNameE3HOS24[];
extern const char gXcNameE3HOS25[];
extern const char gXcNameE3KYM01[];
extern const char gXcNameE3KYM02[];
extern const char gXcNameE3KYO01[];
extern const char gXcNameE3KYO02[];
extern const char gXcNameE3KYO03[];
extern const char gXcNameE3KYO04[];
extern const char gXcNameE3KYO05[];
extern const char gXcNameE3KYO06[];
extern const char gXcNameE3KYO07[];
extern const char gXcNameE3MER01[];
extern const char gXcNameE3MER02[];
extern const char gXcNameE3MER03[];
extern const char gXcNameE3MER04[];
extern const char gXcNameE3MER05[];
extern const char gXcNameE3MER06[];
extern const char gXcNameE3MER07[];
extern const char gXcNameE3MIK01[];
extern const char gXcNameE3MIK02[];
extern const char gXcNameE3MIK03[];
extern const char gXcNameE3MIK04[];
extern const char gXcNameE3MIK05[];
extern const char gXcNameE3MIK06[];
extern const char gXcNameE3MIK07[];
extern const char gXcNameE3MIK08[];
extern const char gXcNameE3MIK09[];
extern const char gXcNameE3MIK10[];
extern const char gXcNameE3MIK11[];
extern const char gXcNameE3MIK12[];
extern const char gXcNameE3MIK13[];
extern const char gXcNameE3MIK14[];
extern const char gXcNameE3MIK15[];
extern const char gXcNameE3MIK16[];
extern const char gXcNameE3MIK17[];
extern const char gXcNameE3MIK18[];
extern const char gXcNameE3MIK19[];
extern const char gXcNameE3MIK20[];
extern const char gXcNameE3MIK21[];
extern const char gXcNameE3MIK22[];
extern const char gXcNameE3MIK23[];
extern const char gXcNameE3MIK24[];
extern const char gXcNameE3MIK25[];
extern const char gXcNameE3MOR01[];
extern const char gXcNameE3MOR02[];
extern const char gXcNameE3MOR03[];
extern const char gXcNameE3MOR04[];
extern const char gXcNameE3MOR05[];
extern const char gXcNameE3MOR06[];
extern const char gXcNameE3MOR07[];
extern const char gXcNameE3MOR08[];
extern const char gXcNameE3MOR09[];
extern const char gXcNameE3MOR10[];
extern const char gXcNameE3MOR11[];
extern const char gXcNameE3MOR12[];
extern const char gXcNameE3MOR13[];
extern const char gXcNameE3MOR14[];
extern const char gXcNameE3MOR15[];
extern const char gXcNameE3MOR16[];
extern const char gXcNameE3MOR17[];
extern const char gXcNameE3MUJ01[];
extern const char gXcNameE3MUJ02[];
extern const char gXcNameE3MUJ03[];
extern const char gXcNameE3MUJ04[];
extern const char gXcNameE3MUJ05[];
extern const char gXcNameE3RAV01[];
extern const char gXcNameE3RAV02[];
extern const char gXcNameE3RAV03[];
extern const char gXcNameE3RAV04[];
extern const char gXcNameE3RAV05[];
extern const char gXcNameE3RAV06[];
extern const char gXcNameE3RAV07[];
extern const char gXcNameE3RAV08[];
extern const char gXcNameE3RAV09[];
extern const char gXcNameE3RAV10[];
extern const char gXcNameE3RAV11[];
extern const char gXcNameE3RAV12[];
extern const char gXcNameE3RAV13[];
extern const char gXcNameE3RAV14[];
extern const char gXcNameE3RAV15[];
extern const char gXcNameE3RAV16[];
extern const char gXcNameE3RAV17[];
extern const char gXcNameE3RAV18[];
extern const char gXcNameE3RAV19[];
extern const char gXcNameE3RAV20[];
extern const char gXcNameE3RAV21[];
extern const char gXcNameE3RAV22[];
extern const char gXcNameE3RAV23[];
extern const char gXcNameE3REN01[];
extern const char gXcNameE3REN02[];
extern const char gXcNameE3REN03[];
extern const char gXcNameE3REN04[];
extern const char gXcNameE3REN05[];
extern const char gXcNameE3REN06[];
extern const char gXcNameE3REN07[];
extern const char gXcNameE3REN08[];
extern const char gXcNameE3REN09[];
extern const char gXcNameE3REN10[];
extern const char gXcNameE3REN11[];
extern const char gXcNameE3REN12[];
extern const char gXcNameE3REN13[];
extern const char gXcNameE3REN14[];
extern const char gXcNameE3REN15[];
extern const char gXcNameE3REN16[];
extern const char gXcNameE3REN17[];
extern const char gXcNameE3REN18[];
extern const char gXcNameE3SYU01[];
extern const char gXcNameE3SYU02[];
extern const char gXcNameE3SYU03[];
extern const char gXcNameE3SYU04[];
extern const char gXcNameE3SYU05[];
extern const char gXcNameE3SYU06[];
extern const char gXcNameE3SYU07[];
extern const char gXcNameE3SYU08[];
extern const char gXcNameE3SYU09[];
extern const char gXcNameE3SYU10[];
extern const char gXcNameE3SYU11[];
extern const char gXcNameE3SYU12[];
extern const char gXcNameE3SYU13[];
extern const char gXcNameE3SYU14[];
extern const char gXcNameE3SYU15[];
extern const char gXcNameE3UMD01[];
extern const char gXcNameE3UMD02[];
extern const char gXcNameE3UMD03[];
extern const char gXcNameE3UMD04[];
extern const char gXcNameE3UMD05[];
extern const char gXcNameE3UMD06[];
extern const char gXcNameE3UMD07[];
extern const char gXcNameE3UMD08[];
extern const char gXcNameE3UMD09[];
extern const char gXcNameE3UMD10[];
extern const char gXcNameE3ZCF01[];
extern const char gXcNameE3ZCF02[];
extern const char gXcNameE3ZCF03[];
extern const char gXcNameE3ZCF04[];
extern const char gXcNameE3ZCF05[];
extern const char gXcNameE3ZCF06[];
extern const char gXcNameE3ZCF07[];
extern const char gXcNameE3ZCF08[];
extern const char gXcNameE3ZCF09[];
extern const char gXcNameE3ZCF10[];
extern const char gXcNameE3ZCF11[];
extern const char gXcNameE3ZCF12[];
extern const char gXcNameE3ZCF13[];
extern const char gXcNameE3ZCF14[];
extern const char gXcNameE3ZCF15[];
extern const char gXcNameE3ZCF16[];
extern const char gXcNameE3ZDA01[];
extern const char gXcNameE3ZDA02[];
extern const char gXcNameE3ZDA03[];
extern const char gXcNameE3ZDA04[];
extern const char gXcNameE3ZDA05[];
extern const char gXcNameE3ZDA06[];
extern const char gXcNameE3ZDA07[];
extern const char gXcNameE3ZDA08[];
extern const char gXcNameE3ZDA09[];
extern const char gXcNameE3ZDA10[];
extern const char gXcNameE3ZDA11[];
extern const char gXcNameE3ZDA12[];
extern const char gXcNameE3ZDA13[];
extern const char gXcNameE3ZDA14[];
extern const char gXcNameE3ZDA15[];
extern const char gXcNameE3ZDA16[];
extern const char gXcNameE3ZDA17[];
extern const char gXcNameE3ZDA18[];
extern const char gXcNameE3ZDA19[];
extern const char gXcNameE3ZDA20[];
extern const char gXcNameE3ZDA21[];
extern const char gXcNameE3ZDA22[];
extern const char gXcNameE3MEV01[];
extern const char gXcNameE3MEV02[];
extern const char gXcNameE3MEV03[];
extern const char gXcNameE3MEV04[];
extern const char gXcNameE3MEV05[];
extern const char gXcNameE3MEV06[];
extern const char gXcNameE3MEV07[];
extern const char gXcNameE3MEV08[];
extern const char gXcNameE3MEV09[];
extern const char gXcNameE3MEV10[];
extern const char gXcNameE3MEV11[];
extern const char gXcNameE3MEV12[];
extern const char gXcNameE3MEV13[];
extern const char gXcNameE3MEV14[];
extern const char gXcNameE3MEV15[];
extern const char gXcNameE3MEV16[];
extern const char gXcNameE3MEV17[];
extern const char gXcNameE3MEV18[];
extern const char gXcNameE3MEV19[];
extern const char gXcNameE3MEV20[];
extern const char gXcNameE3MEV21[];
extern const char gXcNameE3MEV22[];
extern const char gXcNameE3MEV23[];
extern const char gXcNameMdlMapBat[];
extern const char gXcNameBatleBg[];
extern const char gXcNameUMDB01[];
extern const char gXcNameUMDB02[];
extern const char gXcNameUMDB03[];
extern const char gXcNameUMDB04[];
extern const char gXcNameSPCB01[];
extern const char gXcNameMUJB01[];
extern const char gXcNameELSB01[];
extern const char gXcNameZDAB01[];
extern const char gXcNameZDAB02[];
extern const char gXcNameZDAB03[];
extern const char gXcNameZDAB04[];
extern const char gXcNameZDAB05[];
extern const char gXcNameRENB01[];
extern const char gXcNameRENB02[];
extern const char gXcNameRENB03[];
extern const char gXcNameMORB01[];
extern const char gXcNameMORB02[];
extern const char gXcNameMORB03[];
extern const char gXcNameKYOB01[];
extern const char gXcNameKYOB02[];
extern const char gXcNameDOUB01[];
extern const char gXcNameDOUB02[];
extern const char gXcNameCITB01[];
extern const char gXcNameHOSB01[];
extern const char gXcNameHOSB02[];
extern const char gXcNameHOSB03[];
extern const char gXcNameHOSB04[];
extern const char gXcNameHOSB05[];
extern const char gXcNameHOSB06[];
extern const char gXcNameHOSB07[];
extern const char gXcNameHOSB08[];
extern const char gXcNameRAVB01[];
extern const char gXcNameRAVB02[];
extern const char gXcNameRAVB03[];
extern const char gXcNameRAVB04[];
extern const char gXcNameMERB01[];
extern const char gXcNameMERB02[];
extern const char gXcNameMERB03[];
extern const char gXcNameDYUB01[];
extern const char gXcNameDYUB02[];
extern const char gXcNameDYUB03[];
extern const char gXcNameHAKB01[];
extern const char gXcNameHAKB02[];
extern const char gXcNameHAKB03[];
extern const char gXcNameHAKB04[];
extern const char gXcNameHAKB05[];
extern const char gXcNameHAKB06[];
extern const char gXcNameHAKB07[];
extern const char gXcNameHAKB08[];
extern const char gXcNameHAKB09[];
extern const char gXcNameHAKB10[];
extern const char gXcNameHAKB11[];
extern const char gXcNameHAKB12[];
extern const char gXcNameHAKB13[];
extern const char gXcNameMIKB01[];
extern const char gXcNameMIKB02[];
extern const char gXcNameMIKB03[];
extern const char gXcNameMIKB04[];
extern const char gXcNameMIKB05[];
extern const char gXcNameMIKB06[];
extern const char gXcNameMIKB07[];
extern const char gXcNameMIKB08[];
extern const char gXcNameMIKB09[];
extern const char gXcNameMIKB10[];
extern const char gXcNameMIKB11[];
extern const char gXcNameMIKB12[];
extern const char gXcNameMIKB13[];
extern const char gXcNameBSPB01[];
extern const char gCfPathPrefixText[];
extern const char gXcNameMdlMapCfTst[];
extern const char gXcNameMdlMapCfChk[];
extern const char gXcNameMdlChrPc[];
extern const char gXcNameC3shion00[];
extern const char gXcNameC3shion01[];
extern const char gXcNameC3shion02[];
extern const char gXcNameC3shion03[];
extern const char gXcNameC3shion04[];
extern const char gXcNameC3shion05[];
extern const char gXcNameC3shion06[];
extern const char gXcNameC3shion07[];
extern const char gXcNameC3shion08[];
extern const char gXcNameC3shion09[];
extern const char gXcNameC3shion10[];
extern const char gXcNameC3shion11[];
extern const char gXcNameC3shion12[];
extern const char gXcNameC3shion13[];
extern const char gXcNameC3shion99[];
extern const char gXcNameC3kosmos00[];
extern const char gXcNameC3kosmos01[];
extern const char gXcNameC3kosmos02[];
extern const char gXcNameC3kosmos03[];
extern const char gXcNameC3kosmos04[];
extern const char gXcNameC3kosmos05[];
extern const char gXcNameC3kosmos06[];
extern const char gXcNameC3kosmos07[];
extern const char gXcNameC3momo00[];
extern const char gXcNameC3momo01[];
extern const char gXcNameC3jr00[];
extern const char gXcNameC3jr01[];
extern const char gXcNameC3jr02[];
extern const char gXcNameC3jr99[];
extern const char gXcNameC3jin00[];
extern const char gXcNameC3jin01[];
extern const char gXcNameC3jin02[];
extern const char gXcNameC3chaos00[];
extern const char gXcNameC3chaos01[];
extern const char gXcNameC3chaos02[];
extern const char gXcNameC3ziggy00[];
extern const char gXcNameC3ziggy01[];
extern const char gXcNameC3allen00[];
extern const char gXcNameC3allen01[];
extern const char gXcNameC3allen02[];
extern const char gXcNameC3canan00[];
extern const char gXcNameC3miyuki00[];
extern const char gXcNameC3miyuki01[];
extern const char gXcNameC3shionH00[];
extern const char gXcNameC3shionH04[];
extern const char gXcNameC3shionH05[];
extern const char gXcNameC3shionH06[];
extern const char gXcNameC3shionH09[];
extern const char gXcNameC3kosmosH00[];
extern const char gXcNameC3kosmosH01[];
extern const char gXcNameC3kosmosH04[];
extern const char gXcNameC3kosmosH05[];
extern const char gXcNameC3kosmosH06[];
extern const char gXcNameC3kosmosH07[];
extern const char gXcNameC3jrH00[];
extern const char gXcNameC3jrH01[];
extern const char gXcNameC3jrH02[];
extern const char gXcNameC3jinH00[];
extern const char gXcNameC3jinH01[];
extern const char gXcNameC3jinH02[];
extern const char gXcNameC3chaosH00[];
extern const char gXcNameC3chaosH01[];
extern const char gXcNameC3chaosH02[];
extern const char gXcNameC3ziggyH00[];
extern const char gXcNameC3ziggyH01[];
extern const char gXcNameC3allenH00[];
extern const char gXcNameC3allenH01[];
extern const char gXcNameC3allenH03[];
extern const char gXcNameC3allen03[];
extern const char gXcNameC3momoH00[];
extern const char gXcNameC3momoH01[];
extern const char gXcNameC3kosmos17[];
extern const char gXcNameMdlChrNpc[];
extern const char gXcNameC3kebin00[];
extern const char gXcNameC3kebin01[];
extern const char gXcNameC3kebin02[];
extern const char gXcNameC3kebin03[];
extern const char gXcNameC3kebin04[];
extern const char gXcNameC3kebin05[];
extern const char gXcNameC3kebin06[];
extern const char gXcNameC3kebin07[];
extern const char gXcNameC3kemam00[];
extern const char gXcNameC3kemam01[];
extern const char gXcNameC3voyager00[];
extern const char gXcNameC3voyager01[];
extern const char gXcNameC3albelt00[];
extern const char gXcNameC3albelt01[];
extern const char gXcNameC3virgil00[];
extern const char gXcNameC3virgil01[];
extern const char gXcNameC3virgil04[];
extern const char gXcNameC3virgil02[];
extern const char gXcNameC3virgil03[];
extern const char gXcNameC3teros00[];
extern const char gXcNameC3virhelm00[];
extern const char gXcNameC3virhelm01[];
extern const char gXcNameC3doctus00[];
extern const char gXcNameC3nephilim00[];
extern const char gXcNameC3nephilim01[];
extern const char gXcNameC3abel00[];
extern const char gXcNameC3abel01[];
extern const char gXcNameC3abel02[];
extern const char gXcNameC3marglis00[];
extern const char gXcNameC3marglis01[];
extern const char gXcNameC3pelegri00[];
extern const char gXcNameC3pelegri01[];
extern const char gXcNameC3richard00[];
extern const char gXcNameC3hermann00[];
extern const char gXcNameC3sellers00[];
extern const char gXcNameC3hynlin00[];
extern const char gXcNameC3sergius00[];
extern const char gXcNameC3togashi00[];
extern const char gXcNameC3yuri00[];
extern const char gXcNameC3joachim00[];
extern const char gXcNameC3joachim01[];
extern const char gXcNameC3gaignun00[];
extern const char gXcNameC3gaignun01[];
extern const char gXcNameC3gaignun02[];
extern const char gXcNameC3gaignun03[];
extern const char gXcNameC3yuriev00[];
extern const char gXcNameC3yuriev01[];
extern const char gXcNameC3mary00[];
extern const char gXcNameC3shelley00[];
extern const char gXcNameC3citren00[];
extern const char gXcNameC3sakura00[];
extern const char gXcNameC3tonny00[];
extern const char gXcNameC3hammer00[];
extern const char gXcNameC3mathews00[];
extern const char gXcNameC3febronia00[];
extern const char gXcNameC3febronia01[];
extern const char gXcNameC3maria00[];
extern const char gXcNameC3hakase00[];
extern const char gXcNameC3scott00[];
extern const char gXcNameC3shidad00[];
extern const char gXcNameC3shimam00[];
extern const char gXcNameC3helmer00[];
extern const char gXcNameC3mai00[];
extern const char gXcNameC3aizen00[];
extern const char gXcNameC3virhelmH00[];
extern const char gXcNameC3voyagerH01[];
extern const char gXcNameC3albeltH00[];
extern const char gXcNameC3gaignunH00[];
extern const char gXcNameC3gaignunH01[];
extern const char gXcNameC3gaignunH02[];
extern const char gXcNameC3kebinH01[];
extern const char gXcNameC3kebinH02[];
extern const char gXcNameC3kebinH03[];
extern const char gXcNameC3kebinH07[];
extern const char gXcNameC3yurievH00[];
extern const char gXcNameC3yurievH01[];
extern const char gXcNameC3terosH00[];
extern const char gXcNameC3febroniaH00[];
extern const char gXcNameC3marglisH00[];
extern const char gXcNameC3virgilH01[];
extern const char gXcNameC3virgilH02[];
extern const char gXcNameC3virgilH03[];
extern const char gXcNameC3virgilH04[];
extern const char gXcNameMdlChrCfn[];
extern const char gXcNameC3kereal00[];
extern const char gXcNameC3gfgsol00[];
extern const char gXcNameC3gfgsol01[];
extern const char gXcNameC3zoharm00[];
extern const char gXcNameC3zoharm01[];
extern const char gXcNameC3zoharm02[];
extern const char gXcNameC3zoharm03[];
extern const char gXcNameC3zoharf00[];
extern const char gXcNameC3zoharf01[];
extern const char gXcNameC3zoharf02[];
extern const char gXcNameC3uticrem00[];
extern const char gXcNameC3uticrem01[];
extern const char gXcNameC3uticrem02[];
extern const char gXcNameC3uticref00[];
extern const char gXcNameC3uticref01[];
extern const char gXcNameC3uticref02[];
extern const char gXcNameC3vecm00[];
extern const char gXcNameC3vecm01[];
extern const char gXcNameC3vecm02[];
extern const char gXcNameC3vecm03[];
extern const char gXcNameC3vecm04[];
extern const char gXcNameC3vecf00[];
extern const char gXcNameC3vecf01[];
extern const char gXcNameC3vecf02[];
extern const char gXcNameC3vecf03[];
extern const char gXcNameC3vecf04[];
extern const char gXcNameC3gfgm00[];
extern const char gXcNameC3gfgm01[];
extern const char gXcNameC3gfgm02[];
extern const char gXcNameC3gfgm03[];
extern const char gXcNameC3gfgm04[];
extern const char gXcNameC3gfgf00[];
extern const char gXcNameC3gfgf01[];
extern const char gXcNameC3gfgf02[];
extern const char gXcNameC3gfgf03[];
extern const char gXcNameC3gfgf04[];
extern const char gXcNameC3urtvm00[];
extern const char gXcNameC3uticm00[];
extern const char gXcNameC3uticm01[];
extern const char gXcNameC3uticm02[];
extern const char gXcNameC3hyaku00[];
extern const char gXcNameC3gfgass00[];
extern const char gXcNameC3gfgass01[];
extern const char gXcNameC3gfgass02[];
extern const char gXcNameC3dum00[];
extern const char gXcNameC3dum01[];
extern const char gXcNameC3dum02[];
extern const char gXcNameC3dum03[];
extern const char gXcNameC3duf00[];
extern const char gXcNameC3duf01[];
extern const char gXcNameC3duf02[];
extern const char gXcNameC3realm00[];
extern const char gXcNameC3realf00[];
extern const char gXcNameC3brealm00[];
extern const char gXcNameC3brealm01[];
extern const char gXcNameC3brealm02[];
extern const char gXcNameC3brealm03[];
extern const char gXcNameC3engm00[];
extern const char gXcNameC3engm01[];
extern const char gXcNameC3engm02[];
extern const char gXcNameC3yurim00[];
extern const char gXcNameC3yurim01[];
extern const char gXcNameC3yurim02[];
extern const char gXcNameC3pelesol00[];
extern const char gXcNameC3pelesol01[];
extern const char gXcNameC3pelesol02[];
extern const char gXcNameC3pelesol03[];
extern const char gXcNameC3pelesol04[];
extern const char gXcNameC3pelesol05[];
extern const char gXcNameMdlChrCit[];
extern const char gXcNameC3rekidm100[];
extern const char gXcNameC3rekidf100[];
extern const char gXcNameC3reboy100[];
extern const char gXcNameC3reboy200[];
extern const char gXcNameC3regirl100[];
extern const char gXcNameC3regirl200[];
extern const char gXcNameC3reman100[];
extern const char gXcNameC3rewoman100[];
extern const char gXcNameC3reoldm100[];
extern const char gXcNameC3reoldf100[];
extern const char gXcNameC3mikidm100[];
extern const char gXcNameC3mikidf100[];
extern const char gXcNameC3miboy100[];
extern const char gXcNameC3miboy200[];
extern const char gXcNameC3migirl100[];
extern const char gXcNameC3migirl200[];
extern const char gXcNameC3miman100[];
extern const char gXcNameC3miwoman100[];
extern const char gXcNameC3mioldm100[];
extern const char gXcNameC3mioldf100[];
extern const char gXcNameC3kidm100[];
extern const char gXcNameC3kidm101[];
extern const char gXcNameC3kidm200[];
extern const char gXcNameC3kidm201[];
extern const char gXcNameC3kidm300[];
extern const char gXcNameC3kidf100[];
extern const char gXcNameC3kidf101[];
extern const char gXcNameC3kidf200[];
extern const char gXcNameC3kidf201[];
extern const char gXcNameC3kidf300[];
extern const char gXcNameC3boy100[];
extern const char gXcNameC3boy101[];
extern const char gXcNameC3boy200[];
extern const char gXcNameC3boy201[];
extern const char gXcNameC3boy300[];
extern const char gXcNameC3boy301[];
extern const char gXcNameC3boy400[];
extern const char gXcNameC3boy401[];
extern const char gXcNameC3boy500[];
extern const char gXcNameC3boy501[];
extern const char gXcNameC3boy600[];
extern const char gXcNameC3boy601[];
extern const char gXcNameC3girl100[];
extern const char gXcNameC3girl101[];
extern const char gXcNameC3girl200[];
extern const char gXcNameC3girl201[];
extern const char gXcNameC3girl300[];
extern const char gXcNameC3girl301[];
extern const char gXcNameC3girl400[];
extern const char gXcNameC3girl401[];
extern const char gXcNameC3girl500[];
extern const char gXcNameC3girl501[];
extern const char gXcNameC3man100[];
extern const char gXcNameC3man101[];
extern const char gXcNameC3man200[];
extern const char gXcNameC3man201[];
extern const char gXcNameC3man300[];
extern const char gXcNameC3man301[];
extern const char gXcNameC3man400[];
extern const char gXcNameC3man401[];
extern const char gXcNameC3woman100[];
extern const char gXcNameC3woman101[];
extern const char gXcNameC3woman200[];
extern const char gXcNameC3woman201[];
extern const char gXcNameC3woman300[];
extern const char gXcNameC3woman301[];
extern const char gXcNameC3woman400[];
extern const char gXcNameC3woman401[];
extern const char gXcNameC3oldm100[];
extern const char gXcNameC3oldm101[];
extern const char gXcNameC3oldm200[];
extern const char gXcNameC3oldm201[];
extern const char gXcNameC3oldf100[];
extern const char gXcNameC3oldf101[];
extern const char gXcNameC3oldf200[];
extern const char gXcNameC3oldf201[];
extern const char gXcNameC3rorbo00[];
extern const char gXcNameC3rorbo01[];
extern const char gXcNameC3rorbo02[];
extern const char gXcNameC3ukun00[];
extern const char gXcNameC3kitten00[];
extern const char gXcNameC3cat00[];
extern const char gXcNameC3dog00[];
extern const char gXcNameC3rat00[];
extern const char gXcNameC3abby00[];
extern const char gXcNameC3saru00[];
extern const char gXcNameC3egirl00[];
extern const char gXcNameMdlObj[];
extern const char gXcNameE3obj000[];
extern const char gXcNameE3obj001[];
extern const char gXcNameE3obj002[];
extern const char gXcNameE3obj003[];
extern const char gXcNameE3obj004[];
extern const char gXcNameE3obj005[];
extern const char gXcNameE3obj006[];
extern const char gXcNameE3obj007[];
extern const char gXcNameE3obj008[];
extern const char gXcNameE3obj009[];
extern const char gXcNameE3obj010[];
extern const char gXcNameE3obj011[];
extern const char gXcNameE3obj012[];
extern const char gXcNameE3obj013[];
extern const char gXcNameE3obj014[];
extern const char gXcNameE3obj015[];
extern const char gXcNameE3obj016[];
extern const char gXcNameE3obj017[];
extern const char gXcNameE3obj018[];
extern const char gXcNameE3obj019[];
extern const char gXcNameE3obj020[];
extern const char gXcNameE3obj020a[];
extern const char gXcNameE3obj020b[];
extern const char gXcNameE3obj020c[];
extern const char gXcNameE3obj020d[];
extern const char gXcNameE3obj021[];
extern const char gXcNameE3obj022[];
extern const char gXcNameE3obj023[];
extern const char gXcNameE3obj024[];
extern const char gXcNameE3obj025[];
extern const char gXcNameE3obj026[];
extern const char gXcNameE3obj027[];
extern const char gXcNameE3obj028[];
extern const char gXcNameE3obj029[];
extern const char gXcNameE3obj030[];
extern const char gXcNameE3obj031[];
extern const char gXcNameE3obj032[];
extern const char gXcNameE3obj033[];
extern const char gXcNameE3obj034[];
extern const char gXcNameE3obj035[];
extern const char gXcNameE3obj036[];
extern const char gXcNameE3obj037[];
extern const char gXcNameE3obj038[];
extern const char gXcNameE3obj039[];
extern const char gXcNameE3obj040[];
extern const char gXcNameE3obj041[];
extern const char gXcNameE3obj042[];
extern const char gXcNameE3obj043[];
extern const char gXcNameE3obj044[];
extern const char gXcNameE3obj045[];
extern const char gXcNameE3obj046[];
extern const char gXcNameE3obj047[];
extern const char gXcNameE3obj048[];
extern const char gXcNameE3obj049[];
extern const char gXcNameE3obj050[];
extern const char gXcNameE3obj051[];
extern const char gXcNameE3obj052[];
extern const char gXcNameE3obj053[];
extern const char gXcNameE3obj054[];
extern const char gXcNameE3obj055[];
extern const char gXcNameE3obj056[];
extern const char gXcNameE3obj057[];
extern const char gXcNameE3obj058[];
extern const char gXcNameE3obj059[];
extern const char gXcNameE3obj060[];
extern const char gXcNameE3obj061[];
extern const char gXcNameE3obj062[];
extern const char gXcNameE3obj063[];
extern const char gXcNameE3obj064[];
extern const char gXcNameE3obj065[];
extern const char gXcNameE3obj066[];
extern const char gXcNameE3obj067[];
extern const char gXcNameE3obj068a[];
extern const char gXcNameE3obj068ab[];
extern const char gXcNameE3obj068b[];
extern const char gXcNameE3obj068bb[];
extern const char gXcNameE3obj068c[];
extern const char gXcNameE3obj068cb[];
extern const char gXcNameE3obj068d[];
extern const char gXcNameE3obj068e[];
extern const char gXcNameE3obj068eb[];
extern const char gXcNameE3obj068f[];
extern const char gXcNameE3obj068fb[];
extern const char gXcNameE3obj069a[];
extern const char gXcNameE3obj069ab[];
extern const char gXcNameE3obj069b[];
extern const char gXcNameE3obj069c[];
extern const char gXcNameE3obj069d[];
extern const char gXcNameE3obj069db[];
extern const char gXcNameE3obj069e[];
extern const char gXcNameE3obj069eb[];
extern const char gXcNameE3obj069f[];
extern const char gXcNameE3obj069fb[];
extern const char gXcNameE3obj070a[];
extern const char gXcNameE3obj070ab[];
extern const char gXcNameE3obj070b[];
extern const char gXcNameE3obj070c[];
extern const char gXcNameE3obj070d[];
extern const char gXcNameE3obj070db[];
extern const char gXcNameE3obj070e[];
extern const char gXcNameE3obj070f[];
extern const char gXcNameE3obj070fb[];
extern const char gXcNameE3obj071a[];
extern const char gXcNameE3obj071b[];
extern const char gXcNameE3obj072[];
extern const char gXcNameE3obj073[];
extern const char gXcNameE3obj074[];
extern const char gXcNameE3obj075[];
extern const char gXcNameE3obj076[];
extern const char gXcNameE3obj077[];
extern const char gXcNameE3obj078[];
extern const char gXcNameE3obj079[];
extern const char gXcNameE3obj080[];
extern const char gXcNameE3obj081[];
extern const char gXcNameE3obj082[];
extern const char gXcNameE3obj083[];
extern const char gXcNameE3obj084[];
extern const char gXcNameE3obj085[];
extern const char gXcNameE3obj086[];
extern const char gXcNameE3obj087[];
extern const char gXcNameE3obj088[];
extern const char gXcNameE3obj089[];
extern const char gXcNameE3obj090[];
extern const char gXcNameE3obj091[];
extern const char gXcNameE3obj092[];
extern const char gXcNameE3obj093[];
extern const char gXcNameE3obj094[];
extern const char gXcNameE3obj095[];
extern const char gXcNameE3obj096[];
extern const char gXcNameE3obj097[];
extern const char gXcNameE3obj098[];
extern const char gXcNameE3obj099[];
extern const char gXcNameE3obj100[];
extern const char gXcNameE3obj101[];
extern const char gXcNameE3obj102[];
extern const char gXcNameE3obj103[];
extern const char gXcNameE3obj104[];
extern const char gXcNameE3obj105[];
extern const char gXcNameE3obj106[];
extern const char gXcNameE3obj107[];
extern const char gXcNameE3obj108[];
extern const char gXcNameE3obj109[];
extern const char gXcNameE3obj110[];
extern const char gXcNameE3obj111[];
extern const char gXcNameE3obj112[];
extern const char gXcNameE3obj113[];
extern const char gXcNameE3obj114[];
extern const char gXcNameE3obj115[];
extern const char gXcNameE3obj116[];
extern const char gXcNameE3obj117[];
extern const char gXcNameE3obj118[];
extern const char gXcNameE3obj119[];
extern const char gXcNameE3obj120[];
extern const char gXcNameE3obj121[];
extern const char gXcNameE3obj122[];
extern const char gXcNameE3obj123[];
extern const char gXcNameE3obj124[];
extern const char gXcNameE3obj125[];
extern const char gXcNameE3obj125b[];
extern const char gXcNameE3obj126[];
extern const char gXcNameE3obj127[];
extern const char gXcNameE3obj128[];
extern const char gXcNameE3obj129[];
extern const char gXcNameE3obj130[];
extern const char gXcNameE3obj131[];
extern const char gXcNameE3obj132[];
extern const char gXcNameE3obj133[];
extern const char gXcNameE3obj134[];
extern const char gXcNameE3obj135[];
extern const char gXcNameE3obj136[];
extern const char gXcNameE3obj137[];
extern const char gXcNameE3obj138[];
extern const char gXcNameE3obj139[];
extern const char gXcNameE3obj140[];
extern const char gXcNameE3obj141[];
extern const char gXcNameE3obj142[];
extern const char gXcNameE3obj143[];
extern const char gXcNameE3obj144[];
extern const char gXcNameE3obj145[];
extern const char gXcNameE3obj146[];
extern const char gXcNameE3obj147[];
extern const char gXcNameE3obj148[];
extern const char gXcNameE3obj149[];
extern const char gXcNameE3obj150[];
extern const char gXcNameE3obj151[];
extern const char gXcNameE3obj152[];
extern const char gXcNameE3obj153[];
extern const char gXcNameE3obj154[];
extern const char gXcNameE3obj155[];
extern const char gXcNameE3obj156[];
extern const char gXcNameE3obj157[];
extern const char gXcNameE3obj158[];
extern const char gXcNameE3obj159[];
extern const char gXcNameE3obj160[];
extern const char gXcNameE3obj161[];
extern const char gXcNameE3obj162[];
extern const char gXcNameE3obj163[];
extern const char gXcNameE3obj164[];
extern const char gXcNameE3obj165[];
extern const char gXcNameE3obj166[];
extern const char gXcNameE3obj167[];
extern const char gXcNameE3obj168[];
extern const char gXcNameE3obj169[];
extern const char gXcNameE3obj170[];
extern const char gXcNameE3obj171[];
extern const char gXcNameE3obj172[];
extern const char gXcNameE3obj173[];
extern const char gXcNameE3obj174[];
extern const char gXcNameE3obj175[];
extern const char gXcNameE3obj176[];
extern const char gXcNameE3obj177[];
extern const char gXcNameE3obj178[];
extern const char gXcNameE3obj179[];
extern const char gXcNameE3obj180[];
extern const char gXcNameE3obj181[];
extern const char gXcNameE3obj182[];
extern const char gXcNameE3obj183[];
extern const char gXcNameE3obj184[];
extern const char gXcNameE3obj185[];
extern const char gXcNameE3obj186[];
extern const char gXcNameE3obj187[];
extern const char gXcNameE3obj188[];
extern const char gXcNameE3obj189[];
extern const char gXcNameE3obj190[];
extern const char gXcNameE3obj191[];
extern const char gXcNameE3obj192[];
extern const char gXcNameE3obj193[];
extern const char gXcNameE3obj194[];
extern const char gXcNameE3obj195[];
extern const char gXcNameE3obj196[];
extern const char gXcNameE3obj197[];
extern const char gXcNameE3obj198[];
extern const char gXcNameE3obj199[];
extern const char gXcNameE3obj200[];
extern const char gXcNameE3obj201[];
extern const char gXcNameE3obj202[];
extern const char gXcNameE3obj203[];
extern const char gXcNameE3obj204[];
extern const char gXcNameE3obj205[];
extern const char gXcNameE3obj206[];
extern const char gXcNameE3obj207[];
extern const char gXcNameE3obj208[];
extern const char gXcNameE3obj209[];
extern const char gXcNameE3obj210[];
extern const char gXcNameE3obj211[];
extern const char gXcNameE3obj212[];
extern const char gXcNameE3obj213[];
extern const char gXcNameE3obj214[];
extern const char gXcNameE3obj215[];
extern const char gXcNameE3obj216[];
extern const char gXcNameE3obj217[];
extern const char gXcNameE3obj218[];
extern const char gXcNameE3obj219[];
extern const char gXcNameE3obj220[];
extern const char gXcNameE3obj221[];
extern const char gXcNameE3obj222[];
extern const char gXcNameE3obj223[];
extern const char gXcNameE3obj224[];
extern const char gXcNameE3obj225[];
extern const char gXcNameE3obj226[];
extern const char gXcNameE3obj227[];
extern const char gXcNameE3obj228[];
extern const char gXcNameE3obj229[];
extern const char gXcNameE3obj230[];
extern const char gXcNameE3obj231[];
extern const char gXcNameE3obj232[];
extern const char gXcNameE3obj233[];
extern const char gXcNameE3obj234[];
extern const char gXcNameE3obj235[];
extern const char gXcNameE3obj236[];
extern const char gXcNameE3obj237[];
extern const char gXcNameE3obj238[];
extern const char gXcNameE3obj239[];
extern const char gXcNameE3obj240[];
extern const char gXcNameE3obj241[];
extern const char gXcNameE3obj242[];
extern const char gXcNameE3obj243[];
extern const char gXcNameE3obj244[];
extern const char gXcNameE3obj245[];
extern const char gXcNameE3obj245a[];
extern const char gXcNameE3obj245b[];
extern const char gXcNameE3obj245c[];
extern const char gXcNameE3obj245d[];
extern const char gXcNameE3obj246a[];
extern const char gXcNameE3obj246b[];
extern const char gXcNameE3obj247[];
extern const char gXcNameE3obj248[];
extern const char gXcNameE3obj249[];
extern const char gXcNameE3obj250[];
extern const char gXcNameE3obj251[];
extern const char gXcNameE3obj252[];
extern const char gXcNameE3obj253[];
extern const char gXcNameE3obj254[];
extern const char gXcNameE3obj255[];
extern const char gXcNameE3obj256[];
extern const char gXcNameE3obj257[];
extern const char gXcNameE3obj258[];
extern const char gXcNameE3obj259[];
extern const char gXcNameE3obj260[];
extern const char gXcNameE3obj261[];
extern const char gXcNameE3obj262[];
extern const char gXcNameE3obj263[];
extern const char gXcNameE3obj264[];
extern const char gXcNameE3obj265[];
extern const char gXcNameE3obj266[];
extern const char gXcNameE3obj267[];
extern const char gXcNameE3obj268[];
extern const char gXcNameE3obj269[];
extern const char gXcNameE3obj270[];
extern const char gXcNameE3obj271[];
extern const char gXcNameE3obj272[];
extern const char gXcNameE3obj273[];
extern const char gXcNameE3obj274[];
extern const char gXcNameE3obj275[];
extern const char gXcNameE3obj276[];
extern const char gXcNameE3obj277[];
extern const char gXcNameE3obj278[];
extern const char gXcNameE3obj279[];
extern const char gXcNameE3obj280[];
extern const char gXcNameE3obj281[];
extern const char gXcNameE3obj282[];
extern const char gXcNameE3obj283[];
extern const char gXcNameE3obj284[];
extern const char gXcNameE3obj285[];
extern const char gXcNameE3obj286[];
extern const char gXcNameE3obj287[];
extern const char gXcNameE3obj288[];
extern const char gXcNameE3obj289[];
extern const char gXcNameE3obj290[];
extern const char gXcNameE3obj291[];
extern const char gXcNameE3obj292[];
extern const char gXcNameE3obj293[];
extern const char gXcNameE3obj294[];
extern const char gXcNameE3obj295[];
extern const char gXcNameE3obj296[];
extern const char gXcNameE3obj297[];
extern const char gXcNameE3obj298[];
extern const char gXcNameE3obj299[];
extern const char gXcNameE3obj300[];
extern const char gXcNameE3obj301[];
extern const char gXcNameE3obj302[];
extern const char gXcNameE3obj303[];
extern const char gXcNameE3obj304[];
extern const char gXcNameE3obj305[];
extern const char gXcNameE3obj306[];
extern const char gXcNameE3obj307[];
extern const char gXcNameE3obj308[];
extern const char gXcNameE3obj309[];
extern const char gXcNameE3obj310[];
extern const char gXcNameE3obj311[];
extern const char gXcNameE3obj312[];
extern const char gXcNameE3obj313[];
extern const char gXcNameE3obj314[];
extern const char gXcNameE3obj315[];
extern const char gXcNameE3obj316[];
extern const char gXcNameE3obj317[];
extern const char gXcNameE3obj318[];
extern const char gXcNameE3obj319[];
extern const char gXcNameE3obj320[];
extern const char gXcNameE3obj321[];
extern const char gXcNameE3obj322[];
extern const char gXcNameE3obj323[];
extern const char gXcNameE3obj324[];
extern const char gXcNameE3obj325[];
extern const char gXcNameE3obj326[];
extern const char gXcNameE3obj327[];
extern const char gXcNameE3obj328[];
extern const char gXcNameE3obj329[];
extern const char gXcNameE3obj330[];
extern const char gXcNameE3obj331[];
extern const char gXcNameE3obj332[];
extern const char gXcNameE3obj333[];
extern const char gXcNameE3obj334[];
extern const char gXcNameE3obj335[];
extern const char gXcNameE3obj336[];
extern const char gXcNameE3obj337[];
extern const char gXcNameE3obj338[];
extern const char gXcNameE3obj339[];
extern const char gXcNameE3obj340[];
extern const char gXcNameE3obj341[];
extern const char gXcNameE3obj342[];
extern const char gXcNameE3obj343[];
extern const char gXcNameE3obj344[];
extern const char gXcNameE3obj345[];
extern const char gXcNameE3obj346[];
extern const char gXcNameE3obj347[];
extern const char gXcNameE3obj348[];
extern const char gXcNameE3obj349[];
extern const char gXcNameE3obj350[];
extern const char gXcNameTra001[];
extern const char gXcNameTre001[];
extern const char gXcNameTre002[];
extern const char gXcNameSaveP[];
extern const char gXcNameEvsP[];
extern const char gXcNameRetP[];
extern const char gXcNameShopP[];
extern const char gXcNameMdlEne[];
extern const char gXcNameSol001[];
extern const char gXcNameSol002[];
extern const char gXcNameSol003[];
extern const char gXcNameSol004[];
extern const char gXcNameSol005[];
extern const char gXcNameSol006[];
extern const char gXcNameSol007[];
extern const char gXcNameSol008[];
extern const char gXcNameSol009[];
extern const char gXcNameSol010[];
extern const char gXcNameSol011[];
extern const char gXcNameSol012[];
extern const char gXcNameSol013[];
extern const char gXcNameSol014[];
extern const char gXcNameSol015[];
extern const char gXcNameSol016[];
extern const char gXcNameSol017[];
extern const char gXcNameSol018[];
extern const char gXcNameSol019[];
extern const char gXcNameSol020[];
extern const char gXcNameSol021[];
extern const char gXcNameSol022[];
extern const char gXcNameSol023[];
extern const char gXcNameSol024[];
extern const char gXcNameSol025[];
extern const char gXcNameSol026[];
extern const char gXcNameSol027[];
extern const char gXcNameSol028[];
extern const char gXcNameSol029[];
extern const char gXcNameSol030[];
extern const char gXcNameSol031[];
extern const char gXcNameSol032[];
extern const char gXcNameSol033[];
extern const char gXcNameSol034[];
extern const char gXcNameMon001[];
extern const char gXcNameMon002[];
extern const char gXcNameMon003[];
extern const char gXcNameMon004[];
extern const char gXcNameMon005[];
extern const char gXcNameMon006[];
extern const char gXcNameMon007[];
extern const char gXcNameMon008[];
extern const char gXcNameMon009[];
extern const char gXcNameMon010[];
extern const char gXcNameMon011[];
extern const char gXcNameMon012[];
extern const char gXcNameMon013[];
extern const char gXcNameMon014[];
extern const char gXcNameMon015[];
extern const char gXcNameMon016[];
extern const char gXcNameMon017[];
extern const char gXcNameMon018[];
extern const char gXcNameMon019[];
extern const char gXcNameMon020[];
extern const char gXcNameMon021[];
extern const char gXcNameMon022[];
extern const char gXcNameMon023[];
extern const char gXcNameMon024[];
extern const char gXcNameMon025[];
extern const char gXcNameMon026[];
extern const char gXcNameMon027[];
extern const char gXcNameMon028[];
extern const char gXcNameMon029[];
extern const char gXcNameMon030[];
extern const char gXcNameMon031[];
extern const char gXcNameMon032[];
extern const char gXcNameMon033[];
extern const char gXcNameMon034[];
extern const char gXcNameMac001[];
extern const char gXcNameMac002[];
extern const char gXcNameMac003[];
extern const char gXcNameMac004[];
extern const char gXcNameMac005[];
extern const char gXcNameMac006[];
extern const char gXcNameMac007[];
extern const char gXcNameMac008[];
extern const char gXcNameMac009[];
extern const char gXcNameMac010[];
extern const char gXcNameMac011[];
extern const char gXcNameMac012[];
extern const char gXcNameMac013[];
extern const char gXcNameMac014[];
extern const char gXcNameMac015[];
extern const char gXcNameMac016[];
extern const char gXcNameMac017[];
extern const char gXcNameMac018[];
extern const char gXcNameMac019[];
extern const char gXcNameMac020[];
extern const char gXcNameMac021[];
extern const char gXcNameMac022[];
extern const char gXcNameMac023[];
extern const char gXcNameMac024[];
extern const char gXcNameMac025[];
extern const char gXcNameMac026[];
extern const char gXcNameMac027[];
extern const char gXcNameMac028[];
extern const char gXcNameMac029[];
extern const char gXcNameMac030[];
extern const char gXcNameMac031[];
extern const char gXcNameMac032[];
extern const char gXcNameMac033[];
extern const char gXcNameMac034[];
extern const char gXcNameRob001[];
extern const char gXcNameRob002[];
extern const char gXcNameRob003[];
extern const char gXcNameRob004[];
extern const char gXcNameRob005[];
extern const char gXcNameRob006[];
extern const char gXcNameRob007[];
extern const char gXcNameRob008[];
extern const char gXcNameRob009[];
extern const char gXcNameRob010[];
extern const char gXcNameRob011[];
extern const char gXcNameRob012[];
extern const char gXcNameRob013[];
extern const char gXcNameRob014[];
extern const char gXcNameRob015[];
extern const char gXcNameRob016[];
extern const char gXcNameRob017[];
extern const char gXcNameRob018[];
extern const char gXcNameRob019[];
extern const char gXcNameRob020[];
extern const char gXcNameRob021[];
extern const char gXcNameTop001[];
extern const char gXcNameTop002[];
extern const char gXcNameTop003[];
extern const char gXcNameTop004[];
extern const char gXcNameTop005[];
extern const char gXcNameTop006[];
extern const char gXcNameTop007[];
extern const char gXcNameTop008[];
extern const char gXcNameTop009[];
extern const char gXcNameTop010[];
extern const char gXcNameTop011[];
extern const char gXcNameTop012[];
extern const char gXcNameTop013[];
extern const char gXcNameTop014[];
extern const char gXcNameTop015[];
extern const char gXcNameTop016[];
extern const char gXcNameTop017[];
extern const char gXcNameTop018[];
extern const char gXcNameTop019[];
extern const char gXcNameTop020[];
extern const char gXcNameTop021[];
extern const char gXcNameTop022[];
extern const char gXcNameTop023[];
extern const char gXcNameTop024[];
extern const char gXcNameTop025[];
extern const char gXcNameTop026[];
extern const char gXcNameTop027[];
extern const char gXcNameTop028[];
extern const char gXcNameTop029[];
extern const char gXcNameTop030[];
extern const char gXcNameTop031[];
extern const char gXcNameTop032[];
extern const char gXcNameTop033[];
extern const char gXcNameTop034[];
extern const char gXcNameTop035[];
extern const char gXcNameMdlRobPcr[];
extern const char gXcNameM3dinah01[];
extern const char gXcNameM3asher01[];
extern const char gXcNameM3asher05[];
extern const char gXcNameM3zebulun01[];
extern const char gXcNameM3reuben01[];
extern const char gXcNameM3reubenH01[];
extern const char gXcNameMdlRobNpr[];
extern const char gXcNameM3npcr12[];
extern const char gXcNameM3npcr15[];
extern const char gXcNameM3npcr17[];
extern const char gXcNameM3npcr19[];
extern const char gXcNameM3npcr20[];
extern const char gXcNameM3npcr21[];
extern const char gXcNameMdlEtc[];
extern const char gXcNameE3eru01[];
extern const char gXcNameE3eru02[];
extern const char gXcNameE3eru03[];
extern const char gXcNameE3eru04[];
extern const char gXcNameElsa[];
extern const char gXcNameDurandal[];
extern const char gXcNameMdlWpn[];
extern const char gXcNameShionBox01[];
extern const char gXcNameShionBox01T[];
extern const char gXcNameShionBox02[];
extern const char gXcNameShionBox02T[];
extern const char gXcNameShionBox03[];
extern const char gXcNameShionBox03T[];
extern const char gXcNameShionBox04[];
extern const char gXcNameShionBox05[];
extern const char gXcNameJinSw01[];
extern const char gXcNameJinSw01T[];
extern const char gXcNameJinSw02[];
extern const char gXcNameJinSw02T[];
extern const char gXcNameJinSw03[];
extern const char gXcNameJinSw03T[];
extern const char gXcNameJinSaya01[];
extern const char gXcNameJinSaya01T[];
extern const char gXcNameJinSp03a[];
extern const char gXcNameMomoBow01[];
extern const char gXcNameMomoBow01T[];
extern const char gXcNameMomoBow02[];
extern const char gXcNameMomoBow02T[];
extern const char gXcNameMomoBow03[];
extern const char gXcNameMomoBow03T[];
extern const char gXcNameMomoBow04[];
extern const char gXcNameZiggyRkn01[];
extern const char gXcNameZiggyLkn01[];
extern const char gXcNameZiggyRkn01T[];
extern const char gXcNameZiggyLkn01T[];
extern const char gXcNameZiggyRkn02[];
extern const char gXcNameZiggyLkn02[];
extern const char gXcNameZiggyRkn02T[];
extern const char gXcNameZiggyLkn02T[];
extern const char gXcNameZiggyRkn03[];
extern const char gXcNameZiggyLkn03[];
extern const char gXcNameZiggyRkn03T[];
extern const char gXcNameZiggyLkn03T[];
extern const char gXcNameZiggySp01a[];
extern const char gXcNameZiggySp02a[];
extern const char gXcNameZiggySp03a[];
extern const char gXcNameKosmosRb01[];
extern const char gXcNameKosmosLc01[];
extern const char gXcNameKosmosRb01T[];
extern const char gXcNameKosmosLc01T[];
extern const char gXcNameKosmosRb02[];
extern const char gXcNameKosmosLc02[];
extern const char gXcNameKosmosRb02T[];
extern const char gXcNameKosmosLc02T[];
extern const char gXcNameKosmosSp01a[];
extern const char gXcNameChaosRarm01[];
extern const char gXcNameChaosLarm01[];
extern const char gXcNameChaosRarm01T[];
extern const char gXcNameChaosLarm01T[];
extern const char gXcNameChaosRarm02[];
extern const char gXcNameChaosLarm02[];
extern const char gXcNameChaosRarm02T[];
extern const char gXcNameChaosLarm02T[];
extern const char gXcNameChaosRarm03[];
extern const char gXcNameChaosLarm03[];
extern const char gXcNameChaosRarm03T[];
extern const char gXcNameChaosLarm03T[];
extern const char gXcNameChaosRarm04[];
extern const char gXcNameChaosLarm04[];
extern const char gXcNameChaosRarm04T[];
extern const char gXcNameChaosLarm04T[];
extern const char gXcNameJrRgun01[];
extern const char gXcNameJrLgun01[];
extern const char gXcNameJrRgun01T[];
extern const char gXcNameJrLgun01T[];
extern const char gXcNameJrRgun01T2[];
extern const char gXcNameJrLgun01T2[];
extern const char gXcNameJrRgun02[];
extern const char gXcNameJrLgun02[];
extern const char gXcNameJrRgun02T[];
extern const char gXcNameJrLgun02T[];
extern const char gXcNameJrRgun03[];
extern const char gXcNameJrLgun03[];
extern const char gXcNameJrRgun04[];
extern const char gXcNameJrLgun04[];
extern const char gXcNameMiyukiBox01[];
extern const char gXcNameCannanKif01[];
extern const char gXcNameAllenBow01[];
extern const char gXcNameAsherGat01[];
extern const char gXcNameAsherGat01T[];
extern const char gXcNameAsherSld01[];
extern const char gXcNameAsherSld01T[];
extern const char gXcNameAsherSgun01[];
extern const char gXcNameAsherSgun01T[];
extern const char gXcNameAsherBaz01[];
extern const char gXcNameAsherBaz01T[];
extern const char gXcNameAsherGre01[];
extern const char gXcNameAsherGre01T[];
extern const char gXcNameAsherSp01a[];
extern const char gXcNameAsherSp02a[];
extern const char gXcNameAsherSp03a[];
extern const char gXcNameZebulunSld01[];
extern const char gXcNameZebulunSld01T[];
extern const char gXcNameZebulunPod01[];
extern const char gXcNameZebulunPod01T[];
extern const char gXcNameZebulunNet01[];
extern const char gXcNameZebulunNet01T[];
extern const char gXcNameZebulunCut01[];
extern const char gXcNameZebulunCut01T[];
extern const char gXcNameZebulunFun01[];
extern const char gXcNameZebulunFun01T[];
extern const char gXcNameZebulunFun02[];
extern const char gXcNameZebulunFun02T[];
extern const char gXcNameDinahSw01[];
extern const char gXcNameDinahGun01[];
extern const char gXcNameDinahGun01T[];
extern const char gXcNameDinahRif01[];
extern const char gXcNameDinahRif01T[];
extern const char gXcNameDinahGat01[];
extern const char gXcNameDinahGat01T[];
extern const char gXcNameDinahSnp01[];
extern const char gXcNameDinahSnp01T[];
extern const char gXcNameDinahBaz01[];
extern const char gXcNameDinahBaz01T[];
extern const char gXcNameDinahSp01a[];
extern const char gXcNameReubenSw01[];
extern const char gXcNameReubenSw01T[];
extern const char gXcNameReubenSw02[];
extern const char gXcNameReubenSw02T[];
extern const char gXcNameReubenSw03[];
extern const char gXcNameReubenSw03T[];
extern const char gXcNameReubenSw04[];
extern const char gXcNameReubenSw04T[];
extern const char gXcNameReubenTh01[];
extern const char gXcNameReubenTh01T[];
extern const char gXcNameReubenTh02[];
extern const char gXcNameReubenTh02T[];
extern const char gXcNameReubenSp01a[];
extern const char gXcNameReubenSp02a[];
extern const char gXcNameReubenSp03a[];
extern const char gXcNameMdlPac[];
extern const char gXcNameItemsChp[];
extern const char gXcNameKao[];
extern const char gXcNameShion01Nol[];
extern const char gXcNameShion02Nol[];
extern const char gXcNameShion03Nol[];
extern const char gXcNameShion05Nol[];
extern const char gXcNameShion06Nol[];
extern const char gXcNameShion08Nol[];
extern const char gXcNameShion05Anl[];
extern const char gXcNameShion06Anl[];
extern const char gXcNameShion08Anl[];
extern const char gXcNameShion02Sal[];
extern const char gXcNameShion03Sal[];
extern const char gXcNameShion05Sal[];
extern const char gXcNameShion06Sal[];
extern const char gXcNameShion08Sal[];
extern const char gXcNameShion02Jol[];
extern const char gXcNameShion04Jol[];
extern const char gXcNameShion05Jol[];
extern const char gXcNameShion06Jol[];
extern const char gXcNameShion07Jol[];
extern const char gXcNameShion08Jol[];
extern const char gXcNameShion01Sul[];
extern const char gXcNameShion04Sul[];
extern const char gXcNameShion05Sul[];
extern const char gXcNameShion06Sul[];
extern const char gXcNameShion08Sul[];
extern const char gXcNameShion05Awl[];
extern const char gXcNameShion06Awl[];
extern const char gXcNameShion07Awl[];
extern const char gXcNameShion08Awl[];
extern const char gXcNameShion02Thl[];
extern const char gXcNameShion03Thl[];
extern const char gXcNameShion04Thl[];
extern const char gXcNameShion07Thl[];
extern const char gXcNameShion08Thl[];
extern const char gXcNameShion02Arl[];
extern const char gXcNameShion08Arl[];
extern const char gXcNameShion05Apl[];
extern const char gXcNameShion08Apl[];
extern const char gXcNameShion08Fal[];
extern const char gXcNameKosmos01Nol[];
extern const char gXcNameKosmos02Nol[];
extern const char gXcNameKosmos03Nol[];
extern const char gXcNameKosmos03Sal[];
extern const char gXcNameKosmos03Sul[];
extern const char gXcNameKosmos03Awl[];
extern const char gXcNameMomo01Nol[];
extern const char gXcNameMomo01Anl[];
extern const char gXcNameMomo01Sal[];
extern const char gXcNameMomo01Jol[];
extern const char gXcNameMomo01Sul[];
extern const char gXcNameMomo01Awl[];
extern const char gXcNameMomo01Thl[];
extern const char gXcNameJr01Nol[];
extern const char gXcNameJr02Nol[];
extern const char gXcNameJr01Anl[];
extern const char gXcNameJr01Sal[];
extern const char gXcNameJr01Jol[];
extern const char gXcNameJr01Sul[];
extern const char gXcNameJr01Awl[];
extern const char gXcNameJr01Arl[];
extern const char gXcNameJr01Apl[];
extern const char gXcNameJin01Nol[];
extern const char gXcNameJin02Nol[];
extern const char gXcNameJin03Nol[];
extern const char gXcNameJin01Anl[];
extern const char gXcNameJin01Sal[];
extern const char gXcNameJin01Sul[];
extern const char gXcNameJin01Awl[];
extern const char gXcNameJin01Thl[];
extern const char gXcNameJin01Arl[];
extern const char gXcNameChaos01Nol[];
extern const char gXcNameChaos01Sal[];
extern const char gXcNameChaos01Jol[];
extern const char gXcNameChaos01Sul[];
extern const char gXcNameChaos01Awl[];
extern const char gXcNameChaos01Thl[];
extern const char gXcNameZiggy01Nol[];
extern const char gXcNameZiggy01Anl[];
extern const char gXcNameZiggy01Sal[];
extern const char gXcNameZiggy01Sul[];
extern const char gXcNameZiggy01Awl[];
extern const char gXcNameZiggy01Thl[];
extern const char gXcNameKebin01Nol[];
extern const char gXcNameKebin02Nol[];
extern const char gXcNameKebin03Nol[];
extern const char gXcNameKebin04Nol[];
extern const char gXcNameKebin06Nol[];
extern const char gXcNameKebin07Nol[];
extern const char gXcNameKebin03Anl[];
extern const char gXcNameKebin05Anl[];
extern const char gXcNameKebin07Anl[];
extern const char gXcNameKebin02Sal[];
extern const char gXcNameKebin04Sal[];
extern const char gXcNameKebin07Sal[];
extern const char gXcNameKebin02Jol[];
extern const char gXcNameKebin04Jol[];
extern const char gXcNameKebin06Jol[];
extern const char gXcNameKebin07Jol[];
extern const char gXcNameKebin02Sul[];
extern const char gXcNameKebin07Sul[];
extern const char gXcNameKebin03Awl[];
extern const char gXcNameKebin05Awl[];
extern const char gXcNameKebin02Thl[];
extern const char gXcNameKebin06Thl[];
extern const char gXcNameKebin07Thl[];
extern const char gXcNameKebin03Arl[];
extern const char gXcNameKebin04Arl[];
extern const char gXcNameKebin07Arl[];
extern const char gXcNameAlbelt01Nol[];
extern const char gXcNameAlbelt01Anl[];
extern const char gXcNameAlbelt01Jol[];
extern const char gXcNameAlbelt01Arl[];
extern const char gXcNameVirgil01Nol[];
extern const char gXcNameVirgil02Nol[];
extern const char gXcNameVirgil04Nol[];
extern const char gXcNameVirgil02Anl[];
extern const char gXcNameVirgil02Sal[];
extern const char gXcNameVirgil03Sal[];
extern const char gXcNameVirgil02Jol[];
extern const char gXcNameVirgil02Sul[];
extern const char gXcNameVirgil02Thl[];
extern const char gXcNameVirgil04Arl[];
extern const char gXcNameVirhelm01Nol[];
extern const char gXcNameVirhelm01Awl[];
extern const char gXcNameVirhelm01Arl[];
extern const char gXcNameVoyger01Anl[];
extern const char gXcNameVoyger01Arl[];
extern const char gXcNameDoctus01Nol[];
extern const char gXcNameDoctus02Nol[];
extern const char gXcNameDoctus02Jol[];
extern const char gXcNameDoctus01Awl[];
extern const char gXcNameDoctus01Arl[];
extern const char gXcNameNephilim01Nol[];
extern const char gXcNameNephilim01Sal[];
extern const char gXcNameNephilim01Jol[];
extern const char gXcNameNephilim01Thl[];
extern const char gXcNameAbel01Nol[];
extern const char gXcNameMarglis01Nol[];
extern const char gXcNameMarglis02Nol[];
extern const char gXcNameMarglis01Anl[];
extern const char gXcNameMarglis02Anl[];
extern const char gXcNameMarglis01Sal[];
extern const char gXcNameMarglis01Sul[];
extern const char gXcNameMarglis01Awl[];
extern const char gXcNameMarglis01Thl[];
extern const char gXcNameMarglis02Thl[];
extern const char gXcNameMarglis01Arl[];
extern const char gXcNameMarglis02Arl[];
extern const char gXcNamePelegri01Nol[];
extern const char gXcNamePelegri02Nol[];
extern const char gXcNamePelegri01Anl[];
extern const char gXcNamePelegri02Anl[];
extern const char gXcNamePelegri01Sal[];
extern const char gXcNamePelegri01Jol[];
extern const char gXcNamePelegri01Sul[];
extern const char gXcNamePelegri02Sul[];
extern const char gXcNamePelegri01Thl[];
extern const char gXcNamePelegri01Arl[];
extern const char gXcNamePelegri02Arl[];
extern const char gXcNameSellers01Nol[];
extern const char gXcNameSellers01Anl[];
extern const char gXcNameSellers01Sal[];
extern const char gXcNameSellers01Arl[];
extern const char gXcNameCanan01Nol[];
extern const char gXcNameCanan02Nol[];
extern const char gXcNameCanan01Sal[];
extern const char gXcNameCanan01Awl[];
extern const char gXcNameCanan01Arl[];
extern const char gXcNameCanan01Apl[];
extern const char gXcNameAllen01Nol[];
extern const char gXcNameAllen02Nol[];
extern const char gXcNameAllen03Nol[];
extern const char gXcNameAllen01Anl[];
extern const char gXcNameAllen03Anl[];
extern const char gXcNameAllen01Sal[];
extern const char gXcNameAllen02Sal[];
extern const char gXcNameAllen03Sal[];
extern const char gXcNameAllen01Jol[];
extern const char gXcNameAllen01Sul[];
extern const char gXcNameAllen02Sul[];
extern const char gXcNameAllen03Sul[];
extern const char gXcNameAllen01Awl[];
extern const char gXcNameAllen02Awl[];
extern const char gXcNameAllen03Awl[];
extern const char gXcNameAllen01Thl[];
extern const char gXcNameAllen01Arl[];
extern const char gXcNameAllen01Apl[];
extern const char gXcNameTogash01Nol[];
extern const char gXcNameTogash02Nol[];
extern const char gXcNameTogash01Anl[];
extern const char gXcNameTogash01Sal[];
extern const char gXcNameTogash01Jol[];
extern const char gXcNameTogash02Awl[];
extern const char gXcNameTogash01Arl[];
extern const char gXcNameTogash02Arl[];
extern const char gXcNameYuri01Nol[];
extern const char gXcNameYuri01Sal[];
extern const char gXcNameYuri01Jol[];
extern const char gXcNameYuri01Sul[];
extern const char gXcNameYuri01Awl[];
extern const char gXcNameYuri01Thl[];
extern const char gXcNameYuri01Arl[];
extern const char gXcNameJoachim01Nol[];
extern const char gXcNameJoachim01Sal[];
extern const char gXcNameJoachim01Jol[];
extern const char gXcNameJoachim01Thl[];
extern const char gXcNameGaignun01Nol[];
extern const char gXcNameGaignun01Sal[];
extern const char gXcNameGaignun01Jol[];
extern const char gXcNameGaignun01Sul[];
extern const char gXcNameGaignun01Arl[];
extern const char gXcNameYuriev01Nol[];
extern const char gXcNameYuriev01Sal[];
extern const char gXcNameYuriev01Awl[];
extern const char gXcNameYuriev02Awl[];
extern const char gXcNameYuriev01Arl[];
extern const char gXcNameMary01Nol[];
extern const char gXcNameMary01Anl[];
extern const char gXcNameMary01Jol[];
extern const char gXcNameMary01Sul[];
extern const char gXcNameMary01Awl[];
extern const char gXcNameShelley02Nol[];
extern const char gXcNameShelley02Anl[];
extern const char gXcNameShelley02Sal[];
extern const char gXcNameShelley02Jol[];
extern const char gXcNameShelley02Sul[];
extern const char gXcNameShelley02Awl[];
extern const char gXcNameCitren01Nol[];
extern const char gXcNameCitren01Anl[];
extern const char gXcNameCitren01Sal[];
extern const char gXcNameCitren01Arl[];
extern const char gXcNameTonny01Nol[];
extern const char gXcNameTonny01Sal[];
extern const char gXcNameTonny02Jol[];
extern const char gXcNameTonny01Sul[];
extern const char gXcNameHammer01Nol[];
extern const char gXcNameHammer02Jol[];
extern const char gXcNameHammer01Sul[];
extern const char gXcNameMathews01Nol[];
extern const char gXcNameMathews01Anl[];
extern const char gXcNameMathews02Anl[];
extern const char gXcNameMathews01Sal[];
extern const char gXcNameMathews01Jol[];
extern const char gXcNameMathews02Jol[];
extern const char gXcNameMathews01Sul[];
extern const char gXcNameMathews01Awl[];
extern const char gXcNameTeros01Nol[];
extern const char gXcNameFebronia01Nol[];
extern const char gXcNameFebronia01Anl[];
extern const char gXcNameFebronia01Sal[];
extern const char gXcNameFebronia01Jol[];
extern const char gXcNameFebronia01Sul[];
extern const char gXcNameFebronia01Awl[];
extern const char gXcNameFebronia01Thl[];
extern const char gXcNameMai01Anl[];
extern const char gXcNameMai01Sul[];
extern const char gXcNameMai01Thl[];
extern const char gXcNameMai01Apl[];
extern const char gXcNameHakase01Nol[];
extern const char gXcNameHakase01Jol[];
extern const char gXcNameHakase01Arl[];
extern const char gXcNameScott01Nol[];
extern const char gXcNameScott01Sal[];
extern const char gXcNameScott01Jol[];
extern const char gXcNameScott01Arl[];
extern const char gXcNameShidad01Nol[];
extern const char gXcNameShidad01Anl[];
extern const char gXcNameShidad01Sal[];
extern const char gXcNameShidad01Sul[];
extern const char gXcNameShidad01Awl[];
extern const char gXcNameShidad01Thl[];
extern const char gXcNameShidad01Arl[];
extern const char gXcNameMiyuki01Nol[];
extern const char gXcNameMiyuki02Nol[];
extern const char gXcNameMiyuki01Anl[];
extern const char gXcNameMiyuki01Sal[];
extern const char gXcNameMiyuki02Sal[];
extern const char gXcNameMiyuki01Jol[];
extern const char gXcNameMiyuki02Jol[];
extern const char gXcNameMiyuki01Sul[];
extern const char gXcNameMiyuki01Awl[];
extern const char gXcNameMiyuki02Arl[];
extern const char gXcNameHelmer01Nol[];
extern const char gXcNameHyaku01Nol[];
extern const char gXcNameAizen01Nol[];
extern const char gXcNameAizen01Anl[];
extern const char gXcNameAizen01Sal[];
extern const char gXcNameAizen01Sul[];
extern const char gXcNameUticm01Nol[];
extern const char gXcNameOrmm01Nol[];
extern const char gXcNameYurim01Nol[];
extern const char gXcNameUticref01Nol[];
extern const char gXcNameVecm01Nol[];
extern const char gXcNameVecf01Nol[];
extern const char gXcNameVecf02Sul[];
extern const char gXcNameZoharf01Sul[];
extern const char gXcNameRichard01Nol[];
extern const char gXcNameHynlin01Nol[];
extern const char gXcNameUdo01Nol[];
extern const char gXcNameMary01Sal[];
extern const char gXcNameMary01Apl[];
extern const char gXcNameYuriev02Sal[];
extern const char gXcNameMiyuki01Arl[];
extern const char gXcNameKosmos04Nol[];
extern const char gXcNameYuri02Nol[];
extern const char gXcNameChaos02Nol[];
extern const char gXcNameYuriev03Nol[];
extern const char gXcNameYuriev03Arl[];
extern const char gXcNameMiyuki03Nol[];
extern const char gXcNameMiyuki03Anl[];
extern const char gXcNameMiyuki03Sal[];
extern const char gXcNameMiyuki03Sul[];
extern const char gXcNameMiyuki03Awl[];
extern const char gXcNameGaignun02Nol[];
extern const char gXcNameGaignun02Jol[];
extern const char gXcNameKebin08Nol[];
extern const char gXcNameKebin08Anl[];
extern const char gXcNameKebin08Sal[];
extern const char gXcNameKebin08Jol[];
extern const char gXcNameKebin08Sul[];
extern const char gXcNameKebin08Awl[];
extern const char gXcNameKebin08Thl[];
extern const char gXcNameKebin08Arl[];
extern const char gXcNameJin03Sal[];
extern const char gXcNameJr02Anl[];
extern const char gXcNameShion01Anl[];
extern const char gXcNameYuri02Sal[];
extern const char gXcNameYuriev02Arl[];
extern const char gXcNameZoharf01Nol[];
extern const char gXcNameVoyger01Nol[];
extern const char gXcNameMai01Nol[];
extern const char gXcNameCanan02Arl[];
extern const char gXcNameChaos02Sal[];
extern const char gXcNameShion01Sal[];
extern const char gXcNameShion02Anl[];
extern const char gXcNameAllen02Apl[];
extern const char gXcNameDoctus02Arl[];
extern const char gXcNameShion01Jol[];
extern const char gXcNameMiyuki02Sul[];
extern const char gXcNameChaos02Jol[];
extern const char gXcNameAllen04Anl[];
extern const char gXcNameAllen04Sal[];
extern const char gXcNameShion09Nol[];
extern const char gXcNameShion10Nol[];
extern const char gXcNameShion11Nol[];
extern const char gXcNameShion11Sul[];
extern const char gXcNameShion11Awl[];
extern const char gXcNameShion11Thl[];
extern const char gXcNameShion11Jol[];
extern const char gXcNameShion11Sal[];
extern const char gXcNamePacCf[];
extern const char gXcNameC3Childshion[];
extern const char gXcNameM3asher00[];
extern const char gXcNameM3zebulun00[];
extern const char gXcNameM3dinah00[];
extern const char gXcNameM3reuben00[];
extern const char gXcNameC3Abel[];
extern const char gXcNameC3Albelt[];
extern const char gXcNameC3Citren[];
extern const char gXcNameC3Doctus[];
extern const char gXcNameC3Febronia[];
extern const char gXcNameC3Gaignun[];
extern const char gXcNameC3Girl[];
extern const char gXcNameC3Hakase[];
extern const char gXcNameC3Hammer[];
extern const char gXcNameC3Hynlin[];
extern const char gXcNameC3Joachim[];
extern const char gXcNameC3Kebin[];
extern const char gXcNameC3Voyager[];
extern const char gXcNameC3Man[];
extern const char gXcNameC3Marglis[];
extern const char gXcNameC3Maria[];
extern const char gXcNameC3Mary[];
extern const char gXcNameC3Mathews[];
extern const char gXcNameC3Nephilim[];
extern const char gXcNameC3Pelegri[];
extern const char gXcNameC3Sakura[];
extern const char gXcNameC3Scott[];
extern const char gXcNameC3Sellers[];
extern const char gXcNameC3Shelley[];
extern const char gXcNameC3Shidad[];
extern const char gXcNameC3Shimam[];
extern const char gXcNameC3Teros[];
extern const char gXcNameC3Togashi[];
extern const char gXcNameC3Tonny[];
extern const char gXcNameC3Virgil[];
extern const char gXcNameC3Virhelm[];
extern const char gXcNameC3Yuri[];
extern const char gXcNameC3Yuriev[];
extern const char gXcNameC3Helmer[];
extern const char gXcNameC3Mai[];
extern const char gXcNameC3Aizen[];
extern const char gXcNameC3Boy[];
extern const char gXcNameC3Kidf[];
extern const char gXcNameC3Kidm[];
extern const char gXcNameC3Soldf[];
extern const char gXcNameC3Soldm[];
extern const char gXcNameC3Cat[];
extern const char gXcNameC3Dog[];
extern const char gXcNameC3Erobo[];
extern const char gXcNameC3Kitten[];
extern const char gXcNameC3Oldf[];
extern const char gXcNameC3Oldm[];
extern const char gXcNameC3Rat[];
extern const char gXcNameC3Woman[];
extern const char gXcNameC3Woo[];
extern const char gXcNameC3Abby[];
extern const char gXcNameC3Saru[];
extern const char gXcNameEx001[];
extern const char gXcNameEx002[];
extern const char gXcNameEx003[];
extern const char gXcNameEx004[];
extern const char gXcNameEx005[];
extern const char gXcNameEx006[];
extern const char gXcNameEx007[];
extern const char gXcNameEx008[];
extern const char gXcNameEx009[];
extern const char gXcNameEx010[];
extern const char gXcNameEx011[];
extern const char gXcNameEx012[];
extern const char gXcNameEx013[];
extern const char gXcNameEx014[];
extern const char gXcNameEx015[];
extern const char gXcNameEx016[];
extern const char gXcNameEx017[];
extern const char gXcNameEx018[];
extern const char gXcNameEx019[];
extern const char gXcNameEx020[];
extern const char gXcNameEx021[];
extern const char gXcNameEx022[];
extern const char gXcNameEx023[];
extern const char gXcNameEx024[];
extern const char gXcNameEx025[];
extern const char gXcNameEx026[];
extern const char gXcNameEx027[];
extern const char gXcNameEx028[];
extern const char gXcNameEx029[];
extern const char gXcNameEx030[];
extern const char gXcNameEx031[];
extern const char gXcNameEx032[];
extern const char gXcNameEx033[];
extern const char gXcNameEx034[];
extern const char gXcNameEx035[];
extern const char gXcNameEx036[];
extern const char gXcNameEx037[];
extern const char gXcNameEx038[];
extern const char gXcNameEx039[];
extern const char gXcNameEx040[];
extern const char gXcNameEx041[];
extern const char gXcNameEx042[];
extern const char gXcNameEx043[];
extern const char gXcNameEx044[];
extern const char gXcNameEx045[];
extern const char gXcNameEx046[];
extern const char gXcNameEx047[];
extern const char gXcNameEx048[];
extern const char gXcNameEx049[];
extern const char gXcNameEx050[];
extern const char gXcNameEx051[];
extern const char gXcNameEx052[];
extern const char gXcNameEx053[];
extern const char gXcNameEx054[];
extern const char gXcNameEx055[];
extern const char gXcNameEx056[];
extern const char gXcNameEx057[];
extern const char gXcNameEx058[];
extern const char gXcNameEx059[];
extern const char gXcNameEx060[];
extern const char gXcNameEx061[];
extern const char gXcNameEx062[];
extern const char gXcNameEx063[];
extern const char gXcNameEx064[];
extern const char gXcNameEx065[];
extern const char gXcNameEx066[];
extern const char gXcNameEx067[];
extern const char gXcNameEx068[];
extern const char gXcNameEx069[];
extern const char gXcNameEx070[];
extern const char gXcNameEx071[];
extern const char gXcNameEx072[];
extern const char gXcNameEx073[];
extern const char gXcNameEx074[];
extern const char gXcNameEx075[];
extern const char gXcNameEx076[];
extern const char gXcNameEx077[];
extern const char gXcNameEx078[];
extern const char gXcNameEx079[];
extern const char gXcNameEx080[];
extern const char gXcNameEx081[];
extern const char gXcNameEx082[];
extern const char gXcNameEx083[];
extern const char gXcNameEx084[];
extern const char gXcNameEx085[];
extern const char gXcNameEx086[];
extern const char gXcNameEx087[];
extern const char gXcNameEx088[];
extern const char gXcNameEx089[];
extern const char gXcNameEx090[];
extern const char gXcNameEx091[];
extern const char gXcNameEx092[];
extern const char gXcNameEx093[];
extern const char gXcNameEx094[];
extern const char gXcNameEx095[];
extern const char gXcNameEx096[];
extern const char gXcNameEx097[];
extern const char gXcNameEx098[];
extern const char gXcNameEx099[];
extern const char gXcNameEx100[];
extern const char gXcNameMe000200[];
extern const char gXcNameMe000310[];
extern const char gXcNameMe000400[];
extern const char gXcNameMe000800[];
extern const char gXcNameMe000900[];
extern const char gXcNameMe001000[];
extern const char gXcNameMe001100[];
extern const char gXcNameMe001200[];
extern const char gXcNameMe001300[];
extern const char gXcNameMe010010[];
extern const char gXcNameMe010050[];
extern const char gXcNameMe010060[];
extern const char gXcNameMe010400[];
extern const char gXcNameMe010500[];
extern const char gXcNameMe020050[];
extern const char gXcNameMe020100[];
extern const char gXcNameMe020150[];
extern const char gXcNameMe020200[];
extern const char gXcNameMe020300[];
extern const char gXcNameMe020400[];
extern const char gXcNameMe020500[];
extern const char gXcNameMe020600[];
extern const char gXcNameMe020700[];
extern const char gXcNameMe020800[];
extern const char gXcNameMe020900[];
extern const char gXcNameMe021000[];
extern const char gXcNameMe021100[];
extern const char gXcNameMe021400[];
extern const char gXcNameMe021410[];
extern const char gXcNameMe021600[];
extern const char gXcNameMe021700[];
extern const char gXcNameMe021810[];
extern const char gXcNameMe021910[];
extern const char gXcNameMe022000[];
extern const char gXcNameMe022100[];
extern const char gXcNameMe022200[];
extern const char gXcNameMe022400[];
extern const char gXcNameMe022450[];
extern const char gXcNameMe022500[];
extern const char gXcNameMe022700[];
extern const char gXcNameMe022900[];
extern const char gXcNameMe023000[];
extern const char gXcNameMe023100[];
extern const char gXcNameMe023200[];
extern const char gXcNameMe023300[];
extern const char gXcNameMe023400[];
extern const char gXcNameMe023800[];
extern const char gXcNameMe024000[];
extern const char gXcNameMe024100[];
extern const char gXcNameMe024200[];
extern const char gXcNameMe024300[];
extern const char gXcNameMe024400[];
extern const char gXcNameMe024500[];
extern const char gXcNameMe024700[];
extern const char gXcNameMe024800[];
extern const char gXcNameMe024900[];
extern const char gXcNameMe025000[];
extern const char gXcNameMe025050[];
extern const char gXcNameMe025200[];
extern const char gXcNameMe025400[];
extern const char gXcNameMe025500[];
extern const char gXcNameMe025900[];
extern const char gXcNameMe025920[];
extern const char gXcNameMe030200[];
extern const char gXcNameMe030300[];
extern const char gXcNameMe030400[];
extern const char gXcNameMe030500[];
extern const char gXcNameMe030710[];
extern const char gXcNameMe030800[];
extern const char gXcNameMe031000[];
extern const char gXcNameMe031100[];
extern const char gXcNameMe040100[];
extern const char gXcNameMe040200[];
extern const char gXcNameMe040300[];
extern const char gXcNameMe040400[];
extern const char gXcNameMe040410[];
extern const char gXcNameMe040500[];
extern const char gXcNameMe040800[];
extern const char gXcNameMe040900[];
extern const char gXcNameMe040910[];
extern const char gXcNameMe040920[];
extern const char gXcNameMe041000[];
extern const char gXcNameMe041100[];
extern const char gXcNameMe041300[];
extern const char gXcNameMe041500[];
extern const char gXcNameMe041600[];
extern const char gXcNameMe041700[];
extern const char gXcNameMe041800[];
extern const char gXcNameMe041900[];
extern const char gXcNameMe041910[];
extern const char gXcNameMe050010[];
extern const char gXcNameMe050100[];
extern const char gXcNameMe050250[];
extern const char gXcNameMe050300[];
extern const char gXcNameMe050400[];
extern const char gXcNameMe050500[];
extern const char gXcNameMe050600[];
extern const char gXcNameMe050700[];
extern const char gXcNameMe050800[];
extern const char gXcNameMe050810[];
extern const char gXcNameMe050900[];
extern const char gXcNameMe051000[];
extern const char gXcNameMe051100[];
extern const char gXcNameMe051200[];
extern const char gXcNameMe051205[];
extern const char gXcNameMe051210[];
extern const char gXcNameMe051220[];
extern const char gXcNameMe051230[];
extern const char gXcNameMe051300[];
extern const char gXcNameMe051320[];
extern const char gXcNameMe051350[];
extern const char gXcNameMe060010[];
extern const char gXcNameMe060100[];
extern const char gXcNameMe060200[];
extern const char gXcNameMe060310[];
extern const char gXcNameMe060710[];
extern const char gXcNameMe060800[];
extern const char gXcNameMe060900[];
extern const char gXcNameMe060950[];
extern const char gXcNameMe061000[];
extern const char gXcNameMe061100[];
extern const char gXcNameMe061150[];
extern const char gXcNameMe061200[];
extern const char gXcNameMe061250[];
extern const char gXcNameMe061300[];
extern const char gXcNameMe061410[];
extern const char gXcNameMe061500[];
extern const char gXcNameMe061800[];
extern const char gXcNameMe070110[];
extern const char gXcNameMe070115[];
extern const char gXcNameMe070120[];
extern const char gXcNameMe070200[];
extern const char gXcNameMe070210[];
extern const char gXcNameMe070300[];
extern const char gXcNameMe070600[];
extern const char gXcNameMe070700[];
extern const char gXcNameMe070800[];
extern const char gXcNameMe070900[];
extern const char gXcNameMe071100[];
extern const char gXcNameMe071150[];
extern const char gXcNameMe071200[];
extern const char gXcNameMe071300[];
extern const char gXcNameMe071600[];
extern const char gXcNameMe071700[];
extern const char gXcNameMe071900[];
extern const char gXcNameMe072110[];
extern const char gXcNameMe072130[];
extern const char gXcNameMe072200[];
extern const char gXcNameMe072210[];
extern const char gXcNameMe072300[];
extern const char gXcNameMe072500[];
extern const char gXcNameMe072710[];
extern const char gXcNameMe073010[];
extern const char gXcNameMe073110[];
extern const char gXcNameMe073400[];
extern const char gXcNameMe073700[];
extern const char gXcNameMe080020[];
extern const char gXcNameMe080040[];
extern const char gXcNameMe080050[];
extern const char gXcNameMe080060[];
extern const char gXcNameMe080070[];
extern const char gXcNameMe080080[];
extern const char gXcNameMe080100[];
extern const char gXcNameMe080150[];
extern const char gXcNameMe080200[];
extern const char gXcNameMe080300[];
extern const char gXcNameMe080310[];
extern const char gXcNameMe080500[];
extern const char gXcNameMe080810[];
extern const char gXcNameMe081000[];
extern const char gXcNameMe081150[];
extern const char gXcNameMe081200[];
extern const char gXcNameMe081250[];
extern const char gXcNameMe081300[];
extern const char gXcNameMe081350[];
extern const char gXcNameMe081400[];
extern const char gXcNameMe081410[];
extern const char gXcNameMe081510[];
extern const char gXcNameMe081530[];
extern const char gXcNameMe081700[];
extern const char gXcNameMe081710[];
extern const char gXcNameMe081720[];
extern const char gXcNameMe081750[];
extern const char gXcNameMe081760[];
extern const char gXcNameMe081900[];
extern const char gXcNameMe082000[];
extern const char gXcNameMe082100[];
extern const char gXcNameMe082200[];
extern const char gXcNameMe082300[];
extern const char gXcNameMe082400[];
extern const char gXcNameMe082500[];
extern const char gXcNameMe082600[];
extern const char gXcNameMe082700[];
extern const char gXcNameMe082900[];
extern const char gXcNameMe083100[];
extern const char gXcNameMe083310[];
extern const char gXcNameMe083400[];
extern const char gXcNameMe083500[];
extern const char gXcNameMe083700[];
extern const char gXcNameMe090150[];
extern const char gXcNameMe090250[];
extern const char gXcNameMe090300[];
extern const char gXcNameMe090400[];
extern const char gXcNameMe090410[];
extern const char gXcNameMe090420[];
extern const char gXcNameMe090500[];
extern const char gXcNameMe090600[];
extern const char gXcNameMe090610[];
extern const char gXcNameMe090800[];
extern const char gXcNameMe091200[];
extern const char gXcNameMe091300[];
extern const char gXcNameMe091400[];
extern const char gXcNameMe091700[];
extern const char gXcNameMe091900[];
extern const char gXcNameMe092000[];
extern const char gXcNameMe092400[];
extern const char gXcNameMe092500[];
extern const char gXcNameMe092610[];
extern const char gXcNameMe092700[];
extern const char gXcNameMe092800[];
extern const char gXcNameMe093200[];
extern const char gXcNameMe093700[];
extern const char gXcNameMe093810[];
extern const char gXcNameMe093820[];
extern const char gXcNameMe093840[];
extern const char gXcNameMe093850[];
extern const char gXcNameMe093860[];
extern const char gXcNameMe093900[];
extern const char gXcNameMe094000[];
extern const char gXcNameMe094100[];
extern const char gXcNameMe094200[];
extern const char gXcNameMe094300[];
extern const char gXcNameMe094810[];
extern const char gXcNameMe094910[];
extern const char gXcNameMe100110[];
extern const char gXcNamePacBat[];
extern const char gXcNameShionSp01a[];
extern const char gXcNameShionSp02a[];
extern const char gXcNameShionSp03a[];
extern const char gXcNameJinSp01a[];
extern const char gXcNameJinSp02a[];
extern const char gXcNameMomoSp01a[];
extern const char gXcNameMomoSp02a[];
extern const char gXcNameMomoSp03a[];
extern const char gXcNameKosmosSp02a[];
extern const char gXcNameKosmosSp03a[];
extern const char gXcNameChaosSp01a[];
extern const char gXcNameChaosSp02a[];
extern const char gXcNameChaosSp03a[];
extern const char gXcNameJrSp01a[];
extern const char gXcNameJrSp02a[];
extern const char gXcNameJrSp03a[];
extern const char gXcNameZebulunSp01a[];
extern const char gXcNameZebulunSp02a[];
extern const char gXcNameZebulunSp03a[];
extern const char gXcNameDinahSp02a[];
extern const char gXcNameDinahSp03a[];
extern const char gXcNameTop004Sp01a[];
extern const char gXcNameTop005Sp01a[];
extern const char gXcNameTop008Sp01a[];
extern const char gXcNameTop010Sp01a[];
extern const char gXcNameTop011Sp01a[];
extern const char gXcNameTop019Sp01a[];
extern const char gXcNameTop020Sp01a[];
extern const char gXcNameTop021Sp01a[];
extern const char gXcNameTop022Sp01a[];
extern const char gXcNameTop024Sp01a[];
extern const char gXcNameTop025Sp01a[];
extern const char gXcNameTop026Sp01a[];
extern const char gXcNameTop028Sp01a[];
extern const char gXcNameTop029Sp01a[];
extern const char gXcNameTop031Sp01a[];
extern const char gXcNameTopDmy0[];
extern const char gXcNameTopDmy1[];
extern const char gXcNameTopDmy2[];
extern const char gXcNameTopDmy3[];
extern const char gXcNameTopDmy4[];
extern const char gXcNameEtl001[];
extern const char gXcNameEtl002[];
extern const char gXcNameEtl003[];
extern const char gXcNameEtl004[];
extern const char gXcNameEtl005[];
extern const char gXcNameEtl006[];
extern const char gXcNameEtl007[];
extern const char gXcNameEtl008[];
extern const char gXcNameEtl009[];
extern const char gXcNameEtl010[];
extern const char gXcNameEtl011[];
extern const char gXcNameEtl012[];
extern const char gXcNameEtl013[];
extern const char gXcNameEtl014[];
extern const char gXcNameEtl015[];
extern const char gXcNameEtl016[];
extern const char gXcNameEtl017[];
extern const char gXcNameEtl018[];
extern const char gXcNameEtl019[];
extern const char gXcNameEtl020[];
extern const char gXcNameEtl021[];
extern const char gXcNameEtl022[];
extern const char gXcNameEtl023[];
extern const char gXcNameEtl024[];
extern const char gXcNameEtl025[];
extern const char gXcNameEtl026[];
extern const char gXcNameEtl027[];
extern const char gXcNameEtl028[];
extern const char gXcNameEtl029[];
extern const char gXcNameEtl030[];
extern const char gXcNameEtl031[];
extern const char gXcNameEtl032[];
extern const char gXcNameEtl033[];
extern const char gXcNameEtl034[];
extern const char gXcNameEtl035[];
extern const char gXcNameEtl036[];
extern const char gXcNameEtl037[];
extern const char gXcNameEtl038[];
extern const char gXcNameEtl039[];
extern const char gXcNameEtl040[];
extern const char gXcNameEtl041[];
extern const char gXcNameEtl042[];
extern const char gXcNameEtl043[];
extern const char gXcNameEtl044[];
extern const char gXcNameEtl045[];
extern const char gXcNameEtl046[];
extern const char gXcNameEtl047[];
extern const char gXcNameEtl048[];
extern const char gXcNameEtl049[];
extern const char gXcNameEtl050[];
extern const char gXcNameEtl051[];
extern const char gXcNameEtl052[];
extern const char gXcNameEtl053[];
extern const char gXcNameEtl054[];
extern const char gXcNameEtl055[];
extern const char gXcNameEtl056[];
extern const char gXcNameEtl057[];
extern const char gXcNameEtl058[];
extern const char gXcNameEtl059[];
extern const char gXcNameEtl060[];
extern const char gXcNameEtl061[];
extern const char gXcNameEtl062[];
extern const char gXcNameEtl063[];
extern const char gXcNameEtl064[];
extern const char gXcNameEtl065[];
extern const char gXcNameEtl066[];
extern const char gXcNameEtl067[];
extern const char gXcNameEtl068[];
extern const char gXcNameEtl069[];
extern const char gXcNameEtl070[];
extern const char gXcNameEtl071[];
extern const char gXcNameEtl072[];
extern const char gXcNameEtl073[];
extern const char gXcNameEtl074[];
extern const char gXcNameEtl075[];
extern const char gXcNameEtl076[];
extern const char gXcNameEtl077[];
extern const char gXcNameEtl078[];
extern const char gXcNameEtl079[];
extern const char gXcNameEtl080[];
extern const char gXcNameEtl081[];
extern const char gXcNameEtl082[];
extern const char gXcNameEtl083[];
extern const char gXcNameEtl084[];
extern const char gXcNameEtl085[];
extern const char gXcNameEtl086[];
extern const char gXcNameEtl087[];
extern const char gXcNameEtl088[];
extern const char gXcNameItm001[];
extern const char gXcNameItm002[];
extern const char gXcNameItm003[];
extern const char gXcNameItm004[];
extern const char gXcNameItm005[];
extern const char gXcNameItm006[];
extern const char gXcNameItm007[];
extern const char gXcNameItm008[];
extern const char gXcNameItm009[];
extern const char gXcNameItm010[];
extern const char gXcNameItm011[];
extern const char gXcNameItm012[];
extern const char gXcNameItm013[];
extern const char gXcNameItm014[];
extern const char gXcNameItm015[];
extern const char gXcNameItm016[];
extern const char gXcNameItm017[];
extern const char gXcNameItm018[];
extern const char gXcNameItm019[];
extern const char gXcNameItm020[];
extern const char gXcNameItm021[];
extern const char gXcNameItm022[];
extern const char gXcNameItm023[];
extern const char gXcNameItm024[];
extern const char gXcNameItm025[];
extern const char gXcNameItm026[];
extern const char gXcNameItm027[];
extern const char gXcNameItm028[];
extern const char gXcNameItm029[];
extern const char gXcNameItm030[];
extern const char gXcNameItm031[];
extern const char gXcNameItm032[];
extern const char gXcNameItm033[];
extern const char gXcNameItm034[];
extern const char gXcNameItm035[];
extern const char gXcNameItm036[];
extern const char gXcNameItm037[];
extern const char gXcNameItm038[];
extern const char gXcNameItm039[];
extern const char gXcNameItm040[];
extern const char gXcNameItm041[];
extern const char gXcNameItm042[];
extern const char gXcNameItm043[];
extern const char gXcNameItm044[];
extern const char gXcNameMot[];
extern const char gXcNameFaceAllFap[];
extern const char gXcNameEfEsp[];
extern const char gXcNameDefaultEsp[];
extern const char gXcNameCfdefEsp[];
extern const char gXcNameEfMap[];
extern const char gXcNameSndDat[];
extern const char gXcNameSndAdx[];
extern const char gAssetCodeE01Text[];
extern const char gAssetCodeE02Text[];
extern const char gAssetCodeE03Text[];
extern const char gXcNameE03B[];
extern const char gAssetCodeE04Text[];
extern const char gAssetCodeE05Text[];
extern const char gAssetCodeE06Text[];
extern const char gAssetCodeE07Text[];
extern const char gAssetCodeE08Text[];
extern const char gAssetCodeE10Text[];
extern const char gXcNameE10B[];
extern const char gAssetCodeE11Text[];
extern const char gXcNameE11B[];
extern const char gAssetCodeE12Text[];
extern const char gXcNameE12B[];
extern const char gAssetCodeE14Text[];
extern const char gAssetCodeE15Text[];
extern const char gAssetCodeE16Text[];
extern const char gXcNameE171[];
extern const char gXcNameE172[];
extern const char gAssetCodeE18Text[];
extern const char gAssetCodeE19Text[];
extern const char gXcNameE192[];
extern const char gAssetCodeE20Text[];
extern const char gAssetCodeE21Text[];
extern const char gXcNameE21B[];
extern const char gAssetCodeE22Text[];
extern const char gXcNameE22B[];
extern const char gXcNameE24A[];
extern const char gXcNameE24B[];
extern const char gAssetCodeE25Text[];
extern const char gXcNameE25B[];
extern const char gAssetCodeE26Text[];
extern const char gXcNameE26B[];
extern const char gAssetCodeE27Text[];
extern const char gXcNameE27B[];
extern const char gAssetCodeE28Text[];
extern const char gXcNameE291[];
extern const char gXcNameE292[];
extern const char gAssetCodeE30Text[];
extern const char gXcNameE30B[];
extern const char gXcNameE30C[];
extern const char gAssetCodeE31Text[];
extern const char gAssetCodeE32Text[];
extern const char gAssetCodeE35Text[];
extern const char gXcNameE36A[];
extern const char gXcNameE36B[];
extern const char gAssetCodeE37Text[];
extern const char gXcNameE37B[];
extern const char gAssetCodeE38Text[];
extern const char gXcNameE38B[];
extern const char gAssetCodeE39Text[];
extern const char gXcNameE39B[];
extern const char gXcNameE401[];
extern const char gXcNameE402[];
extern const char gXcNameE411[];
extern const char gXcNameE412[];
extern const char gXcNameE413[];
extern const char gAssetCodeE42Text[];
extern const char gAssetCodeE43Text[];
extern const char gAssetCodeE44Text[];
extern const char gAssetCodeE45Text[];
extern const char gXcNameE461[];
extern const char gXcNameE462[];
extern const char gAssetCodeE47Text[];
extern const char gXcNameE47B[];
extern const char gXcNameE481[];
extern const char gXcNameE482[];
extern const char gXcNameE482B[];
extern const char gAssetCodeE49Text[];
extern const char gXcNameE49B[];
extern const char gAssetCodeE50Text[];
extern const char gXcNameE511[];
extern const char gXcNameE511B[];
extern const char gXcNameE512A[];
extern const char gXcNameE512B[];
extern const char gAssetCodeE52Text[];
extern const char gAssetCodeE53Text[];
extern const char gAssetCodeE54Text[];
extern const char gXcNameE55EndingFullsize[];
extern const char gXcNameE551[];
extern const char gXcNameE552[];
extern const char gAssetCodeC01Text[];
extern const char gXcNameC01B[];
extern const char gAssetCodeC02Text[];
extern const char gXcNameC02B[];
extern const char gAssetCodeC03Text[];
extern const char gAssetCodeC04Text[];
extern const char gXcNameC04B[];
extern const char gAssetCodeC05Text[];
extern const char gXcNameC05B[];
extern const char gAssetCodeC06Text[];
extern const char gAssetCodeC07Text[];
extern const char gAssetCodeC08Text[];
extern const char gXcNameC08B[];
extern const char gAssetCodeC09Text[];
extern const char gAssetCodeC10Text[];
extern const char gXcNameC10B[];
extern const char gAssetCodeC11Text[];
extern const char gXcNameC11B[];
extern const char gAssetCodeC12Text[];
extern const char gAssetCodeC13Text[];
extern const char gAssetCodeC14Text[];
extern const char gAssetCodeC15Text[];
extern const char gXcNameC15B[];
extern const char gAssetCodeC16Text[];
extern const char gAssetCodeC17Text[];
extern const char gAssetCodeC18Text[];
extern const char gAssetCodeC19Text[];
extern const char gAssetCodeC20Text[];
extern const char gAssetCodeC21Text[];
extern const char gAssetCodeC22Text[];
extern const char gAssetCodeC23Text[];
extern const char gXcNameC23B[];
extern const char gAssetCodeC24Text[];
extern const char gAssetCodeA01Text[];
extern const char gAssetCodeS01Text[];
extern const char gAssetCodeS02Text[];
extern const char gAssetCodeS04Text[];
extern const char gXcNameS05A[];
extern const char gXcNameS05B[];
extern const char gXcNameS05C[];
extern const char gAssetCodeM02Text[];
extern const char gAssetCodeM09Text[];
extern const char gAssetCodeM11Text[];
extern const char gAssetCodeM32Text[];
extern const char gAssetCodeM55Text[];
extern const char gXcNameM55B[];
extern const char gAssetCodeM56Text[];
extern const char gAssetCodeM57Text[];
extern const char gAssetCodeM78Text[];
extern const char gAssetCodeB01Text[];
extern const char gAssetCodeB02Text[];
extern const char gAssetCodeB03Text[];
extern const char gAssetCodeB04Text[];
extern const char gAssetCodeB05Text[];
extern const char gAssetCodeB06Text[];
extern const char gAssetCodeB07Text[];
extern const char gAssetCodeB08Text[];
extern const char gAssetCodeB09Text[];
extern const char gAssetCodeB10Text[];
extern const char gAssetCodeB11Text[];
extern const char gAssetCodeB12Text[];
extern const char gAssetCodeB13Text[];
extern const char gAssetCodeB14Text[];
extern const char gAssetCodeB15Text[];
extern const char gAssetCodeB16Text[];
extern const char gAssetCodeB17Text[];
extern const char gAssetCodeB18Text[];
extern const char gAssetCodeB19Text[];
extern const char gAssetCodeB20Text[];
extern const char gAssetCodeB21Text[];
extern const char gAssetCodeB22Text[];
extern const char gXcNameM24[];
extern const char gXcNameM30[];
extern const char gXcNameM08[];
extern const char gXcNameM11[];
extern const char gXcNameM13[];
extern const char gXcNameM14[];
extern const char gXcNameC04C[];
extern const char gXcNameC04D[];
extern const char gXcNameC04E[];
extern const char gXcNameC04F[];
extern const char gXcNameB01B[];
extern const char gXcNameB01C[];
extern const char gXcNameSndAdxBatVoice[];
extern const char gXcNameKosmos1Sp01a[];
extern const char gXcNameKosmos1Sp02a[];
extern const char gXcNameKosmos1Sp03a[];
extern const char gXcNameKosmos2Sp01a[];
extern const char gXcNameKosmos2Sp02a[];
extern const char gXcNameKosmos2Sp03a[];
extern const char gXcNameTop006Sp01a[];
extern const char gXcNameTop013Sp01a[];
extern const char gXcNameTop018Sp01a[];
extern const char gXcNameTop027Sp01a[];
extern const char gXcNameTop032Sp01a[];
extern const char gXcNameBat[];
extern const char gXcNameBatleBgSb[];
extern const char gXcNameUMDB01Sb[];
extern const char gXcNameUMDB02Sb[];
extern const char gXcNameUMDB03Sb[];
extern const char gXcNameUMDB04Sb[];
extern const char gXcNameSPCB01Sb[];
extern const char gXcNameMUJB01Sb[];
extern const char gXcNameELSB01Sb[];
extern const char gXcNameZDAB01Sb[];
extern const char gXcNameZDAB02Sb[];
extern const char gXcNameZDAB03Sb[];
extern const char gXcNameZDAB04Sb[];
extern const char gXcNameZDAB05Sb[];
extern const char gXcNameRENB01Sb[];
extern const char gXcNameRENB02Sb[];
extern const char gXcNameRENB03Sb[];
extern const char gXcNameMORB01Sb[];
extern const char gXcNameMORB02Sb[];
extern const char gXcNameMORB03Sb[];
extern const char gXcNameKYOB01Sb[];
extern const char gXcNameKYOB02Sb[];
extern const char gXcNameDOUB01Sb[];
extern const char gXcNameDOUB02Sb[];
extern const char gXcNameCITB01Sb[];
extern const char gXcNameHOSB01Sb[];
extern const char gXcNameHOSB02Sb[];
extern const char gXcNameHOSB03Sb[];
extern const char gXcNameHOSB04Sb[];
extern const char gXcNameHOSB05Sb[];
extern const char gXcNameHOSB06Sb[];
extern const char gXcNameHOSB07Sb[];
extern const char gXcNameHOSB08Sb[];
extern const char gXcNameRAVB01Sb[];
extern const char gXcNameRAVB02Sb[];
extern const char gXcNameRAVB03Sb[];
extern const char gXcNameRAVB04Sb[];
extern const char gXcNameMERB01Sb[];
extern const char gXcNameMERB02Sb[];
extern const char gXcNameMERB03Sb[];
extern const char gXcNameDYUB01Sb[];
extern const char gXcNameDYUB02Sb[];
extern const char gXcNameDYUB03Sb[];
extern const char gXcNameHAKB01Sb[];
extern const char gXcNameHAKB02Sb[];
extern const char gXcNameHAKB03Sb[];
extern const char gXcNameHAKB04Sb[];
extern const char gXcNameHAKB05Sb[];
extern const char gXcNameHAKB06Sb[];
extern const char gXcNameHAKB07Sb[];
extern const char gXcNameHAKB08Sb[];
extern const char gXcNameHAKB09Sb[];
extern const char gXcNameHAKB10Sb[];
extern const char gXcNameHAKB11Sb[];
extern const char gXcNameHAKB12Sb[];
extern const char gXcNameHAKB13Sb[];
extern const char gXcNameMIKB01Sb[];
extern const char gXcNameMIKB02Sb[];
extern const char gXcNameMIKB03Sb[];
extern const char gXcNameMIKB04Sb[];
extern const char gXcNameMIKB05Sb[];
extern const char gXcNameMIKB06Sb[];
extern const char gXcNameMIKB07Sb[];
extern const char gXcNameMIKB08Sb[];
extern const char gXcNameMIKB09Sb[];
extern const char gXcNameMIKB10Sb[];
extern const char gXcNameMIKB11Sb[];
extern const char gXcNameMIKB12Sb[];
extern const char gXcNameMIKB13Sb[];
extern const char gXcNameBatdatBin[];
extern const char gXcNameRoboMvsBin[];
extern const char gXcNameEvt[];
extern const char gXcNameMov[];
extern const char gXcNameMnu[];
extern const char gXcNameWindow0Xtx[];
extern const char gXcNameWindow1Xtx[];
extern const char gXcNameWindow2Xtx[];
extern const char gXcNameMenutextTxd[];
extern const char gXcNameNjBtlTextBin[];
extern const char gXcNameNjDBcommonBin[];
extern const char gXcNameDBCBin[];
extern const char gXcNameDBC2Bin[];
extern const char gXcNameSegmentFileDataBin[];
extern const char gXcNameNjDataTextBin[];
extern const char gXcNameMVtextBin[];
extern const char gXcNameWallJpg[];
extern const char gXcNameUmnPxy[];
extern const char gXcNameUmnTxy[];
extern const char gXcNameSkillbgBin[];
extern const char gXcNameUmnBin[];
extern const char gXcNameCtrlXtx[];
extern const char gXcNameItemcapXtx[];
extern const char gXcNameSegcapXtx[];
extern const char gXcNameJpg[];
extern const char gXcNameMvE3obj002Xap[];
extern const char gXcNameMvE3obj003Xap[];
extern const char gXcNameMvE3obj004Xap[];
extern const char gXcNameMvE3obj005Xap[];
extern const char gXcNameMvE3obj006Xap[];
extern const char gXcNameMvE3obj022Xap[];
extern const char gXcNameMvE3obj023Xap[];
extern const char gXcNameMvE3obj024Xap[];
extern const char gXcNameMvE3obj029Xap[];
extern const char gXcNameMvE3obj074Xap[];
extern const char gXcNameMvE3obj131Xap[];
extern const char gXcNameMvE3obj148Xap[];
extern const char gXcNameMvE3obj223Xap[];
extern const char gXcNameMvC3maria00Xap[];
extern const char gXcNameMvM3npdr12Xap[];
extern const char gXcNameMvM3npdr15Xap[];
extern const char gXcNameMvM3npcr17Xap[];
extern const char gXcNameMvM3npcr19Xap[];
extern const char gXcNameMvM3npcr20Xap[];
extern const char gXcNameMvM3npdr21Xap[];
extern const char gXcNameMvErude01Xap[];
extern const char gXcNameMvErude02Xap[];
extern const char gXcNameMvErude03Xap[];
extern const char gXcNameMvTop031Xap[];
extern const char gXcNameMvTop008Xap[];
extern const char gXcNameC3Shion00Fap[];
extern const char gXcNameC3AlbeltHFap[];
extern const char gXcNameC3AllenHFap[];
extern const char gXcNameC3ChaosHFap[];
extern const char gXcNameC3GaignunH02Fap[];
extern const char gXcNameC3GaignunHFap[];
extern const char gXcNameC3JinHFap[];
extern const char gXcNameC3JrHFap[];
extern const char gXcNameC3KebinH01Fap[];
extern const char gXcNameC3KebinHFap[];
extern const char gXcNameC3KosmosoHFap[];
extern const char gXcNameC3MarglisHFap[];
extern const char gXcNameC3MomoHFap[];
extern const char gXcNameC3ShionHFap[];
extern const char gXcNameC3TerosHFap[];
extern const char gXcNameC3VirgilH01Fap[];
extern const char gXcNameC3VirgilHFap[];
extern const char gXcNameC3VirhelmHFap[];
extern const char gXcNameC3ZiggyHFap[];
extern const char gXcNameMg1[];
extern const char gXcNameMg1Com[];
extern const char gXcNameMotionMGshion00Sme[];
extern const char gXcNameMotionMGjr00Sme[];
extern const char gXcNameMotionMGmomoSme[];
extern const char gXcNameMotionMGziggy00Sme[];
extern const char gXcNameMotionMGjin00Sme[];
extern const char gXcNameMotionMGchaos00Sme[];
extern const char gXcNameMotionMGkosmos00Sme[];
extern const char gXcNameMotionMGallen00Sme[];
extern const char gXcNameMotionMGmathewsSme[];
extern const char gXcNameMotionMGtonnySme[];
extern const char gXcNameMotionMGhammerSme[];
extern const char gXcNameMotionMGhakaseSme[];
extern const char gXcNameMotionMGscottSme[];
extern const char gXcNameMotionMGmiyuki00Sme[];
extern const char gXcNameMotionMGalbeltSme[];
extern const char gXcNameMotionMGgaignunSme[];
extern const char gXcNameMotionMGcanan00Sme[];
extern const char gXcNameMotionMGmarySme[];
extern const char gXcNameMotionMGshelleySme[];
extern const char gXcNameProg[];
extern const char gXcNameMap[];
extern const char gXcNameChr[];
extern const char gXcNameWpn[];
extern const char gXcNameXtx[];
extern const char gXcNameSme[];
extern const char gXcNameEsp[];
extern const char gXcNameDat[];
extern const char gXcNameDap[];
extern const char gXcNameAdx[];
extern const char gSoundBankSuffixText[];

const char *gXcMdlMapCfNames[284] = {
    gXcNameMdlMapCf, gXcNameE3CIT01, gXcNameE3CIT02, gXcNameE3CIT03,
    gXcNameE3CIT04, gXcNameE3CIT05, gXcNameE3CIT06, gXcNameE3CIT07,
    gXcNameE3CIT08, gXcNameE3CIT09, gXcNameE3CIT10, gXcNameE3CIT11,
    gXcNameE3DOU01, gXcNameE3DOU02, gXcNameE3DOU03, gXcNameE3DOU04,
    gXcNameE3DOU05, gXcNameE3DOU06, gXcNameE3DOU07, gXcNameE3DOU08,
    gXcNameE3DOU09, gXcNameE3DOU10, gXcNameE3DOU11, gXcNameE3DOU12,
    gXcNameE3DYU01, gXcNameE3DYU02, gXcNameE3DYU03, gXcNameE3DYU04,
    gXcNameE3DYU05, gXcNameE3DYU06, gXcNameE3DYU07, gXcNameE3DYU08,
    gXcNameE3DYU09, gXcNameE3DYU10, gXcNameE3DYU11, gXcNameE3DYU12,
    gXcNameE3DYU13, gXcNameE3ELS01, gXcNameE3ELS02, gXcNameE3ELS03,
    gXcNameE3ELS04, gXcNameE3ELS05, gXcNameE3ELS06, gXcNameE3ELS07,
    gXcNameE3ELS08, gXcNameE3ELS09, gXcNameE3ELS10, gXcNameE3HAK01,
    gXcNameE3HAK02, gXcNameE3HAK03, gXcNameE3HAK04, gXcNameE3HAK05,
    gXcNameE3HAK06, gXcNameE3HAK07, gXcNameE3HAK08, gXcNameE3HAK09,
    gXcNameE3HAK10, gXcNameE3HAK11, gXcNameE3HAK12, gXcNameE3HAK13,
    gXcNameE3HAK14, gXcNameE3HAK15, gXcNameE3HAK16, gXcNameE3HAK17,
    gXcNameE3HAK18, gXcNameE3HAK19, gXcNameE3HAK20, gXcNameE3HAK21,
    gXcNameE3HAK22, gXcNameE3HOS01, gXcNameE3HOS02, gXcNameE3HOS03,
    gXcNameE3HOS04, gXcNameE3HOS05, gXcNameE3HOS06, gXcNameE3HOS07,
    gXcNameE3HOS08, gXcNameE3HOS09, gXcNameE3HOS10, gXcNameE3HOS11,
    gXcNameE3HOS12, gXcNameE3HOS13, gXcNameE3HOS14, gXcNameE3HOS15,
    gXcNameE3HOS16, gXcNameE3HOS17, gXcNameE3HOS18, gXcNameE3HOS19,
    gXcNameE3HOS20, gXcNameE3HOS21, gXcNameE3HOS22, gXcNameE3HOS23,
    gXcNameE3HOS24, gXcNameE3HOS25, gXcNameE3KYM01, gXcNameE3KYM02,
    gXcNameE3KYO01, gXcNameE3KYO02, gXcNameE3KYO03, gXcNameE3KYO04,
    gXcNameE3KYO05, gXcNameE3KYO06, gXcNameE3KYO07, gXcNameE3MER01,
    gXcNameE3MER02, gXcNameE3MER03, gXcNameE3MER04, gXcNameE3MER05,
    gXcNameE3MER06, gXcNameE3MER07, gXcNameE3MIK01, gXcNameE3MIK02,
    gXcNameE3MIK03, gXcNameE3MIK04, gXcNameE3MIK05, gXcNameE3MIK06,
    gXcNameE3MIK07, gXcNameE3MIK08, gXcNameE3MIK09, gXcNameE3MIK10,
    gXcNameE3MIK11, gXcNameE3MIK12, gXcNameE3MIK13, gXcNameE3MIK14,
    gXcNameE3MIK15, gXcNameE3MIK16, gXcNameE3MIK17, gXcNameE3MIK18,
    gXcNameE3MIK19, gXcNameE3MIK20, gXcNameE3MIK21, gXcNameE3MIK22,
    gXcNameE3MIK23, gXcNameE3MIK24, gXcNameE3MIK25, gXcNameE3MOR01,
    gXcNameE3MOR02, gXcNameE3MOR03, gXcNameE3MOR04, gXcNameE3MOR05,
    gXcNameE3MOR06, gXcNameE3MOR07, gXcNameE3MOR08, gXcNameE3MOR09,
    gXcNameE3MOR10, gXcNameE3MOR11, gXcNameE3MOR12, gXcNameE3MOR13,
    gXcNameE3MOR14, gXcNameE3MOR15, gXcNameE3MOR16, gXcNameE3MOR17,
    gXcNameE3MUJ01, gXcNameE3MUJ02, gXcNameE3MUJ03, gXcNameE3MUJ04,
    gXcNameE3MUJ05, gXcNameE3RAV01, gXcNameE3RAV02, gXcNameE3RAV03,
    gXcNameE3RAV04, gXcNameE3RAV05, gXcNameE3RAV06, gXcNameE3RAV07,
    gXcNameE3RAV08, gXcNameE3RAV09, gXcNameE3RAV10, gXcNameE3RAV11,
    gXcNameE3RAV12, gXcNameE3RAV13, gXcNameE3RAV14, gXcNameE3RAV15,
    gXcNameE3RAV16, gXcNameE3RAV17, gXcNameE3RAV18, gXcNameE3RAV19,
    gXcNameE3RAV20, gXcNameE3RAV21, gXcNameE3RAV22, gXcNameE3RAV23,
    gXcNameE3REN01, gXcNameE3REN02, gXcNameE3REN03, gXcNameE3REN04,
    gXcNameE3REN05, gXcNameE3REN06, gXcNameE3REN07, gXcNameE3REN08,
    gXcNameE3REN09, gXcNameE3REN10, gXcNameE3REN11, gXcNameE3REN12,
    gXcNameE3REN13, gXcNameE3REN14, gXcNameE3REN15, gXcNameE3REN16,
    gXcNameE3REN17, gXcNameE3REN18, gXcNameE3SYU01, gXcNameE3SYU02,
    gXcNameE3SYU03, gXcNameE3SYU04, gXcNameE3SYU05, gXcNameE3SYU06,
    gXcNameE3SYU07, gXcNameE3SYU08, gXcNameE3SYU09, gXcNameE3SYU10,
    gXcNameE3SYU11, gXcNameE3SYU12, gXcNameE3SYU13, gXcNameE3SYU14,
    gXcNameE3SYU15, gXcNameE3UMD01, gXcNameE3UMD02, gXcNameE3UMD03,
    gXcNameE3UMD04, gXcNameE3UMD05, gXcNameE3UMD06, gXcNameE3UMD07,
    gXcNameE3UMD08, gXcNameE3UMD09, gXcNameE3UMD10, gXcNameE3ZCF01,
    gXcNameE3ZCF02, gXcNameE3ZCF03, gXcNameE3ZCF04, gXcNameE3ZCF05,
    gXcNameE3ZCF06, gXcNameE3ZCF07, gXcNameE3ZCF08, gXcNameE3ZCF09,
    gXcNameE3ZCF10, gXcNameE3ZCF11, gXcNameE3ZCF12, gXcNameE3ZCF13,
    gXcNameE3ZCF14, gXcNameE3ZCF15, gXcNameE3ZCF16, gXcNameE3ZDA01,
    gXcNameE3ZDA02, gXcNameE3ZDA03, gXcNameE3ZDA04, gXcNameE3ZDA05,
    gXcNameE3ZDA06, gXcNameE3ZDA07, gXcNameE3ZDA08, gXcNameE3ZDA09,
    gXcNameE3ZDA10, gXcNameE3ZDA11, gXcNameE3ZDA12, gXcNameE3ZDA13,
    gXcNameE3ZDA14, gXcNameE3ZDA15, gXcNameE3ZDA16, gXcNameE3ZDA17,
    gXcNameE3ZDA18, gXcNameE3ZDA19, gXcNameE3ZDA20, gXcNameE3ZDA21,
    gXcNameE3ZDA22, gXcNameE3MEV01, gXcNameE3MEV02, gXcNameE3MEV03,
    gXcNameE3MEV04, gXcNameE3MEV05, gXcNameE3MEV06, gXcNameE3MEV07,
    gXcNameE3MEV08, gXcNameE3MEV09, gXcNameE3MEV10, gXcNameE3MEV11,
    gXcNameE3MEV12, gXcNameE3MEV13, gXcNameE3MEV14, gXcNameE3MEV15,
    gXcNameE3MEV16, gXcNameE3MEV17, gXcNameE3MEV18, gXcNameE3MEV19,
    gXcNameE3MEV20, gXcNameE3MEV21, gXcNameE3MEV22, gXcNameE3MEV23
};

const char *gXcMdlMapBatNames[70] = {
    gXcNameMdlMapBat, gXcNameBatleBg, gXcNameUMDB01, gXcNameUMDB02,
    gXcNameUMDB03, gXcNameUMDB04, gXcNameSPCB01, gXcNameMUJB01,
    gXcNameELSB01, gXcNameZDAB01, gXcNameZDAB02, gXcNameZDAB03,
    gXcNameZDAB04, gXcNameZDAB05, gXcNameRENB01, gXcNameRENB02,
    gXcNameRENB03, gXcNameMORB01, gXcNameMORB02, gXcNameMORB03,
    gXcNameKYOB01, gXcNameKYOB02, gXcNameDOUB01, gXcNameDOUB02,
    gXcNameCITB01, gXcNameHOSB01, gXcNameHOSB02, gXcNameHOSB03,
    gXcNameHOSB04, gXcNameHOSB05, gXcNameHOSB06, gXcNameHOSB07,
    gXcNameHOSB08, gXcNameRAVB01, gXcNameRAVB02, gXcNameRAVB03,
    gXcNameRAVB04, gXcNameMERB01, gXcNameMERB02, gXcNameMERB03,
    gXcNameDYUB01, gXcNameDYUB02, gXcNameDYUB03, gXcNameHAKB01,
    gXcNameHAKB02, gXcNameHAKB03, gXcNameHAKB04, gXcNameHAKB05,
    gXcNameHAKB06, gXcNameHAKB07, gXcNameHAKB08, gXcNameHAKB09,
    gXcNameHAKB10, gXcNameHAKB11, gXcNameHAKB12, gXcNameHAKB13,
    gXcNameMIKB01, gXcNameMIKB02, gXcNameMIKB03, gXcNameMIKB04,
    gXcNameMIKB05, gXcNameMIKB06, gXcNameMIKB07, gXcNameMIKB08,
    gXcNameMIKB09, gXcNameMIKB10, gXcNameMIKB11, gXcNameMIKB12,
    gXcNameMIKB13, gXcNameBSPB01
};

const char *gXcTPrefixNames[2] = {
    gCfPathPrefixText, 0
};

const char *gXcTPrefixNamesB[2] = {
    gCfPathPrefixText, 0
};

const char *gXcMdlMapCfTstNames[284] = {
    gXcNameMdlMapCfTst, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0
};

const char *gXcMdlMapCfChkNames[284] = {
    gXcNameMdlMapCfChk, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0,
    0, 0, 0, 0
};

const char *gXcMdlChrPcNames[74] = {
    gXcNameMdlChrPc, gXcNameC3shion00, gXcNameC3shion01, gXcNameC3shion02,
    gXcNameC3shion03, gXcNameC3shion04, gXcNameC3shion05, gXcNameC3shion06,
    gXcNameC3shion07, gXcNameC3shion08, gXcNameC3shion09, gXcNameC3shion10,
    gXcNameC3shion11, gXcNameC3shion12, gXcNameC3shion13, gXcNameC3shion99,
    gXcNameC3kosmos00, gXcNameC3kosmos01, gXcNameC3kosmos02, gXcNameC3kosmos03,
    gXcNameC3kosmos04, gXcNameC3kosmos05, gXcNameC3kosmos06, gXcNameC3kosmos07,
    gXcNameC3momo00, gXcNameC3momo01, gXcNameC3jr00, gXcNameC3jr01,
    gXcNameC3jr02, gXcNameC3jr99, gXcNameC3jin00, gXcNameC3jin01,
    gXcNameC3jin02, gXcNameC3chaos00, gXcNameC3chaos01, gXcNameC3chaos02,
    gXcNameC3ziggy00, gXcNameC3ziggy01, gXcNameC3allen00, gXcNameC3allen01,
    gXcNameC3allen02, gXcNameC3canan00, gXcNameC3miyuki00, gXcNameC3miyuki01,
    gXcNameC3shionH00, gXcNameC3shionH04, gXcNameC3shionH05, gXcNameC3shionH06,
    gXcNameC3shionH09, gXcNameC3kosmosH00, gXcNameC3kosmosH01, gXcNameC3kosmosH04,
    gXcNameC3kosmosH05, gXcNameC3kosmosH06, gXcNameC3kosmosH07, gXcNameC3jrH00,
    gXcNameC3jrH01, gXcNameC3jrH02, gXcNameC3jinH00, gXcNameC3jinH01,
    gXcNameC3jinH02, gXcNameC3chaosH00, gXcNameC3chaosH01, gXcNameC3chaosH02,
    gXcNameC3ziggyH00, gXcNameC3ziggyH01, gXcNameC3allenH00, gXcNameC3allenH01,
    gXcNameC3allenH03, gXcNameC3allen03, gXcNameC3momoH00, gXcNameC3momoH01,
    gXcNameC3kosmos17, 0
};

const char *gXcMdlChrNpcNames[84] = {
    gXcNameMdlChrNpc, gXcNameC3kebin00, gXcNameC3kebin01, gXcNameC3kebin02,
    gXcNameC3kebin03, gXcNameC3kebin04, gXcNameC3kebin05, gXcNameC3kebin06,
    gXcNameC3kebin07, gXcNameC3kemam00, gXcNameC3kemam01, gXcNameC3voyager00,
    gXcNameC3voyager01, gXcNameC3albelt00, gXcNameC3albelt01, gXcNameC3virgil00,
    gXcNameC3virgil01, gXcNameC3virgil04, gXcNameC3virgil02, gXcNameC3virgil03,
    gXcNameC3teros00, gXcNameC3virhelm00, gXcNameC3virhelm01, gXcNameC3doctus00,
    gXcNameC3nephilim00, gXcNameC3nephilim01, gXcNameC3abel00, gXcNameC3abel01,
    gXcNameC3abel02, gXcNameC3marglis00, gXcNameC3marglis01, gXcNameC3pelegri00,
    gXcNameC3pelegri01, gXcNameC3richard00, gXcNameC3hermann00, gXcNameC3sellers00,
    gXcNameC3hynlin00, gXcNameC3sergius00, gXcNameC3togashi00, gXcNameC3yuri00,
    gXcNameC3joachim00, gXcNameC3joachim01, gXcNameC3gaignun00, gXcNameC3gaignun01,
    gXcNameC3gaignun02, gXcNameC3gaignun03, gXcNameC3yuriev00, gXcNameC3yuriev01,
    gXcNameC3mary00, gXcNameC3shelley00, gXcNameC3citren00, gXcNameC3sakura00,
    gXcNameC3tonny00, gXcNameC3hammer00, gXcNameC3mathews00, gXcNameC3febronia00,
    gXcNameC3febronia01, gXcNameC3maria00, gXcNameC3hakase00, gXcNameC3scott00,
    gXcNameC3shidad00, gXcNameC3shimam00, gXcNameC3helmer00, gXcNameC3mai00,
    gXcNameC3aizen00, gXcNameC3virhelmH00, gXcNameC3voyagerH01, gXcNameC3albeltH00,
    gXcNameC3gaignunH00, gXcNameC3gaignunH01, gXcNameC3gaignunH02, gXcNameC3kebinH01,
    gXcNameC3kebinH02, gXcNameC3kebinH03, gXcNameC3kebinH07, gXcNameC3yurievH00,
    gXcNameC3yurievH01, gXcNameC3terosH00, gXcNameC3febroniaH00, gXcNameC3marglisH00,
    gXcNameC3virgilH01, gXcNameC3virgilH02, gXcNameC3virgilH03, gXcNameC3virgilH04
};

const char *gXcMdlChrCfnNames[70] = {
    gXcNameMdlChrCfn, gXcNameC3kereal00, gXcNameC3gfgsol00, gXcNameC3gfgsol01,
    gXcNameC3zoharm00, gXcNameC3zoharm01, gXcNameC3zoharm02, gXcNameC3zoharm03,
    gXcNameC3zoharf00, gXcNameC3zoharf01, gXcNameC3zoharf02, gXcNameC3uticrem00,
    gXcNameC3uticrem01, gXcNameC3uticrem02, gXcNameC3uticref00, gXcNameC3uticref01,
    gXcNameC3uticref02, gXcNameC3vecm00, gXcNameC3vecm01, gXcNameC3vecm02,
    gXcNameC3vecm03, gXcNameC3vecm04, gXcNameC3vecf00, gXcNameC3vecf01,
    gXcNameC3vecf02, gXcNameC3vecf03, gXcNameC3vecf04, gXcNameC3gfgm00,
    gXcNameC3gfgm01, gXcNameC3gfgm02, gXcNameC3gfgm03, gXcNameC3gfgm04,
    gXcNameC3gfgf00, gXcNameC3gfgf01, gXcNameC3gfgf02, gXcNameC3gfgf03,
    gXcNameC3gfgf04, gXcNameC3urtvm00, gXcNameC3uticm00, gXcNameC3uticm01,
    gXcNameC3uticm02, gXcNameC3hyaku00, gXcNameC3gfgass00, gXcNameC3gfgass01,
    gXcNameC3gfgass02, gXcNameC3dum00, gXcNameC3dum01, gXcNameC3dum02,
    gXcNameC3dum03, gXcNameC3duf00, gXcNameC3duf01, gXcNameC3duf02,
    gXcNameC3realm00, gXcNameC3realf00, gXcNameC3brealm00, gXcNameC3brealm01,
    gXcNameC3brealm02, gXcNameC3brealm03, gXcNameC3engm00, gXcNameC3engm01,
    gXcNameC3engm02, gXcNameC3yurim00, gXcNameC3yurim01, gXcNameC3yurim02,
    gXcNameC3pelesol00, gXcNameC3pelesol01, gXcNameC3pelesol02, gXcNameC3pelesol03,
    gXcNameC3pelesol04, gXcNameC3pelesol05
};

const char *gXcMdlChrCitNames[88] = {
    gXcNameMdlChrCit, gXcNameC3rekidm100, gXcNameC3rekidf100, gXcNameC3reboy100,
    gXcNameC3reboy200, gXcNameC3regirl100, gXcNameC3regirl200, gXcNameC3reman100,
    gXcNameC3rewoman100, gXcNameC3reoldm100, gXcNameC3reoldf100, gXcNameC3mikidm100,
    gXcNameC3mikidf100, gXcNameC3miboy100, gXcNameC3miboy200, gXcNameC3migirl100,
    gXcNameC3migirl200, gXcNameC3miman100, gXcNameC3miwoman100, gXcNameC3mioldm100,
    gXcNameC3mioldf100, gXcNameC3kidm100, gXcNameC3kidm101, gXcNameC3kidm200,
    gXcNameC3kidm201, gXcNameC3kidm300, gXcNameC3kidf100, gXcNameC3kidf101,
    gXcNameC3kidf200, gXcNameC3kidf201, gXcNameC3kidf300, gXcNameC3boy100,
    gXcNameC3boy101, gXcNameC3boy200, gXcNameC3boy201, gXcNameC3boy300,
    gXcNameC3boy301, gXcNameC3boy400, gXcNameC3boy401, gXcNameC3boy500,
    gXcNameC3boy501, gXcNameC3boy600, gXcNameC3boy601, gXcNameC3girl100,
    gXcNameC3girl101, gXcNameC3girl200, gXcNameC3girl201, gXcNameC3girl300,
    gXcNameC3girl301, gXcNameC3girl400, gXcNameC3girl401, gXcNameC3girl500,
    gXcNameC3girl501, gXcNameC3man100, gXcNameC3man101, gXcNameC3man200,
    gXcNameC3man201, gXcNameC3man300, gXcNameC3man301, gXcNameC3man400,
    gXcNameC3man401, gXcNameC3woman100, gXcNameC3woman101, gXcNameC3woman200,
    gXcNameC3woman201, gXcNameC3woman300, gXcNameC3woman301, gXcNameC3woman400,
    gXcNameC3woman401, gXcNameC3oldm100, gXcNameC3oldm101, gXcNameC3oldm200,
    gXcNameC3oldm201, gXcNameC3oldf100, gXcNameC3oldf101, gXcNameC3oldf200,
    gXcNameC3oldf201, gXcNameC3rorbo00, gXcNameC3rorbo01, gXcNameC3rorbo02,
    gXcNameC3ukun00, gXcNameC3kitten00, gXcNameC3cat00, gXcNameC3dog00,
    gXcNameC3rat00, gXcNameC3abby00, gXcNameC3saru00, gXcNameC3egirl00
};

const char *gXcMdlObjNames[398] = {
    gXcNameMdlObj, gXcNameE3obj000, gXcNameE3obj001, gXcNameE3obj002,
    gXcNameE3obj003, gXcNameE3obj004, gXcNameE3obj005, gXcNameE3obj006,
    gXcNameE3obj007, gXcNameE3obj008, gXcNameE3obj009, gXcNameE3obj010,
    gXcNameE3obj011, gXcNameE3obj012, gXcNameE3obj013, gXcNameE3obj014,
    gXcNameE3obj015, gXcNameE3obj016, gXcNameE3obj017, gXcNameE3obj018,
    gXcNameE3obj019, gXcNameE3obj020, gXcNameE3obj020a, gXcNameE3obj020b,
    gXcNameE3obj020c, gXcNameE3obj020d, gXcNameE3obj021, gXcNameE3obj022,
    gXcNameE3obj023, gXcNameE3obj024, gXcNameE3obj025, gXcNameE3obj026,
    gXcNameE3obj027, gXcNameE3obj028, gXcNameE3obj029, gXcNameE3obj030,
    gXcNameE3obj031, gXcNameE3obj032, gXcNameE3obj033, gXcNameE3obj034,
    gXcNameE3obj035, gXcNameE3obj036, gXcNameE3obj037, gXcNameE3obj038,
    gXcNameE3obj039, gXcNameE3obj040, gXcNameE3obj041, gXcNameE3obj042,
    gXcNameE3obj043, gXcNameE3obj044, gXcNameE3obj045, gXcNameE3obj046,
    gXcNameE3obj047, gXcNameE3obj048, gXcNameE3obj049, gXcNameE3obj050,
    gXcNameE3obj051, gXcNameE3obj052, gXcNameE3obj053, gXcNameE3obj054,
    gXcNameE3obj055, gXcNameE3obj056, gXcNameE3obj057, gXcNameE3obj058,
    gXcNameE3obj059, gXcNameE3obj060, gXcNameE3obj061, gXcNameE3obj062,
    gXcNameE3obj063, gXcNameE3obj064, gXcNameE3obj065, gXcNameE3obj066,
    gXcNameE3obj067, gXcNameE3obj068a, gXcNameE3obj068ab, gXcNameE3obj068b,
    gXcNameE3obj068bb, gXcNameE3obj068c, gXcNameE3obj068cb, gXcNameE3obj068d,
    gXcNameE3obj068e, gXcNameE3obj068eb, gXcNameE3obj068f, gXcNameE3obj068fb,
    gXcNameE3obj069a, gXcNameE3obj069ab, gXcNameE3obj069b, gXcNameE3obj069c,
    gXcNameE3obj069d, gXcNameE3obj069db, gXcNameE3obj069e, gXcNameE3obj069eb,
    gXcNameE3obj069f, gXcNameE3obj069fb, gXcNameE3obj070a, gXcNameE3obj070ab,
    gXcNameE3obj070b, gXcNameE3obj070c, gXcNameE3obj070d, gXcNameE3obj070db,
    gXcNameE3obj070e, gXcNameE3obj070f, gXcNameE3obj070fb, gXcNameE3obj071a,
    gXcNameE3obj071b, gXcNameE3obj072, gXcNameE3obj073, gXcNameE3obj074,
    gXcNameE3obj075, gXcNameE3obj076, gXcNameE3obj077, gXcNameE3obj078,
    gXcNameE3obj079, gXcNameE3obj080, gXcNameE3obj081, gXcNameE3obj082,
    gXcNameE3obj083, gXcNameE3obj084, gXcNameE3obj085, gXcNameE3obj086,
    gXcNameE3obj087, gXcNameE3obj088, gXcNameE3obj089, gXcNameE3obj090,
    gXcNameE3obj091, gXcNameE3obj092, gXcNameE3obj093, gXcNameE3obj094,
    gXcNameE3obj095, gXcNameE3obj096, gXcNameE3obj097, gXcNameE3obj098,
    gXcNameE3obj099, gXcNameE3obj100, gXcNameE3obj101, gXcNameE3obj102,
    gXcNameE3obj103, gXcNameE3obj104, gXcNameE3obj105, gXcNameE3obj106,
    gXcNameE3obj107, gXcNameE3obj108, gXcNameE3obj109, gXcNameE3obj110,
    gXcNameE3obj111, gXcNameE3obj112, gXcNameE3obj113, gXcNameE3obj114,
    gXcNameE3obj115, gXcNameE3obj116, gXcNameE3obj117, gXcNameE3obj118,
    gXcNameE3obj119, gXcNameE3obj120, gXcNameE3obj121, gXcNameE3obj122,
    gXcNameE3obj123, gXcNameE3obj124, gXcNameE3obj125, gXcNameE3obj125b,
    gXcNameE3obj126, gXcNameE3obj127, gXcNameE3obj128, gXcNameE3obj129,
    gXcNameE3obj130, gXcNameE3obj131, gXcNameE3obj132, gXcNameE3obj133,
    gXcNameE3obj134, gXcNameE3obj135, gXcNameE3obj136, gXcNameE3obj137,
    gXcNameE3obj138, gXcNameE3obj139, gXcNameE3obj140, gXcNameE3obj141,
    gXcNameE3obj142, gXcNameE3obj143, gXcNameE3obj144, gXcNameE3obj145,
    gXcNameE3obj146, gXcNameE3obj147, gXcNameE3obj148, gXcNameE3obj149,
    gXcNameE3obj150, gXcNameE3obj151, gXcNameE3obj152, gXcNameE3obj153,
    gXcNameE3obj154, gXcNameE3obj155, gXcNameE3obj156, gXcNameE3obj157,
    gXcNameE3obj158, gXcNameE3obj159, gXcNameE3obj160, gXcNameE3obj161,
    gXcNameE3obj162, gXcNameE3obj163, gXcNameE3obj164, gXcNameE3obj165,
    gXcNameE3obj166, gXcNameE3obj167, gXcNameE3obj168, gXcNameE3obj169,
    gXcNameE3obj170, gXcNameE3obj171, gXcNameE3obj172, gXcNameE3obj173,
    gXcNameE3obj174, gXcNameE3obj175, gXcNameE3obj176, gXcNameE3obj177,
    gXcNameE3obj178, gXcNameE3obj179, gXcNameE3obj180, gXcNameE3obj181,
    gXcNameE3obj182, gXcNameE3obj183, gXcNameE3obj184, gXcNameE3obj185,
    gXcNameE3obj186, gXcNameE3obj187, gXcNameE3obj188, gXcNameE3obj189,
    gXcNameE3obj190, gXcNameE3obj191, gXcNameE3obj192, gXcNameE3obj193,
    gXcNameE3obj194, gXcNameE3obj195, gXcNameE3obj196, gXcNameE3obj197,
    gXcNameE3obj198, gXcNameE3obj199, gXcNameE3obj200, gXcNameE3obj201,
    gXcNameE3obj202, gXcNameE3obj203, gXcNameE3obj204, gXcNameE3obj205,
    gXcNameE3obj206, gXcNameE3obj207, gXcNameE3obj208, gXcNameE3obj209,
    gXcNameE3obj210, gXcNameE3obj211, gXcNameE3obj212, gXcNameE3obj213,
    gXcNameE3obj214, gXcNameE3obj215, gXcNameE3obj216, gXcNameE3obj217,
    gXcNameE3obj218, gXcNameE3obj219, gXcNameE3obj220, gXcNameE3obj221,
    gXcNameE3obj222, gXcNameE3obj223, gXcNameE3obj224, gXcNameE3obj225,
    gXcNameE3obj226, gXcNameE3obj227, gXcNameE3obj228, gXcNameE3obj229,
    gXcNameE3obj230, gXcNameE3obj231, gXcNameE3obj232, gXcNameE3obj233,
    gXcNameE3obj234, gXcNameE3obj235, gXcNameE3obj236, gXcNameE3obj237,
    gXcNameE3obj238, gXcNameE3obj239, gXcNameE3obj240, gXcNameE3obj241,
    gXcNameE3obj242, gXcNameE3obj243, gXcNameE3obj244, gXcNameE3obj245,
    gXcNameE3obj245a, gXcNameE3obj245b, gXcNameE3obj245c, gXcNameE3obj245d,
    gXcNameE3obj246a, gXcNameE3obj246b, gXcNameE3obj247, gXcNameE3obj248,
    gXcNameE3obj249, gXcNameE3obj250, gXcNameE3obj251, gXcNameE3obj252,
    gXcNameE3obj253, gXcNameE3obj254, gXcNameE3obj255, gXcNameE3obj256,
    gXcNameE3obj257, gXcNameE3obj258, gXcNameE3obj259, gXcNameE3obj260,
    gXcNameE3obj261, gXcNameE3obj262, gXcNameE3obj263, gXcNameE3obj264,
    gXcNameE3obj265, gXcNameE3obj266, gXcNameE3obj267, gXcNameE3obj268,
    gXcNameE3obj269, gXcNameE3obj270, gXcNameE3obj271, gXcNameE3obj272,
    gXcNameE3obj273, gXcNameE3obj274, gXcNameE3obj275, gXcNameE3obj276,
    gXcNameE3obj277, gXcNameE3obj278, gXcNameE3obj279, gXcNameE3obj280,
    gXcNameE3obj281, gXcNameE3obj282, gXcNameE3obj283, gXcNameE3obj284,
    gXcNameE3obj285, gXcNameE3obj286, gXcNameE3obj287, gXcNameE3obj288,
    gXcNameE3obj289, gXcNameE3obj290, gXcNameE3obj291, gXcNameE3obj292,
    gXcNameE3obj293, gXcNameE3obj294, gXcNameE3obj295, gXcNameE3obj296,
    gXcNameE3obj297, gXcNameE3obj298, gXcNameE3obj299, gXcNameE3obj300,
    gXcNameE3obj301, gXcNameE3obj302, gXcNameE3obj303, gXcNameE3obj304,
    gXcNameE3obj305, gXcNameE3obj306, gXcNameE3obj307, gXcNameE3obj308,
    gXcNameE3obj309, gXcNameE3obj310, gXcNameE3obj311, gXcNameE3obj312,
    gXcNameE3obj313, gXcNameE3obj314, gXcNameE3obj315, gXcNameE3obj316,
    gXcNameE3obj317, gXcNameE3obj318, gXcNameE3obj319, gXcNameE3obj320,
    gXcNameE3obj321, gXcNameE3obj322, gXcNameE3obj323, gXcNameE3obj324,
    gXcNameE3obj325, gXcNameE3obj326, gXcNameE3obj327, gXcNameE3obj328,
    gXcNameE3obj329, gXcNameE3obj330, gXcNameE3obj331, gXcNameE3obj332,
    gXcNameE3obj333, gXcNameE3obj334, gXcNameE3obj335, gXcNameE3obj336,
    gXcNameE3obj337, gXcNameE3obj338, gXcNameE3obj339, gXcNameE3obj340,
    gXcNameE3obj341, gXcNameE3obj342, gXcNameE3obj343, gXcNameE3obj344,
    gXcNameE3obj345, gXcNameE3obj346, gXcNameE3obj347, gXcNameE3obj348,
    gXcNameE3obj349, gXcNameE3obj350, gXcNameTra001, gXcNameTre001,
    gXcNameTre002, gXcNameSaveP, gXcNameEvsP, gXcNameRetP,
    gXcNameShopP, 0
};

const char *gXcMdlEneNames[160] = {
    gXcNameMdlEne, gXcNameSol001, gXcNameSol002, gXcNameSol003,
    gXcNameSol004, gXcNameSol005, gXcNameSol006, gXcNameSol007,
    gXcNameSol008, gXcNameSol009, gXcNameSol010, gXcNameSol011,
    gXcNameSol012, gXcNameSol013, gXcNameSol014, gXcNameSol015,
    gXcNameSol016, gXcNameSol017, gXcNameSol018, gXcNameSol019,
    gXcNameSol020, gXcNameSol021, gXcNameSol022, gXcNameSol023,
    gXcNameSol024, gXcNameSol025, gXcNameSol026, gXcNameSol027,
    gXcNameSol028, gXcNameSol029, gXcNameSol030, gXcNameSol031,
    gXcNameSol032, gXcNameSol033, gXcNameSol034, gXcNameMon001,
    gXcNameMon002, gXcNameMon003, gXcNameMon004, gXcNameMon005,
    gXcNameMon006, gXcNameMon007, gXcNameMon008, gXcNameMon009,
    gXcNameMon010, gXcNameMon011, gXcNameMon012, gXcNameMon013,
    gXcNameMon014, gXcNameMon015, gXcNameMon016, gXcNameMon017,
    gXcNameMon018, gXcNameMon019, gXcNameMon020, gXcNameMon021,
    gXcNameMon022, gXcNameMon023, gXcNameMon024, gXcNameMon025,
    gXcNameMon026, gXcNameMon027, gXcNameMon028, gXcNameMon029,
    gXcNameMon030, gXcNameMon031, gXcNameMon032, gXcNameMon033,
    gXcNameMon034, gXcNameMac001, gXcNameMac002, gXcNameMac003,
    gXcNameMac004, gXcNameMac005, gXcNameMac006, gXcNameMac007,
    gXcNameMac008, gXcNameMac009, gXcNameMac010, gXcNameMac011,
    gXcNameMac012, gXcNameMac013, gXcNameMac014, gXcNameMac015,
    gXcNameMac016, gXcNameMac017, gXcNameMac018, gXcNameMac019,
    gXcNameMac020, gXcNameMac021, gXcNameMac022, gXcNameMac023,
    gXcNameMac024, gXcNameMac025, gXcNameMac026, gXcNameMac027,
    gXcNameMac028, gXcNameMac029, gXcNameMac030, gXcNameMac031,
    gXcNameMac032, gXcNameMac033, gXcNameMac034, gXcNameRob001,
    gXcNameRob002, gXcNameRob003, gXcNameRob004, gXcNameRob005,
    gXcNameRob006, gXcNameRob007, gXcNameRob008, gXcNameRob009,
    gXcNameRob010, gXcNameRob011, gXcNameRob012, gXcNameRob013,
    gXcNameRob014, gXcNameRob015, gXcNameRob016, gXcNameRob017,
    gXcNameRob018, gXcNameRob019, gXcNameRob020, gXcNameRob021,
    gXcNameTop001, gXcNameTop002, gXcNameTop003, gXcNameTop004,
    gXcNameTop005, gXcNameTop006, gXcNameTop007, gXcNameTop008,
    gXcNameTop009, gXcNameTop010, gXcNameTop011, gXcNameTop012,
    gXcNameTop013, gXcNameTop014, gXcNameTop015, gXcNameTop016,
    gXcNameTop017, gXcNameTop018, gXcNameTop019, gXcNameTop020,
    gXcNameTop021, gXcNameTop022, gXcNameTop023, gXcNameTop024,
    gXcNameTop025, gXcNameTop026, gXcNameTop027, gXcNameTop028,
    gXcNameTop029, gXcNameTop030, gXcNameTop031, gXcNameTop032,
    gXcNameTop033, gXcNameTop034, gXcNameTop035, 0
};

const char *gXcMdlRobPcrNames[8] = {
    gXcNameMdlRobPcr, gXcNameM3dinah01, gXcNameM3asher01, gXcNameM3asher05,
    gXcNameM3zebulun01, gXcNameM3reuben01, gXcNameM3reubenH01, 0
};

const char *gXcMdlRobNprNames[8] = {
    gXcNameMdlRobNpr, gXcNameM3npcr12, gXcNameM3npcr15, gXcNameM3npcr17,
    gXcNameM3npcr19, gXcNameM3npcr20, gXcNameM3npcr21, 0
};

const char *gXcMdlEtcNames[8] = {
    gXcNameMdlEtc, gXcNameE3eru01, gXcNameE3eru02, gXcNameE3eru03,
    gXcNameE3eru04, gXcNameElsa, gXcNameDurandal, 0
};

const char *gXcMdlWpnNames[134] = {
    gXcNameMdlWpn, gXcNameShionBox01, gXcNameShionBox01T, gXcNameShionBox02,
    gXcNameShionBox02T, gXcNameShionBox03, gXcNameShionBox03T, gXcNameShionBox04,
    gXcNameShionBox05, gXcNameJinSw01, gXcNameJinSw01T, gXcNameJinSw02,
    gXcNameJinSw02T, gXcNameJinSw03, gXcNameJinSw03T, gXcNameJinSaya01,
    gXcNameJinSaya01T, gXcNameJinSp03a, gXcNameMomoBow01, gXcNameMomoBow01T,
    gXcNameMomoBow02, gXcNameMomoBow02T, gXcNameMomoBow03, gXcNameMomoBow03T,
    gXcNameMomoBow04, gXcNameZiggyRkn01, gXcNameZiggyLkn01, gXcNameZiggyRkn01T,
    gXcNameZiggyLkn01T, gXcNameZiggyRkn02, gXcNameZiggyLkn02, gXcNameZiggyRkn02T,
    gXcNameZiggyLkn02T, gXcNameZiggyRkn03, gXcNameZiggyLkn03, gXcNameZiggyRkn03T,
    gXcNameZiggyLkn03T, gXcNameZiggySp01a, gXcNameZiggySp02a, gXcNameZiggySp03a,
    gXcNameKosmosRb01, gXcNameKosmosLc01, gXcNameKosmosRb01T, gXcNameKosmosLc01T,
    gXcNameKosmosRb02, gXcNameKosmosLc02, gXcNameKosmosRb02T, gXcNameKosmosLc02T,
    gXcNameKosmosSp01a, gXcNameChaosRarm01, gXcNameChaosLarm01, gXcNameChaosRarm01T,
    gXcNameChaosLarm01T, gXcNameChaosRarm02, gXcNameChaosLarm02, gXcNameChaosRarm02T,
    gXcNameChaosLarm02T, gXcNameChaosRarm03, gXcNameChaosLarm03, gXcNameChaosRarm03T,
    gXcNameChaosLarm03T, gXcNameChaosRarm04, gXcNameChaosLarm04, gXcNameChaosRarm04T,
    gXcNameChaosLarm04T, gXcNameJrRgun01, gXcNameJrLgun01, gXcNameJrRgun01T,
    gXcNameJrLgun01T, gXcNameJrRgun01T2, gXcNameJrLgun01T2, gXcNameJrRgun02,
    gXcNameJrLgun02, gXcNameJrRgun02T, gXcNameJrLgun02T, gXcNameJrRgun03,
    gXcNameJrLgun03, gXcNameJrRgun04, gXcNameJrLgun04, gXcNameMiyukiBox01,
    gXcNameCannanKif01, gXcNameAllenBow01, gXcNameAsherGat01, gXcNameAsherGat01T,
    gXcNameAsherSld01, gXcNameAsherSld01T, gXcNameAsherSgun01, gXcNameAsherSgun01T,
    gXcNameAsherBaz01, gXcNameAsherBaz01T, gXcNameAsherGre01, gXcNameAsherGre01T,
    gXcNameAsherSp01a, gXcNameAsherSp02a, gXcNameAsherSp03a, gXcNameZebulunSld01,
    gXcNameZebulunSld01T, gXcNameZebulunPod01, gXcNameZebulunPod01T, gXcNameZebulunNet01,
    gXcNameZebulunNet01T, gXcNameZebulunCut01, gXcNameZebulunCut01T, gXcNameZebulunFun01,
    gXcNameZebulunFun01T, gXcNameZebulunFun02, gXcNameZebulunFun02T, gXcNameDinahSw01,
    gXcNameDinahGun01, gXcNameDinahGun01T, gXcNameDinahRif01, gXcNameDinahRif01T,
    gXcNameDinahGat01, gXcNameDinahGat01T, gXcNameDinahSnp01, gXcNameDinahSnp01T,
    gXcNameDinahBaz01, gXcNameDinahBaz01T, gXcNameDinahSp01a, gXcNameReubenSw01,
    gXcNameReubenSw01T, gXcNameReubenSw02, gXcNameReubenSw02T, gXcNameReubenSw03,
    gXcNameReubenSw03T, gXcNameReubenSw04, gXcNameReubenSw04T, gXcNameReubenTh01,
    gXcNameReubenTh01T, gXcNameReubenTh02, gXcNameReubenTh02T, gXcNameReubenSp01a,
    gXcNameReubenSp02a, gXcNameReubenSp03a
};

const char *gXcMdlPacNames[2] = {
    gXcNameMdlPac, gXcNameItemsChp
};

const char *gXcKaoNames[352] = {
    gXcNameKao, gXcNameShion01Nol, gXcNameShion02Nol, gXcNameShion03Nol,
    gXcNameShion05Nol, gXcNameShion06Nol, gXcNameShion08Nol, gXcNameShion05Anl,
    gXcNameShion06Anl, gXcNameShion08Anl, gXcNameShion02Sal, gXcNameShion03Sal,
    gXcNameShion05Sal, gXcNameShion06Sal, gXcNameShion08Sal, gXcNameShion02Jol,
    gXcNameShion04Jol, gXcNameShion05Jol, gXcNameShion06Jol, gXcNameShion07Jol,
    gXcNameShion08Jol, gXcNameShion01Sul, gXcNameShion04Sul, gXcNameShion05Sul,
    gXcNameShion06Sul, gXcNameShion08Sul, gXcNameShion05Awl, gXcNameShion06Awl,
    gXcNameShion07Awl, gXcNameShion08Awl, gXcNameShion02Thl, gXcNameShion03Thl,
    gXcNameShion04Thl, gXcNameShion07Thl, gXcNameShion08Thl, gXcNameShion02Arl,
    gXcNameShion08Arl, gXcNameShion05Apl, gXcNameShion08Apl, gXcNameShion08Fal,
    gXcNameKosmos01Nol, gXcNameKosmos02Nol, gXcNameKosmos03Nol, gXcNameKosmos03Sal,
    gXcNameKosmos03Sul, gXcNameKosmos03Awl, gXcNameMomo01Nol, gXcNameMomo01Anl,
    gXcNameMomo01Sal, gXcNameMomo01Jol, gXcNameMomo01Sul, gXcNameMomo01Awl,
    gXcNameMomo01Thl, gXcNameJr01Nol, gXcNameJr02Nol, gXcNameJr01Anl,
    gXcNameJr01Sal, gXcNameJr01Jol, gXcNameJr01Sul, gXcNameJr01Awl,
    gXcNameJr01Arl, gXcNameJr01Apl, gXcNameJin01Nol, gXcNameJin02Nol,
    gXcNameJin03Nol, gXcNameJin01Anl, gXcNameJin01Sal, gXcNameJin01Sul,
    gXcNameJin01Awl, gXcNameJin01Thl, gXcNameJin01Arl, gXcNameChaos01Nol,
    gXcNameChaos01Sal, gXcNameChaos01Jol, gXcNameChaos01Sul, gXcNameChaos01Awl,
    gXcNameChaos01Thl, gXcNameZiggy01Nol, gXcNameZiggy01Anl, gXcNameZiggy01Sal,
    gXcNameZiggy01Sul, gXcNameZiggy01Awl, gXcNameZiggy01Thl, gXcNameKebin01Nol,
    gXcNameKebin02Nol, gXcNameKebin03Nol, gXcNameKebin04Nol, gXcNameKebin06Nol,
    gXcNameKebin07Nol, gXcNameKebin03Anl, gXcNameKebin05Anl, gXcNameKebin07Anl,
    gXcNameKebin02Sal, gXcNameKebin04Sal, gXcNameKebin07Sal, gXcNameKebin02Jol,
    gXcNameKebin04Jol, gXcNameKebin06Jol, gXcNameKebin07Jol, gXcNameKebin02Sul,
    gXcNameKebin07Sul, gXcNameKebin03Awl, gXcNameKebin05Awl, gXcNameKebin02Thl,
    gXcNameKebin06Thl, gXcNameKebin07Thl, gXcNameKebin03Arl, gXcNameKebin04Arl,
    gXcNameKebin07Arl, gXcNameAlbelt01Nol, gXcNameAlbelt01Anl, gXcNameAlbelt01Jol,
    gXcNameAlbelt01Arl, gXcNameVirgil01Nol, gXcNameVirgil02Nol, gXcNameVirgil04Nol,
    gXcNameVirgil02Anl, gXcNameVirgil02Sal, gXcNameVirgil03Sal, gXcNameVirgil02Jol,
    gXcNameVirgil02Sul, gXcNameVirgil02Thl, gXcNameVirgil04Arl, gXcNameVirhelm01Nol,
    gXcNameVirhelm01Awl, gXcNameVirhelm01Arl, gXcNameVoyger01Anl, gXcNameVoyger01Arl,
    gXcNameDoctus01Nol, gXcNameDoctus02Nol, gXcNameDoctus02Jol, gXcNameDoctus01Awl,
    gXcNameDoctus01Arl, gXcNameNephilim01Nol, gXcNameNephilim01Sal, gXcNameNephilim01Jol,
    gXcNameNephilim01Thl, gXcNameAbel01Nol, gXcNameMarglis01Nol, gXcNameMarglis02Nol,
    gXcNameMarglis01Anl, gXcNameMarglis02Anl, gXcNameMarglis01Sal, gXcNameMarglis01Sul,
    gXcNameMarglis01Awl, gXcNameMarglis01Thl, gXcNameMarglis02Thl, gXcNameMarglis01Arl,
    gXcNameMarglis02Arl, gXcNamePelegri01Nol, gXcNamePelegri02Nol, gXcNamePelegri01Anl,
    gXcNamePelegri02Anl, gXcNamePelegri01Sal, gXcNamePelegri01Jol, gXcNamePelegri01Sul,
    gXcNamePelegri02Sul, gXcNamePelegri01Thl, gXcNamePelegri01Arl, gXcNamePelegri02Arl,
    gXcNameSellers01Nol, gXcNameSellers01Anl, gXcNameSellers01Sal, gXcNameSellers01Arl,
    gXcNameCanan01Nol, gXcNameCanan02Nol, gXcNameCanan01Sal, gXcNameCanan01Awl,
    gXcNameCanan01Arl, gXcNameCanan01Apl, gXcNameAllen01Nol, gXcNameAllen02Nol,
    gXcNameAllen03Nol, gXcNameAllen01Anl, gXcNameAllen03Anl, gXcNameAllen01Sal,
    gXcNameAllen02Sal, gXcNameAllen03Sal, gXcNameAllen01Jol, gXcNameAllen01Sul,
    gXcNameAllen02Sul, gXcNameAllen03Sul, gXcNameAllen01Awl, gXcNameAllen02Awl,
    gXcNameAllen03Awl, gXcNameAllen01Thl, gXcNameAllen01Arl, gXcNameAllen01Apl,
    gXcNameTogash01Nol, gXcNameTogash02Nol, gXcNameTogash01Anl, gXcNameTogash01Sal,
    gXcNameTogash01Jol, gXcNameTogash02Awl, gXcNameTogash01Arl, gXcNameTogash02Arl,
    gXcNameYuri01Nol, gXcNameYuri01Sal, gXcNameYuri01Jol, gXcNameYuri01Sul,
    gXcNameYuri01Awl, gXcNameYuri01Thl, gXcNameYuri01Arl, gXcNameJoachim01Nol,
    gXcNameJoachim01Sal, gXcNameJoachim01Jol, gXcNameJoachim01Thl, gXcNameGaignun01Nol,
    gXcNameGaignun01Sal, gXcNameGaignun01Jol, gXcNameGaignun01Sul, gXcNameGaignun01Arl,
    gXcNameYuriev01Nol, gXcNameYuriev01Sal, gXcNameYuriev01Awl, gXcNameYuriev02Awl,
    gXcNameYuriev01Arl, gXcNameMary01Nol, gXcNameMary01Anl, gXcNameMary01Jol,
    gXcNameMary01Sul, gXcNameMary01Awl, gXcNameShelley02Nol, gXcNameShelley02Anl,
    gXcNameShelley02Sal, gXcNameShelley02Jol, gXcNameShelley02Sul, gXcNameShelley02Awl,
    gXcNameCitren01Nol, gXcNameCitren01Anl, gXcNameCitren01Sal, gXcNameCitren01Arl,
    gXcNameTonny01Nol, gXcNameTonny01Sal, gXcNameTonny02Jol, gXcNameTonny01Sul,
    gXcNameHammer01Nol, gXcNameHammer02Jol, gXcNameHammer01Sul, gXcNameMathews01Nol,
    gXcNameMathews01Anl, gXcNameMathews02Anl, gXcNameMathews01Sal, gXcNameMathews01Jol,
    gXcNameMathews02Jol, gXcNameMathews01Sul, gXcNameMathews01Awl, gXcNameTeros01Nol,
    gXcNameFebronia01Nol, gXcNameFebronia01Anl, gXcNameFebronia01Sal, gXcNameFebronia01Jol,
    gXcNameFebronia01Sul, gXcNameFebronia01Awl, gXcNameFebronia01Thl, gXcNameMai01Anl,
    gXcNameMai01Sul, gXcNameMai01Thl, gXcNameMai01Apl, gXcNameHakase01Nol,
    gXcNameHakase01Jol, gXcNameHakase01Arl, gXcNameScott01Nol, gXcNameScott01Sal,
    gXcNameScott01Jol, gXcNameScott01Arl, gXcNameShidad01Nol, gXcNameShidad01Anl,
    gXcNameShidad01Sal, gXcNameShidad01Sul, gXcNameShidad01Awl, gXcNameShidad01Thl,
    gXcNameShidad01Arl, gXcNameMiyuki01Nol, gXcNameMiyuki02Nol, gXcNameMiyuki01Anl,
    gXcNameMiyuki01Sal, gXcNameMiyuki02Sal, gXcNameMiyuki01Jol, gXcNameMiyuki02Jol,
    gXcNameMiyuki01Sul, gXcNameMiyuki01Awl, gXcNameMiyuki02Arl, gXcNameHelmer01Nol,
    gXcNameHyaku01Nol, gXcNameAizen01Nol, gXcNameAizen01Anl, gXcNameAizen01Sal,
    gXcNameAizen01Sul, gXcNameUticm01Nol, gXcNameOrmm01Nol, gXcNameYurim01Nol,
    gXcNameUticref01Nol, gXcNameVecm01Nol, gXcNameVecf01Nol, gXcNameVecf02Sul,
    gXcNameZoharf01Sul, gXcNameRichard01Nol, gXcNameHynlin01Nol, gXcNameUdo01Nol,
    gXcNameMary01Sal, gXcNameMary01Apl, gXcNameYuriev02Sal, gXcNameMiyuki01Arl,
    gXcNameKosmos04Nol, gXcNameYuri02Nol, gXcNameChaos02Nol, gXcNameYuriev03Nol,
    gXcNameYuriev03Arl, gXcNameMiyuki03Nol, gXcNameMiyuki03Anl, gXcNameMiyuki03Sal,
    gXcNameMiyuki03Sul, gXcNameMiyuki03Awl, gXcNameGaignun02Nol, gXcNameGaignun02Jol,
    gXcNameKebin08Nol, gXcNameKebin08Anl, gXcNameKebin08Sal, gXcNameKebin08Jol,
    gXcNameKebin08Sul, gXcNameKebin08Awl, gXcNameKebin08Thl, gXcNameKebin08Arl,
    gXcNameJin03Sal, gXcNameJr02Anl, gXcNameShion01Anl, gXcNameYuri02Sal,
    gXcNameYuriev02Arl, gXcNameZoharf01Nol, gXcNameVoyger01Nol, gXcNameMai01Nol,
    gXcNameCanan02Arl, gXcNameChaos02Sal, gXcNameShion01Sal, gXcNameShion02Anl,
    gXcNameAllen02Apl, gXcNameDoctus02Arl, gXcNameShion01Jol, gXcNameMiyuki02Sul,
    gXcNameChaos02Jol, gXcNameAllen04Anl, gXcNameAllen04Sal, gXcNameShion09Nol,
    gXcNameShion10Nol, gXcNameShion11Nol, gXcNameShion11Sul, gXcNameShion11Awl,
    gXcNameShion11Thl, gXcNameShion11Jol, gXcNameShion11Sal, 0
};

const char *gXcPacCfNames[568] = {
    gXcNamePacCf, gXcNameC3shion00, gXcNameC3shion01, gXcNameC3shion99,
    gXcNameC3Childshion, gXcNameC3jin00, gXcNameC3momo00, gXcNameC3ziggy00,
    gXcNameC3kosmos00, gXcNameC3kosmos01, gXcNameC3chaos00, gXcNameC3jr00,
    gXcNameC3jr99, gXcNameC3allen00, gXcNameC3canan00, gXcNameC3miyuki00,
    gXcNameM3asher00, gXcNameM3zebulun00, gXcNameM3dinah00, gXcNameM3reuben00,
    gXcNameC3Abel, gXcNameC3Albelt, gXcNameC3Citren, gXcNameC3Doctus,
    gXcNameC3Febronia, gXcNameC3Gaignun, gXcNameC3Girl, gXcNameC3Hakase,
    gXcNameC3Hammer, gXcNameC3Hynlin, gXcNameC3Joachim, gXcNameC3Kebin,
    gXcNameC3Voyager, gXcNameC3Man, gXcNameC3Marglis, gXcNameC3Maria,
    gXcNameC3Mary, gXcNameC3Mathews, gXcNameC3Nephilim, gXcNameC3Pelegri,
    gXcNameC3Sakura, gXcNameC3Scott, gXcNameC3Sellers, gXcNameC3Shelley,
    gXcNameC3Shidad, gXcNameC3Shimam, gXcNameC3Teros, gXcNameC3Togashi,
    gXcNameC3Tonny, gXcNameC3Virgil, gXcNameC3Virhelm, gXcNameC3Yuri,
    gXcNameC3Yuriev, gXcNameC3Helmer, gXcNameC3Mai, gXcNameC3Aizen,
    gXcNameC3Boy, gXcNameC3Kidf, gXcNameC3Kidm, gXcNameC3Soldf,
    gXcNameC3Soldm, gXcNameC3Cat, gXcNameC3Dog, gXcNameC3Erobo,
    gXcNameC3Kitten, gXcNameC3Oldf, gXcNameC3Oldm, gXcNameC3Rat,
    gXcNameC3Woman, gXcNameC3Woo, gXcNameC3Abby, gXcNameC3Saru,
    gXcNameSol001, gXcNameSol002, gXcNameSol003, gXcNameSol004,
    gXcNameSol005, gXcNameSol006, gXcNameSol007, gXcNameSol008,
    gXcNameSol009, gXcNameSol010, gXcNameSol011, gXcNameSol012,
    gXcNameSol013, gXcNameSol014, gXcNameSol015, gXcNameSol016,
    gXcNameSol017, gXcNameSol018, gXcNameSol019, gXcNameSol020,
    gXcNameSol021, gXcNameSol022, gXcNameSol023, gXcNameSol024,
    gXcNameSol025, gXcNameSol026, gXcNameSol027, gXcNameSol028,
    gXcNameSol029, gXcNameSol030, gXcNameSol031, gXcNameSol032,
    gXcNameSol033, gXcNameSol034, gXcNameMon001, gXcNameMon002,
    gXcNameMon003, gXcNameMon004, gXcNameMon005, gXcNameMon006,
    gXcNameMon007, gXcNameMon008, gXcNameMon009, gXcNameMon010,
    gXcNameMon011, gXcNameMon012, gXcNameMon013, gXcNameMon014,
    gXcNameMon015, gXcNameMon016, gXcNameMon017, gXcNameMon018,
    gXcNameMon019, gXcNameMon020, gXcNameMon021, gXcNameMon022,
    gXcNameMon023, gXcNameMon024, gXcNameMon025, gXcNameMon026,
    gXcNameMon027, gXcNameMon028, gXcNameMon029, gXcNameMon030,
    gXcNameMon031, gXcNameMon032, gXcNameMon033, gXcNameMon034,
    gXcNameMac001, gXcNameMac002, gXcNameMac003, gXcNameMac004,
    gXcNameMac005, gXcNameMac006, gXcNameMac007, gXcNameMac008,
    gXcNameMac009, gXcNameMac010, gXcNameMac011, gXcNameMac012,
    gXcNameMac013, gXcNameMac014, gXcNameMac015, gXcNameMac016,
    gXcNameMac017, gXcNameMac018, gXcNameMac019, gXcNameMac020,
    gXcNameMac021, gXcNameMac022, gXcNameMac023, gXcNameMac024,
    gXcNameMac025, gXcNameMac026, gXcNameMac027, gXcNameMac028,
    gXcNameMac029, gXcNameMac030, gXcNameMac031, gXcNameMac032,
    gXcNameMac033, gXcNameMac034, gXcNameRob001, gXcNameRob002,
    gXcNameRob003, gXcNameRob004, gXcNameRob005, gXcNameRob006,
    gXcNameRob007, gXcNameRob008, gXcNameRob009, gXcNameRob010,
    gXcNameRob011, gXcNameRob012, gXcNameRob013, gXcNameRob014,
    gXcNameRob015, gXcNameRob016, gXcNameRob017, gXcNameRob018,
    gXcNameRob019, gXcNameRob020, gXcNameRob021, gXcNameTop001,
    gXcNameTop002, gXcNameTop003, gXcNameTop004, gXcNameTop005,
    gXcNameTop006, gXcNameTop007, gXcNameTop008, gXcNameTop009,
    gXcNameTop010, gXcNameTop011, gXcNameTop012, gXcNameTop013,
    gXcNameTop014, gXcNameTop015, gXcNameTop016, gXcNameTop017,
    gXcNameTop018, gXcNameTop019, gXcNameTop020, gXcNameTop021,
    gXcNameTop022, gXcNameTop023, gXcNameTop024, gXcNameTop025,
    gXcNameTop026, gXcNameTop027, gXcNameTop028, gXcNameTop029,
    gXcNameTop030, gXcNameTop031, gXcNameTop032, gXcNameTop033,
    gXcNameTop034, gXcNameTop035, gXcNameEx001, gXcNameEx002,
    gXcNameEx003, gXcNameEx004, gXcNameEx005, gXcNameEx006,
    gXcNameEx007, gXcNameEx008, gXcNameEx009, gXcNameEx010,
    gXcNameEx011, gXcNameEx012, gXcNameEx013, gXcNameEx014,
    gXcNameEx015, gXcNameEx016, gXcNameEx017, gXcNameEx018,
    gXcNameEx019, gXcNameEx020, gXcNameEx021, gXcNameEx022,
    gXcNameEx023, gXcNameEx024, gXcNameEx025, gXcNameEx026,
    gXcNameEx027, gXcNameEx028, gXcNameEx029, gXcNameEx030,
    gXcNameEx031, gXcNameEx032, gXcNameEx033, gXcNameEx034,
    gXcNameEx035, gXcNameEx036, gXcNameEx037, gXcNameEx038,
    gXcNameEx039, gXcNameEx040, gXcNameEx041, gXcNameEx042,
    gXcNameEx043, gXcNameEx044, gXcNameEx045, gXcNameEx046,
    gXcNameEx047, gXcNameEx048, gXcNameEx049, gXcNameEx050,
    gXcNameEx051, gXcNameEx052, gXcNameEx053, gXcNameEx054,
    gXcNameEx055, gXcNameEx056, gXcNameEx057, gXcNameEx058,
    gXcNameEx059, gXcNameEx060, gXcNameEx061, gXcNameEx062,
    gXcNameEx063, gXcNameEx064, gXcNameEx065, gXcNameEx066,
    gXcNameEx067, gXcNameEx068, gXcNameEx069, gXcNameEx070,
    gXcNameEx071, gXcNameEx072, gXcNameEx073, gXcNameEx074,
    gXcNameEx075, gXcNameEx076, gXcNameEx077, gXcNameEx078,
    gXcNameEx079, gXcNameEx080, gXcNameEx081, gXcNameEx082,
    gXcNameEx083, gXcNameEx084, gXcNameEx085, gXcNameEx086,
    gXcNameEx087, gXcNameEx088, gXcNameEx089, gXcNameEx090,
    gXcNameEx091, gXcNameEx092, gXcNameEx093, gXcNameEx094,
    gXcNameEx095, gXcNameEx096, gXcNameEx097, gXcNameEx098,
    gXcNameEx099, gXcNameEx100, gXcNameMe000200, gXcNameMe000310,
    gXcNameMe000400, gXcNameMe000800, gXcNameMe000900, gXcNameMe001000,
    gXcNameMe001100, gXcNameMe001200, gXcNameMe001300, gXcNameMe010010,
    gXcNameMe010050, gXcNameMe010060, gXcNameMe010400, gXcNameMe010500,
    gXcNameMe020050, gXcNameMe020100, gXcNameMe020150, gXcNameMe020200,
    gXcNameMe020300, gXcNameMe020400, gXcNameMe020500, gXcNameMe020600,
    gXcNameMe020700, gXcNameMe020800, gXcNameMe020900, gXcNameMe021000,
    gXcNameMe021100, gXcNameMe021400, gXcNameMe021410, gXcNameMe021600,
    gXcNameMe021700, gXcNameMe021810, gXcNameMe021910, gXcNameMe022000,
    gXcNameMe022100, gXcNameMe022200, gXcNameMe022400, gXcNameMe022450,
    gXcNameMe022500, gXcNameMe022700, gXcNameMe022900, gXcNameMe023000,
    gXcNameMe023100, gXcNameMe023200, gXcNameMe023300, gXcNameMe023400,
    gXcNameMe023800, gXcNameMe024000, gXcNameMe024100, gXcNameMe024200,
    gXcNameMe024300, gXcNameMe024400, gXcNameMe024500, gXcNameMe024700,
    gXcNameMe024800, gXcNameMe024900, gXcNameMe025000, gXcNameMe025050,
    gXcNameMe025200, gXcNameMe025400, gXcNameMe025500, gXcNameMe025900,
    gXcNameMe025920, gXcNameMe030200, gXcNameMe030300, gXcNameMe030400,
    gXcNameMe030500, gXcNameMe030710, gXcNameMe030800, gXcNameMe031000,
    gXcNameMe031100, gXcNameMe040100, gXcNameMe040200, gXcNameMe040300,
    gXcNameMe040400, gXcNameMe040410, gXcNameMe040500, gXcNameMe040800,
    gXcNameMe040900, gXcNameMe040910, gXcNameMe040920, gXcNameMe041000,
    gXcNameMe041100, gXcNameMe041300, gXcNameMe041500, gXcNameMe041600,
    gXcNameMe041700, gXcNameMe041800, gXcNameMe041900, gXcNameMe041910,
    gXcNameMe050010, gXcNameMe050100, gXcNameMe050250, gXcNameMe050300,
    gXcNameMe050400, gXcNameMe050500, gXcNameMe050600, gXcNameMe050700,
    gXcNameMe050800, gXcNameMe050810, gXcNameMe050900, gXcNameMe051000,
    gXcNameMe051100, gXcNameMe051200, gXcNameMe051205, gXcNameMe051210,
    gXcNameMe051220, gXcNameMe051230, gXcNameMe051300, gXcNameMe051320,
    gXcNameMe051350, gXcNameMe060010, gXcNameMe060100, gXcNameMe060200,
    gXcNameMe060310, gXcNameMe060710, gXcNameMe060800, gXcNameMe060900,
    gXcNameMe060950, gXcNameMe061000, gXcNameMe061100, gXcNameMe061150,
    gXcNameMe061200, gXcNameMe061250, gXcNameMe061300, gXcNameMe061410,
    gXcNameMe061500, gXcNameMe061800, gXcNameMe070110, gXcNameMe070115,
    gXcNameMe070120, gXcNameMe070200, gXcNameMe070210, gXcNameMe070300,
    gXcNameMe070600, gXcNameMe070700, gXcNameMe070800, gXcNameMe070900,
    gXcNameMe071100, gXcNameMe071150, gXcNameMe071200, gXcNameMe071300,
    gXcNameMe071600, gXcNameMe071700, gXcNameMe071900, gXcNameMe072110,
    gXcNameMe072130, gXcNameMe072200, gXcNameMe072210, gXcNameMe072300,
    gXcNameMe072500, gXcNameMe072710, gXcNameMe073010, gXcNameMe073110,
    gXcNameMe073400, gXcNameMe073700, gXcNameMe080020, gXcNameMe080040,
    gXcNameMe080050, gXcNameMe080060, gXcNameMe080070, gXcNameMe080080,
    gXcNameMe080100, gXcNameMe080150, gXcNameMe080200, gXcNameMe080300,
    gXcNameMe080310, gXcNameMe080500, gXcNameMe080810, gXcNameMe081000,
    gXcNameMe081150, gXcNameMe081200, gXcNameMe081250, gXcNameMe081300,
    gXcNameMe081350, gXcNameMe081400, gXcNameMe081410, gXcNameMe081510,
    gXcNameMe081530, gXcNameMe081700, gXcNameMe081710, gXcNameMe081720,
    gXcNameMe081750, gXcNameMe081760, gXcNameMe081900, gXcNameMe082000,
    gXcNameMe082100, gXcNameMe082200, gXcNameMe082300, gXcNameMe082400,
    gXcNameMe082500, gXcNameMe082600, gXcNameMe082700, gXcNameMe082900,
    gXcNameMe083100, gXcNameMe083310, gXcNameMe083400, gXcNameMe083500,
    gXcNameMe083700, gXcNameMe090150, gXcNameMe090250, gXcNameMe090300,
    gXcNameMe090400, gXcNameMe090410, gXcNameMe090420, gXcNameMe090500,
    gXcNameMe090600, gXcNameMe090610, gXcNameMe090800, gXcNameMe091200,
    gXcNameMe091300, gXcNameMe091400, gXcNameMe091700, gXcNameMe091900,
    gXcNameMe092000, gXcNameMe092400, gXcNameMe092500, gXcNameMe092610,
    gXcNameMe092700, gXcNameMe092800, gXcNameMe093200, gXcNameMe093700,
    gXcNameMe093810, gXcNameMe093820, gXcNameMe093840, gXcNameMe093850,
    gXcNameMe093860, gXcNameMe093900, gXcNameMe094000, gXcNameMe094100,
    gXcNameMe094200, gXcNameMe094300, gXcNameMe094810, gXcNameMe094910,
    gXcNameMe100110, gXcNameE3obj079, gXcNameE3obj121, gXcNameE3obj243
};

const char *gXcPacBatNames[362] = {
    gXcNamePacBat, gXcNameC3shion00, gXcNameC3jin00, gXcNameC3momo00,
    gXcNameC3ziggy00, gXcNameC3kosmos00, gXcNameC3chaos00, gXcNameC3jr00,
    gXcNameC3miyuki00, gXcNameC3canan00, gXcNameC3allen00, gXcNameM3asher00,
    gXcNameM3zebulun00, gXcNameM3dinah00, gXcNameM3reuben00, gXcNameSol001,
    gXcNameSol002, gXcNameSol003, gXcNameSol004, gXcNameSol005,
    gXcNameSol006, gXcNameSol007, gXcNameSol008, gXcNameSol009,
    gXcNameSol010, gXcNameSol011, gXcNameSol012, gXcNameSol013,
    gXcNameSol014, gXcNameSol015, gXcNameSol016, gXcNameSol017,
    gXcNameSol018, gXcNameSol019, gXcNameSol020, gXcNameSol021,
    gXcNameSol022, gXcNameSol023, gXcNameSol024, gXcNameSol025,
    gXcNameSol026, gXcNameSol027, gXcNameSol028, gXcNameSol029,
    gXcNameSol030, gXcNameSol031, gXcNameSol032, gXcNameSol033,
    gXcNameSol034, gXcNameMon001, gXcNameMon002, gXcNameMon003,
    gXcNameMon004, gXcNameMon005, gXcNameMon006, gXcNameMon007,
    gXcNameMon008, gXcNameMon009, gXcNameMon010, gXcNameMon011,
    gXcNameMon012, gXcNameMon013, gXcNameMon014, gXcNameMon015,
    gXcNameMon016, gXcNameMon017, gXcNameMon018, gXcNameMon019,
    gXcNameMon020, gXcNameMon021, gXcNameMon022, gXcNameMon023,
    gXcNameMon024, gXcNameMon025, gXcNameMon026, gXcNameMon027,
    gXcNameMon028, gXcNameMon029, gXcNameMon030, gXcNameMon031,
    gXcNameMon032, gXcNameMon033, gXcNameMon034, gXcNameMac001,
    gXcNameMac002, gXcNameMac003, gXcNameMac004, gXcNameMac005,
    gXcNameMac006, gXcNameMac007, gXcNameMac008, gXcNameMac009,
    gXcNameMac010, gXcNameMac011, gXcNameMac012, gXcNameMac013,
    gXcNameMac014, gXcNameMac015, gXcNameMac016, gXcNameMac017,
    gXcNameMac018, gXcNameMac019, gXcNameMac020, gXcNameMac021,
    gXcNameMac022, gXcNameMac023, gXcNameMac024, gXcNameMac025,
    gXcNameMac026, gXcNameMac027, gXcNameMac028, gXcNameMac029,
    gXcNameMac030, gXcNameMac031, gXcNameMac032, gXcNameMac033,
    gXcNameMac034, gXcNameRob001, gXcNameRob002, gXcNameRob003,
    gXcNameRob004, gXcNameRob005, gXcNameRob006, gXcNameRob007,
    gXcNameRob008, gXcNameRob009, gXcNameRob010, gXcNameRob011,
    gXcNameRob012, gXcNameRob013, gXcNameRob014, gXcNameRob015,
    gXcNameRob016, gXcNameRob017, gXcNameRob018, gXcNameRob019,
    gXcNameRob020, gXcNameRob021, gXcNameTop001, gXcNameTop002,
    gXcNameTop003, gXcNameTop004, gXcNameTop005, gXcNameTop006,
    gXcNameTop007, gXcNameTop008, gXcNameTop009, gXcNameTop010,
    gXcNameTop011, gXcNameTop012, gXcNameTop013, gXcNameTop014,
    gXcNameTop015, gXcNameTop016, gXcNameTop017, gXcNameTop018,
    gXcNameTop019, gXcNameTop020, gXcNameTop021, gXcNameTop022,
    gXcNameTop023, gXcNameTop024, gXcNameTop025, gXcNameTop026,
    gXcNameTop027, gXcNameTop028, gXcNameTop029, gXcNameTop030,
    gXcNameTop031, gXcNameTop032, gXcNameTop033, gXcNameTop034,
    gXcNameTop035, gXcNameShionSp01a, gXcNameShionSp02a, gXcNameShionSp03a,
    gXcNameJinSp01a, gXcNameJinSp02a, gXcNameJinSp03a, gXcNameMomoSp01a,
    gXcNameMomoSp02a, gXcNameMomoSp03a, gXcNameZiggySp01a, gXcNameZiggySp02a,
    gXcNameZiggySp03a, gXcNameKosmosSp01a, gXcNameKosmosSp02a, gXcNameKosmosSp03a,
    gXcNameChaosSp01a, gXcNameChaosSp02a, gXcNameChaosSp03a, gXcNameJrSp01a,
    gXcNameJrSp02a, gXcNameJrSp03a, gXcNameAsherSp01a, gXcNameAsherSp02a,
    gXcNameAsherSp03a, gXcNameZebulunSp01a, gXcNameZebulunSp02a, gXcNameZebulunSp03a,
    gXcNameDinahSp01a, gXcNameDinahSp02a, gXcNameDinahSp03a, gXcNameReubenSp01a,
    gXcNameReubenSp02a, gXcNameReubenSp03a, gXcNameTop004Sp01a, gXcNameTop005Sp01a,
    gXcNameTop008Sp01a, gXcNameTop010Sp01a, gXcNameTop011Sp01a, gXcNameTop019Sp01a,
    gXcNameTop020Sp01a, gXcNameTop021Sp01a, gXcNameTop022Sp01a, gXcNameTop024Sp01a,
    gXcNameTop025Sp01a, gXcNameTop026Sp01a, gXcNameTop028Sp01a, gXcNameTop029Sp01a,
    gXcNameTop031Sp01a, gXcNameTopDmy0, gXcNameTopDmy1, gXcNameTopDmy2,
    gXcNameTopDmy3, gXcNameTopDmy4, gXcNameEtl001, gXcNameEtl002,
    gXcNameEtl003, gXcNameEtl004, gXcNameEtl005, gXcNameEtl006,
    gXcNameEtl007, gXcNameEtl008, gXcNameEtl009, gXcNameEtl010,
    gXcNameEtl011, gXcNameEtl012, gXcNameEtl013, gXcNameEtl014,
    gXcNameEtl015, gXcNameEtl016, gXcNameEtl017, gXcNameEtl018,
    gXcNameEtl019, gXcNameEtl020, gXcNameEtl021, gXcNameEtl022,
    gXcNameEtl023, gXcNameEtl024, gXcNameEtl025, gXcNameEtl026,
    gXcNameEtl027, gXcNameEtl028, gXcNameEtl029, gXcNameEtl030,
    gXcNameEtl031, gXcNameEtl032, gXcNameEtl033, gXcNameEtl034,
    gXcNameEtl035, gXcNameEtl036, gXcNameEtl037, gXcNameEtl038,
    gXcNameEtl039, gXcNameEtl040, gXcNameEtl041, gXcNameEtl042,
    gXcNameEtl043, gXcNameEtl044, gXcNameEtl045, gXcNameEtl046,
    gXcNameEtl047, gXcNameEtl048, gXcNameEtl049, gXcNameEtl050,
    gXcNameEtl051, gXcNameEtl052, gXcNameEtl053, gXcNameEtl054,
    gXcNameEtl055, gXcNameEtl056, gXcNameEtl057, gXcNameEtl058,
    gXcNameEtl059, gXcNameEtl060, gXcNameEtl061, gXcNameEtl062,
    gXcNameEtl063, gXcNameEtl064, gXcNameEtl065, gXcNameEtl066,
    gXcNameEtl067, gXcNameEtl068, gXcNameEtl069, gXcNameEtl070,
    gXcNameEtl071, gXcNameEtl072, gXcNameEtl073, gXcNameEtl074,
    gXcNameEtl075, gXcNameEtl076, gXcNameEtl077, gXcNameEtl078,
    gXcNameEtl079, gXcNameEtl080, gXcNameEtl081, gXcNameEtl082,
    gXcNameEtl083, gXcNameEtl084, gXcNameEtl085, gXcNameEtl086,
    gXcNameEtl087, gXcNameEtl088, gXcNameItm001, gXcNameItm002,
    gXcNameItm003, gXcNameItm004, gXcNameItm005, gXcNameItm006,
    gXcNameItm007, gXcNameItm008, gXcNameItm009, gXcNameItm010,
    gXcNameItm011, gXcNameItm012, gXcNameItm013, gXcNameItm014,
    gXcNameItm015, gXcNameItm016, gXcNameItm017, gXcNameItm018,
    gXcNameItm019, gXcNameItm020, gXcNameItm021, gXcNameItm022,
    gXcNameItm023, gXcNameItm024, gXcNameItm025, gXcNameItm026,
    gXcNameItm027, gXcNameItm028, gXcNameItm029, gXcNameItm030,
    gXcNameItm031, gXcNameItm032, gXcNameItm033, gXcNameItm034,
    gXcNameItm035, gXcNameItm036, gXcNameItm037, gXcNameItm038,
    gXcNameItm039, gXcNameItm040, gXcNameItm041, gXcNameItm042,
    gXcNameItm043, gXcNameItm044, gXcNameE3eru01, gXcNameE3eru02,
    gXcNameE3eru03, gXcNameE3eru04
};

const char *gXcMotNames[2] = {
    gXcNameMot, gXcNameFaceAllFap
};

const char *gXcEfEspNames[4] = {
    gXcNameEfEsp, gXcNameDefaultEsp, gXcNameCfdefEsp, 0
};

const char *gXcEfMapNames[2] = {
    gXcNameEfMap, 0
};

const char *gXcSndDatNames[2] = {
    gXcNameSndDat, 0
};

const char *gXcSndDatLinkNames[2] = {
    gXcNameSndDat, 0
};

const char *gXcSndAdxNames[166] = {
    gXcNameSndAdx, gAssetCodeE01Text, gAssetCodeE02Text, gAssetCodeE03Text,
    gXcNameE03B, gAssetCodeE04Text, gAssetCodeE05Text, gAssetCodeE06Text,
    gAssetCodeE07Text, gAssetCodeE08Text, gAssetCodeE10Text, gXcNameE10B,
    gAssetCodeE11Text, gXcNameE11B, gAssetCodeE12Text, gXcNameE12B,
    gAssetCodeE14Text, gAssetCodeE15Text, gAssetCodeE16Text, gXcNameE171,
    gXcNameE172, gAssetCodeE18Text, gAssetCodeE19Text, gXcNameE192,
    gAssetCodeE20Text, gAssetCodeE21Text, gXcNameE21B, gAssetCodeE22Text,
    gXcNameE22B, gXcNameE24A, gXcNameE24B, gAssetCodeE25Text,
    gXcNameE25B, gAssetCodeE26Text, gXcNameE26B, gAssetCodeE27Text,
    gXcNameE27B, gAssetCodeE28Text, gXcNameE291, gXcNameE292,
    gAssetCodeE30Text, gXcNameE30B, gXcNameE30C, gAssetCodeE31Text,
    gAssetCodeE32Text, gAssetCodeE35Text, gXcNameE36A, gXcNameE36B,
    gAssetCodeE37Text, gXcNameE37B, gAssetCodeE38Text, gXcNameE38B,
    gAssetCodeE39Text, gXcNameE39B, gXcNameE401, gXcNameE402,
    gXcNameE411, gXcNameE412, gXcNameE413, gAssetCodeE42Text,
    gAssetCodeE43Text, gAssetCodeE44Text, gAssetCodeE45Text, gXcNameE461,
    gXcNameE462, gAssetCodeE47Text, gXcNameE47B, gXcNameE481,
    gXcNameE482, gXcNameE482B, gAssetCodeE49Text, gXcNameE49B,
    gAssetCodeE50Text, gXcNameE511, gXcNameE511B, gXcNameE512A,
    gXcNameE512B, gAssetCodeE52Text, gAssetCodeE53Text, gAssetCodeE54Text,
    gXcNameE55EndingFullsize, gXcNameE551, gXcNameE552, gAssetCodeC01Text,
    gXcNameC01B, gAssetCodeC02Text, gXcNameC02B, gAssetCodeC03Text,
    gAssetCodeC04Text, gXcNameC04B, gAssetCodeC05Text, gXcNameC05B,
    gAssetCodeC06Text, gAssetCodeC07Text, gAssetCodeC08Text, gXcNameC08B,
    gAssetCodeC09Text, gAssetCodeC10Text, gXcNameC10B, gAssetCodeC11Text,
    gXcNameC11B, gAssetCodeC12Text, gAssetCodeC13Text, gAssetCodeC14Text,
    gAssetCodeC15Text, gXcNameC15B, gAssetCodeC16Text, gAssetCodeC17Text,
    gAssetCodeC18Text, gAssetCodeC19Text, gAssetCodeC20Text, gAssetCodeC21Text,
    gAssetCodeC22Text, gAssetCodeC23Text, gXcNameC23B, gAssetCodeC24Text,
    gAssetCodeA01Text, gAssetCodeS01Text, gAssetCodeS02Text, gAssetCodeS04Text,
    gXcNameS05A, gXcNameS05B, gXcNameS05C, gAssetCodeM02Text,
    gAssetCodeM09Text, gAssetCodeM11Text, gAssetCodeM32Text, gAssetCodeM55Text,
    gXcNameM55B, gAssetCodeM56Text, gAssetCodeM57Text, gAssetCodeM78Text,
    gAssetCodeB01Text, gAssetCodeB02Text, gAssetCodeB03Text, gAssetCodeB04Text,
    gAssetCodeB05Text, gAssetCodeB06Text, gAssetCodeB07Text, gAssetCodeB08Text,
    gAssetCodeB09Text, gAssetCodeB10Text, gAssetCodeB11Text, gAssetCodeB12Text,
    gAssetCodeB13Text, gAssetCodeB14Text, gAssetCodeB15Text, gAssetCodeB16Text,
    gAssetCodeB17Text, gAssetCodeB18Text, gAssetCodeB19Text, gAssetCodeB20Text,
    gAssetCodeB21Text, gAssetCodeB22Text, gXcNameM24, gXcNameM30,
    gXcNameM08, gXcNameM11, gXcNameM13, gXcNameM14,
    gXcNameC04C, gXcNameC04D, gXcNameC04E, gXcNameC04F,
    gXcNameB01B, gXcNameB01C
};

const char *gXcSndAdxBatVoiceNames[40] = {
    gXcNameSndAdxBatVoice, gXcNameShionSp01a, gXcNameShionSp02a, gXcNameShionSp03a,
    gXcNameJinSp01a, gXcNameJinSp02a, gXcNameJinSp03a, gXcNameMomoSp01a,
    gXcNameMomoSp02a, gXcNameMomoSp03a, gXcNameZiggySp01a, gXcNameZiggySp02a,
    gXcNameZiggySp03a, gXcNameKosmos1Sp01a, gXcNameKosmos1Sp02a, gXcNameKosmos1Sp03a,
    gXcNameKosmos2Sp01a, gXcNameKosmos2Sp02a, gXcNameKosmos2Sp03a, gXcNameChaosSp01a,
    gXcNameChaosSp02a, gXcNameChaosSp03a, gXcNameJrSp01a, gXcNameJrSp02a,
    gXcNameJrSp03a, gXcNameTop005Sp01a, gXcNameTop006Sp01a, gXcNameTop008Sp01a,
    gXcNameTop010Sp01a, gXcNameTop011Sp01a, gXcNameTop013Sp01a, gXcNameTop018Sp01a,
    gXcNameTop019Sp01a, gXcNameTop026Sp01a, gXcNameTop027Sp01a, gXcNameTop028Sp01a,
    gXcNameTop029Sp01a, gXcNameTop031Sp01a, gXcNameTop032Sp01a, 0
};

const char *gXcSbPrefixNames[2] = {
    gCfPathPrefixText, 0
};

const char *gXcBatNames[70] = {
    gXcNameBat, gXcNameBatleBgSb, gXcNameUMDB01Sb, gXcNameUMDB02Sb,
    gXcNameUMDB03Sb, gXcNameUMDB04Sb, gXcNameSPCB01Sb, gXcNameMUJB01Sb,
    gXcNameELSB01Sb, gXcNameZDAB01Sb, gXcNameZDAB02Sb, gXcNameZDAB03Sb,
    gXcNameZDAB04Sb, gXcNameZDAB05Sb, gXcNameRENB01Sb, gXcNameRENB02Sb,
    gXcNameRENB03Sb, gXcNameMORB01Sb, gXcNameMORB02Sb, gXcNameMORB03Sb,
    gXcNameKYOB01Sb, gXcNameKYOB02Sb, gXcNameDOUB01Sb, gXcNameDOUB02Sb,
    gXcNameCITB01Sb, gXcNameHOSB01Sb, gXcNameHOSB02Sb, gXcNameHOSB03Sb,
    gXcNameHOSB04Sb, gXcNameHOSB05Sb, gXcNameHOSB06Sb, gXcNameHOSB07Sb,
    gXcNameHOSB08Sb, gXcNameRAVB01Sb, gXcNameRAVB02Sb, gXcNameRAVB03Sb,
    gXcNameRAVB04Sb, gXcNameMERB01Sb, gXcNameMERB02Sb, gXcNameMERB03Sb,
    gXcNameDYUB01Sb, gXcNameDYUB02Sb, gXcNameDYUB03Sb, gXcNameHAKB01Sb,
    gXcNameHAKB02Sb, gXcNameHAKB03Sb, gXcNameHAKB04Sb, gXcNameHAKB05Sb,
    gXcNameHAKB06Sb, gXcNameHAKB07Sb, gXcNameHAKB08Sb, gXcNameHAKB09Sb,
    gXcNameHAKB10Sb, gXcNameHAKB11Sb, gXcNameHAKB12Sb, gXcNameHAKB13Sb,
    gXcNameMIKB01Sb, gXcNameMIKB02Sb, gXcNameMIKB03Sb, gXcNameMIKB04Sb,
    gXcNameMIKB05Sb, gXcNameMIKB06Sb, gXcNameMIKB07Sb, gXcNameMIKB08Sb,
    gXcNameMIKB09Sb, gXcNameMIKB10Sb, gXcNameMIKB11Sb, gXcNameMIKB12Sb,
    gXcNameMIKB13Sb, gXcNameBatdatBin
};

const char *gXcBatRoboNames[2] = {
    gXcNameBat, gXcNameRoboMvsBin
};

const char *gXcEvtNames[2] = {
    gXcNameEvt, 0
};

const char *gXcMovNames[2] = {
    gXcNameMov, 0
};

const char *gXcMnuNames[14] = {
    gXcNameMnu, gXcNameWindow0Xtx, gXcNameWindow1Xtx, gXcNameWindow2Xtx,
    gXcNameMenutextTxd, gXcNameNjBtlTextBin, gXcNameNjDBcommonBin, gXcNameDBCBin,
    gXcNameDBC2Bin, gXcNameSegmentFileDataBin, gXcNameNjDataTextBin, gXcNameMVtextBin,
    gXcNameWallJpg, 0
};

const char *gXcMnuUmnNames[8] = {
    gXcNameMnu, gXcNameUmnPxy, gXcNameUmnTxy, gXcNameSkillbgBin,
    gXcNameUmnBin, gXcNameCtrlXtx, gXcNameItemcapXtx, gXcNameSegcapXtx
};

const char *gXcJpgNames[46] = {
    gXcNameJpg, gXcNameMvE3obj002Xap, gXcNameMvE3obj003Xap, gXcNameMvE3obj004Xap,
    gXcNameMvE3obj005Xap, gXcNameMvE3obj006Xap, gXcNameMvE3obj022Xap, gXcNameMvE3obj023Xap,
    gXcNameMvE3obj024Xap, gXcNameMvE3obj029Xap, gXcNameMvE3obj074Xap, gXcNameMvE3obj131Xap,
    gXcNameMvE3obj148Xap, gXcNameMvE3obj223Xap, gXcNameMvC3maria00Xap, gXcNameMvM3npdr12Xap,
    gXcNameMvM3npdr15Xap, gXcNameMvM3npcr17Xap, gXcNameMvM3npcr19Xap, gXcNameMvM3npcr20Xap,
    gXcNameMvM3npdr21Xap, gXcNameMvErude01Xap, gXcNameMvErude02Xap, gXcNameMvErude03Xap,
    gXcNameMvTop031Xap, gXcNameMvTop008Xap, gXcNameC3Shion00Fap, gXcNameC3AlbeltHFap,
    gXcNameC3AllenHFap, gXcNameC3ChaosHFap, gXcNameC3GaignunH02Fap, gXcNameC3GaignunHFap,
    gXcNameC3JinHFap, gXcNameC3JrHFap, gXcNameC3KebinH01Fap, gXcNameC3KebinHFap,
    gXcNameC3KosmosoHFap, gXcNameC3MarglisHFap, gXcNameC3MomoHFap, gXcNameC3ShionHFap,
    gXcNameC3TerosHFap, gXcNameC3VirgilH01Fap, gXcNameC3VirgilHFap, gXcNameC3VirhelmHFap,
    gXcNameC3ZiggyHFap, 0
};

const char *gXcMgNames[2] = {
    gXcNameMg1, 0
};

const char *gXcMgComNames[20] = {
    gXcNameMg1Com, gXcNameMotionMGshion00Sme, gXcNameMotionMGjr00Sme, gXcNameMotionMGmomoSme,
    gXcNameMotionMGziggy00Sme, gXcNameMotionMGjin00Sme, gXcNameMotionMGchaos00Sme, gXcNameMotionMGkosmos00Sme,
    gXcNameMotionMGallen00Sme, gXcNameMotionMGmathewsSme, gXcNameMotionMGtonnySme, gXcNameMotionMGhammerSme,
    gXcNameMotionMGhakaseSme, gXcNameMotionMGscottSme, gXcNameMotionMGmiyuki00Sme, gXcNameMotionMGalbeltSme,
    gXcNameMotionMGgaignunSme, gXcNameMotionMGcanan00Sme, gXcNameMotionMGmarySme, gXcNameMotionMGshelleySme
};

const char *gXcProgNames[2] = {
    gXcNameProg, 0
};

XcKeyRecord gXcKeyRecords[38] = {
    { 0x01000000, gXcMdlMapCfNames, gXcNameMap, 284, { 0, 0 }, 0 },
    { 0x01010000, gXcMdlMapBatNames, gXcNameMap, 70, { 0, 0 }, 0 },
    { 0x01020000, gXcTPrefixNames, gXcTSuffixText, 1, { 0, 0 }, 1 },
    { 0x01030000, gXcTPrefixNamesB, gXcTSuffixText, 1, { 0, 0 }, 0 },
    { 0x01100000, gXcMdlMapCfTstNames, gXcNameMap, 284, { 0, 0 }, 0 },
    { 0x01110000, gXcMdlMapCfChkNames, gXcNameMap, 284, { 0, 0 }, 0 },
    { 0x02000000, gXcMdlChrPcNames, gXcNameChr, 73, { 0, 0 }, 0 },
    { 0x02010000, gXcMdlChrNpcNames, gXcNameChr, 84, { 0, 0 }, 0 },
    { 0x02020000, gXcMdlChrCfnNames, gXcNameChr, 70, { 0, 0 }, 0 },
    { 0x02030000, gXcMdlChrCitNames, gXcNameChr, 88, { 0, 0 }, 0 },
    { 0x02040000, gXcMdlObjNames, gXcNameChr, 397, { 0, 0 }, 0 },
    { 0x02050000, gXcMdlEneNames, gXcNameChr, 159, { 0, 0 }, 0 },
    { 0x02060000, gXcMdlRobPcrNames, gXcNameChr, 7, { 0, 0 }, 0 },
    { 0x02070000, gXcMdlRobNprNames, gXcNameChr, 7, { 0, 0 }, 0 },
    { 0x02080000, gXcMdlEtcNames, gXcNameChr, 7, { 0, 0 }, 0 },
    { 0x02090000, gXcMdlWpnNames, gXcNameWpn, 134, { 0, 0 }, 0 },
    { 0x020B0000, gXcMdlPacNames, gXcEmptyText, 2, { 0, 0 }, 0 },
    { 0x020A0000, gXcKaoNames, gXcNameXtx, 351, { 0, 0 }, 0 },
    { 0x03000000, gXcPacCfNames, gXcNameSme, 568, { 0, 0 }, 0 },
    { 0x03010000, gXcPacBatNames, gXcNameSme, 362, { 0, 0 }, 0 },
    { 0x03100000, gXcMotNames, gXcEmptyText, 2, { 0, 0 }, 0 },
    { 0x04000000, gXcEfEspNames, gXcEmptyText, 3, { 0, 0 }, 1 },
    { 0x04030000, gXcEfMapNames, gXcNameEsp, 1, { 0, 0 }, 0 },
    { 0x05000000, gXcSndDatNames, gXcNameDat, 1, { 0, 0 }, 0 },
    { 0x05010000, gXcSndDatLinkNames, gXcNameDap, 1, { 0, 0 }, 0 },
    { 0x05100000, gXcSndAdxNames, gXcNameAdx, 166, { 0, 0 }, 0 },
    { 0x05200000, gXcSndAdxBatVoiceNames, gXcNameAdx, 39, { 0, 0 }, 0 },
    { 0x06000000, gXcSbPrefixNames, gSoundBankSuffixText, 1, { 0, 0 }, 1 },
    { 0x06010000, gXcBatNames, gXcEmptyText, 70, { 0, 0 }, 1 },
    { 0x06020000, gXcBatRoboNames, gXcEmptyText, 2, { 0, 0 }, 0 },
    { 0x07000000, gXcEvtNames, gXcEmptyText, 1, { 0, 0 }, 1 },
    { 0x08000000, gXcMovNames, gXcEmptyText, 1, { 0, 0 }, 1 },
    { 0x09000000, gXcMnuNames, gXcEmptyText, 13, { 0, 0 }, 1 },
    { 0x09010000, gXcMnuUmnNames, gXcEmptyText, 8, { 0, 0 }, 0 },
    { 0x0A000000, gXcJpgNames, gXcEmptyText, 45, { 0, 0 }, 0 },
    { 0x10000000, gXcMgNames, gXcEmptyText, 1, { 0, 0 }, 1 },
    { 0x10010000, gXcMgComNames, gXcEmptyText, 20, { 0, 0 }, 0 },
    { 0x7F000000, gXcProgNames, gXcEmptyText, 1, { 0, 0 }, 0 }
};

