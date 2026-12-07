#include "common.h"
#include "main/nml_model_set.h"

typedef signed char s8;

typedef unsigned char u8;

typedef int s32;

extern unsigned char gSkillBgFile[];
extern u8 *gOptionalBlocksSource;
extern void *gSkillBgTexture;
extern void *gSkillBgModel;
extern s8 gOptionalBlocksLoadState;

/* Section offsets of the skill board background file (mnu\skillbg.bin) that xcLocatePayload returns for gSkillBgFile. */
typedef struct SkillBgSections {
    s32 primaryOffset;   /* +0x00 */
    s32 hasPrimary;      /* +0x04 */
    s32 secondaryOffset; /* +0x08 */
    s32 hasSecondary;    /* +0x0C */
} SkillBgSections;

s32 xcLocatePayload(SkillBgSections **optionalBlocks, u8 *source);

/* Locates the two sections of the skill board background in gSkillBgFile (through xcLocatePayload): the first (a model) goes to
 * gSkillBgModel, the second (its texture) to gSkillBgTexture; each is 0 when absent. Then sets the load state to 3. */
void skillBgLoadSections(void)
{
  SkillBgSections *optionalBlocks;
  u8 *optionalBase;
  u8 *primaryBlock;
  u8 *secondaryBlock;
  s32 hasSecondary;

  gOptionalBlocksSource = gSkillBgFile;
  xcLocatePayload(&optionalBlocks, gSkillBgFile);
  optionalBase = (u8 *) optionalBlocks;
  primaryBlock = 0;
  secondaryBlock = 0;
  if (optionalBlocks->hasPrimary != 0)
  {
    primaryBlock = optionalBase + optionalBlocks->primaryOffset;
  }
  hasSecondary = optionalBlocks->hasSecondary != 0;
  gSkillBgModel = primaryBlock;
  if (hasSecondary)
  {
    secondaryBlock = optionalBase + optionalBlocks->secondaryOffset;
  }
  gSkillBgTexture = secondaryBlock;
  gOptionalBlocksLoadState = 3;
}

/* Empty body in the source. */
void skillBgClearEmpty(void) {

}

/* Empty body in the source. */
void skillBgFlushEmpty(void) {

}

/* Non-zero once the skill board background is loaded: gOptionalBlocksLoadState is 3 or more (set by skillBgLoadSections). */
s32 skillBgIsReady(void) {
    return gOptionalBlocksLoadState >= 3;
}

typedef long s64;

typedef struct Position8 {
    s64 xy;
    s64 zw;
} Position8;

extern const Position8 gOptionalBlocksDrawOffset;
void xglMatrixStackUnit(void);
void xglMatrixStackTrans(Position8 *translation);
void xglMatrixStackRotX(float angle);
void xglMatrixStackSave(float *matrix);
void nmlModelSetDrawMatrix(float *matrix);
void nmlModelSetStencil(s32 stencil);
s32 xglFontGetAlphaScale(void);
void nmlModelSetTransparency(float transparency);
void nmlModelSetTexture(void *texture);
void pxySubmitModel(void *model);
void fontQueueSpriteBlack(void);

/* Draws the skill board background when it is loaded: the first section is the model, the second its texture, drawn with a fixed
 * tilt of -0.6283 rad (-36 degrees about the x axis) and a transparency that follows the font fade. Every call then queues a black sprite with fontQueueSpriteBlack. */
void skillBgDraw(void) {
    float matrix[16];
    Position8 position = gOptionalBlocksDrawOffset;

    if (gOptionalBlocksLoadState == 3) {
        xglMatrixStackUnit();
        xglMatrixStackTrans(&position);
        xglMatrixStackRotX(-0.62831855f);
        xglMatrixStackSave(matrix);
        nmlModelSetDrawMatrix(matrix);
        nmlModelSetStencil(1);
        nmlModelSetTransparency(xglFontGetAlphaScale() * 0.0078125f);
        nmlModelSetTexture(gSkillBgTexture);
        pxySubmitModel(gSkillBgModel);
        pxyFlush();
    }
    fontQueueSpriteBlack();
}

const Position8 gOptionalBlocksDrawOffset = { 0xBF80000000000000, 0x3F80000041800000 };

unsigned char gSkillBgFile[45056] = { 0 };

u8 *gOptionalBlocksSource = 0;

void *gSkillBgTexture = 0;

void *gSkillBgModel = 0;

s8 gOptionalBlocksLoadState = 0;
