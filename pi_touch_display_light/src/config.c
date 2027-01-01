/* Reads the app options that Home Assistant writes to /data/options.json. */
#include "ptdl.h"
#include <cjson/cJSON.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* What belongs to a language as such */
static const struct { const char * code; bool decimal_comma; } langs[] = {
    [PTDL_LANG_EN] = {"en", false},
    [PTDL_LANG_DE] = {"de", true},
};
_Static_assert(sizeof langs / sizeof langs[0] == PTDL_LANG_N, "a language without an entry in langs[]");

/* An unknown code is English */
static int lang_of(const char * code)
{
    for(int i = 0; i < PTDL_LANG_N; i++) if(!strcmp(code, langs[i].code)) return i;
    return PTDL_LANG_EN;
}

const char * ptdl_tr(const ptdl_text_t t)
{
    return t[ptdl_info.lang] ? t[ptdl_info.lang] : t[PTDL_LANG_EN];
}

bool ptdl_decimal_comma(void)
{
    return langs[ptdl_info.lang].decimal_comma;
}

const char * ptdl_lang_code(void)
{
    return langs[ptdl_info.lang].code;
}

uint32_t ptdl_color_parse(const char * s, uint32_t fallback)
{
    static const struct { const char * name; uint32_t rgb; } names[] = {
        {"red", 0xe5484d}, {"rot", 0xe5484d}, {"orange", 0xf08c2e}, {"yellow", 0xf2c94c}, {"gelb", 0xf2c94c},
        {"green", 0x3fb950}, {"gruen", 0x3fb950}, {"grün", 0x3fb950}, {"cyan", 0x39c5cf}, {"blue", 0x4a9eff},
        {"blau", 0x4a9eff}, {"purple", 0xa371f7}, {"lila", 0xa371f7}, {"pink", 0xf778ba}, {"white", 0xf0f3f6},
        {"weiss", 0xf0f3f6}, {"weiß", 0xf0f3f6}, {"grey", 0x8b949e}, {"gray", 0x8b949e}, {"grau", 0x8b949e},
    };
    if(!s) return fallback;
    while(isspace((unsigned char)*s)) s++;
    char buf[24];
    snprintf(buf, sizeof buf, "%s", s);
    for(char * e = buf + strlen(buf); e > buf && isspace((unsigned char)e[-1]);) *--e = 0;
    if(buf[0] == '#' && strlen(buf) == 7) {
        char * end;
        unsigned long v = strtoul(buf + 1, &end, 16);
        if(!*end) return (uint32_t)v;
    }
    for(size_t i = 0; i < sizeof names / sizeof names[0]; i++) if(!strcasecmp(buf, names[i].name)) return names[i].rgb;
    if(buf[0]) ptdl_log("Options: unknown colour \"%s\"", buf);
    return fallback;
}

static void copy_str(const cJSON * obj, const char * key, char * out, size_t len)
{
    const cJSON * v = cJSON_GetObjectItem(obj, key);
    if(cJSON_IsString(v)) snprintf(out, len, "%s", v->valuestring);
}

/* An entity id: white space typed or pasted around it does not belong to it */
static void copy_id(const cJSON * obj, const char * key, char * out, size_t len)
{
    const cJSON * v = cJSON_GetObjectItem(obj, key);
    if(!cJSON_IsString(v)) return;
    const char * s = v->valuestring;
    while(isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while(n && isspace((unsigned char)s[n - 1])) n--;
    snprintf(out, len, "%.*s", (int)n, s);
}

static bool get_num(const cJSON * obj, const char * key, double * out)
{
    const cJSON * v = cJSON_GetObjectItem(obj, key);
    if(!cJSON_IsNumber(v)) return false;
    *out = v->valuedouble;
    return true;
}

/* "0:red, 20:yellow, 40:green": each colour applies from its value up to the next one */
static void parse_zones(ptdl_widget_t * w, const char * s)
{
    while(*s && w->nzones < PTDL_MAX_ZONES) {
        char * end;
        double from = strtod(s, &end);
        if(end == s || *end != ':') { ptdl_log("Options: cannot read zones \"%s\" of %s", s, w->entity); return; }
        const char * c = end + 1;
        size_t n = strcspn(c, ",;");
        char col[24];
        snprintf(col, sizeof col, "%.*s", (int)(n < sizeof col - 1 ? n : sizeof col - 1), c);
        w->zones[w->nzones].from = from;
        w->zones[w->nzones].color = ptdl_color_parse(col, 0x8b949e);
        w->nzones++;
        s = c + n;
        while(*s == ',' || *s == ';' || isspace((unsigned char)*s)) s++;
    }
    for(int i = 1; i < w->nzones; i++)        /* keep them ordered */
        for(int k = i; k > 0 && w->zones[k].from < w->zones[k - 1].from; k--) {
            ptdl_zone_t t = w->zones[k]; w->zones[k] = w->zones[k - 1]; w->zones[k - 1] = t;
        }
}

/* The index of a tab by its name, adding it when it is new. Names are compared as they are stored:
 * cut to the size of the table, between two UTF-8 characters. */
static int tab_index(const char * name)
{
    char key[sizeof ptdl_info.tabs[0]];
    size_t n = strlen(name);
    if(n >= sizeof key) for(n = sizeof key - 1; n && (name[n] & 0xc0) == 0x80;) n--;
    snprintf(key, sizeof key, "%.*s", (int)n, name);
    for(int i = 0; i < ptdl_info.ntabs; i++) if(!strcmp(ptdl_info.tabs[i], key)) return i;
    if(ptdl_info.ntabs >= PTDL_MAX_TABS) return 0;
    snprintf(ptdl_info.tabs[ptdl_info.ntabs], sizeof ptdl_info.tabs[0], "%s", key);    /* tab used but not listed */
    return ptdl_info.ntabs++;
}

static bool parse_widget(const cJSON * j, ptdl_widget_t * w, bool footer)
{
    static const char * types[] = {"weather", "gauge", "bar", "value", "switch", "weather_compact", "energy", "trip", "places", "aferiy_p280"};
    memset(w, 0, sizeof *w);
    w->min = 0; w->max = 100; w->decimals = -1; w->color = 0x4a9eff;
    copy_id(j, "entity", w->entity, sizeof w->entity);
    copy_str(j, "name", w->name, sizeof w->name);
    copy_id(j, "location", w->location, sizeof w->location);
    copy_str(j, "unit", w->unit, sizeof w->unit);
    char buf[128] = "";
    if(footer) { w->type = PTDL_W_SWITCH; w->tab = -1; }
    else {
        copy_str(j, "type", buf, sizeof buf);
        int t = -1;
        for(size_t i = 0; i < sizeof types / sizeof types[0]; i++) if(!strcmp(buf, types[i])) t = (int)i;
        if(t < 0) { ptdl_log("Options: unknown widget type \"%s\" for %s", buf, w->entity); return false; }
        w->type = (ptdl_wtype_t)t;
        buf[0] = 0;
        copy_str(j, "tab", buf, sizeof buf);
        w->tab = tab_index(buf[0] ? buf : (ptdl_info.ntabs ? ptdl_info.tabs[0] : "Panel"));
        buf[0] = 0;
        copy_str(j, "size", buf, sizeof buf);
        w->div = !strcmp(buf, "full") ? 1 : !strcmp(buf, "third") ? 3 : !strcmp(buf, "quarter") ? 4 : 2;
        if(w->type == PTDL_W_WEATHER || w->type == PTDL_W_ENERGY || w->type == PTDL_W_WEATHER_COMPACT || w->type == PTDL_W_AFERIY_P280) w->div = 1;
    }
    if(w->type == PTDL_W_PLACES) {              /* position: the home zone unless another entity is named */
        w->div = 1;
        if(!w->entity[0]) snprintf(w->entity, sizeof w->entity, "zone.home");
    }
    if(w->type == PTDL_W_TRIP && w->div > 2) w->div = 2;       /* needs room for its two buttons */
    if(!w->entity[0] && w->type != PTDL_W_ENERGY) { ptdl_log("Options: entry without entity ignored"); return false; }
    get_num(j, "price", &w->price);
    snprintf(w->currency, sizeof w->currency, "€");
    copy_str(j, "currency", w->currency, sizeof w->currency);
    get_num(j, "min", &w->min);
    get_num(j, "max", &w->max);
    if(w->max <= w->min) w->max = w->min + 1;
    double d;
    if(get_num(j, "hold", &d)) {
        double hold = d < 0 ? 0 : d > 5 ? 5 : d;
        if(hold != d && w->type == PTDL_W_SWITCH) ptdl_log("Options: the hold time of %s is %g, outside 0 to 5, using %g", w->entity, d, hold);
        w->hold_ms = (int)(hold * 1000 + 0.5);
    }
    else if(w->type == PTDL_W_SWITCH && cJSON_HasObjectItem(j, "hold"))
        ptdl_log("Options: the hold time of %s is not a number, the button acts on a tap", w->entity);
    if(get_num(j, "decimals", &d) && d >= 0 && d <= 4) w->decimals = (int)d;
    buf[0] = 0;
    copy_str(j, "color", buf, sizeof buf);
    if(buf[0]) w->color = ptdl_color_parse(buf, w->color);
    buf[0] = 0;
    copy_str(j, "zones", buf, sizeof buf);
    if(buf[0]) parse_zones(w, buf);
    return true;
}

static cJSON * read_json(const char * path, bool complain)
{
    FILE * f = fopen(path, "rb");
    if(!f) { if(complain) ptdl_log("Options: cannot read %s (%s), using defaults", path, strerror(errno)); return NULL; }
    char * buf = NULL;
    size_t len = 0, cap = 0, n;
    do {
        if(len + 4096 + 1 > cap) { cap = cap ? cap * 2 : 8192; buf = realloc(buf, cap); if(!buf) break; }
        n = fread(buf + len, 1, 4096, f);
        len += n;
    } while(n > 0);
    fclose(f);
    cJSON * j = NULL;
    if(buf) { buf[len] = 0; j = cJSON_Parse(buf); free(buf); }
    if(!j) ptdl_log("Options: %s is not valid JSON, ignoring it", path);
    return j;
}

/* The panel layout. It starts as a copy of the app options and is replaced by the file the
 * built-in editor writes, so the layout can change without restarting the app. */
static const char * panel_keys[] = {"language", "tabs", "widgets", "footer", "footer_columns", "screen_off_minutes"};
static cJSON * panel;
static cJSON * options_panel;       /* what the app options say, kept as fallback */

static const char * panel_file(void)
{
    const char * p = getenv("PTDL_PANEL_FILE");
    return p ? p : "/data/panel.json";
}

static void apply_panel(const cJSON * j)
{
    ptdl_info.ntabs = ptdl_info.nwidgets = ptdl_info.nfooter = ptdl_info.footer_columns = ptdl_info.screen_off_minutes = 0;
    char lang[8] = "";
    copy_str(j, "language", lang, sizeof lang);
    ptdl_info.lang = lang_of(lang);
    const cJSON * it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "tabs"))
        if(cJSON_IsString(it) && it->valuestring[0]) tab_index(it->valuestring);
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "widgets"))
        if(ptdl_info.nwidgets < PTDL_MAX_WIDGETS && parse_widget(it, &ptdl_info.widgets[ptdl_info.nwidgets], false)) ptdl_info.nwidgets++;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(j, "footer"))
        if(ptdl_info.nfooter < PTDL_MAX_FOOTER && parse_widget(it, &ptdl_info.footer[ptdl_info.nfooter], true)) ptdl_info.nfooter++;
    double cols, off;
    if(get_num(j, "screen_off_minutes", &off) && off >= 0 && off <= 720) ptdl_info.screen_off_minutes = (int)off;
    if(get_num(j, "footer_columns", &cols) && cols >= 1 && cols <= 6) ptdl_info.footer_columns = (int)cols;
    ptdl_log("Layout: %d tab(s), %d widget(s), %d footer button(s)", ptdl_info.ntabs, ptdl_info.nwidgets, ptdl_info.nfooter);
}

/* Call only while no widget holds UI objects (before ptdl_ui_create or after ptdl_ui_destroy) */
void ptdl_config_reload_panel(void)
{
    cJSON * saved = read_json(panel_file(), false);
    if(saved && !cJSON_IsObject(saved)) { cJSON_Delete(saved); saved = NULL; }
    cJSON_Delete(panel);
    if(saved) { panel = saved; ptdl_log("Layout: from the editor (%s)", panel_file()); }
    else { panel = cJSON_Duplicate(options_panel, true); ptdl_log("Layout: from the app options"); }
    if(!cJSON_GetArraySize(cJSON_GetObjectItem(panel, "widgets"))) {      /* nothing configured: weather of the default forecast entity */
        cJSON_DeleteItemFromObject(panel, "tabs");
        cJSON_DeleteItemFromObject(panel, "widgets");
        cJSON_AddItemToObject(panel, "tabs", cJSON_Parse("[\"Weather\"]"));
        cJSON_AddItemToObject(panel, "widgets", cJSON_Parse("[{\"tab\":\"Weather\",\"type\":\"weather\",\"entity\":\"weather.forecast_home\"}]"));
    }
    apply_panel(panel);
}

void ptdl_config_load(const char * path)
{
    cJSON * j = read_json(path, true);
    options_panel = cJSON_CreateObject();
    if(j) {
        copy_str(j, "drm_device", ptdl_info.drm_device, sizeof ptdl_info.drm_device);
        copy_str(j, "touch_device", ptdl_info.touch_device, sizeof ptdl_info.touch_device);
        copy_str(j, "places_server", ptdl_info.places_server, sizeof ptdl_info.places_server);
        ptdl_info.hardware_test = cJSON_IsTrue(cJSON_GetObjectItem(j, "hardware_test"));
        for(size_t i = 0; i < sizeof panel_keys / sizeof panel_keys[0]; i++) {
            cJSON * v = cJSON_DetachItemFromObject(j, panel_keys[i]);
            if(v) cJSON_AddItemToObject(options_panel, panel_keys[i], v);
        }
        cJSON_Delete(j);
    }
    ptdl_config_reload_panel();
}

char * ptdl_config_panel_json(void)
{
    return panel ? cJSON_PrintUnformatted(panel) : NULL;
}

/* Stores a layout sent by the editor. Returns 0 when it was valid and written. */
int ptdl_config_panel_save(const char * json, size_t len)
{
    cJSON * j = cJSON_ParseWithLength(json, len);
    if(!cJSON_IsObject(j)) { cJSON_Delete(j); return -1; }
    char * out = cJSON_Print(j), tmp[256];
    cJSON_Delete(j);
    if(!out) return -1;
    snprintf(tmp, sizeof tmp, "%s.tmp", panel_file());
    FILE * f = fopen(tmp, "wb");
    int r = -1;
    if(f) {
        r = fputs(out, f) >= 0 ? 0 : -1;
        if(fclose(f) != 0) r = -1;
        if(r == 0 && rename(tmp, panel_file()) != 0) r = -1;
    }
    if(r != 0) ptdl_log("Layout: cannot write %s (%s)", panel_file(), strerror(errno));
    cJSON_free(out);
    return r;
}

/* ---------- trip meters: their state is kept in its own file, keyed by entity and label ---------- */

static cJSON * trips;

static const char * trip_file(void)
{
    const char * p = getenv("PTDL_TRIP_FILE");
    return p ? p : "/data/trips.json";
}

static void trip_key(const ptdl_widget_t * w, char * out, size_t len)
{
    snprintf(out, len, "%s|%s", w->entity, w->name);
}

/* A time or a number of seconds from the trip file; 0, as if it were missing, when it is none */
static double trip_seconds(const cJSON * j, const char * key)
{
    double v;
    if(!get_num(j, key, &v)) return 0;
    if(v >= 0 && v < PTDL_TIME_END) return v;
    ptdl_log("Trip meter: \"%s\" in %s is out of range, ignored", key, trip_file());
    return 0;
}

void ptdl_trip_load(ptdl_widget_t * w)
{
    if(!trips) {
        trips = read_json(trip_file(), false);
        if(!cJSON_IsObject(trips)) { cJSON_Delete(trips); trips = cJSON_CreateObject(); }
    }
    char key[200];
    trip_key(w, key, sizeof key);
    const cJSON * j = cJSON_GetObjectItemCaseSensitive(trips, key);
    memset(&w->trip, 0, sizeof w->trip);
    w->trip.price = w->price;
    if(!j) return;
    double v;
    if(get_num(j, "state", &v) && v >= 0 && v <= 2) w->trip.state = (ptdl_trip_state_t)(int)v;
    get_num(j, "acc", &w->trip.acc);
    get_num(j, "base", &w->trip.base);
    if(get_num(j, "last", &w->trip.last)) w->trip.has_last = true;
    w->trip.since = (time_t)trip_seconds(j, "since");
    w->trip.elapsed = (long)trip_seconds(j, "elapsed");
    w->trip.from = (time_t)trip_seconds(j, "from");
    if(w->price > 0 && get_num(j, "price", &v) && v >= 0) w->trip.price = v;
}

void ptdl_trip_save(const ptdl_widget_t * w)
{
    if(!trips) trips = cJSON_CreateObject();
    char key[200], tmp[256];
    trip_key(w, key, sizeof key);
    cJSON * j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "state", w->trip.state);
    cJSON_AddNumberToObject(j, "acc", w->trip.acc);
    cJSON_AddNumberToObject(j, "base", w->trip.base);
    if(w->trip.has_last) cJSON_AddNumberToObject(j, "last", w->trip.last);
    cJSON_AddNumberToObject(j, "since", (double)w->trip.since);
    cJSON_AddNumberToObject(j, "elapsed", (double)w->trip.elapsed);
    cJSON_AddNumberToObject(j, "from", (double)w->trip.from);
    cJSON_AddNumberToObject(j, "price", w->trip.price);
    cJSON_DeleteItemFromObjectCaseSensitive(trips, key);
    cJSON_AddItemToObject(trips, key, j);
    char * out = cJSON_Print(trips);
    if(!out) return;
    snprintf(tmp, sizeof tmp, "%s.tmp", trip_file());
    FILE * f = fopen(tmp, "wb");
    bool ok = f && fputs(out, f) >= 0;
    if(f && fclose(f) != 0) ok = false;
    if(!ok || rename(tmp, trip_file()) != 0) ptdl_log("Trip meter: cannot write %s (%s)", trip_file(), strerror(errno));
    cJSON_free(out);
}
