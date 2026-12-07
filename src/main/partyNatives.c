#include "common.h"
#include "main/partyRoster.h"
#include "main/pagedTable.h"
#include "main/mainMenu.h"

/* Script native "ptIn": calls battleRosterEntryIdAdd with each script argument, from the first to the last. Returns 1. */
s32 scriptPartyIn(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    extern s32 vmArgGet(s32, s32);
    s32 vmArgCount;
    s32 vmArgIndex;

    vmArgIndex = 0;
    vmArgCount = VM_PLUGIN_CNT_GET(vmThread);
    if (vmArgCount > 0) {
        do {
            vmArgIndex += 1;
            battleRosterEntryIdAdd(vmArgGet(vmThread, vmArgIndex));
        } while (vmArgIndex < vmArgCount);
    }
    return 1;
}

s32 partyResourcesUpdate();

/* Script native "ptIn_Load": load variant of "ptIn": runs partyResourcesUpdate when the thread has arguments. */
s32 scriptPartyInLoad(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    s32 nativeResult;

    nativeResult = scriptPartyIn(vmThread);
    if (VM_PLUGIN_CNT_GET(vmThread) != 0) {
        partyResourcesUpdate();
    }
    return nativeResult;
}

/* Script native "ptInTo" (with two arguments): battleRosterEntryIdAdd(first) then a loop of battleRosterEntrySwap over the
   battleRosterEntryIdIndexGet kind count. */
s32 scriptPartyInTo(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    extern s32 vmArgGet(s32, s32);
    s32 vmArgCount;
    s32 vmFirstArg;
    s32 vmSecondArg;
    s32 vmKind;
    s32 vmKindFlag;

    vmArgCount = VM_PLUGIN_CNT_GET(vmThread);
    if (vmArgCount != 2) {
        return 0;
    }
    vmFirstArg = vmArgGet(vmThread, 1);
    vmSecondArg = vmArgGet(vmThread, 2);
    vmKindFlag = vmFirstArg >= 13;
    battleRosterEntryIdAdd(vmFirstArg);
    vmKind = battleRosterEntryIdIndexGet(vmFirstArg);
    if (vmKind != -1 && vmSecondArg >= 0 && vmSecondArg < vmKind) {
        do {
            battleRosterEntrySwap(vmKind, vmKind - 1, vmKindFlag);
            vmKind = battleRosterEntryIdIndexGet(vmFirstArg);
        } while (vmSecondArg < vmKind);
    }
    return 1;
}

/* Script native "ptInTo_Load": load variant of "ptInTo": runs partyResourcesUpdate when the thread has arguments. */
s32 scriptPartyInToLoad(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    s32 secondNativeResult;

    secondNativeResult = scriptPartyInTo(vmThread);
    if (VM_PLUGIN_CNT_GET(vmThread) != 0) {
        partyResourcesUpdate();
    }
    return secondNativeResult;
}

/* Script native "ptOut": removes the entry id of every argument from the roster; without arguments it resets the roster pair. */
s32 scriptPartyOut(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET();
    extern s32 vmArgGet(s32, s32);
    s32 vmArgCount;
    s32 vmArgIndex;
    s32 vmArgValue;

    vmArgCount = VM_PLUGIN_CNT_GET();
    if (vmArgCount != 0) {
        vmArgIndex = 0;
        if (vmArgCount > 0) {
            do {
                vmArgIndex += 1;
                vmArgValue = vmArgGet(vmThread, vmArgIndex);
                battleRosterEntryIdRemove(vmArgValue);
            } while (vmArgIndex < vmArgCount);
        }
    } else {
        battleRosterPairReset();
    }
    return 1;
}

s32 scriptPartyOut(s32 context);

/* Script native "ptOut_Load": load variant of "ptOut": runs partyResourcesUpdate when the current roster still has entries. */
s32 scriptPartyOutLoad(void) {
    extern s32 scriptPartyOut();
    s32 vmForEachResult;

    vmForEachResult = scriptPartyOut();
    if (battleCurrentRosterEntryCountGet() > 0) {
        partyResourcesUpdate();
    }
    return vmForEachResult;
}

/* Script native "ptSetAtk" (with three arguments): all nonzero arguments must share one kind class (value >= 13), then battleUpdateEntryKinds runs. */
s32 scriptPartySetFront(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    extern s32 vmArgGet(s32, s32);
    s32 vmArgCount;
    s32 vmArgIndex;
    s32 vmArgValue;
    s32 vmHaveKindClass;
    s32 vmKindClass;
    s32 vmFirstArg;
    s32 vmSecondArg;
    s32 vmThirdArg;

    vmArgCount = VM_PLUGIN_CNT_GET(vmThread);
    if (vmArgCount != 3) {
        return 0;
    }
    vmHaveKindClass = 0;
    vmKindClass = -1;
    vmArgIndex = 0;
    do {
        vmArgIndex += 1;
        vmArgValue = vmArgGet(vmThread, vmArgIndex);
        if (vmHaveKindClass != 0) {
            if (vmArgValue == 0) {
                continue;
            }
            if (vmKindClass != (vmArgValue >= 13)) {
                return 0;
            }
            continue;
        }
        if (vmArgValue == 0) {
            continue;
        }
        vmHaveKindClass = 1;
        vmKindClass = vmArgValue >= 13;
    } while (vmArgIndex < 3);
    vmFirstArg = vmArgGet(vmThread, 1);
    vmSecondArg = vmArgGet(vmThread, 2);
    vmThirdArg = vmArgGet(vmThread, 3);
    battleUpdateEntryKinds(vmFirstArg, vmSecondArg, vmThirdArg);
    return 1;
}

/* Script native "ptSetAtk_Load": load variant of "ptSetAtk": runs partyResourcesUpdate when that native returned nonzero. */
s32 scriptPartySetFrontLoad(s32 vmThread) {
    s32 nativeResult;

    nativeResult = scriptPartySetFront(vmThread);
    if (nativeResult != 0) {
        partyResourcesUpdate();
    }
    return nativeResult;
}

/* Script native "ptChangeMode": sets the current roster index to 1 when the first argument is above 0, else 0; without arguments it stores whether the current roster index is 0. */
s32 scriptPartyChangeMode(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET();
    extern s32 vmArgGet(s32, s32);
    s32 vmArgValue;

    if (VM_PLUGIN_CNT_GET() > 0) {
        vmArgValue = vmArgGet(vmThread, 1);
        battleCurrentRosterIndexSet(vmArgValue > 0);
    } else {
        battleCurrentRosterIndexSet(gBattleRosterTable.currentRosterIndex == 0);
    }
    return 1;
}

s32 scriptPartyChangeMode(s32 context);

/* Script native "ptChangeMode_Load": load variant of "ptChangeMode": always runs partyResourcesUpdate after it. */
s32 scriptPartyChangeModeLoad(void) {
    extern s32 scriptPartyChangeMode();
    s32 vmSetFlagResult;

    vmSetFlagResult = scriptPartyChangeMode();
    partyResourcesUpdate();
    return vmSetFlagResult;
}

/* Script native "ptGetMode" (without arguments): returns 1 when the current roster index is nonzero. */
s32 scriptPartyGetMode(void) {
    return gBattleRosterTable.currentRosterIndex != 0;
}

/* Script native "ptSetLeader" (with one argument): for a roster entry at index 3 or more, swaps it to index 0 first; then sets the roster cursor to that index, with the flag (index < 13) inverted. Returns 0 without an argument. */
s32 scriptPartySetLeader(s32 vmThread)
{
    extern s32 VM_PLUGIN_CNT_GET(s32);
    extern s32 vmArgGet(s32, s32);
    s32 vmTargetIndex;
    s32 vmTargetKind;

    if (VM_PLUGIN_CNT_GET(vmThread) > 0) {
        vmTargetIndex = vmArgGet(vmThread, 1);
        vmTargetKind = battleRosterEntryIdIndexGet(vmTargetIndex);
        if (vmTargetKind >= 3) {
            battleRosterEntrySwap(0, vmTargetKind, vmTargetIndex >= 0xD);
            vmTargetKind = 0;
        }
        battleRosterCursorSet(vmTargetKind, (vmTargetIndex < 0xD) ^ 1);
        return 1;
    }
    return 0;
}

s32 scriptPartySetLeader(s32 context);

/* Script native "ptSetLeader_Load": load variant of "ptSetLeader": runs partyResourcesUpdate when that native returned nonzero. */
s32 scriptPartySetLeaderLoad(void) {
    extern s32 scriptPartySetLeader();
    s32 vmApplyKindResult;

    vmApplyKindResult = scriptPartySetLeader();
    if (vmApplyKindResult != 0) {
        partyResourcesUpdate();
    }
    return vmApplyKindResult;
}

/* Script native "ptGetLeader" (without a return value): calls battleRosterCursorEntryIdGet with (first argument > 0), or battleCurrentRosterCursorEntryIdGet without arguments. */
void scriptPartyGetLeader(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET();
    extern s32 vmArgGet(s32, s32);
    s32 vmArgValue;

    if (VM_PLUGIN_CNT_GET() > 0) {
        vmArgValue = vmArgGet(vmThread, 1);
        battleRosterCursorEntryIdGet(vmArgValue > 0);
        return;
    }
    battleCurrentRosterCursorEntryIdGet();
}

/* Script native "ptGetNum" (without a return value): calls battleRosterEntryIdCountGet with (first argument > 0), or battleCurrentRosterEntryCountGet without arguments. */
void scriptPartyGetCount(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET();
    extern s32 vmArgGet(s32, s32);
    s32 vmArgValue;

    if (VM_PLUGIN_CNT_GET() > 0) {
        vmArgValue = vmArgGet(vmThread, 1);
        battleRosterEntryIdCountGet(vmArgValue > 0);
        return;
    }
    battleCurrentRosterEntryCountGet();
}

/* Script native "ptGetMember": returns the roster entry id at the index given by the first argument, in the roster selected by the second argument (or the current roster); 0 when the index is out of range. */
s32 scriptPartyGetMember(s32 vmThread)
{
    extern s32 VM_PLUGIN_CNT_GET();
    extern s32 vmArgGet();
    s32 vmRecordIndex;
    s32 vmSelectFlag;

    vmRecordIndex = vmArgGet(vmThread, 1);
    vmSelectFlag = gBattleRosterTable.currentRosterIndex;
    if (VM_PLUGIN_CNT_GET(vmThread) >= 2) {
        vmSelectFlag = vmArgGet(vmThread, 2) > 0;
    }
    if (vmRecordIndex < battleRosterEntryIdCountGet(vmSelectFlag)) {
        return battleRosterEntryIdGet(vmRecordIndex, vmSelectFlag);
    }
    return 0;
}

/* Script native "ptSaveUMNParty": copies the roster pair into the save header and sets bit 1 of snapshotFlags. */
s32 scriptPartySnapshotSave(void) {
    gSaveGameHeader.snapshotFlags |= 2;
    gSaveGameHeader.roster = gBattleRosterTable.rosterPair;
    return 1;
}

/* Script native "ptSetGuest" (with two arguments): passes both to battleRosterHeaderPairSet and returns 1. */
s32 scriptPartySetGuest(s32 vmThread) {
    extern s32 vmArgGet();
    s32 vmFirstHeaderValue;
    s32 vmSecondHeaderValue;

    vmFirstHeaderValue = vmArgGet(vmThread, 1);
    vmSecondHeaderValue = vmArgGet(vmThread, 2);
    battleRosterHeaderPairSet(vmFirstHeaderValue, vmSecondHeaderValue);
    return 1;
}

/* Script native "EnSeg": sets bit 0 of the roster table's unlock flags when its argument is nonzero (default 1), clears it
   otherwise. */
s32 scriptRosterUnlockSet(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    extern s32 vmArgGet(s32, s32);
    s32 vmArgCount;
    s32 vmArgValue;

    vmArgCount = VM_PLUGIN_CNT_GET(vmThread);
    vmArgValue = 1;
    if (vmArgCount > 0) {
        vmArgValue = vmArgGet(vmThread, 1);
    }
    if (vmArgValue != 0) {
        gBattleRosterTable.unlockFlags |= 1;
    } else {
        gBattleRosterTable.unlockFlags &= 0xFE;
    }
    return 1;
}

s32 cameraCaptureOrRestoreSlots(s32);

/* Script native "OpenMenu": opens the main menu from a script. Builds the menu flags (bit 0 when the current roster index is
   1, and bit 1 shifted by a nonzero argument 1), then calls mainMenuRun between cameraCaptureOrRestoreSlots(1) and
   cameraCaptureOrRestoreSlots(0). */
s32 scriptOpenMenu(s32 vmThread) {
    extern s32 VM_PLUGIN_CNT_GET(s32);
    extern s32 vmArgGet(s32, s32);
    s32 menuBit;
    s32 vmArgCount;
    s32 vmArgValue;
    s32 menuFlags;

    menuBit = 1;
    menuFlags = gBattleRosterTable.currentRosterIndex == menuBit;
    vmArgCount = VM_PLUGIN_CNT_GET(vmThread);
    if (vmArgCount > 0) {
        vmArgValue = vmArgGet(vmThread, 1);
        if (vmArgValue != 0) {
            menuFlags |= menuBit << vmArgValue;
        }
    }
    cameraCaptureOrRestoreSlots(1);
    mainMenuRun(menuFlags);
    cameraCaptureOrRestoreSlots(0);
    return 1;
}

s32 shopOpenGuarded(s32);

/* Script native "OpenShop" (with one argument): opens the shop of argument 1 (shopOpenGuarded), between cameraCaptureOrRestoreSlots(1) and (0), and returns its result. */
s32 scriptOpenShop(s32 vmThread) {
    extern s32 vmArgGet(s32, s32);
    s32 shopResult;
    s32 shopId;

    cameraCaptureOrRestoreSlots(1);
    shopId = vmArgGet(vmThread, 1);
    shopResult = shopOpenGuarded(shopId);
    cameraCaptureOrRestoreSlots(0);
    return shopResult;
}

typedef struct NativeMethod {
    const char *name;
    s32 (*handler)();
    s32 minimumArguments;
} NativeMethod;

NativeMethod gPartyNativeMethods[22] = {
    { "ptInit", sbNativePartyInit, 0 },
    { "ptIn", scriptPartyIn, 1 },
    { "ptInTo", scriptPartyInTo, 2 },
    { "ptOut", scriptPartyOut, 0 },
    { "ptSetAtk", scriptPartySetFront, 3 },
    { "ptSetLeader", scriptPartySetLeader, 1 },
    { "ptGetLeader", scriptPartyGetLeader, 0 },
    { "ptChangeMode", scriptPartyChangeMode, 0 },
    { "ptGetNum", scriptPartyGetCount, 0 },
    { "ptGetMember", scriptPartyGetMember, 1 },
    { "ptGetMode", scriptPartyGetMode, 0 },
    { "ptIn_Load", scriptPartyInLoad, 1 },
    { "ptInTo_Load", scriptPartyInToLoad, 2 },
    { "ptOut_Load", scriptPartyOutLoad, 0 },
    { "ptSetAtk_Load", scriptPartySetFrontLoad, 3 },
    { "ptSetLeader_Load", scriptPartySetLeaderLoad, 1 },
    { "ptChangeMode_Load", scriptPartyChangeModeLoad, 0 },
    { "ptSaveUMNParty", scriptPartySnapshotSave, 0 },
    { "ptSetGuest", scriptPartySetGuest, 2 },
    { "EnSeg", scriptRosterUnlockSet, 0 },
    { "OpenMenu", scriptOpenMenu, 0 },
    { "OpenShop", scriptOpenShop, 1 },
};

s32 sbNativeOwnerAdd(const char *name, NativeMethod *methods);

/* Registers the default native module "mm". */
void addDefaultNativeOwner(void) {
    sbNativeOwnerAdd("mm", gPartyNativeMethods);
}
