/* web.c: the HTTP request of the editor. An input is one request as it arrives. */
#define _GNU_SOURCE
#include "peer.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdlib.h>
#include "src/web.c"

/* The functions behind the API */
char * ptdl_config_panel_json(void) { return strdup("{\"tabs\":[]}"); }

int ptdl_config_panel_save(const char * json, size_t len)
{
    fuzz_require(len <= peer.given, "the body is longer than what was received");
    fuzz_read(json, len);
    return len ? 0 : -1;
}

const char * ptdl_ha_entities_json(bool refresh) { return refresh ? NULL : "[]"; }
ptdl_ha_state_t ptdl_ha_state(void) { return PTDL_HA_ONLINE; }

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
    /* All at once from a peer that goes on sending, which also reaches the end of the buffer */
    memset(&peer, 0, sizeof peer);
    peer.data = data;
    peer.size = size;
    peer.filler = WEB_MAX_BODY + 16384;
    peer.piece = peer.ready = SIZE_MAX;
    handle(3);
    /* In small pieces from one that closes the connection after the request */
    memset(&peer, 0, sizeof peer);
    peer.data = data;
    peer.size = size;
    peer.piece = 7;
    peer.ready = SIZE_MAX;
    handle(3);
    return 0;
}
