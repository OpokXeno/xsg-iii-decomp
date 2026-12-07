/*
 * The E.S. battle state (robo table): the load of the battle data file, the reset of every battle subsystem for an E.S.
 * battle and its shutdown.
 */
#include "common.h"
#include "ov02/robo_battle_table.h"
#include "main/xgl_render.h"
#include "ov02/battle_advance.h"
#include "ov02/calc.h"
#include "ov02/unit_side_table.h"
#include "ov02/battle_turn_order.h"
#include "ov02/boost_gauge.h"
#include "ov02/actionSession.h"
#include "ov02/battleMapRecord.h"
#include "ov02/target_queue.h"
#include "ov02/battle_model_load.h"
#include "ov02/battle_drops.h"
#include "ov02/battle_sound_slots.h"
#include "ov02/cursor_memory.h"
#include "ov02/unit_tbl.h"
#include "ov02/kaogura.h"
#include "ov02/robo.h"
#include "ov02/robo_state.h"
#include "ov02/robo_attackseq.h"
#include "main/runtime.h"

typedef int s32;
s32 xglCdReadQueuedCount();
void xcBlockClear(void *block);
void xcLoadFile();
s32 moveScriptBufferGet();
void xglSleep();
/* Command word of the file load (the command field of FileLoadCommandRecord). */
#define FILE_LOAD_COMMAND_WORD 0x06020001

/* Four-word command record filled in place and handed to xcBlockClear/xcLoadFile. */
typedef struct FileLoadCommandRecord {
    s32 commandHandle;    /* 0x00: written by xcBlockClear, cleared before the send */
    s32 command;          /* 0x04: command word, FILE_LOAD_COMMAND_WORD */
    s32 soundTableBase;   /* 0x08: result of moveScriptBufferGet */
    s32 reserved;         /* 0x0C: always zero */
} FileLoadCommandRecord;

/* Clears a file load command record, fills it with the file load command and waits until the CD queue is empty. */
void battleSendCommandAndWait(void) {
    FileLoadCommandRecord commandRecord;
    /* The volatile pad keeps the frame layout of the original; it is not data. */
    volatile unsigned int stackPad;

    xcBlockClear(&commandRecord.commandHandle);
    commandRecord.commandHandle = 0;
    commandRecord.command = FILE_LOAD_COMMAND_WORD;
    commandRecord.reserved = 0;
    commandRecord.soundTableBase = moveScriptBufferGet();
    xcLoadFile(&commandRecord.commandHandle);
    while (xglCdReadQueuedCount(0) != 0) {
        xglSleep();
    }
}

void roboEffectRefsReset();
void gifStateResetTimings();
void roboUnitTableSerialBump();
void roboOrderReset();
void battleCameraShotReset();
void unitCommandSlotsReset();
void battleSourceTableInit();
void seInitFlagClearThunk();

/* Resets the battle state: the robo table, the sound, the callbacks, the entry pools and the scene tables. */
void roboBattleStateReset(void) {
    memset(&gRoboBattleTable, 0, sizeof(RoboBattleTable));
    faceCutInsInit();
    battleResetCallbacksAndTables();
    battleSceneFrameCountReset();
    battleVPadReset();
    soundSlotSystemReset();
    soundToggleReset();
    targetQueueNoOp();
    boostGaugeTableInit();
    battleEntryClearPools();
    battleMapReset();
    unitInit();
    battleTablesReset();
    sbScriptImageInit();
    advanceInit();
    actionCommandQueuesInit();
    targetQueueClear();
    cursorMemoryReset();
    battleSpoilsReset();
    seInitFlagClearThunk();
    roboBattleFlowInit();
    roboEffectRefsReset();
    roboAttackSeqClear();
    battleCameraShotReset();
    roboOrderReset();
    unitCommandSlotsReset();
    battleSourceTableInit();
    gifStateResetTimings();
    roboUnitTableSerialBump();
}

extern XglRenderStateBlock gRenderStateBlock;      /* main render state block */
void roboScriptReleaseThreads(void);
void faceCutInsShutdown(void);
void roboMapDestroy(RoboBattleState *state);
void battleSourceTableInitWithCallback(void);

/* Stops the robo scripts, removes every battle unit and releases the sound and the battle records. */
void battleShutdown(void) {
    s32 i;

    roboScriptReleaseThreads();
    gRenderStateBlock.finalPacketCallbacks[RENDER_FINAL_CALLBACK_BATTLE] = 0;
    calcPara2Org();
    for (i = 0; i < ROBO_BATTLE_UNIT_COUNT; i++) {
        battleActorRemove(&gRoboBattleTable.units[i], 0);
    }
    roboMapDestroy(&gRoboBattleTable.state);
    battleSourceTableInitWithCallback();
    faceCutInsShutdown();
}
