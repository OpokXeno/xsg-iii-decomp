/*
 * OV02 original TU 22: 0x00a8a110..0x00a8abb0 (19 functions)
 */
#include "common.h"
#include "main/sceneStateLayout.h"
#include "ov02/battle_data_records.h"
#include "ov02/exp_record.h"
#include "ov02/battle_inventory.h"
#include "ov02/battle_text.h"
#include "ov02/command_usable.h"
#include "ov02/data_vpad.h"
#include "ov02/calc_hit.h"
#include "ov02/unit_tbl.h"
#include "ov02/battle_menu.h"
#include "ov02/calc.h"
#include "ov02/battle_roster.h"
#include "ov02/cursor_memory.h"

/* First scene slot of the panels filled by vpadReservePanelsUpdate (kept: the scene index, not proven). */
#define BATTLE_PANEL_SCENE_SLOT_BASE 6

extern s8 gVPadSlotIds[];
s32 hudCommandListOpen(s32 mode);
s32 mrPackModeBAppendLatchRecords();
s32 sceneStateDispatch();

extern VPadMenuSlot battleSlotRecords[];

/* Builds the Arts menu: one line per Arts entry flagged for the unit (entry ids up to 0x58, kept: count not proven),
 * then selects scene plane 2 and dispatches the scene state. */
void vpadArtsMenuBuild(BattleUnit *battleUnit)
{
    s32 entryNumber;
    s32 previousEntry;
    s32 activeSlotCount;
    char *nameText;
    char *helpText;
    s32 slotCost;
    s32 isUsable;
    CombatCommand *entryCommand;
    VPadMenuSlot *menuLine;
    activeSlotCount = 0;
    previousEntry = 0;
    menuLine = battleSlotRecords;
    do
    {
        entryNumber = previousEntry + 1;
        if (techAttackIsLearned(battleUnit->stats->lookupKey, entryNumber) != 0)
        {
            entryCommand = battleArtsEntryGet(entryNumber);
            slotCost = entryCostGet(battleUnit, entryCommand);
            nameText = battleArtsEntryTextGet(entryNumber, 0);
            menuLine->name = nameText;
            helpText = battleArtsEntryTextGet(entryNumber, 1);
            menuLine->cost = slotCost;
            menuLine->help = helpText;
            isUsable = unitTechAttackUsable(battleUnit, entryNumber);
            gVPadSlotIds[activeSlotCount] = entryNumber;
            activeSlotCount += 1;
            menuLine->isUsable = isUsable;
            menuLine += 1;
        }
        previousEntry = entryNumber;
    }
    while (previousEntry < 0x58);
    mrPackModeBAppendLatchRecords(battleSlotRecords, activeSlotCount);
    hudCommandListOpen(2);
    sceneStateDispatch(cursorMemoryGet(battleUnit, BATTLE_MENU_ITEM)->line);
}

/* Returns the entry id picked in the Arts menu (0 when the line is not usable) and targets it. */
s8 vpadArtsMenuSelect(BattleUnit *battleUnit)
{
    s32 menuIndex;

    menuIndex = vpadMenuInput();
    if (battleSlotRecords[menuIndex].isUsable != 0) {
        cursorMemorySet(battleUnit, BATTLE_MENU_ITEM, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void hudCommandListClose(void);

/* Closes the Arts menu: clears state flag 0x0002 (hudCommandListClose). vpadArtsMenuClose to vpadSmallMenuClose are six identical bodies, one after each menu. */
void vpadArtsMenuClose(void) {
    hudCommandListClose();
}

/* Builds the Ether menu: one line per Ether entry flagged for the unit (entry ids up to 0x57, kept: count not proven). */
void vpadEtherMenuBuild(BattleUnit *battleUnit)
{
    s32 entryNumber;
    s32 previousEntry;
    s32 activeSlotCount;
    char *nameText;
    char *helpText;
    s32 slotCost;
    s32 isUsable;
    CombatCommand *entryCommand;
    VPadMenuSlot *menuLine;
    activeSlotCount = 0;
    previousEntry = 0;
    menuLine = battleSlotRecords;
    do
    {
        entryNumber = previousEntry + 1;
        if (etherIsLearned(battleUnit->stats->lookupKey, entryNumber) != 0)
        {
            entryCommand = battleEtherEntryGet(entryNumber);
            slotCost = entryCostGet(battleUnit, entryCommand);
            nameText = battleEtherEntryTextGet(entryNumber, 0);
            menuLine->name = nameText;
            helpText = battleEtherEntryTextGet(entryNumber, 1);
            menuLine->cost = slotCost;
            menuLine->help = helpText;
            isUsable = unitEtherUsable(battleUnit, entryNumber);
            gVPadSlotIds[activeSlotCount] = entryNumber;
            activeSlotCount += 1;
            menuLine->isUsable = isUsable;
            menuLine += 1;
        }
        previousEntry = entryNumber;
    }
    while (previousEntry < 0x57);
    mrPackModeBAppendLatchRecords(battleSlotRecords, activeSlotCount);
    hudCommandListOpen(3);
    sceneStateDispatch(cursorMemoryGet(battleUnit, BATTLE_MENU_SLOT)->line);
}

/* Returns the entry id picked in the Ether menu (0 when the line is not usable) and targets it. */
s8 vpadEtherMenuSelect(BattleUnit *battleUnit)
{
    s32 menuIndex;

    menuIndex = vpadMenuInput();
    if (battleSlotRecords[menuIndex].isUsable != 0)
    {
        cursorMemorySet(battleUnit, BATTLE_MENU_SLOT, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void vpadEtherMenuClose(void) {
    hudCommandListClose();
}

/* Builds the item menu: entries with a count above 0 whose readyFlags has both bits of mask 0xA
 * (entry ids up to 0x40, kept: count and mask not proven). */
void vpadBattleItemMenuBuild(BattleUnit *battleUnit)
{
    s32 entryNumber;
    s32 previousEntry;
    s32 activeSlotCount;
    char *nameText;
    char *helpText;
    s32 slotCost;
    s32 isUsable;
    VPadMenuSlot *menuLine;

    activeSlotCount = 0;
    previousEntry = 0;
    menuLine = battleSlotRecords;
    do
    {
        entryNumber = previousEntry + 1;
        slotCost = battleItemCountGet(entryNumber);
        if (slotCost > 0)
        {
            if ((battleItemRecordGet(entryNumber)->readyFlags & 0xA) == 0xA)
            {
                nameText = battleItemRecordTextGet(entryNumber, 0);
                menuLine->name = nameText;
                helpText = battleItemRecordTextGet(entryNumber, 1);
                menuLine->cost = slotCost;
                menuLine->help = helpText;
                isUsable = unitItemUsable(battleUnit, entryNumber);
                gVPadSlotIds[activeSlotCount] = entryNumber;
                activeSlotCount += 1;
                menuLine->isUsable = isUsable;
                menuLine += 1;
            }
        }
        previousEntry = entryNumber;
    }
    while (previousEntry < 0x40);
    mrPackModeBAppendLatchRecords(battleSlotRecords, activeSlotCount);
    hudCommandListOpen(5);
    sceneStateDispatch(cursorMemoryGet(battleUnit, BATTLE_MENU_BATTLE_SLOT)->line);
}

/* Returns the entry id picked in the item menu (0 when the line is not usable) and targets it. */
s8 vpadBattleItemMenuSelect(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInput();
    if (battleSlotRecords[menuIndex].isUsable != 0) {
        cursorMemorySet(battleUnit, BATTLE_MENU_BATTLE_SLOT, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void vpadBattleItemMenuClose(void) {
    hudCommandListClose();
}

/* One line of the action menu: a VPadMenuSlot with the level added. */
typedef struct BattleSlotLevelRecord {
    char *name;                         /* +0x00 */
    char *help;                         /* +0x04 */
    s32 cost;                           /* +0x08 */
    s32 level;                          /* +0x0C */
    s32 isUsable;                       /* +0x10 */
} BattleSlotLevelRecord;

/* The action menu lines (vpadActionMenuBuild). */
extern BattleSlotLevelRecord gVPadActionSlots[];

s32 mrPackModeBAppendWideRecords();

/* Builds the action menu: each held action key (ids 1..0x36) becomes a line. Ids 0x11 and 0x15 take the slot
 * level, the others the clamped level. */
void vpadActionMenuBuild(BattleUnit *battleUnit)
{
    s32 actionNumber;
    s32 lineCount;
    s32 cost;
    s32 level;
    s32 i;

    lineCount = 0;
    /* kept: action ids 1..0x36 (the lineCount is not proven as a table size). */
    for (i = 0; i < 0x36; i++) {
        actionNumber = i + 1;
        if (specialAttackIsLearned(battleUnit->stats->lookupKey, actionNumber) != 0) {
            cost = entryCostGet(battleUnit, battleSpecialEntryGet(actionNumber));
            if (actionNumber == 0x11 || actionNumber == 0x15) {
                level = slotLevelGet(battleUnit->stats->lookupKey);
            } else {
                level = specialAttackLevelGet(battleUnit->stats->lookupKey, actionNumber);
            }
            gVPadActionSlots[lineCount].name = battleSpecialEntryTextGet(actionNumber, 0);
            gVPadActionSlots[lineCount].help = battleSpecialEntryTextGet(actionNumber, 1);
            gVPadActionSlots[lineCount].cost = cost;
            gVPadActionSlots[lineCount].level = level;
            gVPadActionSlots[lineCount].isUsable = unitSpecialAttackUsable(battleUnit, actionNumber);
            gVPadSlotIds[lineCount] = actionNumber;
            lineCount++;
        }
    }
    mrPackModeBAppendWideRecords(gVPadActionSlots, lineCount);
    hudCommandListOpen(4);
    sceneStateDispatch(cursorMemoryGet(battleUnit, BATTLE_MENU_ACTION)->line);
}

/* Returns the action id picked in the action menu (0 when the line is not usable) and targets it. */
s8 vpadActionMenuSelect(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInputVertical();
    if (gVPadActionSlots[menuIndex].isUsable != 0) {
        cursorMemorySet(battleUnit, BATTLE_MENU_ACTION, menuIndex, gVPadSlotIds[menuIndex]);
        return gVPadSlotIds[menuIndex];
    }
    return 0;
}

void vpadActionMenuClose(void) {
    hudCommandListClose();
}

/* Unit keys of the reserve panels (vpadReservePanelsUpdate). */
static s32 battleSlotValues[10];

void sceneSlotParamApply(int slotIndex, VPadStatSnapshot *slotParams);

/* Applies an empty snapshot to the four panel scene slots from BATTLE_PANEL_SCENE_SLOT_BASE, then one snapshot per
 * reserve unit of battleSlotValues. Selects plane 7. */
void vpadReservePanelsUpdate(BattleUnit *battleUnit)
{
    VPadStatSnapshot snapshot;
    BattleUnit reserveUnit;
    s32 i;
    s32 reserveCount;
    s32 reserveIndex;
    s32 panelIndex;
    BattleStats *reserveStats;

    snapshot.name = 0;
    for (i = 0; i < 4; i++) {
        sceneSlotParamApply(i + BATTLE_PANEL_SCENE_SLOT_BASE, &snapshot);
    }

    panelIndex = 0;
    reserveCount = reserveMembersGet(battleUnit, battleSlotValues);
    for (reserveIndex = 0; reserveIndex < reserveCount; reserveIndex++) {
        if (battleSlotValues[reserveIndex] != 0) {
            reserveStats = battleEntryFindByKey(battleSlotValues[reserveIndex]);
            if (reserveStats == 0) {
                reserveStats = battleEntrySlot(battleSlotValues[reserveIndex]);
            }
            reserveUnit.stats = reserveStats;
            vpadStatSnapshotFill(&reserveUnit, &snapshot);
            sceneSlotParamApply(panelIndex + BATTLE_PANEL_SCENE_SLOT_BASE, &snapshot);
            panelIndex++;
        }
    }

    hudCommandListOpen(7);
}

/* Returns the battleSlotValues entry at the vertical menu cursor. */
s32 activeSlotGetValue(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInputVertical();
    return battleSlotValues[menuIndex];
}

void vpadReserveMenuClose(void) {
    hudCommandListClose();
}

/* Builds the small menu from the robo key table of the unit: keys 0..6 (kept: limit 7) that are nonzero. */
void buildSmallSlotTable(BattleUnit *battleUnit)
{
    s16 chunkedId;
    char *nameText;
    s32 keyIndex;
    s32 smallSlotCount;
    s8 *slotIdEntry;
    s16 *slotIdSource;
    VPadMenuSlot *menuLine;
    menuLine = battleSlotRecords;
    keyIndex = 0;
    smallSlotCount = 0;
    do
    {
        /* element address kept in a pointer local: base first, as in the original */
        slotIdSource = unitCommandListGet(battleUnit->stats->lookupKey) + keyIndex;
        chunkedId = *slotIdSource;
        if (chunkedId != 0)
        {
            nameText = battleChunkedEntryTextGet(chunkedId, 0);
            menuLine->help = 0;
            menuLine->name = nameText;
            slotIdEntry = &gVPadSlotIds[smallSlotCount];
            menuLine->cost = 0;
            smallSlotCount += 1;
            menuLine->isUsable = 1;
            menuLine += 1;
            *slotIdEntry = keyIndex;
        }
        keyIndex += 1;
    }
    while (keyIndex < 7);
    mrPackModeBAppendLatchRecords(battleSlotRecords, smallSlotCount);
    hudCommandListOpen(4);
}

/* Returns the 1-based entry at the vertical menu cursor, 0 when the line is not usable. */
s32 activeSlotGetNumber(BattleUnit *battleUnit) {
    s32 menuIndex;

    menuIndex = vpadMenuInputVertical();
    if (battleSlotRecords[menuIndex].isUsable == 0) {
        return 0;
    }
    return gVPadSlotIds[menuIndex] + 1;
}

void vpadSmallMenuClose(void) {
    hudCommandListClose();
}

/* Shows the name text of one command on the scene layout. action->kind picks the table: 0 chunked (robo key
 * table), BATTLE_MENU_ITEM, BATTLE_MENU_SLOT, BATTLE_MENU_BATTLE_SLOT, BATTLE_MENU_ACTION. drawFlagB follows the
 * block phase. */
void unitShowCommandName(BattleUnit *battleUnit, s32 entryNumber, CombatCommand *action)
{
    char *text;
    s32 drawFlagB;
    s16 *keyEntry;

    switch (action->kind) {
    case 0:
        keyEntry = unitCommandListGet(battleUnit->stats->lookupKey) + entryNumber;
        text = battleChunkedEntryTextGet(*keyEntry, 0);
        break;
    case BATTLE_MENU_ITEM:
        text = battleArtsEntryTextGet(entryNumber, 0);
        break;
    case BATTLE_MENU_SLOT:
        text = battleEtherEntryTextGet(entryNumber, 0);
        break;
    case BATTLE_MENU_ACTION:
        text = battleSpecialEntryTextGet(entryNumber, 0);
        break;
    case BATTLE_MENU_BATTLE_SLOT:
        text = battleItemRecordTextGet(entryNumber, 0);
        break;
    default:
        text = 0;
        break;
    }
    if (text == 0) {
        return;
    }
    switch (battleRecordBlockGet()->phase) {
    case 1:
        drawFlagB = 3;
        break;
    case 2:
        drawFlagB = 2;
        break;
    case 3:
        drawFlagB = 1;
        break;
    default:
        drawFlagB = 0;
        break;
    }
    captionShow(text, drawFlagB, (battleUnit->stats->lookupKey < BATTLE_UNIT_COUNT) ? 2 : 1);
}

/* .bss: the uninitialized data of this file, in address order. */
VPadMenuSlot battleSlotRecords[256];
BattleSlotLevelRecord gVPadActionSlots[256];
s8 gVPadSlotIds[256];
static s32 battleSlotValues[10];
u64 gCursorMemory[15];
u64 gCursorMemorySharedEntry[1];
