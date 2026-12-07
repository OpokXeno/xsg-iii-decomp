#include "common.h"

typedef int s32;

extern s32 battleItemRecordTextGet(s32, s32);
extern s32 battleAccessoryEntryTextGet(s32, s32);
extern s32 battleWeaponEntryTextGet(s32, s32);
extern s32 battleArmorEntryTextGet(s32, s32);
extern s32 battleEsFrameEntryTextGet(s32, s32);
extern s32 battleEsGeneratorEntryTextGet(s32, s32);
extern s32 battleEsCpuEntryTextGet(s32, s32);
extern s32 battleEsDiskEntryTextGet(s32, s32);
extern s32 battleKeyItemTextGet(s32, s32);

/* Returns the name text of item itemId in item category category (0..8: slot, template, profile, target, def, sequence,
 * effect, motion, small), each through its own overlay getter called with (itemId, 0); any other category returns 0.
 * kept: the unsigned category compare (sltiu) stays. */
s32 itemNameByCategory(s32 category, s32 itemId) {
    s32 result;

    if ((unsigned int) category < 9U) {
        switch (category) {
        case 0:
            result = battleItemRecordTextGet(itemId, 0);
            break;
        case 1:
            result = battleWeaponEntryTextGet(itemId, 0);
            break;
        case 2:
            result = battleArmorEntryTextGet(itemId, 0);
            break;
        case 3:
            result = battleAccessoryEntryTextGet(itemId, 0);
            break;
        case 4:
            result = battleEsFrameEntryTextGet(itemId, 0);
            break;
        case 5:
            result = battleEsGeneratorEntryTextGet(itemId, 0);
            break;
        case 6:
            result = battleEsCpuEntryTextGet(itemId, 0);
            break;
        case 7:
            result = battleEsDiskEntryTextGet(itemId, 0);
            break;
        case 8:
            result = battleKeyItemTextGet(itemId, 0);
            break;
        }
    } else {
        result = 0;
    }
    return result;
}

extern s32 gGameLoopRuntimeStorage[];
s32 bitmapTestBit(s32 bit);

/* Cleared-game test: 1 when bit 0x08000000 of gGameLoopRuntimeStorage[0] is set, or when bitmap flag 0xC7 is set
 * (bitmapTestBit), which forces it on. */
s32 gameClearedTest(void)
{
  s32 clearedBit;
  s32 cleared;
  int flagC7Set;
  clearedBit = gGameLoopRuntimeStorage[0];
  cleared = 1;
  clearedBit &= 0x08000000;
  clearedBit = clearedBit != 0;
  flagC7Set = bitmapTestBit(0xC7);
  cleared = 1;
  if (flagC7Set == 0)
  {
    cleared = clearedBit;
  }
  return cleared;
}

s32 storyProgressGet();
s32 gameClearedTest();

/* Story progress value used by the unlock tests: the constant 0x189 (above every unlock threshold) once the game is cleared
 * (gameClearedTest), otherwise the current save state index (storyProgressGet). */
s32 storyProgressOrClearGet(void)
{
  s32 progress;
  s32 cleared;
  cleared = gameClearedTest();
  progress = 0x189;
  if (cleared == 0)
  {
    progress = storyProgressGet();
  }
  return progress;
}
