#include "common.h"

typedef int s32;

static s32 gTalkPartner;

/* Sets gTalkPartner, the current talk partner, to -1 (none). */
void talkPartnerReset(void) {
    gTalkPartner = -1;
}

s32 fieldAiTalkRunning(void);
s32 rgDispModelTalkPartnerKey(void);

/* Refreshes gTalkPartner, the current talk partner: -1 while scene bit 1 is set, otherwise the target key that
 * rgDispModel matched (see rgDispModelTalkPartnerKey). */
void talkPartnerRefresh(void) {
    if (fieldAiTalkRunning() != 0) {
        gTalkPartner = -1;
    } else {
        gTalkPartner = rgDispModelTalkPartnerKey();
    }
}

extern unsigned short gPadDataPressed[];
s32 keywordLabelTextCopy(char *buffer, s32 index);
int strcmp(const char *a, const char *b);

/* KeyWait helper: takes the current talk partner when the pad bit 0x80 is pressed and the name of its follow slot equals
 * wantedName: stores it in *takenPartner and clears gTalkPartner. Returns 1 when taken, 0 otherwise. */
s32 talkPartnerTakeByName(s32 *takenPartner, const char *wantedName) {
    char partnerName[48];

    if (gTalkPartner == -1) {
        return 0;
    }
    if ((gPadDataPressed[0] & 0x80) == 0) {
        return 0;
    }
    if (keywordLabelTextCopy(partnerName, gTalkPartner) == 0) {
        return 0;
    }
    if (strcmp(wantedName, partnerName) != 0) {
        return 0;
    }
    *takenPartner = gTalkPartner;
    gTalkPartner = -1;
    return 1;
}

/* Returns gTalkPartner: the current talk partner, or -1 when none. */
s32 talkPartnerGet(void) {
    return gTalkPartner;
}

void keywordLabelsClear(void);

/* Clears the follow slots (keywordLabelsClear, the slots that carry the names of the people); gTalkPartner is not changed. */
void followSlotsClearAll(void) {
    keywordLabelsClear();
}

/* .sbss, autobss: the uninitialized data of this file, in address order (gTalkPartner, the talk partner). */
static s32 gTalkPartner;
