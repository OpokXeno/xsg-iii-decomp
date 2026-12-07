#include "common.h"
#include "shared.h"

#include "quadword.h"

#include "main/gifState.h"

GifStatusBlock gifStatus = { 0 };

void gifStateSetDepth(int depth);
void gifStateSetBlurDirection(Vector4 *color);
void gifStateSetModeParam(unsigned int subWindowIndex, int enabled);
void gifStateSetDecrease(f32 decrease);
void gifStateSetCenter(int centerX, int centerY);
void gifStateSetEffectAlpha(int alphaType, int alpha);
void gifStateSetFbp(int fbp);
void gifStateSetBlur(int blur);

#define NML_WINDOW_COUNT 4

/* Sets the model multiply colour (a quadword copy). */
void gifStateSetBlurDirection(Vector4 *color)
{
    QuadwordCopy(&gifStatus.blurDirection, color);
}

/* Sets the alpha type and the alpha value of the effect (gifStatus +0x0C/+0x10). */
void gifStateSetEffectAlpha(int alphaType, int alpha) {
    gifStatus.effectAlphaType = alphaType;
    gifStatus.effectAlpha = alpha;
}

/* Sets the ratio step of the effect (gifStatus +0x24): the draw functions lower the ratio by it each frame. */
void gifStateSetDecrease(f32 decrease) {
    gifStatus.ratioStep = decrease;
}

/* Sets the centre of the effect (gifStatus +0x04/+0x08). */
void gifStateSetCenter(int centerX, int centerY) {
    gifStatus.centerX = centerX;
    gifStatus.centerY = centerY;
}

/* Stores the Z of the camera quad (gifStatus +0x1C). */
void gifStateSetDepth(int depth) {
    gifStatus.depth = depth;
}

/* Stores the frame buffer base of the effect. */
void gifStateSetFbp(int fbp) {
    gifStatus.fbp = fbp;
}

/* Stores the blur amount of the effect. */
void gifStateSetBlur(int blur) {
    gifStatus.blur = blur;
}

/* Enables (non-zero) or disables sub-window subWindowIndex (0 to 3); other indices are ignored. */
void gifStateSetModeParam(unsigned int subWindowIndex, int enabled) {
    if (subWindowIndex < NML_WINDOW_COUNT) {
        gifStatus.modeParams[subWindowIndex] = enabled;
    }
}

/* Stores the value of sub-window subWindowIndex (0 to 3); other indices are ignored. */
void gifStateSetModeFloatParam(u32 subWindowIndex, f32 subWindowValue) {
    if (subWindowIndex < NML_WINDOW_COUNT) {
        gifStatus.modeFloatParams[subWindowIndex] = subWindowValue;
    }
}
