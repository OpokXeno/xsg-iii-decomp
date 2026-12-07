#include "common.h"
#include "main/tu176.h"
#include "main/tu173.h"
#include "main/tu172.h"
#include "main/tu160.h"
#include "main/tu162.h"
#include "main/tu169.h"
#include "main/tu177.h"
#include "ov02/battle_unit_slots.h"
#include "ov02/calc.h"
#include "main/tu185.h"
#include "ov02/battle_data_records.h"
#include "main/tu060.h"
#include "main/runtime.h"
#include "main/tu174.h"
#include "main/tu183.h"
#include "main/tu175.h"
#include "main/tu158.h"
#include "main/tu188.h"
#include "main/tu190.h"

void fontDrawRotatedSpriteU232(ScreenPoint *pos, s32 cornerIndex, s32 offsetX, s32 offsetY);

/* The PagedTable entries of this screen hold ids (message ids, item ids, character ids and kinds), not pointers:
   they are stored with (void *) and read back with (s32). */

/* The shop table read from mnu\shop\NN.shp into gSeMenuBlock (0x214 bytes). */
typedef struct SeTableBlock {
    u8 entries[0x200]; /* +0x000: the item ids of every list */
    u8 counts[8];      /* +0x200: item count of each list (by bit row) */
    u8 offsets[8];     /* +0x208: first entry of each list */
    u8 tailA;
    u8 tailB;
    u16 tailC;
} SeTableBlock;

u8 D_00550BE0 = 0;
u8 gSeVoiceCallbackFlag = 0;

/* Clears a SeTableBlock's counts, offsets and tail bytes and D_00550BE0. The loop runs nine times, so index 8
   also clears offsets[0] (from counts) and tailA (from offsets). */
void seMenuBlockClear(SeTableBlock *cellBlock) {
    s32 cellIndex;

    for (cellIndex = 0; cellIndex < 9; cellIndex++) {
        cellBlock->counts[cellIndex] = 0;
        cellBlock->offsets[cellIndex] = 0;
    }
    cellBlock->tailA = 0;
    cellBlock->tailC = 0;
    cellBlock->tailB = 0;
    D_00550BE0 = 0;
}

typedef struct SeVoiceTailBlock {
    const char *title; /* 0x00: messageTextGet(84) */
    u8 unk04[0x8];
    u8 unk0C;
    u8 unk0D;
    u8 unk0E;
    u8 unk0F;
    u16 unk10;
    u16 unk12;
    u16 unk14;
    u16 unk16;
    u8 unk18[0x8];
    SteppedValue stepValue0; /* 0x20 */
    SteppedValue stepValue1; /* 0x24 */
    SteppedValue stepValue2; /* 0x28 */
    McGauge prompt;
} SeVoiceTailBlock;

typedef union BitRows {
    u64 words[27];
    u8 rows[9][24];
} BitRows;

/* The voice screen state at gSeVoiceState (0x9D0 bytes). */
typedef struct SeVoiceState {
    DecodeBlock shardBlock;    /* +0x000: the shard field (shardFieldInit, shardFieldUpdate) */
    PagedTable commandMenu;    /* +0x340: the top menu, entries are message ids (100..107, 118) */
    PagedTable voiceKind;      /* +0x37C */
    PagedTable voiceTable;     /* +0x3B8 */
    PagedTable characterTable; /* +0x3F4: entries are character ids */
    SeVoiceTailBlock unk430; /* +0x430 */
    BattleStats savedStats;    /* +0x468: the stats equipPageDrawPanel compares against */
    SaveLoadPage equipPage;    /* +0x550: the equip panel's page (equipPageDrawPanel) */
    u8 unmodeled_600[0x664 - 0x600];
    SaveLoadMessageDraw messageDraw; /* +0x664 */
    u8 collectedIds[0x100];          /* +0x668 */
    char cdPath[0x80];               /* +0x768 */
    char sheetText[0x100];           /* +0x7E8 */
    BitRows bitRows;                 /* +0x8E8 */
    u8 scene;                        /* +0x9C0 */
    u8 unk9C1;
    s8 voiceFlags;  /* +0x9C2 */
    u8 bitRowIndex; /* +0x9C3 */
    u8 stateFlag;   /* +0x9C4 */
    u8 matchCount;  /* +0x9C5 */
    u8 unk9C6[2];
    u16 unk9C8;
    u8 equipPairOpen; /* +0x9CA */
    u8 unmodeled_9CB[0x9D0 - 0x9CB];
} SeVoiceState;

static SeVoiceState *gSeVoiceState;

ItemData *seVoiceLookupSlot(void) {
    s32 resolvedSlot;
    s32 currentVoiceSlot;
    ItemData *voiceSlot;
    ItemData *keyedVoiceSlot;
    s32 voiceKindEntry;
    s32 lookupKey;

    voiceSlot = 0;
    if (gSeVoiceState->voiceTable.filledEntryCount != 0) {
        currentVoiceSlot = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceTable);
        if ((gSeVoiceState->voiceKind.filledEntryCount != 0) && (gSeVoiceState->voiceFlags & 2)) {
            voiceKindEntry = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind);
            resolvedSlot = slotKindResolve(voiceKindEntry);
            lookupKey = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceTable);
            keyedVoiceSlot = itemDataGet(resolvedSlot, lookupKey);
        } else {
            /* The original calls battleSlotGet itself (itemDataGet(0, ...) adds a call); its CombatCommand is
               ItemData's category 0 member. */
            keyedVoiceSlot = (ItemData *) battleSlotGet(currentVoiceSlot);
        }
        voiceSlot = keyedVoiceSlot;
    }
    return voiceSlot;
}

/* Moves the characterTable cursor one entry per step until it stands on one of the five entries 8..12; returns
   whether it does. */
s32 seVoiceKindCursorSeek(s32 stepBackward) {
    s32 relativeKind;

    relativeKind = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->characterTable) - 8;
    while (relativeKind >= 0 && relativeKind < 5) {
        if (stepBackward != 0) {
            pagedTableMoveCursor(&gSeVoiceState->characterTable, -1);
        } else {
            pagedTableMoveCursor(&gSeVoiceState->characterTable, 1);
        }
        relativeKind = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->characterTable) - 8;
    }
    return relativeKind >= 0 && relativeKind < 5;
}

/* Sets flag 0x100 on every characterTable entry whose kind is one of 8..12. */
void seVoiceKindMarkEntries(void) {
    s32 entryIndex;
    s32 entryCount;
    s32 relativeKind;

    entryCount = gSeVoiceState->characterTable.filledEntryCount;
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        relativeKind = (s32) pagedTableGetEntryAt(&gSeVoiceState->characterTable, entryIndex) - 8;
        if (relativeKind >= 0 && relativeKind < 5) {
            PagedTable *kindTable = &gSeVoiceState->characterTable;

            if (kindTable->capacity != 0) {
                kindTable->entryKeys[entryIndex].flags |= 0x100;
            }
        }
    }
}

/* Returns 1 when bit `bit` of bit row `row` of gSeVoiceState is clear. */
s32 seVoiceBitIsClear(s32 row, s32 bit) {
    s32 byteIndex;

    byteIndex = bit >> 3;
    bit = 1 << (bit & 7);
    return !(gSeVoiceState->bitRows.rows[row][byteIndex] & bit);
}

extern BitRows gSeVoiceBitRowTemplate;

/* Sets bit `bit` of row `row` in the template bit rows gSeVoiceBitRowTemplate. */
void seVoiceTemplateBitSet(s32 row, s32 bit) {
    s32 byteIndex;

    byteIndex = bit >> 3;
    bit = 1 << (bit & 7);
    gSeVoiceBitRowTemplate.rows[row][byteIndex] |= bit;
}

static s32 func_00237CB0(s32 flag, s32 key) {
    if (flag == 0 && key == 56) {
        return 10;
    }
    return 99;
}

void *memPoolAlloc(s32 size);
int inventoryMoneyAdd(int amount);
void completionBlockClear(void);
void bufferPointersRewind(void);
s32 xglCdReadFile(void *dst, void *aux, s32 a, s32 b);
s32 xglCdServiceIfPending();
void scratchpadSendCmd23Mode1(void *command);
void scratchpadSendCmd23Mode0(void *command);
void slotSetupMode0(s32 x, s32 y, void *slot);
u8 *stateBlockGet(void);
void pxySetColorScale(void *scale);
void pxyEnableFlag8(void);
void movieStepIfActive(void);
void XenoActorDisp(void);
void statusBlockFrameUpdate(void);
void seVoiceSceneEnter(s32 scene);
void xglPadSetRepeat(s32 port, s32 mask, s32 delay, s32 interval);

typedef struct CdPath {
    char text[18];
} CdPath;

typedef struct CdCommand {
    u8 head[16];
    s32 tail;
} CdCommand;

typedef struct GameLoopRuntime {
    s32 flags;
    u8 unk004[0x170];
    u8 unk174[4];
} GameLoopRuntime;

static SeTableBlock *gSeMenuBlock;
extern const CdPath gSeVoiceCdFilePath;
extern const CdCommand gSeVoiceCdCommand;
extern GameLoopRuntime gGameLoopRuntimeStorage;

static inline void voiceTableMarkKey(PagedTable *table, s32 index) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags |= 0x200;
    }
}

static inline void voiceTableSetFlags(PagedTable *table) {
    table->flags |= 0x48;
    table->altPageSize |= 0x100;
}

void *memset(void *destination, int value, unsigned int count);

/* Allocates and fills the voice screen state gSeVoiceState and its 0x214-byte cell block; `mode` != 0 first reads the CD file. */
s32 seVoiceScreenInit(s32 playMode) {
    s32 hasDefaultEntry;
    CdPath cdFilePath;
    CdCommand cdCommand;

    inventoryMoneyAdd(0);
    completionBlockClear();
    pagedTablePoolInit();
    bufferPointersRewind();
    gSeVoiceState = memPoolAlloc(0x9D0);
    memset(gSeVoiceState, 0, 0x9D0);
    gSeMenuBlock = memPoolAlloc(0x214);
    memset(gSeMenuBlock, 0, 0x214);
    seMenuBlockClear(gSeMenuBlock);
    if (playMode != 0) {
        cdFilePath = gSeVoiceCdFilePath;
        sprintf(gSeVoiceState->cdPath, cdFilePath.text, playMode);
        xglCdReadFile(gSeVoiceState->cdPath, gSeMenuBlock, 1, 0);
        cdCommand = gSeVoiceCdCommand;
        scratchpadSendCmd23Mode1(&cdCommand);
        while (xglCdServiceIfPending() != 0) {
            if (gGameLoopRuntimeStorage.flags & 0x40) {
                slotSetupMode0(0xA0, 0x22, gGameLoopRuntimeStorage.unk174);
            }
            pxySetColorScale(stateBlockGet() + 0x850);
            pxyEnableFlag8();
            movieStepIfActive();
            XenoActorDisp();
            statusBlockFrameUpdate();
        }
        scratchpadSendCmd23Mode0(&cdCommand);
    }
    gSeVoiceState->bitRows = gSeVoiceBitRowTemplate;
    shardFieldInit(&gSeVoiceState->shardBlock);
    mcModuleReset();
    sheetStateReset();
    pagedTableInit(&gSeVoiceState->commandMenu, 10);
    pagedTableSetPageSizes(&gSeVoiceState->commandMenu, 10, 0);
    hasDefaultEntry = 0;
    if (gSeMenuBlock->counts[0] != 0) {
        pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 100, 5);
        hasDefaultEntry = 1;
    }
    if (gSeMenuBlock->tailA != 0) {
        pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 101, 5);
        hasDefaultEntry = 0;
    }
    if (gSeMenuBlock->tailB != 0) {
        pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 102, 5);
        hasDefaultEntry = 0;
    }
    if (gSeVoiceState->commandMenu.filledEntryCount != 0) {
        voiceTableMarkKey(&gSeVoiceState->commandMenu, gSeVoiceState->commandMenu.filledEntryCount - 1);
    }
    if (hasDefaultEntry == 0) {
        pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 103, 5);
        pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 104, 5);
        if (battleRosterEntryIdCountGet(1) != 0) {
            pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 105, 5);
        }
        if (gSeVoiceState->commandMenu.filledEntryCount != 0) {
            voiceTableMarkKey(&gSeVoiceState->commandMenu, gSeVoiceState->commandMenu.filledEntryCount - 1);
        }
        pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 106, 5);
        if (battleRosterEntryIdCountGet(1) != 0) {
            pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 118, 5);
        }
    }
    pagedTableAppend(&gSeVoiceState->commandMenu, (void *) 107, 5);
    pagedTableSetTextBox(&gSeVoiceState->commandMenu, 0, 219, 25);
    voiceTableSetFlags(&gSeVoiceState->commandMenu);
    pagedTableInit(&gSeVoiceState->voiceTable, 512);
    pagedTableInit(&gSeVoiceState->characterTable, 10);
    pagedTableInit(&gSeVoiceState->voiceKind, 8);
    sheetSetIndex(messageTextGet(108));
    mcStateSetupRequest(7, 0);
    gSeVoiceState->unk9C8 = 48;
    seVoiceSceneEnter(0);
    gSeVoiceState->scene = 0;
    gSeVoiceState->voiceFlags = 0;
    setSteppedValue(&gSeVoiceState->unk430.stepValue0, 128, 128);
    setSteppedValue(&gSeVoiceState->unk430.stepValue1, 0, 0);
    gSeVoiceState->unk430.unk10 = 0x70F8;
    gSeVoiceState->unk430.unk12 = 0x74E8;
    gSeVoiceState->unk430.unk14 = 0x9E0;
    gSeVoiceState->unk430.unk16 = 0x4F0;
    gSeVoiceState->unk430.unk0C = 1;
    gSeVoiceState->unk430.unk0D = 10;
    gSeVoiceState->unk430.title = messageTextGet(84);
    gSeVoiceState->unk430.unk0E = 6;
    pagedTableInit(&gSeVoiceState->equipPage.lists[0].table, 6);
    pagedTableInit(&gSeVoiceState->equipPage.lists[1].table, 256);
    gSeVoiceCallbackFlag = 0;
    xglPadSetRepeat(0, 0xF000, 300, 3);
    return 1;
}

s32 xglPadSetDefaults();
s32 memPoolFree(void *);

/* Waits until the CD service is idle, releases the state block gSeVoiceState and clears the pointer. */
void cdStateDestroy(void) {
    xglPadSetDefaults();
    while (xglCdServiceIfPending() != 0) {
        statusBlockFrameUpdate();
    }
    xcBlockFlagsReset(&gSeVoiceState->shardBlock);
    memPoolFree(gSeVoiceState);
    gSeVoiceState = 0;
}

void seVoiceStartDefault(unsigned int handle);

/* Selected equipment slot of the equip page: its list cursor, plus 5 when roster is 1. */
#define equipPageSlot(page) ((page)->lists[0].table.cursor + ((page)->roster ? 5 : 0))

static inline void sheetClear(PagedTable *table) {
    table->flags &= ~PAGED_TABLE_CURSOR_UNLIT;
}

static inline void sheetSet(PagedTable *table) {
    table->flags |= PAGED_TABLE_CURSOR_UNLIT;
}

const CdPath gSeVoiceCdFilePath = { "mnu\\shop\\%02d.shp" };

const CdCommand gSeVoiceCdCommand = { { 0x0a }, 0x80 };

/* Sets equipPage.step (moving the old step to previousStep) and runs that step's setup. */
void seVoiceUnitSetMode(s32 unitMode) {
    SaveLoadPage *page;
    s32 i;
    s32 count;
    s32 phase;

    page = &gSeVoiceState->equipPage;
    if (page->step != unitMode) {
        page->previousStep = page->step;
        page->step = unitMode;
    }
    gSeVoiceState->messageDraw = 0;
    switch (unitMode) {
    case 2:
    case 5:
    case 6:
    case 9:
    case 10:
    case 11:
    default:
        mcStateSetupRequest(7, 0);
        page->roster = (u8) gSeVoiceState->voiceFlags >> 2;
        setSteppedTarget(&gSeVoiceState->unk430.stepValue2, 0x80);
        sheetClear(&gSeVoiceState->characterTable);
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->alpha, 0);
        page->lists[1].mode = 0;
        page->lists[0].mode = 0;
        break;
    case 3:
        mcStateSetupRequest(15, 0);
        setSteppedTarget(&gSeVoiceState->unk430.stepValue2, 0);
        sheetSet(&gSeVoiceState->characterTable);
        if (page->lists[0].mode != 2) {
            count = page->roster ? 6 : 5;
            pagedTableSetPageSizes(&page->lists[0].table, count, 0);
            for (i = 0; i < count; i++) {
                pagedTableAppend(&page->lists[0].table, (void *) i, 2);
            }
            pagedTableSetTextBox(&page->lists[0].table, 0, 0xE0, 0x2F);
        }
        page->lists[0].mode = 2;
        page->lists[0].table.altPageSize &= ~0x88;
        setSteppedTarget(&page->lists[0].fade, 0x80);
        setSteppedTarget(&page->lists[1].fade, 0);
        setSteppedTarget(&page->alpha, 0x80);
        page->selectedEntry = 0;
        phase = equipPageSlot(page);
        if (phase >= 2 && phase <= 4) {
            mcStateSetupRequest(15, messageTextGet(0x21));
            return;
        }
        mcStateSetupRequest(15, 0);
        return;
    case 4:
        pagedTableSetPageSizes(&page->lists[1].table, 10, 0x20);
        equipMenuTableFill(&page->lists[1].table,
                           (s32) pagedTableGetCurrentEntry(&gSeVoiceState->characterTable),
                           gSeVoiceState->collectedIds, equipPageSlot(page));
        tiSheetCopyFields(&page->sheet, &page->lists[1].table);
        page->lists[0].table.altPageSize |= 0x88;
        page->lists[0].mode = 2;
        setSteppedTarget(&page->lists[0].fade, 0);
        setSteppedTarget(&page->lists[1].fade, 0x80);
        phase = equipPageSlot(page);
        mcStateSetupRequest(
            15, (page->selectedEntry == 0 && ((phase >= 2 && phase <= 4) || phase == 10))
                    ? messageTextGet(0x21)
                    : 0);
        page->sheet.originX = CELL_GS_X(0x110);
        page->sheet.originY = CELL_GS_Y(0x89);
        page->sheet.columns = 1;
        page->sheet.rows = 10;
        page->sheet.valueColumn = 2;
        page->sheet.valueColumnB = 2;
        if (page->roster) {
            if (page->lists[0].table.cursor == 4) {
                page->sheet.cellWidthA = 0x900;
                page->sheet.cellWidthB = 0x200;
                page->sheet.cellWidthC = 0x200;
                page->sheet.title = 0;
                page->sheet.messageText = messageTextGet(0xE3);
                page->sheet.textB = messageTextGet(0x53);
                page->lists[1].mode = 2;
                break;
            } else if (page->lists[0].table.cursor == 5) {
                page->sheet.cellWidthA = 0x900;
                page->sheet.cellWidthB = 0x200;
                page->sheet.cellWidthC = 0x200;
                page->sheet.title = 0;
                page->sheet.messageText = messageTextGet(0xEF);
                page->sheet.textB = messageTextGet(0x53);
                page->lists[1].mode = 3;
                break;
            }
        }
        page->sheet.cellWidthA = 0xB00;
        page->sheet.cellWidthB = 0x200;
        page->sheet.cellWidthC = 0;
        page->sheet.title = 0;
        page->sheet.messageText = messageTextGet(0x53);
        page->sheet.textB = 0;
        page->lists[1].mode = 1;
        break;
    case 7:
        mcStateSetupRequest(7, 0);
        gSeVoiceState->messageDraw = sceneShowMsgPairD7;
        break;
    case 8:
        phase = equipPageSlot(page);
        mcStateSetupRequest(7, 0);
        gSeVoiceState->messageDraw = (phase == 5) ? sceneShowMsgPairE7 : sceneShowMsgPairE5;
        break;
    case 12:
        mcStateSetupRequest(7, 0);
        gSeVoiceState->messageDraw = sceneShowMsgPairE8;
        seVoiceStartDefault(3);
        break;
    }
}

s32 statusHeaderIsReadyMode20(void);
s32 statusHeaderIsReadyMode40(void);

/* Per-frame voice unit update: steps its levels, reacts to the status header flags and advances the unit by its mode. */
void seVoiceUnitUpdate(void) {
    SeVoiceState *state = gSeVoiceState;
    SaveLoadPage *page = &state->equipPage;
    s32 stepDelta;
    s32 stepStarted = 0;
    s32 phase;
    s32 sheetMoved;
    s32 entryId;
    s32 valueBefore;

    if (page->lists[0].mode != 0) {
        pagedTableAnimateSlots(&page->lists[0].table);
    }
    if (page->lists[1].mode != 0) {
        pagedTableAnimateSlots(&page->lists[1].table);
    }
    stepValueTowardTarget(&page->lists[0].fade);
    stepValueTowardTarget(&page->lists[1].fade);
    stepValueTowardTarget(&page->alpha);
    if (page->step != 2 && page->step != 7 && page->step != 8) {
        if (getStatusHeader()->pressed & 0xC) {
            if (getStatusHeader()->pressed & 4) {
                stepStarted = 1;
                pagedTableMoveCursor(&gSeVoiceState->characterTable, -1);
                seVoiceStartDefault(1);
            }
            if (getStatusHeader()->pressed & 8) {
                stepStarted = 1;
                pagedTableMoveCursor(&gSeVoiceState->characterTable, 1);
                seVoiceStartDefault(1);
            }
            seVoiceKindCursorSeek(getStatusHeader()->pressed & 4);
        }
    }

    switch (page->step) {
    case 2:
    case 5:
    case 6:
    case 9:
    case 10:
    case 11:
    default:
        sheetMoved = pagedTableUpdate(&gSeVoiceState->characterTable, &stepDelta);
        pagedTableAnimateSlots(&gSeVoiceState->characterTable);
        sheetSetIndex(messageTextGet(page->roster + 0xF4));
        if (stepDelta != 0) {
            if (stepDelta > 0) {
                seVoiceStartDefault(2);
                seVoiceUnitSetMode(3);
            } else {
                seVoiceStartDefault(8);
                seVoiceSceneEnter(0);
            }
        } else if (statusHeaderIsReadyMode20() != 0) {
            seVoiceUnitSetMode(7);
            seVoiceStartDefault(3);
        } else if (sheetMoved != 0) {
            seVoiceStartDefault(1);
        }
        break;
    case 3:
        sheetMoved = pagedTableUpdate(&page->lists[0].table, &stepDelta);
        sheetSetIndex(messageTextGet(0xF2));
        if (sheetMoved != 0) {
            if (stepDelta == 0) {
                seVoiceStartDefault(1);
            }
            phase = equipPageSlot(page);
            if (page->selectedEntry != 0 && (phase < 2 || phase > 4)) {
                page->selectedEntry = 0;
            }
            if (page->selectedEntry == 0 && (phase >= 2 && phase <= 4)) {
                mcStateSetupRequest(15, messageTextGet(0x21));
            } else {
                mcStateSetupRequest(15, 0);
            }
        }
        phase = equipPageSlot(page);
        if (page->selectedEntry != 0) {
            if (phase < 2 || phase > 4) {
                page->selectedEntry = 0;
                mcStateSetupRequest(15, 0);
            }
        } else if (((getStatusHeader()->pressed & 0x80) != 0) && (phase >= 2 && phase <= 4)) {
            page->selectedEntry = 1;
            mcStateSetupRequest(15, 0);
            seVoiceStartDefault(6);
        }
        if (page->lists[1].fade.level == 0) {
            page->lists[0].table.altPageSize &= ~0x40;
        }
        if (stepDelta != 0) {
            if (stepDelta > 0) {
                page->selectedEntry = 0;
                seVoiceUnitSetMode(4);
                page->lists[0].table.altPageSize &= ~0x40;
                seVoiceStartDefault(2);
            } else {
                if (page->selectedEntry != 0) {
                    page->selectedEntry = 0;
                    mcStateSetupRequest(15, messageTextGet(0x21));
                } else {
                    seVoiceUnitSetMode(2);
                    page->lists[0].table.altPageSize &= ~0x40;
                }
                seVoiceStartDefault(8);
            }
        }
        break;
    case 4:
        phase = equipPageSlot(page);
        if (phase == 10) {
            sheetSetIndex(messageTextGet(0xE6));
        } else {
            movieStartPlayback(gSeVoiceState->sheetText, phase);
        }
        if (pagedTableUpdate(&page->lists[1].table, &stepDelta) != 0 && stepDelta == 0) {
            seVoiceStartDefault(1);
        }
        if (stepStarted != 0) {
            equipMenuTableFill(&page->lists[1].table,
                               (s32) pagedTableGetCurrentEntry(&gSeVoiceState->characterTable),
                               gSeVoiceState->collectedIds, equipPageSlot(page));
        }
        sheetMoved = pagedTableUpdate(&page->lists[0].table, &stepDelta);
        if (sheetMoved != 0 && stepDelta == 0) {
            seVoiceUnitSetMode(4);
            seVoiceStartDefault(1);
            if (page->selectedEntry == 0) {
                phase = equipPageSlot(page);
                mcStateSetupRequest(15, ((phase >= 2 && phase <= 4) || phase == 10) ? messageTextGet(0x21) : 0);
            }
        }
        tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
        phase = equipPageSlot(page);
        if (page->selectedEntry != 0) {
            if ((phase < 2 || phase > 4) && phase != 10) {
                page->selectedEntry = 0;
                mcStateSetupRequest(15, 0);
            }
        } else if (((getStatusHeader()->pressed & 0x80) != 0) && ((phase >= 2 && phase <= 4) || phase == 10)) {
            page->selectedEntry = 1;
            mcStateSetupRequest(15, 0);
            seVoiceStartDefault(6);
        }
        if (statusHeaderIsReadyMode20() != 0 && page->lists[1].table.filledEntryCount != 0) {
            valueBefore = 0;
            entryId = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->characterTable);
            if (phase == 5) {
                valueBefore = equipSlotGet(entryId, 6)[0];
            }
            if (equipSlotCommand(entryId, phase, (s32) pagedTableGetCurrentEntry(&page->lists[1].table)) != 0) {
                seVoiceStartDefault(2);
                gSeVoiceCallbackFlag = 1;
                tiSheetCopyTrailingField(&page->sheet, &page->lists[1].table);
                if (phase == 9) {
                    if (unitSkillsClear(entryId) != 0) {
                        seVoiceUnitSetMode(8);
                    }
                } else if (phase == 5) {
                    if (valueBefore != equipSlotGet(entryId, 6)[0]) {
                        seVoiceUnitSetMode(8);
                    }
                }
                statusReadSync(&gSeVoiceState->equipPairOpen, entryId);
            } else {
                seVoiceStartDefault(3);
            }
            break;
        }
        if (statusHeaderIsReadyMode40() != 0) {
            if (page->selectedEntry != 0) {
                page->selectedEntry = 0;
                mcStateSetupRequest(15, ((phase >= 2 && phase <= 4) || phase == 10) ? messageTextGet(0x21) : 0);
            } else if (gSeVoiceState->equipPairOpen != 0) {
                seVoiceUnitSetMode(12);
            } else {
                seVoiceUnitSetMode(3);
                page->lists[0].table.altPageSize |= 0x40;
            }
            seVoiceStartDefault(8);
            break;
        }
        if (padButtonPressedIf(gSeVoiceState->equipPairOpen) != 0) {
            seVoiceUnitSetMode(12);
        }
        break;
    case 7:
        if (statusHeaderIsReadyMode20() != 0 || statusHeaderIsReadyMode40() != 0) {
            seVoiceStartDefault(8);
            seVoiceUnitSetMode(2);
        }
        break;
    case 8:
        if (statusHeaderIsReadyMode20() != 0 || statusHeaderIsReadyMode40() != 0) {
            seVoiceStartDefault(8);
            seVoiceUnitSetMode(4);
        }
        break;
    case 12:
        if (statusHeaderIsReadyMode20() != 0 || statusHeaderIsReadyMode40() != 0) {
            seVoiceStartDefault(8);
            seVoiceUnitSetMode(4);
        }
        break;
    }
}

void seVoiceStartEntry(s32 entryId) {
    equipPageDrawPanel(entryId & 0xFF, &gSeVoiceState->equipPage, &gSeVoiceState->characterTable,
                       &gSeVoiceState->savedStats);
}

extern s8 gVsyncsPerFrame;
void func_001B9228();
s32 memPoolInit(s32, s32);
s32 memPoolReset();
s32 startSeVoiceAndWait();

/* Runs startSeVoiceAndWait with the guard flag gVsyncsPerFrame set, then calls func_001B9228 when gSeVoiceCallbackFlag is set. */
s32 seVoiceStartGuarded(s32 voiceArg) {
    s32 voiceResult;
    s32 savedFlag;

    savedFlag = gVsyncsPerFrame;
    gVsyncsPerFrame = 1;
    memPoolInit(0x980000, 0x100000);
    voiceResult = startSeVoiceAndWait(voiceArg);
    pagedTablePoolShutdown();
    memPoolReset();
    gVsyncsPerFrame = savedFlag;
    if (gSeVoiceCallbackFlag != 0) {
        func_001B9228();
    }
    return voiceResult;
}

void cdStateDestroy();
s32 seVoiceScreenRun();

/* Starts the default sound effect voice 0xB and waits for its result; returns -1 when seVoiceScreenInit fails. */
s32 startSeVoiceAndWait(s32 mode) {
    s32 voiceResult;

    if (seVoiceScreenInit(mode) == 0) {
        return -1;
    }
    seVoiceStartDefault(0xB);
    voiceResult = seVoiceScreenRun();
    cdStateDestroy();
    return voiceResult;
}


/* Draws the blended info box at (x, y) with two horizontal rules inside it. */
void seVoiceInfoBoxDraw(s32 x, s32 y) {
    FontRect rect;

    rect.left = CELL_GS_X(x);
    rect.top = CELL_GS_Y(y);
    rect.right = CELL_GS_X(x + 0xBF);
    rect.bottom = CELL_GS_Y(y + 0x3F);
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top += 352;
    fontQueueColorState(0x73423732);
    fontQueueLine(rect.left + 32, rect.top, rect.right - 32, rect.top);
    rect.top += 288;
    fontQueueLine(rect.left + 32, rect.top, rect.right - 32, rect.top);
}

typedef struct SeVoiceRecord {
    u8 *textId;
    s32 savedValue;
    s32 liveVoiceValue;
} SeVoiceRecord;

typedef struct SeVoiceRecordsView {
    u8 unk000[0x340];
    PagedTable commandMenu;
    PagedTable voiceKind;
    PagedTable voiceTable;
    PagedTable characterTable;
    u8 unmodeled_430[0x450 - 0x430];
    u8 alpha1104;
    u8 unk1105[3];
    short timer1108;
    u8 unk110A[2];
    short spriteFrame1112;
    u8 unk1114[0xE];
    u8 unmodeled_468[0x5FA - 0x468];
    u16 fadeLevel;
    u8 unk532[0x4];
    SeVoiceRecord records[8];
    s32 recordCount;
    void (*onFinish)(void);
    u8 unk640[0x358];
    u8 mode;
    u8 unk9C1;
    u8 voiceFlags;
    u8 unk9C3[5];
    u16 fadePhase;
} SeVoiceRecordsView;

void fontDrawRotatedSpriteU160(s16 *rect, s32 a1, s32 a2, s32 a3);

/* Collects the voice records whose saved value differs from the current one for this voice slot and kind,
 * then draws the record table. */
void seVoiceRecordTableDraw(s32 voiceSlot, s32 kindSlot, s32 index) {
    s32 bailOut;
    s32 voiceBit;
    s32 resolved;
    unsigned int kindIndex;
    ItemData *item = 0;
    StatDelta *statDeltas;
    BattleStats *voiceBlock;
    s32 i;
    s32 recordRow;
    s32 k;
    FontRect rect;
    BattleStats *voiceSlotState;

    bailOut = 0;
    voiceBit = 0;
    ((SeVoiceRecordsView *) gSeVoiceState)->recordCount = 0;
    resolved = slotKindResolve(kindSlot);
    kindIndex = resolved - 1;
    if (kindIndex >= 7) {
        bailOut = 1;
    } else {
        item = itemDataGet(resolved, index);
        if (item == 0) {
            bailOut = 1;
        } else if (voiceSlot == 0) {
            bailOut = 1;
        } else {
            voiceBit = 1 << (voiceSlot - 1);
        }
    }
    if (!bailOut && index && (voiceBit & item->equipment.characterMask) != 0) {
        s32 savedKindValue;
        s32 pairedKindValue = 0;
        s32 savedHp = 0;
        s32 savedEp = 0;
        s32 needsRestore = 1;

        voiceSlotState = battleEntrySlot(voiceSlot);
        gSeVoiceState->savedStats = *unitGetValueById(voiceSlot);
        savedKindValue = equipSlotGet(voiceSlot, kindSlot)[0];
        if (kindSlot == 5) {
            pairedKindValue = equipSlotGet(voiceSlot, 6)[0];
        }
        if (kindSlot == 6) {
            pairedKindValue = equipSlotGet(voiceSlot, 5)[0];
            needsRestore = equipDescriptorGet(pairedKindValue)->pairedItemId == 0;
        }
        if (needsRestore != 0) {
            savedHp = voiceSlotState->hp;
            savedEp = voiceSlotState->ep;
            equipSlotItemSet(voiceSlot, kindSlot, index, 0);
        }
        statDeltas = item->equipment.deltas;
        voiceBlock = unitGetValueById(voiceSlot);

        for (index = 0; index < 11; index++) {
            s32 messageId = 0;
            s32 savedValue = 0;
            s32 liveVoiceValue = 0;
            s32 matched = 0;

            switch (index) {
            case 0:
                messageId = messageTextGet(0x3D);
                savedValue = gSeVoiceState->savedStats.maxHp;
                liveVoiceValue = voiceBlock->maxHp;
                break;
            case 1:
                messageId = messageTextGet(voiceSlot >= 13 ? 0x4C : 0x3E);
                liveVoiceValue = voiceBlock->maxEp;
                savedValue = gSeVoiceState->savedStats.maxEp;
                break;
            case 2:
                messageId = messageTextGet(voiceSlot >= 13 ? 0x4E : 0x41);
                liveVoiceValue = voiceBlock->physAttack;
                savedValue = gSeVoiceState->savedStats.physAttack;
                break;
            case 3:
                messageId = messageTextGet(voiceSlot >= 13 ? 0x4F : 0x42);
                liveVoiceValue = voiceBlock->physDefence;
                savedValue = gSeVoiceState->savedStats.physDefence;
                break;
            case 4:
                messageId = messageTextGet(0x46);
                liveVoiceValue = voiceBlock->magAttack;
                savedValue = gSeVoiceState->savedStats.magAttack;
                break;
            case 5:
                messageId = messageTextGet(0x47);
                liveVoiceValue = voiceBlock->magDefence;
                savedValue = gSeVoiceState->savedStats.magDefence;
                break;
            case 6:
                messageId = messageTextGet(0x5E);
                liveVoiceValue = voiceBlock->maxBreak;
                savedValue = gSeVoiceState->savedStats.maxBreak;
                break;
            case 7:
                messageId = messageTextGet(0x43);
                liveVoiceValue = voiceBlock->hitRate;
                savedValue = gSeVoiceState->savedStats.hitRate;
                break;
            case 8:
                messageId = messageTextGet(0x44);
                liveVoiceValue = voiceBlock->evadeRate;
                savedValue = gSeVoiceState->savedStats.evadeRate;
                break;
            case 9:
                messageId = messageTextGet(0x45);
                liveVoiceValue = voiceBlock->rollBias;
                savedValue = gSeVoiceState->savedStats.rollBias;
                break;
            case 10:
                messageId = messageTextGet(0x48);
                liveVoiceValue = voiceBlock->critRate;
                savedValue = gSeVoiceState->savedStats.critRate;
                break;
            }
            if (savedValue != liveVoiceValue) {
                matched = 1;
            } else if (kindIndex < 2) {
                for (k = 0; k < 4; k++) {
                    if (index >= 2 && statDeltas[k].kind == index - 1) {
                        matched = 1;
                        break;
                    }
                }
            } else if (resolved == 4 && index == 0) {
                matched = 1;
            } else if (resolved == 5 && index == 1) {
                matched = 1;
            }
            if (matched != 0) {
                ((SeVoiceRecordsView *) gSeVoiceState)
                    ->records[((SeVoiceRecordsView *) gSeVoiceState)->recordCount]
                    .textId = (u8 *) messageId;
                ((SeVoiceRecordsView *) gSeVoiceState)
                    ->records[((SeVoiceRecordsView *) gSeVoiceState)->recordCount]
                    .savedValue = savedValue;
                ((SeVoiceRecordsView *) gSeVoiceState)
                    ->records[((SeVoiceRecordsView *) gSeVoiceState)->recordCount]
                    .liveVoiceValue = liveVoiceValue;
                ((SeVoiceRecordsView *) gSeVoiceState)->recordCount++;
                if (((SeVoiceRecordsView *) gSeVoiceState)->recordCount >= 8) {
                    break;
                }
            }
        }
        if (needsRestore != 0) {
            equipSlotItemSet(voiceSlot, kindSlot, savedKindValue, 0);
            if (kindSlot == 5) {
                equipSlotItemSet(voiceSlot, 6, pairedKindValue, 0);
            }
            if (kindSlot == 6) {
                equipSlotItemSet(voiceSlot, 5, pairedKindValue, 0);
            }
            voiceSlotState->hp = savedHp;
            voiceSlotState->ep = savedEp;
        }
    }

    if (((SeVoiceRecordsView *) gSeVoiceState)->recordCount <= 0) {
        ((SeVoiceRecordsView *) gSeVoiceState)->records[0].textId = 0;
        ((SeVoiceRecordsView *) gSeVoiceState)->recordCount = 1;
    }
    rect.left = (s16) 0x80F8;
    rect.top = 0x7898;
    rect.right = (s16) 0x8EF8;
    rect.bottom = ((((SeVoiceRecordsView *) gSeVoiceState)->recordCount * 17 + 0x79A) << 4) + 8;
    fontQueueColorState(0x73221E1D);
    xglFontDrawBoxBlend(&rect, 2, 0x73312A29, 1);
    rect.top += 0x70;
    for (recordRow = 0; recordRow < ((SeVoiceRecordsView *) gSeVoiceState)->recordCount + 1; recordRow++) {
        fontQueueColorState(0x73423732);
        fontQueueLine((rect.left + 0x20) & 0xFFFF, rect.top,
                                                                   (rect.right - 0x20) & 0xFFFF, rect.top);
        rect.top += 0x110;
    }

    rect.top = 0x7938;
    for (recordRow = 0; recordRow < ((SeVoiceRecordsView *) gSeVoiceState)->recordCount; recordRow++) {
        if (((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].textId != 0) {
            fontQueueColorState(0x80545934);
            xglFontDrawStringScaled((rect.left + 0x70) & 0xFFFF, rect.top,
                          ((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].textId, 0xD);
            rect.right = rect.left + 0x7E0;
            rect.bottom = rect.top;
            fontDrawRotatedSpriteU160(&rect.right, 1, 0x110, 0xD0);
            fontQueueColorState(0x80626262);
            xglFontDrawDigits((rect.left + 0x710) & 0xFFFF, (rect.top - 0x20) & 0xFFFF,
                              ((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].savedValue, 0x10);
            if (((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].liveVoiceValue >
                ((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].savedValue) {
                fontQueueColorState(0x80713F37);
            } else if (((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].liveVoiceValue <
                       ((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].savedValue) {
                fontQueueColorState(0x8016164A);
            }
            xglFontDrawDigits((rect.left + 0xCF0) & 0xFFFF, (rect.top - 0x20) & 0xFFFF,
                              ((SeVoiceRecordsView *) gSeVoiceState)->records[recordRow].liveVoiceValue, 0x10);
        }
        rect.top += 0x110;
    }
}

void xglFontFlush(void);
void fontQueueSpriteReset(void);
void seVoicePanelDraw(s32 alpha);
void mcStateSeekEntry(s32 value);

/* Draws one frame of the voice screen: fade alpha from fadePhase, the sheets and glyph overlays, the
 * mode heading and the onFinish callback. */
void seVoiceScreenDraw(void) {
    xglFontFlush();
    xglFontSetDigitStep(10);
    xglFontSetAlphaScale(128);
    fontQueueSpriteReset();
    xglFontSetAlphaScale(((SeVoiceRecordsView *) gSeVoiceState)->fadePhase < 16
                             ? (u8) (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase << 3)
                             : 128);
    /* shardFieldUpdate takes the ShardField view of the same block */
    shardFieldUpdate((ShardField *) &gSeVoiceState->shardBlock);
    xglFontSetAlphaScale(128);
    xglFontFreeBuffer();
    fontQueueColorState(0x80808080);
    xglFontSetAlphaScale(((SeVoiceRecordsView *) gSeVoiceState)->alpha1104);
    if (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase >= 57) {
        pagedTableDrawPage(&((SeVoiceRecordsView *) gSeVoiceState)->commandMenu, 16, 47,
                      (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase - 56) << 1);
    }
    if (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase >= 21) {
        xglFontSetAlphaScale(((SeVoiceRecordsView *) gSeVoiceState)->fadePhase < 36
                                 ? (u8) ((((SeVoiceRecordsView *) gSeVoiceState)->fadePhase - 20) << 3)
                                 : 128);
        xglFontSetAlphaScale(128);
    }
    xglFontResetState();
    if (((SeVoiceRecordsView *) gSeVoiceState)->timer1108 != 0) {
        seVoicePanelDraw(((SeVoiceRecordsView *) gSeVoiceState)->timer1108);
    }
    if (((SeVoiceRecordsView *) gSeVoiceState)->mode == 7) {
        SeVoiceRecordsView *state = ((SeVoiceRecordsView *) gSeVoiceState);

        state->fadeLevel += (s8) gVsyncsPerFrame << 4;
        if ((short) state->fadeLevel >= 128) {
            state->fadeLevel = 128;
        }
        seVoiceStartEntry((u8) state->fadeLevel);
    }
    if (((SeVoiceRecordsView *) gSeVoiceState)->spriteFrame1112 != 0) {
        xglFontResetState();
        xglFontSetAlphaScale((u8) ((SeVoiceRecordsView *) gSeVoiceState)->spriteFrame1112);
        rosterCardsDraw(239, (((SeVoiceRecordsView *) gSeVoiceState)->voiceFlags >> 2) & 1,
                      &((SeVoiceRecordsView *) gSeVoiceState)->characterTable, 0);
    }
    xglFontSetAlphaScale(128);
    if (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase >= 49) {
        xglFontSetAlphaScale(((SeVoiceRecordsView *) gSeVoiceState)->fadePhase < 64
                                 ? (u8) ((((SeVoiceRecordsView *) gSeVoiceState)->fadePhase - 48) << 3)
                                 : 128);
        sheetDrawFrame(415);
        xglFontSetAlphaScale(128);
    }
    if (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase >= 81) {
        xglFontSetAlphaScale(((SeVoiceRecordsView *) gSeVoiceState)->fadePhase < 96
                                 ? (u8) ((((SeVoiceRecordsView *) gSeVoiceState)->fadePhase - 80) << 3)
                                 : 128);
        mcStateSeekEntry(398 - sheetLatchedPositionGet());
    }
    xglFontSetAlphaScale(((SeVoiceRecordsView *) gSeVoiceState)->fadePhase < 16
                             ? (u8) (((SeVoiceRecordsView *) gSeVoiceState)->fadePhase << 3)
                             : 128);
    switch (((SeVoiceRecordsView *) gSeVoiceState)->mode) {
    case 0:
        helpBarDraw(0, 11, messageTextGet(120), 0);
        break;
    default:
        helpBarDraw(0, 11,
                      messageTextGet(
                          (s32) pagedTableGetCurrentEntry(&((SeVoiceRecordsView *) gSeVoiceState)->commandMenu)),
                      0);
        break;
    case 7:
        helpBarDraw(0, 11, messageTextGet(3), 0);
        break;
    }
    if (gSeVoiceState->messageDraw != 0) {
        gSeVoiceState->messageDraw();
    }
    xglFontSetAlphaScale(128);
}

typedef struct SeVoiceFrameView {
    u8 unk000[0x37C];
    PagedTable voiceKind;      /* 0x37C */
    PagedTable voiceTable;     /* 0x3B8 */
    PagedTable characterTable; /* 0x3F4 */
    TiFrameSheet frame; /* 0x430 */
    u8 unmodeled_450[0x45C - 0x450];
    McGauge prompt;     /* 0x45C */
    u8 unk468[0xE8];
    u8 unk550[0x471];
    u8 rowMode;     /* 0x9C1 */
    s8 voiceFlags;  /* 0x9C2 */
    u8 bitRowIndex; /* 0x9C3 */
    u8 scaleMode;   /* 0x9C4 */
    u8 colourMode;  /* 0x9C5 */
    s16 rowStep;    /* 0x9C6 */
} SeVoiceFrameView;

u32 colorBlendAverageAlpha(u32 colorA, u32 colorB, int alpha);
void xglFontPrintExtendedColor(s32 r, s32 g, s32 b);
void xglFontPrintEscapeByte(s32 value);
void xglFontSetColor(s32 r, s32 g, s32 b);
void sheetFrameSetCellAlpha(TiFrameSheet *sheet, s32 index, u64 alpha);
void fontDrawSprite16(s32 x, s32 y);

/* Draws the voice list, the selected voice values and the row/step panel; when voiceFlags bit 2 is set it
 * also draws the glyph strip and the record table through seVoiceRecordTableDraw. */
void seVoicePanelDraw(s32 alpha) {
    ScreenPoint pos;
    ScreenPoint glyphPos;
    ScreenPoint rectPos;
    s32 i;
    s32 randomBase;
    u32 colour;
    s32 voiceEntry;
    s32 entryOffset;
    s32 rowDirection;
    s32 rowValue;
    s32 clampedRow;
    ItemData *lookupSlot;
    s32 maxValue;
    s32 glyphFlag;
    s32 glyphEntry;
    s32 glyphEntryAgain;
    s32 voiceRow;
    s32 kindEntry;
    s32 tableEntry;
    s32 slotByte;
    s32 maxRow;

    randomBase = itemCountGet(10, 0);
    if (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) {
        ((SeVoiceFrameView *) gSeVoiceState)->frame.messageText =
            messageTextGet(86);
    } else {
        ((SeVoiceFrameView *) gSeVoiceState)->frame.messageText =
            messageTextGet(85);
    }
    ((SeVoiceFrameView *) gSeVoiceState)->frame.entryCount =
        ((SeVoiceFrameView *) gSeVoiceState)->voiceTable.filledEntryCount;
    ((SeVoiceFrameView *) gSeVoiceState)->frame.scrollEntry =
        ((SeVoiceFrameView *) gSeVoiceState)->voiceTable.pending;
    fontQueueColorState(0x80808080);
    xglFontSetAlphaScale(alpha & 0xFF);
    sheetFrameDrawGrid(&((SeVoiceFrameView *) gSeVoiceState)->frame);
    sheetFrameDrawBox(&((SeVoiceFrameView *) gSeVoiceState)->frame);

    for (i = 0; i < ((SeVoiceFrameView *) gSeVoiceState)->voiceTable.filledEntryCount; i++) {
        colour = pagedTableGetSlotByte(&((SeVoiceFrameView *) gSeVoiceState)->voiceTable, i);
        if (sheetFramePosition(&pos, &((SeVoiceFrameView *) gSeVoiceState)->frame, i) != 0) {
            slotByte = (colour < 0x11);
            colour = 0x80767B5D;
            if (slotByte) {
                colour = 0x80626262;
            }
            voiceEntry = (s32) pagedTableGetEntryAt(
                &((SeVoiceFrameView *) gSeVoiceState)->voiceTable, i);
            if (((SeVoiceFrameView *) gSeVoiceState)->rowMode == 0) {
                sheetFrameSetCellAlpha(
                    &((SeVoiceFrameView *) gSeVoiceState)->frame, i,
                    (pagedTableGetSlotByte(&((SeVoiceFrameView *) gSeVoiceState)->voiceTable, i) >>
                     1) &
                        0xFF);
            } else {
                sheetFrameDrawHighlight(&((SeVoiceFrameView *) gSeVoiceState)->frame, i,
                              (i == ((SeVoiceFrameView *) gSeVoiceState)->voiceTable.cursor) ? 0x5AF98980
                                                                                               : 0xF98980);
                if (i == ((SeVoiceFrameView *) gSeVoiceState)->voiceTable.cursor) {
                    colour = 0x80785C5A;
                }
            }
            if (pagedTableGetKeyAt(&((SeVoiceFrameView *) gSeVoiceState)->voiceTable, i) & 0x100) {
                colour = colorBlendAverageAlpha(colour, 0, 0x80);
            }
            sheetFrameDrawText(
                &((SeVoiceFrameView *) gSeVoiceState)->frame, i, colour,
                itemTextGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry, 0));
            if (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) {
                sheetFrameDrawValue(
                    &((SeVoiceFrameView *) gSeVoiceState)->frame, i, colour,
                    itemCountGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry));
            } else {
                sheetFrameDrawValue(
                    &((SeVoiceFrameView *) gSeVoiceState)->frame, i, colour,
                    itemPriceGet(
                        ((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex,
                        itemDataGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry)));
            }
        }
    }

    xglFontResetState();
    for (i = 0; i < ((SeVoiceFrameView *) gSeVoiceState)->voiceTable.filledEntryCount; i++) {
        if (sheetFramePosition(&pos, &((SeVoiceFrameView *) gSeVoiceState)->frame, i) != 0) {
            if ((((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) == 0) {
                voiceEntry = (s32) pagedTableGetEntryAt(
                    &((SeVoiceFrameView *) gSeVoiceState)->voiceTable, i);
                if (seVoiceBitIsClear(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry) != 0) {
                    fontQueueColorState(((unsigned long long) (80 - ((statusByte1Get() >> 1) & 0xFF)) << 24) |
                                        0x1E6A69);
                    xglFontDrawStringScaled((pos.x + 0xFF00) & 0xFFFF, (pos.y + 0x40) & 0xFFFF,
                                  messageTextGet(122), 14);
                }
            }
        }
    }

    voiceEntry = 0;
    entryOffset = 0;
    if (((SeVoiceFrameView *) gSeVoiceState)->voiceTable.filledEntryCount != 0) {
        voiceEntry = (s32) pagedTableGetCurrentEntry(&((SeVoiceFrameView *) gSeVoiceState)->voiceTable);
        entryOffset = itemCountGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry);
        if (!(((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1)) {
            if (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 2) {
                entryOffset +=
                    equipItemWearerCount(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry);
            }
        }
    }

    lookupSlot = seVoiceLookupSlot();
    if (((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex == 3) {
        fontQueueColorState(0x80284680);
    } else {
        fontQueueColorState(0x80626262);
    }
    if (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 4) {
        entryTextBoxTallDrawKeepColour(
            16, 298, itemTextGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry, 1), 253);
    } else {
        entryTextBoxDrawKeepColour(
            16, 298, itemTextGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry, 1), 253);
    }
    if (((SeVoiceFrameView *) gSeVoiceState)->scaleMode == 2) {
        xglFontSetColorScale(64);
    }
    seVoiceInfoBoxDraw(305, 264);
    seVoiceInfoBoxDraw(305, 327);
    fontQueueColorState(0x80545934);

    if ((((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) &&
        ((SeVoiceFrameView *) gSeVoiceState)->rowMode == 0) {
        xglFontDrawStringScaled(0x8378, 0x82F8, messageTextGet(85), 13);
    } else {
        xglFontDrawStringScaled(0x8378, 0x82F8, messageTextGet(86), 13);
    }
    xglFontDrawStringScaled(0x8378, 0x86E8, messageTextGet(87), 13);
    if (((SeVoiceFrameView *) gSeVoiceState)->rowMode != 0) {
        xglFontDrawStringScaled(0x8378, 0x8538, messageTextGet(88), 13);
        xglFontDrawStringScaled(0x8378, 0x8928, messageTextGet(89), 13);
    }

    fontQueueColorState(0x80626262);
    if ((((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) &&
        ((SeVoiceFrameView *) gSeVoiceState)->rowMode == 0) {
        if (voiceEntry != 0) {
            xglFontDrawDigits(
                0x8DD8, 0x82C8,
                itemPriceGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, lookupSlot) >> 1, 16);
        }
    } else if (voiceEntry != 0) {
        xglFontDrawDigits(0x8998, 0x82C8, entryOffset, 16);
    }
    xglFontDrawDigits(0x8DD8, 0x86B8, randomBase, 16);

    if (((SeVoiceFrameView *) gSeVoiceState)->rowMode != 0) {
        rowDirection = 1;
        rowValue = itemPriceGet(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, lookupSlot);
        maxRow = func_00237CB0(((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, voiceEntry);
        if (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) {
            rowDirection = -1;
            rowValue >>= 1;
        }
        clampedRow = ((SeVoiceFrameView *) gSeVoiceState)->rowStep * rowDirection + entryOffset;
        if (clampedRow < 0) {
            clampedRow = 0;
        } else if (maxRow < clampedRow) {
            clampedRow = maxRow;
        }
        xglFontPrintExtendedColor(0, 0, 0);
        xglFontPrintEscapeByte(13);
        xglFontSetColor(98, 98, 98);
        xglFontDrawDigits(0x8998, 0x8518, clampedRow, 16);
        maxValue = randomBase - rowValue * ((SeVoiceFrameView *) gSeVoiceState)->rowStep * rowDirection;
        if (maxValue > 0x5F5E0FF) {
            maxValue = 0x5F5E0FF;
        }
        xglFontDrawDigits(0x8DD8, 0x8908, maxValue, 16);
        xglFontPrintIndexed(
            371, 351, (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) ? "+" : "-");
        xglFontDrawDigits(0x8DD8, 0x87E8, rowValue * ((SeVoiceFrameView *) gSeVoiceState)->rowStep, 16);
        if (((SeVoiceFrameView *) gSeVoiceState)->rowMode == 1) {
            fontQueueColorState(((unsigned long long) (((statusByte0Get() >> 2) & 0xFF) + 32) << 24) |
                                0xE3FF5F);
        } else {
            fontQueueColorState(0x73F98980);
        }
        highlightBarDraw(0x8588, 0x83D8, 1600, 304);
        if (((SeVoiceFrameView *) gSeVoiceState)->rowMode == 1) {
            fontQueueColorState(0x80767B5D);
        } else {
            fontQueueColorState(0x80785C5A);
        }
        xglFontDrawDigits(0x8998, 0x83F8, ((SeVoiceFrameView *) gSeVoiceState)->rowStep, 16);
        if (((SeVoiceFrameView *) gSeVoiceState)->rowMode == 1) {
            xglFontSetColor(93, 123, 118);
        } else {
            xglFontSetColor(90, 92, 120);
        }
        xglFontPrintIndexed(
            371, 288, (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 1) ? "-" : "+");
    }

    if (((SeVoiceFrameView *) gSeVoiceState)->voiceFlags & 2) {
        glyphPos.y = 0x7498;
        {
            s32 left = 0x80F8 + ((7 - ((SeVoiceFrameView *) gSeVoiceState)->characterTable.filledEntryCount) << 8);
            glyphPos.x = left;
        }
        for (i = 0; i < ((SeVoiceFrameView *) gSeVoiceState)->characterTable.filledEntryCount; i++) {
            glyphFlag = pagedTableGetFlagByte(&((SeVoiceFrameView *) gSeVoiceState)->characterTable, i);
            fontQueueColorState((glyphFlag | (((unsigned long long) glyphFlag << 16) |
                                              ((unsigned long long) glyphFlag << 8))) |
                                ((unsigned long long) 0x80 << 24));
            glyphEntry = (s32) pagedTableGetEntryAt(
                &((SeVoiceFrameView *) gSeVoiceState)->characterTable, i);
            glyphDrawByCode(&glyphPos, glyphEntry);
            glyphEntryAgain = (s32) pagedTableGetEntryAt(
                &((SeVoiceFrameView *) gSeVoiceState)->characterTable, i);
            if (equipItemIsWorn(glyphEntryAgain, ((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex,
                              voiceEntry) != 0) {
                fontQueueColorState(0x80808080);
                fontDrawSprite16(glyphPos.x, glyphPos.y);
            }
            if (((SeVoiceFrameView *) gSeVoiceState)->colourMode >= 2) {
                slotByte =
                    pagedTableGetSlotByte(&((SeVoiceFrameView *) gSeVoiceState)->characterTable, i);
                fontQueueColorState(((unsigned long long) (u8) slotByte << 24) | 0x808080);
                rectPos.x = glyphPos.x + 0x70;
                rectPos.y = glyphPos.y - 0x100;
                fontDrawRotatedSpriteU232(&rectPos, 2, 304, 384);
            }
            glyphPos.x += 0x200;
        }
        voiceRow = (s32) pagedTableGetCurrentEntry(&((SeVoiceFrameView *) gSeVoiceState)->characterTable);
        kindEntry = (s32) pagedTableGetCurrentEntry(&((SeVoiceFrameView *) gSeVoiceState)->voiceKind);
        if (((SeVoiceFrameView *) gSeVoiceState)->voiceTable.filledEntryCount != 0) {
            tableEntry =
                (s32) pagedTableGetCurrentEntry(&((SeVoiceFrameView *) gSeVoiceState)->voiceTable);
        } else {
            tableEntry = 0;
        }
        seVoiceRecordTableDraw(voiceRow, kindEntry, tableEntry);
        pagedTableDrawCellRow(142, 47, &((SeVoiceFrameView *) gSeVoiceState)->voiceKind);
    }

    xglFontResetState();
    choicePromptDraw(&((SeVoiceFrameView *) gSeVoiceState)->prompt, 0, 174);
    if (((SeVoiceFrameView *) gSeVoiceState)->scaleMode == 2) {
        xglFontSetColorScale(128);
        if (((SeVoiceFrameView *) gSeVoiceState)->voiceTable.filledEntryCount == 0) {
            poolEntryListDraw(272, 42, ((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex, 0);
        } else {
            poolEntryListDraw(
                272, 42, ((SeVoiceFrameView *) gSeVoiceState)->bitRowIndex,
                (s32) pagedTableGetCurrentEntry(&((SeVoiceFrameView *) gSeVoiceState)->voiceTable));
        }
    }
}

extern u8 gEquipKindTypes[];

static inline void tableSetFlags(PagedTable *table, s32 flags) {
    table->flags |= flags;
}

typedef struct SeVoiceRef {
    SeVoiceState *state;
} SeVoiceRef;

static inline SeVoiceState *voiceState(void) {
    return ((SeVoiceRef *) &gSeVoiceState)->state;
}

/* Builds the voice list for the current voice kind and appends the keys the flags allow. The cursor is
 * restored when restoreFlag is 0; unusedArg is kept because callers pass it. */
void seVoiceListBuild(s32 unusedArg, s32 restoreFlag) {
    s32 savedCursor = 0;
    s32 savedTop = 0;
    s32 money;
    s32 voiceListSize;
    u8 *voiceListItems;
    s32 i;
    s32 voiceMenuMode;

    money = itemCountGet(10, 0);
    switch ((u8) gSeVoiceState->voiceFlags) {
    default:
    case 0:
    case 4:
    case 5:
        gSeVoiceState->bitRowIndex = 0;
        voiceListSize = gSeMenuBlock->counts[gSeVoiceState->bitRowIndex];
        voiceListItems = &gSeMenuBlock->entries[gSeMenuBlock->offsets[gSeVoiceState->bitRowIndex]];
        break;
    case 1:
        gSeVoiceState->bitRowIndex = 0;
        voiceListSize = inventoryHeldItemsCollect(gSeVoiceState->collectedIds, gSeVoiceState->bitRowIndex);
        voiceListItems = gSeVoiceState->collectedIds;
        break;
    case 2:
    case 6:
        gSeVoiceState->bitRowIndex = slotKindResolve((s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind));
        voiceListSize = gSeMenuBlock->counts[gSeVoiceState->bitRowIndex];
        voiceListItems = &gSeMenuBlock->entries[gSeMenuBlock->offsets[gSeVoiceState->bitRowIndex]];
        break;
    case 3:
    case 7:
        gSeVoiceState->bitRowIndex = slotKindResolve((s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind));
        voiceListSize = inventoryHeldItemsCollect(gSeVoiceState->collectedIds, gSeVoiceState->bitRowIndex);
        voiceListItems = gSeVoiceState->collectedIds;
        break;
    }
    if (restoreFlag == 0) {
        savedCursor = gSeVoiceState->voiceTable.cursor;
        savedTop = gSeVoiceState->voiceTable.pending;
    }
    if (gSeVoiceState->voiceFlags & 2) {
        voiceMenuMode = (gSeVoiceState->voiceFlags & 4) ? 7 : 8;
    } else {
        voiceMenuMode = 10;
    }
    pagedTableSetPageSizes(&gSeVoiceState->voiceTable, voiceMenuMode,
                                                (gSeVoiceState->voiceFlags & 2) == 0 ? 0x30 : 0x20);
    for (i = 0; i < voiceListSize; i++) {
        s32 itemKey = voiceListItems[i];
        s32 appendFlags = 0;
        s32 bitRow = gSeVoiceState->bitRowIndex;
        s32 ownedLimit = func_00237CB0(bitRow, itemKey);

        if (bitRow == 3) {
            ItemData *item = itemDataGet(3, itemKey);

            if (item->equipment.equipType !=
                gEquipKindTypes[(s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind) - 2]) {
                continue;
            }
        }
        if (gSeVoiceState->bitRowIndex == 1) {
            if (itemKey >= 108) {
                if (gSeVoiceState->voiceFlags & 4) {
                    goto checkKind;
                }
                continue;
            } else {
                if (!(gSeVoiceState->voiceFlags & 4)) {
                    goto append;
                }
                continue;
            }
        checkKind:
            if ((s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind) == 5 &&
                equipDescriptorGet(itemKey)->flags != 1) {
                continue;
            }
            if ((s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind) == 6 &&
                equipDescriptorGet(itemKey)->flags != 0) {
                continue;
            }
        }
    append:
        if (gSeVoiceState->voiceFlags & 1) {
            if (gSeVoiceState->bitRowIndex == 0) {
                if (itemDataGet(0, itemKey)->consumable.readyFlags & 0x20) {
                    continue;
                }
            } else {
                if (itemDataGet(gSeVoiceState->bitRowIndex, itemKey)->equipment.flags & ITEM_NOT_SELLABLE) {
                    continue;
                }
            }
        } else {
            s32 ownedCount = itemCountGet(gSeVoiceState->bitRowIndex, itemKey);

            if (gSeVoiceState->voiceFlags & 2) {
                ownedCount += equipItemWearerCount(gSeVoiceState->bitRowIndex, itemKey);
            }
            if (money < itemPriceGet(gSeVoiceState->bitRowIndex,
                                      itemDataGet(gSeVoiceState->bitRowIndex, itemKey)) ||
                ownedCount >= ownedLimit) {
                appendFlags = 0x100;
            }
            seVoiceTemplateBitSet(gSeVoiceState->bitRowIndex, itemKey);
        }
        pagedTableAppend(&gSeVoiceState->voiceTable, (void *) itemKey, appendFlags | 2);
    }
    pagedTableSetTextBox(&gSeVoiceState->voiceTable, 0, 0xFD, 0x19);
    tableSetFlags(&voiceState()->voiceTable, 0x4C);
    voiceState()->unk430.unk12 = (voiceState()->voiceFlags & 2) ? 0x77A8 : 0x74E8;
    voiceState()->unk430.unk0D =
        (voiceState()->voiceFlags & 2) ? ((voiceState()->voiceFlags & 4) ? 7 : 8) : 10;
    if (restoreFlag == 0) {
        gSeVoiceState->voiceTable.pending = savedTop;
        pagedTableSeek(&gSeVoiceState->voiceTable, savedCursor);
        pagedTableSetSlotByte(&gSeVoiceState->voiceTable, gSeVoiceState->voiceTable.cursor, 0x80);
    }
    if (gSeVoiceState->voiceFlags & 2) {
        seVoicePlayAndSetup();
    }
}

static inline void voiceTableSetFlag(PagedTable *table, s32 index, s32 flag) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags |= flag;
    }
}

static inline void voiceTableClearFlag(PagedTable *table, s32 index, s32 flag) {
    if (table->capacity != 0) {
        table->entryKeys[index].flags &= ~flag;
    }
}

/* Plays the voice movie of the current kind, then flags the voice entries that match the slot mask
 * and posts the matching setup request. */
void seVoicePlayAndSetup(void) {
    const char *playTitleText;
    s32 voiceKindEntry;
    ItemData *voiceSlot;
    s32 i;
    s32 filledEntry;
    s32 hasMatch;
    s32 firstMatchIndex;
    s32 seekPending;
    s32 setupFlags;

    hasMatch = 0;
    firstMatchIndex = 0;
    seekPending = 1;
    playTitleText = messageTextGet((gSeVoiceState->voiceFlags & 1) ? 0x79 : 0x77);
    voiceKindEntry = (s32) pagedTableGetCurrentEntry(&gSeVoiceState->voiceKind);
    sprintf(gSeVoiceState->sheetText, playTitleText, messageTextGet(voiceKindEntry + 0x7B));
    sheetSetIndex(0);
    sheetSetIndex(gSeVoiceState->sheetText);
    gSeVoiceState->matchCount = 0;
    voiceSlot = seVoiceLookupSlot();
    if (voiceSlot == 0) {
        for (i = 0; i < gSeVoiceState->characterTable.filledEntryCount; i++) {
            voiceTableSetFlag(&gSeVoiceState->characterTable, i, 0x100);
        }
    }

    for (i = 0; i < gSeVoiceState->characterTable.filledEntryCount; i++) {
        filledEntry = (s32) pagedTableGetEntryAt(&gSeVoiceState->characterTable, i);
        voiceTableSetFlag(&gSeVoiceState->characterTable, i, 0x100);
        if (filledEntry != 0) {
            filledEntry = 1 << (filledEntry - 1);
            if (voiceSlot != 0 && (filledEntry & voiceSlot->equipment.characterMask)) {
                voiceTableClearFlag(&gSeVoiceState->characterTable, i, 0x100);
                if (!hasMatch) {
                    firstMatchIndex = i;
                    hasMatch = 1;
                }
                if (i == gSeVoiceState->characterTable.cursor) {
                    seekPending = 0;
                }
                gSeVoiceState->matchCount++;
            }
        }
    }
    if (hasMatch != 0 && seekPending != 0) {
        pagedTableSeek(&gSeVoiceState->characterTable, (u16) firstMatchIndex);
    }

    setupFlags = (gSeVoiceState->matchCount >= 2) ? 15 : 7;
    if (gSeVoiceState->bitRowIndex == 3 || gSeVoiceState->bitRowIndex == 7) {
        if (gSeVoiceState->stateFlag == 0) {
            gSeVoiceState->stateFlag = 1;
        }
        if (gSeVoiceState->stateFlag == 2) {
            mcStateSetupRequest(setupFlags, 0);
            return;
        }
        mcStateSetupRequest(setupFlags, messageTextGet(0x21));
        return;
    }
    gSeVoiceState->stateFlag = 0;
    mcStateSetupRequest(setupFlags, 0);
}


static inline s32 voicePartyIndex(void) {
    if (gSeVoiceState->voiceFlags & 4) {
        return 1;
    }
    return 0;
}

/* Enters a voice scene: resets the stepped targets, refills the voice lists when the voice flags ask for it,
 * then sets the scene message and its setup. */
void seVoiceSceneEnter(s32 scene) {
    s32 i;
    s32 voiceListSize;
    s32 savedCursor;
    s32 entryId;

    gSeVoiceState->scene = scene;
    setSteppedTarget(&gSeVoiceState->unk430.stepValue0, 0);
    setSteppedTarget(&gSeVoiceState->unk430.stepValue2, 0);
    setSteppedTarget(&gSeVoiceState->unk430.stepValue1, 0);
    if ((gSeVoiceState->voiceFlags & 2) || scene == 7) {
        voiceListSize = battleRosterEntryIdCountGet(voicePartyIndex());
        savedCursor = gSeVoiceState->characterTable.cursor;
        pagedTableSetPageSizes(&gSeVoiceState->characterTable, 10, 0);
        for (i = 0; i < voiceListSize; i++) {
            entryId = battleRosterEntryIdGet(i, voicePartyIndex());
            if ((unsigned int) (entryId - 8) >= 5 || scene == 7) {
                pagedTableAppend(&gSeVoiceState->characterTable, (void *) entryId, 2);
            }
        }
        /* Called as returning nothing: with pagedTableSeek's u16 return the scene == 7 test below is
           allocated another register. */
        ((void (*)(PagedTable *, s32)) pagedTableSeek)(&gSeVoiceState->characterTable, savedCursor);
        if (scene == 7) {
            seVoiceKindMarkEntries();
        }
        voiceListSize = voicePartyIndex() + 5;
        savedCursor = gSeVoiceState->voiceKind.cursor;
        pagedTableSetPageSizes(&gSeVoiceState->voiceKind, 10, 0x188);
        for (i = 0; i < voiceListSize; i++) {
            pagedTableAppend(&gSeVoiceState->voiceKind, (void *) ((gSeVoiceState->voiceFlags & 4) ? i + 5 : i), 2);
        }
        pagedTableSeek(&gSeVoiceState->voiceKind, savedCursor);
    }
    switch (scene) {
    case 0:
        setSteppedTarget(&gSeVoiceState->unk430.stepValue0, 0x80);
        sheetSetIndex(messageTextGet(108));
        mcStateSetupRequest(7, 0);
        return;
    case 7:
        gSeVoiceState->equipPage.drawAlpha = 0;
        seVoiceUnitSetMode(2);
        return;
    case 1:
    case 2:
    case 3:
    default:
        setSteppedTarget(&gSeVoiceState->unk430.stepValue1, 0x80);
        seVoiceListBuild(scene, 1);
        seVoicePlayAndSetup();
        gSeVoiceState->unk9C1 = 0;
        choicePromptInit(&gSeVoiceState->unk430.prompt, messageTextGet(114), 0, 201);
        if (!(gSeVoiceState->voiceFlags & 2)) {
            sheetSetIndex(messageTextGet(109));
        }
        return;
    case 4:
    case 5:
    case 6:
        setSteppedTarget(&gSeVoiceState->unk430.stepValue1, 0x80);
        seVoiceListBuild(scene, 1);
        seVoicePlayAndSetup();
        gSeVoiceState->unk9C1 = 0;
        choicePromptInit(&gSeVoiceState->unk430.prompt, messageTextGet(115), 0, 201);
        if (!(gSeVoiceState->voiceFlags & 2)) {
            sheetSetIndex(messageTextGet(111));
        }
        break;
    }
}

typedef struct SeVoiceScreenView {
    u8 unk000[0x340];
    PagedTable commandMenu;
    PagedTable voiceKind;
    PagedTable voiceTable;
    PagedTable characterTable;
    u8 unk430[0x20];
    u8 stepValue0[4];
    u8 stepValue1[4];
    u8 stepValue2[4];
    McGauge prompt;
    u8 unk468[0xE8];
    u8 unk550[0x298];
    u8 sheetBlock[0x1D8];
    u8 phase;
    u8 subState;
    s8 voiceFlags;
    u8 bitRowIndex;
    u8 stage;
    u8 timerMode;
    s16 timer;
    u16 level;
    u8 unk9CA;
    s8 endFlag;
    u8 resetFlag;
} SeVoiceScreenView;


typedef struct SeVoiceRefView {
    SeVoiceScreenView *state;
} SeVoiceRefView;

static inline SeVoiceScreenView *voiceStateView(void) {
    return ((SeVoiceRefView *) &(*(SeVoiceScreenView **) &gSeVoiceState))->state;
}

/* One frame of the voice screen state machine: phase, substate, timer and the fade level. */
void seVoiceScreenUpdate(void) {
    s32 pendingCount = 0;
    s32 selectedKey = 0;
    s32 unitPrice = 0;
    s32 ownedBase = 0;
    ItemData *selectedItem;
    s32 subState;
    s16 oldTimer;
    s32 entryKey;
    s32 ownedLimit = 99;

    switch (voiceStateView()->phase) {
    case 0:
        pagedTableUpdate(&voiceStateView()->commandMenu, &pendingCount);
        pagedTableAnimateSlots(&voiceStateView()->commandMenu);
        if (pendingCount > 0) {
            entryKey = (s32) pagedTableGetCurrentEntry(&voiceStateView()->commandMenu);
            switch (entryKey) {
            case 100:
            default:
                voiceStateView()->voiceFlags = 0;
                seVoiceStartDefault(2);
                seVoiceSceneEnter(1);
                break;
            case 101:
                voiceStateView()->voiceFlags = 2;
                seVoiceStartDefault(2);
                seVoiceSceneEnter(2);
                break;
            case 102:
                voiceStateView()->voiceFlags = 6;
                seVoiceStartDefault(2);
                seVoiceSceneEnter(3);
                break;
            case 103:
                voiceStateView()->voiceFlags = 1;
                seVoiceStartDefault(2);
                seVoiceSceneEnter(4);
                break;
            case 104:
                voiceStateView()->voiceFlags = 3;
                seVoiceStartDefault(2);
                seVoiceSceneEnter(5);
                break;
            case 105:
                voiceStateView()->voiceFlags = 7;
                seVoiceStartDefault(2);
                seVoiceSceneEnter(6);
                break;
            case 106:
            case 118:
                voiceStateView()->voiceFlags = 2;
                if (entryKey == 118) {
                    voiceStateView()->voiceFlags |= 4;
                }
                seVoiceStartDefault(2);
                seVoiceSceneEnter(7);
                break;
            case 107:
                seVoiceStartDefault(7);
                voiceStateView()->endFlag = 1;
                break;
            }
        } else if (getStatusHeader()->pressed & 0x40) {
            seVoiceStartDefault(7);
            voiceStateView()->endFlag = 1;
        }
        break;
    case 7:
        seVoiceUnitUpdate();
        break;
    default:
        if (voiceStateView()->voiceTable.filledEntryCount != 0) {
            selectedKey = (s32) pagedTableGetCurrentEntry(&voiceStateView()->voiceTable);
            selectedItem = itemDataGet(voiceStateView()->bitRowIndex, selectedKey);
            ownedBase = itemCountGet(voiceStateView()->bitRowIndex, selectedKey);
            unitPrice = itemPriceGet(voiceStateView()->bitRowIndex, selectedItem);
            ownedLimit = func_00237CB0(voiceStateView()->bitRowIndex, selectedKey);
            if (!(voiceStateView()->voiceFlags & 1)) {
                if (voiceStateView()->voiceFlags & 2) {
                    ownedBase += equipItemWearerCount(voiceStateView()->bitRowIndex, selectedKey);
                }
            }
        }
        if (voiceStateView()->voiceFlags & 2) {
            pagedTableAnimateSlots(&voiceStateView()->characterTable);
            pagedTableAnimateSlots(&voiceStateView()->voiceKind);
        }
        subState = voiceStateView()->subState;
        switch (subState) {
        case 0:
        default: {
            choicePromptUpdate(&voiceStateView()->prompt, 0);
            if (pagedTableUpdate(&voiceStateView()->voiceTable, &pendingCount) != 0) {
                if (voiceStateView()->voiceFlags & 2) {
                    seVoicePlayAndSetup();
                }
            }
            pagedTableAnimateSlots(&voiceStateView()->voiceTable);
            if (pendingCount > 0) {
                if (voiceStateView()->voiceTable.filledEntryCount != 0) {
                    voiceStateView()->subState = 1;
                    voiceStateView()->timer = 1;
                    voiceStateView()->stage = 0;
                    sheetSetIndex(
                        messageTextGet((voiceStateView()->voiceFlags & 1) ? 112 : 110));
                    mcStateSetupRequest(7, 0);
                    seVoiceStartDefault(2);
                } else {
                    seVoiceStartDefault(3);
                }
            } else if (pendingCount < 0) {
                if (voiceStateView()->stage == 2) {
                    voiceStateView()->stage = 1;
                    seVoicePlayAndSetup();
                } else {
                    seVoiceSceneEnter(0);
                }
            } else if (voiceStateView()->voiceFlags & 2) {
                if (pagedTableUpdate(&voiceStateView()->voiceKind, &pendingCount) != 0) {
                    if (pendingCount == 0) {
                        seVoiceListBuild(voiceStateView()->phase, 0);
                        seVoicePlayAndSetup();
                        seVoiceStartDefault(1);
                    }
                }
                if (voiceStateView()->timerMode >= 2) {
                    if (getStatusHeader()->pressed & 4) {
                        pagedTableStepCursorUnmasked(&voiceStateView()->characterTable, -1, 256);
                    }
                    if (getStatusHeader()->pressed & 8) {
                        pagedTableStepCursorUnmasked(&voiceStateView()->characterTable, 1, 256);
                    }
                    if (getStatusHeader()->pressed & 0xc) {
                        seVoiceStartDefault(1);
                    }
                }
                if (voiceStateView()->stage == 1) {
                    if (getStatusHeader()->pressed & 0x80) {
                        voiceStateView()->stage = 2;
                        seVoiceStartDefault(6);
                        seVoicePlayAndSetup();
                    }
                }
            }
        } break;
        case 1: {
            s32 roll;
            s32 remainingSpan;
            choicePromptUpdate(&voiceStateView()->prompt, 0);
            if (statusHeaderIsReadyMode40()) {
                seVoiceListBuild(voiceStateView()->phase, 0);
                voiceStateView()->subState = 0;
                seVoiceStartDefault(8);
                seVoicePlayAndSetup();
                if ((voiceStateView()->voiceFlags & 2) == 0) {
                    sheetSetIndex(
                        messageTextGet((voiceStateView()->voiceFlags & 1) ? 111 : 109));
                } else {
                    sheetSetIndex(voiceStateView()->sheetBlock);
                }
            } else if (statusHeaderIsReadyMode20()) {
                voiceStateView()->subState = 2;
                clampedCounterInit(&voiceStateView()->prompt, 0);
                sheetSetIndex(messageTextGet(113));
                seVoiceStartDefault(2);
            } else {
                oldTimer = voiceStateView()->timer;
                if (getStatusHeader()->repeated & 0x1000) {
                    voiceStateView()->timer += 1;
                }
                if (getStatusHeader()->repeated & 0x4000) {
                    voiceStateView()->timer -= 1;
                }
                if (getStatusHeader()->repeated & 0x2000) {
                    voiceStateView()->timer += 10;
                }
                if (getStatusHeader()->repeated & 0x8000) {
                    voiceStateView()->timer -= 10;
                }
                if (voiceStateView()->timer <= 0) {
                    voiceStateView()->timer = subState;
                }
                if (voiceStateView()->voiceFlags & 1) {
                    if (ownedBase < voiceStateView()->timer) {
                        voiceStateView()->timer = ownedBase;
                    }
                } else {
                    remainingSpan = ownedLimit - ownedBase;
                    roll = itemCountGet(10, 0);
                    if (remainingSpan < voiceStateView()->timer) {
                        voiceStateView()->timer = remainingSpan;
                    }
                    if (unitPrice != 0 && roll < unitPrice * voiceStateView()->timer) {
                        voiceStateView()->timer = roll / unitPrice;
                    }
                }
                if (oldTimer != voiceStateView()->timer) {
                    seVoiceStartDefault(1);
                } else if (getStatusHeader()->pressed & 0xf000) {
                    seVoiceStartDefault(3);
                }
            }
        } break;
        case 2: {
            s32 roll;
            s32 remainingSpan;
            if (choicePromptUpdate(&voiceStateView()->prompt, 1) != 0) {
                if (voiceStateView()->prompt.state == 0) {
                    roll = itemCountGet(voiceStateView()->bitRowIndex, selectedKey);
                    if (voiceStateView()->voiceFlags & 1) {
                        roll -= voiceStateView()->timer;
                        if (roll < 0) {
                            roll = 0;
                        }
                        itemCountSet(voiceStateView()->bitRowIndex, selectedKey, roll);
                        {
                            s32 price = unitPrice >> 1;

                            inventoryMoneyAdd(price * voiceStateView()->timer);
                        };
                    } else {
                        roll += voiceStateView()->timer;
                        if (roll > ownedLimit) {
                            roll = ownedLimit;
                        }
                        itemCountSet(voiceStateView()->bitRowIndex, selectedKey, roll);
                        {
                            s32 price = -unitPrice;

                            inventoryMoneyAdd(price * voiceStateView()->timer);
                        };
                    }
                    seVoiceListBuild(voiceStateView()->phase, 0);
                    voiceStateView()->subState = 0;
                    seVoiceStartDefault(29);
                    if ((voiceStateView()->voiceFlags & 2) == 0) {
                        sheetSetIndex(messageTextGet(
                            (voiceStateView()->voiceFlags & 1) ? 111 : 109));
                    } else {
                        sheetSetIndex(voiceStateView()->sheetBlock);
                    }
                    voiceStateView()->resetFlag = 1;
                } else {
                    voiceStateView()->subState = 1;
                    sheetSetIndex(
                        messageTextGet((voiceStateView()->voiceFlags & 1) ? 112 : 110));
                    seVoiceStartDefault(8);
                }
            }
        } break;
        }
        break;
    }

    stepValueTowardTarget(voiceStateView()->stepValue0);
    stepValueTowardTarget(voiceStateView()->stepValue1);
    stepValueTowardTarget(voiceStateView()->stepValue2);
    keyGuideUpdate();
    if (voiceStateView()->level < 255) {
        voiceStateView()->level += gVsyncsPerFrame << 1;
        if (voiceStateView()->level == 80) {
            xglPadSetRepeat(0, 0xf000, 10, 3);
        }
    }
    if (voiceStateView()->level >= 65) {
        sheetUpdate();
    }
    if (getStatusHeader()->pressed & 0x10) {
        seVoiceStartDefault(7);
        voiceStateView()->endFlag = 1;
    }
}

s32 statusHeaderTestFlags();
void sefFlagSetBit26(void);
void swapWordsSendCommand();
void completionCallbackAdd();
void swapWordsRestore();

/* Runs the voice screen until endFlag is set, sends the end command and returns resetFlag. */
s32 seVoiceScreenRun(void) {
    s32 commandWords[5];

    do {
        seVoiceScreenUpdate();
        if (statusHeaderTestFlags() != 0) {
            sefFlagSetBit26();
            ((SeVoiceScreenView *) gSeVoiceState)->endFlag = 2;
        }
        if (((SeVoiceScreenView *) gSeVoiceState)->endFlag != 0) {
            swapWordsSendCommand(((SeVoiceScreenView *) gSeVoiceState)->endFlag == 2 ? 30 : 5);
        }
        completionCallbackAdd(seVoiceScreenDraw);
        statusBlockFrameUpdate();
    } while (((SeVoiceScreenView *) gSeVoiceState)->endFlag == 0);
    swapWordsRestore();
    if (((SeVoiceScreenView *) gSeVoiceState)->endFlag == 2) {
        memset(commandWords, 0, 20);
        commandWords[4] = 128;
        scratchpadSendCmd23Mode0(commandWords);
    }
    return (s8) ((SeVoiceScreenView *) gSeVoiceState)->resetFlag;
}

u8 gEquipKindTypes[16] = { 0x04, 0x02, 0x01, 0x00 };
