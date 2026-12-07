#include "common.h"
#include "shared.h"
#include "main/sceneResourceList.h"
#include "main/gameLoop.h"
#include "main/xc_decode.h"
#include "main/runtime.h"
#include "main/gameLoopRuntime.h"
#include "main/srs.h"
#include "main/xglCdReadQueue.h"
#include "main/poolBlock.h"

/* The second scratch buffer starts this many bytes after the base address held in gSceneScratchBase. */
#define SCENE_LIST_BUFFER_OFFSET 0x100

void *memset(void *s, int c, unsigned int n);

/* Zeroes the whole scene resource list record before a list is parsed into it. */
void sceneListClear(SceneResourceList *effectLists) {
    memset(effectLists, 0, sizeof(SceneResourceList));
}

/* The format string "%s %s". */
/* Scratch buffer of the script parser: the first word of a line at offset 0, its arguments further on. */
extern char gEffectScratchBuffer[];
char *gSceneScratchBase = gEffectScratchBuffer;
/* newlib sscanf (identified from its code: it wraps the line in a read-only string FILE and calls __svfscanf_r). */
s32 sscanf(const char *line, const char *format, ...);

/* A key table id is a table number (high halfword) plus an entry index (low halfword); xcKeyFindByName looks a
 * name up in the table with the given number. */
#define SCENE_KEY_TABLE(group, number) (((group) << 24) | ((number) << 16))
/* When either bit is set in the loop flags words, sceneListActLine remaps its key through resourceKeyReplace:
 * LOOP_SUBFLAG_ROLL_BYPASS in the high word and LOOP_FLAG_RANDOM_ROLL in the low word. */
#define SCENE_KEY_REMAP_FLAGS (((unsigned long long) LOOP_SUBFLAG_ROLL_BYPASS << 32) | LOOP_FLAG_RANDOM_ROLL)

/* One entry of the command table of the scene resource list: a command name and the routine that parses its line. */
typedef struct SceneCommandEntry {
    const char *name;
    void (*handler)(SceneResourceList *effectLists, char *text);
} SceneCommandEntry;
void sceneListMapLine(SceneResourceList *effectLists, char *line);
void sceneListActLine(SceneResourceList *table, char *line);
void sceneListEneLine(SceneResourceList *effectLists, char *line);
void sceneListMdlLine(SceneResourceList *table, char *line);
void sceneListMotLine(SceneResourceList *effectLists, char *line);
void sceneListEffectLine(SceneResourceList *effectLists, char *line);
void sceneListEventLine(SceneResourceList *effectLists, char *line);
void sceneListMapseLine(SceneResourceList *effectLists, char *line);

/* The first five command names are the strings at 0x00550A80..0x00550AA0 of the neighbouring unit. */
extern char gEffectCommandNameMapText[];
extern char gEffectCommandNameActText[];
extern char gEffectCommandNameEneText[];
extern char gEffectCommandNameMdlText[];
extern char gEffectCommandNameMotText[];

/* The command table, ended by a null name. */
const SceneCommandEntry gSceneCommandTable[] = {
    { gEffectCommandNameMapText, sceneListMapLine },
    { gEffectCommandNameActText, sceneListActLine },
    { gEffectCommandNameEneText, sceneListEneLine },
    { gEffectCommandNameMdlText, sceneListMdlLine },
    { gEffectCommandNameMotText, sceneListMotLine },
    { "effect", sceneListEffectLine },
    { "event", sceneListEventLine },
    { "mapse", sceneListMapseLine },
    { 0, 0 }
};

const s8 gSceneModeChars[] = "TDBERMG";

/* Parses a scene resource list (cf\NNNN.t, not an effect script): clears the lists, then splits text into lines (CR, LF or NUL terminated),
 * skipping empty lines and '#' comments, until a line starting with '$'. The first word of each line is read into
 * the scratch buffer and looked up in the command table; the matching handler gets the whole line. */
s32 sceneListParse(SceneResourceList *effectLists, s32 key, char *text) {
    char *cursor;
    const SceneCommandEntry *entry;

    memset(effectLists, 0, sizeof(SceneResourceList));
    effectLists->listKey = key;
    cursor = text;
    for (;;) {
        /* kept: the terminator store stays inside the loop; after it, GCC peels the first scan iteration. */
        for (;; cursor++) {
            if (*cursor == '\r' || *cursor == '\n' || *cursor == '\0') {
                *cursor = '\0';
                break;
            }
        }
        cursor++;
        if (*text == '\0' || *text == '#') {
            text = cursor;
            continue;
        }
        if (*text == '$') {
            break;
        }
        sscanf(text, "%s", gSceneScratchBase);
        for (entry = gSceneCommandTable; entry->name != 0; entry++) {
            if (strcmp(gSceneScratchBase, entry->name) == 0) {
                if (entry->handler != 0) {
                    entry->handler(effectLists, text);
                }
                break;
            }
        }
        text = cursor;
    }
    return 1;
}

/* "%s %c %s", the line shape of the mode line and of the effect kind line. */
/* The seven mode characters; a digit '0'..'6' gives the mode index directly. */
extern const s8 gSceneModeChars[];
#define SCENE_MODE_COUNT 7
/* The scratch buffer as the map line and the mapse line use it. */
typedef struct SceneScratchLine {
    char word[0x200];           /* 0x000: the first word of the line */
    char recordName[0x300];     /* 0x200 */
    s32 index;                  /* 0x500: the parsed mode or kind index, -1 when unknown */
} SceneScratchLine;

/* Parses a map line ("map <mode> <map name>"): stores the scene kind (0 when the character is unknown) and looks the
 * map name up in key table 1. */
void sceneListMapLine(SceneResourceList *effectLists, char *line) {
    u8 modeChar;
    char **scratchSlot;
    char *scratch;
    s32 i;

    /* kept: the base is re-read through scratchSlot; a direct read reloads it. */
    scratchSlot = &gSceneScratchBase;
    scratch = *scratchSlot;
    ((SceneScratchLine *) scratch)->index = -1;
    sscanf(line, "%s %c %s", scratch, &modeChar, ((SceneScratchLine *) scratch)->recordName);
    if ((u32)(modeChar - '0') < SCENE_MODE_COUNT) {
        ((SceneScratchLine *) *scratchSlot)->index = (s8)modeChar - '0';
    } else {
        for (i = 0; i < SCENE_MODE_COUNT; i++) {
            /* kept: a fresh copy of the character per iteration; the loop sign-extends it again. */
            u8 ch = modeChar;

            if ((s8)ch == gSceneModeChars[i]) {
                ((SceneScratchLine *) *scratchSlot)->index = i;
                break;
            }
        }
    }
    scratch = *scratchSlot;
    if (((SceneScratchLine *) scratch)->index < 0) {
        ((SceneScratchLine *) scratch)->index = 0;
    }
    effectLists->sceneKind = ((SceneScratchLine *) *scratchSlot)->index;
    effectLists->mapKey = xcKeyFindByName(((SceneScratchLine *) scratch)->recordName, SCENE_KEY_TABLE(1, 0));
}

char *nameMapLookup(char *name);

/* Adds a key to pairKeysA/pairKeysB of a SceneResourceList after nine lookups (the first nonzero wins),
   then to pairKeysB[count - 1] from one more lookup on the resolved buffer. */
void sceneListActLine(SceneResourceList *table, char *line) {
    char *buffer;
    s32 matchId;

    sscanf(line, "%s %s", gSceneScratchBase, gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    buffer = gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET;
    if (table->pairCount >= SCENE_LIST_PAIR_MAX) {
        return;
    }
    if ((matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 0))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 1))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 2))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 3))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 4))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 5))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 6))) == 0 &&
        (matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 7))) == 0) {
        matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(2, 8));
    }
    /* kept: both flag words as one 64-bit load; a union member in GameLoopBlock changes the alias sets of tu065.c and tu066.c. */
    if (*(unsigned long long *) &GAME_LOOP_BLOCK->loopFlags & SCENE_KEY_REMAP_FLAGS) {
        matchId = resourceKeyReplace(matchId);
        buffer = (char *)xcKeyRecordName(matchId);
    }
    if (matchId == 0) {
        return;
    }
    table->pairKeysA[table->pairCount] = matchId;
    table->pairKeysB[table->pairCount++] = 0;
    buffer = nameMapLookup(buffer);
    if (buffer == 0) {
        return;
    }
    matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(3, 0));
    if (matchId == 0) {
        matchId = xcKeyFindByName(buffer, SCENE_KEY_TABLE(3, 1));
    }
    if (matchId == 0) {
        return;
    }
    table->pairKeysB[table->pairCount - 1] = matchId;
}


/* Appends one (key, B, C) triple to the effect table, then resolves the follow-up keys of key tables 3/0
 * and 3/1. */
void sceneListEneLine(SceneResourceList *effectLists, char *line) {
    s32 key;
    char *buffer;

    sscanf(line, "%s %s", gSceneScratchBase, gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    if (effectLists->tripleCount >= SCENE_LIST_TRIPLE_MAX) {
        return;
    }
    key = 0;
    if (strcasecmp(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, "NULL") != 0) {
        key = xcKeyFindByName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, SCENE_KEY_TABLE(2, 5));
        if (key == 0) {
            return;
        }
    }
    effectLists->tripleKeysA[effectLists->tripleCount] = key;
    effectLists->tripleKeysB[effectLists->tripleCount] = 0;
    effectLists->tripleKeysC[effectLists->tripleCount++] = 0;
    if (key == 0) {
        return;
    }
    buffer = nameMapLookup(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    if (buffer == 0) {
        return;
    }
    key = xcKeyFindByName(buffer, SCENE_KEY_TABLE(3, 0));
    if (key == 0) {
        return;
    }
    effectLists->tripleKeysB[effectLists->tripleCount - 1] = key;
    buffer = nameMapLookup(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    if (buffer == 0) {
        return;
    }
    key = xcKeyFindByName(buffer, SCENE_KEY_TABLE(3, 1));
    if (key == 0) {
        return;
    }
    effectLists->tripleKeysC[effectLists->tripleCount - 1] = key;
}

/* Appends to listKeysA the first match of the line's second word in key tables 2/4, 2/8 or 2/0xB. */
void sceneListMdlLine(SceneResourceList *table, char *line) {
    s32 matchId;

    sscanf(line, "%s %s", gSceneScratchBase, gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    if (table->listCountA < SCENE_LIST_KEY_MAX) {
        if ((matchId = xcKeyFindByName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, SCENE_KEY_TABLE(2, 4))) != 0 ||
            (matchId = xcKeyFindByName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, SCENE_KEY_TABLE(2, 8))) != 0 ||
            (matchId = xcKeyFindByName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, SCENE_KEY_TABLE(2, 0xB))) != 0) {
            table->listKeysA[table->listCountA++] = matchId;
        }
    }
}

/* Appends to matchIds the first match of the line's second word in key tables 3/0 or 3/1. */
void sceneListMotLine(SceneResourceList *effectLists, char *line) {
    s32 matchId;

    sscanf(line, "%s %s", gSceneScratchBase, gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    if (effectLists->matchIdCount < SCENE_LIST_KEY_MAX &&
        ((matchId = xcKeyFindByName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, SCENE_KEY_TABLE(3, 0))) != 0 ||
         (matchId = xcKeyFindByName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, SCENE_KEY_TABLE(3, 1))) != 0)) {
        effectLists->matchIds[effectLists->matchIdCount++] = matchId;
    }
}

s32 srsParseEffectFileName(void *dest);

/* Parses an effect line: appends the effect file index srsParseEffectFileName gives for the line's second word to
 * effectIndexes. */
void sceneListEffectLine(SceneResourceList *effectLists, char *line) {
    s32 effectIndex;

    sscanf(line, "%s %s", gSceneScratchBase, gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    if (effectLists->effectIndexCount < SCENE_LIST_KEY_MAX) {
        effectIndex = srsParseEffectFileName(gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
        effectLists->effectIndexes[effectLists->effectIndexCount++] = effectIndex;
    }
}

/* strncpy (identified from its code). */
char *strncpy(char *destination, const char *source, s32 count);

/* Parses an event line: copies the event name of the place into record 0; nothing happens once a record is counted. */
void sceneListEventLine(SceneResourceList *effectLists, char *line) {
    s32 recordCount;

    sscanf(line, "%s %s", gSceneScratchBase, gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET);
    recordCount = effectLists->effectRecordCount;
    if (recordCount <= 0) {
        strncpy((char *)&effectLists->effectRecords[recordCount],
                      gSceneScratchBase + SCENE_LIST_BUFFER_OFFSET, sizeof(SceneListRecordHead));
        effectLists->effectRecords[effectLists->effectRecordCount++].nameTerminator = 0;
    }
}

/* The kind characters, indexed by the kind read (its index goes to SceneScratchLine.index). */
s8 gEffectKindChars[2] = { 'C', 'L' }; /* "CL" */

#define SCENE_KIND_COUNT 2

/* Parses a mapse line ("mapse <C or L> <name>"): copies the sound bank list name into effectLists->effectRecords[kind + 1]. */
void sceneListMapseLine(SceneResourceList *effectLists, char *line) {
    s8 kindChar;
    char **scratchSlot;
    char *scratch;
    s32 i;
    s32 kind;

    /* kept: the base is re-read through scratchSlot; a direct read reloads it at the loop exit. */
    scratchSlot = &gSceneScratchBase;
    scratch = *scratchSlot;
    ((SceneScratchLine *) scratch)->index = -1;
    sscanf(line, "%s %c %s", scratch, &kindChar, ((SceneScratchLine *) scratch)->recordName);
    for (i = 0; i < SCENE_KIND_COUNT; i++) {
        if (kindChar == gEffectKindChars[i]) {
            ((SceneScratchLine *) *scratchSlot)->index = i;
            break;
        }
    }
    scratch = *scratchSlot;
    kind = ((SceneScratchLine *) scratch)->index;
    if (kind >= 0) {
        strncpy((char *)&effectLists->effectRecords[kind + 1], ((SceneScratchLine *) scratch)->recordName,
                      sizeof(SceneListRecordHead));
        effectLists->effectRecords[((SceneScratchLine *) gSceneScratchBase)->index + 1].nameTerminator = 0;
    }
}


typedef unsigned char u8;
typedef int s32;
typedef unsigned int u32;

s32 srsStartResourceLoad(s32, s32);

s32 sceneListQueueKeyRead(s32 key);
s32 sceneListQueueReplaceRead(s32 key, s32 value);
s32 sceneListQueueEffectParamRead(s32 commandParam);
s32 sceneListQueueEffectRead(SceneResourceList *table);
void sceneListEffectParamReadDone(CdFileRequest *fileRequest);
void sceneListEffectReadDone(CdFileRequest *fileRequest);

/* Command key bases (0xCF04xxxx); the tag words stored in field 1 of a pool block are in include/main/poolBlock.h. */
#define CMD_KEY_TRIPLE_A 0xCF040000
#define CMD_KEY_TRIPLE_C 0xCF040100
#define CMD_KEY_TRIPLE_B 0xCF040200
#define SRS_EFFECT_KEY_MAP_FILE 0x30000000

/* Submits every model, enemy and motion key of the list to the pool loader (it loads the resources of the place);
 * returns nonzero when all submissions succeeded. */
s32 sceneListSubmitKeys(SceneResourceList *table) {
    s32 failures = 0;
    s32 i;

    for (i = 0; i < table->pairCount; i++) {
        if (sceneListQueueKeyRead(table->pairKeysA[i]) == 0) {
            failures++;
        }
        if (sceneListQueueKeyRead(table->pairKeysB[i]) == 0) {
            failures++;
        }
    }
    if (table->sceneKind < 3) {
        if (table->sceneKind != 0) {
            for (i = 0; i < table->tripleCount; i++) {
                if (table->tripleKeysA[i] != 0) {
                    if (sceneListQueueReplaceRead(i + CMD_KEY_TRIPLE_A, table->tripleKeysA[i]) == 0) {
                        failures++;
                    }
                    if (sceneListQueueReplaceRead(i + CMD_KEY_TRIPLE_B, table->tripleKeysB[i]) == 0) {
                        failures++;
                    }
                    if (sceneListQueueReplaceRead(i + CMD_KEY_TRIPLE_C, table->tripleKeysC[i]) == 0) {
                        failures++;
                    }
                }
            }
        }
    }
    for (i = 0; i < table->listCountA; i++) {
        if (sceneListQueueKeyRead(table->listKeysA[i]) == 0) {
            failures++;
        }
    }
    for (i = 0; i < table->matchIdCount; i++) {
        if (sceneListQueueKeyRead(table->matchIds[i]) == 0) {
            failures++;
        }
    }
    if (sceneListQueueEffectRead(table) != 0) {
        return failures == 0;
    }
    for (i = 0; i < table->effectIndexCount; i++) {
        if (sceneListQueueEffectParamRead(table->effectIndexes[i]) == 0) {
            failures++;
        }
    }
    return failures == 0;
}

/* Submits a type-0 command for the given key unless it is already pending; returns 0 only if no command handle was obtained. */
s32 sceneListQueueKeyRead(s32 key) {
    XcLoadCommand command;
    void *commandHandle;

    if (key == 0) {
        return 1;
    }
    if (xglCdReadQueueContains(0, key) != 0) {
        return 1;
    }
    if (poolBlockFindByTag(0, 0, key, -1) != 0) {
        return 1;
    }
    xcBlockClear(&command);
    command.channel = 0;
    command.key = key;
    commandHandle = xcLoadToPool(&command);
    if (commandHandle == 0) {
        return 0;
    }
    poolBlockTagWordSet(commandHandle, 1, POOL_TAG_COMMAND_SUBMIT);
    return 1;
}

/* Submits a command that replaces the pending entry of one key with a new value; returns nonzero on success. */
s32 sceneListQueueReplaceRead(s32 key, s32 replacementKey) {
    XcLoadCommand command;
    void *pendingBlock;
    s32 submitted;

    if (replacementKey == 0) {
        return 1;
    }
    if (xglCdReadQueueContains(0, replacementKey) != 0) {
        return 1;
    }
    pendingBlock = poolBlockFindByTag(0, 1, key, -1);
    if (pendingBlock != 0) {
        if (poolBlockTagWordGet(pendingBlock, 0) == replacementKey) {
            return 1;
        }
    } else if (poolBlockFindByTag(0, 0, replacementKey, -1) != 0) {
        return 1;
    }
    xcBlockClear(&command);
    command.channel = 0;
    command.key = replacementKey;
    pendingBlock = poolBlockFindByTag(0, 1, key, -1);
    if (pendingBlock == 0) {
        pendingBlock = xcLoadToPool(&command);
        if (pendingBlock != 0) {
            poolBlockTagWordSet(pendingBlock, 1, POOL_TAG_COMMAND_REPLACE);
        }
        submitted = pendingBlock != 0;
    } else {
        command.buffer = pendingBlock;
        command.flags = 1;
        submitted = xcLoadFile(&command);
        if (submitted != 0) {
            poolBlockTagWordSet(pendingBlock, 0, replacementKey);
        }
    }
    return submitted != 0;
}

/* Queues the disc read of an effect parameter file into the resource pool, completing through sceneListEffectParamReadDone. */
s32 sceneListQueueEffectParamRead(s32 commandParam) {
    CdFileRequest fileRequest;

    const char *effectPath = (const char *)srsEffectPrepare(commandParam);
    xglCdFileRequestClear(&fileRequest);
    fileRequest.path = effectPath;
    fileRequest.callbackParam = commandParam;
    fileRequest.callback = (void (*)(void *))sceneListEffectParamReadDone;
    fileRequest.channel = 0;
    return xglCdReadRecordAllocate(&fileRequest) != 0;
}

/* Completion of the effect parameter read queued by sceneListQueueEffectParamRead: starts the resource load of the file buffer, tags it
   POOL_TAG_EFFECT_PARAM and stores the fileRequest's callback parameter in tag word 2. */
void sceneListEffectParamReadDone(CdFileRequest *fileRequest) {
    srsStartResourceLoad((s32) fileRequest->fileBuffer, 0);
    poolBlockTagWordSet(fileRequest->fileBuffer, 1, POOL_TAG_EFFECT_PARAM);
    poolBlockTagWordSet(fileRequest->fileBuffer, 2, fileRequest->callbackParam);
}

/* Queues the disc read of the effect file of the list into the resource pool, completing through sceneListEffectReadDone. */
s32 sceneListQueueEffectRead(SceneResourceList *table) {
    CdFileRequest fileRequest;

    const char *effectPath = (const char *)srsEffectPrepare(table->listKey | SRS_EFFECT_KEY_MAP_FILE);
    xglCdFileRequestClear(&fileRequest);
    fileRequest.path = effectPath;
    fileRequest.callback = (void (*)(void *))sceneListEffectReadDone;
    fileRequest.channel = 0;
    return xglCdReadRecordAllocate(&fileRequest) != 0;
}

/* Completion of the effect read queued by sceneListQueueEffectRead: starts the resource load of the file buffer and tags it
   POOL_TAG_EFFECT. */
void sceneListEffectReadDone(CdFileRequest *fileRequest) {
    srsStartResourceLoad((s32) fileRequest->fileBuffer, 0);
    poolBlockTagWordSet(fileRequest->fileBuffer, 1, POOL_TAG_EFFECT);
}
