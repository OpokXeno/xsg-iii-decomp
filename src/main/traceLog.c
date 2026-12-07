#include "common.h"
#include "main/ee_stdarg.h"
#include "shared.h"

void LOG(const void *loggedVector, const char *format, ...);
void tracePrint(const char *format, ...);


extern int printf(const char *format, ...);
extern int vsprintf(char *output, const char *format, va_list formatArgs);

/* Formats the arguments with vsprintf into a 256-byte buffer and prints it with printf as one %s argument. */
void tracePrint(const char *format, ...) {
    va_list formatArgs;
    char formattedText[0x100];

    va_start(formatArgs, format);
    vsprintf(formattedText, format, formatArgs);
    printf("%s", formattedText);
    va_end(formatArgs);
}

/* Variadic no-op: call sites pass a logged vector, a format and arguments, and nothing is printed. */
void LOG(const void *loggedVector, const char *format, ...) {
}

/* Variadic no-op with the LOG signature. No caller in the tree names it. */
void sefLogVectorSinkPrimary(const void *loggedVector, const char *format, ...) {
}

/* Variadic no-op with the LOG signature. No caller in the tree names it. */
void sefLogVectorSinkSecondary(const void *loggedVector, const char *format, ...) {
}

/* Variadic no-op with the LOG signature. No caller in the tree names it. */
void sefLogVectorSinkTertiary(const void *loggedVector, const char *format, ...) {
}
