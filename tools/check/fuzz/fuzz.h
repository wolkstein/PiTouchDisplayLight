/* What the fuzz targets share, see docs/development/building.md. A target includes the source file it tests, so that
 * it reaches static functions and can put a stand-in in the place of a socket, a file, a thread or the clock. */
#ifndef PTDL_FUZZ_H
#define PTDL_FUZZ_H

#include "ptdl.h"

#define FUZZ_NOW 1781519696             /* the clock of the targets that need one, so that an input always does the same */

extern uint32_t fuzz_ms;              /* what ptdl_uptime_ms() says; only the target moves it on */

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size);

/* A fault the sanitizers cannot see */
void fuzz_require(bool ok, const char * what);

/* Reads every byte, so that AddressSanitizer sees a text or a block that is not all there */
void fuzz_read(const void * p, size_t len);
void fuzz_read_str(const char * s);

/* A copy with a 0 at its end and nothing behind it; free with free() */
char * fuzz_text(const uint8_t * data, size_t size);

/* The next line of the input as such a copy, NULL after the last one. Empty lines are left out. */
char * fuzz_line(const uint8_t ** data, size_t * size);

#endif
