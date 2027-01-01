/* The requests of places.c: the map query to OpenStreetMap (Overpass API) and the introduction of a
 * Wikipedia article, and the reading of the answers.
 *
 * This file sends what leaves the device. The privacy rules it follows are in the head of places.c: requests
 * only for a places widget, the position rounded, a further server only while one is shown, and Wikipedia gets
 * a title only. */
#include "places_fetch.h"
#include <cjson/cJSON.h>
#include <curl/curl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define USER_AGENT "PiTouchDisplayLight/" PTDL_VERSION " (https://github.com/wolkstein/PiTouchDisplayLight)"
#define MAX_BODY   (4u << 20)
#define OUT_LIMIT  400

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

const char * ptdl_place_kind(int kind, bool german)
{
    if(kind < 0 || kind >= NKINDS) return "";
    return german ? kinds[kind].de : kinds[kind].en;
}

/* ---------- small helpers ---------- */

/* Copies and cuts at a character boundary */
void put(char * dst, size_t size, const char * src)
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

typedef struct { char * p; size_t len; char type[48]; } buf_t;  /* type: the content type, for the log */

/* For the log: what a server sent may repeat the request, and with it the position. So no digit of it goes
 * there, and nothing that is not printable ASCII. */
static void for_log(char * dst, size_t size, const char * src, size_t len)
{
    size_t n = 0;
    for(; n < len && n + 1 < size; n++) {
        unsigned char c = (unsigned char)src[n];
        dst[n] = c >= '0' && c <= '9' ? '#' : c >= ' ' && c <= '~' ? (char)c : ' ';
    }
    dst[n] = 0;
}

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

/* Called by libcurl about once a second and whenever data moves; not 0 ends the transfer */
static int on_progress(void * ud, curl_off_t dt, curl_off_t dn, curl_off_t ut, curl_off_t un)
{
    (void)ud; (void)dt; (void)dn; (void)ut; (void)un;
    return places_stop();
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
    if(rc == CURLE_OK) {
        char * type = NULL;                     /* belongs to the handle */
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
        curl_easy_getinfo(c, CURLINFO_CONTENT_TYPE, &type);
        if(type) for_log(out->type, sizeof out->type, type, strlen(type));
    }
    else snprintf(err, errlen, "%s", curl_easy_strerror(rc));
    curl_easy_cleanup(c);
    return status;
}

/* ---------- the map query ---------- */

int by_rank(const void * a, const void * b)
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
        for_log(remark, remark_len, remark, strlen(remark));
        cJSON_Delete(root);
        return false;
    }
    if(!cJSON_IsArray(els)) { cJSON_Delete(root); return false; }
    int total = cJSON_GetArraySize(els), n = 0;
    ptdl_place_t * items = calloc((size_t)(total ? total : 1), sizeof *items);
    if(!items) { cJSON_Delete(root); return false; }
    bool de = ptdl_info.lang == PTDL_LANG_DE;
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

void places_fetch_map(const job_t * j, places_result_t * r)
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
    char note[NSERVERS][320] = {""};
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
            if(i && !places_shown()) { skipped = true; break; }
            buf_t b = {0};
            char remark[140] = "";
            too_large = false;
            long status = http(servers[i], post, &b, err, sizeof err);
            if(status == 200 && b.p && parse_places(b.p, j, &items, &n, &full_km, country, remark, sizeof remark)) { ok = true; used = servers[i]; }
            else {
                char why[240];                          /* for the log: why this server gave no list */
                if(remark[0]) {
                    /* Overpass says "Query timed out" or "Query run out of memory"; anything else is not about the search */
                    too_large = strstr(remark, "timed out") || strstr(remark, "out of memory");
                    snprintf(why, sizeof why, "%s", remark);
                    snprintf(err, sizeof err, "no full answer");
                }
                else if(status == 200) {
                    char start[81];
                    for_log(start, sizeof start, b.p ? b.p : "", b.len);
                    snprintf(why, sizeof why, "HTTP 200, %zu bytes, type %s, begins \"%s\"", b.len, b.type[0] ? b.type : "not named", start);
                    snprintf(err, sizeof err, "unexpected answer");
                }
                else {
                    if(status) snprintf(err, sizeof err, "HTTP %ld", status);
                    snprintf(why, sizeof why, "%s", err);
                }
                /* a request broken off by us is not the server's failure */
                if(status || !places_stop()) {
                    const char * host = strstr(servers[i], "://");
                    host = host ? host + 3 : servers[i];
                    snprintf(note[i], sizeof note[i], "%.*s: %s", (int)strcspn(host, "/"), host, why);
                }
            }
            free(b.p);
            stopped = !ok && places_stop();
        }
    }
    else snprintf(err, sizeof err, "no memory");
    curl_free(esc);
    free(post);
    r->ok = ok;
    r->skipped = skipped;
    r->stopped = stopped;
    r->items = items;
    r->n = n;
    r->full_km = full_km;
    r->too_large = too_large;
    memcpy(r->note, note, sizeof r->note);
    snprintf(r->country, sizeof r->country, "%s", country);
    snprintf(r->err, sizeof r->err, "%s", err);
    const char * host = strstr(used, "://");
    snprintf(r->server, sizeof r->server, "%.*s", (int)strcspn(host ? host + 3 : used, "/"), host ? host + 3 : used);
}

/* ---------- Wikipedia ---------- */

char * places_fetch_article(const job_t * j, char * why, size_t whylen)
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
    snprintf(why, whylen, "%s", err);
    return text;
}
