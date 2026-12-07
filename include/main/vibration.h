#ifndef INCLUDE_MAIN_VIBRATION_H
#define INCLUDE_MAIN_VIBRATION_H

#include "shared.h"

/* Stops both motors. */
void Vibration_Stop(void);

/* Starts the small motor of pad 0 for latchedValue frames. */
void padVibrationSmallStart(s32 latchedValue);
/* Fades the large motor from startValue to endValue over framesTotal frames. */
void Vibration_Set_Strong(u8 startValue, u8 endValue, s32 framesTotal);

#endif /* INCLUDE_MAIN_VIBRATION_H */
