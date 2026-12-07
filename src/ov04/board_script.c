/*
 * OV04 original TU 16: 0x00a9e368..0x00a9f6e0 (22 functions)
 */
#include "common.h"
#include "ov04/board.h"
#include "ov04/get.h"
#include "ov04/libc.h"
#include "ov04/actor.h"
#include "ov04/board_play.h"
#include "ov04/hud.h"
#include "ov04/voice.h"
#include "ov04/minigame_main.h"
#include "ov04/pad.h"
#include "ov04/main_calls.h"
#include "ov04/board_script.h"
#include "ov04/work_area.h"

/* Operand value that turns a script switch off (commands that set or clear one mode flag). */
#define SCRIPT_OPERAND_OFF 0xC

/* Operand value that turns a script switch on. */
#define SCRIPT_SWITCH_ON 10
/* Operand value of the wait-button command that waits for a press (any other value waits for the release). */
#define SCRIPT_BUTTON_WAIT_PRESS 10
/* Operand 4 of the message commands: 0xF selects the flag variant of the message. */
#define SCRIPT_MESSAGE_FLAG_VARIANT 0xF

/* Command numbers, the case labels of boardScriptUpdate. The operand counts are in gBoardScriptOperandCounts. */
#define SCRIPT_CMD_SET_CAMERA 0
#define SCRIPT_CMD_LOCK_CAMERA 1
#define SCRIPT_CMD_SET_PAUSED 2
#define SCRIPT_CMD_WAIT_FRAMES 3
#define SCRIPT_CMD_WAIT_BUTTON 4
#define SCRIPT_CMD_WAIT_ACTOR_AT_CELL 5
#define SCRIPT_CMD_SPAWN_CHARACTER 6
#define SCRIPT_CMD_EXPIRE_LONGEST_ACTOR 7
#define SCRIPT_CMD_SET_DEMO_BUTTONS_AND_FLAG 8
#define SCRIPT_CMD_SET_DEMO_BUTTONS 9
#define SCRIPT_CMD_SET_DEMO_INPUT 10
#define SCRIPT_CMD_CALL_ENTRY 11
#define SCRIPT_CMD_SHOW_MESSAGE 12
#define SCRIPT_CMD_SHOW_ACTOR_MESSAGE 13
#define SCRIPT_CMD_SHOW_LIFT_MESSAGE 14
#define SCRIPT_CMD_SHOW_CELL_MESSAGE 15
#define SCRIPT_CMD_SHOW_SCREEN_MESSAGE 16
#define SCRIPT_CMD_CLOSE_MESSAGE 17
#define SCRIPT_CMD_NOOP 18
#define SCRIPT_CMD_STOP 19
/* Marker words of the script layout, found by boardScriptFindSection: the stage marker is followed by the stage number. */
#define SCRIPT_MARK_STAGE 0x12
#define SCRIPT_END 0x14
/* Every scan of the script stops at this index. */
#define BOARD_SCRIPT_SCAN_LIMIT 0xC00

/* Values of gBoardScriptWaitState (0 means the script runs on). */
#define SCRIPT_WAIT_FRAMES 1
#define SCRIPT_WAIT_BUTTON 2
#define SCRIPT_WAIT_ACTOR_AT_CELL 3
#define SCRIPT_WAIT_STOPPED 4

/* Button operands of the wait-button and demo-button commands: 2..9 name the pad buttons in this order. */
#define SCRIPT_BUTTON_CIRCLE 2
#define SCRIPT_BUTTON_CROSS 3
#define SCRIPT_BUTTON_TRIANGLE 4
#define SCRIPT_BUTTON_SQUARE 5
#define SCRIPT_BUTTON_L1 6
#define SCRIPT_BUTTON_R1 7
#define SCRIPT_BUTTON_L2 8
#define SCRIPT_BUTTON_R2 9

/* Message kind of the messages the script shows (command 17 closes them). */
#define MESSAGE_KIND_SCRIPT 0x1D
/* The newest message slot, command 17 searches the message slots from here down to 0. */
#define MESSAGE_SLOT_LAST 31
/* The first of the placed records that boardScriptUpdate rescales at random. */
#define PLACED_RECORD_FIRST_SCALED 0x4A

/* modeBits 0x8 while a board script runs: set when the stage has a section, cleared when the script stops. */

extern s16 gBoardScriptSectionStart;
extern s16 gBoardScriptSectionEnd;
extern s16 gBoardScriptOperandCounts[]; /* the number of operands of each script command */
extern s16 gBoardScript[];               /* the board script: commands, each followed by its operands */

extern s16 gBoardScriptCursor;
extern s16 gBoardScriptWaitState;
extern s16 gBoardScriptWaitFrames;
extern s16 gBoardScriptButtonOperand;
extern s16 gBoardScriptButtonWaitMode;
extern s16 gBoardScriptWaitActorSlot;
extern s16 gBoardScriptWaitCell[];
void boardScriptSetCamera(void);

void boardScriptSetDemoButtonsAndFlag(void);
void boardScriptStop(void);
void boardScriptSpawnCharacter(void);
void boardScriptSetPaused(void);
void boardScriptLockCamera(void);
void boardScriptShowMessage(void);
void boardScriptHurrySpawn(void);
void boardScriptWaitFrames(void);
void boardScriptWaitActorAtCell(void);
void boardScriptWaitButton(void);
void boardScriptSetDemoButtons(void);
void boardScriptSetDemoInput(void);
void boardScriptShowActorMessage(void);
void boardScriptShowLiftMessage(void);
void boardScriptShowCellMessage(void);
void boardScriptShowScreenMessage(void);
void boardScriptCloseMessage(void);
s32 boardScriptAddLogEntry(void);
void boardScriptNoop(void);

/* Runs the board script while modeBits 0x08 is set: executes commands until one waits, then counts down the wait or
   checks the button or actor cell the script names. Also rescales one of the placed records 0x4A..0x52 at random. */
void boardScriptUpdate(void)
{
    EntryCoord actorCell;
    s16 recordNumber;

    if (!(gScreenModeControlStorage.modeBits & SCREEN_MODE_SCRIPT_RUNNING)) {
        return;
    }
    /* Get_Rnd(0, 0) is always 0, so the random rescale below always runs. */
    if (Get_Rnd(0, 0) == 0) {
        recordNumber = Get_Rnd(0, 8) + PLACED_RECORD_FIRST_SCALED;
        placedRecordSetScale(recordNumber, Get_Rnd(50, 150) / 200.0f, 4.0f);
    }
    while (gBoardScriptWaitState == 0) {
        switch (gBoardScript[gBoardScriptCursor]) {
        case SCRIPT_CMD_SET_CAMERA:
            boardScriptSetCamera();
            break;
        case SCRIPT_CMD_LOCK_CAMERA:
            boardScriptLockCamera();
            break;
        case SCRIPT_CMD_SET_PAUSED:
            boardScriptSetPaused();
            break;
        case SCRIPT_CMD_WAIT_FRAMES:
            boardScriptWaitFrames();
            break;
        case SCRIPT_CMD_WAIT_BUTTON:
            boardScriptWaitButton();
            break;
        case SCRIPT_CMD_WAIT_ACTOR_AT_CELL:
            boardScriptWaitActorAtCell();
            break;
        case SCRIPT_CMD_SPAWN_CHARACTER:
            boardScriptSpawnCharacter();
            break;
        case SCRIPT_CMD_EXPIRE_LONGEST_ACTOR:
            boardScriptHurrySpawn();
            break;
        case SCRIPT_CMD_SET_DEMO_BUTTONS_AND_FLAG:
            boardScriptSetDemoButtonsAndFlag();
            break;
        case SCRIPT_CMD_SET_DEMO_BUTTONS:
            boardScriptSetDemoButtons();
            break;
        case SCRIPT_CMD_SET_DEMO_INPUT:
            boardScriptSetDemoInput();
            break;
        case SCRIPT_CMD_CALL_ENTRY:
            boardScriptAddLogEntry();
            break;
        case SCRIPT_CMD_SHOW_MESSAGE:
            boardScriptShowMessage();
            break;
        case SCRIPT_CMD_SHOW_ACTOR_MESSAGE:
            boardScriptShowActorMessage();
            break;
        case SCRIPT_CMD_SHOW_LIFT_MESSAGE:
            boardScriptShowLiftMessage();
            break;
        case SCRIPT_CMD_SHOW_CELL_MESSAGE:
            boardScriptShowCellMessage();
            break;
        case SCRIPT_CMD_SHOW_SCREEN_MESSAGE:
            boardScriptShowScreenMessage();
            break;
        case SCRIPT_CMD_CLOSE_MESSAGE:
            boardScriptCloseMessage();
            break;
        case SCRIPT_CMD_NOOP:
            boardScriptNoop();
            break;
        case SCRIPT_CMD_STOP:
            boardScriptStop();
            break;
        }
    }
    switch (gBoardScriptWaitState) {
    case SCRIPT_WAIT_FRAMES:
        if (gBoardScriptWaitFrames-- <= 0) {
            gBoardScriptWaitState = 0;
            gBoardScriptWaitFrames = -1;
        }
        break;
    case SCRIPT_WAIT_BUTTON:
        if (gBoardScriptButtonWaitMode == SCRIPT_BUTTON_WAIT_PRESS) {
            switch (gBoardScriptButtonOperand) {
            case SCRIPT_BUTTON_CIRCLE:
                if (PadData[0].pressed & PAD_CIRCLE) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_CROSS:
                if (PadData[0].pressed & PAD_CROSS) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_TRIANGLE:
                if (PadData[0].pressed & PAD_TRIANGLE) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_SQUARE:
                if (PadData[0].pressed & PAD_SQUARE) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_L1:
                if (PadData[0].pressed & PAD_L1) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_R1:
                if (PadData[0].pressed & PAD_R1) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_L2:
                if (PadData[0].pressed & PAD_L2) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_R2:
                if (PadData[0].pressed & PAD_R2) {
                    gBoardScriptWaitState = 0;
                }
                break;
            }
            if (gBoardScriptWaitState == 0) {
                soundPlay(-1, 5, 2);
            }
        } else {
            switch (gBoardScriptButtonOperand) {
            case SCRIPT_BUTTON_CIRCLE:
                if (!(PadData[0].held & PAD_CIRCLE)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_CROSS:
                if (!(PadData[0].held & PAD_CROSS)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_TRIANGLE:
                if (!(PadData[0].held & PAD_TRIANGLE)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_SQUARE:
                if (!(PadData[0].held & PAD_SQUARE)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_L1:
                if (!(PadData[0].held & PAD_L1)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_R1:
                if (!(PadData[0].held & PAD_R1)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_L2:
                if (!(PadData[0].held & PAD_L2)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            case SCRIPT_BUTTON_R2:
                if (!(PadData[0].held & PAD_R2)) {
                    gBoardScriptWaitState = 0;
                }
                break;
            }
        }
        break;
    case SCRIPT_WAIT_ACTOR_AT_CELL:
        if (gMovingActorSlots.slots[gBoardScriptWaitActorSlot].id != -1) {
            actorTableQueryPosition(gBoardScriptWaitActorSlot, &actorCell, 0.0f, 0.0f, 0.0f);
            if (actorCell.cellGroupIndex == gBoardScriptWaitCell[0]
                && actorCell.rowIndex == gBoardScriptWaitCell[1]
                && actorCell.columnIndex == gBoardScriptWaitCell[2]) {
                gBoardScriptWaitState = 0;
            }
        }
        break;
    }
}

/* Finds the script section of the current stage: the 0x12 marker followed by the stage number, ended by the 0x13
 * marker. Returns 0 and clears modeBits 0x08 when the stage has no section; exits when the section has no end. */
int boardScriptFindSection(void)
{
    s16 scanCursor;

    gBoardScriptSectionStart = -1;
    gBoardScriptSectionEnd = -1;
    for (scanCursor = 0; scanCursor < BOARD_SCRIPT_SCAN_LIMIT && gBoardScript[scanCursor] != SCRIPT_END;
         scanCursor += 1 + gBoardScriptOperandCounts[gBoardScript[scanCursor]]) {
        if (gBoardScript[scanCursor] == SCRIPT_MARK_STAGE && gBoardScript[scanCursor + 1] == gScreenModeControlStorage.stageNumber) {
            gBoardScriptSectionStart = scanCursor + 2;
            break;
        }
    }
    if (gBoardScriptSectionStart == -1) {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_SCRIPT_RUNNING;
        return 0;
    }
    for (; scanCursor < BOARD_SCRIPT_SCAN_LIMIT; scanCursor += 1 + gBoardScriptOperandCounts[gBoardScript[scanCursor]]) {
        if (gBoardScript[scanCursor] == SCRIPT_CMD_STOP) {
            gBoardScriptSectionEnd = scanCursor;
            break;
        }
    }
    if (gBoardScriptSectionEnd == -1) {
        exit(1);
    }
    recordTextShowEntry(0x37E, 0x4A, 0x20, 0x38, 0x10, 0.5f, 0, -1);
    gBoardScriptWaitState = 0;
    gBoardScriptCursor = gBoardScriptSectionStart;
    gScreenModeControlStorage.modeBits |= SCREEN_MODE_SCRIPT_RUNNING;
    return 1;
}

/* Script command 0: points the camera at a cell, with two angles (degrees) and a distance (hundredths). */
void boardScriptSetCamera(void)
{
    EntryCoord focusCell;
    TransformPosition focusPosition;

    focusCell.cellGroupIndex = gBoardScript[gBoardScriptCursor + 1];
    focusCell.rowIndex = gBoardScript[gBoardScriptCursor + 2];
    focusCell.columnIndex = gBoardScript[gBoardScriptCursor + 3];
    boardCellCenter(&focusCell, &focusPosition);
    gScreenModeControlStorage.cameraFocusTarget = focusPosition;
    gScreenModeControlStorage.cameraFocus = focusPosition;
    gScreenModeControlStorage.cameraPitchHome = gScreenModeControlStorage.cameraPitchTarget
        = gBoardScript[gBoardScriptCursor + 4] / 180.0f * 3.1415927f;
    gScreenModeControlStorage.cameraYawHome = gScreenModeControlStorage.cameraYawTarget
        = gBoardScript[gBoardScriptCursor + 5] / 180.0f * 3.1415927f;
    gScreenModeControlStorage.cameraDistanceHome = gScreenModeControlStorage.cameraDistanceTarget
        = gBoardScript[gBoardScriptCursor + 6] / 100.0f;
    gBoardScriptCursor += 7;
}

/* Script command 1: locks the camera (modeBits 0x20), or unlocks it when the operand is 0xC, then advances past the two words. */
void boardScriptLockCamera(void)
{
    if (gBoardScript[gBoardScriptCursor + 1] == SCRIPT_OPERAND_OFF) {
        gScreenModeControlStorage.modeBits &= ~0x20;
    } else {
        gScreenModeControlStorage.modeBits |= 0x20;
    }
    gBoardScriptCursor += 2;
}

/* Script command 2: sets SCREEN_MODE_PAUSED when the operand is 1, clears it otherwise, then advances two words. */
void boardScriptSetPaused(void)
{
    if (gBoardScript[gBoardScriptCursor + 1] == 1) {
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_PAUSED;
    } else {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_PAUSED;
    }
    gBoardScriptCursor += 2;
}

/* Script command 3: starts a wait of the operand's frame count (wait state 1), counted down once per update. */
void boardScriptWaitFrames(void)
{
    u16 waitFrames;

    gBoardScriptWaitState = SCRIPT_WAIT_FRAMES;
    waitFrames = gBoardScript[gBoardScriptCursor + 1];
    gBoardScriptCursor += 2;
    gBoardScriptWaitFrames = waitFrames;
}

/* Script command 4: waits (wait state 2) for the pad button named by operand 1 (2 circle .. 9 R2). Operand 2 of 10
 * waits for the press, any other value for the release. */
void boardScriptWaitButton(void)
{
    gBoardScriptWaitState = SCRIPT_WAIT_BUTTON;
    gBoardScriptButtonOperand = gBoardScript[gBoardScriptCursor + 1];
    gBoardScriptButtonWaitMode = gBoardScript[gBoardScriptCursor + 2];
    gBoardScriptCursor += 3;
}

/* Script command 5: waits (wait state 3) until the moving actor in slot operand 1 stands on the cell given by
 * operands 2 to 4 (cell group, row, column). */
void boardScriptWaitActorAtCell(void)
{
    gBoardScriptWaitState = SCRIPT_WAIT_ACTOR_AT_CELL;
    gBoardScriptWaitActorSlot = gBoardScript[gBoardScriptCursor + 1];
    gBoardScriptWaitCell[0] = gBoardScript[gBoardScriptCursor + 2];
    gBoardScriptWaitCell[1] = gBoardScript[gBoardScriptCursor + 3];
    gBoardScriptWaitCell[2] = gBoardScript[gBoardScriptCursor + 4];
    gBoardScriptCursor += 5;
}

/* Script command 6: spawns the character named by operand 1 (actorTableSpawn with its sound), then advances two words. */
void boardScriptSpawnCharacter(void)
{
    actorTableSpawn(gBoardScript[gBoardScriptCursor + 1], 1);
    gBoardScriptCursor += 2;
}

/* Script command 7: hurries the next spawn (actorTableHurryLongestSpawn). */
void boardScriptHurrySpawn(void)
{
    actorTableHurryLongestSpawn();
    gBoardScriptCursor += 1;
}

/* Script command 8: enables demo input with the buttons whose next eight operands are 10 (circle, cross, triangle,
 * square, L1, L2, R1, R2), then sets flag block A to 1. */
void boardScriptSetDemoButtonsAndFlag(void)
{
    gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
    gScreenModeControlStorage.demoButtons = 0;
    if (gBoardScript[gBoardScriptCursor + 1] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons = PAD_CIRCLE;
    }
    if (gBoardScript[gBoardScriptCursor + 2] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_CROSS;
    }
    if (gBoardScript[gBoardScriptCursor + 3] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_TRIANGLE;
    }
    if (gBoardScript[gBoardScriptCursor + 4] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_SQUARE;
    }
    if (gBoardScript[gBoardScriptCursor + 5] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L1;
    }
    if (gBoardScript[gBoardScriptCursor + 6] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L2;
    }
    if (gBoardScript[gBoardScriptCursor + 7] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R1;
    }
    if (gBoardScript[gBoardScriptCursor + 8] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R2;
    }
    gsLetterboxFadeSet(1);
    gBoardScriptCursor += 9;
}

/* Script command 9: enables demo input and presses the demo buttons whose operand is 10 (circle, cross, triangle,
 * square, L1, L2, R1, R2 in operand order). */
void boardScriptSetDemoButtons(void)
{
    gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
    gScreenModeControlStorage.demoButtons = 0;
    if (gBoardScript[gBoardScriptCursor + 1] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons = PAD_CIRCLE;
    }
    if (gBoardScript[gBoardScriptCursor + 2] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_CROSS;
    }
    if (gBoardScript[gBoardScriptCursor + 3] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_TRIANGLE;
    }
    if (gBoardScript[gBoardScriptCursor + 4] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_SQUARE;
    }
    if (gBoardScript[gBoardScriptCursor + 5] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L1;
    }
    if (gBoardScript[gBoardScriptCursor + 6] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_L2;
    }
    if (gBoardScript[gBoardScriptCursor + 7] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R1;
    }
    if (gBoardScript[gBoardScriptCursor + 8] == SCRIPT_SWITCH_ON) {
        gScreenModeControlStorage.demoButtons |= PAD_R2;
    }
    gBoardScriptCursor += 9;
}

/* Script command 10: turns demo input off (and flag block A to 0) when the operand is 0xC, otherwise on (flag block A
 * to 1). Advances two words. */
void boardScriptSetDemoInput(void)
{
    if (gBoardScript[gBoardScriptCursor + 1] == SCRIPT_OPERAND_OFF) {
        gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_DEMO_INPUT;
        gsLetterboxFadeSet(0);
    } else {
        gScreenModeControlStorage.modeBits |= SCREEN_MODE_DEMO_INPUT;
        gsLetterboxFadeSet(1);
    }
    gBoardScriptCursor += 2;
}

/* Script command 11: adds the entry named by operand 1 to the message log (messageLogAddEntry), advances the cursor two words
 * and returns the new cursor. */
s32 boardScriptAddLogEntry(void)
{
    s32 newScriptCursor;

    messageLogAddEntry(gBoardScript[gBoardScriptCursor + 1]);
    newScriptCursor = (u16) gBoardScriptCursor + 2;
    gBoardScriptCursor = newScriptCursor;
    return newScriptCursor;
}

/* Script command 12: plays a sound, then draws the message whose id is operand 1 at the position of operands 2 and 3;
 * operand 4 is 0xF for the flag variant. */
void boardScriptShowMessage(void)
{
    s32 messageFlag = gBoardScript[gBoardScriptCursor + 4] == SCRIPT_MESSAGE_FLAG_VARIANT;

    soundPlay(-1, 5, 4);
    messageShowEntry(gBoardScript[gBoardScriptCursor + 1], MESSAGE_KIND_SCRIPT, gBoardScript[gBoardScriptCursor + 2],
                     gBoardScript[gBoardScriptCursor + 3], -1, -1, 0, 0, 2.5f, messageFlag, 0x802F4F5F);
    gBoardScriptCursor += 5;
}

/* Script command 13: as command 12, for the moving actor in slot operand 5. The message is anchored to the actor, or
 * to its transform while it is spawning. */
void boardScriptShowActorMessage(void)
{
    s32 messageFlag = gBoardScript[gBoardScriptCursor + 4] == SCRIPT_MESSAGE_FLAG_VARIANT;
    s16 actorSlot;

    soundPlay(-1, 5, 4);
    actorSlot = gBoardScript[gBoardScriptCursor + 5];
    if (gMovingActorSlots.slots[actorSlot].motionState != ACTOR_STATE_SPAWNING) {
        messageShowEntry(gBoardScript[gBoardScriptCursor + 1], MESSAGE_KIND_SCRIPT,
            gBoardScript[gBoardScriptCursor + 2], gBoardScript[gBoardScriptCursor + 3],
            actorSlot, -1, 0, 0, 2.5f, messageFlag, 0x802F4F5F);
    } else {
        messageShowEntry(gBoardScript[gBoardScriptCursor + 1], MESSAGE_KIND_SCRIPT,
            gBoardScript[gBoardScriptCursor + 2], gBoardScript[gBoardScriptCursor + 3],
            -1, actorSlot + MOVING_ACTOR_TRANSFORM_FIRST, 0, 0, 2.5f, messageFlag, 0x802F4F5F);
    }
    gBoardScriptCursor += 6;
}

/* Script command 14: as command 12, anchored to the transform of lift operand 5 (LIFT_FIRST_SLOT + operand). */
void boardScriptShowLiftMessage(void)
{
    s32 messageFlag = gBoardScript[gBoardScriptCursor + 4] == SCRIPT_MESSAGE_FLAG_VARIANT;
    s16 liftTransform = gBoardScript[gBoardScriptCursor + 5] + LIFT_FIRST_SLOT;

    soundPlay(-1, 5, 4);
    messageShowEntry(gBoardScript[gBoardScriptCursor + 1], MESSAGE_KIND_SCRIPT,
        gBoardScript[gBoardScriptCursor + 2], gBoardScript[gBoardScriptCursor + 3],
        -1, liftTransform, 0, 0, 2.5f, messageFlag, 0x802F4F5F);
    gBoardScriptCursor += 6;
}

/* Script command 15: as command 12, placed at the centre of the cell given by operands 5 to 7. */
void boardScriptShowCellMessage(void)
{
    EntryCoord cell;
    TransformPosition cellPosition;
    s32 messageFlag = gBoardScript[gBoardScriptCursor + 4] == SCRIPT_MESSAGE_FLAG_VARIANT;

    soundPlay(-1, 5, 4);
    cell.cellGroupIndex = gBoardScript[gBoardScriptCursor + 5];
    cell.rowIndex = gBoardScript[gBoardScriptCursor + 6];
    cell.columnIndex = gBoardScript[gBoardScriptCursor + 7];
    boardCellCenter(&cell, &cellPosition);
    messageShowEntry(gBoardScript[gBoardScriptCursor + 1], MESSAGE_KIND_SCRIPT,
        gBoardScript[gBoardScriptCursor + 2], gBoardScript[gBoardScriptCursor + 3],
        -1, -1, &cellPosition.vector, 0, 2.5f, messageFlag, 0x802F4F5F);
    gBoardScriptCursor += 8;
}

/* Script command 16: as command 12, placed at the screen position given by operands 5 and 6. */
void boardScriptShowScreenMessage(void)
{
    s32 messageFlag = gBoardScript[gBoardScriptCursor + 4] == SCRIPT_MESSAGE_FLAG_VARIANT;
    Vector4 screenPosition;

    soundPlay(-1, 5, 4);
    screenPosition.x = gBoardScript[gBoardScriptCursor + 5];
    screenPosition.y = gBoardScript[gBoardScriptCursor + 6];
    screenPosition.z = 0;
    screenPosition.w = 2.0f;
    messageShowEntry(gBoardScript[gBoardScriptCursor + 1], MESSAGE_KIND_SCRIPT,
        gBoardScript[gBoardScriptCursor + 2], gBoardScript[gBoardScriptCursor + 3],
        -1, -1, 0, &screenPosition, 2.5f, messageFlag, 0x802F4F5F);
    gBoardScriptCursor += 7;
}

/* Script command 17: plays a sound and closes the newest active message of kind MESSAGE_KIND_SCRIPT (slots searched from 31 down). */
void boardScriptCloseMessage(void)
{
    s32 messageIndex;

    soundPlay(-1, 5, 5);
    for (messageIndex = MESSAGE_SLOT_LAST; messageIndex >= 0; messageIndex--) {
        if (gScreenModeControlStorage.messageTable.messageActive[messageIndex] == 1
            && gScreenModeControlStorage.messageTable.messageKind[messageIndex] == MESSAGE_KIND_SCRIPT) {
            messageSlotsReset(messageIndex);
            break;
        }
    }
    gBoardScriptCursor++;
}

/* Script command 18: has no body and does not advance the cursor. */
void boardScriptNoop(void)
{
}

/* Script command 19: stops the script: wait state 4 and the running bit 0x08 cleared. Advances one word. */
void boardScriptStop(void)
{
    gBoardScriptWaitState = SCRIPT_WAIT_STOPPED;
    gScreenModeControlStorage.modeBits &= ~SCREEN_MODE_SCRIPT_RUNNING;
    gBoardScriptCursor += 1;
}


/* .data: the operand counts of each command, the board script (its labels inside are the script's words), and the
   wait and cursor state (zero), then the moving actors and actor files in the fixed work area. */
short gBoardScriptOperandCounts[24] = {
    6, 1, 1, 1, 2, 4, 1, 0,
    8, 8, 1, 1, 4, 5, 5, 7,
    6, 0, 1, 0, 0, 0, 0, 0
};
s16 gBoardScript[3072] = {
    18, 0, 11, 0, 0, 7, 4, 13, -33, 50, 1342, 3, 60, 15, 6, 128,
    64, 15, 7, 4, 17, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0,
    6, -1, 13, 1, 128, 64, 14, 0, 10, 13, 3, 120, 17, 13, 2, 192,
    64, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 3, 150,
    10, 12, 13, 3, 192, 64, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11,
    17, 2, 0, 13, 4, 192, 64, 15, 0, 2, 1, 4, 2, 10, 4, 2,
    11, 17, 2, 0, 3, 30, 13, 5, 32, 32, 15, 0, 3, 10, 2, 1,
    4, 2, 10, 17, 2, 0, 5, 0, 7, 5, 9, 0, 7, 5, 8, -36,
    145, 674, 15, 7, 160, 320, 15, 7, 4, 8, 2, 1, 4, 2, 10, 4,
    2, 11, 17, 2, 0, 3, 30, 15, 8, 64, 64, 15, 7, 4, 8, 4,
    2, 10, 17, 15, 9, 64, 64, 15, 7, 4, 8, 4, 2, 10, 17, 15,
    10, 64, 64, 14, 7, 4, 8, 19, 18, 3, 0, 5, 1, 10, -39, -42,
    937, 6, -1, 3, 60, 7, 5, 0, 8, 2, 7, 0, 8, 1, 9, -32,
    -72, 1200, 15, 11, 160, 320, 15, 8, 1, 9, 2, 1, 4, 2, 10, 4,
    2, 11, 17, 2, 0, 15, 12, 160, 320, 15, 8, 1, 9, 2, 1, 4,
    2, 10, 4, 2, 11, 17, 2, 0, 0, 10, 1, 9, -32, -72, 1200, 14,
    13, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0,
    14, 14, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2,
    0, 8, 10, 11, 11, 11, 11, 11, 11, 11, 3, 30, 14, 15, 160, 320,
    14, 0, 3, 60, 17, 14, 16, 160, 320, 14, 0, 8, 11, 11, 11, 11,
    11, 11, 11, 11, 3, 90, 17, 14, 17, 160, 320, 15, 0, 2, 1, 4,
    2, 10, 4, 2, 11, 17, 2, 0, 10, 12, 5, 0, 11, 2, 11, 13,
    18, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0,
    13, 19, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2,
    0, 5, 0, 12, 2, 11, 13, 20, 32, 64, 14, 0, 0, 13, 1, 8,
    -32, -72, 1400, 3, 150, 17, 19, 18, 10, 0, 6, 1, 6, -36, -29, 1327,
    11, 21, 6, -1, 5, 0, 4, 2, 6, 13, 22, 160, 320, 15, 0, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 13, 23, 160, 320, 15, 0,
    2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 5, 0, 5, 2, 6,
    14, 24, 160, 320, 14, 0, 5, 0, 10, 2, 6, 17, 11, 28, 0, 8,
    1, 10, -36, -29, 1327, 5, 0, 11, 2, 10, 14, 25, 160, 320, 14, 1,
    5, 0, 6, 2, 10, 17, 11, 29, 0, 9, 1, 14, -36, -29, 1327, 5,
    0, 5, 2, 14, 14, 26, 160, 320, 14, 2, 5, 0, 10, 2, 14, 17,
    11, 30, 5, 0, 11, 2, 14, 15, 27, 160, 320, 14, 13, 1, 14, 3,
    60, 17, 19, 18, 1, 6, -1, 3, 60, 7, 5, 0, 2, 2, 9, 13,
    31, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0,
    0, 2, 1, 6, -41, 36, 2000, 5, 0, 2, 2, 12, 13, 32, 160, 320,
    14, 0, 3, 60, 17, 5, 0, 4, 2, 13, 0, 3, 1, 12, -60, 23,
    1408, 13, 33, 160, 320, 14, 0, 5, 0, 4, 2, 9, 17, 5, 0, 10,
    2, 7, 0, 10, 1, 7, -44, -73, 1408, 15, 34, 160, 320, 15, 10, 1,
    7, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 5, 0, 10, 2,
    11, 0, 11, 1, 12, -40, 45, 933, 15, 35, 160, 320, 15, 10, 1, 11,
    2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 5, 0, 10, 2, 3,
    0, 15, 1, 8, -31, -36, 1998, 13, 36, 144, 288, 14, 0, 5, 0, 15,
    2, 7, 17, 13, 37, 160, 320, 14, 0, 5, 0, 15, 2, 14, 17, 5,
    0, 12, 2, 15, 0, 13, 1, 15, -51, -9, 1061, 15, 38, 160, 320, 15,
    12, 1, 15, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 19, 18,
    4, 0, 6, 4, 11, -40, -39, 1129, 6, -1, 3, 60, 7, 5, 0, 5,
    5, 11, 15, 39, 160, 320, 15, 8, 5, 9, 2, 1, 4, 2, 10, 4,
    2, 11, 17, 2, 0, 5, 0, 7, 5, 9, 15, 40, 160, 320, 15, 8,
    5, 9, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 13, 41, 160,
    320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 5, 0,
    3, 5, 9, 0, 2, 4, 9, -27, -141, 1129, 13, 42, 160, 320, 14, 0,
    5, 0, 1, 4, 11, 17, 8, 11, 11, 11, 11, 10, 10, 11, 11, 5,
    0, 4, 4, 15, 8, 11, 11, 11, 11, 11, 11, 11, 11, 0, 7, 4,
    15, -32, -29, 1129, 13, 43, 160, 320, 14, 0, 5, 0, 9, 2, 15, 17,
    13, 44, 160, 320, 14, 0, 3, 120, 8, 11, 11, 11, 11, 11, 11, 11,
    11, 17, 10, 12, 6, -1, 0, 8, 4, 15, -54, 30, 2074, 13, 45, 160,
    320, 14, 0, 10, 13, 3, 240, 10, 12, 17, 5, 0, 1, 4, 11, 17,
    13, 46, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2,
    0, 13, 47, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17,
    2, 0, 5, 0, 5, 4, 15, 14, 48, 160, 320, 15, 0, 2, 1, 4,
    2, 10, 4, 2, 11, 17, 2, 0, 5, 0, 10, 4, 13, 12, 49, 48,
    320, 15, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 19, 18, 12,
    0, 6, 4, 6, -39, -38, 1355, 10, 13, 6, -1, 3, 5, 6, -1, 3,
    60, 7, 3, 1, 7, 5, 1, 7, 4, 7, 10, 12, 14, 50, 160, 320,
    15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 9, 10, 11,
    11, 11, 11, 11, 11, 11, 3, 1, 10, 12, 5, 0, 9, 5, 6, 0,
    11, 4, 5, -40, -38, 1080, 14, 51, 160, 320, 15, 1, 2, 1, 4, 2,
    10, 4, 2, 11, 17, 2, 0, 5, 0, 11, 5, 6, 14, 52, 160, 320,
    14, 1, 2, 1, 4, 3, 10, 17, 2, 0, 9, 11, 10, 11, 11, 11,
    11, 11, 11, 3, 1, 10, 12, 5, 0, 14, 6, 10, 0, 15, 3, 10,
    -9, -61, 1429, 14, 53, 160, 320, 15, 2, 2, 1, 4, 2, 10, 4, 2,
    11, 17, 2, 0, 5, 0, 14, 6, 12, 14, 54, 160, 320, 14, 2, 2,
    1, 4, 4, 10, 17, 2, 0, 9, 11, 11, 10, 11, 11, 11, 11, 11,
    3, 1, 10, 12, 5, 0, 9, 4, 12, 0, 7, 3, 14, -38, -26, 1050,
    14, 55, 160, 320, 15, 3, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2,
    0, 5, 0, 7, 4, 12, 14, 56, 160, 320, 14, 3, 2, 1, 4, 5,
    10, 17, 2, 0, 9, 11, 11, 11, 10, 11, 11, 11, 11, 3, 1, 10,
    12, 5, 0, 4, 4, 16, 0, 7, 3, 14, -38, -26, 1659, 5, 0, 1,
    4, 12, 13, 57, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11,
    17, 2, 0, 19, 18, 11, 0, 6, 6, 9, -24, -74, 1124, 10, 13, 6,
    0, 3, 60, 7, 3, 30, 6, 1, 3, 60, 7, 10, 12, 5, 0, 8,
    7, 7, 13, 58, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11,
    17, 2, 0, 13, 59, 160, 320, 15, 0, 2, 1, 4, 2, 10, 4, 2,
    11, 17, 2, 0, 5, 0, 8, 7, 10, 13, 60, 160, 320, 15, 0, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 15, 61, 160, 320, 15, 8,
    6, 10, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 5, 1, 8,
    7, 7, 15, 62, 160, 320, 15, 8, 6, 7, 2, 1, 4, 2, 10, 4,
    2, 11, 17, 2, 0, 6, 2, 3, 60, 7, 15, 63, 256, 240, 14, 4,
    6, 13, 0, 7, 6, 13, -55, -26, 1124, 3, 60, 17, 6, 3, 3, 60,
    7, 0, 8, 6, 16, -55, -26, 1124, 15, 64, 256, 240, 14, 5, 6, 16,
    3, 60, 17, 19, 18, 2, 0, 8, 3, 9, -66, -22, 1397, 12, 65, 32,
    80, 15, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 12, 66, 32,
    80, 15, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 16, 67, 32,
    80, 15, 40, 24, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 6,
    -1, 16, 68, 32, 80, 14, 40, 24, 10, 13, 3, 60, 7, 3, 60, 17,
    10, 12, 5, 0, 10, 5, 9, 12, 69, 32, 80, 15, 2, 1, 4, 2,
    10, 4, 2, 11, 17, 2, 0, 12, 70, 32, 80, 15, 2, 1, 4, 2,
    10, 4, 2, 11, 17, 2, 0, 16, 71, 32, 80, 15, 256, 24, 2, 1,
    4, 2, 10, 4, 2, 11, 17, 2, 0, 16, 72, 32, 80, 15, 160, 24,
    2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 10, 13, 13, 73, 32,
    80, 14, 0, 3, 150, 17, 16, 74, 32, 80, 15, 176, 24, 2, 1, 4,
    2, 10, 4, 2, 11, 17, 2, 0, 12, 75, 32, 80, 15, 2, 1, 4,
    2, 10, 4, 2, 11, 17, 2, 0, 10, 12, 6, -1, 5, 0, 10, 5,
    12, 13, 76, 96, 80, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11, 17,
    2, 0, 13, 77, 96, 80, 15, 0, 2, 1, 4, 2, 10, 4, 2, 11,
    17, 2, 0, 5, 0, 10, 5, 8, 13, 78, 32, 256, 15, 0, 2, 1,
    4, 2, 10, 4, 2, 11, 17, 2, 0, 13, 79, 128, 256, 15, 0, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 19, 18, 14, 10, 13, 6,
    -1, 3, 5, 6, -1, 3, 5, 6, -1, 3, 5, 6, -1, 3, 60, 7,
    3, 1, 7, 3, 1, 7, 3, 1, 7, 0, 11, 4, 13, -56, -32, 1958,
    8, 11, 11, 11, 11, 10, 10, 11, 11, 11, 80, 5, 1, 10, 5, 12,
    8, 11, 11, 11, 11, 11, 11, 11, 11, 5, 1, 4, 4, 15, 3, 30,
    15, 81, 160, 320, 15, 4, 3, 15, 2, 1, 4, 2, 10, 4, 2, 11,
    17, 2, 0, 14, 82, 256, 320, 14, 0, 8, 10, 11, 11, 11, 10, 10,
    11, 11, 3, 30, 6, -1, 3, 5, 6, -1, 3, 5, 6, -1, 3, 5,
    6, -1, 3, 60, 7, 3, 2, 7, 3, 2, 7, 3, 2, 7, 5, 1,
    6, 4, 15, 8, 10, 11, 11, 11, 11, 11, 11, 11, 3, 60, 8, 11,
    11, 11, 11, 11, 11, 11, 11, 3, 120, 17, 16, 83, 140, 160, 15, 40,
    24, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 12, 84, 64, 160,
    15, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 3, 120, 15, 85,
    160, 320, 15, 4, 3, 15, 2, 1, 4, 2, 10, 4, 2, 11, 17, 2,
    0, 15, 86, 160, 320, 15, 4, 3, 15, 2, 1, 4, 2, 10, 4, 2,
    11, 17, 2, 0, 15, 87, 160, 320, 15, 4, 3, 15, 2, 1, 4, 2,
    10, 4, 2, 11, 17, 2, 0, 15, 88, 160, 320, 15, 4, 3, 15, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 10, 12, 19, 18, 13, 6,
    -1, 11, 89, 11, 90, 5, 0, 3, 8, 5, 12, 91, 128, 240, 15, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 12, 92, 128, 240, 15, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 12, 93, 128, 240, 15, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 12, 94, 128, 240, 15, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 12, 95, 128, 240, 15, 2,
    1, 4, 2, 10, 4, 2, 11, 17, 2, 0, 5, 0, 5, 8, 5, 0,
    8, 4, 5, -53, 52, 2000, 5, 0, 8, 2, 8, 0, 8, 1, 11, -52,
    -31, 2317, 5, 0, 11, 6, 11, 0, 8, 1, 11, -46, -31, 2317, 5, 0,
    8, 6, 8, 0, 4, 5, 8, -55, -22, 1045, 5, 0, 4, 4, 4, 0,
    8, 5, 1, -26, -182, 1294, 14, 96, 32, 64, 15, 3, 2, 1, 4, 2,
    10, 4, 2, 11, 17, 2, 0, 5, 0, 12, 4, 1, 0, 13, 4, 4,
    -23, -228, 1289, 5, 0, 16, 6, 6, 0, 12, 1, 9, -38, -393, 2023, 5,
    0, 1, 6, 14, 0, 2, 7, 1, -30, -503, 1262, 19, 20, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
s16 gBoardScriptCursor = 0;
s16 gBoardScriptSectionStart = 0;
s16 gBoardScriptSectionEnd = 0;
s16 gBoardScriptWaitState = 0;
s16 gBoardScriptWaitFrames = 0;
s16 gBoardScriptButtonOperand = 0;
s16 gBoardScriptButtonWaitMode = 0;
s16 gBoardScriptWaitActorSlot = 0;
s16 gBoardScriptWaitCell[10] = { 0 };
MovingActorTable gMovingActorSlots = { (MovingActorSlot *) MINIGAME_WORK_AREA->movingActorSlots };
ActorFileSet *gActorFiles = (ActorFileSet *) MINIGAME_WORK_AREA->actorFiles;
