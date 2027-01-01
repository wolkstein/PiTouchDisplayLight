/* Places around the current position, from OpenStreetMap (Overpass API), and the introduction of
 * a Wikipedia article for a place that names one.
 *
 * This file and places_fetch.c, which makes the requests, are the only part of the app that talks to
 * the internet. It does so only for a "places" widget, and only while that widget is shown. The
 * position sent to the map server is rounded to about one kilometre; exact distances are worked out on the device. Wikipedia only
 * ever receives the title of an article. */
#include "places_fetch.h"
#include <curl/curl.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WAIT_MS    500          /* after the last tap on the radius */

static ptdl_places_t cats[PTDL_PL_CATS];
static struct { ptdl_pl_state_t state; char tag[96]; char * text; } wiki;
static bool demo, curl_ready;

static struct {
    pthread_mutex_t mu;
    bool busy, done;
    job_t job;
    bool shown;                 /* a places widget is shown; set by the main loop, read by the worker */
    bool stop;                  /* the request is no longer needed; set by the main loop, read by the worker */
    bool ok, skipped;           /* skipped: a further server was not asked, no places widget being shown */
    bool stopped;               /* broken off because of `stop`; not a failure */
    ptdl_place_t * items;
    int n;
    float full_km;              /* as in ptdl_places_t */
    bool too_large;             /* the last server asked could not finish the search */
    char note[NSERVERS][320];   /* for the log: host and reason of each server that gave no list */
    char country[4];
    char * text;
    char err[80];
    char server[64];
} wk = {.mu = PTHREAD_MUTEX_INITIALIZER};
static int latest;          /* the category asked for last */
static bool waiting;        /* its request waits since wait_ms for further taps on the radius */
static uint32_t wait_ms;

/* ---------- geometry ---------- */

double ptdl_geo_km(double lat1, double lon1, double lat2, double lon2)
{
    const double r = M_PI / 180;
    double a = sin((lat2 - lat1) * r / 2), b = sin((lon2 - lon1) * r / 2);
    double h = a * a + cos(lat1 * r) * cos(lat2 * r) * b * b;
    return 2 * 6371.0 * asin(sqrt(h > 1 ? 1 : h));
}

/* Compass direction from the first point to the second, 0 = north ... 7 = north-west */
int ptdl_geo_dir(double lat1, double lon1, double lat2, double lon2)
{
    const double r = M_PI / 180;
    double y = sin((lon2 - lon1) * r) * cos(lat2 * r);
    double x = cos(lat1 * r) * sin(lat2 * r) - sin(lat1 * r) * cos(lat2 * r) * cos((lon2 - lon1) * r);
    double deg = fmod(atan2(y, x) / r + 360, 360);
    return (int)((deg + 22.5) / 45) % 8;
}

/* ---------- worker ---------- */

static bool flag(const bool * f)        /* one of the flags the main loop sets for the worker */
{
    pthread_mutex_lock(&wk.mu);
    bool v = *f;
    pthread_mutex_unlock(&wk.mu);
    return v;
}

bool places_stop(void) { return flag(&wk.stop); }

bool places_shown(void) { return flag(&wk.shown); }

static void fetch_places(const job_t * j)
{
    places_result_t r;
    places_fetch_map(j, &r);
    pthread_mutex_lock(&wk.mu);
    wk.ok = r.ok;
    wk.skipped = r.skipped;
    wk.stopped = r.stopped;
    wk.items = r.items;
    wk.n = r.n;
    wk.full_km = r.full_km;
    wk.too_large = r.too_large;
    memcpy(wk.note, r.note, sizeof wk.note);
    snprintf(wk.country, sizeof wk.country, "%s", r.country);
    snprintf(wk.err, sizeof wk.err, "%s", r.err);
    snprintf(wk.server, sizeof wk.server, "%s", r.server);
    wk.done = true;
    pthread_mutex_unlock(&wk.mu);
}

static void fetch_wiki(const job_t * j)
{
    char err[80];
    char * text = places_fetch_article(j, err, sizeof err);
    pthread_mutex_lock(&wk.mu);
    wk.ok = text != NULL;
    wk.text = text;
    snprintf(wk.err, sizeof wk.err, "%s", err);
    wk.done = true;
    pthread_mutex_unlock(&wk.mu);
}

static void * worker(void * arg)
{
    job_t j;
    pthread_mutex_lock(&wk.mu);
    j = wk.job;
    pthread_mutex_unlock(&wk.mu);
    if(j.wiki) fetch_wiki(&j); else fetch_places(&j);
    return NULL;
}

/* One request at a time. What waits is not stored on the side: it is whatever is still loading, so
 * nothing can get lost. The article comes first, then the category asked for last, then the others.
 * Nothing is sent while no places widget is shown: what waits then goes back to "not asked yet", and
 * the widget asks again by itself when it is shown. An article also needs its detail still open.
 * After a tap on the radius the map server is left alone until WAIT_MS have passed without another. */
static void start_next(void)
{
    pthread_mutex_lock(&wk.mu);
    bool busy = wk.busy;                /* only the main loop sets and clears it */
    pthread_mutex_unlock(&wk.mu);
    if(busy) return;
    if(!ptdl_ui_places_seen()) {
        waiting = false;
        if(wiki.state == PTDL_PL_LOADING) wiki.state = PTDL_PL_NONE;
        for(int i = 0; i < PTDL_PL_CATS; i++) if(cats[i].state == PTDL_PL_LOADING) cats[i].state = PTDL_PL_NONE;
        return;
    }
    if(wiki.state == PTDL_PL_LOADING && !ptdl_ui_places_article_shown()) wiki.state = PTDL_PL_NONE;
    job_t j = {0};
    int cat = latest;
    for(int i = 0; i < PTDL_PL_CATS && cats[cat].state != PTDL_PL_LOADING; i++) cat = i;
    if(wiki.state == PTDL_PL_LOADING) { j.wiki = 1; put(j.tag, sizeof j.tag, wiki.tag); }
    else if(waiting && ptdl_uptime_ms() - wait_ms < WAIT_MS) return;
    else if(cats[cat].state == PTDL_PL_LOADING) {
        const ptdl_places_t * c = &cats[cat];
        j.cat = cat; j.lat = c->lat; j.lon = c->lon; j.radius_km = c->radius_km;
        waiting = false;
    }
    else { waiting = false; return; }
    if(!curl_ready) { curl_global_init(CURL_GLOBAL_DEFAULT); curl_ready = true; }
    pthread_mutex_lock(&wk.mu);
    wk.busy = true;
    wk.done = wk.skipped = wk.stop = wk.stopped = wk.too_large = false;
    memset(wk.note, 0, sizeof wk.note);
    wk.shown = true;
    wk.job = j;
    pthread_mutex_unlock(&wk.mu);
    pthread_t th;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if(pthread_create(&th, &at, worker, NULL) != 0) {
        pthread_mutex_lock(&wk.mu);
        wk.ok = false; wk.items = NULL; wk.n = 0; wk.text = NULL;
        snprintf(wk.err, sizeof wk.err, "cannot start a thread");
        wk.done = true;
        pthread_mutex_unlock(&wk.mu);
    }
    pthread_attr_destroy(&at);
}

static void demo_fill(int cat, double lat, double lon, int radius_km)
{
    static const struct { const char * name; int kind; double dn, de; const char * info, * hours, * wiki; } d[PTDL_PL_CATS][6] = {
        {{"Schloss Linderhof", 0, 6.1, -8.9, "kostenpflichtig", "Mo-Su 09:00-18:00", "de:Schloss Linderhof"}, {"Partnachklamm", 7, -2.2, 2.1, "kostenpflichtig", "Mo-Su 08:00-18:00", "de:Partnachklamm"},
         {"Werdenfels Museum", 8, 0.4, -0.3, "", "Tu-Su 10:00-17:00", ""}, {"Aussicht Wank", 9, 2.8, 3.9, "", "", ""}, {"Burgruine Werdenfels", 2, 3.1, -1.2, "kostenlos", "", ""}},
        {{"Gasthof Fraundorfer", 14, 0.3, 0.2, "bavarian, regional", "We-Mo 11:00-23:00", ""}, {"Café Krönner", 15, 0.2, -0.4, "coffee shop, cake", "Mo-Su 09:00-18:00", ""},
         {"Pizzeria Renzo", 14, -0.6, 0.5, "italian, pizza", "Tu-Su 17:00-22:30", ""}, {"Biergarten am Kurpark", 17, 0.9, 0.1, "", "", ""}},
        {{"Alpencamp am Wank", 20, 1.4, 1.9, "Entsorgung · Wasser · Strom · kostenpflichtig", "", ""}, {"Wohnmobilstellplatz Zugspitzblick", 20, -1.8, -4.6, "Wasser · Strom · kostenpflichtig", "", ""},
         {"", 22, -3.2, 5.4, "kostenpflichtig", "", ""}, {"Camping Erlebnis Zugspitze", 21, -2.4, -5.1, "Entsorgung · Wasser · Strom · WC · Dusche", "", ""}, {"", 23, 7.8, -2.3, "kostenlos", "", ""}},
        {{"Edeka", 24, 0.5, 0.7, "", "Mo-Sa 07:00-20:00", ""}, {"Bäckerei Krätz", 25, 0.2, -0.2, "", "Mo-Sa 06:00-18:00; Su 07:00-11:00", ""}, {"Aral", 31, 1.1, -0.9, "LPG", "24/7", ""},
         {"Marien-Apotheke", 32, 0.3, 0.1, "", "Mo-Fr 08:30-18:30", ""}},
        {{"Kleines Theater", 34, 0.4, 0.3, "", "", ""}, {"Hochland-Kino", 35, 0.6, -0.2, "", "", ""}, {"Kongresshaus", 36, 0.5, 0.5, "", "", ""}},
        {{"Klinikum Garmisch-Partenkirchen", 39, 1.2, -0.8, "Notaufnahme", "24/7", ""}, {"Marien-Apotheke", 32, 0.3, 0.1, "", "Mo-Fr 08:30-18:30", ""},
         {"Dr. Huber", 41, 0.2, 0.4, "general", "Mo-Fr 08:00-12:00", ""}, {"Zahnarztpraxis am Markt", 43, 0.5, -0.1, "", "", ""}, {"Tierarztpraxis Loisach", 44, -1.1, 0.9, "", "", ""}},
        {{"Kfz-Werkstatt Bader", 47, 0.8, 1.1, "", "Mo-Fr 07:30-17:00", ""}, {"Hagebaumarkt", 45, 1.6, 0.9, "", "Mo-Sa 08:00-19:00", ""}, {"Eisen Maier", 46, 0.3, -0.2, "", "", ""},
         {"Reifen Ostler", 49, 2.1, 1.4, "", "", ""}, {"Camping Sport Conrad", 51, -0.4, 0.6, "", "", ""}},
    };
    ptdl_places_t * c = &cats[cat];
    free(c->items);
    c->items = calloc(6, sizeof *c->items);
    c->n = 0;
    for(int i = 0; i < 6 && c->items && d[cat][i].name; i++) {
        ptdl_place_t * p = &c->items[c->n];
        put(p->name, sizeof p->name, d[cat][i].name);
        p->kind = (int8_t)d[cat][i].kind;
        p->lat = lat + d[cat][i].dn / 111.2;
        p->lon = lon + d[cat][i].de / (111.2 * cos(lat * M_PI / 180));
        p->dist_km = (float)ptdl_geo_km(lat, lon, p->lat, p->lon);
        if(p->dist_km > radius_km) continue;
        put(p->info, sizeof p->info, d[cat][i].info);
        put(p->hours, sizeof p->hours, d[cat][i].hours);
        put(p->wiki, sizeof p->wiki, d[cat][i].wiki);
        put(p->addr, sizeof p->addr, i == 0 ? "Linderhof 12, Ettal" : "");
        put(p->web, sizeof p->web, i == 0 ? "https://www.schlosslinderhof.de" : "");
        p->notable = (cat == 0 && p->wiki[0]) || (cat == 5 && i == 0);
        c->n++;
    }
    if(c->items) qsort(c->items, (size_t)c->n, sizeof *c->items, by_rank);
    c->state = PTDL_PL_OK;
    snprintf(c->country, sizeof c->country, "DE");
    c->list_lat = lat; c->list_lon = lon;
    c->full_km = (float)radius_km;
    c->t = time(NULL);
}

/* ---------- interface ---------- */

void ptdl_places_demo(void) { demo = true; }

const ptdl_places_t * ptdl_places_get(int cat)
{
    return &cats[cat < 0 || cat >= PTDL_PL_CATS ? 0 : cat];
}

void ptdl_places_request(int cat, double lat, double lon, int radius_km, bool wait)
{
    if(cat < 0 || cat >= PTDL_PL_CATS) return;
    ptdl_places_t * c = &cats[cat];
    c->lat = lat; c->lon = lon; c->radius_km = radius_km;
    c->t_try = time(NULL);
    if(demo) { demo_fill(cat, lat, lon, radius_km); ptdl_ui_places_changed(cat); return; }
    waiting = wait && c->state != PTDL_PL_NONE;         /* the first request of a category goes at once */
    wait_ms = ptdl_uptime_ms();
    c->state = PTDL_PL_LOADING;
    latest = cat;
    start_next();
}

void ptdl_places_use(int cat, int radius_km)
{
    cats[cat].radius_km = radius_km;
    cats[cat].state = PTDL_PL_OK;
    cats[cat].t_try = time(NULL);       /* the waits count from here, as if it had been asked for */
    ptdl_ui_places_changed(cat);
}

/* The category still waits for exactly this request */
static bool needed(const job_t * j)
{
    const ptdl_places_t * c = &cats[j->cat];
    return c->state == PTDL_PL_LOADING && c->lat == j->lat && c->lon == j->lon && c->radius_km == j->radius_km;
}

/* The introduction of the article a place names ("de:Title"); NULL while there is none (yet) */
const char * ptdl_places_wiki(const char * tag_, ptdl_pl_state_t * state)
{
    if(strcmp(wiki.tag, tag_) || wiki.state == PTDL_PL_NONE) {     /* NONE: it waited and was not sent */
        put(wiki.tag, sizeof wiki.tag, tag_);
        free(wiki.text);
        wiki.text = NULL;
        if(demo) {
            wiki.text = strdup("Schloss Linderhof ist ein Schloss des bayerischen Königs Ludwig II. im Graswangtal bei Ettal. Es wurde von 1870 bis 1886 "
                               "errichtet und ist das kleinste seiner drei Schlösser und das einzige, das noch zu seinen Lebzeiten vollendet wurde.");
            wiki.state = PTDL_PL_OK;
        }
        else {
            wiki.state = PTDL_PL_LOADING;
            start_next();
        }
    }
    *state = wiki.state;
    return wiki.text;
}

void ptdl_places_poll(void)
{
    if(!curl_ready && !waiting) return;
    bool shown = ptdl_ui_places_seen();
    pthread_mutex_lock(&wk.mu);
    wk.shown = shown;
    if(wk.busy && !wk.job.wiki && !needed(&wk.job)) wk.stop = true;
    bool done = wk.busy && wk.done;
    job_t j = wk.job;
    bool ok = wk.ok, skipped = wk.skipped, stopped = wk.stopped, too_large = wk.too_large;
    float full_km = wk.full_km;
    ptdl_place_t * items = wk.items;
    int n = wk.n;
    char * text = wk.text;
    char err[80], server[64], country[4], note[NSERVERS][320];
    memcpy(note, wk.note, sizeof note);
    snprintf(country, sizeof country, "%s", wk.country);
    snprintf(err, sizeof err, "%s", wk.err);
    snprintf(server, sizeof server, "%s", wk.server);
    if(done) { wk.busy = wk.done = false; wk.items = NULL; wk.text = NULL; }
    pthread_mutex_unlock(&wk.mu);
    if(!done) { if(waiting) start_next(); return; }
    if(j.wiki) {
        if(!strcmp(j.tag, wiki.tag)) {
            free(wiki.text);
            wiki.text = text;
            wiki.state = ok ? PTDL_PL_OK : PTDL_PL_ERROR;
            ptdl_ui_places_wiki_changed();
        }
        else free(text);
        if(!ok && err[0]) ptdl_log("Places: Wikipedia did not answer (%s)", err);
    }
    else {
        ptdl_places_t * c = &cats[j.cat];
        bool current = needed(&j) && !stopped;      /* stopped and needed again: still loading, so start_next() asks anew */
        for(int i = 0; i < NSERVERS; i++) if(note[i][0]) ptdl_log("Places: no full answer from %s", note[i]);
        if(stopped) ptdl_log("Places: request for category %d within %d km broken off, no longer needed", j.cat, j.radius_km);
        if(!current) free(items);
        else if(ok) {
            free(c->items);
            c->items = items;
            c->n = n;
            c->list_lat = j.lat; c->list_lon = j.lon;
            c->full_km = full_km;
            snprintf(c->country, sizeof c->country, "%s", country);
            c->state = PTDL_PL_OK;
            c->t = time(NULL);
            ptdl_log("Places: %d result(s) in category %d within %d km, from %s", n, j.cat, j.radius_km, server);
        }
        else if(skipped) {      /* not done rather than failed: asked again as soon as the widget is shown */
            c->state = PTDL_PL_NONE;
            ptdl_log("Places: no list for category %d within %d km (%s); the next one is not asked, no places widget is shown",
                     j.cat, j.radius_km, err);
        }
        else {
            c->state = PTDL_PL_ERROR;
            c->too_large = too_large;
            snprintf(c->err, sizeof c->err, "%s", err);
            ptdl_log("Places: no list for category %d within %d km (%s)", j.cat, j.radius_km, err);
        }
        if(current) ptdl_ui_places_changed(j.cat);
    }
    start_next();
}
