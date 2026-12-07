#include "common.h"
#include "shared.h"

/* kept: the 0.01 literal lives in its own .rodata run (0x530E88), so the native is its own object. */

struct SbThread;
s32 vmArgGet(struct SbThread *thread, s32 argIndex);
double dpmul(double lhs, double rhs);
float dptofp(double value);
void cameraFalloffFractionsSet(f32 nearFraction, f32 farFraction);

/* Script native "Rat" of the owner "inv": reads two numbers, scales each by 0.01 and sets the near and far fractions of the actor falloff (cameraFalloffFractionsSet). */
s32 scriptInvSetFalloffFractions(struct SbThread *vm) {
    float nearFraction;
    float farFraction;

    nearFraction = dptofp(dpmul((float) vmArgGet(vm, 1), 0.01));
    farFraction = dptofp(dpmul((float) vmArgGet(vm, 2), 0.01));
    cameraFalloffFractionsSet(nearFraction, farFraction);
    return 1;
}
