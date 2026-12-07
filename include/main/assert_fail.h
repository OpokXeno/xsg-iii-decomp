/* header_harvest: hand-maintained (X3 express integration; tools/header_harvest.py leaves it alone). */
#ifndef INCLUDE_MAIN_ASSERT_FAIL_H
#define INCLUDE_MAIN_ASSERT_FAIL_H

/* Failed assertion: ignores its arguments and exits through assertExit (no message is printed). */
void assertFailed(const char *message, const char *file, int line);
/* Failed assertion with a printf-style message: like assertFailed, it ignores its arguments and exits. */
void assertFailedWithFormat(const char *condition, const char *file, int line, const char *format, ...);
/* Debug log and condition warning with a source position: both do nothing in the retail program. */
void debugLogSourcePosition(const char *file, int line, const char *format, ...);
void assertWarnFormatted(const char *condition, const char *file, int line, const char *format, ...);
/* Binds the IOP sub module's RPC server, retrying until it answers. */
int iopSubBindRpcServer(void);

#endif /* INCLUDE_MAIN_ASSERT_FAIL_H */
