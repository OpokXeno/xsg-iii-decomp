#include "common.h"

typedef unsigned char u8;

typedef float f32;

void njPlaneInit(void *plane);
void njStringReset(void *string);

typedef int s32;

void njStringSetFlags(void *string, s32 styleFlags);

typedef struct SubHost {
    u8 plane[0xC0];
    f32 pointX;
    f32 pointY;
    u8 unk_C8[0x8];
    u8 subString[0x100];
    u8 frameLevel;
} SubHost;

/* Initialises a sub-host record (a plane with a string on it, used for the boxed texts of the battle HUD): its njPlane at
 * offset 0, the string at 0xD0 with its style flags, the text offset and the frame level. Called by commandListStateAInit. */
void subHostInit(SubHost *host, s32 styleFlags) {
    njPlaneInit(host);
    njStringReset(host->subString);
    njStringSetFlags(host->subString, styleFlags);
    host->pointX = 0.0f;
    host->pointY = 0.0f;
    host->frameLevel = 0;
}

s32 njStringSetLineText(s32);
s32 njStringSetPosition(void *, f32, f32);

/* Sets the text of the sub-host string at +0xD0 of the record at hostAddress (njStringSetLineText is the text setter of the
 * line API). */
void subHostSetText(s32 hostAddress) {
    njStringSetLineText(hostAddress + 0xD0);
}

/* Stores the text offset (pointX, pointY) in the sub-host record and moves its string to (stringX, stringY). */
void subHostSetTextOffset(SubHost *host, s32 stringX, s32 stringY, f32 pointX, f32 pointY) {
    host->pointX = pointX;
    host->pointY = pointY;
    njStringSetPosition(host->subString, stringX, stringY);
}


s32 njStringSetColor(s32);

/* Sets the color of the sub-object text string at textOwner+0xD0 (njStringSetColor). */
void subHostSetColor(s32 textOwner) {
    njStringSetColor(textOwner + 0xD0);
}

s32 njStringSetTint(s32);

/* Sets the colour (tint, a packed word) of the sub-object text string at textOwner+0xD0 (njStringSetTint); it does not set a style. */
void subHostSetTint(s32 textOwner) {
    njStringSetTint(textOwner + 0xD0);
}

s32 njStringSetAlpha(s32);

/* Sets the alpha of the sub-object text string at textOwner+0xD0 (njStringSetAlpha). */
void subHostSetAlpha(s32 textOwner) {
    njStringSetAlpha(textOwner + 0xD0);
}

/* Sets the flags of the sub-object text string at textOwner+0xD0 (njStringSetFlags). */
void subHostSetStyleFlags(s32 textOwner, s32 styleFlags) {
    njStringSetFlags(textOwner + 0xD0, styleFlags);
}
