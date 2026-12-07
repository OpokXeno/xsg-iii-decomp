#include "common.h"
#include "ov02/kaogura.h"
#include "ov02/exp_record.h"
#include "ov02/battleSoundNatives.h"
#include "ov02/robo.h"
#include "shared.h"
#include "ov02/calc.h"
#include "ov02/unit_tbl.h"

struct SbThread;

extern int gMapFieldType;

int vmArgGet(struct SbThread *call, int index);
int vmStringGet(struct SbThread *thread, int key);

/* Script native learnSPset: adds the action keys of form argument 1 (formActionKeysAdd). */
s32 batLearnSPSet(struct SbThread *call) {
    int formIndex;
    formIndex = vmArgGet(call, 1);
    formActionKeysAdd(formIndex);
    return 1;
}

/* Form index 1 and 2 add the action keys 13 to 16 and set the mode of their battle entry slots (2 or 3); index 3 adds
 * key 2 and index 4 adds key 5. */
void formActionKeysAdd(s32 formIndex)
{
    switch (formIndex) {
    case 1:
        specialAttackLearn(13, 0x17);
        specialAttackLearn(14, 0x1A);
        specialAttackLearn(15, 0x1D);
        specialAttackLearn(16, 0x20);
        battleEntrySlot(13)->modeNumber = 2;
        battleEntrySlot(14)->modeNumber = 2;
        battleEntrySlot(15)->modeNumber = 2;
        battleEntrySlot(16)->modeNumber = 2;
        break;
    case 2:
        specialAttackLearn(13, 0x18);
        specialAttackLearn(14, 0x1B);
        specialAttackLearn(15, 0x1E);
        specialAttackLearn(16, 0x21);
        battleEntrySlot(13)->modeNumber = 3;
        battleEntrySlot(14)->modeNumber = 3;
        battleEntrySlot(15)->modeNumber = 3;
        battleEntrySlot(16)->modeNumber = 3;
        break;
    case 3:
        specialAttackLearn(2, 6);
        return;
    case 4:
        specialAttackLearn(5, 15);
    }
}

/* Script native learnElset: sets the ether flag 0x41 to 0x44 (argument 1 is 1 to 4) on the keys 1 to 7; other values do
 * nothing. */
int batLearnElSet(struct SbThread *call)
{
    int flagNumber;

    switch (vmArgGet(call, 1)) {
    case 1:
        flagNumber = 0x41;
        break;
    case 2:
        flagNumber = 0x42;
        break;
    case 3:
        flagNumber = 0x43;
        break;
    case 4:
        flagNumber = 0x44;
        break;
    default:
        return 1;
    }
    etherLearn(1, flagNumber);
    etherLearn(2, flagNumber);
    etherLearn(3, flagNumber);
    etherLearn(4, flagNumber);
    etherLearn(5, flagNumber);
    etherLearn(6, flagNumber);
    etherLearn(7, flagNumber);
    return 1;
}

/* Script native mapFieldType: stores argument 1 as the field type of the map. It does not play music; the E.S. battle reads it back with batMapFieldTypeGet. */
int batMapFieldTypeSet(struct SbThread *call)
{
    gMapFieldType = vmArgGet(call, 1);
    return 1;
}

/* Returns the field type that batMapFieldTypeSet (native mapFieldType) stored. */
int batMapFieldTypeGet(void) {
    return gMapFieldType;
}

void soundLayoutModeSelect(int value);

/* Script native sndMode: selects the song set of argument 1 (soundLayoutModeSelect). */
int batSndMode(struct SbThread *call)
{
    soundLayoutModeSelect(vmArgGet(call, 1));
    return 1;
}

s32 soundSlotStartNumbered(s32 slot, s32 entry);
s32 soundSlotSetVolume(s32 slot, s32 volume, s32 mode);

/* Script native bgm: starts the keyed entry of argument 1 on sound slot 0 at full volume (0x7F). */
#define SOUND_VOLUME_FULL 0x7F

s32 batBgm(struct SbThread *call) {
    int entryKey;
    int soundEntry;
    entryKey = vmArgGet(call, 1);
    soundEntry = vmStringGet(call, entryKey);
    soundSlotStartNumbered(0, soundEntry);
    soundSlotSetVolume(0, SOUND_VOLUME_FULL, 0xF);
    return 1;
}

/* Script native adxPlay: starts the keyed entry of argument 1 on sound slot 1 at full volume. */
s32 batAdxPlay(struct SbThread *call) {
    int entryKey;
    int soundEntry;
    entryKey = vmArgGet(call, 1);
    soundEntry = vmStringGet(call, entryKey);
    soundSlotStartNumbered(1, soundEntry);
    soundSlotSetVolume(1, SOUND_VOLUME_FULL, 0);
    return 1;
}

s32 soundSlotStatus(s32 slot);

/* Script native adxWait: sets the busy flag while the status of sound slot 1 is outside 5 to 6; the VM calls it again next frame. */
s32 batAdxWait(s32 unused_arg0, s32 *busy) {
    if ((soundSlotStatus(1) - 5) >= 2U) {
        *busy = 1;
    }
    return 1;
}

void sceneMaskSet(int value);
/* An int holding the caption name pointer: declared as const char *, batCaption saves one more register (8 bytes). */
extern int gCaptionEntry;

/* Script native caption: clears the scene mask, stores the keyed entry of argument 1 (the caption name) in gCaptionEntry and starts it as a face cut-in without a picture. */
int batCaption(struct SbThread *call)
{
    sceneMaskSet(0);
    gCaptionEntry = vmStringGet(call, vmArgGet(call, 1));
    faceCutInStart(0, 0, (const char **) &gCaptionEntry, 0);
    return 1;
}

s32 faceCutInsUpdate();
/* Script native captionWait: sets the busy flag while a face cut-in record is in use; the scene mask is set when the wait ends. */
s32 batCaptionWait(s32 unused_arg0, s32 *busy) {
    faceCutInsUpdate();
    if (faceCutInsAllFree() == 0) {
        *busy = 1;
    } else {
        sceneMaskSet(1);
    }
    return 1;
}

#include "main/xenoActor.h"
#include "main/xgl_2.h"

/* Script native scale: scales unit argument 1 on x, y and z by argument 2 percent. */
int batScale(struct SbThread *call)
{
    BattleUnit *battleUnit;
    float scale;

    battleUnit = unitTblEntryGet(vmArgGet(call, 1));
    scale = vmArgGet(call, 2) / 100.0f;
    ((Vector4Elements *)&battleUnit->motionActor->scale)->component[0] = scale;
    ((Vector4Elements *)&battleUnit->motionActor->scale)->component[1] = scale;
    ((Vector4Elements *)&battleUnit->motionActor->scale)->component[2] = scale;
    return 1;
}

/* .bss: the uninitialized data of this file, in address order (gMapFieldType holds the field type). */
int gMapFieldType;
