/* Minimal PNG writer (uncompressed) for snapshots in development mode. */
#include "ptdl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t crc_table[256];
static void crc_init(void)
{
    for(uint32_t n = 0; n < 256; n++) {
        uint32_t c = n;
        for(int k = 0; k < 8; k++) c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
        crc_table[n] = c;
    }
}
static uint32_t crc_update(uint32_t c, const uint8_t * p, size_t n)
{
    while(n--) c = crc_table[(c ^ *p++) & 0xff] ^ (c >> 8);
    return c;
}
static void put32(uint8_t * p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE * f, const char * type, const uint8_t * data, uint32_t len)
{
    uint8_t b[4];
    put32(b, len); fwrite(b, 1, 4, f);
    fwrite(type, 1, 4, f);
    if(len) fwrite(data, 1, len, f);
    uint32_t c = crc_update(0xffffffffu, (const uint8_t *)type, 4);
    if(len) c = crc_update(c, data, len);
    put32(b, c ^ 0xffffffffu); fwrite(b, 1, 4, f);
}

/* px: XRGB8888 (byte order B, G, R, X), row by row */
int ptdl_write_png(const char * path, const uint8_t * px, int w, int h, int stride)
{
    size_t raw_len = (size_t)h * (1 + (size_t)w * 3);
    uint8_t * raw = malloc(raw_len);
    size_t z_cap = 2 + raw_len + (raw_len / 65535 + 1) * 5 + 4;
    uint8_t * z = malloc(z_cap);
    FILE * f = fopen(path, "wb");
    if(!raw || !z || !f) { free(raw); free(z); if(f) fclose(f); return -1; }

    uint8_t * o = raw;
    for(int y = 0; y < h; y++) {
        const uint8_t * row = px + (size_t)y * stride;
        *o++ = 0;
        for(int x = 0; x < w; x++) { *o++ = row[x * 4 + 2]; *o++ = row[x * 4 + 1]; *o++ = row[x * 4]; }
    }
    size_t zn = 0;
    z[zn++] = 0x78; z[zn++] = 0x01;
    uint32_t a = 1, b = 0;
    for(size_t pos = 0; pos < raw_len;) {
        size_t n = raw_len - pos; if(n > 65535) n = 65535;
        z[zn++] = (pos + n == raw_len) ? 1 : 0;
        z[zn++] = n & 0xff; z[zn++] = n >> 8; z[zn++] = ~n & 0xff; z[zn++] = (~n >> 8) & 0xff;
        memcpy(z + zn, raw + pos, n); zn += n;
        for(size_t i = 0; i < n; i++) { a = (a + raw[pos + i]) % 65521; b = (b + a) % 65521; }
        pos += n;
    }
    put32(z + zn, (b << 16) | a); zn += 4;

    crc_init();
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13];
    put32(ihdr, (uint32_t)w); put32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;
    chunk(f, "IHDR", ihdr, 13);
    chunk(f, "IDAT", z, (uint32_t)zn);
    chunk(f, "IEND", NULL, 0);
    fclose(f); free(raw); free(z);
    return 0;
}
