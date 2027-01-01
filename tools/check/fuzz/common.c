/* The parts of the app every fuzz target needs, without a display or a log. */
#include "fuzz.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ptdl_info_t ptdl_info;
bool ptdl_screen_off;

/* The line is always formatted, so that a wrong argument is seen; PTDL_FUZZ_LOG=1 shows it (a replay sets it) */
void ptdl_log(const char * fmt, ...)
{
    static char line[64 * 1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if(getenv("PTDL_FUZZ_LOG")) fprintf(stderr, "app: %s\n", line);
}

uint32_t fuzz_ms = 1000;
uint32_t ptdl_uptime_ms(void) { return fuzz_ms; }
uint32_t ptdl_uptime_s(void) { return 1; }

void fuzz_require(bool ok, const char * what)
{
    if(ok) return;
    fprintf(stderr, "fuzz target: %s\n", what);
    abort();
}

void fuzz_read(const void * p, size_t len)
{
    const volatile uint8_t * b = p;
    for(size_t i = 0; i < len; i++) (void)b[i];
}

void fuzz_read_str(const char * s)
{
    if(s) fuzz_read(s, strlen(s) + 1);
}

char * fuzz_text(const uint8_t * data, size_t size)
{
    char * s = malloc(size + 1);
    if(!s) abort();
    if(size) memcpy(s, data, size);
    s[size] = 0;
    return s;
}

char * fuzz_line(const uint8_t ** data, size_t * size)
{
    while(*size && **data == '\n') { (*data)++; (*size)--; }
    if(!*size) return NULL;
    const uint8_t * end = memchr(*data, '\n', *size);
    size_t n = end ? (size_t)(end - *data) : *size;
    char * s = fuzz_text(*data, n);
    *data += n;
    *size -= n;
    return s;
}
