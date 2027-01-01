/* Places around the current position, from OpenStreetMap (Overpass API), and the introduction of
 * a Wikipedia article for a place that names one.
 *
 * This is the only part of the app that talks to the internet. It does so only for a "places"
 * widget, and only while that widget is shown. The position sent to the map server is
 * rounded to about one kilometre; exact distances are worked out on the device. Wikipedia only
 * ever receives the title of an article. */
#include "ptdl.h"
#include <cjson/cJSON.h>
#include <curl/curl.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define USER_AGENT "PiTouchDisplayLight/" PTDL_VERSION " (https://github.com/wolkstein/PiTouchDisplayLight)"
#define MAX_BODY   (4u << 20)
#define OUT_LIMIT  400
#define NSERVERS   2            /* built-in map servers */
#define WAIT_MS    500          /* after the last tap on the radius */

static const char * default_servers[NSERVERS] = {
    "https://overpass.private.coffee/api/interpreter",
    "https://ovp.dresel.systems/api/interpreter",
};

static const struct { const char * tag, * en, * de; } kinds[] = {
    {"castle", "Castle", "Burg / Schloss"}, {"monument", "Monument", "Denkmal"}, {"ruins", "Ruins", "Ruine"},
    {"archaeological_site", "Archaeological site", "Ausgrabungsstätte"}, {"fort", "Fort", "Festung"},
    {"city_gate", "City gate", "Stadttor"}, {"monastery", "Monastery", "Kloster"},
    {"attraction", "Attraction", "Sehenswürdigkeit"}, {"museum", "Museum", "Museum"}, {"viewpoint", "Viewpoint", "Aussichtspunkt"},
    {"gallery", "Gallery", "Galerie"}, {"zoo", "Zoo", "Zoo"}, {"theme_park", "Theme park", "Freizeitpark"}, {"aquarium", "Aquarium", "Aquarium"},
    {"restaurant", "Restaurant", "Restaurant"}, {"cafe", "Café", "Café"}, {"pub", "Pub", "Kneipe"}, {"biergarten", "Beer garden", "Biergarten"},
    {"fast_food", "Fast food", "Imbiss"}, {"ice_cream", "Ice cream", "Eisdiele"},
    {"caravan_site", "Motorhome site", "Stellplatz"}, {"camp_site", "Campsite", "Campingplatz"},
    {"sanitary_dump_station", "Dump station", "Entsorgungsstation"}, {"water_point", "Water point", "Wasserstelle"},
    {"supermarket", "Supermarket", "Supermarkt"}, {"bakery", "Bakery", "Bäckerei"}, {"convenience", "Convenience store", "Laden"},
    {"butcher", "Butcher", "Metzgerei"}, {"farm", "Farm shop", "Hofladen"}, {"gas", "Gas bottles", "Gasflaschen"},
    {"laundry", "Laundry", "Waschsalon"}, {"fuel", "Fuel station", "Tankstelle"}, {"pharmacy", "Pharmacy", "Apotheke"},
    {"marketplace", "Market", "Markt"},
    {"theatre", "Theatre", "Theater"}, {"cinema", "Cinema", "Kino"}, {"arts_centre", "Arts centre", "Kulturzentrum"},
    {"music_venue", "Music venue", "Konzertort"}, {"planetarium", "Planetarium", "Planetarium"},
    {"hospital", "Hospital", "Krankenhaus"}, {"clinic", "Clinic", "Klinik"}, {"doctors", "Doctor", "Arztpraxis"}, {"doctor", "Doctor", "Arztpraxis"},
    {"dentist", "Dentist", "Zahnarzt"}, {"veterinary", "Vet", "Tierarzt"},
    {"doityourself", "DIY store", "Baumarkt"}, {"hardware", "Hardware store", "Eisenwaren"}, {"car_repair", "Garage", "Werkstatt"},
    {"car_parts", "Car parts", "Autoteile"}, {"tyres", "Tyres", "Reifen"}, {"caravan", "Motorhome dealer", "Wohnmobilhandel"},
    {"outdoor", "Outdoor shop", "Outdoor / Camping"}, {"camping", "Camping shop", "Campingbedarf"}, {"boat", "Boat shop", "Bootsbedarf"},
    {"ship_chandler", "Ship chandler", "Bootsbedarf"}, {"trade", "Building supplies", "Baustoffe"}, {"tool_hire", "Tool hire", "Werkzeugverleih"},
};
#define NKINDS ((int)(sizeof kinds / sizeof kinds[0]))

/* What each category asks the map for; %s is the "around" filter */
static const char * queries[PTDL_PL_CATS] = {
    "nwr(%s)[tourism~\"^(attraction|museum|viewpoint|gallery|zoo|theme_park|aquarium)$\"][name];"
    "nwr(%s)[historic~\"^(castle|monument|ruins|archaeological_site|fort|city_gate|monastery)$\"][name];",
    "nwr(%s)[amenity~\"^(restaurant|cafe|pub|biergarten|fast_food|ice_cream)$\"][name];",
    "nwr(%s)[tourism~\"^(caravan_site|camp_site)$\"];nwr(%s)[amenity~\"^(sanitary_dump_station|water_point)$\"];",
    "nwr(%s)[shop~\"^(supermarket|bakery|convenience|butcher|farm|gas|laundry)$\"];nwr(%s)[amenity~\"^(fuel|pharmacy|marketplace)$\"];",
    "nwr(%s)[amenity~\"^(theatre|cinema|arts_centre|music_venue|planetarium)$\"];",
    "nwr(%s)[amenity~\"^(hospital|clinic|doctors|dentist|pharmacy|veterinary)$\"];nwr(%s)[healthcare~\"^(hospital|clinic|doctor|dentist|pharmacy)$\"];",
    "nwr(%s)[shop~\"^(doityourself|hardware|car_repair|car_parts|tyres|caravan|outdoor|camping|boat|ship_chandler|trade|tool_hire)$\"];",
};

typedef struct { int wiki; int cat; double lat, lon; int radius_km; char tag[96]; } job_t;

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
    char note[NSERVERS][200];   /* for the log: what each server that could not finish said */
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

const char * ptdl_place_kind(int kind, bool german)
{
    if(kind < 0 || kind >= NKINDS) return "";
    return german ? kinds[kind].de : kinds[kind].en;
}

/* ---------- small helpers ---------- */

/* Copies and cuts at a character boundary */
static void put(char * dst, size_t size, const char * src)
{
    if(!src) { dst[0] = 0; return; }
    size_t n = strlen(src);
    if(n >= size) {
        n = size - 1;
        while(n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
    }
    memcpy(dst, src, n);
    dst[n] = 0;
}

static void add(char * dst, size_t size, const char * text)
{
    size_t n = strlen(dst);
    if(!text || !text[0] || n + 6 >= size) return;
    if(n) { put(dst + n, size - n, " · "); n = strlen(dst); }
    put(dst + n, size - n, text);
}

static const char * tag(const cJSON * tags, const char * key)
{
    const cJSON * v = cJSON_GetObjectItemCaseSensitive(tags, key);
    return cJSON_IsString(v) && v->valuestring[0] ? v->valuestring : NULL;
}

static bool is(const cJSON * tags, const char * key, const char * value)
{
    const char * v = tag(tags, key);
    return v && !strcmp(v, value);
}

typedef struct { char * p; size_t len; } buf_t;

static size_t on_data(char * p, size_t size, size_t n, void * ud)
{
    buf_t * b = ud;
    size_t len = size * n;
    if(b->len + len > MAX_BODY) return 0;
    char * q = realloc(b->p, b->len + len + 1);
    if(!q) return 0;
    b->p = q;
    memcpy(q + b->len, p, len);
    b->len += len;
    q[b->len] = 0;
    return len;
}

static bool flag(const bool * f)        /* one of the flags the main loop sets for the worker */
{
    pthread_mutex_lock(&wk.mu);
    bool v = *f;
    pthread_mutex_unlock(&wk.mu);
    return v;
}

/* Called by libcurl about once a second and whenever data moves; not 0 ends the transfer */
static int on_progress(void * ud, curl_off_t dt, curl_off_t dn, curl_off_t ut, curl_off_t un)
{
    (void)ud; (void)dt; (void)dn; (void)ut; (void)un;
    return flag(&wk.stop);
}

/* Returns the HTTP status, 0 when the request did not get that far */
static long http(const char * url, const char * post, buf_t * out, char * err, size_t errlen)
{
    CURL * c = curl_easy_init();
    long status = 0;
    if(!c) { snprintf(err, errlen, "no memory"); return 0; }
    curl_easy_setopt(c, CURLOPT_URL, url);
    curl_easy_setopt(c, CURLOPT_USERAGENT, USER_AGENT);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(c, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(c, CURLOPT_MAXREDIRS, 3L);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 15L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 45L);
    curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, on_progress);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, on_data);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, out);
    if(post) curl_easy_setopt(c, CURLOPT_POSTFIELDS, post);
    CURLcode rc = curl_easy_perform(c);
    if(rc == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    else snprintf(err, errlen, "%s", curl_easy_strerror(rc));
    curl_easy_cleanup(c);
    return status;
}

/* ---------- the map query ---------- */

static int by_rank(const void * a, const void * b)
{
    const ptdl_place_t * x = a, * y = b;
    if(x->notable != y->notable) return x->notable ? -1 : 1;
    return x->dist_km < y->dist_km ? -1 : x->dist_km > y->dist_km ? 1 : 0;
}

static void fill_info(ptdl_place_t * p, const cJSON * tags, int cat, bool de)
{
    char buf[96];
    const char * v;
    if((v = tag(tags, "cuisine"))) {
        put(buf, sizeof buf, v);
        for(char * c = buf; *c; c++) if(*c == ';') *c = ','; else if(*c == '_') *c = ' ';
        add(p->info, sizeof p->info, buf);
    }
    if(cat == 2) {
        const char * access = tag(tags, "access");
        if(access && (!strcmp(access, "private") || !strcmp(access, "no") || !strcmp(access, "permit") || !strcmp(access, "members")))
            add(p->info, sizeof p->info, de ? "nicht öffentlich" : "not public");
        if(is(tags, "caravans", "no")) add(p->info, sizeof p->info, de ? "keine Wohnmobile" : "no motorhomes");
        if((v = tag(tags, "sanitary_dump_station")) && strcmp(v, "no")) add(p->info, sizeof p->info, de ? "Entsorgung" : "dump station");
        if(is(tags, "drinking_water", "yes") || is(tags, "water_point", "yes")) add(p->info, sizeof p->info, de ? "Wasser" : "water");
        if((v = tag(tags, "power_supply")) && strcmp(v, "no")) add(p->info, sizeof p->info, de ? "Strom" : "power");
        if(is(tags, "toilets", "yes")) add(p->info, sizeof p->info, "WC");
        if((v = tag(tags, "shower")) && strcmp(v, "no")) add(p->info, sizeof p->info, de ? "Dusche" : "shower");
    }
    if(cat == 0 || cat == 2) {
        if(is(tags, "fee", "yes")) add(p->info, sizeof p->info, de ? "kostenpflichtig" : "fee");
        else if(is(tags, "fee", "no")) add(p->info, sizeof p->info, de ? "kostenlos" : "free");
    }
    if(is(tags, "fuel:lpg", "yes")) add(p->info, sizeof p->info, "LPG");
    if(cat == 5) {
        if(is(tags, "emergency", "yes")) add(p->info, sizeof p->info, de ? "Notaufnahme" : "emergency department");
        if((v = tag(tags, "healthcare:speciality"))) {
            put(buf, sizeof buf, v);
            for(char * c = buf; *c; c++) if(*c == ';') *c = ','; else if(*c == '_') *c = ' ';
            add(p->info, sizeof p->info, buf);
        }
    }
}

/* A query that ran into a limit of the server is answered with HTTP 200, no or only some elements and
 * a "remark" that says so. Such an answer is not taken; the remark goes to the caller. */
static bool parse_places(const char * body, const job_t * j, ptdl_place_t ** out, int * n_out, float * full_km, char * country,
                         char * remark, size_t remark_len)
{
    cJSON * root = cJSON_Parse(body);
    const cJSON * els = cJSON_GetObjectItemCaseSensitive(root, "elements"), * el;
    const cJSON * rem = cJSON_GetObjectItemCaseSensitive(root, "remark");
    if(cJSON_IsString(rem) && !strncmp(rem->valuestring, "runtime error", 13)) {
        put(remark, remark_len, rem->valuestring);
        for(char * c = remark; *c; c++) if((unsigned char)*c < ' ') *c = ' ';       /* one line in the log */
        cJSON_Delete(root);
        return false;
    }
    if(!cJSON_IsArray(els)) { cJSON_Delete(root); return false; }
    int total = cJSON_GetArraySize(els), n = 0;
    ptdl_place_t * items = calloc((size_t)(total ? total : 1), sizeof *items);
    if(!items) { cJSON_Delete(root); return false; }
    bool de = ptdl_info.german;
    cJSON_ArrayForEach(el, els) {
        const cJSON * tags = cJSON_GetObjectItemCaseSensitive(el, "tags"), * pos = cJSON_GetObjectItemCaseSensitive(el, "center");
        const char * cc = cJSON_IsObject(tags) ? tag(tags, "ISO3166-1") : NULL;
        if(cc && strlen(cc) == 2 && is(el, "type", "area")) { snprintf(country, 4, "%s", cc); continue; }
        if(!cJSON_IsObject(pos)) pos = el;
        const cJSON * lat = cJSON_GetObjectItemCaseSensitive(pos, "lat"), * lon = cJSON_GetObjectItemCaseSensitive(pos, "lon");
        if(!cJSON_IsObject(tags) || !cJSON_IsNumber(lat) || !cJSON_IsNumber(lon)) continue;
        if(!(fabs(lat->valuedouble) <= 90 && fabs(lon->valuedouble) <= 180)) continue;        /* not a position */
        ptdl_place_t * p = &items[n];
        memset(p, 0, sizeof *p);
        p->lat = lat->valuedouble;
        p->lon = lon->valuedouble;
        p->dist_km = (float)ptdl_geo_km(j->lat, j->lon, p->lat, p->lon);
        if(p->dist_km > j->radius_km) continue;
        p->kind = -1;
        static const char * keys[] = {"historic", "tourism", "amenity", "shop", "healthcare"};
        for(int k = 0; k < 5 && p->kind < 0; k++) {
            const char * v = tag(tags, keys[k]);
            for(int i = 0; v && i < NKINDS; i++) if(!strcmp(v, kinds[i].tag)) { p->kind = (int8_t)i; break; }
        }
        if(p->kind < 0) continue;
        const char * name = tag(tags, de ? "name:de" : "name:en");
        if(!name) name = tag(tags, "name");
        if(!name) name = tag(tags, "brand");
        if(!name) name = tag(tags, "operator");
        put(p->name, sizeof p->name, name);
        const char * street = tag(tags, "addr:street"), * no = tag(tags, "addr:housenumber"), * city = tag(tags, "addr:city");
        if(!street) street = tag(tags, "addr:place");
        char addr[240] = "";
        if(street || city) snprintf(addr, sizeof addr, "%.100s%s%.12s%s%.100s", street ? street : "", street && no ? " " : "", street && no ? no : "",
                                    street && city ? ", " : "", city ? city : "");
        put(p->addr, sizeof p->addr, addr);
        put(p->hours, sizeof p->hours, tag(tags, "opening_hours"));
        const char * v = tag(tags, "website");
        put(p->web, sizeof p->web, v ? v : tag(tags, "contact:website"));
        v = tag(tags, "phone");
        put(p->phone, sizeof p->phone, v ? v : tag(tags, "contact:phone"));
        put(p->wiki, sizeof p->wiki, tag(tags, "wikipedia"));
        p->notable = (j->cat == 0 && p->wiki[0]) || (j->cat == 5 && (is(tags, "amenity", "hospital") || is(tags, "healthcare", "hospital")));
        fill_info(p, tags, j->cat, de);
        n++;
    }
    cJSON_Delete(root);
    qsort(items, (size_t)n, sizeof *items, by_rank);
    /* Starred places are kept first, so the list is complete only up to the nearest place left out */
    *full_km = (float)j->radius_km;
    for(int i = PTDL_PL_MAX; i < n; i++) if(items[i].dist_km < *full_km) *full_km = items[i].dist_km;
    if(total >= OUT_LIMIT) *full_km = 0;
    if(n > PTDL_PL_MAX) n = PTDL_PL_MAX;
    *out = items;
    *n_out = n;
    return true;
}

static void fetch_places(const job_t * j)
{
    /* The server learns the position to about a kilometre; the radius is widened to make up for it */
    char around[64], q[1200], sel[900], err[80] = "";
    double lat = round(j->lat * 100) / 100, lon = round(j->lon * 100) / 100;
    snprintf(around, sizeof around, "around:%d,%.2f,%.2f", (j->radius_km + 1) * 1000, lat, lon);
    snprintf(sel, sizeof sel, queries[j->cat], around, around);
    /* Medical help also asks which country this is, for the numbers to call there */
    char where[120] = "";
    if(j->cat == 5) snprintf(where, sizeof where, "is_in(%.2f,%.2f)->.a;area.a[\"ISO3166-1\"][\"admin_level\"=\"2\"];out tags;", lat, lon);
    snprintf(q, sizeof q, "[out:json][timeout:25];(%s);out tags center %d;%s", sel, OUT_LIMIT, where);
    char * esc = curl_easy_escape(NULL, q, 0);
    size_t plen = strlen(esc ? esc : "") + 8;
    char * post = malloc(plen);
    bool ok = false, skipped = false, stopped = false, too_large = false;
    char note[NSERVERS][200] = {""};
    ptdl_place_t * items = NULL;
    int n = 0;
    float full_km = 0;
    char country[4] = "";
    const char * used = "";
    if(esc && post) {
        snprintf(post, plen, "data=%s", esc);
        const char * custom[1] = {ptdl_info.places_server};
        const char ** servers = ptdl_info.places_server[0] ? custom : default_servers;
        int ns = ptdl_info.places_server[0] ? 1 : NSERVERS;
        for(int i = 0; i < ns && !ok && !stopped; i++) {
            /* the position must not go to another server once nothing of it is shown any more */
            if(i && !flag(&wk.shown)) { skipped = true; break; }
            buf_t b = {0};
            char remark[140] = "";
            too_large = false;
            long status = http(servers[i], post, &b, err, sizeof err);
            if(status == 200 && b.p && parse_places(b.p, j, &items, &n, &full_km, country, remark, sizeof remark)) { ok = true; used = servers[i]; }
            else if(remark[0]) {
                /* Overpass says "Query timed out" or "Query run out of memory"; anything else is not about the search */
                too_large = strstr(remark, "timed out") || strstr(remark, "out of memory");
                const char * host = strstr(servers[i], "://");
                host = host ? host + 3 : servers[i];
                snprintf(note[i], sizeof note[i], "%.*s: %s", (int)strcspn(host, "/"), host, remark);
                snprintf(err, sizeof err, "no full answer");
            }
            else if(status) snprintf(err, sizeof err, status == 200 ? "unexpected answer" : "HTTP %ld", status);
            free(b.p);
            stopped = !ok && flag(&wk.stop);
        }
    }
    else snprintf(err, sizeof err, "no memory");
    curl_free(esc);
    free(post);
    pthread_mutex_lock(&wk.mu);
    wk.ok = ok;
    wk.skipped = skipped;
    wk.stopped = stopped;
    wk.items = items;
    wk.n = n;
    wk.full_km = full_km;
    wk.too_large = too_large;
    memcpy(wk.note, note, sizeof wk.note);
    snprintf(wk.country, sizeof wk.country, "%s", country);
    snprintf(wk.err, sizeof wk.err, "%s", err);
    const char * host = strstr(used, "://");
    snprintf(wk.server, sizeof wk.server, "%.*s", (int)strcspn(host ? host + 3 : used, "/"), host ? host + 3 : used);
    wk.done = true;
    pthread_mutex_unlock(&wk.mu);
}

/* ---------- Wikipedia ---------- */

static void fetch_wiki(const job_t * j)
{
    char lang[16] = "", url[600], err[80] = "";
    const char * colon = strchr(j->tag, ':');
    char * text = NULL;
    size_t ll = colon ? (size_t)(colon - j->tag) : 0;
    bool valid = ll >= 2 && ll < sizeof lang && colon[1];
    for(size_t i = 0; valid && i < ll; i++) valid = (j->tag[i] >= 'a' && j->tag[i] <= 'z') || j->tag[i] == '-';
    if(valid) {
        memcpy(lang, j->tag, ll);
        char * title = curl_easy_escape(NULL, colon + 1, 0);
        snprintf(url, sizeof url, "https://%s.wikipedia.org/w/api.php?action=query&prop=extracts&exintro=1&explaintext=1&exchars=900"
                 "&redirects=1&format=json&formatversion=2&titles=%s", lang, title ? title : "");
        curl_free(title);
        buf_t b = {0};
        long status = http(url, NULL, &b, err, sizeof err);
        if(status == 200 && b.p) {
            cJSON * root = cJSON_Parse(b.p);
            const cJSON * page = cJSON_GetArrayItem(cJSON_GetObjectItem(cJSON_GetObjectItem(root, "query"), "pages"), 0);
            const cJSON * ex = cJSON_GetObjectItem(page, "extract");
            if(cJSON_IsString(ex) && ex->valuestring[0]) text = strdup(ex->valuestring);
            cJSON_Delete(root);
        }
        else if(status) snprintf(err, sizeof err, "HTTP %ld", status);
        free(b.p);
    }
    pthread_mutex_lock(&wk.mu);
    wk.ok = text != NULL;
    wk.text = text;
    snprintf(wk.err, sizeof wk.err, "%s", err);
    wk.done = true;
    pthread_mutex_unlock(&wk.mu);
}

/* ---------- worker ---------- */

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
    char err[80], server[64], country[4], note[NSERVERS][200];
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
            ptdl_log("Places: the map server did not answer (%s); the next one is not asked, no places widget is shown", err);
        }
        else {
            c->state = PTDL_PL_ERROR;
            c->too_large = too_large;
            snprintf(c->err, sizeof c->err, "%s", err);
            ptdl_log("Places: the map server did not answer (%s)", err);
        }
        if(current) ptdl_ui_places_changed(j.cat);
    }
    start_next();
}
