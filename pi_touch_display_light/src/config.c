/* Reads the app options that Home Assistant writes to /data/options.json. */
#include "ptdl.h"
#include <cjson/cJSON.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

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

static int tab_index(const char * name)
{
    for(int i = 0; i < ptdl_info.ntabs; i++) if(!strcmp(ptdl_info.tabs[i], name)) return i;
    if(ptdl_info.ntabs >= PTDL_MAX_TABS) return 0;
    snprintf(ptdl_info.tabs[ptdl_info.ntabs], sizeof ptdl_info.tabs[0], "%s", name);   /* tab used but not listed */
    return ptdl_info.ntabs++;
}

static bool parse_widget(const cJSON * j, ptdl_widget_t * w, bool footer)
{
    static const char * types[] = {"weather", "gauge", "bar", "value", "switch", "weather_compact", "energy"};
    memset(w, 0, sizeof *w);
    w->min = 0; w->max = 100; w->decimals = -1; w->color = 0x4a9eff;
    copy_str(j, "entity", w->entity, sizeof w->entity);
    copy_str(j, "name", w->name, sizeof w->name);
    copy_str(j, "location", w->location, sizeof w->location);
    copy_str(j, "unit", w->unit, sizeof w->unit);
    char buf[128] = "";
    if(footer) { w->type = PTDL_W_SWITCH; w->tab = -1; }
    else {
        copy_str(j, "type", buf, sizeof buf);
        int t = -1;
        for(int i = 0; i < 7; i++) if(!strcmp(buf, types[i])) t = i;
        if(t < 0) { ptdl_log("Options: unknown widget type \"%s\" for %s", buf, w->entity); return false; }
        w->type = (ptdl_wtype_t)t;
        buf[0] = 0;
        copy_str(j, "tab", buf, sizeof buf);
        w->tab = tab_index(buf[0] ? buf : (ptdl_info.ntabs ? ptdl_info.tabs[0] : "Panel"));
        buf[0] = 0;
        copy_str(j, "size", buf, sizeof buf);
        w->div = !strcmp(buf, "full") ? 1 : !strcmp(buf, "third") ? 3 : !strcmp(buf, "quarter") ? 4 : 2;
        if(w->type == PTDL_W_WEATHER || w->type == PTDL_W_ENERGY || w->type == PTDL_W_WEATHER_COMPACT) w->div = 1;
    }
    if(!w->entity[0] && w->type != PTDL_W_ENERGY) { ptdl_log("Options: entry without entity ignored"); return false; }
    get_num(j, "min", &w->min);
    get_num(j, "max", &w->max);
    if(w->max <= w->min) w->max = w->min + 1;
    double d;
    if(get_num(j, "decimals", &d) && d >= 0 && d <= 4) w->decimals = (int)d;
    buf[0] = 0;
    copy_str(j, "color", buf, sizeof buf);
    if(buf[0]) w->color = ptdl_color_parse(buf, w->color);
    buf[0] = 0;
    copy_str(j, "zones", buf, sizeof buf);
    if(buf[0]) parse_zones(w, buf);
    return true;
}

void ptdl_config_load(const char * path)
{
    cJSON * j = NULL;
    FILE * f = fopen(path, "rb");
    if(!f) ptdl_log("Options: cannot read %s (%s), using defaults", path, strerror(errno));
    else {
        char * buf = NULL;
        size_t len = 0, cap = 0, n;
        do {
            if(len + 4096 + 1 > cap) { cap = cap ? cap * 2 : 8192; buf = realloc(buf, cap); if(!buf) break; }
            n = fread(buf + len, 1, 4096, f);
            len += n;
        } while(n > 0);
        fclose(f);
        if(buf) { buf[len] = 0; j = cJSON_Parse(buf); free(buf); }
        if(!j) ptdl_log("Options: %s is not valid JSON, using defaults", path);
    }
    if(j) {
        copy_str(j, "drm_device", ptdl_info.drm_device, sizeof ptdl_info.drm_device);
        copy_str(j, "touch_device", ptdl_info.touch_device, sizeof ptdl_info.touch_device);
        ptdl_info.hardware_test = cJSON_IsTrue(cJSON_GetObjectItem(j, "hardware_test"));
        char lang[8] = "";
        copy_str(j, "language", lang, sizeof lang);
        ptdl_info.german = !strcmp(lang, "de");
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
        cJSON_Delete(j);
    }
    if(!ptdl_info.nwidgets) {      /* nothing configured: show the weather of the default HA forecast entity */
        cJSON * d = cJSON_Parse("{\"tab\":\"Weather\",\"type\":\"weather\",\"entity\":\"weather.forecast_home\"}");
        if(d && parse_widget(d, &ptdl_info.widgets[0], false)) ptdl_info.nwidgets = 1;
        cJSON_Delete(d);
    }
    ptdl_log("Options: %d tab(s), %d widget(s), %d footer switch(es)", ptdl_info.ntabs, ptdl_info.nwidgets, ptdl_info.nfooter);
}
