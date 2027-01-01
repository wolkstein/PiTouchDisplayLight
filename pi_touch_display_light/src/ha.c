/* Home Assistant connection: WebSocket API through the Supervisor proxy, live entity states, service calls. */
#define _GNU_SOURCE
#include "ptdl.h"
#include <cjson/cJSON.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ptdl_entity_t entities[PTDL_MAX_ENTITIES];
static int nentities;

static ptdl_ws_t ws = {.fd = -1};
static ptdl_ha_state_t state = PTDL_HA_OFFLINE;
static const char * token;
static uint32_t try_ms, try_wait_ms;        /* last connection attempt or refused login, and the pause after it */
static uint32_t last_rx_ms, last_ping_ms;
static int next_id, id_config, id_entities;
static int id_fc[PTDL_MAX_ENTITIES][2];     /* forecast subscriptions: hourly, daily */
static bool drop;                           /* close the connection after the current message */

/* Connecting happens in a helper thread: name lookup and handshake can block for many seconds while
 * Home Assistant or the Supervisor restart, and the main loop must keep drawing and reacting to signals. */
static struct {
    pthread_mutex_t mu;
    bool running, done, ok;
    ptdl_ws_t ws;
    char host[128], port[16], path[128];
} conn = {.mu = PTHREAD_MUTEX_INITIALIZER};

static void * connect_thread(void * arg)
{
    ptdl_ws_t w;
    int r = ptdl_ws_open(&w, conn.host, conn.port, conn.path);
    pthread_mutex_lock(&conn.mu);
    conn.ws = w;
    conn.ok = r == 0;
    conn.done = true;
    pthread_mutex_unlock(&conn.mu);
    return NULL;
}

ptdl_energy_t ptdl_energy;
static time_t parse_time(const char * s);
static bool want_energy;
static int id_prefs, id_stats, id_states;
static char * ent_json;                     /* entity list for the editor */
static bool ent_pending;
static uint32_t energy_ms;                  /* when the statistics were last asked for */
static struct { char stat[128]; ptdl_ekind_t kind; } esrc[16];
static int nesrc;

ptdl_entity_t * ptdl_entity_get(const char * id)
{
    for(int i = 0; i < nentities; i++) if(!strcmp(entities[i].id, id)) return &entities[i];
    return NULL;
}

/* VALID_ENTITY_ID of homeassistant/core.py. Home Assistant refuses the whole subscription when one
 * id in it does not match, so such an id must not get in. */
static bool valid_id(const char * id)
{
    const char * dot = strchr(id, '.');
    if(id[strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789_.")] || strstr(id, "__")) return false;
    if(!dot || strchr(dot + 1, '.') || dot == id || !dot[1]) return false;      /* one dot, two parts */
    return id[0] != '_' && dot[-1] != '_' && dot[1] != '_' && id[strlen(id) - 1] != '_';
}

static ptdl_entity_t * entity_add(const char * id)
{
    ptdl_entity_t * e = ptdl_entity_get(id);
    if(e || !id[0]) return e;
    if(!valid_id(id)) { ptdl_log("Layout: \"%s\" is not a valid entity id, ignored", id); return NULL; }
    if(nentities >= PTDL_MAX_ENTITIES) {
        ptdl_log("Layout: the panel can watch %d entities, \"%s\" is one too many and is left out", PTDL_MAX_ENTITIES, id);
        return NULL;
    }
    e = &entities[nentities++];
    snprintf(e->id, sizeof e->id, "%s", id);
    return e;
}

bool ptdl_entity_attr_num(const ptdl_entity_t * e, const char * key, double * out)
{
    const cJSON * v = e && e->attrs ? cJSON_GetObjectItem(e->attrs, key) : NULL;
    if(!cJSON_IsNumber(v)) return false;
    *out = v->valuedouble;
    return true;
}

const char * ptdl_entity_attr_str(const ptdl_entity_t * e, const char * key)
{
    const cJSON * v = e && e->attrs ? cJSON_GetObjectItem(e->attrs, key) : NULL;
    return cJSON_IsString(v) ? v->valuestring : NULL;
}

static void set_state(ptdl_ha_state_t s)
{
    if(s == state) return;
    state = s;
    ptdl_ui_ha_state(s);
}

static void send_json(cJSON * j)
{
    char * s = cJSON_PrintUnformatted(j);
    if(s && ptdl_ws_send(&ws, s) != 0) drop = true;
    cJSON_free(s);
    cJSON_Delete(j);
}

static cJSON * command(const char * type, int * id_out)
{
    cJSON * j = cJSON_CreateObject();
    int id = ++next_id;
    cJSON_AddNumberToObject(j, "id", id);
    cJSON_AddStringToObject(j, "type", type);
    if(id_out) *id_out = id;
    return j;
}

static void energy_source(const cJSON * obj, const char * key, ptdl_ekind_t kind)
{
    const cJSON * v = cJSON_GetObjectItem(obj, key);
    if(!cJSON_IsString(v) || !v->valuestring[0] || nesrc >= (int)(sizeof esrc / sizeof esrc[0])) return;
    snprintf(esrc[nesrc].stat, sizeof esrc[0].stat, "%s", v->valuestring);
    esrc[nesrc++].kind = kind;
    ptdl_energy.has[kind] = true;
}

static time_t local_midnight(time_t t, int add_days, bool first_of_month)
{
    struct tm tm;
    if(!localtime_r(&t, &tm)) return 0;
    tm.tm_hour = tm.tm_min = tm.tm_sec = 0;
    tm.tm_isdst = -1;
    if(first_of_month) tm.tm_mday = 1;
    tm.tm_mday += add_days;
    return mktime(&tm);
}

static void request_energy(void)
{
    energy_ms = ptdl_uptime_ms();
    if(!nesrc) return;
    time_t now = time(NULL), month = local_midnight(now, 0, true), week = local_midnight(now, -6, false);
    time_t start = month < week ? month : week;
    struct tm tm;
    gmtime_r(&start, &tm);
    char iso[40];
    strftime(iso, sizeof iso, "%Y-%m-%dT%H:%M:%S+00:00", &tm);
    cJSON * j = command("recorder/statistics_during_period", &id_stats);
    cJSON_AddStringToObject(j, "start_time", iso);
    cJSON_AddStringToObject(j, "period", "day");
    cJSON * ids = cJSON_AddArrayToObject(j, "statistic_ids");
    for(int i = 0; i < nesrc; i++) cJSON_AddItemToArray(ids, cJSON_CreateString(esrc[i].stat));
    cJSON * types = cJSON_AddArrayToObject(j, "types");
    cJSON_AddItemToArray(types, cJSON_CreateString("change"));
    cJSON_AddStringToObject(cJSON_AddObjectToObject(j, "units"), "energy", "kWh");
    send_json(j);
}

static void apply_energy_prefs(const cJSON * res)
{
    nesrc = 0;
    memset(&ptdl_energy, 0, sizeof ptdl_energy);
    const cJSON * src, * it;
    cJSON_ArrayForEach(src, cJSON_GetObjectItem(res, "energy_sources")) {
        const cJSON * t = cJSON_GetObjectItem(src, "type");
        const char * type = cJSON_IsString(t) ? t->valuestring : "";
        if(!strcmp(type, "solar")) energy_source(src, "stat_energy_from", PTDL_E_SOLAR);
        else if(!strcmp(type, "battery")) {
            energy_source(src, "stat_energy_from", PTDL_E_BAT_OUT);
            energy_source(src, "stat_energy_to", PTDL_E_BAT_IN);
        }
        else if(!strcmp(type, "grid")) {
            energy_source(src, "stat_energy_from", PTDL_E_GRID_IN);
            energy_source(src, "stat_energy_to", PTDL_E_GRID_OUT);
            cJSON_ArrayForEach(it, cJSON_GetObjectItem(src, "flow_from")) energy_source(it, "stat_energy_from", PTDL_E_GRID_IN);
            cJSON_ArrayForEach(it, cJSON_GetObjectItem(src, "flow_to")) energy_source(it, "stat_energy_to", PTDL_E_GRID_OUT);
        }
    }
    ptdl_log("Home Assistant: energy dashboard has %d source(s) the panel can show", nesrc);
    if(nesrc) request_energy();
    else { ptdl_energy.loaded = true; ptdl_ui_energy_changed(); }
}

static void apply_energy_stats(const cJSON * res)
{
    time_t now = time(NULL), month = local_midnight(now, 0, true), week = local_midnight(now, -6, false);
    ptdl_energy.day0 = month < week ? month : week;
    memset(ptdl_energy.kwh, 0, sizeof ptdl_energy.kwh);
    int today = (int)((local_midnight(now, 0, false) - ptdl_energy.day0 + 43200) / 86400);
    if(today >= PTDL_E_DAYS) today = PTDL_E_DAYS - 1;
    ptdl_energy.ndays = today + 1;
    ptdl_energy.month_first = (int)((month - ptdl_energy.day0 + 43200) / 86400);
    for(int i = 0; i < nesrc; i++) {
        const cJSON * it;
        cJSON_ArrayForEach(it, cJSON_GetObjectItem(res, esrc[i].stat)) {
            const cJSON * st = cJSON_GetObjectItem(it, "start"), * ch = cJSON_GetObjectItem(it, "change");
            if(!cJSON_IsNumber(ch)) continue;
            double s = cJSON_IsNumber(st) ? st->valuedouble / 1000 : 0;       /* milliseconds; or a text, in older versions */
            time_t t = s > 0 && s < PTDL_TIME_END ? (time_t)s : cJSON_IsString(st) ? parse_time(st->valuestring) : 0;
            int d = (int)((local_midnight(t, 0, false) - ptdl_energy.day0 + 43200) / 86400);
            if(t && d >= 0 && d <= today) ptdl_energy.kwh[esrc[i].kind][d] += ch->valuedouble;
        }
    }
    ptdl_energy.loaded = true;
    ptdl_ui_energy_changed();
}

static void subscribe_all(void)
{
    send_json(command("get_config", &id_config));
    cJSON * j = command("subscribe_entities", &id_entities);
    cJSON * ids = cJSON_AddArrayToObject(j, "entity_ids");
    for(int i = 0; i < nentities; i++) cJSON_AddItemToArray(ids, cJSON_CreateString(entities[i].id));
    send_json(j);
    for(int i = 0; i < nentities; i++) {
        id_fc[i][0] = id_fc[i][1] = 0;
        if(strncmp(entities[i].id, "weather.", 8) != 0) continue;
        for(int k = 0; k < 2; k++) {
            j = command("weather/subscribe_forecast", &id_fc[i][k]);
            cJSON_AddStringToObject(j, "entity_id", entities[i].id);
            cJSON_AddStringToObject(j, "forecast_type", k ? "daily" : "hourly");
            send_json(j);
        }
    }
}

/* "2026-12-27T03:00:00+01:00" -> UTC seconds; 0 when the text is no such time or a field is out of its range.
 * The widths keep sscanf from overflowing an int. */
static time_t parse_time(const char * s)
{
    struct tm tm = {0};
    int off_h = 0, off_m = 0;
    if(!s || sscanf(s, "%9d-%9d-%9dT%9d:%9d:%9d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min, &tm.tm_sec) < 5) return 0;
    if(tm.tm_year < 1970 || tm.tm_year > 9999 || tm.tm_mon < 1 || tm.tm_mon > 12 || tm.tm_mday < 1 || tm.tm_mday > 31
       || tm.tm_hour < 0 || tm.tm_hour > 23 || tm.tm_min < 0 || tm.tm_min > 59 || tm.tm_sec < 0 || tm.tm_sec > 60) return 0;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    time_t t = timegm(&tm);
    const char * z = strlen(s) > 19 ? strpbrk(s + 19, "+-") : NULL;
    if(z && sscanf(z + 1, "%9d:%9d", &off_h, &off_m) >= 1 && (off_h < 0 || off_h > 23 || off_m < 0 || off_m > 59)) return 0;
    if(z) t -= (*z == '-' ? -1 : 1) * (off_h * 3600 + off_m * 60);
    return t;
}

static void apply_forecast(ptdl_entity_t * e, bool daily, const cJSON * ev)
{
    ptdl_forecast_t * out = daily ? e->daily : e->hourly;
    int max = daily ? PTDL_FC_DAILY : PTDL_FC_HOURLY, n = 0;
    const cJSON * it;
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(ev, "forecast")) {
        if(n >= max) break;
        ptdl_forecast_t * f = &out[n];
        memset(f, 0, sizeof *f);
        const cJSON * v = cJSON_GetObjectItem(it, "datetime");
        f->t = parse_time(cJSON_IsString(v) ? v->valuestring : NULL);
        if(!f->t) continue;                 /* without its time an entry would be shown on a made-up one */
        v = cJSON_GetObjectItem(it, "condition");
        if(cJSON_IsString(v)) snprintf(f->condition, sizeof f->condition, "%s", v->valuestring);
        v = cJSON_GetObjectItem(it, "temperature");
        if(!cJSON_IsNumber(v)) continue;
        f->temp = v->valuedouble;
        v = cJSON_GetObjectItem(it, "templow");
        if(cJSON_IsNumber(v)) { f->templow = v->valuedouble; f->has_low = true; }
        n++;
    }
    if(daily) e->ndaily = n; else e->nhourly = n;
    ptdl_ui_entity_changed(e);
}

static void merge_attrs(ptdl_entity_t * e, const cJSON * add)
{
    if(!cJSON_IsObject(add)) return;
    if(!e->attrs) e->attrs = cJSON_CreateObject();
    const cJSON * it;
    cJSON_ArrayForEach(it, add) {
        cJSON_DeleteItemFromObjectCaseSensitive(e->attrs, it->string);
        cJSON_AddItemToObject(e->attrs, it->string, cJSON_Duplicate(it, true));
    }
}

static void apply_entities(const cJSON * ev)
{
    const cJSON * it, * v;
    const cJSON * added = cJSON_GetObjectItem(ev, "a"), * changed = cJSON_GetObjectItem(ev, "c");
    if((added && !cJSON_IsObject(added)) || (changed && !cJSON_IsObject(changed))) {     /* keyed by entity id */
        static bool told;
        if(!told) ptdl_log("Home Assistant: an entity update of an unexpected form is ignored (said once)");
        told = true;
        return;
    }
    cJSON_ArrayForEach(it, added) {         /* added: full state */
        ptdl_entity_t * e = ptdl_entity_get(it->string);
        if(!e) continue;
        if(cJSON_IsString(v = cJSON_GetObjectItem(it, "s"))) snprintf(e->state, sizeof e->state, "%s", v->valuestring);
        cJSON_Delete(e->attrs);
        e->attrs = NULL;
        merge_attrs(e, cJSON_GetObjectItem(it, "a"));
        e->known = true;
        ptdl_ui_entity_changed(e);
    }
    cJSON_ArrayForEach(it, changed) {       /* changed: differences only */
        ptdl_entity_t * e = ptdl_entity_get(it->string);
        if(!e) continue;
        const cJSON * plus = cJSON_GetObjectItem(it, "+"), * minus = cJSON_GetObjectItem(it, "-"), * k;
        if(cJSON_IsString(v = cJSON_GetObjectItem(plus, "s"))) snprintf(e->state, sizeof e->state, "%s", v->valuestring);
        merge_attrs(e, cJSON_GetObjectItem(plus, "a"));
        cJSON_ArrayForEach(k, cJSON_GetObjectItem(minus, "a"))
            if(cJSON_IsString(k) && e->attrs) cJSON_DeleteItemFromObjectCaseSensitive(e->attrs, k->valuestring);
        e->known = true;
        ptdl_ui_entity_changed(e);
    }
    cJSON_ArrayForEach(it, cJSON_GetObjectItem(ev, "r")) {          /* removed */
        ptdl_entity_t * e = cJSON_IsString(it) ? ptdl_entity_get(it->valuestring) : NULL;
        if(!e) continue;
        e->known = false;
        ptdl_ui_entity_changed(e);
    }
}

static void on_message(const char * text, size_t len)
{
    last_rx_ms = ptdl_uptime_ms();
    cJSON * j = cJSON_ParseWithLength(text, len);
    if(!j) return;
    const cJSON * t = cJSON_GetObjectItem(j, "type"), * idj = cJSON_GetObjectItem(j, "id");
    const char * type = cJSON_IsString(t) ? t->valuestring : "";
    int id = cJSON_IsNumber(idj) ? idj->valueint : 0;
    if(!strcmp(type, "auth_required")) {
        cJSON * a = cJSON_CreateObject();
        cJSON_AddStringToObject(a, "type", "auth");
        cJSON_AddStringToObject(a, "access_token", token ? token : "");
        send_json(a);
    }
    else if(!strcmp(type, "auth_ok")) {
        const cJSON * v = cJSON_GetObjectItem(j, "ha_version");
        ptdl_log("Home Assistant: connected (version %s), watching %d entities", cJSON_IsString(v) ? v->valuestring : "?", nentities);
        set_state(PTDL_HA_ONLINE);
        subscribe_all();
    }
    else if(!strcmp(type, "auth_invalid")) {
        const cJSON * v = cJSON_GetObjectItem(j, "message");
        ptdl_log("Home Assistant: login refused (%s)", cJSON_IsString(v) ? v->valuestring : "?");
        set_state(PTDL_HA_AUTH_FAILED);
        try_ms = ptdl_uptime_ms();
        try_wait_ms = 60000;
        drop = true;
    }
    else if(!strcmp(type, "result")) {
        if(cJSON_IsFalse(cJSON_GetObjectItem(j, "success"))) {
            const cJSON * m = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "error"), "message");
            const char * why = cJSON_IsString(m) ? m->valuestring : "?";
            if(id == id_entities) ptdl_log("Home Assistant: the entity subscription was refused, no values will arrive: %s", why);
            else ptdl_log("Home Assistant: request %d failed: %s", id, why);
        }
        else if(id == id_config) {
            const cJSON * tz = cJSON_GetObjectItem(cJSON_GetObjectItem(j, "result"), "time_zone");
            if(cJSON_IsString(tz) && tz->valuestring[0]) {
                setenv("TZ", tz->valuestring, 1);
                tzset();
                ptdl_log("Home Assistant: time zone %s", tz->valuestring);
            }
            if(want_energy) send_json(command("energy/get_prefs", &id_prefs));     /* day limits need the time zone */
        }
        else if(id == id_states) {
            /* Keep only what the editor needs: id, name and unit of every entity */
            cJSON * list = cJSON_CreateArray();
            const cJSON * st;
            cJSON_ArrayForEach(st, cJSON_GetObjectItem(j, "result")) {
                const cJSON * eid = cJSON_GetObjectItem(st, "entity_id"), * at = cJSON_GetObjectItem(st, "attributes");
                const cJSON * fn = cJSON_GetObjectItem(at, "friendly_name"), * un = cJSON_GetObjectItem(at, "unit_of_measurement");
                if(!cJSON_IsString(eid)) continue;
                cJSON * o = cJSON_CreateObject();
                cJSON_AddStringToObject(o, "id", eid->valuestring);
                if(cJSON_IsString(fn)) cJSON_AddStringToObject(o, "name", fn->valuestring);
                if(cJSON_IsString(un)) cJSON_AddStringToObject(o, "unit", un->valuestring);
                cJSON_AddItemToArray(list, o);
            }
            cJSON_free(ent_json);
            ent_json = cJSON_PrintUnformatted(list);
            ent_pending = false;
            ptdl_log("Home Assistant: entity list for the editor has %d entries", cJSON_GetArraySize(list));
            cJSON_Delete(list);
        }
        else if(id == id_prefs) apply_energy_prefs(cJSON_GetObjectItem(j, "result"));
        else if(id == id_stats) apply_energy_stats(cJSON_GetObjectItem(j, "result"));
    }
    else if(!strcmp(type, "event")) {
        const cJSON * ev = cJSON_GetObjectItem(j, "event");
        if(id == id_entities) apply_entities(ev);
        else for(int i = 0; i < nentities; i++)
            for(int k = 0; k < 2; k++) if(id && id == id_fc[i][k]) apply_forecast(&entities[i], k == 1, ev);
    }
    cJSON_Delete(j);
}

static void disconnect(const char * why)
{
    if(ws.fd >= 0) ptdl_log("Home Assistant: connection lost (%s), retrying", why);
    ptdl_ws_close(&ws);
    drop = false;
    ent_pending = false;
    if(state == PTDL_HA_ONLINE || state == PTDL_HA_CONNECTING) set_state(PTDL_HA_OFFLINE);
}

ptdl_ha_state_t ptdl_ha_state(void) { return state; }

const char * ptdl_ha_entities_json(bool refresh)
{
    if(state != PTDL_HA_ONLINE) return ent_json ? ent_json : "[]";
    if((refresh || !ent_json) && !ent_pending) {
        ent_pending = true;
        send_json(command("get_states", &id_states));
    }
    return ent_pending && (refresh || !ent_json) ? NULL : ent_json;
}

static void register_entities(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        if(ptdl_info.widgets[i].type == PTDL_W_ENERGY) want_energy = true;
        else entity_add(ptdl_info.widgets[i].entity);
        if(ptdl_info.widgets[i].location[0]) entity_add(ptdl_info.widgets[i].location);
        char id[sizeof ptdl_info.widgets[i].entity];
        for(int k = 0; ptdl_ui_widget_entity(&ptdl_info.widgets[i], k, id, sizeof id); k++) entity_add(id);
    }
    for(int i = 0; i < ptdl_info.nfooter; i++) entity_add(ptdl_info.footer[i].entity);
}

/* The layout changed: forget all states and subscribe again with the new entity list */
void ptdl_ha_reset(void)
{
    for(int i = 0; i < nentities; i++) cJSON_Delete(entities[i].attrs);
    memset(entities, 0, sizeof entities);
    nentities = nesrc = 0;
    want_energy = false;
    memset(&ptdl_energy, 0, sizeof ptdl_energy);
    register_entities();
    if(ws.fd >= 0) {            /* a fresh connection drops the old subscriptions in one go */
        ptdl_ws_close(&ws);
        drop = ent_pending = false;
        if(state == PTDL_HA_ONLINE || state == PTDL_HA_CONNECTING) set_state(PTDL_HA_OFFLINE);
    }
    try_wait_ms = 0;
}

void ptdl_ha_init(void)
{
    register_entities();
    token = getenv("SUPERVISOR_TOKEN");
    if(!token || !token[0]) {
        ptdl_log("Home Assistant: no SUPERVISOR_TOKEN, running without connection");
        state = PTDL_HA_NO_TOKEN;
    }
}

void ptdl_ha_poll(void)
{
    if(state == PTDL_HA_NO_TOKEN) return;
    uint32_t now = ptdl_uptime_ms();
    if(ws.fd < 0) {
        static bool told;
        pthread_mutex_lock(&conn.mu);
        if(conn.running) {
            bool done = conn.done, ok = conn.ok;
            if(done) { conn.running = false; if(ok) ws = conn.ws; }
            pthread_mutex_unlock(&conn.mu);
            if(!done) return;
            try_ms = now;
            try_wait_ms = 5000;
            if(!ok) {
                if(!told) ptdl_log("Home Assistant: cannot connect yet, retrying every 5 s");
                told = true;
                return;
            }
            told = false;
            ptdl_log("Home Assistant: link to the Supervisor is open, waiting for the login prompt");
            last_rx_ms = last_ping_ms = now;
            if(state != PTDL_HA_AUTH_FAILED) set_state(PTDL_HA_CONNECTING);
            return;
        }
        pthread_mutex_unlock(&conn.mu);
        if(now - try_ms < try_wait_ms) return;
        const char * host = getenv("PTDL_HA_HOST"), * port = getenv("PTDL_HA_PORT"), * path = getenv("PTDL_HA_PATH");
        snprintf(conn.host, sizeof conn.host, "%s", host ? host : "supervisor");
        snprintf(conn.port, sizeof conn.port, "%s", port ? port : "80");
        snprintf(conn.path, sizeof conn.path, "%s", path ? path : "/core/websocket");
        conn.running = true;
        conn.done = false;
        pthread_t th;
        if(pthread_create(&th, NULL, connect_thread, NULL) != 0) { conn.running = false; try_ms = now; try_wait_ms = 5000; }
        else pthread_detach(th);
        return;
    }
    if(ptdl_ws_poll(&ws, on_message) < 0) { disconnect("closed by server"); return; }
    if(drop) { disconnect("closed"); return; }
    now = ptdl_uptime_ms();           /* the poll above may have moved last_rx_ms past the old value */
    if(state == PTDL_HA_ONLINE && now - last_ping_ms > 30000) {
        last_ping_ms = now;
        send_json(command("ping", NULL));
    }
    if(state == PTDL_HA_ONLINE && nesrc && now - energy_ms > 300000) request_energy();
    if(now - last_rx_ms > (state == PTDL_HA_ONLINE ? 75000u : 20000u)) disconnect(state == PTDL_HA_ONLINE ? "no answer" : "no login prompt, Home Assistant is probably still starting");
}

/* Entities that are triggered instead of switched on and off */
bool ptdl_is_push_entity(const char * id)
{
    return !strncmp(id, "button.", 7) || !strncmp(id, "input_button.", 13) || !strncmp(id, "scene.", 6) || !strncmp(id, "script.", 7);
}

void ptdl_ha_activate(const char * entity_id)
{
    if(state != PTDL_HA_ONLINE) return;
    cJSON * j = command("call_service", NULL);
    if(!strncmp(entity_id, "button.", 7) || !strncmp(entity_id, "input_button.", 13)) {
        cJSON_AddStringToObject(j, "domain", entity_id[0] == 'b' ? "button" : "input_button");
        cJSON_AddStringToObject(j, "service", "press");
    }
    else {
        cJSON_AddStringToObject(j, "domain", "homeassistant");
        cJSON_AddStringToObject(j, "service", ptdl_is_push_entity(entity_id) ? "turn_on" : "toggle");
    }
    cJSON * target = cJSON_AddObjectToObject(j, "target");
    cJSON_AddStringToObject(target, "entity_id", entity_id);
    send_json(j);
}

/* Invented values for the development snapshot, so every widget shows something */
void ptdl_ha_demo(void)
{
    static const char * conds[] = {"rainy", "pouring", "cloudy", "partlycloudy", "sunny", "clear-night", "fog", "snowy"};
    time_t now = time(NULL);
    int n = 0;
    for(int i = 0; i < ptdl_info.nwidgets + ptdl_info.nfooter; i++) {
        const ptdl_widget_t * w = i < ptdl_info.nwidgets ? &ptdl_info.widgets[i] : &ptdl_info.footer[i - ptdl_info.nwidgets];
        ptdl_entity_t * e = ptdl_entity_get(w->entity);
        if(w->type == PTDL_W_ENERGY) {
            static const double sol[] = {1.2, 2.8, 0.6, 3.4, 2.1, 0.9, 1.7}, grid[] = {0, 4.2, 6.5, 0, 0, 3.1, 2.4}, bat[] = {2.9, 0.4, 0, 1.8, 2.6, 0.7, 0.3};
            ptdl_energy.loaded = true;
            ptdl_energy.has[PTDL_E_SOLAR] = ptdl_energy.has[PTDL_E_GRID_IN] = ptdl_energy.has[PTDL_E_BAT_OUT] = ptdl_energy.has[PTDL_E_BAT_IN] = true;
            ptdl_energy.ndays = 27;
            ptdl_energy.month_first = 0;
            ptdl_energy.day0 = now - 26 * 86400;
            for(int d = 0; d < 27; d++) {
                ptdl_energy.kwh[PTDL_E_SOLAR][d] = sol[d % 7];
                ptdl_energy.kwh[PTDL_E_GRID_IN][d] = grid[d % 7];
                ptdl_energy.kwh[PTDL_E_BAT_OUT][d] = bat[d % 7];
                ptdl_energy.kwh[PTDL_E_BAT_IN][d] = bat[(d + 3) % 7] * 0.9;
            }
            ptdl_ui_energy_changed();
            continue;
        }
        if(w->location[0] && ptdl_entity_get(w->location)) {
            ptdl_entity_t * l = ptdl_entity_get(w->location);
            l->known = true;
            snprintf(l->state, sizeof l->state, "Garmisch-Partenkirchen");
        }
        if(ptdl_ui_widget_demo(w)) continue;        /* without counting n, which varies the states of the others */
        if(!e || e->known) continue;
        e->known = true;
        e->attrs = cJSON_CreateObject();
        if(w->type == PTDL_W_WEATHER || w->type == PTDL_W_WEATHER_COMPACT) {
            snprintf(e->state, sizeof e->state, "rainy");
            cJSON_AddNumberToObject(e->attrs, "temperature", 8);
            cJSON_AddNumberToObject(e->attrs, "humidity", 87);
            cJSON_AddNumberToObject(e->attrs, "wind_speed", 14.4);
            cJSON_AddStringToObject(e->attrs, "temperature_unit", "°C");
            cJSON_AddStringToObject(e->attrs, "wind_speed_unit", "km/h");
            for(int k = 0; k < PTDL_FC_HOURLY; k++) {
                e->hourly[k] = (ptdl_forecast_t){.t = now - now % 3600 + (k + 1) * 3600, .temp = 7 - k * 0.4};
                snprintf(e->hourly[k].condition, sizeof e->hourly[k].condition, "%s", conds[k % 8]);
            }
            for(int k = 0; k < PTDL_FC_DAILY; k++) {
                static const double lo[] = {5, 6, 6, 8, 4}, hi[] = {9, 9, 8, 9, 8};
                e->daily[k] = (ptdl_forecast_t){.t = now + k * 86400, .temp = hi[k], .templow = lo[k], .has_low = true};
                snprintf(e->daily[k].condition, sizeof e->daily[k].condition, "%s", conds[(k * 3) % 8]);
            }
            e->nhourly = PTDL_FC_HOURLY;
            e->ndaily = PTDL_FC_DAILY;
        }
        else if(w->type == PTDL_W_PLACES) {
            snprintf(e->state, sizeof e->state, "zoning");
            cJSON_AddNumberToObject(e->attrs, "latitude", 47.4921);
            cJSON_AddNumberToObject(e->attrs, "longitude", 11.0958);
            ptdl_places_demo();
        }
        else if(w->type == PTDL_W_SWITCH) {
            if(n % 4 == 3) snprintf(e->state, sizeof e->state, "unavailable");
            else snprintf(e->state, sizeof e->state, "%s", n % 2 ? "off" : "on");
        }
        else snprintf(e->state, sizeof e->state, "%.2f", w->min + (w->max - w->min) * (0.18 + 0.23 * (n % 4)));
        n++;
        ptdl_ui_entity_changed(e);
    }
    ptdl_ui_ha_state(PTDL_HA_ONLINE);
}
