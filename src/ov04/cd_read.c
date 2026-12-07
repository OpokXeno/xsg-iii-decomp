/*
 * OV04 original TU 22: 0x00aa4248..0x00aa4484 (3 functions)
 */
#include "common.h"
#include "ov04/cd_read.h"

/* The four CD read slots. Slot CD_READ_RECORD_SLOT reads by path (its fileReadRecord); the others load by key into a
   buffer. The state values are the ones cdReadSlotsUpdate and cdReadSlotStart write. */
#define CD_READ_SLOT_COUNT 4
#define CD_READ_RECORD_SLOT 2

/* Clears the four CD read slots: their load commands, state, result and path record. */
void xglCdReadFileTableClear(void) {
    CdFileReadSlot *fileReadSlot;
    s32 slotNumber;

    fileReadSlot = xglCdReadFileTable;
    for (slotNumber = 0; slotNumber < CD_READ_SLOT_COUNT; slotNumber++) {
        fileReadSlot->load.channel = 0;
        fileReadSlot->load.key = 0;
        fileReadSlot->load.buffer = 0;
        fileReadSlot->load.completionCallback = 0;
        fileReadSlot->state = CD_READ_STATE_FREE;
        fileReadSlot->result = 0;
        xglCdFileRequestClear(&fileReadSlot->fileReadRecord);
        fileReadSlot++;
    }
}

/* Advances every CD read slot one step: a requested slot starts its read once no slot is reading, a reading slot is
   done when the CD queue has drained (xglCdReadQueuedCount returns 0). */
void cdReadSlotsUpdate(void) {
    s32 slotNumber;
    s32 j;
    CdFileReadSlot *fileEntry;

    for (slotNumber = 0; slotNumber < CD_READ_SLOT_COUNT; slotNumber++) {
        fileEntry = &xglCdReadFileTable[slotNumber];
        switch (fileEntry->state) {
        case CD_READ_STATE_FREE:
        case CD_READ_STATE_DONE:
        case 4:
            break;
        case CD_READ_STATE_REQUESTED:
            for (j = 0; j < CD_READ_SLOT_COUNT; j++) {
                if (xglCdReadFileTable[j].state == CD_READ_STATE_IN_PROGRESS) {
                    break;
                }
            }
            if (j == CD_READ_SLOT_COUNT) {
                if (slotNumber != CD_READ_RECORD_SLOT) {
                    /* kept: the test compares the address of the field, not its value, so it is always false and xcLoadToPool is
                       never reached; the test decides the call shape of the original. */
                    if (&fileEntry->load.buffer == 0) {
                        fileEntry->result = xcLoadToPool(&fileEntry->load);
                    } else {
                        xcLoadFile(&fileEntry->load);
                        fileEntry->result = fileEntry->load.buffer;
                    }
                } else {
                    fileEntry->result = xglCdReadRecordAllocate(&fileEntry->fileReadRecord);
                }
                fileEntry->state = CD_READ_STATE_IN_PROGRESS;
            }
            break;
        case CD_READ_STATE_IN_PROGRESS:
            if (xglCdReadQueuedCount(0) == 0) {
                fileEntry->state = CD_READ_STATE_DONE;
            }
            break;
        }
    }
}

/* Requests fileNumber into slot slotNumber: the record slot takes the file's path from gSoundFilePaths, the others
   load into fileBuffer. */
void cdReadSlotStart(s16 slotNumber, int fileNumber, void *fileBuffer) {
    CdFileReadSlot *fileEntry;

    fileEntry = &xglCdReadFileTable[slotNumber];
    if (slotNumber != CD_READ_RECORD_SLOT) {
        fileEntry->load.key = fileNumber;
        fileEntry->load.buffer = fileBuffer;
        fileEntry->load.channel = 0;
        fileEntry->load.completionCallback = 0;
    } else {
        xglCdFileRequestClear(&fileEntry->fileReadRecord);
        fileEntry->fileReadRecord.path = gSoundFilePaths[fileNumber];
    }
    fileEntry->result = 0;
    fileEntry->state = CD_READ_STATE_REQUESTED;
}
