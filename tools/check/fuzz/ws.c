/* ws.c: the frames of Home Assistant. An input is what the server sends after the connection is made; one that
 * begins with 'H' begins with the answer to the upgrade request. */
#include "peer.h"
#include <fcntl.h>
#include <netdb.h>
#include <stdlib.h>
#include <sys/time.h>

static struct sockaddr fake_address;
static struct addrinfo fake_host = {.ai_addr = &fake_address, .ai_addrlen = sizeof fake_address};

#define getaddrinfo(host, port, hints, res) ((void)(hints), *(res) = &fake_host, 0)
#define freeaddrinfo(res) ((void)(res))
#define socket(family, type, protocol) 3
#define setsockopt(fd, level, name, value, len) ((void)(value), 0)
#define connect(fd, addr, len) 0
#define fcntl(...) 0
#include "src/ws.c"

static struct { size_t n; uint64_t sum; } seen;         /* the messages of a run */

static void on_msg(const char * text, size_t len)
{
    fuzz_read(text, len);
    fuzz_require(text[len] == 0, "a message does not end with 0");
    seen.n++;
    for(size_t i = 0; i < len; i++) seen.sum = seen.sum * 31 + (uint8_t)text[i];
    seen.sum = seen.sum * 31 + len;
}

static void run(const uint8_t * data, size_t size, size_t step)
{
    memset(&seen, 0, sizeof seen);
    memset(&peer, 0, sizeof peer);
    peer.data = data;
    peer.size = size;
    peer.piece = peer.ready = size;
    ptdl_ws_t ws = {.fd = 3};
    if(size && data[0] == 'H' && ptdl_ws_open(&ws, "supervisor", "80", "/core/websocket") != 0) return;
    /* The end of the connection comes in a poll of its own: the app drops what arrives together with it */
    do peer.ready = peer.size && peer.size < step ? peer.size : step; while(ptdl_ws_poll(&ws, on_msg) == 0);
    ptdl_ws_close(&ws);
}

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
    run(data, size, size ? size : 1);
    size_t n = seen.n;
    uint64_t sum = seen.sum;
    run(data, size, 5);
    fuzz_require(seen.n == n && seen.sum == sum, "the messages depend on the pieces the input arrives in");
    return 0;
}
