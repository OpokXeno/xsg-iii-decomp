#ifndef INCLUDE_MAIN_MESSAGECONTROL_H
#define INCLUDE_MAIN_MESSAGECONTROL_H

typedef int s32;

/* Queues callback with its arg for the scratch batch run by scratchBatchRunCallbacks; a full queue (7 entries) drops it. */
void scratchBatchQueueCallback(void (*callback)(void), s32 queuedArg);

void messageSystemBegin(void);

void messageSystemStep(void);

void messageSystemShutdown(void);

void itemNotice(s32 label, s32 itemName, s32 amount);

#endif /* INCLUDE_MAIN_MESSAGECONTROL_H */
