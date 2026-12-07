#include "common.h"
#include "main/xgl_render.h"

#include "main/xgl_2.h"
#include "main/xgl_pad.h"
#include "main/cyclicValue.h"

typedef int s32;

typedef unsigned char u8;

typedef unsigned short u16;

typedef float f32;

/* Record returned by channelTableSelectedRecordGet / channelTableDrawnRecordGet; value is the word at +4 (the value of the row). */
typedef struct EffectTestRecord
{
  u8 unk00[4];
  s32 value;
} EffectTestRecord;

/* gEffectTestTableSetView holds the address of the table set storage (gChannelTableSetStorage); the buffer at its +0x30 receives the text that sprintf formats.
 * Only the address of textBuffer is used; its size is not confirmed. */
typedef struct EffectTestTableSetView
{
  u8 unk00[0x30];
  u8 textBuffer[1];
} EffectTestTableSetView;

/* Records of 0xA0 bytes; the parameter word sits at offset 4 of each record. */
typedef struct ChannelParams
{
  const char *name;
  s32 channelSetting;
  u8 unk08[0x7C];
  s32 unk84;
  s32 unk88;
  void *unk8C;
  void *unk90;
  void *unk94;
  void *unk98;
  s32 unk9C;
} ChannelParams;

/* Three f32 slots of the scale vector at +0x80 of an actor record (the float writes of effectTestInit use the union view). */
typedef union EffectTestFloatWord
{
  f32 f;
  s32 i;
} EffectTestFloatWord;

/* An actor record of the test scene: gEffectTestCharacterActors/02 entries (characters and maps) point at one. The load results are the file words effectTestInit
 * stores from testLoadFile (+0x504 model, +0x508 texture, +0x50C skeleton, +0x514 motion, +0x530 epf); the gaps are not modelled. */
typedef struct EffectTestActorRecord
{
  u8 unk00[0x80];
  EffectTestFloatWord scale[3];
  u8 unk8C[0x504 - 0x8C];
  s32 modelFile;
  s32 textureFile;
  s32 skeletonFile;
  u8 unk510[0x514 - 0x510];
  s32 motionFile;
  u8 unk518[0x530 - 0x518];
  s32 epfFile;
} EffectTestActorRecord;

extern s32 gEffectTestBlendOpLabels[];
static s32 gEffectTestCharacterActors[6];
static s32 gEffectTestMapActors[6];
extern s32 gEffectTestBankOneSelector[];
extern s32 gEffectTestBankOneItems[];
extern s32 gEffectTestBankTwoSelector[];
extern s32 gEffectTestBankTwoItems[];
extern s32 gEffectTestMosaicMaskSelector[];
extern s32 gEffectTestMosaicMasks[];
extern s32 gEffectTestBankFourSelector[];
extern s32 gEffectTestBankFourItems[];
extern s32 gEffectTestCharacterSelector[];
extern s32 gEffectTestCharacterNames[];
extern s32 gEffectTestMapSelector[];
extern s32 gEffectTestMapNames[];
extern s32 gEffectTestFloatBankASelector[];
extern f32 gEffectTestFloatBankAValues[];
extern s32 gEffectTestFloatBankBSelector[];
extern f32 gEffectTestFloatBankBValues[];
extern PadRecord PadData[2];
extern ChannelParams gEffectTestChannelsResetA[];
extern ChannelParams gEffectTestChannelsResetB[];
extern ChannelParams gEffectTestChannelParams10[];
extern ChannelParams gEffectTestChannelsResetC[];
extern ChannelParams gEffectTestChannelsResetD[];
extern ChannelParams gEffectTestChannelsResetE[];
s32 sprintf();
EffectTestRecord *channelTableDrawnRecordGet();
s32 channelTableSelectedRecordGet();

#define effectTestSelectedRecord() ((EffectTestRecord *) channelTableSelectedRecordGet())

s32 cycleStepARange255();
s32 cycleStepBRange255();
s32 cycleStepARange512();
s32 cycleStepBRange512();
s32 xglCameraSetWindow();
s32 xglStudioSelectGetActiveCamera();
s32 fptodp(f32);
void envCameraSetFullWindow(void);
s32 XenoActorReleaseAll();
s32 slotReleaseAllPools();
extern char gEffectTestBlankText[];
extern const char gEffectTestLabelBlue[];
extern const char gEffectTestLabelGreen[];
extern const char gEffectTestLabelRed[];
extern const char gEffectTestLabelClearColour[];
extern const char gEffectTestLabelScissorEndY[];
extern const char gEffectTestLabelScissorEndX[];
extern const char gEffectTestLabelScissorStartY[];
extern const char gEffectTestLabelScissorStartX[];
extern const char gEffectTestLabelScissoring[];
extern const char gEffectTestLabelOutput[];
extern const char gEffectTestLabelReset[];
extern const char gEffectTestLabelYDirection[];
extern const char gEffectTestLabelXDirection[];
extern const char gEffectTestLabelZoomDown[];
extern const char gEffectTestLabelZoomUp[];
extern const char gEffectTestLabelZoomRight[];
extern const char gEffectTestLabelZoomLeft[];
extern const char gEffectTestLabelBlend[];
extern const char gEffectTestLabelAlpha[];
extern const char gEffectTestLabelBlurHeading[];
extern const char gEffectTestLabelBlurAmount[];
extern const char gEffectTestLabelInterval[];
extern const char gEffectTestLabelYPosition[];
extern const char gEffectTestLabelXPosition[];
extern const char gEffectTestLabelZ[];
extern const char gEffectTestLabelWaveBlur[];
extern const char gEffectTestLabelShiftWidth[];
extern const char gEffectTestLabelSplitCount[];
extern const char gEffectTestLabelSize[];
extern const char gEffectTestLabelWaveBlurSecond[];
extern const char gEffectTestLabelYSpeed[];
extern const char gEffectTestLabelXSpeed[];
extern const char gEffectTestLabelWavelength[];
extern const char gEffectTestLabelDistortion[];
extern const char gEffectTestLabelAmplitude[];
extern const char gEffectTestLabelUndulation[];
extern const char gEffectTestLabelYWavelength[];
extern const char gEffectTestLabelYAmplitude[];
extern const char gEffectTestLabelXWavelength[];
extern const char gEffectTestLabelXAmplitude[];
extern const char gEffectTestLabelUndulationSecond[];
extern const char gEffectTestLabelSpeed[];
extern const char gEffectTestLabelYSize[];
extern const char gEffectTestLabelXSize[];
extern const char gEffectTestLabelRipple[];
extern const char gEffectTestLabelRippleSecondSpecText[];
extern const char gEffectTestLabelFrontText[];
extern const char gEffectTestLabelCountText[];
extern const char gEffectTestLabelDepthOfFieldText[];
extern const char gEffectTestLabelDepthOfFieldSecondText[];
extern const char gEffectTestLabelDimColorAllText[];
extern const char gEffectTestLabelDimColorBText[];
extern const char gEffectTestLabelDimColorGText[];
extern const char gEffectTestLabelDimColorRText[];
extern const char gEffectTestLabelSpecularText[];
extern const char gEffectTestLabelBlendText[];
extern const char gEffectTestLabelAlphaText[];
extern const char gEffectTestLabelBlueText[];
extern const char gEffectTestLabelGreenText[];
extern const char gEffectTestLabelRedText[];
extern const char gEffectTestLabelQuantityText[];
extern const char gEffectTestLabelYSizeText[];
extern const char gEffectTestLabelXSizeText[];
extern const char gEffectTestLabelTypeText[];
extern const char gEffectTestLabelYPositionText[];
extern const char gEffectTestLabelXPositionText[];
extern const char gEffectTestLabelZText[];
extern const char gEffectTestLabelNoiseSpecText[];
extern const char gEffectTestLabelSquareText[];
extern const char gEffectTestLabelWholeText[];
extern const char gEffectTestLabelOccurrenceRateText[];
extern const char gEffectTestLabelWidthText[];
extern const char gEffectTestLabelNoiseTypeText[];
extern const char gEffectTestLabelNoiseSecondText[];
extern const char gEffectTestLabelVerticalShiftText[];
extern const char gEffectTestLabelHorizontalShiftText[];
extern const char gEffectTestLabelShiftRateText[];
extern const char gEffectTestLabelDistortionRateText[];
extern const char gEffectTestLabelTorusSpecText[];
extern const char gEffectTestLabelExpandText[];
extern const char gEffectTestLabelBlurText[];
extern const char gEffectTestLabelBendRateText[];
extern const char gEffectTestLabelBendText[];
extern const char gEffectTestLabelLifeText[];
extern const char gEffectTestLabelRangeText[];
extern const char gEffectTestLabelParticleCountText[];
extern const char gEffectTestLabelSpeedRangeText[];
extern const char gEffectTestLabelHeatHazeSpecText[];
extern const char gEffectTestLabelSizeText[];
extern const char gEffectTestLabelMosaicText[];
extern const char gEffectTestLabelHeight[];
extern const char gEffectTestLabelNegaPosi[];
extern const char gEffectTestLabelV[];
extern const char gEffectTestLabelS[];
extern const char gEffectTestLabelH[];
extern const char gEffectTestLabelMonochrome[];
extern const char gEffectTestLabelContrast[];
extern const char gEffectTestLabelBrightness[];
extern const char gEffectTestLabelImageCorrect[];
extern const char gEffectTestLabelBlurValue[];
extern const char gEffectTestLabelSoftFocus[];
extern const char gEffectTestLabelColumn[];
extern const char gEffectTestLabelLine[];
extern const char gEffectTestLabelCross[];
extern const char gEffectTestLabelNormal[];
extern const char gEffectTestLabelLoad[];
extern const char gEffectTestLabelEx14[];
extern const char gEffectTestLabelEx13[];
extern const char gEffectTestLabelEx12[];
extern const char gEffectTestLabelEx11[];
extern const char gEffectTestLabelEx10[];
extern const char gEffectTestLabelExNine[];
extern const char gEffectTestLabelExEight[];
extern const char gEffectTestLabelExSeven[];
extern const char gEffectTestLabelExSix[];
extern const char gEffectTestLabelExFive[];
extern const char gEffectTestLabelExFour[];
extern const char gEffectTestLabelExThree[];
extern const char gEffectTestLabelExTwo[];
extern const char gEffectTestLabelExOne[];
extern const char gEffectTestLabelExZero[];
extern const char gEffectTestLabelIndex13[];
extern const char gEffectTestLabelIndex12[];
extern const char gEffectTestLabelIndex11[];
extern const char gEffectTestLabelIndex10[];
extern const char gEffectTestLabelIndexNine[];
extern const char gEffectTestLabelIndexEight[];
extern const char gEffectTestLabelIndexSeven[];
extern const char gEffectTestLabelIndexSix[];
extern const char gEffectTestLabelIndexFive[];
extern const char gEffectTestLabelIndexFour[];
extern const char gEffectTestLabelIndexThree[];
extern const char gEffectTestLabelIndexTwo[];
extern const char gEffectTestLabelIndexOne[];
extern const char gEffectTestLabelIndexZero[];
extern const char gEffectTestLabelExperimentRoomFirst[];
extern const char gEffectTestLabelExperimentRoomSecond[];
extern const char gEffectTestLabelExperimentRoomThird[];
extern const char gEffectTestLabelExperimentRoomFourth[];
extern const char gEffectTestLaboratoryFiveText[];
extern const char gEffectTestLaboratorySixText[];
extern const char gEffectTestLaboratorySevenText[];
extern const char gEffectTestScissoringLabelText[];
extern const char gEffectTestClearColorLabelText[];
extern const char gEffectTestGridLabelText[];
extern const char gEffectTestRotationSpeedLabelText[];
extern const char gEffectTestMovementSpeedLabelText[];
extern const char gEffectTestGlowDrawingLabelText[];
extern const char gEffectTestOptionsTitleText[];
extern const char gEffectTestExitLabelText[];
extern const char gEffectTestEncounterLabelText[];
extern const char gEffectTestSpEnumerationLabelText[];
extern const char gEffectTestOptionsLabelText[];
extern const char gEffectTestMapLabelText[];
extern const char gEffectTestCharacterLabelText[];
extern const char gEffectTestLaboratorySevenLabelText[];
extern const char gEffectTestLaboratorySixLabelText[];
extern const char gEffectTestLaboratoryFiveLabelText[];
extern const char gEffectTestLaboratoryFourLabelText[];
extern const char gEffectTestLaboratoryThreeLabelText[];
extern const char gEffectTestLaboratoryTwoLabelText[];
extern const char gEffectTestLaboratoryLabelText[];
extern const char gEffectTestSoftLabelText[];
extern const char gEffectTestImageCorrectionLabelText[];
extern const char gEffectTestMonochromeLabelText[];
extern const char gEffectTestNegativePositiveLabelText[];
extern const char gEffectTestMosaicLabelText[];
extern const char gEffectTestHeatHazeLabelText[];
extern const char gEffectTestBendLabelText[];
extern const char gEffectTestTorusLabelText[];
extern const char gEffectTestNoiseSecondLabelText[];
extern const char gEffectTestNoiseLabelText[];
extern const char gEffectTestSpecularLabelText[];
extern const char gEffectTestDepthOfFieldSecondLabelText[];
extern const char gEffectTestDepthOfFieldLabelText[];
extern const char gEffectTestRippleSecondLabelText[];
extern const char gEffectTestRippleLabelText[];
extern const char gEffectTestUndulationSecondLabelText[];
extern const char gEffectTestUndulationLabelText[];
extern const char gEffectTestDistortionLabelText[];
extern const char gEffectTestWaveBlurSecondLabelText[];
extern const char gEffectTestWaveBlurLabelText[];
extern const char gEffectTestSettingsTitleText[];
extern const char gEffectTestCastNameZiggy[];
extern const char gEffectTestCastNameNephilim[];
extern const char gEffectTestCastNameZohar[];
extern const char gEffectTestCastNameRobo[];
extern const char gEffectTestCastNameKosmos[];
extern const char gEffectTestAssetNameOmg19[];
extern const char gEffectTestAssetNameMom28[];
extern const char gEffectTestAssetNameMom24[];
extern const char gEffectTestAssetNameMom14[];
extern const char gEffectTestFilePathKosmosPxy[];
extern const char gEffectTestFilePathKosmosTxy[];
extern const char gEffectTestFilePathPcr02aPxy[];
extern const char gEffectTestFilePathPcr02aTxy[];
extern const char gEffectTestFilePathPxyMobj163[];
extern const char gEffectTestFilePathTxyMobj163[];
extern const char gEffectTestFilePathPxyNephilim01[];
extern const char gEffectTestFilePathTxyNephilim01[];
extern const char gEffectTestFilePathZiggyPxy[];
extern const char gEffectTestFilePathZiggyTxy[];
extern const char gEffectTestFilePathZiggyXap[];
extern const char gEffectTestFilePathZiggyXhr[];
extern const char gEffectTestFilePathZiggyEpf[];
extern const char gEffectTestFilePathPxyE2Mom14[];
extern const char gEffectTestFilePathTxyE2Mom14[];
extern const char gEffectTestFilePathPxyE2Mom24[];
extern const char gEffectTestFilePathTxyE2Mom24[];
extern unsigned char gChannelTableSetStorage[];
extern unsigned char gEffectTestFormatInt[];

/* .sdata: the small values and texts of the screen effect test, in address order. */
XglCamera *gEffectTestCamera = 0;

s32 gEffectTestCharacterActor = 0;

s32 gEffectTestMapActor = 0;

EffectTestTableSetView *gEffectTestTableSetView = (EffectTestTableSetView *) gChannelTableSetStorage;

char gEffectTestOpLabelSub[] = "SUB";

char gEffectTestOpLabelAdd[] = "ADD";

char gEffectTestOpLabelMod[] = "MOD";

/* Writes the format argument of the drawn record into the text buffer of the table set. */
void effectTestTextFromArgTable(void) {
    unsigned char *formatString;
    s32 *formatArgTable;
    unsigned char *textBuffer;
    EffectTestRecord *drawnRecord;

    formatString = "%s";
    formatArgTable = gEffectTestBlendOpLabels;
    textBuffer = gEffectTestTableSetView->textBuffer;
    drawnRecord = channelTableDrawnRecordGet();
    sprintf(textBuffer, formatString, formatArgTable[drawnRecord->value]);
}

/* Steps the selected channel table entry down by 1 over 0..2. */
void effectTestStepDownMaxTwo(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 2);
}

/* Steps the selected channel table entry up by 1 over 0..2. */
void effectTestStepUpMaxTwo(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 2);
}

/* Writes the drawn record's value as 0xNNNNh into the text buffer of the table set. */
void effectTestTextRecordValueHex(void) {
    unsigned char *formatString;
    unsigned char *textBuffer;
    EffectTestRecord *drawnRecord;

    formatString = "0%04xh";
    textBuffer = gEffectTestTableSetView->textBuffer;
    drawnRecord = channelTableDrawnRecordGet();
    sprintf(textBuffer, formatString, drawnRecord->value);
}

/* Three colour channels (red, green, blue); the low byte of each channelSetting is the component. */
extern ChannelParams gEnvParams[];

/* Copies the red, green and blue channel settings of gEnvParams into gEnvFlags.color. */
void envFlagsCopyFromParams(void)
{
  gEnvFlags.color.red = gEnvParams[0].channelSetting;
  gEnvFlags.color.green = gEnvParams[1].channelSetting;
  gEnvFlags.color.blue = gEnvParams[2].channelSetting;
}

/* Steps cycle A over 0..255, then copies the colour channels into gEnvFlags. */
void envFlagsRefreshA(void) {
    cycleStepARange255();
    envFlagsCopyFromParams();
}

/* Steps cycle B over 0..255, then copies the colour channels into gEnvFlags. */
void envFlagsRefreshB(void) {
    cycleStepBRange255();
    envFlagsCopyFromParams();
}

/* Sets the three gEnvParams channel settings to 0x30 and copies them into gEnvFlags. */
void envParamsResetAndCopy(void)
{
  gEnvParams[0].channelSetting = 0x30;
  gEnvParams[1].channelSetting = 0x30;
  gEnvParams[2].channelSetting = 0x30;
  envFlagsCopyFromParams();
}

extern ChannelParams gEnvCameraParams[];

/* Applies the four window settings of gEnvCameraParams to the active studio camera through xglCameraSetWindow. */
void envApplyActiveCameraParams(void)
{
  ChannelParams *channelParams;
  s32 activeCamera;

  activeCamera = xglStudioSelectGetActiveCamera(0);
  channelParams = gEnvCameraParams;
  xglCameraSetWindow(activeCamera, channelParams[0].channelSetting, channelParams[1].channelSetting, channelParams[2].channelSetting, channelParams[3].channelSetting);
}

/* Steps cycle A over 0..511 for the camera, then reapplies the camera parameters. */
void envCameraRefreshA(void) {
    cycleStepARange512();
    envApplyActiveCameraParams();
}

/* Steps cycle B over 0..511 for the camera, then reapplies the camera parameters. */
void envCameraRefreshB(void) {
    cycleStepBRange512();
    envApplyActiveCameraParams();
}

/* Environment camera window: gEnvCameraParams 0..3 get the window 0, 0, 512, 448
 * and the active camera applies it. */
void envCameraSetFullWindow(void) {
    s32 windowWidth = 512;

    gEnvCameraParams[3].channelSetting = 448;
    gEnvCameraParams[2].channelSetting = windowWidth;
    gEnvCameraParams[1].channelSetting = 0;
    gEnvCameraParams[0].channelSetting = 0;
    envApplyActiveCameraParams();
}

extern ChannelParams gEffectTestChannelParams00[];
void effectTestSeedPage00(void);

/* Seeds channel table gEffectTestChannelParams00 (gEffectTestChannelEnable[0] of effectTestRequestFilters); called by effectTestChannelsInit. */
void effectTestSeedPage00(void) {
    ChannelParams *channelParams = gEffectTestChannelParams00;
    channelParams[0].channelSetting = 0x40;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp01(void) {

}

/* Steps the selected entry down by 10 while PAD_SQUARE is held, otherwise by 1, over 4..0x200. */
void effectTestStepDownAutoMinFour(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 4, 0x200);
}

/* Steps the selected entry up by 10 while PAD_SQUARE is held, otherwise by 1, over 4..0x200. */
void effectTestStepUpAutoMinFour(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 4, 0x200);
}

extern ChannelParams gEffectTestChannelParams01[];
void effectTestSeedPage01(void);

/* Seeds channel table gEffectTestChannelParams01 (gEffectTestChannelEnable[1]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage01(void) {
    ChannelParams *channelParams = gEffectTestChannelParams01;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = 4;
    channelParams[4].channelSetting = 0x40;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 1;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp02(void) {

}

/* Steps the selected entry down by 10 while PAD_SQUARE is held, otherwise by 1, over 3..0x200. */
void effectTestStepDownAutoMinThree(void)
{
  cyclicValueStepDown(channelTableSelectedRecordGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 3, 0x200);
}

/* Steps the selected entry up by 10 while PAD_SQUARE is held, otherwise by 1, over 3..0x200. */
void effectTestStepUpAutoMinThree(void)
{
  cyclicValueStepUp(channelTableSelectedRecordGet() + 4, (PadData[0].held & PAD_SQUARE) ? 0xA : 1, 3, 0x200);
}

extern ChannelParams gEffectTestChannelParams02[];
void effectTestSeedPage02(void);

/* Seeds channel table gEffectTestChannelParams02 (gEffectTestChannelEnable[2]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage02(void) {
    ChannelParams *channelParams = gEffectTestChannelParams02;

    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 512;
    channelParams[4].channelSetting = 512;
    channelParams[5].channelSetting = 42;
    channelParams[6].channelSetting = 128;
    channelParams[7].channelSetting = 128;
    channelParams[8].channelSetting = 128;
    channelParams[9].channelSetting = 64;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 1;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp03(void) {

}

extern ChannelParams gEffectTestChannelParams03[];
void effectTestSeedPage03(void);

/* Seeds channel table gEffectTestChannelParams03 (gEffectTestChannelEnable[3]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage03(void) {
    ChannelParams *channelParams = gEffectTestChannelParams03;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 7;
    channelParams[2].channelSetting = 8;
    channelParams[3].channelSetting = 8;
    channelParams[4].channelSetting = 0x40;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp04(void) {

}

extern ChannelParams gEffectTestChannelParams04[];
void effectTestSeedPage04(void);

/* Seeds channel table gEffectTestChannelParams04 (gEffectTestChannelEnable[4]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage04(void) {
    ChannelParams *channelParams = gEffectTestChannelParams04;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0x40;
    channelParams[2].channelSetting = 0x10;
    channelParams[3].channelSetting = 0x20;
    channelParams[4].channelSetting = 0x20;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp05(void) {

}

extern ChannelParams gEffectTestChannelParams05[];
void effectTestSeedPage05(void);

/* Seeds channel table gEffectTestChannelParams05 (gEffectTestChannelEnable[5]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage05(void) {
    ChannelParams *channelParams = gEffectTestChannelParams05;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0x20;
    channelParams[2].channelSetting = 0xC0;
    channelParams[3].channelSetting = 0x20;
    channelParams[4].channelSetting = 0x20;
    channelParams[5].channelSetting = 0xC0;
    channelParams[6].channelSetting = 0x20;
    channelParams[7].channelSetting = 0x80;
    channelParams[8].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp06(void) {

}

extern ChannelParams gEffectTestChannelParams06[];
void effectTestSeedPage06(void);

/* Seeds channel table gEffectTestChannelParams06 (gEffectTestChannelEnable[6]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage06(void) {
    ChannelParams *channelParams = gEffectTestChannelParams06;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0x40;
    channelParams[4].channelSetting = 0x20;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0x80;
    channelParams[7].channelSetting = 0x20;
    channelParams[8].channelSetting = 0x80;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp07(void) {

}

extern ChannelParams gEffectTestChannelParams07[];
void effectTestSeedPage07(void);

/* Seeds channel table gEffectTestChannelParams07 (gEffectTestChannelEnable[7]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage07(void) {
    ChannelParams *channelParams = gEffectTestChannelParams07;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0x40;
    channelParams[4].channelSetting = 0x10;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0x80;
    channelParams[7].channelSetting = 0x20;
    channelParams[8].channelSetting = 0x80;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp08(void) {

}

/* Sets the four settings of gEffectTestChannelsResetA to their defaults. */
void effectTestResetPageA(void)
{
  ChannelParams *channelParams = gEffectTestChannelsResetA;
  channelParams[0].channelSetting = 0xE0;
  channelParams[1].channelSetting = 3;
  channelParams[2].channelSetting = 0xC0;
  channelParams[3].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp09(void) {

}

/* Sets the three settings of gEffectTestChannelsResetB to their defaults. */
void effectTestResetPageB(void)
{
  ChannelParams *channelParams = gEffectTestChannelsResetB;
  channelParams[0].channelSetting = 0xE0;
  channelParams[1].channelSetting = 0xFF;
  channelParams[2].channelSetting = 0;
}

/* Steps cycle A over 0..255, then copies the new value into the three colour rows (channels 3..5) of the Specular page (the "Dimming colour, all" row). */
void effectTestDimAllColourA(void) {
    ChannelParams *latchChannels;
    s32 selectedSlotA;
    s32 selectedSlotB;
    s32 selectedSlotC;

    latchChannels = gEffectTestChannelParams10;
    cycleStepARange255();
    latchChannels = gEffectTestChannelParams10;
    selectedSlotA = effectTestSelectedRecord()->value;
    latchChannels[3].channelSetting = selectedSlotA;
    selectedSlotB = effectTestSelectedRecord()->value;
    latchChannels[4].channelSetting = selectedSlotB;
    selectedSlotC = effectTestSelectedRecord()->value;
    latchChannels[5].channelSetting = selectedSlotC;
}

/* Steps cycle B over 0..255, then copies the new value into the three colour rows (channels 3..5) of the Specular page (the "Dimming colour, all" row). */
void effectTestDimAllColourB(void) {
    ChannelParams *latchChannels;
    s32 selectedSlotA;
    s32 selectedSlotB;
    s32 selectedSlotC;

    latchChannels = gEffectTestChannelParams10;
    cycleStepBRange255();
    latchChannels = gEffectTestChannelParams10;
    selectedSlotA = effectTestSelectedRecord()->value;
    latchChannels[3].channelSetting = selectedSlotA;
    selectedSlotB = effectTestSelectedRecord()->value;
    latchChannels[4].channelSetting = selectedSlotB;
    selectedSlotC = effectTestSelectedRecord()->value;
    latchChannels[5].channelSetting = selectedSlotC;
}

void effectTestSeedPage10(void);

/* Seeds the channel table of the Specular page, gEffectTestChannelParams10 (gEffectTestChannelEnable[10]); called by effectTestChannelsInit. */
void effectTestSeedPage10(void) {
    ChannelParams *channelParams = gEffectTestChannelParams10;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 1;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0x80;
    channelParams[4].channelSetting = 0x80;
    channelParams[5].channelSetting = 0x80;
    channelParams[6].channelSetting = 0x80;
    channelParams[7].channelSetting = 0x80;
    channelParams[8].channelSetting = 1;
    channelParams[9].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp10(void) {

}

/* Same body as effectTestStepDownMaxTwo. */
void effectTestStepDownMaxTwoSecond(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 2);
}

/* Same body as effectTestStepUpMaxTwo. */
void effectTestStepUpMaxTwoSecond(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 2);
}

/* Formats the bank 1 offset string picked by gEffectTestBankOneSelector into the text buffer of the table set. */
void effectTestBankOneText(void) {
    sprintf(gEffectTestTableSetView->textBuffer, "%s", gEffectTestBankOneItems[gEffectTestBankOneSelector[0]]);
}

extern ChannelParams gEffectTestChannelParams11[];
void effectTestSeedPage11(void);

/* Seeds channel table gEffectTestChannelParams11 (gEffectTestChannelEnable[11]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage11(void) {
    ChannelParams *channelParams = gEffectTestChannelParams11;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[1].channelSetting = 1024;
    channelParams[2].channelSetting = 255;
    channelParams[3].channelSetting = 255;
    channelParams[4].channelSetting = 255;
    channelParams[8].channelSetting = 256;
    channelParams[9].channelSetting = 224;
    channelParams[5].channelSetting = 128;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[10].channelSetting = 128;
    channelParams[11].channelSetting = 128;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp11(void) {

}

/* Steps the selected channel table entry down by 1 over 0..1. */
void effectTestStepDownMaxOne(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 1);
}

/* Steps the selected channel table entry up by 1 over 0..1. */
void effectTestStepUpMaxOne(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 1);
}

/* Formats the bank 2 offset string picked by gEffectTestBankTwoSelector into the text buffer of the table set. */
void effectTestBankTwoText(void) {
    sprintf(gEffectTestTableSetView->textBuffer, "%s", gEffectTestBankTwoItems[gEffectTestBankTwoSelector[0]]);
}

/* Sets the seven settings of gEffectTestChannelsResetC to their defaults. */
void effectTestResetPageC(void)
{
  ChannelParams *channelParams = gEffectTestChannelsResetC;
  channelParams[0].channelSetting = 0xFFFF;
  channelParams[2].channelSetting = 0x14;
  channelParams[3].channelSetting = 5;
  channelParams[4].channelSetting = 0x80;
  channelParams[1].channelSetting = 0;
  channelParams[5].channelSetting = 0;
  channelParams[6].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp12(void) {

}

extern ChannelParams gEffectTestChannelParams13[];
void effectTestSeedPage13(void);

/* Seeds channel table gEffectTestChannelParams13 (gEffectTestChannelEnable[13]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage13(void) {
    ChannelParams *channelParams = gEffectTestChannelParams13;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 192;
    channelParams[5].channelSetting = 128;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 128;
    channelParams[9].channelSetting = 128;
    channelParams[10].channelSetting = 128;
    channelParams[12].channelSetting = 0;
    channelParams[4].channelSetting = 192;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[11].channelSetting = 128;
    channelParams[13].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp13(void) {

}

extern ChannelParams gEffectTestChannelParams14[];
void effectTestSeedPage14(void);

/* Seeds channel table gEffectTestChannelParams14 (gEffectTestChannelEnable[14]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage14(void) {
    ChannelParams *channelParams = gEffectTestChannelParams14;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 128;
    channelParams[4].channelSetting = 128;
    channelParams[7].channelSetting = 0;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[5].channelSetting = 192;
    channelParams[6].channelSetting = 128;
    channelParams[8].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp14(void) {

}

extern ChannelParams gEffectTestChannelParams15[];
void effectTestSeedPage15(void);

/* Seeds channel table gEffectTestChannelParams15 (gEffectTestChannelEnable[15]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage15(void) {
    ChannelParams *channelParams = gEffectTestChannelParams15;
    channelParams[0].channelSetting = 0;
    channelParams[4].channelSetting = 16;
    channelParams[6].channelSetting = 128;
    channelParams[10].channelSetting = 128;
    channelParams[11].channelSetting = 128;
    channelParams[12].channelSetting = 128;
    channelParams[1].channelSetting = 224;
    channelParams[2].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = -46;
    channelParams[5].channelSetting = 48;
    channelParams[7].channelSetting = 256;
    channelParams[8].channelSetting = 16;
    channelParams[9].channelSetting = 100;
    channelParams[13].channelSetting = 128;
    channelParams[14].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp15(void) {

}

/* Steps the selected channel table entry down by 1 over 0..8. */
void effectTestStepDownMaxEight(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 8);
}

/* Steps the selected channel table entry up by 1 over 0..8. */
void effectTestStepUpMaxEight(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 8);
}

/* Formats the bank 3 offset with gEffectTestFormatInt into the text buffer of the table set. */
void effectTestMosaicMaskText(void) {
    sprintf(gEffectTestTableSetView->textBuffer, gEffectTestFormatInt, gEffectTestMosaicMasks[gEffectTestMosaicMaskSelector[0]]);
}

extern ChannelParams gEffectTestChannelParams16[];
void effectTestSeedPage16(void);

/* Seeds channel table gEffectTestChannelParams16 (gEffectTestChannelEnable[16]); called by
 * effectTestChannelsInit. */
void effectTestSeedPage16(void) {
    ChannelParams *channelParams = gEffectTestChannelParams16;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[6].channelSetting = 128;
    channelParams[7].channelSetting = 128;
    channelParams[8].channelSetting = 128;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = 256;
    channelParams[4].channelSetting = 224;
    channelParams[5].channelSetting = 2;
    channelParams[9].channelSetting = 128;
    channelParams[10].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp16(void) {

}

extern ChannelParams gEffectTestChannelParams17[];
void effectTestSeedPage17(void);

/* Seeds channel table gEffectTestChannelParams17 (gEffectTestChannelEnable[17]);
 * called by effectTestChannelsInit. */
void effectTestSeedPage17(void) {
    ChannelParams *channelParams = gEffectTestChannelParams17;
    channelParams[0].channelSetting = 0xFFFF;
    channelParams[3].channelSetting = 512;
    channelParams[4].channelSetting = 448;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[5].channelSetting = 255;
    channelParams[6].channelSetting = 255;
    channelParams[7].channelSetting = 255;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp17(void) {

}

/* Clears the settings of gEffectTestChannelsResetD; entry 2 gets 0x80 instead. */
void effectTestResetPageD(void)
{
  ChannelParams *channelParams = gEffectTestChannelsResetD;
  s32 clearedSetting;
  clearedSetting = 0;
  channelParams[2].channelSetting = 0x80;
  channelParams[4].channelSetting = clearedSetting;
  do { channelParams[0].channelSetting = clearedSetting; channelParams[1].channelSetting = clearedSetting; } while (0);
  channelParams[3].channelSetting = clearedSetting;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp18(void) {

}

extern ChannelParams gEffectTestChannelParams19[];
void effectTestSeedPage19(void);

/* Seeds channel table gEffectTestChannelParams19 (gEffectTestChannelEnable[19]);
 * called by effectTestChannelsInit. */
void effectTestSeedPage19(void) {
    ChannelParams *channelParams = gEffectTestChannelParams19;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0x40;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp19(void) {

}

/* Steps the selected channel table entry down by 1 over 0..3. */
void effectTestStepDownMaxThree(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 3);
}

/* Steps the selected channel table entry up by 1 over 0..3. */
void effectTestStepUpMaxThree(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 3);
}

/* Formats the bank 4 offset string picked by gEffectTestBankFourSelector into the text buffer of the table set. */
void effectTestBankFourText(void) {
    sprintf(gEffectTestTableSetView->textBuffer, "%s", gEffectTestBankFourItems[gEffectTestBankFourSelector[0]]);
}

/* Clears the first three settings of gEffectTestChannelsResetE. */
void effectTestResetPageE(void)
{
  ChannelParams *channelParams = gEffectTestChannelsResetE;
  channelParams[0].channelSetting = 0;
  channelParams[1].channelSetting = 0;
  channelParams[2].channelSetting = 0;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp20(void) {

}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp21(void) {

}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp22(void) {

}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp23(void) {

}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp24(void) {

}

extern ChannelParams gEffectTestChannelParams23[];
extern s32 gEffectTestChannelExtra23[];
void effectTestSeedPage23(void);

/* Seeds channel table gEffectTestChannelParams23 (gEffectTestChannelEnable[23]); index 14
 * holds the table address gEffectTestChannelExtra23; called by effectTestChannelsInit. */
void effectTestSeedPage23(void) {
    ChannelParams *channelParams = gEffectTestChannelParams23;
    channelParams[30].channelSetting = 44;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[14].channelSetting = gEffectTestChannelExtra23;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp25(void) {

}

extern ChannelParams gEffectTestChannelParams24[];
extern s32 gEffectTestChannelExtra24[];
void effectTestSeedPage24(void);

/* Seeds channel table gEffectTestChannelParams24 (gEffectTestChannelEnable[24]); index 14
 * holds the address of gEffectTestChannelExtra24; called by effectTestChannelsInit. */
void effectTestSeedPage24(void) {
    ChannelParams *channelParams = gEffectTestChannelParams24;
    channelParams[30].channelSetting = 45;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[14].channelSetting = gEffectTestChannelExtra24;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp26(void) {

}

extern ChannelParams gEffectTestChannelParams25[];
extern s32 gEffectTestChannelExtra25[];
void effectTestSeedPage25(void);

/* Seeds channel table gEffectTestChannelParams25 (gEffectTestChannelEnable[25]); index 14
 * holds the address of gEffectTestChannelExtra25; called by effectTestChannelsInit. */
void effectTestSeedPage25(void) {
    ChannelParams *channelParams = gEffectTestChannelParams25;
    channelParams[30].channelSetting = 46;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[14].channelSetting = gEffectTestChannelExtra25;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp27(void) {

}

extern ChannelParams gEffectTestChannelParams26[];
extern s32 gEffectTestChannelExtra26[];
void effectTestSeedPage26(void);

/* Seeds channel table gEffectTestChannelParams26 (gEffectTestChannelEnable[26]); index 14
 * holds the address of gEffectTestChannelExtra26; called by effectTestChannelsInit. */
void effectTestSeedPage26(void) {
    ChannelParams *channelParams = gEffectTestChannelParams26;
    channelParams[14].channelSetting = gEffectTestChannelExtra26;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[30].channelSetting = 47;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp28(void) {

}

extern ChannelParams gEffectTestChannelParams27[];
extern s32 gEffectTestChannelExtra27[];
void effectTestSeedPage27(void);

/* Seeds channel table gEffectTestChannelParams27 (gEffectTestChannelEnable[27]); index 14
 * holds the address of gEffectTestChannelExtra27; called by effectTestChannelsInit. */
void effectTestSeedPage27(void) {
    ChannelParams *channelParams = gEffectTestChannelParams27;
    channelParams[14].channelSetting = gEffectTestChannelExtra27;
    channelParams[0].channelSetting = 0;
    channelParams[1].channelSetting = 0;
    channelParams[2].channelSetting = 0;
    channelParams[3].channelSetting = 0;
    channelParams[4].channelSetting = 0;
    channelParams[5].channelSetting = 0;
    channelParams[6].channelSetting = 0;
    channelParams[7].channelSetting = 0;
    channelParams[8].channelSetting = 0;
    channelParams[9].channelSetting = 0;
    channelParams[10].channelSetting = 0;
    channelParams[11].channelSetting = 0;
    channelParams[12].channelSetting = 0;
    channelParams[13].channelSetting = 0;
    channelParams[15].channelSetting = 0;
    channelParams[16].channelSetting = 0;
    channelParams[17].channelSetting = 0;
    channelParams[18].channelSetting = 0;
    channelParams[19].channelSetting = 0;
    channelParams[20].channelSetting = 0;
    channelParams[21].channelSetting = 0;
    channelParams[22].channelSetting = 0;
    channelParams[23].channelSetting = 0;
    channelParams[24].channelSetting = 0;
    channelParams[25].channelSetting = 0;
    channelParams[26].channelSetting = 0;
    channelParams[27].channelSetting = 0;
    channelParams[28].channelSetting = 0;
    channelParams[29].channelSetting = 0;
    channelParams[30].channelSetting = 48;
}

/* Empty callback; intentionally does nothing. */
void effectTestNoOp29(void) {

}

/* Steps the selected channel table entry down by 1 over 0..12. */
void effectTestStepDownMaxTwelve(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 0xC);
}

/* Steps the selected channel table entry up by 1 over 0..12. */
void effectTestStepUpMaxTwelve(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 0xC);
}

/* Debug menu texts read by no code of this file, in address order. */
/* JP: Ｂ　　　　　：
 * EN: B: */
const char gEffectTestLabelBlue[16] = "\xa3" "\xc2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｇ　　　　　：
 * EN: G: */
const char gEffectTestLabelGreen[16] = "\xa3" "\xc7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｒ　　　　　：
 * EN: R: */
const char gEffectTestLabelRed[16] = "\xa3" "\xd2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: クリアカラー
 * EN: Clear colour */
const char gEffectTestLabelClearColour[16] = "\xa5" "\xaf" "\xa5" "\xea" "\xa5" "\xa2" "\xa5" "\xab" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: Ｙ１　　　　：
 * EN: Y1: */
const char gEffectTestLabelScissorEndY[16] = "\xa3" "\xd9" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ１　　　　：
 * EN: X1: */
const char gEffectTestLabelScissorEndX[16] = "\xa3" "\xd8" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ０　　　　：
 * EN: Y0: */
const char gEffectTestLabelScissorStartY[16] = "\xa3" "\xd9" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ０　　　　：
 * EN: X0: */
const char gEffectTestLabelScissorStartX[16] = "\xa3" "\xd8" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: シザリング
 * EN: Scissoring */
const char gEffectTestLabelScissoring[16] = "\xa5" "\xb7" "\xa5" "\xb6" "\xa5" "\xea" "\xa5" "\xf3" "\xa5" "\xb0" "";

/* JP: 出力
 * EN: Output */
const char gEffectTestLabelOutput[8] = "\xbd" "\xd0" "\xce" "\xcf" "";

/* JP: リセット
 * EN: Reset */
const char gEffectTestLabelReset[16] = "\xa5" "\xea" "\xa5" "\xbb" "\xa5" "\xc3" "\xa5" "\xc8" "";

/* JP: Ｙ方向　　　：
 * EN: Y direction: */
const char gEffectTestLabelYDirection[16] = "\xa3" "\xd9" "\xca" "\xfd" "\xb8" "\xfe" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ方向　　　：
 * EN: X direction: */
const char gEffectTestLabelXDirection[16] = "\xa3" "\xd8" "\xca" "\xfd" "\xb8" "\xfe" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　↓　：
 * EN: Zoom rate down: */
const char gEffectTestLabelZoomDown[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xad" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　↑　：
 * EN: Zoom rate up: */
const char gEffectTestLabelZoomUp[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xac" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　→　：
 * EN: Zoom rate right: */
const char gEffectTestLabelZoomRight[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xaa" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 拡大率　←　：
 * EN: Zoom rate left: */
const char gEffectTestLabelZoomLeft[16] = "\xb3" "\xc8" "\xc2" "\xe7" "\xce" "\xa8" "\xa1" "\xa1" "\xa2" "\xab" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ブレンド　　：
 * EN: Blend: */
const char gEffectTestLabelBlend[16] = "\xa5" "\xd6" "\xa5" "\xec" "\xa5" "\xf3" "\xa5" "\xc9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: α　　　　　：
 * EN: Alpha: */
const char gEffectTestLabelAlpha[16] = "\xa6" "\xc1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ブラー
 * EN: Blur */
const char gEffectTestLabelBlurHeading[8] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: ブラー　　　：
 * EN: Blur: */
const char gEffectTestLabelBlurAmount[16] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 間隔　　　　：
 * EN: Interval: */
const char gEffectTestLabelInterval[16] = "\xb4" "\xd6" "\xb3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ位置　　　：
 * EN: Y position: */
const char gEffectTestLabelYPosition[16] = "\xa3" "\xd9" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ位置　　　：
 * EN: X position: */
const char gEffectTestLabelXPosition[16] = "\xa3" "\xd8" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｚ　　　　　：
 * EN: Z: */
const char gEffectTestLabelZ[16] = "\xa3" "\xda" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波状ブラー
 * EN: Wave blur */
const char gEffectTestLabelWaveBlur[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: ずらし幅　　：
 * EN: Shift width: */
const char gEffectTestLabelShiftWidth[16] = "\xa4" "\xba" "\xa4" "\xe9" "\xa4" "\xb7" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 分割数　　　：
 * EN: Split count: */
const char gEffectTestLabelSplitCount[16] = "\xca" "\xac" "\xb3" "\xe4" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: サイズ　　　：
 * EN: Size: */
const char gEffectTestLabelSize[16] = "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波状ブラー２
 * EN: Wave blur 2 */
const char gEffectTestLabelWaveBlurSecond[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa3" "\xb2" "";

/* JP: Ｙ速度　　　：
 * EN: Y speed: */
const char gEffectTestLabelYSpeed[16] = "\xa3" "\xd9" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ速度　　　：
 * EN: X speed: */
const char gEffectTestLabelXSpeed[16] = "\xa3" "\xd8" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波長　　　　：
 * EN: Wavelength: */
const char gEffectTestLabelWavelength[16] = "\xc7" "\xc8" "\xc4" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 歪曲
 * EN: Distortion */
const char gEffectTestLabelDistortion[8] = "\xcf" "\xc4" "\xb6" "\xca" "";

/* JP: 振幅　　　　：
 * EN: Amplitude: */
const char gEffectTestLabelAmplitude[16] = "\xbf" "\xb6" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり
 * EN: Undulation */
const char gEffectTestLabelUndulation[8] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "";

/* JP: Ｙ波長　　　：
 * EN: Y wavelength: */
const char gEffectTestLabelYWavelength[16] = "\xa3" "\xd9" "\xc7" "\xc8" "\xc4" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ振幅　　　：
 * EN: Y amplitude: */
const char gEffectTestLabelYAmplitude[16] = "\xa3" "\xd9" "\xbf" "\xb6" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ波長　　　：
 * EN: X wavelength: */
const char gEffectTestLabelXWavelength[16] = "\xa3" "\xd8" "\xc7" "\xc8" "\xc4" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ振幅　　　：
 * EN: X amplitude: */
const char gEffectTestLabelXAmplitude[16] = "\xa3" "\xd8" "\xbf" "\xb6" "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり２
 * EN: Undulation 2 */
const char gEffectTestLabelUndulationSecond[16] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "\xa3" "\xb2" "";

/* JP: 速度　　　　：
 * EN: Speed: */
const char gEffectTestLabelSpeed[16] = "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙサイズ　　：
 * EN: Y size: */
const char gEffectTestLabelYSize[16] = "\xa3" "\xd9" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘサイズ　　：
 * EN: X size: */
const char gEffectTestLabelXSize[16] = "\xa3" "\xd8" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波紋 (SCR指定)
 * EN: Ripple (set by the SCR script) */
const char gEffectTestLabelRipple[16] = "\xc7" "\xc8" "\xcc" "\xe6" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: 波紋２ (SCR指定)
 * EN: Ripple 2 (set by the SCR script) */
const char gEffectTestLabelRippleSecondSpecText[24] = "\xc7" "\xc8" "\xcc" "\xe6" "\xa3" "\xb2" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: フロント　　：
 * EN: Front: */
const char gEffectTestLabelFrontText[16] = "\xa5" "\xd5" "\xa5" "\xed" "\xa5" "\xf3" "\xa5" "\xc8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 回数　　　　：
 * EN: Count: */
const char gEffectTestLabelCountText[16] = "\xb2" "\xf3" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 被写界深度
 * EN: Depth of field */
const char gEffectTestLabelDepthOfFieldText[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "";

/* JP: 被写界深度２
 * EN: Depth of field 2 */
const char gEffectTestLabelDepthOfFieldSecondText[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "\xa3" "\xb2" "";

/* JP: 減光色　一括：
 * EN: Dimming colour, all: */
const char gEffectTestLabelDimColorAllText[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xb0" "\xec" "\xb3" "\xe7" "\xa1" "\xa7" "";

/* JP: 減光色　Ｂ　：
 * EN: Dimming colour B: */
const char gEffectTestLabelDimColorBText[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xa3" "\xc2" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 減光色　Ｇ　：
 * EN: Dimming colour G: */
const char gEffectTestLabelDimColorGText[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xa3" "\xc7" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 減光色　Ｒ　：
 * EN: Dimming colour R: */
const char gEffectTestLabelDimColorRText[16] = "\xb8" "\xba" "\xb8" "\xf7" "\xbf" "\xa7" "\xa1" "\xa1" "\xa3" "\xd2" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: スペキュラー
 * EN: Specular */
const char gEffectTestLabelSpecularText[16] = "\xa5" "\xb9" "\xa5" "\xda" "\xa5" "\xad" "\xa5" "\xe5" "\xa5" "\xe9" "\xa1" "\xbc" "";

/* JP: ブレンド　：
 * EN: Blend: */
const char gEffectTestLabelBlendText[16] = "\xa5" "\xd6" "\xa5" "\xec" "\xa5" "\xf3" "\xa5" "\xc9" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: α　　　　：
 * EN: Alpha: */
const char gEffectTestLabelAlphaText[16] = "\xa6" "\xc1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｂ　　　　：
 * EN: B: */
const char gEffectTestLabelBlueText[16] = "\xa3" "\xc2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｇ　　　　：
 * EN: G: */
const char gEffectTestLabelGreenText[16] = "\xa3" "\xc7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｒ　　　　：
 * EN: R: */
const char gEffectTestLabelRedText[16] = "\xa3" "\xd2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 個数　　　：
 * EN: Count: */
const char gEffectTestLabelQuantityText[16] = "\xb8" "\xc4" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙサイズ　：
 * EN: Y size: */
const char gEffectTestLabelYSizeText[16] = "\xa3" "\xd9" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘサイズ　：
 * EN: X size: */
const char gEffectTestLabelXSizeText[16] = "\xa3" "\xd8" "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: タイプ　　：
 * EN: Type: */
const char gEffectTestLabelTypeText[16] = "\xa5" "\xbf" "\xa5" "\xa4" "\xa5" "\xd7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｙ位置　　：
 * EN: Y position: */
const char gEffectTestLabelYPositionText[16] = "\xa3" "\xd9" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｘ位置　　：
 * EN: X position: */
const char gEffectTestLabelXPositionText[16] = "\xa3" "\xd8" "\xb0" "\xcc" "\xc3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｚ　　　　：
 * EN: Z: */
const char gEffectTestLabelZText[16] = "\xa3" "\xda" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ (SCR指定)
 * EN: Noise (set by the SCR script) */
const char gEffectTestLabelNoiseSpecText[24] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: 四角
 * EN: Square */
const char gEffectTestLabelSquareText[8] = "\xbb" "\xcd" "\xb3" "\xd1" "";

/* JP: 全体
 * EN: Whole */
const char gEffectTestLabelWholeText[8] = "\xc1" "\xb4" "\xc2" "\xce" "";

/* JP: 発生率（％）：
 * EN: Occurrence rate (%): */
const char gEffectTestLabelOccurrenceRateText[16] = "\xc8" "\xaf" "\xc0" "\xb8" "\xce" "\xa8" "\xa1" "\xca" "\xa1" "\xf3" "\xa1" "\xcb" "\xa1" "\xa7" "";

/* JP: 幅　　　　　：
 * EN: Width: */
const char gEffectTestLabelWidthText[16] = "\xc9" "\xfd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: タイプ　　　：
 * EN: Type: */
const char gEffectTestLabelNoiseTypeText[16] = "\xa5" "\xbf" "\xa5" "\xa4" "\xa5" "\xd7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ２
 * EN: Noise 2 */
const char gEffectTestLabelNoiseSecondText[16] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" "\xa3" "\xb2" "";

/* JP: 縦ずれ
 * EN: Vertical shift */
const char gEffectTestLabelVerticalShiftText[8] = "\xbd" "\xc4" "\xa4" "\xba" "\xa4" "\xec" "";

/* JP: 横ずれ
 * EN: Horizontal shift */
const char gEffectTestLabelHorizontalShiftText[8] = "\xb2" "\xa3" "\xa4" "\xba" "\xa4" "\xec" "";

/* JP: ずらし率　　：
 * EN: Shift rate: */
const char gEffectTestLabelShiftRateText[16] = "\xa4" "\xba" "\xa4" "\xe9" "\xa4" "\xb7" "\xce" "\xa8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 歪み率　　　：
 * EN: Distortion rate: */
const char gEffectTestLabelDistortionRateText[16] = "\xcf" "\xc4" "\xa4" "\xdf" "\xce" "\xa8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: トーラス (SCR指定)
 * EN: Torus (set by the SCR script) */
const char gEffectTestLabelTorusSpecText[24] = "\xa5" "\xc8" "\xa1" "\xbc" "\xa5" "\xe9" "\xa5" "\xb9" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: 拡張　　　：
 * EN: Expansion: */
const char gEffectTestLabelExpandText[16] = "\xb3" "\xc8" "\xc4" "\xa5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ブラー　　：
 * EN: Blur: */
const char gEffectTestLabelBlurText[16] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 屈曲率　　：
 * EN: Bend rate: */
const char gEffectTestLabelBendRateText[16] = "\xb6" "\xfe" "\xb6" "\xca" "\xce" "\xa8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 屈曲
 * EN: Bend */
const char gEffectTestLabelBendText[8] = "\xb6" "\xfe" "\xb6" "\xca" "";

/* JP: 寿命　　　　：
 * EN: Lifetime: */
const char gEffectTestLabelLifeText[16] = "\xbc" "\xf7" "\xcc" "\xbf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 範囲　　　　：
 * EN: Range: */
const char gEffectTestLabelRangeText[16] = "\xc8" "\xcf" "\xb0" "\xcf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 個数　　　　：
 * EN: Count: */
const char gEffectTestLabelParticleCountText[16] = "\xb8" "\xc4" "\xbf" "\xf4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 速度範囲　　：
 * EN: Speed range: */
const char gEffectTestLabelSpeedRangeText[16] = "\xc2" "\xae" "\xc5" "\xd9" "\xc8" "\xcf" "\xb0" "\xcf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 陽炎 (SCR指定)
 * EN: Heat haze (set by the SCR script) */
const char gEffectTestLabelHeatHazeSpecText[16] = "\xcd" "\xdb" "\xb1" "\xea" " (SCR\xbb" "\xd8" "\xc4" "\xea" ")";

/* JP: サイズ　　：
 * EN: Size: */
const char gEffectTestLabelSizeText[16] = "\xa5" "\xb5" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モザイク
 * EN: Mosaic */
const char gEffectTestLabelMosaicText[16] = "\xa5" "\xe2" "\xa5" "\xb6" "\xa5" "\xa4" "\xa5" "\xaf" "";

/* JP: 高さ　　　　：
 * EN: Height: */
const char gEffectTestLabelHeight[16] = "\xb9" "\xe2" "\xa4" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ネガポジ
 * EN: Negative/positive */
const char gEffectTestLabelNegaPosi[16] = "\xa5" "\xcd" "\xa5" "\xac" "\xa5" "\xdd" "\xa5" "\xb8" "";

/* JP: Ｖ　　　　　：
 * EN: V: */
const char gEffectTestLabelV[16] = "\xa3" "\xd6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｓ　　　　　：
 * EN: S: */
const char gEffectTestLabelS[16] = "\xa3" "\xd3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: Ｈ　　　　　：
 * EN: H: */
const char gEffectTestLabelH[16] = "\xa3" "\xc8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モノクロ
 * EN: Monochrome */
const char gEffectTestLabelMonochrome[16] = "\xa5" "\xe2" "\xa5" "\xce" "\xa5" "\xaf" "\xa5" "\xed" "";

/* JP: コントラスト：
 * EN: Contrast: */
const char gEffectTestLabelContrast[16] = "\xa5" "\xb3" "\xa5" "\xf3" "\xa5" "\xc8" "\xa5" "\xe9" "\xa5" "\xb9" "\xa5" "\xc8" "\xa1" "\xa7" "";

/* JP: 明度　　　　：
 * EN: Brightness: */
const char gEffectTestLabelBrightness[16] = "\xcc" "\xc0" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 画像補正
 * EN: Image correction */
const char gEffectTestLabelImageCorrect[16] = "\xb2" "\xe8" "\xc1" "\xfc" "\xca" "\xe4" "\xc0" "\xb5" "";

/* JP: ブラー値　　：
 * EN: Blur value: */
const char gEffectTestLabelBlurValue[16] = "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xc3" "\xcd" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ソフトフォーカス
 * EN: Soft focus */
const char gEffectTestLabelSoftFocus[24] = "\xa5" "\xbd" "\xa5" "\xd5" "\xa5" "\xc8" "\xa5" "\xd5" "\xa5" "\xa9" "\xa1" "\xbc" "\xa5" "\xab" "\xa5" "\xb9" "";

const char gEffectTestLabelColumn[8] = "Column";

const char gEffectTestLabelLine[8] = "line";

const char gEffectTestLabelCross[8] = "Cross";

const char gEffectTestLabelNormal[8] = "Normal";

/* JP: ロード
 * EN: Load */
const char gEffectTestLabelLoad[8] = "\xa5" "\xed" "\xa1" "\xbc" "\xa5" "\xc9" "";

/* JP: ＥＸ１４：
 * EN: EX14: */
const char gEffectTestLabelEx14[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb4" "\xa1" "\xa7" "";

/* JP: ＥＸ１３：
 * EN: EX13: */
const char gEffectTestLabelEx13[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb3" "\xa1" "\xa7" "";

/* JP: ＥＸ１２：
 * EN: EX12: */
const char gEffectTestLabelEx12[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb2" "\xa1" "\xa7" "";

/* JP: ＥＸ１１：
 * EN: EX11: */
const char gEffectTestLabelEx11[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb1" "\xa1" "\xa7" "";

/* JP: ＥＸ１０：
 * EN: EX10: */
const char gEffectTestLabelEx10[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa3" "\xb0" "\xa1" "\xa7" "";

/* JP: ＥＸ９　：
 * EN: EX9: */
const char gEffectTestLabelExNine[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb9" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ８　：
 * EN: EX8: */
const char gEffectTestLabelExEight[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb8" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ７　：
 * EN: EX7: */
const char gEffectTestLabelExSeven[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb7" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ６　：
 * EN: EX6: */
const char gEffectTestLabelExSix[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb6" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ５　：
 * EN: EX5: */
const char gEffectTestLabelExFive[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb5" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ４　：
 * EN: EX4: */
const char gEffectTestLabelExFour[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb4" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ３　：
 * EN: EX3: */
const char gEffectTestLabelExThree[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ２　：
 * EN: EX2: */
const char gEffectTestLabelExTwo[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ１　：
 * EN: EX1: */
const char gEffectTestLabelExOne[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ＥＸ０　：
 * EN: EX0: */
const char gEffectTestLabelExZero[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １３　　：
 * EN: 13: */
const char gEffectTestLabelIndex13[16] = "\xa3" "\xb1" "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １２　　：
 * EN: 12: */
const char gEffectTestLabelIndex12[16] = "\xa3" "\xb1" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １１　　：
 * EN: 11: */
const char gEffectTestLabelIndex11[16] = "\xa3" "\xb1" "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １０　　：
 * EN: 10: */
const char gEffectTestLabelIndex10[16] = "\xa3" "\xb1" "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ９　　　：
 * EN: 9: */
const char gEffectTestLabelIndexNine[16] = "\xa3" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ８　　　：
 * EN: 8: */
const char gEffectTestLabelIndexEight[16] = "\xa3" "\xb8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ７　　　：
 * EN: 7: */
const char gEffectTestLabelIndexSeven[16] = "\xa3" "\xb7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ６　　　：
 * EN: 6: */
const char gEffectTestLabelIndexSix[16] = "\xa3" "\xb6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ５　　　：
 * EN: 5: */
const char gEffectTestLabelIndexFive[16] = "\xa3" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ４　　　：
 * EN: 4: */
const char gEffectTestLabelIndexFour[16] = "\xa3" "\xb4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ３　　　：
 * EN: 3: */
const char gEffectTestLabelIndexThree[16] = "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ２　　　：
 * EN: 2: */
const char gEffectTestLabelIndexTwo[16] = "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: １　　　：
 * EN: 1: */
const char gEffectTestLabelIndexOne[16] = "\xa3" "\xb1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ０　　　：
 * EN: 0: */
const char gEffectTestLabelIndexZero[16] = "\xa3" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 第１実験室
 * EN: Laboratory 1 */
const char gEffectTestLabelExperimentRoomFirst[16] = "\xc2" "\xe8" "\xa3" "\xb1" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第２実験室
 * EN: Laboratory 2 */
const char gEffectTestLabelExperimentRoomSecond[16] = "\xc2" "\xe8" "\xa3" "\xb2" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第３実験室
 * EN: Laboratory 3 */
const char gEffectTestLabelExperimentRoomThird[16] = "\xc2" "\xe8" "\xa3" "\xb3" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第４実験室
 * EN: Laboratory 4 */
const char gEffectTestLabelExperimentRoomFourth[16] = "\xc2" "\xe8" "\xa3" "\xb4" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第５実験室
 * EN: Laboratory 5 */
const char gEffectTestLaboratoryFiveText[16] = "\xc2" "\xe8" "\xa3" "\xb5" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第６実験室
 * EN: Laboratory 6 */
const char gEffectTestLaboratorySixText[16] = "\xc2" "\xe8" "\xa3" "\xb6" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: 第７実験室
 * EN: Laboratory 7 */
const char gEffectTestLaboratorySevenText[16] = "\xc2" "\xe8" "\xa3" "\xb7" "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "";

/* JP: シザリング　　　
 * EN: Scissoring */
const char gEffectTestScissoringLabelText[24] = "\xa5" "\xb7" "\xa5" "\xb6" "\xa5" "\xea" "\xa5" "\xf3" "\xa5" "\xb0" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: クリアカラー　　
 * EN: Clear colour */
const char gEffectTestClearColorLabelText[24] = "\xa5" "\xaf" "\xa5" "\xea" "\xa5" "\xa2" "\xa5" "\xab" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: グリッド　　　：
 * EN: Grid: */
const char gEffectTestGridLabelText[24] = "\xa5" "\xb0" "\xa5" "\xea" "\xa5" "\xc3" "\xa5" "\xc9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 回転速度　　　：
 * EN: Rotation speed: */
const char gEffectTestRotationSpeedLabelText[24] = "\xb2" "\xf3" "\xc5" "\xbe" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 移動速度　　　：
 * EN: Movement speed: */
const char gEffectTestMovementSpeedLabelText[24] = "\xb0" "\xdc" "\xc6" "\xb0" "\xc2" "\xae" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: グロー描画　　：
 * EN: Glow drawing: */
const char gEffectTestGlowDrawingLabelText[24] = "\xa5" "\xb0" "\xa5" "\xed" "\xa1" "\xbc" "\xc9" "\xc1" "\xb2" "\xe8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: オプション
 * EN: Options */
const char gEffectTestOptionsTitleText[16] = "\xa5" "\xaa" "\xa5" "\xd7" "\xa5" "\xb7" "\xa5" "\xe7" "\xa5" "\xf3" "";

/* Formats the float picked from bank A as %.3f into the text buffer of the table set. */
void effectTestFloatBankAText(void)
{
  sprintf(gEffectTestTableSetView->textBuffer, "%.3f", fptodp(gEffectTestFloatBankAValues[gEffectTestFloatBankASelector[0]]));
}

/* Steps the selected channel table entry down by 1 over 0..9. */
void effectTestStepDownMaxNine(void) {
    cyclicValueStepDown(channelTableSelectedRecordGet() + 4, 1, 0, 9);
}

/* Steps the selected channel table entry up by 1 over 0..9. */
void effectTestStepUpMaxNine(void) {
    cyclicValueStepUp(channelTableSelectedRecordGet() + 4, 1, 0, 9);
}

/* Formats the float picked from bank B as %.3f into the text buffer of the table set. */
void effectTestFloatBankBText(void)
{
  sprintf(gEffectTestTableSetView->textBuffer, "%.3f", fptodp(gEffectTestFloatBankBValues[gEffectTestFloatBankBSelector[0]]));
}

extern ChannelParams gEffectTestSetupChannels[];

/* Sets the four setup channel settings, then resets the env parameters and the full-window camera. */
void effectTestSetupChannels(void)
{
  ChannelParams *channelParams = gEffectTestSetupChannels;
  channelParams[0].channelSetting = 1;
  channelParams[1].channelSetting = 6;
  channelParams[2].channelSetting = 4;
  channelParams[3].channelSetting = 0;
  envParamsResetAndCopy();
  envCameraSetFullWindow();
}

/* Steps the Character row down over 0..5, then stores the chosen actor (gEffectTestCharacterActors entry) in gEffectTestCharacterActor. */
void effectTestCharacterStepDown(void) {
    s32 selectedTableEnd;
    s32 chosenActor;

    selectedTableEnd = channelTableSelectedRecordGet();
    cyclicValueStepDown(selectedTableEnd + 4, 1, 0, 5);
    chosenActor = gEffectTestCharacterActors[effectTestSelectedRecord()->value];
    gEffectTestCharacterActor = chosenActor;
}

/* Steps the Character row up over 0..5, then stores the chosen actor (gEffectTestCharacterActors entry) in gEffectTestCharacterActor. */
void effectTestCharacterStepUp(void) {
    s32 selectedTableEnd;
    s32 chosenActor;

    selectedTableEnd = channelTableSelectedRecordGet();
    cyclicValueStepUp(selectedTableEnd + 4, 1, 0, 5);
    chosenActor = gEffectTestCharacterActors[effectTestSelectedRecord()->value];
    gEffectTestCharacterActor = chosenActor;
}

/* Formats the bank 5 offset string picked by gEffectTestCharacterSelector into the text buffer of the table set. */
void effectTestCharacterText(void) {
    sprintf(gEffectTestTableSetView->textBuffer, "%s", gEffectTestCharacterNames[gEffectTestCharacterSelector[0]]);
}

/* Steps the Map row down over 0..2, then stores the chosen actor (gEffectTestMapActors entry) in gEffectTestMapActor. */
void effectTestMapStepDown(void) {
    s32 selectedTableEnd;
    s32 chosenActor;

    selectedTableEnd = channelTableSelectedRecordGet();
    cyclicValueStepDown(selectedTableEnd + 4, 1, 0, 2);
    chosenActor = gEffectTestMapActors[effectTestSelectedRecord()->value];
    gEffectTestMapActor = chosenActor;
}

/* Steps the Map row up over 0..2, then stores the chosen actor (gEffectTestMapActors entry) in gEffectTestMapActor. */
void effectTestMapStepUp(void) {
    s32 selectedTableEnd;
    s32 chosenActor;

    selectedTableEnd = channelTableSelectedRecordGet();
    cyclicValueStepUp(selectedTableEnd + 4, 1, 0, 2);
    chosenActor = gEffectTestMapActors[effectTestSelectedRecord()->value];
    gEffectTestMapActor = chosenActor;
}

/* Formats the bank 6 offset string picked by gEffectTestMapSelector into the text buffer of the table set. */
void effectTestMapText(void) {
    sprintf(gEffectTestTableSetView->textBuffer, "%s", gEffectTestMapNames[gEffectTestMapSelector[0]]);
}

/* Sets the selected record's value to 1. */
void effectTestRecordSetOn(void) {
    effectTestSelectedRecord()->value = 1;
}

/* Writes the default format gEffectTestBlankText into the text buffer of the table set. */
void effectTestTextBlank(void) {
    sprintf(gEffectTestTableSetView->textBuffer, gEffectTestBlankText);
}

/* The blank text of the effect test menu, also the name of the empty channel rows. */
char gEffectTestBlankText[4] = " ";

/* JP: 円
 * EN: Circle */
char gEffectTestCircleText[] = "\xb1\xdf";

unsigned char gEffectTestFormatInt[] = "%d";

char gEffectTestOpLabelOff[] = "OFF";

extern ChannelParams gEffectTestChannelEnable[];

/* Channel setup of the effect test: clears gEffectTestChannelEnable 0..34, enables entries 29 and 30,
 * seeds every channel table through the func_002879xx/func_002882xx helpers and the reset functions, then calls
 * effectTestSetupChannels and envParamsResetAndCopy. Called by effectTestInit. */
void effectTestChannelsInit(void) {
    s32 i;

    for (i = 0; i < 35; i++) {
        gEffectTestChannelEnable[i].channelSetting = 0;
    }
    gEffectTestChannelEnable[30].channelSetting = 1;
    gEffectTestChannelEnable[34].channelSetting = 0;
    /* kept: the empty do/while orders the entry 29 store after entry 34. */
    do {
    } while (0);
    gEffectTestChannelEnable[29].channelSetting = 1;
    effectTestSetupChannels();
    envParamsResetAndCopy();
    effectTestSeedPage00();
    effectTestSeedPage01();
    effectTestSeedPage02();
    effectTestSeedPage03();
    effectTestSeedPage04();
    effectTestSeedPage05();
    effectTestSeedPage06();
    effectTestSeedPage07();
    effectTestResetPageA();
    effectTestResetPageB();
    effectTestSeedPage10();
    effectTestSeedPage11();
    effectTestResetPageC();
    effectTestSeedPage13();
    effectTestSeedPage14();
    effectTestSeedPage15();
    effectTestSeedPage16();
    effectTestSeedPage17();
    effectTestResetPageD();
    effectTestSeedPage19();
    effectTestResetPageE();
    effectTestNoOp21();
    effectTestNoOp23();
    effectTestSeedPage23();
    effectTestSeedPage24();
    effectTestSeedPage25();
    effectTestSeedPage26();
    effectTestSeedPage27();
}

void xglSetPacketBudgetMargin(f32 value);
void channelTableBegin(void *table);
void XenoActorPoolInitDefault(void);
s32 XenoActorAlloc();
s32 testLoadFile(s32 *buf, const char *name);
void xglStudioReset(void);
void setCurrentStudio(s32 studio);
void xglStudioMainCameraInit(void);
void xglRenderIoBegin();
void sefResetEffectSystem();
void slotSystemInit();
extern s32 gEffectTestChannelTable[8];

/* Start function of the screen effect test: resets the effect system, seeds the channel tables through effectTestChannelsInit,
 * loads the five character and two map actor records with testLoadFile and points gEffectTestCamera at the active camera. */
s32 effectTestInit(void) {
    s32 loadCursor[4];
    s32 loadedFile;
    f32 actorScale;
    EffectTestActorRecord *lastActorRecord;
    EffectTestActorRecord *scaledActorRecord;
    EffectTestActorRecord *actorRecord;

    sefResetEffectSystem();
    slotSystemInit();
    xglSetPacketBudgetMargin(30.0f);
    channelTableBegin(gEffectTestChannelTable);
    effectTestChannelsInit();
    loadCursor[0] = 0x00E00000;
    XenoActorPoolInitDefault();
    gEffectTestCharacterActors[0] = 0;
    gEffectTestCharacterActors[1] = XenoActorAlloc();
    gEffectTestCharacterActors[2] = XenoActorAlloc();
    gEffectTestCharacterActors[3] = XenoActorAlloc();
    gEffectTestCharacterActors[4] = XenoActorAlloc();
    gEffectTestCharacterActors[5] = XenoActorAlloc();
    gEffectTestMapActors[0] = 0;
    gEffectTestMapActors[1] = XenoActorAlloc();
    gEffectTestMapActors[2] = XenoActorAlloc();
    gEffectTestCharacterActor = gEffectTestCharacterActors[1];
    gEffectTestMapActor = gEffectTestMapActors[1];

    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathKosmosPxy);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[1];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathKosmosTxy);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[1];
    actorRecord->textureFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathPcr02aPxy);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[2];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathPcr02aTxy);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[2];
    actorRecord->textureFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathPxyMobj163);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[3];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathTxyMobj163);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[3];
    actorRecord->textureFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathPxyNephilim01);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[4];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathTxyNephilim01);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[4];
    actorRecord->textureFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathZiggyPxy);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[5];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathZiggyTxy);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[5];
    actorRecord->textureFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathZiggyXap);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[5];
    actorRecord->motionFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathZiggyXhr);
    actorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[5];
    actorRecord->skeletonFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathZiggyEpf);
    lastActorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[5];
    scaledActorRecord = (EffectTestActorRecord *) gEffectTestCharacterActors[2];
    actorScale = 0.3f;
    lastActorRecord->epfFile = loadedFile;
    scaledActorRecord->scale[0].f = actorScale;
    ((EffectTestActorRecord *) gEffectTestCharacterActors[2])->scale[1].f = actorScale;
    ((EffectTestActorRecord *) gEffectTestCharacterActors[2])->scale[2].f = actorScale;
    ((EffectTestActorRecord *) gEffectTestCharacterActors[3])->scale[0].f = actorScale;
    ((EffectTestActorRecord *) gEffectTestCharacterActors[3])->scale[1].f = actorScale;
    ((EffectTestActorRecord *) gEffectTestCharacterActors[3])->scale[2].f = actorScale;

    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathPxyE2Mom14);
    actorRecord = (EffectTestActorRecord *) gEffectTestMapActors[1];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathTxyE2Mom14);
    actorRecord = (EffectTestActorRecord *) gEffectTestMapActors[1];
    actorRecord->textureFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathPxyE2Mom24);
    actorRecord = (EffectTestActorRecord *) gEffectTestMapActors[2];
    actorRecord->modelFile = loadedFile;
    loadedFile = testLoadFile(loadCursor, gEffectTestFilePathTxyE2Mom24);
    actorRecord = (EffectTestActorRecord *) gEffectTestMapActors[2];
    actorRecord->textureFile = loadedFile;

    xglStudioReset();
    setCurrentStudio(0);
    xglStudioMainCameraInit();
    gEffectTestCamera = xglStudioSelectGetActiveCamera(0);
    xglRenderIoBegin();
    ((s32 *) gEffectTestCamera)[1] = 2;
    return 1;
}

void pxyEnableFlag8(void);
void xglRenderClearFrame(void);
void channelTableMenuUpdate(void);
void XenoActorDrawMotion(s32 value);
s32 shatterTransitionStart();
void effectTestCameraMove(void);
extern s32 gEffectTestResetFlags[8];
void effectTestRequestFilters(void);

/* Per-frame update of the screen effect test entry (handler 2 of gEffectTestMenuRows): runs the
 * filter requests, the channel table menu, the pad camera move (effectTestCameraMove) and draws the character and map actors. Returns 0 after resetting the scene
 * callback when gEffectTestResetFlags[0] is set, otherwise 1. */
s32 effectTestUpdate(void) {
    ((void (*)(s32 unused)) effectTestRequestFilters)(0);
    if (gEffectTestSetupChannels[0].channelSetting != 0) {
        pxyEnableFlag8();
    }
    xglRenderClearFrame();
    channelTableMenuUpdate();
    effectTestCameraMove();
    if (gEffectTestCharacterActor != 0) {
        XenoActorDrawMotion(gEffectTestCharacterActor);
    }
    if (gEffectTestMapActor != 0) {
        XenoActorDrawMotion(gEffectTestMapActor);
    }
    if (gEffectTestResetFlags[0] != 0) {
        shatterTransitionStart();
        return 0;
    }
    return 1;
}

/* Releases all XenoActors and slot pools, then returns 1. */
s32 effectTestReleaseActors(void) {
    XenoActorReleaseAll();
    slotReleaseAllPools();
    return 1;
}

f32 sinf(f32);
f32 cosf(f32);
double sqrt(double);

/* Pad 0 free camera of the effect test (called by effectTestUpdate): packets 4 and 5
 * turn the camera yaw and pitch of gEffectTestCamera, packets 6 and 7 walk it on the ground plane and packets 0x11 and
 * 0x13 raise or lower it. Packet offsets are as read; the stick names are proposals. */
void effectTestCameraMove(void) {
    f32 moveBankValue;
    f32 turnBankValue;
    f32 turnRate;
    f32 moveRate;
    f32 heightRate;
    f32 turnStick;
    s32 turnStickMagnitude;
    s32 pitchStickMagnitude;
    s32 walkForwardInt;
    s32 walkSideInt;
    f32 walkStick;
    f32 velocityX;
    f32 velocityZ;
    f32 walkScale;
    f32 walkSpeed;
    Vector4 *position;

    turnBankValue = gEffectTestFloatBankBValues[gEffectTestSetupChannels[2].channelSetting];
    moveBankValue = gEffectTestFloatBankAValues[gEffectTestSetupChannels[1].channelSetting];
    turnRate = turnBankValue / 127.0f;
    moveRate = moveBankValue / 127.0f;
    heightRate = moveBankValue * 0.00390625f;

    turnStick = (f32) (PadData[0].packet[4] - 0x7F);
    turnStickMagnitude = (s32) turnStick;
    turnStickMagnitude = turnStickMagnitude < 0 ? -turnStickMagnitude : turnStickMagnitude;
    if ((f32) turnStickMagnitude > 30.0f) {
        gEffectTestCamera->travel.rotation.y -= turnRate * turnStick;
    }

    turnStick = (f32) (PadData[0].packet[5] - 0x7F);
    pitchStickMagnitude = (s32) turnStick;
    pitchStickMagnitude = pitchStickMagnitude < 0 ? -pitchStickMagnitude : pitchStickMagnitude;
    if ((f32) pitchStickMagnitude > 30.0f) {
        gEffectTestCamera->travel.rotation.x -= turnRate * turnStick;
    }

    velocityX = 0.0f;
    velocityZ = 0.0f;
    walkScale = 1.0f;

    walkForwardInt = PadData[0].packet[7] - 0x7F;
    if ((f32) (walkForwardInt < 0 ? -walkForwardInt : walkForwardInt) > 30.0f) {
        walkStick = (f32) (PadData[0].packet[7] - 0x7F);
        velocityX += walkStick * sinf(gEffectTestCamera->travel.rotation.y);
        velocityZ += walkStick * cosf(gEffectTestCamera->travel.rotation.y);
    }

    walkSideInt = PadData[0].packet[6] - 0x7F;
    if ((f32) (walkSideInt < 0 ? -walkSideInt : walkSideInt) > 30.0f) {
        walkStick = (f32) (PadData[0].packet[6] - 0x7F);
        velocityX += walkStick * cosf(gEffectTestCamera->travel.rotation.y);
        velocityZ -= walkStick * sinf(gEffectTestCamera->travel.rotation.y);
    }

    walkSpeed = (f32) (sqrt((double) (velocityX * velocityX + velocityZ * velocityZ)) / 127.0);
    if (walkSpeed <= 1.0) {
        walkScale = walkSpeed;
    }

    position = &gEffectTestCamera->travel.position;
    position->x += moveRate * velocityX * walkScale;
    position->z += moveRate * velocityZ * walkScale;

    walkStick = (f32) PadData[0].packet[0x11];
    if (walkStick != 0.0f) {
        position->y += heightRate * walkStick;
    }
    walkStick = (f32) PadData[0].packet[0x13];
    if (walkStick != 0.0f) {
        position->y -= heightRate * walkStick;
    }
}

void *memset(void *destination, int value, unsigned int size);
s32 slotSetupMode0(s32 slotIndex, s32 setupValue, s32 *values);
void slotReleaseChecked(s32 slotIndex, s32 forceRelease);
extern ChannelParams gEffectTestChannelParamsA[];
extern s32 gEffectTestChannelExtraA[];
extern ChannelParams gEffectTestChannelParamsB[];
extern s32 gEffectTestChannelExtraB[];

/* Per-frame request loop of the effect test: for each of 28 channels, when its enable word in gEffectTestChannelEnable is set, gather the
 * channel's parameter words into setupArgs (some copied through to second tables) and start the slot with
 * slotSetupMode0; START on pad 0 calls the channel's no-op stub; a disabled channel releases its slot. */
/* A channel whose setting is a long value: read through its long view, which does not
 * alias the s32 argument block. */
#define CHANNEL_LONG_SETTING(table, index) (*(long *)&(table)[index].channelSetting)

/* For each filter channel block: when its gEffectTestChannelEnable flag is set, sends the setup arguments to slotSetupMode0;
 * otherwise releases the slot with slotReleaseChecked. */
void effectTestRequestFilters(void)
{
    s32 setupArgs[15];

    memset(setupArgs, 0, sizeof(setupArgs));
    if (gEffectTestChannelEnable[0].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams00[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams00[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams00[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams00[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams00[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams00[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams00[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams00[7].channelSetting;
        slotSetupMode0(204, 4, setupArgs);
    } else {
        slotReleaseChecked(4, 0);
    }
    if (gEffectTestChannelEnable[1].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams01[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams01[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams01[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams01[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams01[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams01[5].channelSetting;
        setupArgs[6] = CHANNEL_LONG_SETTING(gEffectTestChannelParams01, 6);
        slotSetupMode0(212, 12, setupArgs);
    } else {
        slotReleaseChecked(12, 0);
    }
    if (gEffectTestChannelEnable[2].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams02[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams02[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams02[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams02[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams02[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams02[5].channelSetting;
        setupArgs[6] = CHANNEL_LONG_SETTING(gEffectTestChannelParams02, 6);
        setupArgs[7] = CHANNEL_LONG_SETTING(gEffectTestChannelParams02, 7);
        setupArgs[8] = CHANNEL_LONG_SETTING(gEffectTestChannelParams02, 8);
        setupArgs[9] = CHANNEL_LONG_SETTING(gEffectTestChannelParams02, 9);
        setupArgs[10] = CHANNEL_LONG_SETTING(gEffectTestChannelParams02, 10);
        setupArgs[11] = CHANNEL_LONG_SETTING(gEffectTestChannelParams02, 11);
        slotSetupMode0(238, 38, setupArgs);
    } else {
        slotReleaseChecked(38, 0);
    }
    if (gEffectTestChannelEnable[3].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams03[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams03[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams03[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams03[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams03[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams03[5].channelSetting;
        setupArgs[6] = CHANNEL_LONG_SETTING(gEffectTestChannelParams03, 6);
        slotSetupMode0(219, 19, setupArgs);
    } else {
        slotReleaseChecked(19, 0);
    }
    if (gEffectTestChannelEnable[4].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams04[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams04[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams04[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams04[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams04[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams04[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams04[6].channelSetting;
        setupArgs[7] = CHANNEL_LONG_SETTING(gEffectTestChannelParams04, 7);
        slotSetupMode0(220, 20, setupArgs);
    } else {
        slotReleaseChecked(20, 0);
    }
    if (gEffectTestChannelEnable[5].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams05[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams05[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams05[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams05[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams05[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams05[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams05[6].channelSetting;
        setupArgs[7] = CHANNEL_LONG_SETTING(gEffectTestChannelParams05, 7);
        setupArgs[8] = CHANNEL_LONG_SETTING(gEffectTestChannelParams05, 8);
        slotSetupMode0(211, 11, setupArgs);
    } else {
        slotReleaseChecked(11, 0);
    }
    if (gEffectTestChannelEnable[6].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams06[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams06[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams06[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams06[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams06[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams06[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams06[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams06[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams06[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams06[9].channelSetting;
        setupArgs[10] = CHANNEL_LONG_SETTING(gEffectTestChannelParams06, 10);
        slotSetupMode0(217, 17, setupArgs);
    } else {
        slotReleaseChecked(17, 0);
    }
    if (gEffectTestChannelEnable[7].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams07[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams07[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams07[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams07[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams07[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams07[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams07[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams07[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams07[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams07[9].channelSetting;
        setupArgs[10] = CHANNEL_LONG_SETTING(gEffectTestChannelParams07, 10);
        slotSetupMode0(218, 18, setupArgs);
    } else {
        slotReleaseChecked(18, 0);
    }
    if (gEffectTestChannelEnable[8].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelsResetA[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelsResetA[1].channelSetting;
        setupArgs[2] = gEffectTestChannelsResetA[2].channelSetting;
        setupArgs[3] = gEffectTestChannelsResetA[3].channelSetting;
        slotSetupMode0(221, 21, setupArgs);
    } else {
        slotReleaseChecked(21, 0);
    }
    if (gEffectTestChannelEnable[9].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelsResetB[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelsResetB[1].channelSetting;
        setupArgs[2] = gEffectTestChannelsResetB[2].channelSetting;
        slotSetupMode0(237, 37, setupArgs);
    } else {
        slotReleaseChecked(37, 0);
    }
    if (gEffectTestChannelEnable[10].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams10[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams10[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams10[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams10[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams10[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams10[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams10[7].channelSetting;
        setupArgs[7] = gEffectTestChannelParams10[8].channelSetting;
        setupArgs[8] = gEffectTestChannelParams10[9].channelSetting;
        slotSetupMode0(224, 24, setupArgs);
    } else {
        slotReleaseChecked(24, 0);
    }
    if (gEffectTestChannelEnable[11].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams11[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams11[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams11[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams11[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams11[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams11[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams11[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams11[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams11[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams11[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams11[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams11[11].channelSetting;
        slotSetupMode0(222, 22, setupArgs);
    } else {
        slotReleaseChecked(22, 0);
    }
    if (gEffectTestChannelEnable[12].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelsResetC[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelsResetC[1].channelSetting;
        setupArgs[2] = gEffectTestChannelsResetC[2].channelSetting;
        setupArgs[3] = gEffectTestChannelsResetC[3].channelSetting;
        setupArgs[4] = gEffectTestChannelsResetC[4].channelSetting;
        setupArgs[5] = gEffectTestChannelsResetC[5].channelSetting;
        setupArgs[6] = gEffectTestChannelsResetC[6].channelSetting;
        slotSetupMode0(223, 23, setupArgs);
    } else {
        slotReleaseChecked(23, 0);
    }
    if (gEffectTestChannelEnable[13].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams13[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams13[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams13[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams13[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams13[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams13[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams13[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams13[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams13[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams13[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams13[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams13[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParams13[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParams13[13].channelSetting;
        slotSetupMode0(213, 13, setupArgs);
    } else {
        slotReleaseChecked(13, 0);
    }
    if (gEffectTestChannelEnable[14].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams14[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams14[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams14[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams14[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams14[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams14[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams14[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams14[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams14[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams14[9].channelSetting;
        slotSetupMode0(226, 26, setupArgs);
    } else {
        slotReleaseChecked(26, 0);
    }
    if (gEffectTestChannelEnable[15].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams15[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams15[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams15[2].channelSetting << 8;
        setupArgs[3] = gEffectTestChannelParams15[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams15[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams15[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams15[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams15[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams15[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams15[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams15[10].channelSetting | (gEffectTestChannelParams15[11].channelSetting << 8) | (gEffectTestChannelParams15[12].channelSetting << 16) | (gEffectTestChannelParams15[13].channelSetting << 24);
        setupArgs[11] = 8;
        setupArgs[14] = gEffectTestChannelParams15[14].channelSetting;
        slotSetupMode0(225, 25, setupArgs);
    } else {
        slotReleaseChecked(25, 0);
    }
    if (gEffectTestChannelEnable[16].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams16[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams16[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams16[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams16[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams16[4].channelSetting;
        setupArgs[5] = gEffectTestMosaicMasks[gEffectTestChannelParams16[5].channelSetting];
        setupArgs[6] = gEffectTestChannelParams16[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams16[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams16[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams16[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams16[10].channelSetting;
        slotSetupMode0(205, 5, setupArgs);
    } else {
        slotReleaseChecked(5, 0);
    }
    if (gEffectTestChannelEnable[17].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams17[0].channelSetting << 8;
        setupArgs[1] = gEffectTestChannelParams17[1].channelSetting + 256;
        setupArgs[2] = gEffectTestChannelParams17[2].channelSetting + 224;
        setupArgs[3] = gEffectTestChannelParams17[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams17[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams17[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams17[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams17[7].channelSetting;
        slotSetupMode0(206, 6, setupArgs);
    } else {
        slotReleaseChecked(6, 0);
    }
    if (gEffectTestChannelEnable[18].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelsResetD[0].channelSetting;
        setupArgs[1] = gEffectTestChannelsResetD[1].channelSetting;
        setupArgs[2] = gEffectTestChannelsResetD[2].channelSetting;
        setupArgs[3] = gEffectTestChannelsResetD[3].channelSetting;
        setupArgs[4] = gEffectTestChannelsResetD[4].channelSetting;
        slotSetupMode0(209, 9, setupArgs);
    } else {
        slotReleaseChecked(9, 0);
    }
    if (gEffectTestChannelEnable[19].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams19[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams19[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams19[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams19[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams19[4].channelSetting;
        setupArgs[5] = 0;
        setupArgs[6] = gEffectTestChannelParams19[5].channelSetting;
        slotSetupMode0(229, 29, setupArgs);
    } else {
        slotReleaseChecked(29, 0);
    }
    if (gEffectTestChannelEnable[20].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelsResetE[0].channelSetting;
        setupArgs[1] = gEffectTestChannelsResetE[1].channelSetting;
        setupArgs[2] = gEffectTestChannelsResetE[2].channelSetting;
        slotSetupMode0(230, 30, setupArgs);
    } else {
        slotReleaseChecked(30, 0);
    }
    if (gEffectTestChannelEnable[21].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParamsA[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParamsA[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParamsA[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParamsA[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParamsA[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParamsA[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParamsA[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParamsA[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParamsA[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParamsA[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParamsA[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParamsA[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParamsA[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParamsA[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParamsA[14].channelSetting;
        gEffectTestChannelExtraA[0] = gEffectTestChannelParamsA[15].channelSetting;
        gEffectTestChannelExtraA[1] = gEffectTestChannelParamsA[16].channelSetting;
        gEffectTestChannelExtraA[2] = gEffectTestChannelParamsA[17].channelSetting;
        gEffectTestChannelExtraA[3] = gEffectTestChannelParamsA[18].channelSetting;
        gEffectTestChannelExtraA[4] = gEffectTestChannelParamsA[19].channelSetting;
        gEffectTestChannelExtraA[5] = gEffectTestChannelParamsA[20].channelSetting;
        gEffectTestChannelExtraA[6] = gEffectTestChannelParamsA[21].channelSetting;
        gEffectTestChannelExtraA[7] = gEffectTestChannelParamsA[22].channelSetting;
        gEffectTestChannelExtraA[8] = gEffectTestChannelParamsA[23].channelSetting;
        gEffectTestChannelExtraA[9] = gEffectTestChannelParamsA[24].channelSetting;
        gEffectTestChannelExtraA[10] = gEffectTestChannelParamsA[25].channelSetting;
        gEffectTestChannelExtraA[11] = gEffectTestChannelParamsA[26].channelSetting;
        gEffectTestChannelExtraA[12] = gEffectTestChannelParamsA[27].channelSetting;
        gEffectTestChannelExtraA[13] = gEffectTestChannelParamsA[28].channelSetting;
        gEffectTestChannelExtraA[14] = gEffectTestChannelParamsA[29].channelSetting;
        slotSetupMode0(242, gEffectTestChannelParamsA[30].channelSetting, setupArgs);
    } else {
        slotReleaseChecked(42, 0);
    }
    if (gEffectTestChannelEnable[22].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParamsB[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParamsB[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParamsB[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParamsB[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParamsB[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParamsB[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParamsB[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParamsB[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParamsB[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParamsB[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParamsB[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParamsB[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParamsB[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParamsB[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParamsB[14].channelSetting;
        gEffectTestChannelExtraB[0] = gEffectTestChannelParamsB[15].channelSetting;
        gEffectTestChannelExtraB[1] = gEffectTestChannelParamsB[16].channelSetting;
        gEffectTestChannelExtraB[2] = gEffectTestChannelParamsB[17].channelSetting;
        gEffectTestChannelExtraB[3] = gEffectTestChannelParamsB[18].channelSetting;
        gEffectTestChannelExtraB[4] = gEffectTestChannelParamsB[19].channelSetting;
        gEffectTestChannelExtraB[5] = gEffectTestChannelParamsB[20].channelSetting;
        gEffectTestChannelExtraB[6] = gEffectTestChannelParamsB[21].channelSetting;
        gEffectTestChannelExtraB[7] = gEffectTestChannelParamsB[22].channelSetting;
        gEffectTestChannelExtraB[8] = gEffectTestChannelParamsB[23].channelSetting;
        gEffectTestChannelExtraB[9] = gEffectTestChannelParamsB[24].channelSetting;
        gEffectTestChannelExtraB[10] = gEffectTestChannelParamsB[25].channelSetting;
        gEffectTestChannelExtraB[11] = gEffectTestChannelParamsB[26].channelSetting;
        gEffectTestChannelExtraB[12] = gEffectTestChannelParamsB[27].channelSetting;
        gEffectTestChannelExtraB[13] = gEffectTestChannelParamsB[28].channelSetting;
        gEffectTestChannelExtraB[14] = gEffectTestChannelParamsB[29].channelSetting;
        slotSetupMode0(243, gEffectTestChannelParamsB[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            effectTestNoOp24();
        }
    } else {
        slotReleaseChecked(43, 0);
    }
    if (gEffectTestChannelEnable[23].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams23[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams23[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams23[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams23[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams23[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams23[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams23[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams23[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams23[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams23[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams23[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams23[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParams23[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParams23[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParams23[14].channelSetting;
        gEffectTestChannelExtra23[0] = gEffectTestChannelParams23[15].channelSetting;
        gEffectTestChannelExtra23[1] = gEffectTestChannelParams23[16].channelSetting;
        gEffectTestChannelExtra23[2] = gEffectTestChannelParams23[17].channelSetting;
        gEffectTestChannelExtra23[3] = gEffectTestChannelParams23[18].channelSetting;
        gEffectTestChannelExtra23[4] = gEffectTestChannelParams23[19].channelSetting;
        gEffectTestChannelExtra23[5] = gEffectTestChannelParams23[20].channelSetting;
        gEffectTestChannelExtra23[6] = gEffectTestChannelParams23[21].channelSetting;
        gEffectTestChannelExtra23[7] = gEffectTestChannelParams23[22].channelSetting;
        gEffectTestChannelExtra23[8] = gEffectTestChannelParams23[23].channelSetting;
        gEffectTestChannelExtra23[9] = gEffectTestChannelParams23[24].channelSetting;
        gEffectTestChannelExtra23[10] = gEffectTestChannelParams23[25].channelSetting;
        gEffectTestChannelExtra23[11] = gEffectTestChannelParams23[26].channelSetting;
        gEffectTestChannelExtra23[12] = gEffectTestChannelParams23[27].channelSetting;
        gEffectTestChannelExtra23[13] = gEffectTestChannelParams23[28].channelSetting;
        gEffectTestChannelExtra23[14] = gEffectTestChannelParams23[29].channelSetting;
        slotSetupMode0(244, gEffectTestChannelParams23[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            effectTestNoOp25();
        }
    } else {
        slotReleaseChecked(44, 0);
    }
    if (gEffectTestChannelEnable[24].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams24[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams24[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams24[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams24[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams24[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams24[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams24[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams24[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams24[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams24[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams24[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams24[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParams24[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParams24[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParams24[14].channelSetting;
        gEffectTestChannelExtra24[0] = gEffectTestChannelParams24[15].channelSetting;
        gEffectTestChannelExtra24[1] = gEffectTestChannelParams24[16].channelSetting;
        gEffectTestChannelExtra24[2] = gEffectTestChannelParams24[17].channelSetting;
        gEffectTestChannelExtra24[3] = gEffectTestChannelParams24[18].channelSetting;
        gEffectTestChannelExtra24[4] = gEffectTestChannelParams24[19].channelSetting;
        gEffectTestChannelExtra24[5] = gEffectTestChannelParams24[20].channelSetting;
        gEffectTestChannelExtra24[6] = gEffectTestChannelParams24[21].channelSetting;
        gEffectTestChannelExtra24[7] = gEffectTestChannelParams24[22].channelSetting;
        gEffectTestChannelExtra24[8] = gEffectTestChannelParams24[23].channelSetting;
        gEffectTestChannelExtra24[9] = gEffectTestChannelParams24[24].channelSetting;
        gEffectTestChannelExtra24[10] = gEffectTestChannelParams24[25].channelSetting;
        gEffectTestChannelExtra24[11] = gEffectTestChannelParams24[26].channelSetting;
        gEffectTestChannelExtra24[12] = gEffectTestChannelParams24[27].channelSetting;
        gEffectTestChannelExtra24[13] = gEffectTestChannelParams24[28].channelSetting;
        gEffectTestChannelExtra24[14] = gEffectTestChannelParams24[29].channelSetting;
        slotSetupMode0(245, gEffectTestChannelParams24[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            effectTestNoOp26();
        }
    } else {
        slotReleaseChecked(45, 0);
    }
    if (gEffectTestChannelEnable[25].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams25[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams25[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams25[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams25[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams25[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams25[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams25[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams25[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams25[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams25[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams25[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams25[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParams25[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParams25[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParams25[14].channelSetting;
        gEffectTestChannelExtra25[0] = gEffectTestChannelParams25[15].channelSetting;
        gEffectTestChannelExtra25[1] = gEffectTestChannelParams25[16].channelSetting;
        gEffectTestChannelExtra25[2] = gEffectTestChannelParams25[17].channelSetting;
        gEffectTestChannelExtra25[3] = gEffectTestChannelParams25[18].channelSetting;
        gEffectTestChannelExtra25[4] = gEffectTestChannelParams25[19].channelSetting;
        gEffectTestChannelExtra25[5] = gEffectTestChannelParams25[20].channelSetting;
        gEffectTestChannelExtra25[6] = gEffectTestChannelParams25[21].channelSetting;
        gEffectTestChannelExtra25[7] = gEffectTestChannelParams25[22].channelSetting;
        gEffectTestChannelExtra25[8] = gEffectTestChannelParams25[23].channelSetting;
        gEffectTestChannelExtra25[9] = gEffectTestChannelParams25[24].channelSetting;
        gEffectTestChannelExtra25[10] = gEffectTestChannelParams25[25].channelSetting;
        gEffectTestChannelExtra25[11] = gEffectTestChannelParams25[26].channelSetting;
        gEffectTestChannelExtra25[12] = gEffectTestChannelParams25[27].channelSetting;
        gEffectTestChannelExtra25[13] = gEffectTestChannelParams25[28].channelSetting;
        gEffectTestChannelExtra25[14] = gEffectTestChannelParams25[29].channelSetting;
        slotSetupMode0(246, gEffectTestChannelParams25[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            effectTestNoOp27();
        }
    } else {
        slotReleaseChecked(46, 0);
    }
    if (gEffectTestChannelEnable[26].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams26[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams26[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams26[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams26[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams26[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams26[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams26[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams26[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams26[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams26[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams26[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams26[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParams26[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParams26[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParams26[14].channelSetting;
        gEffectTestChannelExtra26[0] = gEffectTestChannelParams26[15].channelSetting;
        gEffectTestChannelExtra26[1] = gEffectTestChannelParams26[16].channelSetting;
        gEffectTestChannelExtra26[2] = gEffectTestChannelParams26[17].channelSetting;
        gEffectTestChannelExtra26[3] = gEffectTestChannelParams26[18].channelSetting;
        gEffectTestChannelExtra26[4] = gEffectTestChannelParams26[19].channelSetting;
        gEffectTestChannelExtra26[5] = gEffectTestChannelParams26[20].channelSetting;
        gEffectTestChannelExtra26[6] = gEffectTestChannelParams26[21].channelSetting;
        gEffectTestChannelExtra26[7] = gEffectTestChannelParams26[22].channelSetting;
        gEffectTestChannelExtra26[8] = gEffectTestChannelParams26[23].channelSetting;
        gEffectTestChannelExtra26[9] = gEffectTestChannelParams26[24].channelSetting;
        gEffectTestChannelExtra26[10] = gEffectTestChannelParams26[25].channelSetting;
        gEffectTestChannelExtra26[11] = gEffectTestChannelParams26[26].channelSetting;
        gEffectTestChannelExtra26[12] = gEffectTestChannelParams26[27].channelSetting;
        gEffectTestChannelExtra26[13] = gEffectTestChannelParams26[28].channelSetting;
        gEffectTestChannelExtra26[14] = gEffectTestChannelParams26[29].channelSetting;
        slotSetupMode0(247, gEffectTestChannelParams26[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            effectTestNoOp28();
        }
    } else {
        slotReleaseChecked(47, 0);
    }
    if (gEffectTestChannelEnable[27].channelSetting != 0) {
        setupArgs[0] = gEffectTestChannelParams27[0].channelSetting;
        setupArgs[1] = gEffectTestChannelParams27[1].channelSetting;
        setupArgs[2] = gEffectTestChannelParams27[2].channelSetting;
        setupArgs[3] = gEffectTestChannelParams27[3].channelSetting;
        setupArgs[4] = gEffectTestChannelParams27[4].channelSetting;
        setupArgs[5] = gEffectTestChannelParams27[5].channelSetting;
        setupArgs[6] = gEffectTestChannelParams27[6].channelSetting;
        setupArgs[7] = gEffectTestChannelParams27[7].channelSetting;
        setupArgs[8] = gEffectTestChannelParams27[8].channelSetting;
        setupArgs[9] = gEffectTestChannelParams27[9].channelSetting;
        setupArgs[10] = gEffectTestChannelParams27[10].channelSetting;
        setupArgs[11] = gEffectTestChannelParams27[11].channelSetting;
        setupArgs[12] = gEffectTestChannelParams27[12].channelSetting;
        setupArgs[13] = gEffectTestChannelParams27[13].channelSetting;
        setupArgs[14] = gEffectTestChannelParams27[14].channelSetting;
        gEffectTestChannelExtra27[0] = gEffectTestChannelParams27[15].channelSetting;
        gEffectTestChannelExtra27[1] = gEffectTestChannelParams27[16].channelSetting;
        gEffectTestChannelExtra27[2] = gEffectTestChannelParams27[17].channelSetting;
        gEffectTestChannelExtra27[3] = gEffectTestChannelParams27[18].channelSetting;
        gEffectTestChannelExtra27[4] = gEffectTestChannelParams27[19].channelSetting;
        gEffectTestChannelExtra27[5] = gEffectTestChannelParams27[20].channelSetting;
        gEffectTestChannelExtra27[6] = gEffectTestChannelParams27[21].channelSetting;
        gEffectTestChannelExtra27[7] = gEffectTestChannelParams27[22].channelSetting;
        gEffectTestChannelExtra27[8] = gEffectTestChannelParams27[23].channelSetting;
        gEffectTestChannelExtra27[9] = gEffectTestChannelParams27[24].channelSetting;
        gEffectTestChannelExtra27[10] = gEffectTestChannelParams27[25].channelSetting;
        gEffectTestChannelExtra27[11] = gEffectTestChannelParams27[26].channelSetting;
        gEffectTestChannelExtra27[12] = gEffectTestChannelParams27[27].channelSetting;
        gEffectTestChannelExtra27[13] = gEffectTestChannelParams27[28].channelSetting;
        gEffectTestChannelExtra27[14] = gEffectTestChannelParams27[29].channelSetting;
        slotSetupMode0(248, gEffectTestChannelParams27[30].channelSetting, setupArgs);
        if (PadData[0].pressed & PAD_START) {
            effectTestNoOp29();
        }
    } else {
        slotReleaseChecked(48, 0);
    }
}

s32 cycleStepARange100();
s32 cycleStepARange128();
s32 cycleStepARange360();
s32 cycleStepARange448();
s32 cycleStepARange65535();
s32 cycleStepASymRange128();
s32 cycleStepASymRange256();
s32 cycleStepASymRange4095();
s32 cycleStepASymRange512();
s32 cycleStepBRange100();
s32 cycleStepBRange128();
s32 cycleStepBRange360();
s32 cycleStepBRange448();
s32 cycleStepBRange65535();
s32 cycleStepBSymRange128();
s32 cycleStepBSymRange256();
s32 cycleStepBSymRange4095();
s32 cycleStepBSymRange512();
s32 channelTableEnterChild();
s32 channelTableToggleTerminator();
s32 slotHookNoop();
s32 debugMenuNoopHead();
s32 debugMenuNoopTail();
extern char gEffectTestOpLabelSub[];
extern char gEffectTestOpLabelAdd[];
extern char gEffectTestOpLabelMod[];
extern char gEffectTestCircleText[];
extern char gEffectTestOpLabelOff[];

s32 gEffectTestBlendOpLabels[4] = {
    gEffectTestOpLabelMod, gEffectTestOpLabelAdd, gEffectTestOpLabelSub, 0
};

ChannelParams gEnvParams[4] = {
    { gEffectTestLabelRed, 0, { 0 }, 0, 1, 0, 0, envFlagsRefreshA, envFlagsRefreshB, 0 },
    { gEffectTestLabelGreen, 0, { 0 }, 0, 1, 0, 0, envFlagsRefreshA, envFlagsRefreshB, 0 },
    { gEffectTestLabelBlue, 0, { 0 }, 0, 1, 0, 0, envFlagsRefreshA, envFlagsRefreshB, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEnvChannelTable[8] = {
    gEffectTestLabelClearColour, gEnvParams, 0, 0, 0, 0, 0, 0
};

ChannelParams gEnvCameraParams[5] = {
    { gEffectTestLabelScissorStartX, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { gEffectTestLabelScissorStartY, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { gEffectTestLabelScissorEndX, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { gEffectTestLabelScissorEndY, 0, { 0 }, 0, 1, 0, 0, envCameraRefreshA, envCameraRefreshB, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEnvCameraChannelTable[8] = {
    gEffectTestLabelScissoring, gEnvCameraParams, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams00[12] = {
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelZoomLeft, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelZoomRight, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelZoomUp, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelZoomDown, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelXDirection, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYDirection, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage00, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp01, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable00[8] = {
    gEffectTestLabelBlurHeading, gEffectTestChannelParams00, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams01[11] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelInterval, 0, { 0 }, 0, 1, 0, 0, effectTestStepDownAutoMinFour, effectTestStepUpAutoMinFour, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage01, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp02, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable01[8] = {
    gEffectTestLabelWaveBlur, gEffectTestChannelParams01, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams02[16] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelSize, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelSplitCount, 0, { 0 }, 0, 1, 0, 0, effectTestStepDownAutoMinThree, effectTestStepUpAutoMinThree, 0 },
    { gEffectTestLabelShiftWidth, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelRed, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelGreen, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlue, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage02, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp03, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable02[8] = {
    gEffectTestLabelWaveBlurSecond, gEffectTestChannelParams02, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams03[11] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelWavelength, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelXSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage03, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp04, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable03[8] = {
    gEffectTestLabelDistortion, gEffectTestChannelParams03, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams04[12] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelWavelength, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelAmplitude, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelXSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage04, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp05, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable04[8] = {
    gEffectTestLabelUndulation, gEffectTestChannelParams04, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams05[13] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXAmplitude, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelXWavelength, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelXSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYAmplitude, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelYWavelength, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelYSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage05, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp06, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable05[8] = {
    gEffectTestLabelUndulationSecond, gEffectTestChannelParams05, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams06[15] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelWavelength, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelAmplitude, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelXSize, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYSize, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage06, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp07, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable06[8] = {
    gEffectTestLabelRipple, gEffectTestChannelParams06, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams07[15] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelWavelength, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelAmplitude, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelXSize, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYSize, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelSpeed, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage07, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp08, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable07[8] = {
    gEffectTestLabelRippleSecondSpecText, gEffectTestChannelParams07, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelsResetA[8] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelCountText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelFrontText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestResetPageA, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp09, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelResetATable[8] = {
    gEffectTestLabelDepthOfFieldText, gEffectTestChannelsResetA, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelsResetB[6] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelFrontText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestResetPageB, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelResetBTable[8] = {
    gEffectTestLabelDepthOfFieldSecondText, gEffectTestChannelsResetB, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams10[14] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelCountText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelFrontText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestLabelDimColorRText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelDimColorGText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelDimColorBText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelDimColorAllText, 0, { 0 }, 0, 1, 0, 0, effectTestDimAllColourA, effectTestDimAllColourB, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage10, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp10, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable10[8] = {
    gEffectTestLabelSpecularText, gEffectTestChannelParams10, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams11[16] = {
    { gEffectTestLabelZText, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPositionText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelYPositionText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { gEffectTestLabelTypeText, 0, { 0 }, 1, 1, effectTestBankOneText, 0, effectTestStepDownMaxTwoSecond, effectTestStepUpMaxTwoSecond, 0 },
    { gEffectTestLabelXSizeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelYSizeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { gEffectTestLabelQuantityText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelRedText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelGreenText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlueText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlphaText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlendText, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage11, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp11, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable11[8] = {
    gEffectTestLabelNoiseSpecText, gEffectTestChannelParams11, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestBankOneItems[4] = {
    gEffectTestLabelWholeText, gEffectTestLabelSquareText, gEffectTestCircleText, 0
};

ChannelParams gEffectTestChannelsResetC[11] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelNoiseTypeText, 0, { 0 }, 4, 1, effectTestBankTwoText, 0, effectTestStepDownMaxOne, effectTestStepUpMaxOne, 0 },
    { gEffectTestLabelWidthText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelOccurrenceRateText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange100, cycleStepBRange100, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestResetPageC, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp12, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelResetCTable[8] = {
    gEffectTestLabelNoiseSecondText, gEffectTestChannelsResetC, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestBankTwoItems[2] = {
    gEffectTestLabelHorizontalShiftText, gEffectTestLabelVerticalShiftText
};

ChannelParams gEffectTestChannelParams13[18] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange512, cycleStepBSymRange512, 0 },
    { gEffectTestLabelXSize, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelYSize, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { gEffectTestLabelWidthText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelDistortionRateText, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelShiftRateText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelRed, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelGreen, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlue, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage13, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp13, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable13[8] = {
    gEffectTestLabelTorusSpecText, gEffectTestChannelParams13, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams14[14] = {
    { gEffectTestLabelZText, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPositionText, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYPositionText, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelXSizeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelYSizeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { gEffectTestLabelBendRateText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlphaText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlendText, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestLabelBlurText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestLabelExpandText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage14, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp14, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable14[8] = {
    gEffectTestLabelBendText, gEffectTestChannelParams14, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams15[19] = {
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelYDirection, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelSpeedRangeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelSize, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelParticleCountText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange128, cycleStepBRange128, 0 },
    { gEffectTestLabelRangeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelDistortionRateText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelLifeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange128, cycleStepBRange128, 0 },
    { gEffectTestLabelRed, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelGreen, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlue, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage15, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp15, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable15[8] = {
    gEffectTestLabelHeatHazeSpecText, gEffectTestChannelParams15, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams16[15] = {
    { gEffectTestLabelZText, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPositionText, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYPositionText, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelXSizeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelYSizeText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { gEffectTestLabelSizeText, 0, { 0 }, 0, 1, effectTestMosaicMaskText, 0, effectTestStepDownMaxEight, effectTestStepUpMaxEight, 0 },
    { gEffectTestLabelRedText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelGreenText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlueText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlphaText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlendText, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage16, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp16, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable16[8] = {
    gEffectTestLabelMosaicText, gEffectTestChannelParams16, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestMosaicMasks[10] = {
    1, 3, 7, 15, 31, 63, 127, 255,
    511, 0
};

ChannelParams gEffectTestChannelParams17[12] = {
    { gEffectTestLabelZ, 0, { 0 }, 1, 1, effectTestTextRecordValueHex, 0, cycleStepARange65535, cycleStepBRange65535, 0 },
    { gEffectTestLabelXPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelYPosition, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange256, cycleStepBSymRange256, 0 },
    { gEffectTestLabelWidthText, 0, { 0 }, 0, 1, 0, 0, cycleStepARange512, cycleStepBRange512, 0 },
    { gEffectTestLabelHeight, 0, { 0 }, 0, 1, 0, 0, cycleStepARange448, cycleStepBRange448, 0 },
    { gEffectTestLabelRed, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelGreen, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlue, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage17, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp17, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable17[8] = {
    gEffectTestLabelNegaPosi, gEffectTestChannelParams17, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelsResetD[9] = {
    { gEffectTestLabelH, 0, { 0 }, 0, 1, 0, 0, cycleStepARange360, cycleStepBRange360, 0 },
    { gEffectTestLabelS, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelV, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelBlend, 0, { 0 }, 0, 1, effectTestTextFromArgTable, 0, effectTestStepDownMaxTwo, effectTestStepUpMaxTwo, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestResetPageD, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp18, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelResetDTable[8] = {
    gEffectTestLabelMonochrome, gEffectTestChannelsResetD, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams19[9] = {
    { gEffectTestLabelBrightness, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange128, cycleStepBSymRange128, 0 },
    { gEffectTestLabelContrast, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange128, cycleStepBSymRange128, 0 },
    { gEffectTestLabelH, 0, { 0 }, 0, 1, 0, 0, cycleStepARange360, cycleStepBRange360, 0 },
    { gEffectTestLabelS, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelV, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange128, cycleStepBSymRange128, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage19, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp19, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable19[8] = {
    gEffectTestLabelImageCorrect, gEffectTestChannelParams19, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelsResetE[7] = {
    { gEffectTestLabelAlpha, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelNoiseTypeText, 0, { 0 }, 4, 1, effectTestBankFourText, 0, effectTestStepDownMaxThree, effectTestStepUpMaxThree, 0 },
    { gEffectTestLabelBlurValue, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestResetPageE, 0, 0, 0 },
    { gEffectTestLabelOutput, 0, { 0 }, 5, 1, 0, effectTestNoOp20, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelResetETable[8] = {
    gEffectTestLabelSoftFocus, gEffectTestChannelsResetE, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestBankFourItems[4] = {
    gEffectTestLabelNormal, gEffectTestLabelCross, gEffectTestLabelLine, gEffectTestLabelColumn
};

ChannelParams gEffectTestChannelParamsA[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepARange255, cycleStepBRange255, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp22, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestNoOp21, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTableA[8] = {
    gEffectTestLabelExperimentRoomFirst, gEffectTestChannelParamsA, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtraA[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParamsB[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp24, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestNoOp23, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetMainEntry[8] = {
    gEffectTestLabelExperimentRoomSecond, gEffectTestChannelParamsB, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtraB[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams23[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp25, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage23, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetTwentyThreeEntry[8] = {
    gEffectTestLabelExperimentRoomThird, gEffectTestChannelParams23, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtra23[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams24[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp26, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage24, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetTwentyFourEntry[8] = {
    gEffectTestLabelExperimentRoomFourth, gEffectTestChannelParams24, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtra24[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams25[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp27, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage25, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetTwentyFiveEntry[8] = {
    gEffectTestLaboratoryFiveText, gEffectTestChannelParams25, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtra25[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams26[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp28, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage26, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetTwentySixEntry[8] = {
    gEffectTestLaboratorySixText, gEffectTestChannelParams26, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtra26[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestChannelParams27[34] = {
    { gEffectTestLabelIndexZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndexNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelIndex13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelExZero, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExOne, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExTwo, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExThree, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFour, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExFive, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSix, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExSeven, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExEight, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelExNine, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx10, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx11, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx12, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx13, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestLabelEx14, 0, { 0 }, 0, 1, 0, 0, cycleStepASymRange4095, cycleStepBSymRange4095, 0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelLoad, 0, { 0 }, 5, 1, 0, effectTestNoOp29, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSeedPage27, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetTwentySevenEntry[8] = {
    gEffectTestLaboratorySevenText, gEffectTestChannelParams27, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestChannelExtra27[16] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

ChannelParams gEffectTestSetupChannels[9] = {
    { gEffectTestGlowDrawingLabelText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestMovementSpeedLabelText, 0, { 0 }, 0, 1, effectTestFloatBankAText, 0, effectTestStepDownMaxTwelve, effectTestStepUpMaxTwelve, 0 },
    { gEffectTestRotationSpeedLabelText, 0, { 0 }, 0, 1, effectTestFloatBankBText, 0, effectTestStepDownMaxNine, effectTestStepUpMaxNine, 0 },
    { gEffectTestGridLabelText, 0, { 0 }, 3, 1, 0, 0, channelTableToggleTerminator, channelTableToggleTerminator, 0 },
    { gEffectTestClearColorLabelText, 0, { 0 }, 5, 1, 0, channelTableEnterChild, 0, 0, 0x3EC660 },
    { gEffectTestScissoringLabelText, 0, { 0 }, 5, 1, 0, channelTableEnterChild, 0, 0, 0x3EC9A0 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestLabelReset, 0, { 0 }, 5, 1, 0, effectTestSetupChannels, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelSetSetupEntry[8] = {
    gEffectTestOptionsTitleText, gEffectTestSetupChannels, 0, 0, 0, 0, 0, 0
};

f32 gEffectTestFloatBankAValues[14] = {
    0.00100000005f, 0.00200000009f, 0.00499999989f, 0.00999999978f, 0.0199999996f, 0.0500000007f, 0.100000001f, 0.200000003f,
    0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 0.0f
};

f32 gEffectTestFloatBankBValues[12] = {
    0.00100000005f, 0.00200000009f, 0.00499999989f, 0.00999999978f, 0.0199999996f, 0.0500000007f, 0.100000001f, 0.200000003f,
    0.5f, 1.0f, 0.0f, 0.0f
};

ChannelParams gEffectTestChannelEnable[36] = {
    { gEffectTestLabelBlurAmount, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3ED140 },
    { gEffectTestWaveBlurLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3ED840 },
    { gEffectTestWaveBlurSecondLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EE260 },
    { gEffectTestDistortionLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EE960 },
    { gEffectTestUndulationLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EF100 },
    { gEffectTestUndulationSecondLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3EF940 },
    { gEffectTestRippleLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F02C0 },
    { gEffectTestRippleSecondLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F0C40 },
    { gEffectTestDepthOfFieldLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F1160 },
    { gEffectTestDepthOfFieldSecondLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F1540 },
    { gEffectTestSpecularLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F1E20 },
    { gEffectTestNoiseLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F2840 },
    { gEffectTestNoiseSecondLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F2F50 },
    { gEffectTestTorusLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F3AB8 },
    { gEffectTestBendLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F4398 },
    { gEffectTestHeatHazeLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F4F98 },
    { gEffectTestMosaicLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F5918 },
    { gEffectTestNegativePositiveLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F60E0 },
    { gEffectTestMonochromeLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F66A0 },
    { gEffectTestImageCorrectionLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F6C60 },
    { gEffectTestSoftLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F70E0 },
    { gEffectTestLaboratoryLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F8650 },
    { gEffectTestLaboratoryTwoLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3F9BF0 },
    { gEffectTestLaboratoryThreeLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FB190 },
    { gEffectTestLaboratoryFourLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FC730 },
    { gEffectTestLaboratoryFiveLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FDCD0 },
    { gEffectTestLaboratorySixLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x3FF270 },
    { gEffectTestLaboratorySevenLabelText, 0, { 0 }, 3, 1, 0, channelTableEnterChild, channelTableToggleTerminator, channelTableToggleTerminator, 0x400810 },
    { gEffectTestBlankText, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 },
    { gEffectTestCharacterLabelText, 0, { 0 }, 0, 1, effectTestCharacterText, 0, effectTestCharacterStepDown, effectTestCharacterStepUp, 0 },
    { gEffectTestMapLabelText, 0, { 0 }, 0, 1, effectTestMapText, 0, effectTestMapStepDown, effectTestMapStepUp, 0 },
    { gEffectTestOptionsLabelText, 0, { 0 }, 5, 1, 0, channelTableEnterChild, 0, 0, 0x400E10 },
    { gEffectTestSpEnumerationLabelText, 0, { 0 }, 5, 1, 0, slotHookNoop, 0, 0, 0 },
    { gEffectTestEncounterLabelText, 0, { 0 }, 5, 1, 0, shatterTransitionStart, 0, 0, 0 },
    { gEffectTestExitLabelText, 0, { 0 }, 3, 1, effectTestTextBlank, effectTestRecordSetOn, 0, 0, 0 },
    { 0, 0, { 0 }, 5, 0, 0, 0, 0, 0, 0 }
};

s32 gEffectTestChannelTable[8] = {
    gEffectTestSettingsTitleText, gEffectTestChannelEnable, 0, 0, 0, 0, 0, 0
};

s32 gEffectTestCharacterNames[6] = {
    gEffectTestOpLabelOff, gEffectTestCastNameKosmos, gEffectTestCastNameRobo, gEffectTestCastNameZohar, gEffectTestCastNameNephilim, gEffectTestCastNameZiggy
};

s32 gEffectTestMapNames[20] = {
    gEffectTestOpLabelOff, gEffectTestAssetNameMom14, gEffectTestAssetNameMom24, gEffectTestAssetNameMom28, gEffectTestAssetNameOmg19, 0, 0, 0x53D358,
    0, 0, debugMenuNoopHead, debugMenuNoopTail, 0, 0x53D368, 0, 0,
    debugMenuNoopHead, 0, 0, 0
};

/* Not part of the effect test: these limits belong to the HUD of hudPanels.c; they sit here only because of the data address order. */
s32 gHudOffsetLimits[8] = {
    18, 0, 21, 19, 21, 44, 21, 69
};

/* Menu texts and host file paths after the float format, in address order (effectTestInit reads the file paths). */
/* JP: ＥＸＩＴ　　　
 * EN: EXIT */
const char gEffectTestExitLabelText[16] = "\xa3" "\xc5" "\xa3" "\xd8" "\xa3" "\xc9" "\xa3" "\xd4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: エンカウント　
 * EN: Encounter */
const char gEffectTestEncounterLabelText[16] = "\xa5" "\xa8" "\xa5" "\xf3" "\xa5" "\xab" "\xa5" "\xa6" "\xa5" "\xf3" "\xa5" "\xc8" "\xa1" "\xa1" "";

/* JP: ＳＰ列挙　　　
 * EN: SP enumeration */
const char gEffectTestSpEnumerationLabelText[16] = "\xa3" "\xd3" "\xa3" "\xd0" "\xce" "\xf3" "\xb5" "\xf3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: オプション　　
 * EN: Options */
const char gEffectTestOptionsLabelText[16] = "\xa5" "\xaa" "\xa5" "\xd7" "\xa5" "\xb7" "\xa5" "\xe7" "\xa5" "\xf3" "\xa1" "\xa1" "\xa1" "\xa1" "";

/* JP: マップ　　　：
 * EN: Map: */
const char gEffectTestMapLabelText[16] = "\xa5" "\xde" "\xa5" "\xc3" "\xa5" "\xd7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: キャラ　　　：
 * EN: Character: */
const char gEffectTestCharacterLabelText[16] = "\xa5" "\xad" "\xa5" "\xe3" "\xa5" "\xe9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室７　　：
 * EN: Laboratory 7: */
const char gEffectTestLaboratorySevenLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb7" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室６　　：
 * EN: Laboratory 6: */
const char gEffectTestLaboratorySixLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室５　　：
 * EN: Laboratory 5: */
const char gEffectTestLaboratoryFiveLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室４　　：
 * EN: Laboratory 4: */
const char gEffectTestLaboratoryFourLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb4" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室３　　：
 * EN: Laboratory 3: */
const char gEffectTestLaboratoryThreeLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb3" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室２　　：
 * EN: Laboratory 2: */
const char gEffectTestLaboratoryTwoLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 実験室　　　：
 * EN: Laboratory: */
const char gEffectTestLaboratoryLabelText[16] = "\xbc" "\xc2" "\xb8" "\xb3" "\xbc" "\xbc" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ソフト　　　：
 * EN: Soft: */
const char gEffectTestSoftLabelText[16] = "\xa5" "\xbd" "\xa5" "\xd5" "\xa5" "\xc8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 画像補正　　：
 * EN: Image correction: */
const char gEffectTestImageCorrectionLabelText[16] = "\xb2" "\xe8" "\xc1" "\xfc" "\xca" "\xe4" "\xc0" "\xb5" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モノクロ　　：
 * EN: Monochrome: */
const char gEffectTestMonochromeLabelText[16] = "\xa5" "\xe2" "\xa5" "\xce" "\xa5" "\xaf" "\xa5" "\xed" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ネガポジ　　：
 * EN: Negative/positive: */
const char gEffectTestNegativePositiveLabelText[16] = "\xa5" "\xcd" "\xa5" "\xac" "\xa5" "\xdd" "\xa5" "\xb8" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: モザイク　　：
 * EN: Mosaic: */
const char gEffectTestMosaicLabelText[16] = "\xa5" "\xe2" "\xa5" "\xb6" "\xa5" "\xa4" "\xa5" "\xaf" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 陽炎　　　　：
 * EN: Heat haze: */
const char gEffectTestHeatHazeLabelText[16] = "\xcd" "\xdb" "\xb1" "\xea" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 屈曲　　　　：
 * EN: Bend: */
const char gEffectTestBendLabelText[16] = "\xb6" "\xfe" "\xb6" "\xca" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: トーラス　　：
 * EN: Torus: */
const char gEffectTestTorusLabelText[16] = "\xa5" "\xc8" "\xa1" "\xbc" "\xa5" "\xe9" "\xa5" "\xb9" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ２　　：
 * EN: Noise 2: */
const char gEffectTestNoiseSecondLabelText[16] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: ノイズ　　　：
 * EN: Noise: */
const char gEffectTestNoiseLabelText[16] = "\xa5" "\xce" "\xa5" "\xa4" "\xa5" "\xba" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: スペキュラー：
 * EN: Specular: */
const char gEffectTestSpecularLabelText[16] = "\xa5" "\xb9" "\xa5" "\xda" "\xa5" "\xad" "\xa5" "\xe5" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa7" "";

/* JP: 被写界深度２：
 * EN: Depth of field 2: */
const char gEffectTestDepthOfFieldSecondLabelText[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "\xa3" "\xb2" "\xa1" "\xa7" "";

/* JP: 被写界深度　：
 * EN: Depth of field: */
const char gEffectTestDepthOfFieldLabelText[16] = "\xc8" "\xef" "\xbc" "\xcc" "\xb3" "\xa6" "\xbf" "\xbc" "\xc5" "\xd9" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波紋２　　　：
 * EN: Ripple 2: */
const char gEffectTestRippleSecondLabelText[16] = "\xc7" "\xc8" "\xcc" "\xe6" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波紋　　　　：
 * EN: Ripple: */
const char gEffectTestRippleLabelText[16] = "\xc7" "\xc8" "\xcc" "\xe6" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり２　　：
 * EN: Undulation 2: */
const char gEffectTestUndulationSecondLabelText[16] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "\xa3" "\xb2" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: うねり　　　：
 * EN: Undulation: */
const char gEffectTestUndulationLabelText[16] = "\xa4" "\xa6" "\xa4" "\xcd" "\xa4" "\xea" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 歪曲　　　　：
 * EN: Distortion: */
const char gEffectTestDistortionLabelText[16] = "\xcf" "\xc4" "\xb6" "\xca" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 波状ブラー２：
 * EN: Wave blur 2: */
const char gEffectTestWaveBlurSecondLabelText[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa3" "\xb2" "\xa1" "\xa7" "";

/* JP: 波状ブラー　：
 * EN: Wave blur: */
const char gEffectTestWaveBlurLabelText[16] = "\xc7" "\xc8" "\xbe" "\xf5" "\xa5" "\xd6" "\xa5" "\xe9" "\xa1" "\xbc" "\xa1" "\xa1" "\xa1" "\xa7" "";

/* JP: 設定
 * EN: Settings */
const char gEffectTestSettingsTitleText[8] = "\xc0" "\xdf" "\xc4" "\xea" "";

const char gEffectTestCastNameZiggy[8] = "ZIGGY";

/* JP: ネピリム
 * EN: Nephilim */
const char gEffectTestCastNameNephilim[16] = "\xa5" "\xcd" "\xa5" "\xd4" "\xa5" "\xea" "\xa5" "\xe0" "";

/* JP: ゾハル
 * EN: Zohar */
const char gEffectTestCastNameZohar[8] = "\xa5" "\xbe" "\xa5" "\xcf" "\xa5" "\xeb" "";

/* JP: ロボ
 * EN: Robo */
const char gEffectTestCastNameRobo[8] = "\xa5" "\xed" "\xa5" "\xdc" "";

const char gEffectTestCastNameKosmos[8] = "KOS-MOS";

const char gEffectTestAssetNameOmg19[8] = "OMG19";

const char gEffectTestAssetNameMom28[8] = "MOM28";

const char gEffectTestAssetNameMom24[8] = "MOM24";

const char gEffectTestAssetNameMom14[8] = "MOM14";

const char gEffectTestFilePathKosmosPxy[56] = "host0:/home/xeno/work/tetsuya/chara/C3kosmos01.pxy";

const char gEffectTestFilePathKosmosTxy[56] = "host0:/home/xeno/work/tetsuya/chara/C3kosmos01.txy";

const char gEffectTestFilePathPcr02aPxy[48] = "host0:/home/xeno/work/tetsuya/chara/pcr02a.pxy";

const char gEffectTestFilePathPcr02aTxy[48] = "host0:/home/xeno/work/tetsuya/chara/pcr02a.txy";

const char gEffectTestFilePathPxyMobj163[48] = "host0:/home/xeno/work/tetsuya/chara/mobj163.pxy";

const char gEffectTestFilePathTxyMobj163[48] = "host0:/home/xeno/work/tetsuya/chara/mobj163.txy";

const char gEffectTestFilePathPxyNephilim01[56] = "host0:/home/xeno/work/tetsuya/chara/nephilim01.pxy";

const char gEffectTestFilePathTxyNephilim01[56] = "host0:/home/xeno/work/tetsuya/chara/nephilim01.txy";

const char gEffectTestFilePathZiggyPxy[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.pxy";

const char gEffectTestFilePathZiggyTxy[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.txy";

const char gEffectTestFilePathZiggyXap[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.xap";

const char gEffectTestFilePathZiggyXhr[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.xhr";

const char gEffectTestFilePathZiggyEpf[64] = "host0:/home/xeno/work/tetsuya/chara/fe_test/ziggy/ziggy.epf";

const char gEffectTestFilePathPxyE2Mom14[48] = "host0:/home/xeno/work/tetsuya/map/E2_MOM14.pxy";

const char gEffectTestFilePathTxyE2Mom14[48] = "host0:/home/xeno/work/tetsuya/map/E2_MOM14.txy";

const char gEffectTestFilePathPxyE2Mom24[48] = "host0:/home/xeno/work/tetsuya/map/E2_MOM24.pxy";

/* JP: host0:/home/xeno/work/tetsuya/map/E2_MOM24.txy\000\000  ある\n
 * EN: Map file path on the host, with a trailing 'aru' (is present) note. */
const char gEffectTestFilePathTxyE2Mom24[56] = "host0:/home/xeno/work/tetsuya/map/E2_MOM24.txy\x00" "\x00" "  \xa4" "\xa2" "\xa4" "\xeb" "\n";
