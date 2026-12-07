/*
 * OV04 original TU 4: 0x00a870a8..0x00a8deb0 (40 functions)
 */
#include "common.h"
#include "main/nml_model_set.h"
#include "ov04/get.h"
#include "ov04/board.h"
#include "ov04/effect_record.h"
#include "ov04/libc.h"
#include "ov04/actor.h"
#include "ov04/board_play.h"
#include "ov04/board_setup.h"
#include "ov04/menus.h"
#include "ov04/transform_pool.h"
#include "ov04/hud.h"
#include "ov04/backgroundModel.h"
#include "ov04/options.h"
#include "ov04/text_util.h"
#include "ov04/board_script.h"
#include "ov04/voice.h"
#include "ov04/minigame_main.h"
#include "ov04/option_state.h"
#include "ov04/pad.h"
#include "ov04/main_calls.h"
#include "main/xgl_cd.h"

s32 boardCheckSpaceAbove(EntryCoord *coord, s16 cellValue);
s32 boardCheckHeadroomBelow(EntryCoord *coord);
s32 boardCheckNeighbourFacing(EntryCoord *coord, s16 cellValue);
s32 boardCheckSlopeExit(EntryCoord *coord, s16 cellValue);
s16 boardFindFreeLift(void);
s32 boardPlaceLift(EntryCoord *coord, s16 cellValue);
s32 actorTableOverlapsCell(s16 actorIndex, EntryCoord *coord);
s16 transformPoolFindAt(EntryCoord *coord);
s32 boardRemoveCell(EntryCoord *coord);

/* Message ids passed to boardEditorShowMessage (board editor messages), named after the condition that raises them. */
#define MESSAGE_LIMIT_KIND_A_AND_D 0x21F
#define MESSAGE_LIMIT_KIND_C 0x220
#define MESSAGE_LIMIT_KIND_D 0x221
#define MESSAGE_NO_FREE_LIFT 0x222
#define MESSAGE_CURSOR_OUT_OF_BOARD 0x223
#define MESSAGE_TARGET_OUT_OF_BOARD 0x224
#define MESSAGE_TARGET_TOO_FAR 0x225
#define MESSAGE_TARGET_OCCUPIED 0x226
#define MESSAGE_TARGET_ABOVE_KIND_C 0x227
#define MESSAGE_TARGET_ABOVE_KIND_D 0x228
#define MESSAGE_TARGET_AXIS_LOCKED 0x229
#define MESSAGE_COUNTER_A_AT_MAXIMUM 0x22A
#define MESSAGE_COUNTER_A_AT_MINIMUM 0x22B
#define MESSAGE_COUNTER_B_AT_MAXIMUM 0x22C
#define MESSAGE_COUNTER_B_AT_MINIMUM 0x22D
#define MESSAGE_LOCKED_CELL_PLACE 0x230
#define MESSAGE_LOCKED_CELL_COPY 0x231
#define MESSAGE_LOCKED_CELL_ERASE 0x232
#define MESSAGE_NO_KIND_C 0x219
#define MESSAGE_HEADROOM_BLOCKED 0x21B
#define MESSAGE_SPACE_ABOVE_TAKEN 0x21C
#define MESSAGE_NEIGHBOUR_FACING 0x21D
#define MESSAGE_SLOPE_EXIT_TAKEN 0x21E

/* Cell kinds of gBoardTable->cells, by the ranges the placed-kind counters and the lift code use: kinds A and D
   count in placedKindAD, C in placedKindC, D also in placedKindD; 6..13 are lifts; 2..5 are slopes. */
#define BOARD_KIND_A_FIRST 1
#define BOARD_KIND_A_LAST 5
#define BOARD_KIND_SLOPE_FIRST 2
#define BOARD_KIND_SLOPE_LAST 5
#define BOARD_KIND_LIFT_FIRST 6
#define BOARD_KIND_LIFT_LAST 13
#define BOARD_KIND_C_FIRST 14
#define BOARD_KIND_C_LAST 18
#define BOARD_KIND_D_FIRST 19
#define BOARD_KIND_D_LAST 23
/* Cells on a lift's path (kind 24): the cursor cannot place, copy or erase them. */
#define BOARD_KIND_LOCKED 24
/* A kind 1 block with another kind 1 block on top of it (next row) uses the model BOARD_MODEL_STACKED_OFFSET after its plain model. */
#define BOARD_MODEL_STACKED_OFFSET 7

/* Local constants of this file: the limits and counts of the board editor and the board kinds. */
/* board editor limits on placed cells (placedKindAD, placedKindC, placedKindD) */
#define PLACED_LIMIT_KIND_AD 150
#define PLACED_LIMIT_KIND_C 4
#define PLACED_LIMIT_KIND_D 20
/* a plain kind 1 block; a block with another block above it uses the stacked model */
#define BOARD_KIND_BLOCK 1
#define BOARD_KIND_C_COUNT (BOARD_KIND_C_LAST - BOARD_KIND_C_FIRST + 1)
#define BOARD_KIND_D_COUNT (BOARD_KIND_D_LAST - BOARD_KIND_D_FIRST + 1)
/* entries of gBoardCellKindTable, and the four horizontal directions of the board */
#define BOARD_CELL_KIND_COUNT 25
#define BOARD_DIRECTION_COUNT 4
/* the model sets of the cell kinds: kind 1 is BOARD_MODEL_BLOCK_BASE + variant, kinds 2..5 variant + BOARD_MODEL_SLOPE_BASE */
#define BOARD_MODEL_BLOCK_BASE 1
#define BOARD_MODEL_SLOPE_BASE 15
#define BOARD_MODEL_VARIANT_LAST 6
/* the first model of the background of each stage group */
#define BACKGROUND_MODEL_BASE 45
/* the stage group of the board editor (stages 80..89) */
#define STAGE_GROUP_EDIT 8
#define STAGE_NUMBER_EDIT 80
/* transform kinds of the editor cursor and of the placement target marker */
#define CURSOR_MODEL_KIND 0x24
#define TARGET_MARKER_MODEL_KIND 0x25
/* the cursor pulses once every CURSOR_PULSE_FRAMES frames */
#define CURSOR_PULSE_FRAMES 32
/* the editor counters are two digits: 0..99 */
#define BOARD_COUNTER_LIMIT 100
/* frames a board load phase waits (boardLoadTimer) */
#define BOARD_LOAD_FRAMES 30
/* message ids of a cell entry are CELL_MESSAGE_ID_BASE + cachedCellEntry */
#define CELL_MESSAGE_ID_BASE 0x200
/* frames a lift lane stays raised or lowered before it changes state */
#define LIFT_TIMER_FRAMES 5
/* the direction keys: four per camera quadrant */
#define DIRECTION_KEYS_PER_QUADRANT 4
#define DIRECTION_KEY_QUADRANT_COUNT 4
#define DEGREES_PER_TURN 360
/* controller ports and speed levels */
#define CONTROLLER_PORT_COUNT 2
#define SPEED_LEVEL_COUNT 3
/* the twelve probe points of an actor box */
#define ACTOR_PROBE_POINTS 12
/* index of the stage copy board: boards stage + STAGE_CACHE_BOARD_BASE */
#define STAGE_CACHE_BOARD_BASE 2
/* word index of CellKindEntry.standable in the cell kind table */
#define BOARD_ENTRY_STANDABLE_WORD 2

/* Places cellValue on the board cell at coord. Returns 1 when placed, 0 when refused (a refusal shows its message). */
s32 boardPlaceCell(EntryCoord *coord, s16 cellValue) {
    s32 cellIndex = BOARD_CELL_INDEX(coord->cellGroupIndex, coord->rowIndex, coord->columnIndex);
    s16 currentCell = gBoardTable->cells[cellIndex];
    s32 actorIndex;

    if (currentCell == cellValue) {
        return 0;
    }
    if (boardCheckSpaceAbove(coord, cellValue) == 0) {
        return 0;
    }
    if (boardCheckHeadroomBelow(coord) == 0) {
        return 0;
    }
    if (boardCheckNeighbourFacing(coord, cellValue) == 0) {
        return 0;
    }
    if (boardCheckSlopeExit(coord, cellValue) == 0) {
        return 0;
    }
    if (!(currentCell >= BOARD_KIND_LIFT_FIRST && currentCell <= BOARD_KIND_LIFT_LAST) && (cellValue >= BOARD_KIND_LIFT_FIRST && cellValue <= BOARD_KIND_LIFT_LAST) && boardFindFreeLift() == -1) {
        boardEditorShowMessage(MESSAGE_NO_FREE_LIFT);
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
        return 0;
    }
    if (!(currentCell >= BOARD_KIND_A_FIRST && currentCell <= BOARD_KIND_A_LAST) && !(currentCell >= BOARD_KIND_D_FIRST && currentCell <= BOARD_KIND_D_LAST)
        && ((cellValue >= BOARD_KIND_A_FIRST && cellValue <= BOARD_KIND_A_LAST) || (cellValue >= BOARD_KIND_D_FIRST && cellValue <= BOARD_KIND_D_LAST))
        && gScreenModeControlStorage.blockAndGoalCount >= PLACED_LIMIT_KIND_AD) {
        boardEditorShowMessage(MESSAGE_LIMIT_KIND_A_AND_D);
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
        return 0;
    }
    if (!(currentCell >= BOARD_KIND_C_FIRST && currentCell <= BOARD_KIND_C_LAST) && (cellValue >= BOARD_KIND_C_FIRST && cellValue <= BOARD_KIND_C_LAST) && gScreenModeControlStorage.startCount >= PLACED_LIMIT_KIND_C) {
        boardEditorShowMessage(MESSAGE_LIMIT_KIND_C);
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
        return 0;
    }
    if (!(currentCell >= BOARD_KIND_D_FIRST && currentCell <= BOARD_KIND_D_LAST) && (cellValue >= BOARD_KIND_D_FIRST && cellValue <= BOARD_KIND_D_LAST) && gScreenModeControlStorage.goalCount >= PLACED_LIMIT_KIND_D) {
        boardEditorShowMessage(MESSAGE_LIMIT_KIND_D);
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
        return 0;
    }
    boardRemoveCell(coord);
    if ((cellValue >= BOARD_KIND_LIFT_FIRST && cellValue <= BOARD_KIND_LIFT_LAST) && boardPlaceLift(coord, cellValue) == -1) {
        return 1;
    }
    if (cellValue >= BOARD_KIND_A_FIRST && cellValue <= BOARD_KIND_A_LAST) {
        if (gScreenModeControlStorage.blockAndGoalCount >= PLACED_LIMIT_KIND_AD) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_A_AND_D);
            PadData[0].repeatCounter = -PadData[0].repeatDelay;
            return 0;
        }
        {
            s32 newCellIndex = BOARD_CELL_INDEX(coord->cellGroupIndex, coord->rowIndex, coord->columnIndex);

            gBoardTable->cells[newCellIndex] = cellValue;
        }
        gScreenModeControlStorage.blockAndGoalCount++;
    }
    if (cellValue >= BOARD_KIND_C_FIRST && cellValue <= BOARD_KIND_C_LAST) {
        if (gScreenModeControlStorage.startCount >= PLACED_LIMIT_KIND_C) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_C);
            PadData[0].repeatCounter = -PadData[0].repeatDelay;
            return 0;
        }
        {
            s32 newCellIndex = BOARD_CELL_INDEX(coord->cellGroupIndex, coord->rowIndex, coord->columnIndex);

            gBoardTable->cells[newCellIndex] = cellValue;
        }
        gScreenModeControlStorage.startCount++;
    }
    if (cellValue >= BOARD_KIND_D_FIRST && cellValue <= BOARD_KIND_D_LAST) {
        if (gScreenModeControlStorage.blockAndGoalCount >= PLACED_LIMIT_KIND_AD) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_A_AND_D);
            PadData[0].repeatCounter = -PadData[0].repeatDelay;
            return 0;
        }
        if (gScreenModeControlStorage.goalCount >= PLACED_LIMIT_KIND_D) {
            boardEditorShowMessage(MESSAGE_LIMIT_KIND_D);
            PadData[0].repeatCounter = -PadData[0].repeatDelay;
            return 0;
        }
        {
            s32 newCellIndex = BOARD_CELL_INDEX(coord->cellGroupIndex, coord->rowIndex, coord->columnIndex);

            gBoardTable->cells[newCellIndex] = cellValue;
        }
        gScreenModeControlStorage.blockAndGoalCount++;
        gScreenModeControlStorage.goalCount++;
    }
    boardCellModelCreate(coord);
    for (actorIndex = 0; actorIndex < MOVING_ACTOR_COUNT; actorIndex++) {
        if (gMovingActorSlots.slots[actorIndex].id != -1 && actorTableOverlapsCell(actorIndex, coord) == 1) {
            actorTableRemoveRange(actorIndex, actorIndex);
        }
    }
    return 1;
}

/* Clears the cell at coord (0 when it was already empty, else 1): updates the placed-kind counts, frees a lift,
   hides the cell's model, and turns every covered kind 1 block whose cell above is now empty back to its plain model. */
s32 boardRemoveCell(EntryCoord *coord)
{
    s16 cellKind = *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                            + coord->columnIndex);
    s32 i;
    TransformSlot *transformSlotIndex;

    if (cellKind == 0) {
        return 0;
    }
    if (cellKind >= BOARD_KIND_A_FIRST && cellKind <= BOARD_KIND_A_LAST) {
        gScreenModeControlStorage.blockAndGoalCount--;
    }
    if (cellKind >= BOARD_KIND_D_FIRST && cellKind <= BOARD_KIND_D_LAST) {
        gScreenModeControlStorage.blockAndGoalCount--;
        gScreenModeControlStorage.goalCount--;
    }
    if (cellKind >= BOARD_KIND_LIFT_FIRST && cellKind <= BOARD_KIND_LIFT_LAST) {
        boardRemoveLift(coord);
    }
    if (cellKind >= BOARD_KIND_C_FIRST && cellKind <= BOARD_KIND_C_LAST) {
        gScreenModeControlStorage.startCount--;
    }
    *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                 + coord->columnIndex) = 0;
    (transformPoolFindAt(coord) + gTransformPool->slots)->kind = -1;
    for (i = TRANSFORM_POOL_FIRST_GENERAL; i < LIFT_FIRST_SLOT; i++) {
        transformSlotIndex = &gTransformPool->slots[i];
        if (transformSlotIndex->kind == gBoardCellKindTable[1].modelKind + BOARD_MODEL_STACKED_OFFSET && transformSlotIndex->coord.rowIndex < BOARD_ROWS - 1) {
            /* kept: the cell above is read through the cell pointer, [BOARD_COLUMNS]; a plain index changes the address code. */
            cellKind = (transformSlotIndex->coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + transformSlotIndex->coord.rowIndex * BOARD_COLUMNS
                    + transformSlotIndex->coord.columnIndex + gBoardTable->cells)[BOARD_COLUMNS];
            if (cellKind == 0) {
                transformSlotIndex->kind = gBoardCellKindTable[1].modelKind;
            }
        }
    }
    return 1;
}

/* Editor "copy cell value" (triangle button): returns the byte offset of the board cell at coord in gBoardTable. When the cell value differs from the cached one, it caches the value, shows the name text of that cell kind and returns the sound call's result instead. */
s32 boardEditorPickCell(EntryCoord *coord)
{
    s16 *cellValueAt;
    s32 cachedCellValue;
    s32 rowIndex;
    s32 columnIndex;
    s32 cellByteOffset;
    s32 cellValue;
    ScreenModeControl *screenControl;
    s32 coordEntryIndex;
    rowIndex = coord->rowIndex;
    screenControl = &gScreenModeControlStorage;
    columnIndex = coord->columnIndex;
    cachedCellValue = screenControl->cachedCellEntry;
    coordEntryIndex = ((rowIndex * BOARD_COLUMNS) + ((coord->cellGroupIndex) * (BOARD_ROWS * BOARD_COLUMNS)))
            + columnIndex;
    cellByteOffset = coordEntryIndex * 2;
    cellValueAt = &gBoardTable->cells[coordEntryIndex];
    cellValue = (u16) (*cellValueAt);
    if (cachedCellValue != (*cellValueAt))
    {
        screenControl->cachedCellEntry = cellValue;
        boardEditorShowKindName();
        return soundPlay(-1, 0, 4);
    }
    return cellByteOffset;
}

/* Creates the transform of the cell at coord: kinds A and D take a free general slot (before the lifts), kind C one
   of 177..180. */
void boardCellModelCreate(EntryCoord *coord)
{
    s16 cellKind = *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                            + coord->columnIndex);
    s16 transformSlotIndex = -1;

    /* kept: the pointer sums keep the original operand order; subscripting changes the addressing. */
    if ((cellKind >= BOARD_KIND_A_FIRST && cellKind <= BOARD_KIND_A_LAST) || (cellKind >= BOARD_KIND_D_FIRST && cellKind <= BOARD_KIND_D_LAST)) {
        for (transformSlotIndex = TRANSFORM_POOL_FIRST_GENERAL; transformSlotIndex < LIFT_FIRST_SLOT
             && (transformSlotIndex + gTransformPool->slots)->kind != -1; transformSlotIndex++) {
        }
        if (transformSlotIndex == LIFT_FIRST_SLOT) {
            return;
        }
    }
    if (cellKind >= BOARD_KIND_C_FIRST && cellKind <= BOARD_KIND_C_LAST) {
        for (transformSlotIndex = SPAWN_POINT_FIRST_SLOT; transformSlotIndex < SPAWN_POINT_FIRST_SLOT + SPAWN_POINT_COUNT && (transformSlotIndex + gTransformPool->slots)->kind != -1; transformSlotIndex++) {
        }
        if (transformSlotIndex == SPAWN_POINT_FIRST_SLOT + SPAWN_POINT_COUNT) {
            return;
        }
    }
    if (transformSlotIndex != -1) {
        return boardCellTransformSetup(transformSlotIndex, coord, cellKind);
    }
}

/* Returns 1 (and shows message MESSAGE_NO_KIND_C) when the board has no kind C cell (14..18), which a board needs to be played. */
s32 boardLacksKindC(void)
{
    s32 cellGroupIndex;
    s32 rowIndex;
    s32 columnIndex;
    s32 found = 0;
    s32 invalid = 0;
    s16 cellValue;

    for (cellGroupIndex = 0; cellGroupIndex < BOARD_CELL_GROUPS; cellGroupIndex++) {
        for (rowIndex = 0; rowIndex < BOARD_ROWS; rowIndex++) {
            for (columnIndex = 0; columnIndex < BOARD_COLUMNS; columnIndex++) {
                cellValue = gBoardTable->cells[BOARD_CELL_INDEX(cellGroupIndex, rowIndex, columnIndex)];
                if (cellValue >= BOARD_KIND_C_FIRST && cellValue <= BOARD_KIND_C_LAST) {
                    found = 1;
                }
            }
        }
    }
    if (found == 0) {
        invalid = 1;
        messageLogAddEntry(MESSAGE_NO_KIND_C);
    }
    if (invalid == 1) {
        soundPlay(-1, 3, 4);
        recordTextShowEntry(0x381, 0x54, 0x50, 0x120, 0x20, 1.0f, 0, 0x78);
    }
    return invalid;
}

/* World position of the centre of a board cell. */
void boardCellCenter(EntryCoord *coord, TransformPosition *position) {
    position->vector.x = gScreenModeControlStorage.boardOrigin.vector.x + coord->cellGroupIndex + 0.5f;
    position->vector.y = gScreenModeControlStorage.boardOrigin.vector.y + coord->rowIndex + 0.5f;
    position->vector.z = gScreenModeControlStorage.boardOrigin.vector.z + coord->columnIndex + 0.5f;
}

/* Starts play of the board in gBoardTable: collects the start cells, resets the play state and the camera, shows the stage title and spawns the first actors. */
void boardPlayStart(void)
{
    EntryCoord coord;
    TransformPosition center;
    char stageText[] = "...WORLD 0-00";
    char customText[] = "EDIT STAGE 00";
    s16 spawnIndex = 0;
    s32 cellGroupIndex;
    s32 rowIndex;
    s32 columnIndex;
    s32 spawnTurn;
    s32 spawnCharacter;
    int newModeBits;
    int modeBitsBeforeEntry;

    {
        s32 i;

        for (i = 0; i < LIFT_COUNT; i++) {
            gTransformPool->slots[LIFT_GHOST_FIRST_SLOT + i].kind = -1;
        }

        for (i = 0; i < SPAWN_POINT_COUNT; i++) {
            gScreenModeControlStorage.spawnPoints[i].cellGroupIndex = gScreenModeControlStorage.spawnPoints[i].rowIndex
                = gScreenModeControlStorage.spawnPoints[i].columnIndex = -1;
        }
    }
    for (cellGroupIndex = 0; cellGroupIndex < BOARD_CELL_GROUPS; cellGroupIndex++) {
        for (rowIndex = 0; rowIndex < BOARD_ROWS; rowIndex++) {
            for (columnIndex = 0; columnIndex < BOARD_COLUMNS; columnIndex++) {
                spawnCharacter = gBoardTable->cells[BOARD_CELL_INDEX(cellGroupIndex, rowIndex, columnIndex)] - BOARD_KIND_C_FIRST;
                if ((u16)spawnCharacter < BOARD_KIND_C_COUNT) {
                    gScreenModeControlStorage.spawnPoints[spawnIndex].cellGroupIndex = cellGroupIndex;
                    gScreenModeControlStorage.spawnPoints[spawnIndex].rowIndex = rowIndex;
                    gScreenModeControlStorage.spawnPoints[spawnIndex].columnIndex = columnIndex;
                    gScreenModeControlStorage.spawnCharacters[spawnIndex++] = spawnCharacter;
                }
            }
        }
    }
    newModeBits = gScreenModeControlStorage.modeBits;
    newModeBits &= ~SCREEN_MODE_DEMO_INPUT;
    newModeBits &= ~SCREEN_MODE_RECORDING;
    newModeBits &= ~0x1000;
    newModeBits &= ~0x2000;
    newModeBits &= ~0x4000;
    newModeBits &= ~0x8000;
    newModeBits &= ~4;
    gScreenModeControlStorage.quota = gBoardTable->quota;
    gScreenModeControlStorage.characterStock = gBoardTable->characterCount;
    gScreenModeControlStorage.modeBits = newModeBits;
    gScreenModeControlStorage.progressCount = 0;
    gScreenModeControlStorage.spawnedCount = 0;
    gScreenModeControlStorage.spawnRateIndex = 0;
    gScreenModeControlStorage.elapsedFrames = 0;
    gScreenModeControlStorage.inputDelayTicks = 0;
    gScreenModeControlStorage.spawnCursor = 0;
    gScreenModeControlStorage.score[1] = 0;
    gScreenModeControlStorage.score[0] = 0;
    gScreenModeControlStorage.demoButtons = 0;
    gScreenModeControlStorage.spawnDelayTicks = SPAWN_DELAY_PLAY_TICKS;
    {
        s32 laneIndex;

        for (laneIndex = 0; laneIndex < LIFT_LANE_COUNT; laneIndex++) {
            gScreenModeControlStorage.liftState[laneIndex] = 0;
            gScreenModeControlStorage.liftHeight[laneIndex] = 0;
            gScreenModeControlStorage.liftTimer[laneIndex] = -1;
            gScreenModeControlStorage.liftPad[laneIndex] = gOptionWords.liftPad[laneIndex];
        }
    }
    gsMenuDimFadeSet(0);
    gsLetterboxFadeSet(0);
    placedRecordFadeOutRange(74, 82);
    boardScriptFindSection();
    coord.rowIndex = BOARD_ROWS / 2;
    coord.columnIndex = coord.cellGroupIndex = BOARD_COLUMNS / 2;
    boardCellCenter(&coord, &center);
    if (!(gScreenModeControlStorage.modeBits & 0x10000)) {
        gScreenModeControlStorage.cameraFocus = gScreenModeControlStorage.cameraFocusTarget
            = gBoardTable->cameraFocus;
        gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitchTarget
            = gBoardTable->cameraPitch;
        gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYawTarget = gBoardTable->cameraYaw;
        gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistanceTarget
            = gBoardTable->cameraDistance;
    } else {
        gScreenModeControlStorage.cameraFocusTarget = gBoardTable->cameraFocus;
        gScreenModeControlStorage.cameraPitchTarget = gBoardTable->cameraPitch;
        gScreenModeControlStorage.cameraYawTarget = gBoardTable->cameraYaw;
        gScreenModeControlStorage.cameraDistanceTarget = gBoardTable->cameraDistance;
    }

    modeBitsBeforeEntry = gScreenModeControlStorage.modeBits;
    gTransformPool->slots[0].kind = -1;
    gTransformPool->slots[1].kind = -1;
    gTransformPool->slots[3].kind = -1;
    /* kept: one shared else branch reloads the mode bits after either test. */
    if (!(modeBitsBeforeEntry & 0x100) &&
        (messageSlotsReset(-1), !(gScreenModeControlStorage.modeBits & 0x100))) {
        gScreenModeControlStorage.modeBits |= 0x40;
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
        stageReadyOpen();
        soundPlay(-1, 2, 1);
    } else {
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
    }
    actorTableRemoveRange(-1, -1);
    if (gScreenModeControlStorage.modeBits & 0x100) {
        if (gScreenModeControlStorage.modeBits & 0x200) {
            gScreenModeControlStorage.modeBits |= 0x440;
            actorTableSpawn(-1, 1);
        } else {
            for (spawnTurn = 0; spawnTurn < MOVING_ACTOR_COUNT; spawnTurn++) {
                actorTableSpawn(-1, 0);
            }
        }
    } else {
        hudDrawCounters();
        messageLogInit();
        if (gScreenModeControlStorage.stageNumber / 10 != STAGE_GROUP_EDIT) {
            messageLogAddEntry(gScreenModeControlStorage.stageNumber + 99);
        } else {
            messageLogAdd(gBoardTable->title);
        }
        placedRecordFadeOutRange(26, 41);
        if (gScreenModeControlStorage.stageNumber / 10 != STAGE_GROUP_EDIT) {
            stageText[9] = gScreenModeControlStorage.stageNumber / 10 + '1';
            if (gScreenModeControlStorage.stageNumber % 10 < 9) {
                stageText[11] = (gScreenModeControlStorage.stageNumber + 1) % 10 + '0';
                stageText[12] = 0;
            } else {
                stageText[11] = '1';
                stageText[12] = '0';
            }
            recordTextShow(stageText, 26, 96, 256, 32, 1.0f, 0, -1);
        } else {
            if (gScreenModeControlStorage.stageNumber % 10 < 9) {
                customText[11] = (gScreenModeControlStorage.stageNumber + 1) % 10 + '0';
                customText[12] = 0;
            } else {
                customText[11] = '1';
                customText[12] = '0';
            }
            recordTextShow(customText, 26, 64, 256, 32, 1.0f, 0, -1);
        }
    }
    backgroundNetColorPresetSet(gScreenModeControlStorage.stageNumber / 10);
    gScreenModeControlStorage.modeBits &= ~0x400000;
    gScreenModeControlStorage.modeBits &= ~0x8000000;
    if (gScreenModeControlStorage.modeBits & 0x10000) {
        gScreenModeControlStorage.modeBits &= ~0x40;
    }
    if (gScreenModeControlStorage.stageNumber / 10 != 9) {
        if ((gScreenModeControlStorage.stageNumber / 10) % 2 == 0) {
            musicPlay(0);
        } else {
            musicPlay(1);
        }
    }
    if (gScreenModeControlStorage.stageNumber >= 60 && gScreenModeControlStorage.stageNumber < 80) {
        gScreenModeControlStorage.liftStrokeFrames = 6;
        messageLogAdd("This Stage's GimmickSpeed is the same as -");
        messageLogAdd("the Japanese edition. With a thing!");
    } else {
        gScreenModeControlStorage.liftStrokeFrames = 7;
    }
}

/* Sets the model kind of cell kind 1 to variant + 1 and of kinds 2..5 to variant + 15. variant is the stage group (0..6) chosen by boardLoadUpdate. */
void boardSetCellModelVariant(s16 modelSetIndex)
{
    gBoardCellKindTable[1].modelKind = modelSetIndex + 1;
    gBoardCellKindTable[5].modelKind = gBoardCellKindTable[4].modelKind =
        gBoardCellKindTable[3].modelKind = gBoardCellKindTable[2].modelKind = modelSetIndex + BOARD_MODEL_SLOPE_BASE;
}

/* Runs the board change started by boardLoadStart (see boardLoadState). */
void boardLoadUpdate(void)
{
    s32 i;
    TransformSlot *transform;
    TransformPool *transformPool;
    s32 stageGroup;
    s32 nextStageGroup;

    if (gScreenModeControlStorage.boardLoadState == BOARD_LOAD_STATE_IDLE) {
        return;
    }
    switch (gScreenModeControlStorage.boardLoadState) {
    case BOARD_LOAD_STATE_LEAVING:
        for (i = TRANSFORM_POOL_FIRST_GENERAL; i < MOVING_ACTOR_TRANSFORM_FIRST; i++) {
            transform = &gTransformPool->slots[i];
            if (transform->kind != -1) {
                transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z =
                    1.0f - gScreenModeControlStorage.boardLoadTimer * gScreenModeControlStorage.boardLoadTimer / 900.0f;
                transform->rotation.vector.x += i * 0.001f;
                transform->rotation.vector.z += i * 0.001f;
                transform->position.vector.y -= gScreenModeControlStorage.boardLoadTimer / 200.0f;
            }
        }
        if (gScreenModeControlStorage.boardLoadTimer++ >= BOARD_LOAD_FRAMES) {
            gScreenModeControlStorage.boardLoadState = BOARD_LOAD_STATE_SWAP;
            gScreenModeControlStorage.boardLoadTimer = 0;
        }
        break;
    case BOARD_LOAD_STATE_SWAP:
        gScreenModeControlStorage.stageNumber = gScreenModeControlStorage.loadStage;
        boardClear(0);
        stageGroup = gScreenModeControlStorage.stageNumber / 10;
        if (!(gScreenModeControlStorage.modeBits & 0x800000)) {
            if (stageGroup >= 7) {
                boardSetCellModelVariant(0);
                backgroundModelSet(BACKGROUND_MODEL_BASE);
            } else {
                nextStageGroup = stageGroup + 1;
                boardSetCellModelVariant(intMaxCapped(nextStageGroup, 0, BOARD_MODEL_VARIANT_LAST));
                backgroundModelSet(intMaxCapped(nextStageGroup, 0, BOARD_MODEL_VARIANT_LAST) + BACKGROUND_MODEL_BASE);
            }
        }
        boardSwapFirstTwo();
        boardModelsCreate(0);
        transformPoolStartGrow();
        break;
    case BOARD_LOAD_STATE_GROWING:
        transformPool = gTransformPool;
        for (i = TRANSFORM_POOL_FIRST_GENERAL; i < MOVING_ACTOR_TRANSFORM_FIRST; i++) {
            transform = &transformPool->slots[i];
            if (transform->kind != -1) {
                transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z =
                    gScreenModeControlStorage.boardLoadTimer * gScreenModeControlStorage.boardLoadTimer / 900.0f;
                transform->rotation.vector.x /= 0.1f;
                transform->rotation.vector.z /= 0.1f;
            }
        }
        if (gScreenModeControlStorage.boardLoadTimer++ >= BOARD_LOAD_FRAMES) {
            transform = &transformPool->slots[MOVING_ACTOR_TRANSFORM_FIRST - 1];
            gScreenModeControlStorage.boardLoadState = BOARD_LOAD_STATE_DONE;
            gScreenModeControlStorage.boardLoadTimer = 0;
            transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z = 1.0f;
            transform->rotation.vector.x = transform->rotation.vector.z = 0.0f;
            if (gScreenModeControlStorage.loadMode == 1) {
                boardPlayStart();
                if (boardLacksKindC() == 1) {
                    messageLogAddEntry(0x21A);
                    gScreenModeControlStorage.boardLoadState = 0;
                    boardEditorOpen(0);
                    break;
                }
            }
            if (!(gScreenModeControlStorage.modeBits & 0x800000)) {
                break;
            }
            gScreenModeControlStorage.screenMode = 1;
        }
        break;
    case BOARD_LOAD_STATE_DONE:
        gScreenModeControlStorage.boardLoadState = 0;
        break;
    }
}

/* Starts loading a stage: clears the play flags, the cells and the actors, and reads the stage file into board 1. boardLoadUpdate then runs the change. */
void boardLoadStart(s16 stage, s16 loadPlayMode)
{
    s32 newModeBits = gScreenModeControlStorage.modeBits;
    s32 cellGroupIndex;
    s32 rowIndex;
    s32 columnIndex;

    newModeBits &= ~1;
    newModeBits &= ~0x100;
    newModeBits &= ~0x200;
    newModeBits &= ~0x40;
    newModeBits &= ~0x10000;
    gScreenModeControlStorage.loadMode = loadPlayMode;
    gScreenModeControlStorage.boardLoadState = 1;
    gScreenModeControlStorage.loadStage = stage;
    gScreenModeControlStorage.modeBits = newModeBits;
    gScreenModeControlStorage.screenMode = 8;
    gScreenModeControlStorage.boardLoadTimer = 0;
    boardLoadStageFile(1, stage);
    placedRecordFadeOutRange(0x6B, 0x7D);
    for (cellGroupIndex = 0; cellGroupIndex < BOARD_CELL_GROUPS; cellGroupIndex++) {
        for (rowIndex = 0; rowIndex < BOARD_ROWS; rowIndex++) {
            for (columnIndex = 0; columnIndex < BOARD_COLUMNS; columnIndex++) {
                gBoardTable->cells[BOARD_CELL_INDEX(cellGroupIndex, rowIndex, columnIndex)] = 0;
            }
        }
    }
    actorTableRemoveRange(-1, -1);
}

/* Resets the 270 transform slots from TRANSFORM_POOL_FIRST_GENERAL (zero scale, zero rotation on x and z) and starts the board grow phase (boardLoadState 3). */
void transformPoolStartGrow(void)
{
    ScreenModeControl *screenControl = &gScreenModeControlStorage;
    float zeroScalar;
    int transformIndex;
    TransformSlot *transform;
    transform = &gTransformPool->slots[TRANSFORM_POOL_FIRST_GENERAL];
    screenControl->boardLoadTimer = 0;
    screenControl->boardLoadState = BOARD_LOAD_STATE_GROWING;
    for (transformIndex = 0; transformIndex < TRANSFORM_POOL_COUNT - TRANSFORM_POOL_FIRST_GENERAL; transformIndex++)
    {
        zeroScalar = 0.0f;
        transform->scale.vector.z = zeroScalar;
        transform->scale.vector.x = (transform->scale.vector.y = zeroScalar);
        transform->scale.vector.w = 1.0f;
        transform->rotation.vector.x = 0.0f;
        transform->rotation.vector.z = 0.0f;
        transform->rotation.vector.w = 1.0f;
        transform += 1;
    }

}

/* Opens the board editor: finishes or restarts a pending board load, sets up the cursor and target transforms, shows the editor text and clears the message log when resetText is 1. */
void boardEditorOpen(s8 resetText)
{
    switch (gScreenModeControlStorage.boardLoadState) {
    case 0:
        break;
    case BOARD_LOAD_STATE_LEAVING:
    case BOARD_LOAD_STATE_SWAP:
        boardLoadStart(99, 0);
        backgroundNetColorPresetSet(9);
        break;
    case BOARD_LOAD_STATE_GROWING:
    case BOARD_LOAD_STATE_DONE:
        gScreenModeControlStorage.loadStage = STAGE_NUMBER_EDIT;
        gScreenModeControlStorage.loadMode = 0;
        backgroundNetColorPresetSet(9);
        break;
    }
    placedRecordFadeOutRange(42, 73);
    placedRecordFadeOutRange(74, 83);
    recordTextShowEntry(0x37D, 74, 128, 320, 32, 1.0f, 0, 120);
    gScreenModeControlStorage.modeBits &= ~0x100;
    gScreenModeControlStorage.modeBits &= ~0x200;
    gScreenModeControlStorage.modeBits &= ~0x400;
    gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
    gScreenModeControlStorage.modeBits &= ~0x40;
    gScreenModeControlStorage.modeBits &= ~0x20;
    gScreenModeControlStorage.stageNumber = STAGE_NUMBER_EDIT;
    transformSlotSetup(0, CURSOR_MODEL_KIND, 0, 1.0f);
    transformSlotSetup(3, 44, 0, 3.0f);
    gTransformPool->slots[3].position.vector.z = gTransformPool->slots[3].position.vector.x = 19.0f;
    gTransformPool->slots[3].position.vector.y = 2.0f;
    placedRecordFadeOutRange(107, 125);
    messageSlotsReset(-1);
    gScreenModeControlStorage.screenMode = 25;
    gsMenuDimFadeSet(0);
    gsLetterboxFadeSet(0);
    if (gScreenModeControlStorage.nextKind == -1) {
        backgroundModelSet(45);
        backgroundNetColorPresetSet(0);
    }
    if (!(gOptionWords.flags & 0x800)) {
        editorHelpOpen();
        menuCursorInit(1);
        gOptionWords.flags |= 0x800;
    } else {
        boardEditorShowKindName();
    }
    if (resetText == 1) {
        messageLogInit();
    }
    messageLogAddEntry(0x1F6);
}

/* The pad direction that moves the cursor along each axis, per camera quadrant (indices DIRECTION_KEY_*). */
#define DIRECTION_KEY_COLUMN_DOWN 0
#define DIRECTION_KEY_GROUP_UP 1
#define DIRECTION_KEY_COLUMN_UP 2
#define DIRECTION_KEY_GROUP_DOWN 3

typedef struct DirectionKeyTable {
    s16 keys[DIRECTION_KEYS_PER_QUADRANT * DIRECTION_KEY_QUADRANT_COUNT];
} DirectionKeyTable;

/* Read-only cursor key masks: four per camera quadrant, in the order of the DIRECTION_KEY_* indices. */
const DirectionKeyTable gCursorDirectionKeys = {
    4096, 8192, 16384, -32768, 8192, 16384, -32768, 4096,
    16384, -32768, 4096, 8192, -32768, 4096, 8192, 16384
};

void boardSetLiftPath(EntryCoord *cursor, EntryCoord *target);
s16 boardCountFreeLifts(void);
s16 boardFindLiftAt(EntryCoord *coord);

/* Runs one frame of the board editor: moves the cursor and the lift target with the pad, places or removes cells, changes the counters and updates the cursor transforms and HUD text. */
void boardEditorUpdate(void)
{
    EntryCoord savedTarget;
    DirectionKeyTable directionKeys = gCursorDirectionKeys;
    TransformSlot *cursorSlot;
    TransformSlot *targetMarker;
    s16 cameraDegrees;
    s32 heading;
    s32 quadrant;
    s32 cursorMoved;
    s32 groupFirstTransform;
    s32 transformIndex;
    s32 cursorCell;
    f32 pulse;
    double groupDistance;
    double rowDistance;
    double columnDistance;

    cursorMoved = 0;
    cursorSlot = gTransformPool->slots;
    targetMarker = &cursorSlot[2];
    /* kept: the pointer sums keep the address instruction order; subscripting changes it. */
    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING) {
        if (!(PadData[0].held & PAD_SQUARE)) {
            boardSetLiftPath(&gScreenModeControlStorage.cursor, &gScreenModeControlStorage.target);
            gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PLACING;
        }
    } else if (PadData[0].held & PAD_SQUARE) {
        s16 *cellAt = &gBoardTable->cells[
            BOARD_CELL_INDEX(gScreenModeControlStorage.cursor.cellGroupIndex, gScreenModeControlStorage.cursor.rowIndex, gScreenModeControlStorage.cursor.columnIndex)];
        cursorCell = *cellAt;
        if (cursorCell >= BOARD_KIND_LIFT_FIRST) {
            if (cursorCell < 10) {
                gScreenModeControlStorage.modeBits |= SCREEN_MODE_PLACING;
                gScreenModeControlStorage.target = gScreenModeControlStorage.cursor;
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_NONE;
                groupFirstTransform = boardFindLiftAt(&gScreenModeControlStorage.cursor) * LIFT_RAIL_SLOTS;
                for (transformIndex = groupFirstTransform + 0xB6; transformIndex < groupFirstTransform + 0xBB; transformIndex++) {
                    if ((gTransformPool->slots + transformIndex)->kind != -1) {
                        boardRemoveCell(&(gTransformPool->slots + transformIndex)->coord);
                    }
                    (gTransformPool->slots + transformIndex)->kind = -1;
                }
                messageLogAddEntry(0x1FF);
            }
        }
    }
    if (!(PadData[0].heldAndPressed & (PAD_TRIANGLE | PAD_CIRCLE | PAD_CROSS))) {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_LOCKED;
    }

    cameraDegrees = gScreenModeControlStorage.cameraYaw / 3.1415927f * 180.0f;
    while (cameraDegrees < 0) {
        cameraDegrees += DEGREES_PER_TURN;
    }
    heading = cameraDegrees % DEGREES_PER_TURN;
    do {
        if (heading >= 45 && heading < 135) {
            quadrant = DIRECTION_KEYS_PER_QUADRANT;
            break;
        }
        if (heading >= 135 && heading < 225) {
            quadrant = DIRECTION_KEYS_PER_QUADRANT * 2;
            break;
        }
        if (heading >= 225 && heading < 315) {
            quadrant = DIRECTION_KEYS_PER_QUADRANT * 3;
            break;
        }
        quadrant = 0;
    } while (0);

    if (!(PadData[0].heldAndPressed & (PAD_SELECT | PAD_R3)) && !(gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING)) {
        if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.cellGroupIndex--;
        }
        if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.cellGroupIndex++;
        }
        if (PadData[0].repeated & PAD_L1) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.rowIndex++;
        }
        if (PadData[0].repeated & PAD_L2) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.rowIndex--;
        }
        if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.columnIndex--;
        }
        if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_UP]) {
            cursorMoved = 1;
            gScreenModeControlStorage.cursor.columnIndex++;
        }
        if (cursorMoved == 1) {
            boardCellCenter(&gScreenModeControlStorage.cursor, &gScreenModeControlStorage.cameraFocus);
            soundPlay(-1, 3, 1);
            if (gScreenModeControlStorage.cursor.rowIndex < 2) {
                backgroundNetImpulse(gScreenModeControlStorage.cursor.cellGroupIndex + 1,
                              gScreenModeControlStorage.cursor.columnIndex + 1, 0.5f);
            }
        }
    }

    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING) {
        if (gScreenModeControlStorage.cursor.cellGroupIndex == gScreenModeControlStorage.target.cellGroupIndex
            && gScreenModeControlStorage.cursor.rowIndex == gScreenModeControlStorage.target.rowIndex
            && gScreenModeControlStorage.cursor.columnIndex == gScreenModeControlStorage.target.columnIndex) {
            gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_NONE;
        }
        savedTarget = gScreenModeControlStorage.target;
        if (gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_NONE || gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_GROUP_UP
            || gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_GROUP_DOWN) {
            if ((PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN])
                || (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_UP])
                || (PadData[0].repeated & PAD_L1) || (PadData[0].repeated & PAD_L2)) {
                if (gScreenModeControlStorage.targetDirection != LIFT_DIRECTION_NONE) {
                    boardEditorShowMessage(MESSAGE_TARGET_AXIS_LOCKED);
                }
            }
            if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN]) {
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_GROUP_DOWN;
                gScreenModeControlStorage.target.cellGroupIndex--;
            }
            if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP]) {
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_GROUP_UP;
                gScreenModeControlStorage.target.cellGroupIndex++;
            }
        }
        if (gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_NONE || gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_ROW_DOWN
            || gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_ROW_UP) {
            if ((PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN])
                || (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP])
                || (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN])) {
                if (gScreenModeControlStorage.targetDirection != LIFT_DIRECTION_NONE) {
                    boardEditorShowMessage(MESSAGE_TARGET_AXIS_LOCKED);
                }
            }
            if (PadData[0].repeated & PAD_L1) {
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_ROW_UP;
                gScreenModeControlStorage.target.rowIndex++;
            }
            if (PadData[0].repeated & PAD_L2) {
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_ROW_DOWN;
                gScreenModeControlStorage.target.rowIndex--;
            }
        }
        if (gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_NONE || gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_COLUMN_DOWN
            || gScreenModeControlStorage.targetDirection == LIFT_DIRECTION_COLUMN_UP) {
            if ((PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_DOWN])
                || (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_GROUP_UP])
                || (PadData[0].repeated & PAD_L1) || (PadData[0].repeated & PAD_L2)) {
                if (gScreenModeControlStorage.targetDirection != LIFT_DIRECTION_NONE) {
                    boardEditorShowMessage(MESSAGE_TARGET_AXIS_LOCKED);
                }
            }
            if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_DOWN]) {
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_COLUMN_DOWN;
                gScreenModeControlStorage.target.columnIndex--;
            }
            if (PadData[0].repeated & directionKeys.keys[quadrant + DIRECTION_KEY_COLUMN_UP]) {
                gScreenModeControlStorage.targetDirection = LIFT_DIRECTION_COLUMN_UP;
                gScreenModeControlStorage.target.columnIndex++;
            }
        }
        if ((savedTarget.cellGroupIndex != gScreenModeControlStorage.target.cellGroupIndex
             || savedTarget.rowIndex != gScreenModeControlStorage.target.rowIndex
             || savedTarget.columnIndex != gScreenModeControlStorage.target.columnIndex)
            && (gScreenModeControlStorage.cursor.cellGroupIndex != gScreenModeControlStorage.target.cellGroupIndex
                || gScreenModeControlStorage.cursor.rowIndex != gScreenModeControlStorage.target.rowIndex
                || gScreenModeControlStorage.cursor.columnIndex != gScreenModeControlStorage.target.columnIndex)) {
            s16 *cellAt = &gBoardTable->cells[
                BOARD_CELL_INDEX(gScreenModeControlStorage.target.cellGroupIndex, gScreenModeControlStorage.target.rowIndex, gScreenModeControlStorage.target.columnIndex)];
            if (*cellAt != 0) {
                boardEditorShowMessage(MESSAGE_TARGET_OCCUPIED);
                gScreenModeControlStorage.target = savedTarget;
            }
            /* kept: these four tests keep their bounds and pointer sums; plain indexing changes the scheduling. */
            if (gScreenModeControlStorage.target.rowIndex - 1 >= 0
                && (u32) ((gBoardTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-1 * BOARD_COLUMNS]
                          - BOARD_KIND_C_FIRST) < BOARD_KIND_C_COUNT) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_C);
                gScreenModeControlStorage.target = savedTarget;
            }
            if (gScreenModeControlStorage.target.rowIndex - 2 >= 0
                && (u32) ((gBoardTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-2 * BOARD_COLUMNS]
                          - BOARD_KIND_C_FIRST) < BOARD_KIND_C_COUNT) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_C);
                gScreenModeControlStorage.target = savedTarget;
            }
            if (gScreenModeControlStorage.target.rowIndex - 1 >= 0
                && (u32) ((gBoardTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-1 * BOARD_COLUMNS]
                          - BOARD_KIND_D_FIRST) < BOARD_KIND_D_COUNT) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_D);
                gScreenModeControlStorage.target = savedTarget;
            }
            if (gScreenModeControlStorage.target.rowIndex - 2 >= 0
                && (u32) ((gBoardTable->cells
                           + (gScreenModeControlStorage.target.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                              + gScreenModeControlStorage.target.rowIndex * BOARD_COLUMNS
                              + gScreenModeControlStorage.target.columnIndex))[-2 * BOARD_COLUMNS]
                          - BOARD_KIND_D_FIRST) < BOARD_KIND_D_COUNT) {
                boardEditorShowMessage(MESSAGE_TARGET_ABOVE_KIND_D);
                gScreenModeControlStorage.target = savedTarget;
            }
            groupDistance = gScreenModeControlStorage.cursor.cellGroupIndex - gScreenModeControlStorage.target.cellGroupIndex;
            if (groupDistance < 0) {
                groupDistance = -groupDistance;
            }
            rowDistance = gScreenModeControlStorage.cursor.rowIndex - gScreenModeControlStorage.target.rowIndex;
            if (rowDistance < 0) {
                rowDistance = -rowDistance;
            }
            groupDistance += rowDistance;
            columnDistance = gScreenModeControlStorage.cursor.columnIndex - gScreenModeControlStorage.target.columnIndex;
            if (columnDistance < 0) {
                columnDistance = -columnDistance;
            }
            if (groupDistance + columnDistance > 5.0) {
                gScreenModeControlStorage.target = savedTarget;
                boardEditorShowMessage(MESSAGE_TARGET_TOO_FAR);
            }
        }
    }

    if (gScreenModeControlStorage.cursor.cellGroupIndex <= 0) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.cellGroupIndex = 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.rowIndex <= 0) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.rowIndex = 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.columnIndex <= 0) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.columnIndex = 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.cellGroupIndex >= BOARD_CELL_GROUPS - 1) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.cellGroupIndex = BOARD_CELL_GROUPS - 2;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.rowIndex >= BOARD_ROWS) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.rowIndex = BOARD_ROWS - 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.cursor.columnIndex >= BOARD_COLUMNS - 1) {
        boardEditorShowMessage(MESSAGE_CURSOR_OUT_OF_BOARD);
        gScreenModeControlStorage.cursor.columnIndex = BOARD_COLUMNS - 2;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.cellGroupIndex <= 0) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.cellGroupIndex = 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.rowIndex <= 0) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.rowIndex = 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.columnIndex <= 0) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.columnIndex = 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.cellGroupIndex >= BOARD_CELL_GROUPS - 1) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.cellGroupIndex = BOARD_CELL_GROUPS - 2;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.rowIndex >= BOARD_ROWS) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.rowIndex = BOARD_ROWS - 1;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }
    if (gScreenModeControlStorage.target.columnIndex >= BOARD_COLUMNS - 1) {
        boardEditorShowMessage(MESSAGE_TARGET_OUT_OF_BOARD);
        gScreenModeControlStorage.target.columnIndex = BOARD_COLUMNS - 2;
        PadData[0].repeatCounter = -PadData[0].repeatDelay;
    }

    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_LOCKED)) {
        s16 *cellAt = &gBoardTable->cells[
            BOARD_CELL_INDEX(gScreenModeControlStorage.cursor.cellGroupIndex, gScreenModeControlStorage.cursor.rowIndex, gScreenModeControlStorage.cursor.columnIndex)];
        if (*cellAt != BOARD_KIND_LOCKED) {
            do {
                if (PadData[0].held & PAD_CIRCLE) {
                    if (boardPlaceCell(&gScreenModeControlStorage.cursor, gScreenModeControlStorage.cachedCellEntry) == 1) {
                        soundPlay(-1, 3, 2);
                    }
                    break;
                }
                if (PadData[0].held & PAD_TRIANGLE) {
                    boardEditorPickCell(&gScreenModeControlStorage.cursor);
                    break;
                }
                if (PadData[0].held & PAD_CROSS) {
                    if (boardRemoveCell(&gScreenModeControlStorage.cursor) == 1) {
                        soundPlay(-1, 3, 3);
                    }
                }
            } while (0);
        } else {
            do {
                if (PadData[0].held & PAD_CIRCLE) {
                    boardEditorShowMessage(MESSAGE_LOCKED_CELL_PLACE);
                    break;
                }
                if (PadData[0].held & PAD_TRIANGLE) {
                    boardEditorShowMessage(MESSAGE_LOCKED_CELL_COPY);
                    break;
                }
                if (PadData[0].held & PAD_CROSS) {
                    boardEditorShowMessage(MESSAGE_LOCKED_CELL_ERASE);
                }
            } while (0);
        }
    }

    if (PadData[0].held & PAD_R3) {
        if (PadData[0].repeated & PAD_R1) {
            if (++gBoardTable->quota >= BOARD_COUNTER_LIMIT) {
                gBoardTable->quota = BOARD_COUNTER_LIMIT - 1;
                boardEditorShowMessage(MESSAGE_COUNTER_A_AT_MAXIMUM);
            } else {
                messageLogAddEntry(0x1F7);
            }
        }
        if (PadData[0].repeated & PAD_R2) {
            if (--gBoardTable->quota <= 0) {
                gBoardTable->quota = 1;
                boardEditorShowMessage(MESSAGE_COUNTER_A_AT_MINIMUM);
            } else {
                messageLogAddEntry(0x1F8);
            }
        }
    }
    if (PadData[0].held & PAD_R3) {
        if (PadData[0].repeated & PAD_L1) {
            if (++gBoardTable->characterCount >= BOARD_COUNTER_LIMIT) {
                gBoardTable->characterCount = BOARD_COUNTER_LIMIT - 1;
                boardEditorShowMessage(MESSAGE_COUNTER_B_AT_MAXIMUM);
            } else {
                messageLogAddEntry(0x1F9);
            }
        }
        if (PadData[0].repeated & PAD_L2) {
            if (--gBoardTable->characterCount <= 0) {
                gBoardTable->characterCount = 1;
                boardEditorShowMessage(MESSAGE_COUNTER_B_AT_MINIMUM);
            } else {
                messageLogAddEntry(0x1FA);
            }
        }
    }

    if (!(PadData[0].heldAndPressed & (PAD_SELECT | PAD_R3))) {
        if (PadData[0].repeated & PAD_R1) {
            for (;;) {
                gScreenModeControlStorage.cachedCellEntry = (gScreenModeControlStorage.cachedCellEntry + (BOARD_CELL_KIND_COUNT - 1)) % BOARD_CELL_KIND_COUNT;
                if ((gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->enabled == 1) {
                    break;
                }
            }
            boardEditorShowKindName();
        }
        if (PadData[0].repeated & PAD_R2) {
            do {
                gScreenModeControlStorage.cachedCellEntry = (gScreenModeControlStorage.cachedCellEntry + 1) % BOARD_CELL_KIND_COUNT;
            } while ((gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->enabled != 1);
            boardEditorShowKindName();
        }
    }

    cursorSlot->kind = CURSOR_MODEL_KIND;
    boardCellCenter(&gScreenModeControlStorage.cursor, &cursorSlot->destination);
    pulse = sinf((gScreenModeControlStorage.elapsedFrames % CURSOR_PULSE_FRAMES) * 6.2831855f * 0.03125f) * 0.1f + 1.11f;
    cursorSlot->scale.vector.w = 1.0f;
    cursorSlot->scale.vector.x = cursorSlot->scale.vector.y = cursorSlot->scale.vector.z = pulse;
    cursorSlot->position.vector.x = floatApproach(cursorSlot->position.vector.x, cursorSlot->destination.vector.x, 2.0f);
    cursorSlot->position.vector.y = floatApproach(cursorSlot->position.vector.y, cursorSlot->destination.vector.y, 2.0f);
    cursorSlot->position.vector.z = floatApproach(cursorSlot->position.vector.z, cursorSlot->destination.vector.z, 2.0f);
    gScreenModeControlStorage.elapsedFrames++;
    if (gMasterCodeActive == 1 && (gOptionWords.flags & 0x100)) {
        cursorSlot->kind = -1;
    }

    if (gScreenModeControlStorage.modeBits & SCREEN_MODE_PLACING) {
        targetMarker->kind = TARGET_MARKER_MODEL_KIND;
        boardCellCenter(&gScreenModeControlStorage.target, &targetMarker->position);
    } else {
        targetMarker->kind = -1;
    }

    cursorSlot = &gTransformPool->slots[1];
    cursorSlot->kind = gBoardCellKindTable[gScreenModeControlStorage.cachedCellEntry].modelKind;
    boardCellCenter(&gScreenModeControlStorage.cursor, &cursorSlot->position);
    cursorSlot->position = gTransformPool->slots[0].position;
    cursorSlot->rotation.vector.y = (gBoardCellKindTable + gScreenModeControlStorage.cachedCellEntry)->angle / 180.0f * 3.1415927f;
    cursorSlot->scale.vector.z = 0.5f;
    cursorSlot->scale.vector.y = 0.5f;
    cursorSlot->scale.vector.x = 0.5f;

    if (messageFindKind(0x12) == -1) {
        messageShow(gBoardStatusText, 0x12, 4, 4, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
        messageShow(gBoardCursorText, 0x12, 4, 0x24, -1, -1, 0, 0, 2.0f, 2, 0x802F4F5F);
        transformIndex = messageShow(gBoardTable->title, 0x12, 4, 0x188, -1, -1, 0, 0, 2.0f, 2,
                              0x802F4F5F);
        gScreenModeControlStorage.textX[transformIndex] = 504.0f - gScreenModeControlStorage.textWidth[transformIndex];
    } else {
        gBoardCursorText[gBoardCursorDigitOffsets[0]] = (gScreenModeControlStorage.cursor.cellGroupIndex) / 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[0] + 1] = (gScreenModeControlStorage.cursor.cellGroupIndex) % 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[1]] = (gScreenModeControlStorage.cursor.rowIndex) / 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[1] + 1] = (gScreenModeControlStorage.cursor.rowIndex) % 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[2]] = (gScreenModeControlStorage.cursor.columnIndex) / 10 + '0';
        gBoardCursorText[gBoardCursorDigitOffsets[2] + 1] = (gScreenModeControlStorage.cursor.columnIndex) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[0]] = (gBoardTable->characterCount) / 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[0] + 1] = (gBoardTable->characterCount) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[1]] = (gBoardTable->quota) / 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[1] + 1] = (gBoardTable->quota) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[2]] = (PLACED_LIMIT_KIND_AD - gScreenModeControlStorage.blockAndGoalCount) / 100 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 1] = (PLACED_LIMIT_KIND_AD - gScreenModeControlStorage.blockAndGoalCount) / 10 % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[2] + 2] = (PLACED_LIMIT_KIND_AD - gScreenModeControlStorage.blockAndGoalCount) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[3]] = (PLACED_LIMIT_KIND_D - gScreenModeControlStorage.goalCount) / 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[3] + 1] = (PLACED_LIMIT_KIND_D - gScreenModeControlStorage.goalCount) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[4]] = '4' - gScreenModeControlStorage.startCount;
        gBoardStatusText[gBoardStatusDigitOffsets[5]] = (boardCountFreeLifts() / 10) % 10 + '0';
        gBoardStatusText[gBoardStatusDigitOffsets[5] + 1] = boardCountFreeLifts() % 10 + '0';
    }

    if (PadData[0].pressed & PAD_START) {
        editorMenuOpen();
        menuCursorInit(0);
    } else if (PadData[0].pressed & PAD_SELECT) {
        editorToolsMenuOpen();
        menuCursorInit(0);
    }
}

/* Shows the name text of the cell kind cached in cachedCellEntry (message id cachedCellEntry + 0x200) in the editor. */
void boardEditorShowKindName(void) {
    s16 effectId;

    messageCloseKind(0x15);
    effectId = gScreenModeControlStorage.cachedCellEntry + CELL_MESSAGE_ID_BASE;
    messageShowEntry(effectId, 0x15, 0x7C, 0x24, -1, -1, 0, 0, 1.0f, 0, 0x602F4F5F);
}

/* Plays the editor warning sound, resets the key repeat and shows message unless it is the one shown last. */
void boardEditorShowMessage(s16 message)
{
    soundPlay(-1, 3, 4);
    PadData[0].repeatCounter = -PadData[0].repeatDelay;
    messageLogDefaultsSet();
    if (gScreenModeControlStorage.lastMessage != message) {
        gScreenModeControlStorage.lastMessage = message;
        messageLogAddEntry(message);
    }
}

/* Returns 0 (MESSAGE_SPACE_ABOVE_TAKEN) when a start or goal cell (14..23) has a cell taken one or two rows above it, unless option OPTION_EDIT_UNLIMITED is set. */
s32 boardCheckSpaceAbove(EntryCoord *coord, s16 cellValue)
{
    s32 i;

    if (cellValue < BOARD_KIND_C_FIRST || cellValue > BOARD_KIND_D_LAST) {
        return 1;
    }
    for (i = 1; i <= 2; i++) {
        if (coord->rowIndex < BOARD_ROWS - i
            && *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + (coord->rowIndex + i) * BOARD_COLUMNS
                            + coord->columnIndex) != 0) {
            boardEditorShowMessage(MESSAGE_SPACE_ABOVE_TAKEN);
            return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
        }
    }
    return 1;
}

/* Returns 0 (MESSAGE_HEADROOM_BLOCKED, unless option 0x4000) when one of the two cells below coord holds a start or goal
   (14..23), which needs both cells above it free. */
s32 boardCheckHeadroomBelow(EntryCoord *coord)
{
    s32 i;
    s16 cell;

    for (i = 1; i < 3; i++) {
        if (coord->rowIndex >= i) {
            cell = *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                + (coord->rowIndex - i) * BOARD_COLUMNS + coord->columnIndex);
            if (cell >= BOARD_KIND_C_FIRST && cell <= BOARD_KIND_D_LAST) {
                boardEditorShowMessage(MESSAGE_HEADROOM_BLOCKED);
                return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
            }
        }
    }
    return 1;
}

/* Returns 0 (MESSAGE_NEIGHBOUR_FACING, unless OPTION_EDIT_UNLIMITED) when a cell next to coord, on its row or the row below, holds the kind that faces back at cellValue. */
s32 boardCheckNeighbourFacing(EntryCoord *coord, s16 cellValue)
{
    s32 i;
    s32 direction;

    if (cellValue == 0 || cellValue == BOARD_KIND_LOCKED) {
        return 1;
    }
    for (i = 0; i < 2; i++) {
        if (coord->rowIndex >= i) {
            for (direction = 0; direction < BOARD_DIRECTION_COUNT; direction++) {
                /* kept: the group offset is computed unsigned, which the emitted arithmetic needs. */
                if (*entryCellAt((coord->rowIndex - i) * BOARD_COLUMNS
                                 + ((coord->cellGroupIndex
                                     + gDirectionCellStepX[direction]) * (u32) (BOARD_ROWS * BOARD_COLUMNS)
                                    + (coord->columnIndex + gDirectionCellStepZ[direction])))
                    == (direction + 2) % BOARD_DIRECTION_COUNT + BOARD_KIND_SLOPE_FIRST) {
                    boardEditorShowMessage(MESSAGE_NEIGHBOUR_FACING);
                    return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
                }
            }
        }
    }
    return 1;
}

/* Returns 0 (MESSAGE_SLOPE_EXIT_TAKEN, unless option 0x4000) when the cell a slope leads to, or the one above it, is taken. */
s32 boardCheckSlopeExit(EntryCoord *coord, s16 cellValue)
{
    s16 *neighbourCell;
    s32 row;
    s16 neighbourValue;

    if (cellValue < BOARD_KIND_SLOPE_FIRST || cellValue > BOARD_KIND_SLOPE_LAST) {
        return 1;
    }
    for (row = 0; row < 2; row++) {
        if (coord->rowIndex < BOARD_ROWS - row) {
            neighbourCell = &gBoardTable->cells[((coord->rowIndex + row) * BOARD_COLUMNS
                                             + (coord->cellGroupIndex + gDirectionCellStepX[cellValue - BOARD_KIND_SLOPE_FIRST])
                                                 * (u32) (BOARD_ROWS * BOARD_COLUMNS))
                                            + (coord->columnIndex + gDirectionCellStepZ[cellValue - BOARD_KIND_SLOPE_FIRST])];
            neighbourValue = *neighbourCell;
            if (neighbourValue != 0 && neighbourValue != BOARD_KIND_LOCKED) {
                boardEditorShowMessage(MESSAGE_SLOPE_EXIT_TAKEN);
                return (gOptionWords.flags & OPTION_EDIT_UNLIMITED) > 0;
            }
        }
    }
    return 1;
}

/* Places a lift (cellValue 6..13) at coord: takes a free lift (or shows message 0x222 and returns -1), records its
   cell, travel 0 and no direction, creates its model and removes the six rail models of the lift. Returns the
   lift. */
s32 boardPlaceLift(EntryCoord *coord, s16 cellValue)
{
    s16 lift = boardFindFreeLift();
    s32 railSlot;

    if (lift == -1) {
        boardEditorShowMessage(MESSAGE_NO_FREE_LIFT);
        return -1;
    }
    gBoardTable->liftCoords[lift] = *coord;
    gBoardTable->liftTravel[lift] = 0;
    gBoardTable->liftDirection[lift] = LIFT_DIRECTION_NONE;
    *entryCellAt(coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord->rowIndex * BOARD_COLUMNS
                 + coord->columnIndex) = cellValue;
    boardCellTransformSetup(lift + LIFT_FIRST_SLOT, coord, cellValue);
    for (railSlot = LIFT_RAIL_FIRST_SLOT + lift * LIFT_RAIL_SLOTS; railSlot < LIFT_RAIL_FIRST_SLOT + (lift + 1) * LIFT_RAIL_SLOTS; railSlot++) {
        if ((&gTransformPool->slots[railSlot])->kind != -1) {
            boardRemoveCell(&gTransformPool->slots[railSlot].coord);
        }
        (&gTransformPool->slots[railSlot])->kind = -1;
    }
    return lift;
}

/* Makes the lift at cursor travel to target: its direction, travel and rail models. */
void boardSetLiftPath(EntryCoord *liftCell, EntryCoord *liftDestination)
{
    s32 liftIndex = boardFindLiftAt(liftCell);
    s16 liftKind = gBoardTable->cells[BOARD_CELL_INDEX(liftCell->cellGroupIndex, liftCell->rowIndex, liftCell->columnIndex)];
    s32 dx;
    s32 dy;
    s32 dz;
    s32 i;
    s32 rail;
    s16 firstTrail;
    EntryCoord coord;

    /* The lift direction (an index of gDirectionCellStepX/Y/Z). kept: the for (;;) runs once and only sets the code layout. */
    for (;;) {
        if (liftDestination->columnIndex < liftCell->columnIndex) {
            gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_COLUMN_DOWN;
            break;
        }
        if (liftDestination->columnIndex > liftCell->columnIndex) {
            gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_COLUMN_UP;
            break;
        }
        if (liftDestination->cellGroupIndex < liftCell->cellGroupIndex) {
            gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_GROUP_DOWN;
            break;
        }
        if (liftDestination->cellGroupIndex > liftCell->cellGroupIndex) {
            gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_GROUP_UP;
            break;
        }
        if (liftDestination->rowIndex < liftCell->rowIndex) {
            gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_ROW_DOWN;
            break;
        }
        if (liftDestination->rowIndex > liftCell->rowIndex) {
            gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_ROW_UP;
            break;
        }
        gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_NONE;
        break;
    }
    dx = liftCell->cellGroupIndex - liftDestination->cellGroupIndex;
    dy = liftCell->rowIndex - liftDestination->rowIndex;
    dz = liftCell->columnIndex - liftDestination->columnIndex;
    /* kept: __builtin_sqrtf keeps the square root as the original emits it. */
    gBoardTable->liftTravel[liftIndex] = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    for (rail = liftIndex * LIFT_RAIL_SLOTS + LIFT_RAIL_FIRST_SLOT; rail < liftIndex * LIFT_RAIL_SLOTS + LIFT_RAIL_FIRST_SLOT + LIFT_RAIL_SLOTS; rail++) {
        gTransformPool->slots[rail].kind = -1;
    }
    coord = *liftCell;
    firstTrail = liftIndex * LIFT_RAIL_SLOTS + LIFT_RAIL_FIRST_SLOT;
    for (i = 0; i < gBoardTable->liftTravel[liftIndex]; i++) {
        coord.cellGroupIndex += gDirectionCellStepX[gBoardTable->liftDirection[liftIndex]];
        coord.rowIndex += gDirectionCellStepY[gBoardTable->liftDirection[liftIndex]];
        coord.columnIndex += gDirectionCellStepZ[gBoardTable->liftDirection[liftIndex]];
        boardCellTransformSetup(firstTrail + i + 1, &coord, BOARD_KIND_LOCKED);
        *entryCellAt(coord.cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS) + coord.rowIndex * BOARD_COLUMNS + coord.columnIndex) = BOARD_KIND_LOCKED;
    }
    boardCellTransformSetup(firstTrail, &gBoardTable->liftCoords[liftIndex], BOARD_KIND_LOCKED);
    boardCellTransformSetup(liftIndex + LIFT_FIRST_SLOT, &gBoardTable->liftCoords[liftIndex], liftKind);
    boardCellTransformSetup(liftIndex + LIFT_GHOST_FIRST_SLOT, liftDestination, liftKind);
    gTransformPool->slots[liftIndex + LIFT_GHOST_FIRST_SLOT].opacity = 0.5f;
}

/* Removes the lift at coord: hides its models and rails, clears the cells it travels over and frees its entry. */
void boardRemoveLift(EntryCoord *coord)
{
    s32 liftIndex = boardFindLiftAt(coord);
    s32 i;
    /* kept: the byte offset comes first in the address add. */
    TransformSlot *lift = transformSlotAt(liftIndex);
    s32 rail;
    EntryCoord cursor;
    s16 *cell;

    lift[LIFT_GHOST_FIRST_SLOT].kind =
        lift[LIFT_FIRST_SLOT].kind = -1;
    for (rail = 0; rail < LIFT_RAIL_SLOTS; rail++) {
        gTransformPool->slots[LIFT_RAIL_FIRST_SLOT + liftIndex * LIFT_RAIL_SLOTS + rail].kind = -1;
    }
    cursor = gBoardTable->liftCoords[liftIndex];
    for (i = 0; i < gBoardTable->liftTravel[liftIndex]; i++) {
        cursor.cellGroupIndex += gDirectionCellStepX[gBoardTable->liftDirection[liftIndex]];
        cursor.rowIndex += gDirectionCellStepY[gBoardTable->liftDirection[liftIndex]];
        cursor.columnIndex += gDirectionCellStepZ[gBoardTable->liftDirection[liftIndex]];
        cell = &gBoardTable->cells[BOARD_CELL_INDEX(cursor.cellGroupIndex, cursor.rowIndex, cursor.columnIndex)];
        *cell = 0;
    }
    gBoardTable->liftCoords[liftIndex].cellGroupIndex =
        gBoardTable->liftCoords[liftIndex].rowIndex =
        gBoardTable->liftCoords[liftIndex].columnIndex = 0;
    gBoardTable->liftTravel[liftIndex] = -1;
    gBoardTable->liftDirection[liftIndex] = LIFT_DIRECTION_NONE;
}

/* The lifts: LIFT_COUNT moving platforms of the board. Lift j is drawn by transform slot LIFT_FIRST_SLOT + j; its
   cell in gBoardTable holds 6 + the lane that drives it, gBoardTable->liftStrokeFrames[j] its travel in cells (-1 when the lift is
   absent) and gBoardTable->liftDirection[j] its LIFT_DIRECTION_* axis. */

s16 boardFindFreeLift(void)
{
    s32 liftIndex;

    for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
        if (gBoardTable->liftTravel[liftIndex] == -1) {
            return liftIndex;
        }
    }
    return -1;
}

/* Returns how many lift entries are free (travel -1). */
s16 boardCountFreeLifts(void)
{
    s32 liftIndex;
    s16 usedLiftCount = 0;

    for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
        if (gBoardTable->liftTravel[liftIndex] != -1) {
            usedLiftCount++;
        }
    }
    return LIFT_COUNT - usedLiftCount;
}

/* Returns the index of the lift whose transform slot is at coord, or -1. */
s16 boardFindLiftAt(EntryCoord *coord)
{
    s32 liftIndex;

    for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
        if (gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex].coord.cellGroupIndex == coord->cellGroupIndex
            && gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex].coord.rowIndex == coord->rowIndex
            && gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex].coord.columnIndex == coord->columnIndex) {
            return liftIndex;
        }
    }
    return -1;
}

/* Lane states (ScreenModeControl.liftState). */
#define LIFT_STATE_IDLE 0
#define LIFT_STATE_RISING 1
#define LIFT_STATE_LOWERING 2
#define LIFT_STATE_LOWERED 3
#define LIFT_STATE_RAISED 4
#define LIFT_STATE_HELD 5

/* Runs the lifts: each lane's button raises its lifts while held, then the lifts move their transforms one step and
   carry, push or knock back the actors on and around them. */
void boardLiftsUpdate(void) {
    EntryCoord coord;
    TransformPosition home;
    TransformPosition top;
    TransformPosition previous;
    TransformPosition delta;
    u16 held[CONTROLLER_PORT_COUNT];
    u16 pressed[CONTROLLER_PORT_COUNT];
    u16 laneButtons[LIFT_LANE_COUNT] = { PAD_CIRCLE, PAD_CROSS, PAD_TRIANGLE, PAD_SQUARE };
    f32 knockbackSpeeds[SPEED_LEVEL_COUNT] = { 0.2f, 0.3f, 0.4f };
    s32 laneIndex;
    s32 liftIndex;
    s32 actorIndex;
    s32 particleIndex;
    s32 divisor;
    s16 lane;
    s16 direction;
    s16 axis;
    TransformSlot *lift;
    MovingActorSlot *actor;
    ScreenModeControl *screenControl = &gScreenModeControlStorage;

    if (screenControl->modeBits & SCREEN_MODE_DEMO_INPUT) {
        pressed[0] = pressed[1] = held[0] = held[1] = screenControl->demoButtons;
    } else {
        held[0] = PadData[0].held;
        held[1] = PadData[1].held;
        pressed[0] = PadData[0].pressed;
        pressed[1] = PadData[1].pressed;
    }
    for (laneIndex = 0; laneIndex < LIFT_LANE_COUNT; laneIndex++) {
        switch (gScreenModeControlStorage.liftState[laneIndex]) {
        case LIFT_STATE_IDLE:
            if (held[gScreenModeControlStorage.liftPad[laneIndex]] & laneButtons[laneIndex]) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_RISING;
                gScreenModeControlStorage.liftHeight[laneIndex] = 1;
                for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
                    if (gBoardTable->liftTravel[liftIndex] > 0) {
                        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
                        coord = lift->coord;
                        lane = gBoardTable->cells[BOARD_CELL_INDEX(coord.cellGroupIndex, coord.rowIndex, coord.columnIndex)] - BOARD_KIND_LIFT_FIRST;
                        if (lane == laneIndex) {
                            soundPlay(-1, 1, gScreenModeControlStorage.speedLevel > 0 ? liftIndex + 11 : liftIndex + 1);
                            scoreAdd(gScreenModeControlStorage.liftPad[lane], 1);
                        }
                    }
                }
            }
            break;
        case LIFT_STATE_RISING:
            if (gScreenModeControlStorage.liftHeight[laneIndex]++ >= gScreenModeControlStorage.liftStrokeFrames) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_RAISED;
                gScreenModeControlStorage.liftHeight[laneIndex] = gScreenModeControlStorage.liftStrokeFrames;
                gScreenModeControlStorage.liftTimer[laneIndex] = 0;
            }
            break;
        case LIFT_STATE_LOWERING:
            if (gScreenModeControlStorage.liftHeight[laneIndex]-- <= 0) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_LOWERED;
                gScreenModeControlStorage.liftHeight[laneIndex] = 0;
                gScreenModeControlStorage.liftTimer[laneIndex] = 0;
            }
            break;
        case LIFT_STATE_LOWERED:
            if (gScreenModeControlStorage.liftTimer[laneIndex]++ >= LIFT_TIMER_FRAMES) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_IDLE;
            }
            break;
        case LIFT_STATE_RAISED:
            if (gScreenModeControlStorage.liftTimer[laneIndex]++ >= LIFT_TIMER_FRAMES) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_HELD;
            }
            break;
        case LIFT_STATE_HELD:
            if (!(held[gScreenModeControlStorage.liftPad[laneIndex]] & laneButtons[laneIndex])) {
                gScreenModeControlStorage.liftState[laneIndex] = LIFT_STATE_LOWERING;
                gScreenModeControlStorage.liftTimer[laneIndex] = 0;
                for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
                    if (gBoardTable->liftTravel[liftIndex] > 0) {
                        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
                        coord = lift->coord;
                        lane = gBoardTable->cells[BOARD_CELL_INDEX(coord.cellGroupIndex, coord.rowIndex, coord.columnIndex)] - BOARD_KIND_LIFT_FIRST;
                        if (lane == laneIndex) {
                            soundPlay(-1, 0, 8);
                        }
                    }
                }
            }
            break;
        }
        if (gScreenModeControlStorage.liftHeight[laneIndex] < 0) {
            gScreenModeControlStorage.liftHeight[laneIndex] = 0;
        }
        if (gScreenModeControlStorage.liftHeight[laneIndex] > gScreenModeControlStorage.liftStrokeFrames) {
            gScreenModeControlStorage.liftHeight[laneIndex] = gScreenModeControlStorage.liftStrokeFrames;
        }
    }

    for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
        if (gBoardTable->liftTravel[liftIndex] == -1) {
            continue;
        }
        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
        coord = lift->coord;
        lane = gBoardTable->cells[BOARD_CELL_INDEX(coord.cellGroupIndex, coord.rowIndex, coord.columnIndex)] - BOARD_KIND_LIFT_FIRST;
        boardCellCenter(&coord, &home);
        top = home;
        axis = gBoardTable->liftDirection[liftIndex];
        top.vector.x += gDirectionCellStepX[axis] * gBoardTable->liftTravel[liftIndex];
        top.vector.y += gDirectionCellStepY[axis] * gBoardTable->liftTravel[liftIndex];
        top.vector.z += gDirectionCellStepZ[axis] * gBoardTable->liftTravel[liftIndex];
        previous = lift->position;
        /* Eases quadratically between home (height 0) and the top of the stroke (full travel). */
        lift->position.vector.x = top.vector.x + (home.vector.x - top.vector.x)
            * ((gScreenModeControlStorage.liftStrokeFrames - gScreenModeControlStorage.liftHeight[lane])
               * (gScreenModeControlStorage.liftStrokeFrames - gScreenModeControlStorage.liftHeight[lane]))
            / (gScreenModeControlStorage.liftStrokeFrames * gScreenModeControlStorage.liftStrokeFrames);
        lift->position.vector.y = top.vector.y + (home.vector.y - top.vector.y)
            * ((gScreenModeControlStorage.liftStrokeFrames - gScreenModeControlStorage.liftHeight[lane])
               * (gScreenModeControlStorage.liftStrokeFrames - gScreenModeControlStorage.liftHeight[lane]))
            / (gScreenModeControlStorage.liftStrokeFrames * gScreenModeControlStorage.liftStrokeFrames);
        lift->position.vector.z = top.vector.z + (home.vector.z - top.vector.z)
            * ((gScreenModeControlStorage.liftStrokeFrames - gScreenModeControlStorage.liftHeight[lane])
               * (gScreenModeControlStorage.liftStrokeFrames - gScreenModeControlStorage.liftHeight[lane]))
            / (gScreenModeControlStorage.liftStrokeFrames * gScreenModeControlStorage.liftStrokeFrames);
        delta.vector.x = lift->position.vector.x - previous.vector.x;
        delta.vector.y = lift->position.vector.y - previous.vector.y;
        delta.vector.z = lift->position.vector.z - previous.vector.z;
        if (delta.vector.x != 0.0f || delta.vector.y != 0.0f || delta.vector.z != 0.0f) {
            if (lift->position.vector.y <= 2.0f) {
                backgroundNetImpulse(lift->position.vector.x + 1.0f, lift->position.vector.z + 1.0f, 0.25f);
            }
            /* Carry the actors standing on this lift. */
            for (actorIndex = 0; actorIndex < MOVING_ACTOR_COUNT; actorIndex++) {
                if (gMovingActorSlots.slots[actorIndex].id != -1 && gMovingActorSlots.slots[actorIndex].liftIndex == liftIndex) {
                    MovingActorSlot *rider = &gMovingActorSlots.slots[actorIndex];

                    rider->position.vector.x += delta.vector.x;
                    rider->position.vector.y += delta.vector.y;
                    rider->position.vector.z += delta.vector.z;
                    if (delta.vector.y == 0.0f) {
                        rider->walkTarget = lift->position;
                    }
                    {
                        float standY = gMovingActorSlots.slots[actorIndex].walkTarget.vector.y;
                        MovingActorSlot *raised = &gMovingActorSlots.slots[actorIndex];

                        raised->walkTarget.vector.y = standY + 0.35f;
                        raised->velocity.y += delta.vector.y * 0.35f;
                        if (raised->motionState == ACTOR_STATE_SLOPE) {
                            raised->motionState = ACTOR_STATE_WALKING;
                        }
                    }
                    if (delta.vector.y > 0.0f) {
                        gMovingActorSlots.slots[actorIndex].liftIndex = -1;
                        /* kept: __builtin_sinf and __builtin_cosf keep the loads in order across the calls. */
                        gMovingActorSlots.slots[actorIndex].velocity.x = __builtin_sinf(gMovingActorSlots.slots[actorIndex].rotation.vector.y)
                                                                         * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                        gMovingActorSlots.slots[actorIndex].velocity.z = __builtin_cosf(gMovingActorSlots.slots[actorIndex].rotation.vector.y)
                                                                         * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                    }
                }
            }
        }
        direction = LIFT_DIRECTION_NONE;
        if (delta.vector.x < 0.0f) {
            direction = LIFT_DIRECTION_GROUP_DOWN;
        }
        if (delta.vector.x > 0.0f) {
            direction = LIFT_DIRECTION_GROUP_UP;
        }
        if (delta.vector.y < 0.0f) {
            direction = LIFT_DIRECTION_ROW_DOWN;
        }
        if (delta.vector.y > 0.0f) {
            direction = LIFT_DIRECTION_ROW_UP;
        }
        if (delta.vector.z < 0.0f) {
            direction = LIFT_DIRECTION_COLUMN_DOWN;
        }
        if (delta.vector.z > 0.0f) {
            direction = LIFT_DIRECTION_COLUMN_UP;
        }
        if (direction == LIFT_DIRECTION_NONE) {
            continue;
        }
        if (delta.vector.x == 0.0f && delta.vector.y == 0.0f && delta.vector.z == 0.0f) {
            continue;
        }
        /* Push the actors this lift runs into. */
        for (actorIndex = 0; actorIndex < MOVING_ACTOR_COUNT; actorIndex++) {
            actor = &gMovingActorSlots.slots[actorIndex];
            if (actor->id == -1 || actor->liftIndex == liftIndex) {
                continue;
            }
            if (actor->position.vector.x + actor->extent.vector.x <= lift->position.vector.x - 0.5f
                || lift->position.vector.x + 0.5f <= actor->position.vector.x - actor->extent.vector.x
                || actor->position.vector.z + actor->extent.vector.z <= lift->position.vector.z - 0.5f
                || lift->position.vector.z + 0.5f <= actor->position.vector.z - actor->extent.vector.z
                || actor->position.vector.y + actor->extent.vector.y <= lift->position.vector.y - 0.5f
                || lift->position.vector.y + 0.5f <= actor->position.vector.y) {
                continue;
            }
            switch (direction) {
            case LIFT_DIRECTION_COLUMN_DOWN:
                actor->position.vector.z = lift->position.vector.z - 0.5f - actor->extent.vector.z * 1.01f;
                actor->velocity.z += delta.vector.z;
                actor->targetHeading = gDirectionFacingYaw[0];
                actor->direction = 0;
                break;
            case LIFT_DIRECTION_GROUP_UP:
                actor->position.vector.x = lift->position.vector.x + 0.5f + actor->extent.vector.x * 1.01f;
                actor->velocity.x += delta.vector.x;
                actor->targetHeading = gDirectionFacingYaw[1];
                actor->direction = 1;
                break;
            case LIFT_DIRECTION_COLUMN_UP:
                actor->position.vector.z = lift->position.vector.z + 0.5f + actor->extent.vector.z * 1.01f;
                actor->velocity.z += delta.vector.z;
                actor->targetHeading = gDirectionFacingYaw[2];
                actor->direction = 2;
                break;
            case LIFT_DIRECTION_GROUP_DOWN:
                actor->position.vector.x = lift->position.vector.x - 0.5f - actor->extent.vector.x * 1.01f;
                actor->velocity.x += delta.vector.x;
                actor->targetHeading = gDirectionFacingYaw[3];
                actor->direction = 3;
                break;
            case LIFT_DIRECTION_ROW_DOWN:
                actor->position.vector.y = lift->position.vector.y - 0.5f - actor->extent.vector.y * 1.01f;
                actor->velocity.y += delta.vector.y * 0.5f;
                break;
            case LIFT_DIRECTION_ROW_UP:
                actor->position.vector.y = lift->position.vector.y + 0.5f + 0.01f;
                actor->velocity.y += delta.vector.y * 0.5f;
                if (actor->motionState == ACTOR_STATE_SLOPE) {
                    actor->motionState = ACTOR_STATE_WALKING;
                }
                actor->velocity.x = sinf(actor->rotation.vector.y) * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                actor->velocity.z = cosf(actor->rotation.vector.y) * knockbackSpeeds[gScreenModeControlStorage.speedLevel];
                actor->targetHeading = actor->rotation.vector.y;
                soundPlay(actorIndex, 0, 4);
                actorVoicePlay(actorIndex, Get_Rnd(0, 1) == 0 ? 6 : 8);
                actorTableStartFaceEntry(actorIndex, 7);
                break;
            }
            if (direction >= 0 && direction < 5) {
                soundPlay(actorIndex, 0, 5);
                actorVoicePlay(actorIndex, Get_Rnd(8, 9));
                actorTableStartFaceEntry(actorIndex, 4);
                for (particleIndex = 0; particleIndex < 3; particleIndex++) {
                    f32 x;
                    f32 z;

                    divisor = Get_Rnd(1, 5);
                    x = sinf(gDirectionFacingYaw[direction] + Get_Rnd(-500, 500) / 1000.0f) / divisor;
                    divisor = Get_Rnd(1, 5);
                    z = cosf(gDirectionFacingYaw[direction] + Get_Rnd(-500, 500) / 1000.0f) / divisor;

                    transformParticleSpawn(gMovingActorSlots.slots[actorIndex].id + 39, &actor->position.vector, x, 0.25f, z, 0.5f);
                }
            }
            if (actor->motionState == ACTOR_STATE_WALKING) {
                actor->motionState = ACTOR_STATE_IDLE;
            }
            if (actorTableFindCollision(actorIndex) == -1) {
                continue;
            }
            actorTablePushOut(actorIndex);
            if (actorTableFindCollision(actorIndex) == -1) {
                continue;
            }
            soundPlay(actorIndex, 0, 3);
            actorVoicePlay(actorIndex, 10);
            actor->motionState = ACTOR_STATE_CRUSHED;
            actor->extent.vector.x = actor->extent.vector.z = 0.0f;
            actor->model->stateSpeed = 0.0f;
            actor->timer = 0;
            if (direction == LIFT_DIRECTION_COLUMN_DOWN || direction == LIFT_DIRECTION_COLUMN_UP) {
                actor->scale.vector.z = 0.0f;
            }
            if (direction == LIFT_DIRECTION_GROUP_UP || direction == LIFT_DIRECTION_GROUP_DOWN) {
                actor->scale.vector.x = 0.0f;
            }
            if (direction == LIFT_DIRECTION_ROW_DOWN || direction == LIFT_DIRECTION_ROW_UP) {
                actor->scale.vector.y = 0.0f;
            }
            switch (direction) {
            case LIFT_DIRECTION_COLUMN_DOWN:
                actor->position.vector.z = lift->position.vector.z - 0.5f;
                actor->velocity.z += delta.vector.z;
                break;
            case LIFT_DIRECTION_GROUP_UP:
                actor->position.vector.x = lift->position.vector.x + 0.5f;
                actor->velocity.x += delta.vector.x;
                break;
            case LIFT_DIRECTION_COLUMN_UP:
                actor->position.vector.z = lift->position.vector.z + 0.5f;
                actor->velocity.z += delta.vector.z;
                break;
            case LIFT_DIRECTION_GROUP_DOWN:
                actor->position.vector.x = lift->position.vector.x - 0.5f;
                actor->velocity.x += delta.vector.x;
                break;
            case LIFT_DIRECTION_ROW_DOWN:
                actor->position.vector.y = lift->position.vector.y - 0.5f;
                actor->velocity.y += delta.vector.y * 0.5f;
                break;
            case LIFT_DIRECTION_ROW_UP:
                actor->position.vector.y = lift->position.vector.y + 0.5f;
                actor->velocity.y += delta.vector.y * 0.5f;
                break;
            }
        }
    }
}

/* Sets up transform slot for the model of the cell at coord: a kind 1 block with another kind 1 block on top of
   it uses the stacked model, and a block below the new cell switches to its stacked model too. */
void boardCellTransformSetup(s16 transformSlotIndex, EntryCoord *coord, s16 cellKind)
{
    TransformSlot *transform;
    TransformPosition position;
    EntryCoord below;
    s16 cellKindWordOffset = cellKind * (sizeof(CellKindEntry) / sizeof(int));
    s16 modelKind = cellKindEntry(cellKindWordOffset)->modelKind;

    if (cellKind == BOARD_KIND_BLOCK && coord->rowIndex + 1 < BOARD_ROWS
        && gBoardTable->cells[(coord->rowIndex + 1) * BOARD_COLUMNS + (coord->cellGroupIndex * (BOARD_ROWS * BOARD_COLUMNS)
                                  + coord->columnIndex)] == cellKind) {
        modelKind += BOARD_MODEL_STACKED_OFFSET;
    }
    gScreenModeControlStorage.cellTransforms[BOARD_CELL_INDEX(coord->cellGroupIndex, coord->rowIndex, coord->columnIndex)] = transformSlotIndex;
    transform = &gTransformPool->slots[transformSlotIndex];
    boardCellCenter(coord, &position);
    transform->kind = modelKind;
    transform->position = position;
    transform->position.vector.w = 1.0f;
    transform->rotation.vector.x = transform->rotation.vector.z = 0.0f;
    transform->rotation.vector.w = 1.0f;
    transform->rotation.vector.y = cellKindEntry(cellKindWordOffset)->angle / 180.0f * 3.1415927f;
    transform->scale.vector.z = 1.0f;
    transform->scale.vector.y = 1.0f;
    transform->scale.vector.x = 1.0f;
    transform->scale.vector.w = 1.0f;
    transform->coord = *coord;
    below = *coord;
    below.rowIndex--;
    if (cellKind != 0 && coord->rowIndex >= 0
        && gBoardTable->cells[BOARD_CELL_INDEX(below.cellGroupIndex, below.rowIndex, below.columnIndex)] == 1) {
        (gTransformPool->slots + transformPoolFindAt(&below))->kind = gBoardCellKindTable[1].modelKind + BOARD_MODEL_STACKED_OFFSET;
    }
}

/* Returns the index of the live transform slot at coord, or -1. */
s16 transformPoolFindAt(EntryCoord *coord)
{
    s32 transformSlotIndex;

    for (transformSlotIndex = 0; transformSlotIndex < TRANSFORM_POOL_COUNT; transformSlotIndex++) {
        if (gTransformPool->slots[transformSlotIndex].kind != -1
            && coord->cellGroupIndex == gTransformPool->slots[transformSlotIndex].coord.cellGroupIndex
            && coord->rowIndex == gTransformPool->slots[transformSlotIndex].coord.rowIndex
            && coord->columnIndex == gTransformPool->slots[transformSlotIndex].coord.columnIndex) {
            return transformSlotIndex;
        }
    }
    return -1;
}

/* Advances the position, rotation, scale and alpha interpolations of actor by one step. Returns 1 when one of them changed, 0 while paused or the input delay runs. */
s32 actorStepInterpolation(MovingActorSlot *actor)
{
    s32 changed = 0;

    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_PAUSED) != 0 || gScreenModeControlStorage.inputDelayTicks > 0) {
        return 0;
    }
    if (actor->positionStep != -1) {
        Get_MiddlePoint(&actor->positionFrom.vector, &actor->positionTo.vector, actor->positionStep,
            actor->positionDuration, &actor->position.vector);
        actor->positionStep++;
        if (actor->positionStep > actor->positionDuration) {
            actor->positionStep = -1;
            actor->positionDuration = 0;
        }
        changed = 1;
    }
    if (actor->rotationStep != -1) {
        Get_MiddlePoint(&actor->rotationFrom.vector, &actor->rotationTo.vector, actor->rotationStep,
            actor->rotationDuration, &actor->rotation.vector);
        actor->rotationStep++;
        if (actor->rotationStep > actor->rotationDuration) {
            actor->rotationStep = -1;
            actor->rotationDuration = 0;
            if (actor->model != 0) {
                actor->targetHeading = actor->rotation.vector.y;
            }
        }
        changed = 1;
    }
    if (actor->scaleStep != -1) {
        actor->scale.vector.x = actor->scaleFrom.vector.x + (actor->scaleTo.vector.x - actor->scaleFrom.vector.x)
            * actor->scaleStep / actor->scaleDuration;
        actor->scale.vector.y = actor->scaleFrom.vector.y + (actor->scaleTo.vector.y - actor->scaleFrom.vector.y)
            * actor->scaleStep / actor->scaleDuration;
        actor->scale.vector.z = actor->scaleFrom.vector.z + (actor->scaleTo.vector.z - actor->scaleFrom.vector.z)
            * actor->scaleStep / actor->scaleDuration;
        actor->scaleStep++;
        if (actor->scaleStep > actor->scaleDuration) {
            actor->scaleStep = -1;
            actor->scaleDuration = 0;
        }
        changed = 1;
    }
    if (actor->alphaStep != -1) {
        actor->fadeAlpha = actor->alphaFrom + (actor->alphaTo - actor->alphaFrom)
            * actor->alphaStep / actor->alphaDuration;
        actor->alphaStep++;
        if (actor->alphaStep > actor->alphaDuration) {
            actor->alphaStep = -1;
            actor->alphaDuration = 0;
        }
        changed = 1;
    }
    return changed;
}

/* Steps the moving actors unless paused or input-delayed: motion, lifts, push-out and still-frame counting. Then copies every actor to its model and projects its screen position. */
void actorTableUpdate(void)
{
    s32 i;
    MovingActorSlot *actor;
    XenoActor *model;
    TransformPosition point;

    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_PAUSED) && gScreenModeControlStorage.inputDelayTicks <= 0) {
        for (i = 0; i < MOVING_ACTOR_COUNT; i++) {
            gMovingActorSlots.slots[i].previousPosition = gMovingActorSlots.slots[i].position;
            if (gMovingActorSlots.slots[i].id != -1) {
                actorTableStepMotion(i);
            }
        }
        if (gScreenModeControlStorage.screenMode == 9 || gScreenModeControlStorage.screenMode == 21
            || gScreenModeControlStorage.screenMode == 17) {
            boardLiftsUpdate();
        }
        actorTablePushOutAll();
        for (i = 0; i < MOVING_ACTOR_COUNT; i++) {
            if (gMovingActorSlots.slots[i].id == -1 || gMovingActorSlots.slots[i].liftIndex != -1) {
                continue;
            }
            if (gMovingActorSlots.slots[i].previousPosition.vector.x == gMovingActorSlots.slots[i].position.vector.x
                && gMovingActorSlots.slots[i].previousPosition.vector.y == gMovingActorSlots.slots[i].position.vector.y
                && gMovingActorSlots.slots[i].previousPosition.vector.z == gMovingActorSlots.slots[i].position.vector.z) {
                gMovingActorSlots.slots[i].stillFrames++;
            } else {
                gMovingActorSlots.slots[i].stillFrames = 0;
            }
        }
    } else {
        /* kept: the unused pointer keeps the four-pass loop; with an empty body the compiler would delete it. */
        for (i = 0; i < MOVING_ACTOR_COUNT; i++) {
            actor = &gMovingActorSlots.slots[i];
        }
    }
    if ((gScreenModeControlStorage.modeBits & SCREEN_MODE_PAUSED) || gScreenModeControlStorage.inputDelayTicks > 0) {
        for (i = 0; i < MOVING_ACTOR_COUNT; i++) {
            model = gMovingActorSlots.slots[i].model;
            if (gMovingActorSlots.slots[i].id != -1) {
                model->stateSpeed = 0.0f;
            }
        }
        return;
    }
    for (i = 0; i < MOVING_ACTOR_COUNT; i++) {
        actor = &gMovingActorSlots.slots[i];
        model = actor->model;
        if (actor->id == -1 || actor->motionState == ACTOR_STATE_SPAWNING
            || actor->motionState == ACTOR_STATE_SPAWN_HURRIED) {
            continue;
        }
        model->drawFlags = (model->drawFlags & ~0x8000) | 0x8000000;
        if (actor->eventFlags & ACTOR_EVENT_SHOWN) {
            model->drawFlags &= ~4;
        } else {
            model->drawFlags |= 4;
        }
        actorStepInterpolation(actor);
        model->position = actor->position.alignedVector;
        model->rotation = actor->rotation.alignedVector;
        model->scale = actor->scale.alignedVector;
        if (actor->fadeAlpha == 1.0f) {
            model->drawFlags &= ~0x10000;
        } else {
            model->alpha = actor->fadeAlpha;
            model->drawFlags |= 0x10000;
        }
        model->light = gScreenModeControlStorage.lightSets[2].actorLight;
        point = actor->position;
        point.vector.y += actor->extent.vector.y;
        boardProjectToScreen(&point.vector, &actor->screenPosition);
    }
}

/* Updates the falling, spinning and shrinking transforms, then draws every live transform slot. */
void transformPoolUpdateDraw(void)
{
    s32 transformSlotIndex;
    TransformSlot *transform;
    float distance;

    pxySetColorScale(&gScreenModeControlStorage.fadeColor);
    for (transformSlotIndex = 0; transformSlotIndex < TRANSFORM_POOL_COUNT; transformSlotIndex++) {
        transform = &gTransformPool->slots[transformSlotIndex];
        if (transform->kind == -1) {
            continue;
        }
        if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_PAUSED) && gScreenModeControlStorage.inputDelayTicks <= 0) {
            if (transform->flags & TRANSFORM_FLAG_FALLING) {
                transform->velocity.y -= 0.02f;
                transform->velocity.x *= 0.95f;
                transform->velocity.z *= 0.95f;
            }
            transform->position.vector.x += transform->velocity.x;
            transform->position.vector.y += transform->velocity.y;
            transform->position.vector.z += transform->velocity.z;
            if (transform->flags & TRANSFORM_FLAG_SPINNING) {
                transform->rotation.vector.y += 0.2f;
            }
            if (transform->flags & TRANSFORM_FLAG_SHRINKING) {
                transform->scale.vector.x = transform->scale.vector.y = transform->scale.vector.z
                    = floatApproach(transform->scale.vector.x, 0.0f, 8.0f);
                if (--transform->lifetime <= 0) {
                    transform->kind = -1;
                }
            }
        }
        xglMatrixStackUnit();
        xglMatrixStackTrans(&transform->position.vector);
        xglMatrixStackRotZ(transform->rotation.vector.z);
        xglMatrixStackRotY(transform->rotation.vector.y);
        xglMatrixStackRotX(transform->rotation.vector.x);
        xglMatrixStackScale(&transform->scale.vector);
        xglMatrixStackSave(transform->matrix);
        nmlModelSetLight(&gScreenModeControlStorage.lightSets[0].light);
        distance = Get_Distance3D(&transform->position.vector, &gScreenModeControlStorage.cameraPosition);
        if (transform->opacity < 1.0f) {
            if (distance < 1.0f) {
                continue;
            }
            nmlModelSetStencil(1);
            if (distance < 3.0f) {
                nmlModelSetTransparency(transform->opacity * (distance - 1.0f) * 0.5f);
            } else {
                nmlModelSetTransparency(transform->opacity);
            }
            nmlModelSetZwrite(1);
        } else if (transformSlotIndex != 5) {
            if (distance < 1.0f) {
                continue;
            }
            if (distance < 3.0f) {
                nmlModelSetStencil(1);
                nmlModelSetTransparency((distance - 1.0f) * 0.5f);
                nmlModelSetZwrite(1);
            }
        }
        nmlModelSetDrawMatrix(transform->matrix);
        nmlModelSetTexture(gLoadedResources[RESOURCE_TEXTURE(transform->kind)]);
        transform->phase = (transform->phase + 1) % 0x8000;
        pxySetAnimTime(transform->phase);
        pxySubmitModel(gLoadedResources[RESOURCE_MODEL(transform->kind)]);
    }
}

/* Returns the index of the effect record pair equal to pair (two bytes), or -1. */
s16 effectPairFind(u8 *effectBytePair)
{
    s32 effectPairIndex;

    for (effectPairIndex = 0; effectPairIndex < gWorldTable->shownGroupCount; effectPairIndex++) {
        if (effectBytePair[0] == gWorldTable->groupCodes[effectPairIndex].effectByteA
            && effectBytePair[1] == gWorldTable->groupCodes[effectPairIndex].effectByteB) {
            return effectPairIndex;
        }
    }
    return -1;
}

/* Copies the first effect byte pair of effect record effectRecordId into effectBytePairOut. */
void copyEffectRecordPair(s32 effectRecordId, u8 *effectBytePairOut)
{
    s32 effectRecordOffset = (effectRecordId << 16) >> 15;

    /* kept: the table header displacement stays on each byte load; array indexing adds an address instruction. */
    effectBytePairOut[0] = ((WorldTable *)(effectRecordOffset + (s32)gWorldTable))->groupCodes[0].effectByteA;
    effectBytePairOut[1] = ((WorldTable *)(effectRecordOffset + (s32)gWorldTable))->groupCodes[0].effectByteB;
}

/* Byte offset of a CellKindEntry field. */
#define ENTRY_FIELD_OFFSET(field) ((s32) &((CellKindEntry *) 0)->field)

/* A byte of the cell-kind table entry at word index 'word' (kind * words per entry, truncated to s16 as the original
   does), at the byte offset of a field. The offset is a parameter so the table address stays in one register. */
static inline u8 cellKindByte(s16 cellKindWordIndex, s32 cellKindFieldOffset)
{
    return ((u8 *) ((int *) gBoardCellKindTable + cellKindWordIndex))[cellKindFieldOffset];
}

/* Writes board source to the stage file of stage: a 48x48 preview bitmap, then the board. */
void boardSaveStageFile(s16 sourceBoard, s16 stageNumber)
{
    char path[] = "host0:/home/xeno/vcd-f/x3u/mg1/com/Stage/Stage_0000.BMP";
    unsigned char pixels[STAGE_FILE_PIXELS_SIZE];
    BoardBitmapHeader bitmapHeader;
    s32 fileDescriptor;
    s32 i;
    unsigned char *clearPixel;
    s32 cellGroupIndex;
    s32 rowIndex;
    s32 columnIndex;
    long long pixelByteOffset;
    s16 cellKind;
    s16 colorWord;

    path[47] = stageNumber / 100 + '0';
    path[48] = stageNumber / 10 % 10 + '0';
    path[49] = '0';
    path[50] = stageNumber % 10 + '0';
    sceRemove(path);
    fileDescriptor = sceOpen(path, 0x602, 0x1FF);
    bitmapHeader.signature = BMP_SIGNATURE;
    bitmapHeader.fileSize = STAGE_FILE_BOARD_OFFSET;
    bitmapHeader.reservedA = bitmapHeader.reservedB = 0;
    bitmapHeader.pixelOffset = STAGE_FILE_HEADER_SIZE;
    bitmapHeader.headerSize = BMP_INFO_HEADER_SIZE;
    bitmapHeader.width = STAGE_IMAGE_SIZE;
    bitmapHeader.height = STAGE_IMAGE_SIZE;
    bitmapHeader.planes = 1;
    bitmapHeader.bitsPerPixel = STAGE_IMAGE_BITS_PER_PIXEL;
    bitmapHeader.compression = 0;
    bitmapHeader.imageSize = STAGE_FILE_PIXELS_SIZE;
    bitmapHeader.horizontalResolution = 0;
    bitmapHeader.verticalResolution = 0;
    bitmapHeader.colorCount = 0;
    bitmapHeader.importantColorCount = 0;
    for (i = (STAGE_FILE_PIXELS_SIZE - 1), clearPixel = pixels + (STAGE_FILE_PIXELS_SIZE - 1); i >= 0; i--) {
        *clearPixel-- = 0;
    }
    for (rowIndex = 0; rowIndex < BOARD_ROWS; rowIndex++) {
        for (cellGroupIndex = 0; cellGroupIndex < BOARD_CELL_GROUPS; cellGroupIndex++) {
            for (columnIndex = 0; columnIndex < BOARD_COLUMNS; columnIndex++) {
                cellKind = gBoardTable[sourceBoard].cells[BOARD_CELL_INDEX(cellGroupIndex, rowIndex, columnIndex)];
                pixelByteOffset = 0x1A70 - rowIndex * 141 + cellGroupIndex * 6 - columnIndex * 288;
                colorWord = cellKind * (sizeof(CellKindEntry) / sizeof(int));
                if (cellKind != 0) {
                    u8 red;
                    u8 green;
                    u8 blue;
                    red = cellKindByte(colorWord, ENTRY_FIELD_OFFSET(red));
                    green = cellKindByte(colorWord, ENTRY_FIELD_OFFSET(green));
                    blue = cellKindByte(colorWord, ENTRY_FIELD_OFFSET(blue));
                    pixels[pixelByteOffset + 2] = red;
                    pixels[pixelByteOffset + 1] = green;
                    pixels[pixelByteOffset] = blue;
                    pixels[pixelByteOffset + 5] = red;
                    pixels[pixelByteOffset + 4] = green;
                    pixels[pixelByteOffset + 3] = blue;
                    pixels[pixelByteOffset - 142] = red;
                    pixels[pixelByteOffset - 143] = green;
                    pixels[pixelByteOffset - 144] = blue;
                    pixels[pixelByteOffset - 139] = red;
                    pixels[pixelByteOffset - 140] = green;
                    pixels[pixelByteOffset - 141] = blue;
                }
            }
        }
    }
    sceWrite(fileDescriptor, &bitmapHeader.signature, sizeof(bitmapHeader.signature));
    sceWrite(fileDescriptor, &bitmapHeader.fileSize, 4);
    sceWrite(fileDescriptor, &bitmapHeader.reservedA, sizeof(bitmapHeader.reservedA));
    sceWrite(fileDescriptor, &bitmapHeader.reservedB, sizeof(bitmapHeader.reservedB));
    sceWrite(fileDescriptor, &bitmapHeader.pixelOffset, 4);
    sceWrite(fileDescriptor, &bitmapHeader.headerSize, 4);
    sceWrite(fileDescriptor, &bitmapHeader.width, 4);
    sceWrite(fileDescriptor, &bitmapHeader.height, 4);
    sceWrite(fileDescriptor, &bitmapHeader.planes, sizeof(bitmapHeader.planes));
    sceWrite(fileDescriptor, &bitmapHeader.bitsPerPixel, sizeof(bitmapHeader.bitsPerPixel));
    sceWrite(fileDescriptor, &bitmapHeader.compression, 4);
    sceWrite(fileDescriptor, &bitmapHeader.imageSize, 4);
    sceWrite(fileDescriptor, &bitmapHeader.horizontalResolution, 4);
    sceWrite(fileDescriptor, &bitmapHeader.verticalResolution, 4);
    sceWrite(fileDescriptor, &bitmapHeader.colorCount, 4);
    sceWrite(fileDescriptor, &bitmapHeader.importantColorCount, 4);
    sceWrite(fileDescriptor, pixels, sizeof(pixels));
    gBoardTable[sourceBoard].cameraFocus = gScreenModeControlStorage.cameraFocus;
    gBoardTable[sourceBoard].cameraPitch = gScreenModeControlStorage.cameraPitch;
    gBoardTable[sourceBoard].cameraYaw = gScreenModeControlStorage.cameraYaw;
    gBoardTable[sourceBoard].cameraDistance = gScreenModeControlStorage.cameraDistance;
    sceWrite(fileDescriptor, &gBoardTable[sourceBoard], sizeof(BoardImage));
    sceClose(fileDescriptor);
    gBoardTable[stageNumber + STAGE_CACHE_BOARD_BASE] = gBoardTable[sourceBoard];
    gScreenModeControlStorage.stageCacheLoaded[stageNumber] = 1;
    optionStageBitClear(stageNumber);
}
/* Loads saved stage `stage` into board `destination` of gBoardTable (-1: only check that it exists). The
   stage file is read into the board at gSpareBoard, its board data moved to the start of that buffer, and kept as
   board stage + 2 so the next load needs no CD read. Returns 0 when the file is missing. */
int boardLoadStageFile(s16 destinationBoard, s16 stageNumber)
{
    unsigned char *fileBoard;
    BoardImage *spareBoard;
    char path[] = "mg1\\com\\Stage\\Stage_0000.BMP";

    /* kept: fileBoard is set in two steps, the same as the buffer pointer below. */
    fileBoard = (unsigned char *) gSpareBoard;
    fileBoard += STAGE_FILE_BOARD_OFFSET;
    spareBoard = gSpareBoard;

    if (gScreenModeControlStorage.stageCacheLoaded[stageNumber] == 1) {
        if (destinationBoard == -1) {
            return 1;
        }
        gBoardTable[destinationBoard] = gBoardTable[stageNumber + STAGE_CACHE_BOARD_BASE];
    } else {
        path[20] = stageNumber / 100 + '0';
        path[21] = stageNumber / 10 % 10 + '0';
        path[22] = '0';
        path[23] = stageNumber % 10 + '0';
        if (xglCdGetFileSize(path) <= 0) {
            return 0;
        }
        if (destinationBoard == -1) {
            return 1;
        }
        xglCdReadFile(path, gSpareBoard, CD_READ_NO_EXTRACT, CD_NOTIFY_DUMMY);
        memmove(gSpareBoard, fileBoard, sizeof(BoardImage));
        gBoardTable[destinationBoard] = *spareBoard;
        gScreenModeControlStorage.stageCacheLoaded[stageNumber] = 1;
        gBoardTable[stageNumber + STAGE_CACHE_BOARD_BASE] = *spareBoard;
    }
    return 1;
}

/* Swaps boards 0 and 1 of gBoardTable through the board at gSpareBoard. */
void boardSwapFirstTwo(void)
{
    BoardImage *spareBoard = gSpareBoard;

    *spareBoard = gBoardTable[0];
    gBoardTable[0] = gBoardTable[1];
    gBoardTable[1] = *spareBoard;
}

s16 boardSolidSlotAtPoint(TransformPosition *point);

/* Probes twelve points of the actor's box (four corners at the feet, the top and half height) with
   boardSolidSlotAtPoint; returns the first hit, or -1. */
int actorTableFindCollision(s16 actorIndex)
{
    TransformPosition points[ACTOR_PROBE_POINTS];
    s32 i;
    s16 hit;

    for (i = 0; i < ACTOR_PROBE_POINTS; i++) {
        points[i].vector = gMovingActorSlots.slots[actorIndex].position.vector;
    }
    points[0].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[0].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[1].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[1].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[2].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[2].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[3].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[3].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[4].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[4].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[4].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[5].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[5].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[5].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[6].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[6].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[6].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[7].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[7].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[7].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y;
    points[8].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[8].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[8].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    points[9].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[9].vector.z -= gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[9].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    points[10].vector.x -= gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[10].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[10].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    points[11].vector.x += gMovingActorSlots.slots[actorIndex].extent.vector.x;
    points[11].vector.z += gMovingActorSlots.slots[actorIndex].extent.vector.z;
    points[11].vector.y += gMovingActorSlots.slots[actorIndex].extent.vector.y * 0.5f;
    debugDrawPoints(points, &points[7], 1);
    for (i = 0; i < 4; i++) {
        debugDrawLine(&points[i], &points[i + 4], 1);
    }
    for (i = 0; i < ACTOR_PROBE_POINTS; i++) {
        hit = boardSolidSlotAtPoint(&points[i]);
        if (hit != -1) {
            debugDrawMarker(&points[i], 5, 0.2f);
            return hit;
        }
    }
    return -1;
}

/* Returns the index of the lift whose box overlaps the actor's box, or -1. Nothing calls it. */
s8 actorFindStandingLift(s16 actorIndex)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    TransformSlot *lift;
    s32 liftIndex;

    for (liftIndex = 0; liftIndex < LIFT_COUNT; liftIndex++) {
        if (gBoardTable->liftTravel[liftIndex] == -1) {
            continue;
        }
        lift = &gTransformPool->slots[LIFT_FIRST_SLOT + liftIndex];
        if (actor->position.vector.x + actor->extent.vector.x <= lift->position.vector.x - 0.5f
            || lift->position.vector.x + 0.5f <= actor->position.vector.x - actor->extent.vector.x
            || actor->position.vector.z + actor->extent.vector.z <= lift->position.vector.z - 0.5f
            || lift->position.vector.z + 0.5f <= actor->position.vector.z - actor->extent.vector.z
            || actor->position.vector.y + actor->extent.vector.y <= lift->position.vector.y - 0.5f
            || lift->position.vector.y + 0.5f <= actor->position.vector.y) {
            continue;
        }
        return liftIndex;
    }
    return -1;
}

/* 1 when the box of actor `actorIndex` (position +- extent, from its feet up) overlaps the model on the cell at
   coord (+-0.5); 0 when not or when the cell has no model. */
s32 actorTableOverlapsCell(s16 actorIndex, EntryCoord *coord)
{
    MovingActorSlot *actor = &gMovingActorSlots.slots[actorIndex];
    s16 transformIndex = transformPoolFindAt(coord);
    TransformSlot *transform;

    if (transformIndex == -1) {
        return 0;
    }
    transform = &gTransformPool->slots[transformIndex];
    if (actor->position.vector.x + actor->extent.vector.x <= transform->position.vector.x - 0.5f) {
        return 0;
    }
    if (transform->position.vector.x + 0.5f <= actor->position.vector.x - actor->extent.vector.x) {
        return 0;
    }
    if (actor->position.vector.z + actor->extent.vector.z <= transform->position.vector.z - 0.5f) {
        return 0;
    }
    if (transform->position.vector.z + 0.5f <= actor->position.vector.z - actor->extent.vector.z) {
        return 0;
    }
    if (actor->position.vector.y + actor->extent.vector.y <= transform->position.vector.y - 0.5f) {
        return 0;
    }
    if (transform->position.vector.y + 0.5f <= actor->position.vector.y) {
        return 0;
    }
    return 1;
}

/* The transform slot of the lift or board cell that point is inside, or -1. Slopes (kinds 2..5) count only below
   their surface; other cells only when their kind is standable. */
s16 boardSolidSlotAtPoint(TransformPosition *point)
{
    EntryCoord coord;
    TransformPosition center;
    s32 i;
    s16 cellKind;
    s16 propertyWord;
    f32 height = 0.0f;
    f32 fractionX;
    f32 fractionZ;

    for (i = 0; i < LIFT_COUNT; i++) {
        if (gBoardTable->liftTravel[i] != -1) {
            TransformSlot *lift = &gTransformPool->slots[i + LIFT_FIRST_SLOT];
            if (point->vector.x <= lift->position.vector.x - 0.5f
                || point->vector.x >= lift->position.vector.x + 0.5f
                || point->vector.y <= lift->position.vector.y - 0.5f
                || point->vector.y >= lift->position.vector.y + 0.5f
                || point->vector.z <= lift->position.vector.z - 0.5f
                || point->vector.z >= lift->position.vector.z + 0.5f) {
                continue;
            }
            return i + LIFT_FIRST_SLOT;
        }
    }
    boardCellAtPosition(point, &coord);
    if ((u16)coord.cellGroupIndex >= BOARD_CELL_GROUPS) {
        return -1;
    }
    if ((u16)coord.rowIndex >= BOARD_ROWS) {
        return -1;
    }
    if ((u16)coord.columnIndex >= BOARD_COLUMNS) {
        return -1;
    }
    cellKind = gBoardTable->cells[BOARD_CELL_INDEX(coord.cellGroupIndex, coord.rowIndex, coord.columnIndex)];
    /* gBoardCellKindTable[kind].standable, read as word kind * 7 + 2 of the table through a short index (kept: the
       word index is truncated to 16 bits; a field access is not). */
    propertyWord = cellKind * (sizeof(CellKindEntry) / sizeof(int)) + BOARD_ENTRY_STANDABLE_WORD;
    if (cellKind >= BOARD_KIND_SLOPE_FIRST && cellKind <= BOARD_KIND_SLOPE_LAST) {
        boardCellCenter(&coord, &center);
        fractionX = point->vector.x - (s32)point->vector.x;
        fractionZ = point->vector.z - (s32)point->vector.z;
        switch (cellKind) {
        case 2:
            height = gScreenModeControlStorage.boardOrigin.vector.y + fractionZ + coord.rowIndex;
            break;
        case 3:
            height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionX + coord.rowIndex;
            break;
        case 4:
            height = gScreenModeControlStorage.boardOrigin.vector.y + 1.0f - fractionZ + coord.rowIndex;
            break;
        case 5:
            height = gScreenModeControlStorage.boardOrigin.vector.y + fractionX + coord.rowIndex;
            break;
        }
        if (point->vector.y < height) {
            return transformPoolFindAt(&coord);
        }
        return -1;
    }
    if (((int *) gBoardCellKindTable)[propertyWord] == 1) {
        return transformPoolFindAt(&coord);
    }
    return -1;
}
