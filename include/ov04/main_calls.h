/* header_harvest: hand-maintained (no TU of the harvest generates it; the sources include it directly). */
#ifndef INCLUDE_OV04_MAIN_CALLS_H
#define INCLUDE_OV04_MAIN_CALLS_H

#include "shared.h"
#include "main/nml_model_set.h"
#include "main/fontQueue.h"
#include "main/poolBlock.h"
#include "main/control_entry.h"
#include "main/textStep.h"
#include "main/xgl_2.h"
#include "main/xeno_actor_motion.h"
#include "main/xgl_matrix_stack.h"
#include "main/xgl_render.h"

struct XenoActor;

extern XglRenderStateBlock gRenderStateBlock;

Vector4 *MMathNormalizeVector2(Vector4 *outVector, const Vector4 *inputVector);

int seVoiceStartDriver(int voice);
void XenoActorRelease(struct XenoActor *actor);
/* Finds the payload of a loaded resource file; *payload points at its header. */
int xcLocatePayload(void *payload, void *source);
void XenoActorResetSolverBodies(struct XenoActor *actor);
void gsLetterboxFadeSet(s32 enabled);
void gsMenuDimFadeSet(s32 enabled);

void pxySetColorScale(Vector4 *color);
void xglMatrixStackRotZ(float angle);
void xglMatrixStackScale(const Vector4 *vector);
void nmlModelSetLight(XglLightSet *storedFlag);
void nmlModelSetStencil(int stencil);
void nmlModelSetTransparency(float transparency);
void nmlModelSetZwrite(int zwrite);
void nmlModelSetDrawMatrix(Matrix4 matrix);
void nmlModelSetTexture(TxyBlock *block);
void pxySetAnimTime(float time);
int pxySubmitModel(PxyModelHeader *modelHeader);

void textStepSetVisibility(TextStep *textStep, f32 secondaryScale);

struct XenoActor *XenoActorAlloc(void);
void XenoActorPushMatrix(struct XenoActor *actor);

int xglCdGetFileSize(const char *path);
void *memmove(void *destination, const void *source, unsigned int size);

int sceRemove(const char *path);
int sceOpen(const char *path, int flags, ...);
int sceWrite(int descriptor, const void *data, unsigned int size);
int sceClose(int descriptor);

float floorf(float value);

float I2F(int integer);
float xglSin(float angle);
float xglCos(float angle);
void cameraSetPosition(const Vector4 *lookAtPos);
void cameraComputeAngles(Vector4 *fromPos);
void gsLetterboxFadeDraw(void);
void gsMenuDimFadeDraw(void);
void xglRenderClearFrame(void);
void xglFontQueueTextureBind(u8 *fontBuffer);
void xglFontSetDepthIndex(int index);
void xglFontSetColorScale(u8 colorScale);
int xglFontGetDepthIndex(void);
void xglDirectQueueSubmitRef(void);
void xglDirectQueueDefer(int sendFlag, int key);
void itemNotice(s32 movieSlotId, s32 movieSlotByteOffset, s32 movieFlagValue);
void textStepBeginClose(TextStep *step, s32 mode);
s32 xglCdReadQueueClear(void);
s32 poolInit(s32, s32);
void xcLoadTablesReset(void);
void xglPadSetRepeat(int port, unsigned short mask, int delay, int interval);
void xglPacketInitDoubleBuffer(u32 packetBase, u32 packetHalfSize, float reservePercent);
unsigned char *XenoActorPoolInitDefault(void);
void tiGlobalCollClearHandle(void);
void xglCullingMapClear(void);
void xglRenderIoBegin(void);
void xglRenderClearDepth(void);
void xglRenderDispEnvFlagSet(void);
void xglRenderGlobalFadeReset(void);
void xglRenderLockClear(void);
void xglStudioReset(void);
void xglStudioMainCameraInit(void);
unsigned short xglFontGetFlags(void);
void xglCameraInit(XglCamera *camera);
void xglCameraMove(XglCamera *camera);
void xglCameraSetPadPort(XglCamera *camera, int port);
void setCurrentStudio(s32 studio_index);
void messageSystemBegin(void);
void messageSystemShutdown(void);
void messageSystemStep(void);
void gsLetterboxFadeClear(void);
void gsMenuDimFadeClear(void);
u8 stateExchangeOn(void);
u8 stateExchangeOff(void);
void pxyEnableFlag8(void);
s32 soundEffectReturnSet(s32 volume);
void soundWorkSource(s32 soundSlot, s32 packetData, s32 packetSize);
void soundLayoutModeSelect(int value);
u32 soundWorkBufferSize(u32 count);
void XenoActorDoit(void);
void XenoActorDisp(void);
void Vibration_Stop(void);
void cameraSyncMove(void);
void xglFontSetFlags(int fontFlags);
void globalFadeStart(s32 fadeFrames);
int xglCdServiceIfPending(void);
void seBankInstall(int id, void *bankAddress);
int seBankBusy(int id);
void stepStateSetRectFixed(TextStep *textStep, f32 left, f32 top, f32 right, f32 bottom);
void textStepSetPosition(void *textStep, Vector4 *position);
void textStepUpdateFrame(void *textStep);
void textStepInitDefaults(TextStep *step);
void blendStateSetModeFlag(TextStep *step, int flag);
void stepStateSetup(TextStep *step, char *text, int mode);
void textStepSetSortKey(TextStep *step, f32 scale);
void textStepGetScaledOffset(f32 *width, f32 *height, TextStep *step);
void textStepSetColourText(TextStep *step, int tag);

#endif
