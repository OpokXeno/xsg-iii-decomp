/*
 * OV02 original TU 42: 0x00a8ed30..0x00a8ee98 (8 functions): one-line wrappers that pass a unit's table slot to the camera shot submitters of main
 */
#include "common.h"
#include "shared.h"
#include "ov02/unit_tbl.h"
#include "ov02/robo.h"
#include "ov02/unit_target_submit.h"

s32 camShotSubmitTargetPrimary(s16 targetId);

/* Starts the camera shot list of camShotSubmitTargetPrimary for the unit's table slot. */
void unitCamShotTargetPrimary(BattleUnit *targetBattleUnit) {
    camShotSubmitTargetPrimary(targetBattleUnit->stats->tblSlot);
}

s32 camShotSubmitTargetSecondary(s16 targetId);

/* Starts the camera shot list of camShotSubmitTargetSecondary for the unit's table slot. */
void unitCamShotTargetSecondary(BattleUnit *targetBattleUnit) {
    camShotSubmitTargetSecondary(targetBattleUnit->stats->tblSlot);
}

s32 camShotSubmitTargetLatched(s16 targetId);

/* Starts the camera shot list of camShotSubmitTargetLatched for the unit's table slot. */
void unitCamShotTargetLatched(BattleUnit *targetBattleUnit) {
    camShotSubmitTargetLatched(targetBattleUnit->stats->tblSlot);
}

s32 camShotSubmitTargetLatchedSecond(s16 targetId);

/* Starts the camera shot list of camShotSubmitTargetLatchedSecond for the unit's table slot. */
void unitCamShotTargetLatchedSecond(BattleUnit *targetBattleUnit) {
    camShotSubmitTargetLatchedSecond(targetBattleUnit->stats->tblSlot);
}

s32 camShotSubmitTargetIfSet(s16 targetId);

/* Starts the camera shot list of camShotSubmitTargetIfSet for the unit's table slot, when the unit is not null. */
void unitCamShotTargetIfSet(BattleUnit *targetBattleUnit) {
    if (targetBattleUnit != 0) {
        camShotSubmitTargetIfSet(targetBattleUnit->stats->tblSlot);
    }
}

s32 camShotSubmitNotAllFlagged(void);
s32 camShotSubmitAllFlagged(void);

/* Starts the all-flagged shot list when every non-null unit of side 0 has targeting flag 0x4000, else the not-all-flagged list. */
void unitCamShotAllFlagged(void) {
    BattleUnit **units;
    s32 battleUnitCount;
    s32 allFlagged;
    BattleUnit **cursor;
    s32 remaining;
    BattleUnit *battleUnit;

    battleUnitCount = unitTblGet(0, &units);
    allFlagged = 1;
    if (battleUnitCount > 0) {
        cursor = units;
        remaining = battleUnitCount;
        do {
            battleUnit = *cursor;
            cursor += 1;
            if (battleUnit != 0) {
                allFlagged = !(battleUnit->targetingFlags & 0x4000) ? 0 : allFlagged;
            }
            remaining -= 1;
        } while (remaining != 0);
    }
    if (allFlagged != 0) {
        camShotSubmitAllFlagged();
        return;
    }
    camShotSubmitNotAllFlagged();
}

s32 camShotFinishScene(void);

/* Ends the camera shot sequence through camShotFinishScene. */
void unitCamShotFinish(void) {
    camShotFinishScene();
}

s32 camShotSubmitTargetTertiary(s16 targetId);

/* Starts the camera shot list of camShotSubmitTargetTertiary for the unit's table slot. */
void unitCamShotTargetTertiary(BattleUnit *targetBattleUnit) {
    camShotSubmitTargetTertiary(targetBattleUnit->stats->tblSlot);
}
