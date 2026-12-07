#include "common.h"
#include "main/mcSaveImage.h"
#include "main/gameLoopRuntime.h"
#include "main/sefEffectRuntime.h"

/* Adds amount to the money and stores the sum clamped to 0..INVENTORY_MONEY_MAX. */
int inventoryMoneyAdd(int amount) {
    int money;

    money = itemCountGet(INVENTORY_KIND_MONEY, 0) + amount;
    if (money > INVENTORY_MONEY_MAX) {
        amount = INVENTORY_MONEY_MAX;
    } else if (money < 0) {
        amount = 0;
    } else {
        amount = money;
    }
    return itemCountSet(INVENTORY_KIND_MONEY, 0, amount);
}

void *memset(void *destination, int value, unsigned int count);

/* Empties the ring of recently obtained items kept in the save image: both indices to 0 and every slot cleared. */
void xglMcAgedEntriesReset(void) {
    gSaveImage.ringWriteIndex = 0;
    gSaveImage.ringCursor = 0;
    memset(gSaveImage.agedEntries, 0, sizeof(gSaveImage.agedEntries));
}

/* Returns the slot of the recent-item ring that holds the entry (category, itemId), or -1 when no slot does. */
int xglMcAgedEntriesFind(int category, int itemId) {
    s32 slot;

    for (slot = 0; slot < XGL_MC_AGED_ENTRY_COUNT; slot++) {
        if (gSaveImage.agedEntries[slot].category == category &&
            gSaveImage.agedEntries[slot].itemId == itemId) {
            return slot;
        }
    }
    return -1;
}

/* Records (category, itemId) as the newest recent item. An entry already in the ring is moved to the newest slot: the
   other entries are compacted towards the end of the ring and the free slots at its start are cleared. */
void xglMcAgedEntriesPush(int category, int itemId) {
    AgedEntry entry;
    AgedEntry compacted[XGL_MC_AGED_ENTRY_COUNT];
    s32 slot;
    s32 age;
    s32 found;

    if (category > 0 && category < 8 && itemId != 0) {
        found = xglMcAgedEntriesFind(category, itemId);
        if (found != -1) {
            if (found == gSaveImage.ringCursor) {
                return;
            }
            if (found != gSaveImage.ringWriteIndex) {
                slot = XGL_MC_AGED_ENTRY_COUNT - 1;
                for (age = 0; age < XGL_MC_AGED_ENTRY_COUNT; age++) {
                    entry = *xglMcTableGetAgedEntry(age);
                    if (entry.category != category || entry.itemId != itemId) {
                        compacted[slot] = entry;
                        slot--;
                    }
                }
                for (; slot >= 0; slot--) {
                    compacted[slot].category = 0;
                    compacted[slot].itemId = 0;
                }
                /* plain memcpy() compiled to a call; the original copies the ring inline */
                __builtin_memcpy(gSaveImage.agedEntries, compacted, sizeof(compacted));
                gSaveImage.ringCursor = XGL_MC_AGED_ENTRY_COUNT - 1;
                gSaveImage.ringWriteIndex = 0;
            }
        }
        gSaveImage.agedEntries[gSaveImage.ringWriteIndex].category = category;
        gSaveImage.agedEntries[gSaveImage.ringWriteIndex].itemId = itemId;
        gSaveImage.ringCursor = gSaveImage.ringWriteIndex;
        gSaveImage.ringWriteIndex++;
        if (gSaveImage.ringWriteIndex >= XGL_MC_AGED_ENTRY_COUNT) {
            gSaveImage.ringWriteIndex = 0;
        }
    }
}

/* Returns the slot of the recent-item ring written age entries before the newest one; age 0 is ringCursor itself. */
AgedEntry *xglMcTableGetAgedEntry(int age) {
    s32 ringIndex;

    ringIndex = (gSaveImage.ringCursor - age) + XGL_MC_AGED_ENTRY_COUNT;
    return &gSaveImage.agedEntries[ringIndex % XGL_MC_AGED_ENTRY_COUNT];
}

/* The image is checksummed on a by-value copy whose checksum field reads 1. */
int xglMcImageChecksum(SaveImage *image, int store) {
    SaveImage work;
    unsigned char *bytes;
    int i;
    u64 sum;
    u64 storedChecksum;

    work = *image;
    work.checksum = 1;
    storedChecksum = image->checksum;
    bytes = (unsigned char *) &work;
    sum = 0;
    for (i = 0; i < sizeof(work); i++) {
        sum += (u64) (unsigned char) ~*bytes++ * (i + 1);
    }
    sum = ~sum;
    if (store) {
        image->checksum = sum;
    } else if (storedChecksum != sum) {
        return 0;
    }
    return 1;
}

extern int gSavedBoostStock;
extern int gSavedBoostProgress;
extern unsigned char gDatabaseEntryFlags[];
extern unsigned char gModelViewerSeenFlags[];
extern unsigned char gSegmentDoorStates[];
extern u8 gEpisodeTwoBonusFlag;
void xglClockRead(XglClock *clock);
unsigned int xglClockDayTime2UInt(XglClock *clock_time);
void xglClockUInt2DayTime(XglClock *clock_time, unsigned int elapsed);
void soundDriverSetStreamMode(s32 streamEnable);

/* Stores the play time since the new-game clock, copies the roster, story state, battle, Database, model viewer and
 * Segment File tables into the image, notes the Episode II clear data flag and the clear mark, counts the save, stamps
 * formatMark and writes the checksum. kept: __builtin_memcpy, plain memcpy is emitted as a call. */
void xglMcImagePack(void) {
    XglClock now;
    SaveBattleState *battle;

    xglClockRead(&now);
    xglClockUInt2DayTime(&gSaveImage.playTime, xglClockDayTime2UInt(&now) - gSaveGameHeader.startTime);
    __builtin_memcpy(&gSaveImage.rosterTable, &gBattleRosterTable, sizeof(gBattleRosterTable));
    stateSave(&gSaveImage.savedState);
    battle = &gSaveImage.battle;
    __builtin_memcpy(battle->keySlots, gBattleKeySlots, sizeof(battle->keySlots));
    __builtin_memcpy(battle->expRecords, gExpRecords, sizeof(battle->expRecords));
    battle->savedBoostStock = gSavedBoostStock;
    battle->savedBoostProgress = gSavedBoostProgress;
    __builtin_memcpy(battle->partyRecords, partyRecordTable, sizeof(battle->partyRecords));
    __builtin_memcpy(battle->enemyRecords, enemyRecordTable, sizeof(battle->enemyRecords));
    __builtin_memcpy(&battle->statusBlock, &gBattleStatusBlock, sizeof(gBattleStatusBlock));
    __builtin_memcpy(gSaveImage.newGameClearedRegion157C, gDatabaseEntryFlags,
                     sizeof(gSaveImage.newGameClearedRegion157C));
    __builtin_memcpy(gSaveImage.newGameClearedRegion146D, gSegmentDoorStates,
                     sizeof(gSaveImage.newGameClearedRegion146D));
    __builtin_memcpy(gSaveImage.newGameClearedRegion147C, gModelViewerSeenFlags,
                     sizeof(gSaveImage.newGameClearedRegion147C));
    gSaveImage.episodeTwoBonusFlag = gEpisodeTwoBonusFlag;
    if (gGameLoopRuntimeStorage.flags & 0x8000000) {
        gSaveImage.clearMark = 1;
    }
    if (gGameLoopRuntimeStorage.placeNumber == 0x1DB0) {
        gSaveImage.map1DB0SaveCount++;
    }
    gSaveImage.formatMark = 1;
    if (gSaveImage.saveCount < XGL_MC_SAVE_COUNT_MAX) {
        gSaveImage.saveCount++;
    }
    xglMcImageChecksum(&gSaveImage, 1);
}

/* Moves the new-game clock back by the saved play time and copies every table xglMcImagePack packs back out; the
 * caller restores the state record. The Episode II clear data flag (gEpisodeTwoBonusFlag) is taken from the image when it is
 * clear in the game, otherwise the game's flag is written into the image. */
void xglMcImageUnpack(void) {
    XglClock now;
    unsigned int playTime;
    SaveBattleState *battle;

    xglClockRead(&now);
    playTime = xglClockDayTime2UInt(&gSaveImage.playTime);
    gSaveGameHeader.startTime = xglClockDayTime2UInt(&now) - playTime;
    __builtin_memcpy(&gBattleRosterTable, &gSaveImage.rosterTable, sizeof(gBattleRosterTable));
    battle = &gSaveImage.battle;
    __builtin_memcpy(gBattleKeySlots, battle->keySlots, sizeof(battle->keySlots));
    __builtin_memcpy(gExpRecords, battle->expRecords, sizeof(battle->expRecords));
    gSavedBoostStock = battle->savedBoostStock;
    gSavedBoostProgress = battle->savedBoostProgress;
    __builtin_memcpy(partyRecordTable, battle->partyRecords, sizeof(battle->partyRecords));
    __builtin_memcpy(enemyRecordTable, battle->enemyRecords, sizeof(battle->enemyRecords));
    __builtin_memcpy(&gBattleStatusBlock, &battle->statusBlock, sizeof(gBattleStatusBlock));
    __builtin_memcpy(gDatabaseEntryFlags, gSaveImage.newGameClearedRegion157C,
                     sizeof(gSaveImage.newGameClearedRegion157C));
    __builtin_memcpy(gSegmentDoorStates, gSaveImage.newGameClearedRegion146D,
                     sizeof(gSaveImage.newGameClearedRegion146D));
    __builtin_memcpy(gModelViewerSeenFlags, gSaveImage.newGameClearedRegion147C,
                     sizeof(gSaveImage.newGameClearedRegion147C));
    soundDriverSetStreamMode(gSaveImage.soundMode);
    if (gEpisodeTwoBonusFlag == 0) {
        gEpisodeTwoBonusFlag = gSaveImage.episodeTwoBonusFlag;
    } else if (gSaveImage.episodeTwoBonusFlag == 0) {
        gSaveImage.episodeTwoBonusFlag = 1;
    }
}

/* Labels of parts of the save image (play time, encoded thumbnail, shop bit rows, recent items, story tables, battle
   tables), each a zero-filled object in the original image. */
u64 gSavePlayTimeLabel = 0;
unsigned char gSaveThumbnailEncoded[4824] = { 0 };
unsigned char gShopSeenItems[216] = { 0 };
unsigned char gSaveRecentItems[1072] = { 0 };
unsigned char gSaveStoryTables[2656] = { 0 };
unsigned char gSaveBattleTables[69144] = { 0 };

int gSavedBoostStock = 0;
int gSavedBoostProgress = 0;
