/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_MAIN_LISTCURSOR_H
#define INCLUDE_MAIN_LISTCURSOR_H

s32 listCursorGetRow(ListCursor *decodeCounter);

void listCursorSetWindowStart(ListCursor *decodeCounter, s32 newDecodeStart);

void listCursorSetRow(ListCursor *decodeCounter, s32 newDecodeEnd);

#endif /* INCLUDE_MAIN_LISTCURSOR_H */
