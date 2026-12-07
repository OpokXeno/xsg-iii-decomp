#include "common.h"
#include "main/xgl_render.h"
#include "main/pad_data.h"
#include "main/battleHudWidgets.h"

typedef unsigned char u8;

typedef int s32;

typedef struct RenderStepRecord {
    /* 0x00 */ s32 renderHandler;
    /* 0x04 */ u8 unk04[0x20];
} RenderStepRecord;

extern RenderStepRecord gBattleHudBenchStepTable[];

s32 gBattleHudBenchStepIndex = 0;

s32 gBattleHudBenchStepStatus = 0;

extern s32 gRenderCallback;
extern s32 dataModeRunFromDebugMenu(void);
extern s32 battleHudBenchSetup(void);
void xglRenderIoBegin(void);
s32 battleHudBenchStepMenu(void);
void battleHudBenchDrawMenu(void);
void xglFontPrint(int x, int y, unsigned int color, const char *text);
void xglRenderClearFrame(void);
extern char gBattleHudBenchStepNames[];
extern const unsigned int gBattleHudBenchTitleBlock[4];
extern const char gBattleHudBenchBanner[24];
extern const unsigned int gBattleHudBenchBannerBlock[4];
extern const char gBattleHudBenchExitHint[24];
extern const unsigned int gBattleHudBenchFooterBlock[4];
extern const unsigned int gBattleHudBenchCursorOnBlock[2];
extern const unsigned int gBattleHudBenchCursorOffBlock[4];

/* Opens the NAKAJIMA_TEST battle HUD bench (named EventViewer after its first menu row): clears the frame, sets a dark grey background, points the
 * render callback at battleHudBenchStepMenu and resets the menu cursor and the step status. */
s32 battleHudBenchOpen(void) {
    xglRenderClearFrame();
    gEnvFlags.color.red = 64;
    gEnvFlags.color.green = 64;
    gEnvFlags.color.blue = 64;
    gEnvFlags.color.alpha = 0;
    gRenderCallback = (s32) battleHudBenchStepMenu;
    gBattleHudBenchStepIndex = 0;
    gBattleHudBenchStepStatus = 0;
    return 0;
}

extern s32 gBattleHudBenchStepIndex;
extern s32 gBattleHudBenchStepStatus;

/* Runs the step selected in the menu: installs its handler as the render callback, or finishes at once
 * when the entry has none. Returns 1 when there is no handler or when the cross button confirmed it. */
s32 battleHudBenchStepSelect(void) {
    s32 renderHandler;
    s32 isStepFinished;

    renderHandler = gBattleHudBenchStepTable[gBattleHudBenchStepIndex].renderHandler;
    isStepFinished = gBattleHudBenchStepStatus == 2;
    if (renderHandler != 0) {
        gRenderCallback = renderHandler;
    } else {
        isStepFinished = 1;
    }
    xglRenderIoBegin();
    return isStepFinished;
}

/* Step menu callback: D-pad up and down move the cursor over the three steps, circle sets status 1 and
 * cross sets status 2. Once a status is set the callback switches to battleHudBenchStepSelect. */
s32 battleHudBenchStepMenu(void) {
    if (PadData[0].repeated & PAD_DOWN) {
        gBattleHudBenchStepIndex++;
        if (gBattleHudBenchStepIndex >= 3) {
            gBattleHudBenchStepIndex = 0;
        }
    }
    if (PadData[0].repeated & PAD_UP) {
        gBattleHudBenchStepIndex--;
        if (gBattleHudBenchStepIndex < 0) {
            gBattleHudBenchStepIndex = 2;
        }
    }
    if (PadData[0].pressed & PAD_CIRCLE) {
        gBattleHudBenchStepStatus = 1;
    }
    if (PadData[0].pressed & PAD_CROSS) {
        gBattleHudBenchStepStatus = 2;
    }
    battleHudBenchDrawMenu();
    if (gBattleHudBenchStepStatus != 0) {
        gRenderCallback = (s32) battleHudBenchStepSelect;
    }
    return 0;
}

/* Draws the step menu of the HUD bench: the title and footer lines, then the three step names with the cursor
 * marker on gBattleHudBenchStepIndex. */
void battleHudBenchDrawMenu(void) {
    s32 i;

    xglFontPrint(0, 0, 0xFFFFF0, (const char *) gBattleHudBenchTitleBlock);
    xglFontPrint(0, 0, 0xFFFFF0, gBattleHudBenchBanner);
    xglFontPrint(0, 0, 0xFFFFF0, (const char *) gBattleHudBenchBannerBlock);
    xglFontPrint(400, 420, 0xFFFFF0, gBattleHudBenchExitHint);
    xglFontPrint(0, 0, 0xFFFFF0, "\022\020\020");
    xglFontPrint(0, 0, 0xFFFFF0, (const char *) gBattleHudBenchFooterBlock);

    for (i = 0; i < 3; i++) {
        if (i == gBattleHudBenchStepIndex) {
            xglFontPrint(0, 0, 0xFFFFF0, (const char *) gBattleHudBenchCursorOnBlock);
            xglFontPrint(20, i * 20 + 30, 0xFFFFF0, gBattleHudBenchStepNames + i * 36);
        } else {
            xglFontPrint(0, 0, 0xFFFFF0, (const char *) gBattleHudBenchCursorOffBlock);
            xglFontPrint(30, i * 20 + 30, 0xFFFFF0, gBattleHudBenchStepNames + i * 36);
        }
    }
}

const unsigned int gBattleHudBenchTitleBlock[4] = {
    0x10E030Du, 0x80000001u, 793, 0
};

const char gBattleHudBenchBanner[24] = "*** NAKAJIMA_TEST ***";

const unsigned int gBattleHudBenchBannerBlock[4] = {
    0x10E030Du, 1, 0x190C0C12u, 3
};

/* JP: ×ボタンでもExit
 * EN: Exit also works with the cross button */
const char gBattleHudBenchExitHint[24] = "\xa1" "\xdf" "\xa5" "\xdc" "\xa5" "\xbf" "\xa5" "\xf3" "\xa4" "\xc7" "\xa4" "\xe2" "Exit";

const unsigned int gBattleHudBenchFooterBlock[4] = {
    0x10E030Du, 0x40000001u, 793, 0
};

const unsigned int gBattleHudBenchCursorOnBlock[2] = {
    0x7880480Cu, 0
};

const unsigned int gBattleHudBenchCursorOffBlock[4] = {
    0x8080800Cu, 0, 0, 0
};

/* JP: クレスケンスススス
 * EN: Crescens (name label) */
const char gCrescensNameText[24] = "\xa5" "\xaf" "\xa5" "\xec" "\xa5" "\xb9" "\xa5" "\xb1" "\xa5" "\xf3" "\xa5" "\xb9" "\xa5" "\xb9" "\xa5" "\xb9" "\xa5" "\xb9";

const char gEsZebulunNameText[16] = "E.S.Zebulun";

const char gEsAsherNameText[16] = "E.S.Asher";

const char gEsReubenNameText[16] = "E.S.Reuben";

/* JP: 戦闘から離脱します。
 * EN: Leaves the battle. */
const char gBattleLeaveDescText[24] = "\xc0" "\xef" "\xc6" "\xae" "\xa4" "\xab" "\xa4" "\xe9" "\xce" "\xa5" "\xc3" "\xa6" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 離脱
 * EN: Leave */
const char gBattleLeaveLabelText[8] = "\xce" "\xa5" "\xc3" "\xa6";

/* JP: 作戦を変更します。
 * EN: Changes the tactics. */
const char gTacticsDescText[24] = "\xba" "\xee" "\xc0" "\xef" "\xa4" "\xf2" "\xca" "\xd1" "\xb9" "\xb9" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 作戦
 * EN: Tactics */
const char gTacticsLabelText[8] = "\xba" "\xee" "\xc0" "\xef";

/* JP: 武器を変更します。
 * EN: Changes the weapon. */
const char gWeaponChangeDescText[24] = "\xc9" "\xf0" "\xb4" "\xef" "\xa4" "\xf2" "\xca" "\xd1" "\xb9" "\xb9" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 武器変更
 * EN: Change weapon */
const char gWeaponChangeLabelText[16] = "\xc9" "\xf0" "\xb4" "\xef" "\xca" "\xd1" "\xb9" "\xb9";

/* JP: 消費エネルギー選択ウィンドウを開きます。
 * EN: Opens the energy-cost selection window. */
const char gChargeDescText[48] = "\xbe" "\xc3" "\xc8" "\xf1" "\xa5" "\xa8" "\xa5" "\xcd" "\xa5" "\xeb" "\xa5" "\xae" "\xa1" "\xbc" "\xc1" "\xaa" "\xc2" "\xf2" "\xa5" "\xa6" "\xa5" "\xa3" "\xa5" "\xf3" "\xa5" "\xc9" "\xa5" "\xa6" "\xa4" "\xf2" "\xb3" "\xab" "\xa4" "\xad" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: チャージ
 * EN: Charge */
const char gChargeLabelText[16] = "\xa5" "\xc1" "\xa5" "\xe3" "\xa1" "\xbc" "\xa5" "\xb8";

/* JP: アイテム選択ウィンドウを開きます。
 * EN: Opens the item selection window. */
const char gItemDescText[40] = "\xa5" "\xa2" "\xa5" "\xa4" "\xa5" "\xc6" "\xa5" "\xe0" "\xc1" "\xaa" "\xc2" "\xf2" "\xa5" "\xa6" "\xa5" "\xa3" "\xa5" "\xf3" "\xa5" "\xc9" "\xa5" "\xa6" "\xa4" "\xf2" "\xb3" "\xab" "\xa4" "\xad" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: アイテム
 * EN: Item */
const char gItemLabelText[16] = "\xa5" "\xa2" "\xa5" "\xa4" "\xa5" "\xc6" "\xa5" "\xe0";

/* JP: 必殺技選択ウィンドウが開きます。
 * EN: Opens the special-move selection window. */
const char gSpecialMoveDescText[40] = "\xc9" "\xac" "\xbb" "\xa6" "\xb5" "\xbb" "\xc1" "\xaa" "\xc2" "\xf2" "\xa5" "\xa6" "\xa5" "\xa3" "\xa5" "\xf3" "\xa5" "\xc9" "\xa5" "\xa6" "\xa4" "\xac" "\xb3" "\xab" "\xa4" "\xad" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: アニマ覚醒
 * EN: Anima awakening */
const char gAnimaAwakenLabelText[16] = "\xa5" "\xa2" "\xa5" "\xcb" "\xa5" "\xde" "\xb3" "\xd0" "\xc0" "\xc3";

/* JP: 通常攻撃を行います。
 * EN: Performs a normal attack. */
const char gNormalAttackDescText[24] = "\xc4" "\xcc" "\xbe" "\xef" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xf2" "\xb9" "\xd4" "\xa4" "\xa4" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 攻撃
 * EN: Attack */
const char gAttackLabelText[8] = "\xb9" "\xb6" "\xb7" "\xe2";

/* JP: 戻ります。
 * EN: Goes back. */
const char gBackDescText[16] = "\xcc" "\xe1" "\xa4" "\xea" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 戻る
 * EN: Back */
const char gBackLabelText[8] = "\xcc" "\xe1" "\xa4" "\xeb";

/* JP: 特殊攻撃です。
 * EN: Special attack. */
const char gSpecialAttackDescText[16] = "\xc6" "\xc3" "\xbc" "\xec" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 特殊
 * EN: Special */
const char gSpecialLabelText[8] = "\xc6" "\xc3" "\xbc" "\xec";

/* JP: 射撃攻撃です。
 * EN: Shooting attack. */
const char gShootAttackDescText[16] = "\xbc" "\xcd" "\xb7" "\xe2" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 射撃
 * EN: Shoot */
const char gShootLabelText[8] = "\xbc" "\xcd" "\xb7" "\xe2";

/* JP: 格闘攻撃です。
 * EN: Melee attack. */
const char gMeleeAttackDescText[16] = "\xb3" "\xca" "\xc6" "\xae" "\xb9" "\xb6" "\xb7" "\xe2" "\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 格闘
 * EN: Melee */
const char gMeleeLabelText[8] = "\xb3" "\xca" "\xc6" "\xae";

/* JP: 戻る30
 * EN: Back 30 */
const char gSlotLabelBackText30[8] = "\xcc" "\xe1" "\xa4" "\xeb" "30";

/* JP: 特殊29
 * EN: Special 29 */
const char gSlotLabelSpecialText29[8] = "\xc6" "\xc3" "\xbc" "\xec" "29";

/* JP: 射撃28
 * EN: Shoot 28 */
const char gSlotLabelShootText28[8] = "\xbc" "\xcd" "\xb7" "\xe2" "28";

/* JP: 格闘27
 * EN: Melee 27 */
const char gSlotLabelMeleeText27[8] = "\xb3" "\xca" "\xc6" "\xae" "27";

/* JP: 特殊26
 * EN: Special 26 */
const char gSlotLabelSpecialText26[8] = "\xc6" "\xc3" "\xbc" "\xec" "26";

/* JP: 射撃25
 * EN: Shoot 25 */
const char gSlotLabelShootText25[8] = "\xbc" "\xcd" "\xb7" "\xe2" "25";

/* JP: 格闘24
 * EN: Melee 24 */
const char gSlotLabelMeleeText24[8] = "\xb3" "\xca" "\xc6" "\xae" "24";

/* JP: 特殊23
 * EN: Special 23 */
const char gSlotLabelSpecialText23[8] = "\xc6" "\xc3" "\xbc" "\xec" "23";

/* JP: 射撃22
 * EN: Shoot 22 */
const char gSlotLabelShootText22[8] = "\xbc" "\xcd" "\xb7" "\xe2" "22";

/* JP: 格闘21
 * EN: Melee 21 */
const char gSlotLabelMeleeText21[8] = "\xb3" "\xca" "\xc6" "\xae" "21";

/* JP: 特殊20
 * EN: Special 20 */
const char gSlotLabelSpecialText20[8] = "\xc6" "\xc3" "\xbc" "\xec" "20";

/* JP: 射撃19
 * EN: Shoot 19 */
const char gSlotLabelShootText19[8] = "\xbc" "\xcd" "\xb7" "\xe2" "19";

/* JP: 格闘18
 * EN: Melee 18 */
const char gSlotLabelMeleeText18[8] = "\xb3" "\xca" "\xc6" "\xae" "18";

/* JP: 特殊17
 * EN: Special 17 */
const char gSlotLabelSpecialText17[8] = "\xc6" "\xc3" "\xbc" "\xec" "17";

/* JP: 射撃16
 * EN: Shoot 16 */
const char gSlotLabelShootText16[8] = "\xbc" "\xcd" "\xb7" "\xe2" "16";

/* JP: 格闘15
 * EN: Melee 15 */
const char gSlotLabelMeleeText15[8] = "\xb3" "\xca" "\xc6" "\xae" "15";

/* JP: 特殊14
 * EN: Special 14 */
const char gSlotLabelSpecialText14[8] = "\xc6" "\xc3" "\xbc" "\xec" "14";

/* JP: 射撃13
 * EN: Shoot 13 */
const char gSlotLabelShootText13[8] = "\xbc" "\xcd" "\xb7" "\xe2" "13";

/* JP: 格闘12
 * EN: Melee 12 */
const char gSlotLabelMeleeText12[8] = "\xb3" "\xca" "\xc6" "\xae" "12";

/* JP: 特殊11
 * EN: Special 11 */
const char gSlotLabelSpecialText11[8] = "\xc6" "\xc3" "\xbc" "\xec" "11";

/* JP: 射撃10
 * EN: Shoot 10 */
const char gSlotLabelShootText10[8] = "\xbc" "\xcd" "\xb7" "\xe2" "10";

/* JP: 格闘9
 * EN: Melee 9 */
const char gSlotLabelMeleeText09[8] = "\xb3" "\xca" "\xc6" "\xae" "9";

/* JP: 特殊8
 * EN: Special 8 */
const char gSlotLabelSpecialText08[8] = "\xc6" "\xc3" "\xbc" "\xec" "8";

/* JP: 射撃7
 * EN: Shoot 7 */
const char gSlotLabelShootText07[8] = "\xbc" "\xcd" "\xb7" "\xe2" "7";

/* JP: 格闘6
 * EN: Melee 6 */
const char gSlotLabelMeleeText06[8] = "\xb3" "\xca" "\xc6" "\xae" "6";

/* JP: 特殊5
 * EN: Special 5 */
const char gSlotLabelSpecialText05[8] = "\xc6" "\xc3" "\xbc" "\xec" "5";

/* JP: 射撃4
 * EN: Shoot 4 */
const char gSlotLabelShootText04[8] = "\xbc" "\xcd" "\xb7" "\xe2" "4";

/* JP: 格闘3
 * EN: Melee 3 */
const char gSlotLabelMeleeText03[8] = "\xb3" "\xca" "\xc6" "\xae" "3";

/* JP: 特殊2
 * EN: Special 2 */
const char gSlotLabelSpecialText02[8] = "\xc6" "\xc3" "\xbc" "\xec" "2";

/* JP: 射撃1
 * EN: Shoot 1 */
const char gSlotLabelShootText01[8] = "\xbc" "\xcd" "\xb7" "\xe2" "1";

/* JP: 格闘0
 * EN: Melee 0 */
const char gSlotLabelMeleeText00[8] = "\xb3" "\xca" "\xc6" "\xae" "0";

/* JP: 命令します。
 * EN: Gives the order. */
const char gCommandOrderDescText[16] = "\xcc" "\xbf" "\xce" "\xe1" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 防衛します。
 * EN: Defends. */
const char gCommandDefendDescText[16] = "\xcb" "\xc9" "\xb1" "\xd2" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 殲滅します。
 * EN: Annihilates. */
const char gCommandAnnihilateDescText[16] = "\xdd" "\xd3" "\xcc" "\xc7" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 警戒します。
 * EN: Stays on alert. */
const char gCommandAlertDescText[16] = "\xb7" "\xd9" "\xb2" "\xfc" "\xa4" "\xb7" "\xa4" "\xde" "\xa4" "\xb9" "\xa1" "\xa3";

/* JP: 命令
 * EN: Order */
const char gCommandOrderLabelText[8] = "\xcc" "\xbf" "\xce" "\xe1";

/* JP: 防衛
 * EN: Defend */
const char gCommandDefendLabelText[8] = "\xcb" "\xc9" "\xb1" "\xd2";

/* JP: 殲滅
 * EN: Annihilate */
const char gCommandAnnihilateLabelText[8] = "\xdd" "\xd3" "\xcc" "\xc7";

/* JP: 警戒
 * EN: Alert */
const char gCommandAlertLabelText[8] = "\xb7" "\xd9" "\xb2" "\xfc";

const char gReubenNameText[8] = "REUBEN";

/* JP: メッセージ\nてすとてすとてすと\nてすとてすとてすとてす\nです。\n\000\000\000\000\000技名の\n改行テスト
 * EN: Message record: name ASHER, a float, then the message text */
const char gAsherMessageRecord[112] = "ASHER\x00" "\x00" "\x00" "<\xa1" "\xfb" ">\xa5" "\xe1" "\xa5" "\xc3" "\xa5" "\xbb" "\xa1" "\xbc" "\xa5" "\xb8" "\\n\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\\n\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\xa4" "\xc8" "\xa4" "\xc6" "\xa4" "\xb9" "\\n\xa4" "\xc7" "\xa4" "\xb9" "\xa1" "\xa3" "\x0a" "\x00" "\x00" "\x00" "\x00" "\x00" "\xb5" "\xbb" "\xcc" "\xbe" "\xa4" "\xce" "\\n\xb2" "\xfe" "\xb9" "\xd4" "\xa5" "\xc6" "\xa5" "\xb9" "\xa5" "\xc8";

char gBattleHudBenchStepNames[32] = "EventViewer Test";

/* Render step table: two 36-byte records (handler, 32-byte name field). The menu rows are 36 bytes apart from
 * gBattleHudBenchStepNames, so row i has the handler of record i but its label sits in the name field of record i - 1:
 * "EventViewer Test" (row 0, handler dataModeRunFromDebugMenu), "Battle test Robo" (row 1, handler battleHudBenchSetup)
 * and "Exit" (row 2, no handler). gBattleHudBenchStepTableTail below holds the zero bytes that end the last label. */
RenderStepRecord gBattleHudBenchStepTable[2] = {
    { (s32) dataModeRunFromDebugMenu, "Battle test Robo" },
    { (s32) battleHudBenchSetup, "Exit" },
};

s32 gBattleHudBenchStepTableTail[2] = { 0, 0 };

s32 gRenderCallback = 0;


typedef struct Block72 {
    s32 words[18];
} Block72;

typedef struct Ring440 {
    s32 headerWord;
    s32 *table;
    s32 reserved08;
    u8 mode;
    u8 count;
    s16 pad_0E;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    s16 pad_18;
    s16 z;
    s16 last;
    s16 pad_1E;
} Ring440;

typedef struct EsSlotRecord {
    const char *name;
    s32 maxHp;
    s32 hp;
    s32 maxEp;
    s32 ep;
    s32 atk;
    s32 def;
    s32 pad_1C;
    s32 pad_20;
    s32 pad_24;
    s32 flag;
    s32 pad_2C;
    s32 pad_30;
    s32 pad_34;
    s32 pad_38;
    s32 pad_3C;
} EsSlotRecord;

extern s32 gBattleHudBenchState;
extern void xglRenderClearFrame(void);
static s32 gBattleHudBenchEsSlots[64];
static Ring440 gBattleHudBenchRing;
static s16 sBattleHudBenchRingBounds[4];
static s32 gBattleHudBenchEntry[18];
static s32 sBattleHudBenchPlaneRingParams[2];
extern const char *gBattleHudBenchEsNames[];
extern s32 gBattleHudBenchValuePrefixDesc[];
extern s32 gBattleHudBenchModeACalls[];
extern Block72 gBattleHudBenchEntryTemplate;
extern s32 gBattleHudBenchRingTable[];
extern s32 gBattleHudBenchMenuRow;
static s32 sBattleHudBenchSetupComplete;
static s32 sBattleHudBenchResetWordA;
static s32 sBattleHudBenchResetWordB;
static s32 gBattleHudBenchSlotIndex;
extern s32 battleHudBenchFrame(void);
extern void sceneEnter(void);
extern void packAppendCallsModeA(s32 *p, s32 n);
extern void sceneSlotRecordApply(s32 n, s32 *p);
extern void esEnGaugeSetup(s32 *p);
extern void valueTableStorePrefix(s32 value);
extern void esHudSetCommandListLayer(s32 n);
extern void esHudSetUnitPanelLayer(s32 a, s32 b);
extern void esHudSetGaugeLayer(s32 n);
extern void esHudSetCounterBoxLayer(s32 n);
extern void esHudSetSceneGroupsLayer(s32 n);
extern void esHudSetKeyGuideLayer(s32 n);
extern void esHudSetSheetFrameLayer(s32 n);
extern void counterBoxReset(void);
extern void mainSequenceStart(void);
extern void publishedCountSet(s32 count);
extern void hudResetSceneGroupsAndDamageNumbers(void);

typedef struct EsSlotTable {
    EsSlotRecord slots[4];
} EsSlotTable;

#define gEsSlots (((EsSlotTable *) gBattleHudBenchEsSlots)->slots)

/* Setup of the HUD bench ("Battle test Robo" row): clears the frame, sets the test stats of the four E.S. slots (names
 * from gBattleHudBenchEsNames), sets up the party tables and the planes, then installs battleHudBenchFrame as the render
 * callback. */
s32 battleHudBenchSetup(void) {
    extern s32 gBattleHudBenchTestArmed[1];

    xglRenderClearFrame();
    gEnvFlags.color.red = 80;
    gEnvFlags.color.green = 80;
    gEnvFlags.color.blue = 80;
    gEnvFlags.color.alpha = 0;
    gBattleHudBenchTestArmed[0] = 1;
    gBattleHudBenchState = 0;
    sBattleHudBenchResetWordA = 0;
    sBattleHudBenchResetWordB = 0;
    sBattleHudBenchSetupComplete = 1;
    gEsSlots[0].name = gBattleHudBenchEsNames[0];
    gEsSlots[0].maxHp = 99999;
    gEsSlots[0].hp = 99999;
    gEsSlots[0].maxEp = 999;
    gEsSlots[0].ep = 999;
    gEsSlots[0].atk = 50;
    gEsSlots[0].def = 100;
    gEsSlots[1].name = gBattleHudBenchEsNames[1];
    gEsSlots[1].maxHp = 9999;
    gEsSlots[1].hp = 99999;
    gEsSlots[1].maxEp = 99;
    gEsSlots[1].ep = 999;
    gEsSlots[1].atk = 170;
    gEsSlots[1].def = 200;
    gEsSlots[2].name = gBattleHudBenchEsNames[2];
    gEsSlots[2].maxHp = 999;
    gEsSlots[2].hp = 99999;
    gEsSlots[2].maxEp = 9;
    gEsSlots[2].ep = 999;
    gEsSlots[2].atk = 270;
    gEsSlots[2].def = 300;
    gEsSlots[2].flag = 1;
    gEsSlots[3].name = gBattleHudBenchEsNames[3];
    gEsSlots[3].maxHp = 99999;
    gEsSlots[3].hp = 99999;
    gEsSlots[3].maxEp = 999;
    gEsSlots[3].ep = 999;
    gEsSlots[3].atk = 30;
    gEsSlots[3].def = 100;
    sceneEnter();
    packAppendCallsModeA(gBattleHudBenchModeACalls, 7);
    valueTableStorePrefix(gBattleHudBenchValuePrefixDesc[0]);
    sceneSlotRecordApply(1, gBattleHudBenchEsSlots);
    sceneSlotRecordApply(2, gBattleHudBenchEsSlots + 16);
    sceneSlotRecordApply(3, gBattleHudBenchEsSlots + 32);
    sceneSlotRecordApply(5, gBattleHudBenchEsSlots + 48);
    esHudSetCommandListLayer(1);
    esHudSetUnitPanelLayer(4, 1);
    esHudSetUnitPanelLayer(5, 1);
    esHudSetGaugeLayer(1);
    esHudSetCounterBoxLayer(1);
    esHudSetSceneGroupsLayer(1);
    esHudSetKeyGuideLayer(1);
    esHudSetSheetFrameLayer(1);
    publishedCountSet(13);
    gBattleHudBenchSlotIndex = 1;
    gBattleHudBenchRing.x = 29144;
    gBattleHudBenchRing.table = gBattleHudBenchRingTable;
    gBattleHudBenchRing.y = 30776;
    gBattleHudBenchRing.w = 1600;
    gBattleHudBenchRing.h = 800;
    gBattleHudBenchRing.mode = 2;
    gBattleHudBenchRing.count = 10;
    gBattleHudBenchRing.z = 100;
    gBattleHudBenchRing.last = 0;
    sBattleHudBenchRingBounds[0] = 29144;
    sBattleHudBenchRingBounds[1] = 29656;
    sBattleHudBenchRingBounds[2] = 29400;
    sBattleHudBenchRingBounds[3] = -32680;
    sBattleHudBenchPlaneRingParams[0] = 500;
    sBattleHudBenchPlaneRingParams[1] = 999;
    gBattleHudBenchMenuRow = 0;
    esEnGaugeSetup(sBattleHudBenchPlaneRingParams);
    {
        Block72 *dstBlock = (Block72 *) gBattleHudBenchEntry;
        *dstBlock = gBattleHudBenchEntryTemplate;
    }
    hudResetSceneGroupsAndDamageNumbers();
    counterBoxReset();
    mainSequenceStart();
    gRenderCallback = battleHudBenchFrame;
    return 0;
}

extern void (*gGameLoopCallbacks[])(void);
extern void mainCallbackHookClear(void);
extern void xglRenderIoBegin(void);

/* Exit step of the battle test: clears the game-loop hooks and the frame. The state gBattleHudBenchState selects
 * the next step: 1 reopens battleHudBenchOpen, 2 finishes the test (returns 1). */
s32 battleHudBenchExit(void) {
    s32 isExitRequested;

    isExitRequested = 0;
    gGameLoopCallbacks[0] = 0;
    mainCallbackHookClear();
    xglRenderClearFrame();
    gEnvFlags.color.red = 0;
    gEnvFlags.color.green = 0;
    gEnvFlags.color.blue = 0;
    gEnvFlags.color.alpha = 0;
    xglRenderIoBegin();
    switch (gBattleHudBenchState) {
    case 0:
        break;
    case 1:
        gRenderCallback = battleHudBenchOpen;
        break;
    case 2:
        isExitRequested = 1;
        break;
    }
    return isExitRequested;
}

s32 battleHudBenchFrame(void);

extern s32 gBattleHudBenchVoiceText;
extern s32 gBattleHudBenchLayoutText;
static s32 sBattleHudBenchCrossResetWords[2];
static s32 sBattleHudBenchModeBArmWords[44];
extern s32 gBattleHudBenchModeBCalls[];
extern s32 gBattleHudBenchModeBLongCalls[];
extern s32 padCirclePressedAlone(s32 button);
extern s32 battleMessageIsOpen(void);
extern void battleMessageAdvance(void);
extern s32 commandListGetCurrentField(void);
extern void commandListStepCurrent(s32 step);
extern void commandListFlushCurrent(void);
extern void commandListFinishCurrent(void);
extern void packDispatchUpdate(s32 n);
extern void packAppendCallsModeB(s32 *dst, s32 n);
extern void packSetModeAndArm(s32 n);
extern void battleMessageStart(s32 a, s32 b, s32 c);
extern void actionBannerInit(void);
extern void actionBannerSetText(s32 text);
extern void actionBannerSetIcon(s32 flag);
extern void esBonusBannerShow(s32 mode);
extern void esBonusBannerEnd(void);
extern void mainActorPrepare(void);
extern void mainSelectEntry(s32 *entry);
extern void esChoicePanelBind(s32 *entry);
extern void slotEntryClear(s32 slot, s32 kind);
extern void recordListFlush(s32 *records, s32 count);
extern void *memset(void *dst, s32 value, u32 size);
extern s32 mainReadPackCurrentField(void);
extern void slotUsedFlagsClearAll(void);
extern void slotMarkUsed(s32 usedSlotId);
extern void mainFrameUpdate(void);
extern void pointerRingSetOrigin(PointerRingOrigin origin);
extern void categoryListNoop(void);
void battleHudBenchInput(void);

/* Per-frame step of the battle test: runs the input step, reads the current pack field, refreshes the
 * ES slot tables and the voice origin, then switches to battleHudBenchExit when gBattleHudBenchState is set. */
s32 battleHudBenchFrame(void) {
    PointerRingOrigin voiceOrigin;
    s32 packField;
    f32 originY;

    originY = 200.0f;
    battleHudBenchInput();
    packField = mainReadPackCurrentField();
    if (packField == 1) {
        sBattleHudBenchPlaneRingParams[3] = packField;
        sBattleHudBenchPlaneRingParams[5] = gBattleHudBenchModeBCalls[0];
        sBattleHudBenchPlaneRingParams[6] = 100;
        sBattleHudBenchPlaneRingParams[45] = gBattleHudBenchModeBCalls[6];
        sBattleHudBenchPlaneRingParams[46] = gBattleHudBenchModeBCalls[8];
    }
    esEnGaugeSetup(sBattleHudBenchPlaneRingParams);
    packAppendCallsModeA(gBattleHudBenchModeACalls, 7);
    sceneSlotRecordApply(1, gBattleHudBenchEsSlots);
    sceneSlotRecordApply(2, gBattleHudBenchEsSlots + 16);
    sceneSlotRecordApply(3, gBattleHudBenchEsSlots + 32);
    sceneSlotRecordApply(5, gBattleHudBenchEsSlots + 48);
    slotUsedFlagsClearAll();
    slotMarkUsed(gBattleHudBenchSlotIndex);
    mainFrameUpdate();
    voiceOrigin.x = 100.0f;
    voiceOrigin.y = originY;
    pointerRingSetOrigin(voiceOrigin);
    categoryListNoop();
    if (gBattleHudBenchState != 0) {
        gRenderCallback = battleHudBenchExit;
    }
    return 0;
}

/* Input step of the battle test: the D-pad moves the menu row (gBattleHudBenchMenuRow) and the slot (gBattleHudBenchSlotIndex),
 * circle runs the action of the current pack field, and the other buttons clear, reset or flush. */
void battleHudBenchInput(void) {
    s32 packetWords[4];
    s32 packetBytes;
    PadRecord *port0Pad;

    if ((PadData[0].held & PAD_L1) != 0 && (PadData[0].held & PAD_L2) != 0 &&
        (PadData[0].heldAndPressed & 0x90A) == 0x90A) {
        gBattleHudBenchState = 2;
    }
    if ((PadData[0].repeated & PAD_UP) != 0) {
        packDispatchUpdate(1);
        gBattleHudBenchMenuRow = gBattleHudBenchMenuRow - 1;
        if (gBattleHudBenchMenuRow < 0) {
            gBattleHudBenchMenuRow = 0;
        }
    } else if ((PadData[0].repeated & PAD_DOWN) != 0) {
        packDispatchUpdate(2);
        gBattleHudBenchMenuRow = gBattleHudBenchMenuRow + 1;
        if (gBattleHudBenchMenuRow >= 4) {
            gBattleHudBenchMenuRow = 3;
        }
    }
    if ((PadData[0].repeated & PAD_LEFT) != 0) {
        gBattleHudBenchSlotIndex = gBattleHudBenchSlotIndex - 1;
        if (gBattleHudBenchSlotIndex < 0) {
            gBattleHudBenchSlotIndex = 0;
        }
        packDispatchUpdate(4);
    } else if ((PadData[0].repeated & PAD_RIGHT) != 0) {
        gBattleHudBenchSlotIndex = gBattleHudBenchSlotIndex + 1;
        if (gBattleHudBenchSlotIndex >= 11) {
            gBattleHudBenchSlotIndex = 10;
        }
        packDispatchUpdate(3);
    }
    if (padCirclePressedAlone(PAD_CIRCLE) != 0) {
        if (battleMessageIsOpen() != 0) {
            battleMessageAdvance();
        } else {
            switch (commandListGetCurrentField()) {
            case 1:
                packAppendCallsModeB(gBattleHudBenchModeBCalls, 3);
                packSetModeAndArm(1);
                commandListStepCurrent(0);
                sBattleHudBenchModeBArmWords[0] = 1;
                break;
            case 2:
                packAppendCallsModeB(gBattleHudBenchModeBCalls, 3);
                packSetModeAndArm(5);
                commandListStepCurrent(1);
                break;
            case 3:
                packAppendCallsModeB(gBattleHudBenchModeBLongCalls, 31);
                packSetModeAndArm(2);
                commandListStepCurrent(2);
                break;
            case 4:
                packAppendCallsModeB(gBattleHudBenchModeBCalls, 3);
                packSetModeAndArm(3);
                break;
            case 5:
                mainSelectEntry(gBattleHudBenchEntry);
                packSetModeAndArm(7);
                break;
            case 6:
                esChoicePanelBind(gBattleHudBenchEntry);
                packSetModeAndArm(7);
                break;
            case 7:
                packAppendCallsModeB(gBattleHudBenchModeBCalls, 3);
                packSetModeAndArm(6);
                break;
            }
        }
    }
    if (padCirclePressedAlone(PAD_CROSS) != 0) {
        mainActorPrepare();
        sBattleHudBenchCrossResetWords[0] = 0;
    }
    if (padCirclePressedAlone(PAD_TRIANGLE) != 0) {
        battleMessageStart(-1, 150, gBattleHudBenchVoiceText);
        actionBannerInit();
        actionBannerSetText(gBattleHudBenchLayoutText);
        actionBannerSetIcon(0);
        esBonusBannerShow(2);
    }
    if (padCirclePressedAlone(PAD_SQUARE) != 0) {
        actionBannerInit();
        esBonusBannerEnd();
    }
    if (padCirclePressedAlone(PAD_START) != 0) {
        gBattleHudBenchState = 1;
    }
    port0Pad = PadData;
    if ((port0Pad->pressed & PAD_R2) != 0) {
        slotEntryClear(gBattleHudBenchSlotIndex, 4);
    }
    if ((port0Pad->pressed & PAD_L2) != 0) {
        valueTableStorePrefix(gBattleHudBenchValuePrefixDesc[0]);
        hudResetSceneGroupsAndDamageNumbers();
    }
    if ((port0Pad->pressed & PAD_L1) != 0) {
        packetBytes = 16;
        memset(packetWords, 0, packetBytes);
        packetWords[0] = 132;
        packetWords[1] = packetBytes;
        packetWords[2] = 13;
        recordListFlush(packetWords, 3);
    }
    if ((port0Pad->groupRepeated & PAD_SQUARE) != 0) {
        commandListFlushCurrent();
    }
    if ((port0Pad->groupRepeated & PAD_CIRCLE) != 0) {
        commandListFinishCurrent();
    }
}

extern const char gCrescensNameText[];
extern const char gEsZebulunNameText[];
extern const char gEsAsherNameText[];
extern const char gEsReubenNameText[];
extern const char gBattleLeaveDescText[];
extern const char gBattleLeaveLabelText[];
extern const char gTacticsDescText[];
extern const char gTacticsLabelText[];
extern const char gWeaponChangeDescText[];
extern const char gWeaponChangeLabelText[];
extern const char gChargeDescText[];
extern const char gChargeLabelText[];
extern const char gItemDescText[];
extern const char gItemLabelText[];
extern const char gSpecialMoveDescText[];
extern const char gAnimaAwakenLabelText[];
extern const char gNormalAttackDescText[];
extern const char gAttackLabelText[];
extern const char gBackDescText[];
extern const char gBackLabelText[];
extern const char gSpecialAttackDescText[];
extern const char gSpecialLabelText[];
extern const char gShootAttackDescText[];
extern const char gShootLabelText[];
extern const char gMeleeAttackDescText[];
extern const char gMeleeLabelText[];
extern const char gSlotLabelBackText30[];
extern const char gSlotLabelSpecialText29[];
extern const char gSlotLabelShootText28[];
extern const char gSlotLabelMeleeText27[];
extern const char gSlotLabelSpecialText26[];
extern const char gSlotLabelShootText25[];
extern const char gSlotLabelMeleeText24[];
extern const char gSlotLabelSpecialText23[];
extern const char gSlotLabelShootText22[];
extern const char gSlotLabelMeleeText21[];
extern const char gSlotLabelSpecialText20[];
extern const char gSlotLabelShootText19[];
extern const char gSlotLabelMeleeText18[];
extern const char gSlotLabelSpecialText17[];
extern const char gSlotLabelShootText16[];
extern const char gSlotLabelMeleeText15[];
extern const char gSlotLabelSpecialText14[];
extern const char gSlotLabelShootText13[];
extern const char gSlotLabelMeleeText12[];
extern const char gSlotLabelSpecialText11[];
extern const char gSlotLabelShootText10[];
extern const char gSlotLabelMeleeText09[];
extern const char gSlotLabelSpecialText08[];
extern const char gSlotLabelShootText07[];
extern const char gSlotLabelMeleeText06[];
extern const char gSlotLabelSpecialText05[];
extern const char gSlotLabelShootText04[];
extern const char gSlotLabelMeleeText03[];
extern const char gSlotLabelSpecialText02[];
extern const char gSlotLabelShootText01[];
extern const char gSlotLabelMeleeText00[];
extern const char gCommandOrderDescText[];
extern const char gCommandDefendDescText[];
extern const char gCommandAnnihilateDescText[];
extern const char gCommandAlertDescText[];
extern const char gCommandOrderLabelText[];
extern const char gCommandDefendLabelText[];
extern const char gCommandAnnihilateLabelText[];
extern const char gCommandAlertLabelText[];
extern const char gReubenNameText[];
extern const char gAsherMessageRecord[];

const char *gBattleHudBenchEsNames[6] = { gEsReubenNameText, gEsAsherNameText, gEsZebulunNameText, gEsReubenNameText, gCrescensNameText, 0 };

s32 gBattleHudBenchValuePrefix[12] = {
    16, 16, 16, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

s32 gBattleHudBenchValuePrefixDesc[4] = {
    (s32) gBattleHudBenchValuePrefix, 0, 0, 0,
};

s32 gBattleHudBenchModeACalls[42] = {
    (s32) gAttackLabelText, (s32) gNormalAttackDescText, 0, 0, 1, 1,
    (s32) gAnimaAwakenLabelText, (s32) gSpecialMoveDescText, 0, 0, 1, 2,
    (s32) gItemLabelText, (s32) gItemDescText, 0, 0, 1, 3,
    (s32) gChargeLabelText, (s32) gChargeDescText, 0, 0, 1, 4,
    (s32) gWeaponChangeLabelText, (s32) gWeaponChangeDescText, 0, 0, 1, 5,
    (s32) gTacticsLabelText, (s32) gTacticsDescText, 0, 0, 1, 6,
    (s32) gBattleLeaveLabelText, (s32) gBattleLeaveDescText, 0, 0, 1, 7,
};

s32 gBattleHudBenchModeBCalls[24] = {
    (s32) gMeleeLabelText, (s32) gMeleeAttackDescText, 100, 1, 10, 0,
    (s32) gShootLabelText, (s32) gShootAttackDescText, 200, 1, 11, 0,
    (s32) gSpecialLabelText, (s32) gSpecialAttackDescText, 300, 0, 12, 0,
    (s32) gBackLabelText, (s32) gBackDescText, 0, 0, 13, 0,
};

s32 gBattleHudBenchModeBLongCalls[186] = {
    (s32) gSlotLabelMeleeText00, (s32) gMeleeAttackDescText, 10, 1, 100, 0,
    (s32) gSlotLabelShootText01, (s32) gShootAttackDescText, 20, 1, 101, 0,
    (s32) gSlotLabelSpecialText02, (s32) gSpecialAttackDescText, 30, 0, 102, 0,
    (s32) gSlotLabelMeleeText03, (s32) gMeleeAttackDescText, 10, 1, 103, 0,
    (s32) gSlotLabelShootText04, (s32) gShootAttackDescText, 20, 1, 104, 0,
    (s32) gSlotLabelSpecialText05, (s32) gSpecialAttackDescText, 30, 0, 105, 0,
    (s32) gSlotLabelMeleeText06, (s32) gMeleeAttackDescText, 10, 1, 106, 0,
    (s32) gSlotLabelShootText07, (s32) gShootAttackDescText, 20, 1, 107, 0,
    (s32) gSlotLabelSpecialText08, (s32) gSpecialAttackDescText, 30, 0, 108, 0,
    (s32) gSlotLabelMeleeText09, (s32) gMeleeAttackDescText, 10, 1, 109, 0,
    (s32) gSlotLabelShootText10, (s32) gShootAttackDescText, 20, 1, 110, 0,
    (s32) gSlotLabelSpecialText11, (s32) gSpecialAttackDescText, 30, 0, 111, 0,
    (s32) gSlotLabelMeleeText12, (s32) gMeleeAttackDescText, 10, 1, 112, 0,
    (s32) gSlotLabelShootText13, (s32) gShootAttackDescText, 20, 1, 113, 0,
    (s32) gSlotLabelSpecialText14, (s32) gSpecialAttackDescText, 30, 0, 114, 0,
    (s32) gSlotLabelMeleeText15, (s32) gMeleeAttackDescText, 10, 1, 115, 0,
    (s32) gSlotLabelShootText16, (s32) gShootAttackDescText, 20, 1, 116, 0,
    (s32) gSlotLabelSpecialText17, (s32) gSpecialAttackDescText, 30, 0, 117, 0,
    (s32) gSlotLabelMeleeText18, (s32) gMeleeAttackDescText, 10, 1, 118, 0,
    (s32) gSlotLabelShootText19, (s32) gShootAttackDescText, 20, 1, 119, 0,
    (s32) gSlotLabelSpecialText20, (s32) gSpecialAttackDescText, 30, 0, 120, 0,
    (s32) gSlotLabelMeleeText21, (s32) gMeleeAttackDescText, 10, 1, 121, 0,
    (s32) gSlotLabelShootText22, (s32) gShootAttackDescText, 20, 1, 122, 0,
    (s32) gSlotLabelSpecialText23, (s32) gSpecialAttackDescText, 30, 0, 123, 0,
    (s32) gSlotLabelMeleeText24, (s32) gMeleeAttackDescText, 10, 1, 124, 0,
    (s32) gSlotLabelShootText25, (s32) gShootAttackDescText, 20, 1, 125, 0,
    (s32) gSlotLabelSpecialText26, (s32) gSpecialAttackDescText, 30, 0, 126, 0,
    (s32) gSlotLabelMeleeText27, (s32) gMeleeAttackDescText, 10, 1, 127, 0,
    (s32) gSlotLabelShootText28, (s32) gShootAttackDescText, 20, 1, 128, 0,
    (s32) gSlotLabelSpecialText29, (s32) gSpecialAttackDescText, 30, 0, 129, 0,
    (s32) gSlotLabelBackText30, (s32) gBackDescText, 0, 0, 130, 0,
};

Block72 gBattleHudBenchEntryTemplate = {
    {
        (s32) gAsherMessageRecord, (s32) gReubenNameText, (s32) gCommandAlertLabelText, (s32) gCommandAnnihilateLabelText, (s32) gCommandDefendLabelText, (s32) gCommandOrderLabelText,
        (s32) gCommandAlertDescText, (s32) gCommandAnnihilateDescText, (s32) gCommandDefendDescText, (s32) gCommandOrderDescText, 0, 0,
        0, 0, 0, 0, 0, 0,
    }
};

s32 gBattleHudBenchState = 0;
s32 gBattleHudBenchVoiceText = (s32) (gAsherMessageRecord + 8);
s32 gBattleHudBenchLayoutText = (s32) (gAsherMessageRecord + 0x50);
s32 gBattleHudBenchMenuRow = 0;
s32 gBattleHudBenchRingTable[2] = { 0x5045, 1 };

/* .bss/.sbss, autobss: the uninitialized data of this file, in address order. */
s32 gBattleHudBenchTestArmed;
static s32 sBattleHudBenchSetupComplete;
static s32 sBattleHudBenchResetWordA;
static s32 sBattleHudBenchResetWordB;
static s32 gBattleHudBenchSlotIndex;
static s32 gBattleHudBenchEsSlots[64];
static Ring440 gBattleHudBenchRing;
static s16 sBattleHudBenchRingBounds[4];
static s32 sBattleHudBenchPlaneRingParams[2];
static s32 sBattleHudBenchCrossResetWords[2];
static s32 sBattleHudBenchModeBArmWords[44];
static s32 gBattleHudBenchEntry[18];
