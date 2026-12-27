#define _GNU_SOURCE
/* The layout editor: a small HTTP server for Home Assistant ingress. It serves one page and a
 * JSON API; the Supervisor is the only client and has already checked that the user is logged in. */
#include "ptdl.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define WEB_MAX_BODY (256 * 1024)

bool ptdl_reload_requested;
static int listen_fd = -1;
static bool any_peer;

void ptdl_web_init(void)
{
    const char * port = getenv("PTDL_WEB_PORT");
    any_peer = getenv("PTDL_WEB_ANY") != NULL;      /* development only */
    int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0), one = 1;
    if(fd < 0) return;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons((uint16_t)(port ? atoi(port) : 8099)), .sin_addr.s_addr = htonl(INADDR_ANY)};
    if(bind(fd, (struct sockaddr *)&a, sizeof a) != 0 || listen(fd, 8) != 0) {
        ptdl_log("Editor: cannot listen on port %d (%s)", ntohs(a.sin_port), strerror(errno));
        close(fd);
        return;
    }
    listen_fd = fd;
    ptdl_log("Editor: listening on port %d", ntohs(a.sin_port));
}

static void send_all(int fd, const char * p, size_t n)
{
    while(n) {
        ssize_t r = send(fd, p, n, MSG_NOSIGNAL);
        if(r <= 0) { if(r < 0 && errno == EINTR) continue; return; }
        p += r;
        n -= (size_t)r;
    }
}

static void reply(int fd, int code, const char * type, const char * body, size_t len)
{
    char head[256];
    int n = snprintf(head, sizeof head,
                     "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n",
                     code, code == 200 ? "OK" : code == 404 ? "Not Found" : code == 403 ? "Forbidden" : "Bad Request", type, len);
    send_all(fd, head, (size_t)n);
    send_all(fd, body, len);
}

static void reply_json(int fd, int code, const char * json) { reply(fd, code, "application/json", json, strlen(json)); }

static void reply_file(int fd, const char * name, const char * type)
{
    const char * dir = getenv("PTDL_FONT_DIR");
    char path[256];
    snprintf(path, sizeof path, "%s/%s", dir ? dir : "/usr/share/pi-touch-display-light", name);
    FILE * f = fopen(path, "rb");
    if(!f) { reply(fd, 404, "text/plain", "not found", 9); return; }
    static char buf[128 * 1024];
    size_t n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    reply(fd, 200, type, buf, n);
}

static bool path_is(const char * path, const char * what)
{
    size_t lp = strcspn(path, "?"), lw = strlen(what);
    return lp >= lw && !strncmp(path + lp - lw, what, lw);
}

static void handle(int fd)
{
    static char req[WEB_MAX_BODY + 8192];
    size_t len = 0, head_len = 0, body_len = 0;
    while(len < sizeof req - 1) {
        ssize_t r = recv(fd, req + len, sizeof req - 1 - len, 0);
        if(r < 0 && errno == EINTR) continue;
        if(r <= 0) break;
        len += (size_t)r;
        req[len] = 0;
        if(!head_len) {
            char * e = strstr(req, "\r\n\r\n");
            if(!e) continue;
            head_len = (size_t)(e - req) + 4;
            *e = 0;
            for(char * h = strstr(req, "\r\n"); h; h = strstr(h + 2, "\r\n"))
                if(!strncasecmp(h + 2, "Content-Length:", 15)) body_len = (size_t)strtoul(h + 17, NULL, 10);
            *e = '\r';
            if(body_len > WEB_MAX_BODY) { reply_json(fd, 400, "{\"error\":\"too large\"}"); return; }
        }
        if(head_len && len >= head_len + body_len) break;
    }
    if(!head_len || len < head_len + body_len) return;
    char method[8] = "", path[512] = "";
    sscanf(req, "%7s %511s", method, path);
    const char * body = req + head_len;

    if(!strcmp(method, "GET") && path_is(path, "/api/config")) {
        char * j = ptdl_config_panel_json();
        reply_json(fd, 200, j ? j : "{}");
        free(j);
    }
    else if(!strcmp(method, "POST") && path_is(path, "/api/config")) {
        if(ptdl_config_panel_save(body, body_len) != 0) { reply_json(fd, 400, "{\"error\":\"layout could not be saved\"}"); return; }
        ptdl_reload_requested = true;
        reply_json(fd, 200, "{\"ok\":true}");
    }
    else if(!strcmp(method, "GET") && path_is(path, "/api/entities")) {
        const char * j = ptdl_ha_entities_json(strstr(path, "refresh=1") != NULL);
        reply_json(fd, 200, j ? j : "{\"loading\":true}");
    }
    else if(!strcmp(method, "GET") && path_is(path, "/api/status")) {
        char j[128];
        snprintf(j, sizeof j, "{\"version\":\"%s\",\"ha\":%d}", PTDL_VERSION, (int)ptdl_ha_state());
        reply_json(fd, 200, j);
    }
    else if(!strcmp(method, "GET")) reply_file(fd, "editor.html", "text/html; charset=utf-8");
    else reply_json(fd, 400, "{\"error\":\"unsupported\"}");
}

void ptdl_web_poll(void)
{
    if(listen_fd < 0) return;
    struct sockaddr_in peer;
    socklen_t pl = sizeof peer;
    int fd = accept4(listen_fd, (struct sockaddr *)&peer, &pl, SOCK_CLOEXEC);
    if(fd < 0) return;
    struct timeval tv = {.tv_sec = 2};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
    if(any_peer || peer.sin_addr.s_addr == inet_addr("172.30.32.2")) handle(fd);     /* ingress gateway only */
    else reply(fd, 403, "text/plain", "forbidden", 9);
    shutdown(fd, SHUT_WR);
    close(fd);
}
