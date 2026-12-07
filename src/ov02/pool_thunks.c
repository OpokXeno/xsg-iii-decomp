/*
 * Battle TU 88: 0x00ab12b8..0x00ab1310 (3 functions). Three one-call wrappers over the pool and sound helpers.
 */
#include "common.h"

typedef int s32;
s32 poolBlockAlloc();

/* Allocates a pool block and drops the handle (its callers use it for the side effect). */
void bufferAllocThunk(void) {
    poolBlockAlloc();
}

s32 poolBlockFree();

/* Frees a pool block when releaseBlock is nonzero. */
void poolBlockFreeIf(s32 releaseBlock) {
    if (releaseBlock != 0) {
        poolBlockFree();
    }
}

void seResetInitialized(void);

/* Resets the sound effect initialization through seResetInitialized. */
void seInitFlagClearThunk(void) {
    seResetInitialized();
}
