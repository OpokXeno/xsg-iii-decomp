/* header_harvest: hand-maintained (its types and prototypes are written by hand; the harvest would drop them). */
#ifndef INCLUDE_OV04_PASSWORD_H
#define INCLUDE_OV04_PASSWORD_H

#include "ov04/board.h"

/* Functions of ov04/password.c that other OV04 files call. */
void boardPasswordTextBuild(s16 boardIndex, char *text);
extern char *gPasswordTextBuffer;
extern s16 gLastPasswordSize;
extern unsigned char *gPasswordData;             /* the encoded board: a stream of 2 to 12-bit fields */
extern unsigned char *gPasswordText;             /* the password being checked */
extern char gPasswordWrongText[];                /* the line whose check character does not fit, empty when none */
extern char gPasswordWrongCheck[];               /* the check characters, set with gPasswordWrongText */

void textFormatWrapped(unsigned char *source, char *dest);
s16 boardPasswordEncode(s16 boardIndex, unsigned char *data);
void boardPasswordToText(unsigned char *data, s16 count, unsigned char *text);
void bitStreamWrite(s32 value, s16 bitCount, unsigned char *buffer, s16 *bitOffset);
s32 boardPasswordFromText(unsigned char *text, unsigned char *data);
void boardPasswordDecode(unsigned char *data, s16 boardIndex);
s32 bitStreamRead(s16 bitCount, unsigned char *buffer, s16 *bitOffset);
s32 boardCoordAdvance(s16 *group, s16 *row, s16 *column, s16 count);
s16 textCountLineStartChars(char *text);

#endif
