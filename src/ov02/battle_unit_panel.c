/*
 * OV02 original TU 21: 0x00a89f50..0x00a8a110 (7 functions)
 */
#include "common.h"
#include "main/battle_shared.h"
#include "shared.h"
#include "ov02/battle_turn_order.h"
#include "ov02/robo.h"
#include "ov02/battle_unit_panel.h"

void hudTargetPanelSetVisible(s32 bitOn);
void hudReticlesSetVisible(s32 bitOn);

/* Turns on the two block flags 0x40 and 0x1000 of the scene state. */
void sceneEnableBlockFlags(void) {
    hudReticlesSetVisible(1);
    hudTargetPanelSetVisible(1);
}

void sceneFlagsClearSlots(void);

/* Turns both block flags off and clears the scene slots. */
void sceneDisableBlockFlags(void) {
    hudReticlesSetVisible(0);
    hudTargetPanelSetVisible(0);
    sceneFlagsClearSlots();
}

void reticlePoint(s32 actorHandle, s32 level);
void sceneIndexFlagSet(s32 slotNumber);
void sceneRecordFlagSet(s32 recordNumber);

/*
 * Highlights the panel of one unit: sets its actor level, flags its slot number in the unit
 * list and its record in the table grid. The slot number counts the present units before it.
 */
void vpadUnitPanelHighlight(BattleUnit *panelUnit)
{
    s32 slotNumber = 0;
    s32 i;
    s32 column;
    BattleUnit *candidate;

    reticlePoint((s32) panelUnit->motionActor, (panelUnit->stats->lookupKey < BATTLE_UNIT_COUNT) * 2);
    for (i = 0; i < battleUnitCount(); i++) {
        candidate = battleUnitGet(i);
        if (candidate != 0) {
            if (candidate == panelUnit) {
                sceneIndexFlagSet(slotNumber++);
            } else {
                slotNumber++;
            }
        }
    }
    /* kept: 2 rows; the row count of the grid is not proven here. */
    for (i = 0; i < 2; i++) {
        for (column = 0; column < BATTLE_TABLE_COLUMN_COUNT; column++) {
            candidate = boostGridCellGet(i, column);
            if (candidate != 0 && candidate == panelUnit) {
                sceneRecordFlagSet((panelUnit->stats->lookupKey < BATTLE_UNIT_COUNT) ^ 1);
            }
        }
    }
}

/* Clears the scene slots, then highlights the unit's panel. */
void sceneResetAndRun(BattleUnit *panelUnit) {
    sceneFlagsClearSlots();
    vpadUnitPanelHighlight(panelUnit);
}

/* Clears the scene slots and enables the motion actor of one unit at level 1. */
void sceneActorResetFlags(BattleUnit *sceneUnit) {
    sceneFlagsClearSlots();
    reticlePoint((s32) sceneUnit->motionActor, 1);
}

/* Clears the scene slots only. */
void sceneResetBlockFlags(void) {
    sceneFlagsClearSlots();
}

/* Highlights the panel of one unit (vpadUnitPanelHighlight without clearing the slots). */
void sceneRunDefault(BattleUnit *panelUnit) {
    vpadUnitPanelHighlight(panelUnit);
}
