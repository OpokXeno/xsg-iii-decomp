#include "common.h"
#include "main/systemMessageTable.h"

extern unsigned char *gBufferCursor;
unsigned char *gSystemMessageTableStart = 0;

/* Switches the system message table off: both pointers become 0, so every messageTextGet gives the empty string. */
void systemMessageTableDisable(void) {
    gSystemMessageTableStart = 0;
    gBufferCursor = 0;
}

extern unsigned char gSystemMessageTable[];

/* Switches the system message table on: both pointers point at gSystemMessageTable, which holds the table. */
void systemMessageTableEnable(void)
{
    gBufferCursor = gSystemMessageTable;
    gSystemMessageTableStart = gSystemMessageTable;
}


/* Text of system message index from the table at gSystemMessageTableStart (gSystemMessageTable is a message table, not an allocator): word 0 is the count, word index + 1 the offset of the text
 * from the table. A missing table or an index out of range gives the empty string. */
char *messageTextGet(int index) {
    unsigned int *table = (unsigned int *) gSystemMessageTableStart;

    if (table == 0 || index < 0 || index >= table[0]) {
        return "";
    }
    return (char *) table + table[index + 1];
}
