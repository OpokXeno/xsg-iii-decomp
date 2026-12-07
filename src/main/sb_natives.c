#include "common.h"
#include "shared.h"
#include "main/sb_vm.h"
#include "main/xgl_2.h"
#include "quadword.h"

/* Messages in a thread's queue (sbQueueReset: first 0, last 0xF). */
#define SB_QUEUE_LAST 0xF

struct SbThread;

void sbFatal(struct SbThread *thread);

void sbFatalReport(struct SbThread *thread, int pc);

/* The argument count of the current call: the word below the stack top. */
int VM_PLUGIN_CNT_GET(SbThread *thread)
{
    return thread->stack[thread->sp - 1];
}

/* Returns the word of argument argumentNumber (1-based) of the current call. */
int vmArgGet(SbThread *thread, int argumentNumber)
{
    int *frameTop;
    int argumentCount;

    frameTop = thread->stack + thread->sp;
    argumentCount = frameTop[-1];
    if (argumentCount < argumentNumber || argumentNumber == 0) {
        sbFatal(thread);
    }
    return frameTop[-2 - (argumentCount - argumentNumber)];
}


/* Returns argument argumentNumber (1-based) of the current call as a float, scaled by 0.01f. */
f32 vmArgFloatGet(SbThread *thread, int argumentNumber)
{
    return vmArgGet(thread, argumentNumber) * 0.01f;
}

/* Returns the tag byte of argument argumentNumber (1-based) of the current call. */
int vmArgTagGet(SbThread *thread, int argumentNumber)
{
    int *frameTop;
    signed char *tagTop;
    int argumentCount;

    frameTop = thread->stack + thread->sp;
    tagTop = thread->tags + thread->sp;
    argumentCount = frameTop[-1];
    if (argumentCount < argumentNumber || argumentNumber == 0) {
        sbFatal(thread);
    }
    return tagTop[-2 - (argumentCount - argumentNumber)];
}

/*
 * Reports whether argument argumentNumber has a zero tag. An index past the frame's argument count returns 1.
 */
int vmArgTagIsZero(SbThread *thread, int argumentNumber)
{
    int *frameTop;
    signed char *tagTop;
    int argumentCount;

    frameTop = thread->stack + thread->sp;
    tagTop = thread->tags + thread->sp;
    if (argumentNumber == 0) {
        sbFatal(thread);
    }
    argumentCount = frameTop[-1];
    if (!(argumentCount >= argumentNumber)) {
        return 1;
    }
    return tagTop[-2 - (argumentCount - argumentNumber)] == 0;
}

/* Returns argument argumentNumber of the current call when its tag is nonzero, else fallbackValue. */
int vmArgGetOrDefault(SbThread *thread, int argumentNumber, int fallbackValue)
{
    int argumentValue;

    argumentValue = fallbackValue;
    if (vmArgTagIsZero(thread, argumentNumber) == 0) {
        argumentValue = vmArgGet(thread, argumentNumber);
    }
    return argumentValue;
}

/* Float form of vmArgGetOrDefault: argument argumentNumber as a scaled float when its tag is nonzero, else fallbackValue. */
f32 vmArgFloatGetOrDefault(SbThread *thread, int argumentNumber, f32 fallbackValue)
{
    f32 argumentValue;

    argumentValue = fallbackValue;
    if (vmArgTagIsZero(thread, argumentNumber) == 0) {
        argumentValue = vmArgFloatGet(thread, argumentNumber);
    }
    return argumentValue;
}

/* The string table of an image (header +0x10): the words of its index array start indexOffset bytes from the table,
 * stringCount entries long; the string data follows the index words. */
struct SbStringTable {
    int indexOffset;                   /* +0x00 */
    int stringCount;                          /* +0x04 */
};

/* String table of the image (a leaf in main/tu105). */
struct SbStringTable *sbStringTableGet(struct SbImageHeader *image);

/* Address of string `key` (a string index of the image's string table, as the text arguments of natives are), or 0 when
 * it is past the table. */
char *vmStringGet(SbThread *thread, int key)
{
    struct SbStringTable *stringTable;
    char *indexArray;

    stringTable = sbStringTableGet(thread->image);
    if (!(key < stringTable->stringCount)) {
        return 0;
    }
    indexArray = (char *)stringTable + stringTable->indexOffset;
    return indexArray + stringTable->stringCount * 4 + ((int *)indexArray)[key];
}

/* Address of entry `index` of the SBL library image attached to the thread's image (image->keys, header +0x20): the entry
 * count is the word at the library header's +8, the name index array is at its name table offset, the entry data at the
 * offset stored at +0x18. */
void *sbLibraryEntryGet(SbThread *thread, int libraryEntryIndex)
{
    struct SbImageHeader *library;
    char *nameIndexArray;

    library = thread->image->library;
    if (libraryEntryIndex >= library->codeTableOffset) {
        return 0;
    }
    nameIndexArray = (char *) library + library->name_table;
    return (char *) library + ((int *) library)[0x18 / 4] + ((int *) nameIndexArray)[libraryEntryIndex];
}

/* Base of the image's global section (a leaf in main/tu105). */
int *sbGlobalSection(struct SbImageHeader *image);

/* Address of global word `globalWordNumber` of the thread's image: the section base plus the offset of the values (the
 * section's first word) plus 4 bytes per word. */
int sbGlobalEntryGet(SbThread *thread, int globalWordNumber)
{
    int globalSectionAddress;

    globalSectionAddress = (int)sbGlobalSection(thread->image);
    return globalSectionAddress + sbGlobalSection(thread->image)[0] + globalWordNumber * 4;
}

/* Address of entry word entryWordNumber of the global section entry sectionWordNumber (each word is 4 bytes). */
int sbGlobalSectionWordAddress(SbThread *thread, int sectionWordNumber, int entryWordNumber)
{
    int globalSectionBase;
    int *indexedGlobalEntry;

    globalSectionBase = (int) sbGlobalSection(thread->image);
    globalSectionBase += sbGlobalSection(thread->image)[0];
    indexedGlobalEntry = (int *) (globalSectionBase + sectionWordNumber * 4);
    return globalSectionBase + indexedGlobalEntry[entryWordNumber] * 4;
}

/* Empty in this build: sbFatal passes the thread and its pc, as for a debug report. Called for every fatal VM error. */
void sbFatalReport(SbThread *thread, int pc)
{
}

extern unsigned char gSbStudioBlock[];

void cameraTablesReset();

void cameraPendingClear();

void cameraWaveSlotsReset();

struct XglCamera *xglStudioGetCamera2(int camera_index);

/* The block at gSbStudioBlock; its 64-bit word at +0x10 has bit 0 cleared by sbStudioCameraReset. */
typedef struct SbStudioBlock {
    unsigned char unmodeled_00[0x10];
    long long studioFlags; /* +0x10 */
} SbStudioBlock;

/* The status block at gSbStudioBlock as an lvalue. */
#define SB_STUDIO_BLOCK (*(SbStudioBlock *) gSbStudioBlock)

/* Sets the studio camera's state to 4, resets the camera tables, slots and pending state, and clears bit 0 of the
 * studio flags. */
void sbStudioCameraReset(void)
{
    long long studioFlags;

    xglStudioGetCamera2(0)->cameraState = 4;
    cameraTablesReset();
    cameraWaveSlotsReset();
    cameraPendingClear();
    studioFlags = SB_STUDIO_BLOCK.studioFlags & (~1);
    SB_STUDIO_BLOCK.studioFlags = studioFlags;
}

extern signed char gBattlePhase[];

/* Resets the camera tables, slots and pending state when the battle phase byte gBattlePhase is 1. */
void sbStudioCameraResetIfFlagged(void) {
    if (gBattlePhase[0] == 1) {
        cameraTablesReset();
        cameraWaveSlotsReset();
        cameraPendingClear();
    }
}

void battleCameraUpdate(void);

/* Returns bit flagBit of the studio flags word. */
static inline int studioFlagBit(unsigned long long studioFlags, int flagBit)
{
    return (studioFlags >> flagBit) & 1;
}

/* Studio camera step: flag bit 5 selects the held camera (state 2, travel cleared on entry) or the stepped one. */
void sbStudioCameraStep(void)
{
    struct XglCamera *camera;

    camera = xglStudioGetCamera2(0);
    if (!studioFlagBit(SB_STUDIO_BLOCK.studioFlags, 5)) {
        if (camera->cameraState != 2) {
            QuadwordZero(&camera->travel.place_velocity);
            QuadwordZero(&camera->travel.place_delta);
            QuadwordZero(&camera->travel.angle_velocity);
            QuadwordZero(&camera->travel.angle_delta);
            camera->travel.fov_velocity = camera->travel.scale = 0.0f;
        }
        camera->cameraState = 2;
    } else {
        if (studioFlagBit(SB_STUDIO_BLOCK.studioFlags, 6)) {
            camera->cameraState = 4;
        }
        battleCameraUpdate();
        if (studioFlagBit(SB_STUDIO_BLOCK.studioFlags, 6)) {
            camera->cameraState = 2;
        }
    }
}

typedef int s32;

/* EE scratchpad: the VM natives below build their command packets here. */
#define SCRATCHPAD_BASE 0x70000000

#define SCRATCHPAD_WORDS ((s32 *) SCRATCHPAD_BASE)

s32 vmArgGet();

s32 filterWipeStart();

void filterCrossFadeStart();

void filterPrevFadeInStart();

void filterPrevFadeOutStart();

void slotPoolSendKeep();

void xglRenderGlobalFadeValueSet(s32);

void slotReleaseFixedSlots();

void slotReleasePoolHooks();

int sbNativeOwnerAdd(const char *name, SbNativeMethod *methods);

extern SbNativeMethod gSbFadeNativeMethods[];

extern SbNativeMethod gSbFilterNativeMethods[];

extern const char gScreenFilterNames[];
extern const char gSbOwnerNameFade[];

/* VM native: word 1 is 2, words 0 and 2 are VM args; sent with cmd 0x1F. */
s32 vmFadeWipe(s32 vm) {
    s32 packetFirstWord;
    s32 packetThirdWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[1] = 2;
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetThirdWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    filterWipeStart(SCRATCHPAD_BASE);
    return 1;
}

/* VM native: word 1 is 2, word 0 is one VM arg; sent with cmd 0x0A. */
s32 vmFadeCross(s32 vm) {
    s32 packetFirstWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    SCRATCHPAD_WORDS[1] = 2;
    filterCrossFadeStart(SCRATCHPAD_BASE);
    return 1;
}

/* VM native: five VM args as packet words 0-4, sent through filterPrevFadeInStart. */
s32 vmFadeIn(s32 vm) {
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;
    s32 packetFifthWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    packetFifthWord = vmArgGet(vm, 5);
    SCRATCHPAD_WORDS[4] = packetFifthWord;
    filterPrevFadeInStart(SCRATCHPAD_BASE);
    return 1;
}

/* Same five-word packet as vmFadeIn, sent through filterPrevFadeOutStart (command 0x27, mode 5). */
s32 vmFadeOut(s32 vm) {
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;
    s32 packetFifthWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    packetFifthWord = vmArgGet(vm, 5);
    SCRATCHPAD_WORDS[4] = packetFifthWord;
    filterPrevFadeOutStart(SCRATCHPAD_BASE);
    return 1;
}

/* VM native: calls slotReleaseFixedSlots and sets the global fade value to 0. */
s32 vmFadeClear(void) {
    slotReleaseFixedSlots();
    xglRenderGlobalFadeValueSet(0);
    return 1;
}

/* VM native: five VM args as packet words 0-4, command 0x49 with subId 9. */
s32 vmFilterMonochrome(s32 vm) {
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;
    s32 packetFifthWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    packetFifthWord = vmArgGet(vm, 5);
    SCRATCHPAD_WORDS[4] = packetFifthWord;
    slotPoolSendKeep(0x49, 9, SCRATCHPAD_BASE);
    return 1;
}

XglCamera *xglStudioSelectGetActiveCamera(int studio_index);

/* VM native (the "Negaposi" method): sends command 0x46 with subId 6, built from the active camera window: word 0 is 0xffffff, words 1-2
   the window centre, words 3-4 its size, then three VM args. */
s32 vmFilterNegaposi(s32 vm) {
    XglCamera *camera;
    s32 left;
    s32 top;
    s32 width;
    s32 height;
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;

    camera = xglStudioSelectGetActiveCamera(0);
    left = (s32) camera->screen.window.component[0];
    top = (s32) camera->screen.window.component[1];
    width = (s32) camera->screen.window.component[2] - left;
    height = (s32) camera->screen.window.component[3] - top;
    SCRATCHPAD_WORDS[0] = 0xffffff;
    SCRATCHPAD_WORDS[1] = left + (width >> 1);
    SCRATCHPAD_WORDS[2] = top + (height >> 1);
    SCRATCHPAD_WORDS[3] = width;
    SCRATCHPAD_WORDS[4] = height;
    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[5] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[6] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[7] = packetThirdWord;
    slotPoolSendKeep(0x46, 6, SCRATCHPAD_BASE);
    return 1;
}

/* VM native: five VM args as packet words 0-4, command 0x5D with subId 0x1D. */
s32 vmFilterCorrect(s32 vm) {
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;
    s32 packetFifthWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    packetFifthWord = vmArgGet(vm, 5);
    SCRATCHPAD_WORDS[4] = packetFifthWord;
    slotPoolSendKeep(0x5D, 0x1D, SCRATCHPAD_BASE);
    return 1;
}

/* VM native: six VM args as packet words 0-5, words 6-8 zeroed, command 0x60 with subId 0x20. */
s32 vmFilterGradation(s32 vm) {
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;
    s32 packetFifthWord;
    s32 packetSixthWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    packetFifthWord = vmArgGet(vm, 5);
    SCRATCHPAD_WORDS[4] = packetFifthWord;
    packetSixthWord = vmArgGet(vm, 6);
    SCRATCHPAD_WORDS[5] = packetSixthWord;
    SCRATCHPAD_WORDS[6] = 0;
    SCRATCHPAD_WORDS[7] = 0;
    SCRATCHPAD_WORDS[8] = 0;
    slotPoolSendKeep(0x60, 0x20, SCRATCHPAD_BASE);
    return 1;
}

/* VM native (the "GradFrame" method): command 0x60 with subId 0x20, nine VM args as words 0-8; words 4-6 also get +8, +half
   the active camera window's width and +half its height. */
s32 vmFilterGradFrame(s32 vm) {
    XglCamera *camera;
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
    s32 width;
    s32 height;
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;
    s32 packetFifthWord;
    s32 packetSixthWord;
    s32 packetSeventhWord;
    s32 packetEighthWord;
    s32 packetNinthWord;

    camera = xglStudioSelectGetActiveCamera(0);
    left = (s32) camera->screen.window.component[0];
    top = (s32) camera->screen.window.component[1];
    right = (s32) camera->screen.window.component[2];
    bottom = (s32) camera->screen.window.component[3];
    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    packetFifthWord = vmArgGet(vm, 5);
    width = right - left;
    SCRATCHPAD_WORDS[4] = packetFifthWord + 8;
    packetSixthWord = vmArgGet(vm, 6);
    height = bottom - top;
    SCRATCHPAD_WORDS[5] = packetSixthWord + width / 2;
    packetSeventhWord = vmArgGet(vm, 7);
    SCRATCHPAD_WORDS[6] = packetSeventhWord + height / 2;
    packetEighthWord = vmArgGet(vm, 8);
    SCRATCHPAD_WORDS[7] = packetEighthWord;
    packetNinthWord = vmArgGet(vm, 9);
    SCRATCHPAD_WORDS[8] = packetNinthWord;
    slotPoolSendKeep(0x60, 0x20, SCRATCHPAD_BASE);
    return 1;
}

/* VM native: four VM args as packet words 0-3, command 0x64 with subId 0x24. */
s32 vmFilterFog(s32 vm) {
    s32 packetFirstWord;
    s32 packetSecondWord;
    s32 packetThirdWord;
    s32 packetFourthWord;

    packetFirstWord = vmArgGet(vm, 1);
    SCRATCHPAD_WORDS[0] = packetFirstWord;
    packetSecondWord = vmArgGet(vm, 2);
    SCRATCHPAD_WORDS[1] = packetSecondWord;
    packetThirdWord = vmArgGet(vm, 3);
    SCRATCHPAD_WORDS[2] = packetThirdWord;
    packetFourthWord = vmArgGet(vm, 4);
    SCRATCHPAD_WORDS[3] = packetFourthWord;
    slotPoolSendKeep(0x64, 0x24, SCRATCHPAD_BASE);
    return 1;
}

/* VM native: calls slotReleasePoolHooks, which releases the 8-record slot pool, and returns 1. */
s32 vmFilterClear(void) {
    slotReleasePoolHooks();
    return 1;
}

/* Registers the native owners fade and filter (the full-screen effects) with sbNativeOwnerAdd. */
void sbNativeOwnersRegister(void) {
    sbNativeOwnerAdd(gSbOwnerNameFade, gSbFadeNativeMethods);
    sbNativeOwnerAdd(gScreenFilterNames, gSbFilterNativeMethods);
}

const char gSbMethodNameClear[8] = "Clear";
const char gSbMethodNameCross[8] = "Cross";
const char gSbMethodNameWipe[8] = "Wipe";
const char gSbMethodNameGradFrame[16] = "GradFrame";
const char gSbMethodNameGradation[16] = "Gradation";
const char gSbMethodNameCorrect[8] = "Correct";
const char gSbMethodNameNegaposi[16] = "Negaposi";
const char gSbMethodNameMonochrome[16] = "Monochrome";
const char gSbOwnerNameFade[8] = "fade";

SbNativeMethod gSbFadeNativeMethods[] = {
    { gSbMethodNameWipe, vmFadeWipe, { 2, 0, 0, 0 } },
    { gSbMethodNameCross, vmFadeCross, { 1, 0, 0, 0 } },
    { "In", vmFadeIn, { 4, 0, 0, 0 } },
    { "Out", vmFadeOut, { 4, 0, 0, 0 } },
    { gSbMethodNameClear, vmFadeClear, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
};

SbNativeMethod gSbFilterNativeMethods[] = {
    { gSbMethodNameMonochrome, vmFilterMonochrome, { 5, 0, 0, 0 } },
    { gSbMethodNameNegaposi, vmFilterNegaposi, { 3, 0, 0, 0 } },
    { gSbMethodNameCorrect, vmFilterCorrect, { 4, 0, 0, 0 } },
    { gSbMethodNameGradation, vmFilterGradation, { 6, 0, 0, 0 } },
    { gSbMethodNameGradFrame, vmFilterGradFrame, { 9, 0, 0, 0 } },
    { "Fog", vmFilterFog, { 4, 0, 0, 0 } },
    { gSbMethodNameClear, vmFilterClear, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
};

/* 800 bytes of 16-byte name cells: the first holds the owner name "filter", the names of the screen filter effects
   (BLUR at +0x50, MOSAIC, NEGAPOSI, ...) follow. */
const char gScreenFilterNames[800] = "filter\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "BLUR\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "MOSAIC\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "NEGAPOSI\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "MONOTONE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "CROSS FADE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "SWELL2\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "WAVY BLUR\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TORUS\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "DIR BLUR\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "RIPPLE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "RIPPLE2\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "DISTORT\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "SWELL\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "DOF\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "NOISE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "NOISE2\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "SPECULER\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "SHIMMER\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "REFRACT\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "CORRECT\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "SOFTFOCUS\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "WIPE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "GRADATION\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "SCR BLUR\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "COLOR\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "GLOBAL FADE\x00" "\x00" "\x00" "\x00" "\x00" "PLANE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "DOF2\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "WAVY BLUR2\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "PREV FADE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "POST FADE\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "CUT IN\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST2\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST3\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST4\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST5\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST6\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "\x00" "TEST7";

f32 gXglPacketBudgetMargin = 0.0f;
