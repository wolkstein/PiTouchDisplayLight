/* places.c: the answers of the map servers and of Wikipedia. The first byte of an input chooses the category with '0'
 * to '6'; 8 more than that ('8' is the first one) is German, and '@' to 'F' and 'H' to 'N' are the same with answers
 * that arrive in small pieces. After it come the answers, one in each line, in the order of the requests; one that
 * begins with '!' comes with the HTTP status 504, and after the last one requests fail. During an answer to the first
 * search that begins with '~' another radius is tapped, so the request is broken off.
 *
 * Only the public functions are used, so the two files of the app are simply included, one after the other.
 * config.c comes with them, for the table of languages. */
#include "fuzz.h"
#include <curl/curl.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* The worker does its job at once instead of in a thread of its own */
static int run_now(pthread_t * th, const pthread_attr_t * at, void * (*start)(void *), void * arg)
{
    start(arg);
    return 0;
}

#define pthread_create(th, at, start, arg) run_now(th, at, start, arg)
#include "src/places.c"
#include "src/places_fetch.c"
#include "src/config.c"
#undef curl_easy_setopt
#undef curl_easy_getinfo

static const double LAT = 49.41, LON = 8.69;            /* the neutral test position, see building.md */

/* libcurl: no network, the next answer of the input instead */
static const uint8_t * answers;
static size_t answers_len;
static bool pieces;
static struct { curl_write_callback write; void * arg; curl_xferinfo_callback progress; bool no_progress; long status; } transfer;
static unsigned transfers;
static int tap_cat = -1;        /* the category a '~' taps in, -1: none */

CURLcode curl_global_init(long flags) { return CURLE_OK; }
CURL * curl_easy_init(void) { memset(&transfer, 0, sizeof transfer); transfer.no_progress = true; return (CURL *)&transfer; }
void curl_easy_cleanup(CURL * c) {}
const char * curl_easy_strerror(CURLcode rc) { return "no answer"; }
void curl_free(void * p) { free(p); }

/* As libcurl does it; the app passes 0 as the length */
char * curl_easy_escape(CURL * c, const char * s, int len)
{
    char * out = malloc(strlen(s) * 3 + 1), * o = out;
    if(!out) abort();
    for(; *s; s++) {
        unsigned char b = (unsigned char)*s;
        if((b >= '0' && b <= '9') || (b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z') || strchr("-._~", b)) *o++ = *s;
        else o += sprintf(o, "%%%02X", b);
    }
    *o = 0;
    return out;
}

CURLcode curl_easy_setopt(CURL * c, CURLoption option, ...)
{
    va_list ap;
    va_start(ap, option);
    if(option == CURLOPT_WRITEFUNCTION) transfer.write = va_arg(ap, curl_write_callback);
    else if(option == CURLOPT_WRITEDATA) transfer.arg = va_arg(ap, void *);
    else if(option == CURLOPT_XFERINFOFUNCTION) transfer.progress = va_arg(ap, curl_xferinfo_callback);
    else if(option == CURLOPT_NOPROGRESS) transfer.no_progress = va_arg(ap, long);
    else if(option == CURLOPT_URL || option == CURLOPT_POSTFIELDS) fuzz_read_str(va_arg(ap, const char *));
    va_end(ap);
    return CURLE_OK;
}

CURLcode curl_easy_getinfo(CURL * c, CURLINFO info, ...)
{
    va_list ap;
    va_start(ap, info);
    if(info == CURLINFO_RESPONSE_CODE) *va_arg(ap, long *) = transfer.status;
    else if(info == CURLINFO_CONTENT_TYPE) { static char type[] = "text/html; charset=utf-8"; *va_arg(ap, char **) = type; }
    va_end(ap);
    return CURLE_OK;
}

static bool broken_off(void)
{
    return !transfer.no_progress && transfer.progress && transfer.progress(NULL, 0, 0, 0, 0) != 0;
}

/* Runs in the place of the worker, so the main loop can go on in it */
CURLcode curl_easy_perform(CURL * c)
{
    transfers++;
    char * line = fuzz_line(&answers, &answers_len);
    if(!line) return CURLE_COULDNT_CONNECT;
    char * p = line;
    transfer.status = 200;
    if(*p == '~') {
        p++;
        if(tap_cat >= 0) { ptdl_places_request(tap_cat, LAT, LON, 20, true); ptdl_places_poll(); }
    }
    if(*p == '!') { transfer.status = 504; p++; }
    for(size_t left = strlen(p), n; left; p += n, left -= n) {
        n = pieces && left > 11 ? 11 : left;
        if(broken_off()) { free(line); return CURLE_ABORTED_BY_CALLBACK; }
        fuzz_require(transfer.write(p, 1, n, transfer.arg) == n, "a small answer was not taken");
    }
    free(line);
    return CURLE_OK;
}

/* The panel: shows the widget and reads what it reads */
bool ptdl_ui_places_seen(void) { return true; }
bool ptdl_ui_places_article_shown(void) { return true; }
void ptdl_ui_places_changed(int cat) {}
void ptdl_ui_places_wiki_changed(void) {}

static void article(const char * tag_)
{
    ptdl_pl_state_t st;
    ptdl_places_wiki(tag_, &st);
    ptdl_places_poll();
    fuzz_read_str(ptdl_places_wiki(tag_, &st));
    fuzz_require(st != PTDL_PL_LOADING, "an article loads for ever");
}

/* The main loop until the category has its answer; a request may wait for further taps first */
static const ptdl_places_t * finish(int cat, size_t size)
{
    const ptdl_places_t * r = ptdl_places_get(cat);
    for(size_t n = 0; r->state == PTDL_PL_LOADING; n++) {
        fuzz_require(n < 100 + 8 * size, "a request without an end");
        fuzz_ms += 250;
        ptdl_places_poll();
    }
    fuzz_require(r->state == PTDL_PL_OK || r->state == PTDL_PL_ERROR, "a request without a result");
    return r;
}

/* What the widget reads of a list */
static void check_list(const ptdl_places_t * r)
{
    fuzz_require(r->n >= 0 && r->n <= PTDL_PL_MAX, "more places than fit");
    fuzz_require(r->full_km >= 0, "a list complete up to no distance");
    fuzz_read_str(r->country);
    for(int i = 0; i < r->n; i++) {
        const ptdl_place_t * p = &r->items[i];
        fuzz_require(ptdl_place_kind(p->kind)[0], "a place of no kind");
        fuzz_read_str(p->name); fuzz_read_str(p->info); fuzz_read_str(p->addr); fuzz_read_str(p->hours);
        fuzz_read_str(p->web); fuzz_read_str(p->phone);
        ptdl_geo_km(LAT, LON, p->lat, p->lon);
        int dir = ptdl_geo_dir(LAT, LON, p->lat, p->lon);
        fuzz_require(dir >= 0 && dir < 8, "a direction that does not exist");
    }
}

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
    if(!size) return 0;
    int cat = (data[0] & 7) % PTDL_PL_CATS;
    ptdl_info.lang = data[0] & 8 ? PTDL_LANG_DE : PTDL_LANG_EN;
    pieces = data[0] & 64;
    answers = data + 1;
    answers_len = size - 1;
    fuzz_ms = 1000;

    tap_cat = cat;
    ptdl_places_request(cat, LAT, LON, 50, false);
    const ptdl_places_t * r = finish(cat, size);
    tap_cat = -1;
    if(r->state == PTDL_PL_OK) {
        fuzz_require(r->full_km <= r->radius_km, "a list complete beyond its radius");
        check_list(r);
        for(int i = 0; i < r->n; i++) if(r->items[i].wiki[0]) article(r->items[i].wiki);
    }

    /* A smaller radius is tapped: as places_check() of ui_places.c, the list that is there or a new request */
    const int radius = 10;
    if(r->state == PTDL_PL_OK && r->full_km >= radius) {
        const ptdl_place_t * items = r->items;
        ptdl_places_use(cat, radius);
        fuzz_require(r->state == PTDL_PL_OK && r->radius_km == radius && r->items == items, "the list is not kept");
    }
    else {
        unsigned before = transfers;
        ptdl_places_request(cat, LAT, LON, radius, true);
        ptdl_places_poll();
        fuzz_require(transfers == before && r->state == PTDL_PL_LOADING, "a tap is not waited for");
        finish(cat, size);
        if(r->state == PTDL_PL_OK) fuzz_require(r->full_km <= radius, "a list complete beyond its radius");
    }
    if(r->state == PTDL_PL_OK) check_list(r);
    article("-");                                       /* not a tag: forgets the last article */
    return 0;
}
