/* Minimal WebSocket client (RFC 6455): plain TCP, text messages, enough to talk to Home Assistant. */
#include "ptdl.h"
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define WS_MAX_MESSAGE (8u * 1024 * 1024)

static void b64(const uint8_t * in, size_t n, char * out)
{
    static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0;
    for(size_t i = 0; i < n; i += 3) {
        uint32_t v = in[i] << 16 | (i + 1 < n ? in[i + 1] << 8 : 0) | (i + 2 < n ? in[i + 2] : 0);
        out[o++] = t[v >> 18 & 63];
        out[o++] = t[v >> 12 & 63];
        out[o++] = i + 1 < n ? t[v >> 6 & 63] : '=';
        out[o++] = i + 2 < n ? t[v & 63] : '=';
    }
    out[o] = 0;
}

static int write_all(int fd, const uint8_t * p, size_t n)
{
    while(n) {
        ssize_t r = send(fd, p, n, MSG_NOSIGNAL);
        if(r > 0) { p += r; n -= (size_t)r; continue; }
        if(r < 0 && errno == EINTR) continue;
        if(r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            struct pollfd pfd = {.fd = fd, .events = POLLOUT};
            if(poll(&pfd, 1, 3000) > 0) continue;
        }
        return -1;
    }
    return 0;
}

int ptdl_ws_open(ptdl_ws_t * ws, const char * host, const char * port, const char * path)
{
    memset(ws, 0, sizeof *ws);
    ws->fd = -1;
    struct addrinfo hints = {.ai_socktype = SOCK_STREAM}, * res = NULL;
    if(getaddrinfo(host, port, &hints, &res) != 0 || !res) return -1;
    int fd = -1;
    for(struct addrinfo * a = res; a; a = a->ai_next) {
        fd = socket(a->ai_family, a->ai_socktype | SOCK_CLOEXEC, a->ai_protocol);
        if(fd < 0) continue;
        struct timeval tv = {.tv_sec = 3};
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        if(connect(fd, a->ai_addr, a->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    if(fd < 0) return -1;

    uint8_t key_raw[16];
    for(int i = 0; i < 16; i++) key_raw[i] = (uint8_t)rand();
    char key[32], req[512];
    b64(key_raw, sizeof key_raw, key);
    int n = snprintf(req, sizeof req,
                     "GET %s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                     "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n", path, host, key);
    if(n <= 0 || n >= (int)sizeof req || write_all(fd, (const uint8_t *)req, (size_t)n) != 0) { close(fd); return -1; }

    /* Read the response header byte by byte so nothing of the first frame is swallowed */
    char hdr[2048];
    size_t h = 0;
    while(h < sizeof hdr - 1) {
        ssize_t r = recv(fd, hdr + h, 1, 0);
        if(r < 0 && errno == EINTR) continue;
        if(r <= 0) { close(fd); return -1; }
        h++;
        if(h >= 4 && !memcmp(hdr + h - 4, "\r\n\r\n", 4)) break;
    }
    hdr[h] = 0;
    if(strncmp(hdr, "HTTP/1.1 101", 12) != 0) {
        hdr[strcspn(hdr, "\r\n")] = 0;
        ptdl_log("WebSocket: server refused the upgrade: %s", hdr);
        close(fd);
        return -1;
    }
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
    ws->fd = fd;
    return 0;
}

static int send_frame(ptdl_ws_t * ws, int opcode, const uint8_t * data, size_t len)
{
    if(ws->fd < 0) return -1;
    uint8_t * f = malloc(len + 14);
    if(!f) return -1;
    size_t o = 0;
    f[o++] = (uint8_t)(0x80 | opcode);
    if(len < 126) f[o++] = (uint8_t)(0x80 | len);
    else if(len < 65536) { f[o++] = 0x80 | 126; f[o++] = (uint8_t)(len >> 8); f[o++] = (uint8_t)len; }
    else { f[o++] = 0x80 | 127; for(int i = 7; i >= 0; i--) f[o++] = (uint8_t)((uint64_t)len >> (8 * i)); }
    uint8_t mask[4];
    for(int i = 0; i < 4; i++) f[o++] = mask[i] = (uint8_t)rand();
    for(size_t i = 0; i < len; i++) f[o + i] = data[i] ^ mask[i & 3];
    int r = write_all(ws->fd, f, o + len);
    free(f);
    return r;
}

int ptdl_ws_send(ptdl_ws_t * ws, const char * text)
{
    return send_frame(ws, 1, (const uint8_t *)text, strlen(text));
}

static int grow(void ** p, size_t * cap, size_t need)
{
    if(need <= *cap) return 0;
    size_t c = *cap ? *cap : 4096;
    while(c < need) c *= 2;
    void * n = realloc(*p, c);
    if(!n) return -1;
    *p = n;
    *cap = c;
    return 0;
}

int ptdl_ws_poll(ptdl_ws_t * ws, ptdl_ws_msg_cb cb)
{
    if(ws->fd < 0) return -1;
    for(;;) {
        if(grow((void **)&ws->rx, &ws->rx_cap, ws->rx_len + 8192) != 0) return -1;
        ssize_t r = recv(ws->fd, ws->rx + ws->rx_len, 8192, 0);
        if(r > 0) { ws->rx_len += (size_t)r; if(ws->rx_len > WS_MAX_MESSAGE) return -1; continue; }
        if(r == 0) return -1;
        if(errno == EINTR) continue;
        if(errno == EAGAIN || errno == EWOULDBLOCK) break;
        return -1;
    }
    size_t pos = 0;
    while(ws->rx_len - pos >= 2) {
        const uint8_t * p = ws->rx + pos;
        size_t avail = ws->rx_len - pos, hl = 2;
        bool fin = p[0] & 0x80, masked = p[1] & 0x80;
        int op = p[0] & 0x0f;
        uint64_t len = p[1] & 0x7f;
        if(len == 126) { if(avail < 4) break; len = (uint64_t)p[2] << 8 | p[3]; hl = 4; }
        else if(len == 127) { if(avail < 10) break; len = 0; for(int i = 0; i < 8; i++) len = len << 8 | p[2 + i]; hl = 10; }
        if(len > WS_MAX_MESSAGE) return -1;
        if(masked) hl += 4;
        if(avail < hl + len) break;
        uint8_t * data = ws->rx + pos + hl;
        if(masked) for(uint64_t i = 0; i < len; i++) data[i] ^= p[hl - 4 + (i & 3)];
        pos += hl + (size_t)len;
        if(op == 8) return -1;
        if(op == 9) { send_frame(ws, 10, data, (size_t)len); continue; }
        if(op == 10) continue;
        if(ws->msg_len + len > WS_MAX_MESSAGE) return -1;
        if(grow((void **)&ws->msg, &ws->msg_cap, ws->msg_len + (size_t)len + 1) != 0) return -1;
        memcpy(ws->msg + ws->msg_len, data, (size_t)len);
        ws->msg_len += (size_t)len;
        if(fin) {
            ws->msg[ws->msg_len] = 0;
            size_t n = ws->msg_len;
            ws->msg_len = 0;
            cb(ws->msg, n);
            if(ws->fd < 0) return -1;      /* the callback closed the connection */
        }
    }
    if(pos) { memmove(ws->rx, ws->rx + pos, ws->rx_len - pos); ws->rx_len -= pos; }
    return 0;
}

void ptdl_ws_close(ptdl_ws_t * ws)
{
    if(ws->fd >= 0) close(ws->fd);
    free(ws->rx);
    free(ws->msg);
    memset(ws, 0, sizeof *ws);
    ws->fd = -1;
}
