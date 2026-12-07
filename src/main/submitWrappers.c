#include "common.h"

typedef int s32;

s32 damageNumberSubmit(s32, s32, s32, s32);

/* Shows the number value over actor (damageNumberSubmit, tu369.c) with level 0 and style as the style word. Called by
 * src/ov02/actionSession.c and src/ov02/battle_action_state.c. */
void damageNumberShow(s32 actor, s32 value, s32 style) {
    damageNumberSubmit(actor, value, 0, style);
}

/* Shows the number value over actor with level clamped to a byte: a level of zero or
 * less becomes 2. style goes in the fourth argument. */
void damageNumberShowLevel(s32 actor, s32 value, s32 style, s32 level) {
    if (level <= 0) {
        level = 2;
    }
    damageNumberSubmit(actor, value, (signed char) level, style);
}

s32 hitReadoutTotalDigitsSet(s32, s32, s32, s32);

/* Sets the combo total row (hitReadoutTotalDigitsSet, tu373.c): value is the running total, hits the hit count and
 * negative 0 for the plain case. Called by src/ov02/actionSession.c and src/ov02/robo_menu.c. */
void comboTotalSet(s32 value, s32 hits, s32 negative) {
    hitReadoutTotalDigitsSet(value, hits, 0, negative);
}
