#ifndef INCLUDE_MAIN_ESENGAUGE_H
#define INCLUDE_MAIN_ESENGAUGE_H

typedef int s32;

typedef struct SetupPair {
    int high;
    int low;
} SetupPair;

typedef struct EsGaugeRequest {
    int currentEn;
    int maxEn;
    int mode;
    int queuePosition;
    int esCommandCount;
    SetupPair pairs[22];
} EsGaugeRequest;

/* Copies an E.S. battle setup request (current and maximum EN, mode, queue position, command count, 22 name and cost pairs) into the EN gauge block. A queue position going from zero to non-zero registers the key guide entries of the command queue; going back to zero registers the single-entry guide. */
void esEnGaugeSetup(EsGaugeRequest *request);

/* Sets or clears one HUD layer flag group of the E.S. battle HUD (the unit panels): flagGroup 1, 2, 3 and 5 are the single bits 0x0200, 0x0400, 0x0800 and 0x1000; group 4 is the three bits 0x0E00. */
void esHudSetUnitPanelLayer(s32 flagGroup, s32 enable);

/* Sets or clears HUD layer flag 0x0020 (the scene groups) of the E.S. battle HUD. */
void esHudSetSceneGroupsLayer(s32 enable);

void slotMarkUsed(s32 usedSlotId);

/* Clears the used flag of the twelve slots. */
void slotUsedFlagsClearAll(void);

typedef int s32;

void hudResetSceneGroupsAndDamageNumbers(void);

/* Stores the leading run of non-zero slot values and clears every slot from the first zero slot on. */
void valueTableStorePrefix(s32 *slotLevels);

void pendingValueCommit(s32 pendingCounterValue);

void damageNumberSubmitPlain(s32 id, s32 submitValue, s32 submitFlags);

void hitReadoutSetPair(void);

#endif /* INCLUDE_MAIN_ESENGAUGE_H */
