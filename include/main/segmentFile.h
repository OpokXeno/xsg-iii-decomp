/* header_harvest: hand-maintained (owner header of the Segment File screen; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_SEGMENTFILE_H
#define INCLUDE_MAIN_SEGMENTFILE_H

/* Functions of the Segment File screen used by other TUs. */

#include "shared.h"

void segmentFileStep(void);
void segmentFileRelease(void);
s32 segmentFileDone(void);
void segmentFileDraw(void);
void segmentFileInit(void);

#endif /* INCLUDE_MAIN_SEGMENTFILE_H */
