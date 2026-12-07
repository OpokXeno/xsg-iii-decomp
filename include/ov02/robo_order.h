/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_OV02_ROBO_ORDER_H
#define INCLUDE_OV02_ROBO_ORDER_H

/* The turn order of ov02/robo_order. */

int roboOrderStart(int mode);
int roboOrderGetCounter(void);
int roboOrderGetCursor(void);
int roboSpecialFlagsGet(void);
void roboOrderAppend(int slot);

#endif
