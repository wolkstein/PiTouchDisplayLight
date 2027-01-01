/* Weather: the large and the compact widget. They share the condition table and the update. */
#include "ui_weather.h"
#include <stdio.h>
#include <string.h>

typedef struct { const char * id; uint32_t icon; uint32_t color; const char * en; const char * de; } cond_t;
static const cond_t conds[] = {      /* icons: Material Design Icons */
    {"sunny", 0xF0599, 0xf2c94c, "Sunny", "Sonnig"},
    {"clear-night", 0xF0594, 0xc9d1d9, "Clear", "Klar"},
    {"partlycloudy", 0xF0595, 0xc9d1d9, "Partly cloudy", "Teils bewölkt"},
    {"cloudy", 0xF0590, 0xc9d1d9, "Cloudy", "Bewölkt"},
    {"fog", 0xF0591, 0xc9d1d9, "Fog", "Nebel"},
    {"hail", 0xF0592, 0x4a9eff, "Hail", "Hagel"},
    {"lightning", 0xF0593, 0xf2c94c, "Thunderstorm", "Gewitter"},
    {"lightning-rainy", 0xF067E, 0xf2c94c, "Thunderstorm", "Gewitter"},
    {"pouring", 0xF0596, 0x4a9eff, "Heavy rain", "Starkregen"},
    {"rainy", 0xF0597, 0x4a9eff, "Rain", "Regen"},
    {"snowy", 0xF0598, 0xe6e9ee, "Snow", "Schnee"},
    {"snowy-rainy", 0xF067F, 0x4a9eff, "Sleet", "Schneeregen"},
    {"windy", 0xF059D, 0xc9d1d9, "Windy", "Windig"},
    {"windy-variant", 0xF059E, 0xc9d1d9, "Windy", "Windig"},
    {"exceptional", 0xF05D6, 0xf08c2e, "Exceptional", "Unwetter"},
};

typedef struct {
    wui_t base;
    lv_obj_t * icon, * value, * clock, * date;
    lv_obj_t * place, * sub;    /* NULL in the compact widget, as are the d_ ones */
    char place_txt[64];
    lv_obj_t * h_time[PTDL_FC_HOURLY], * h_icon[PTDL_FC_HOURLY], * h_temp[PTDL_FC_HOURLY];      /* the compact widget has three */
    lv_obj_t * d_day[PTDL_FC_DAILY], * d_icon[PTDL_FC_DAILY], * d_lo[PTDL_FC_DAILY], * d_fill[PTDL_FC_DAILY], * d_hi[PTDL_FC_DAILY];
    int track_w;                /* width of the temperature tracks */
} weather_ui_t;

static const cond_t * cond_find(const char * id)
{
    for(size_t i = 0; i < sizeof conds / sizeof conds[0]; i++) if(!strcmp(conds[i].id, id)) return &conds[i];
    return NULL;
}

static void set_icon(lv_obj_t * l, const char * condition)
{
    const cond_t * c = cond_find(condition);
    if(!c) { lv_label_set_text(l, ""); return; }
    char u[5] = {(char)(0xF0 | c->icon >> 18), (char)(0x80 | (c->icon >> 12 & 63)), (char)(0x80 | (c->icon >> 6 & 63)), (char)(0x80 | (c->icon & 63)), 0};
    lv_label_set_text(l, u);
    lv_obj_set_style_text_color(l, lv_color_hex(c->color), 0);
}

static lv_obj_t * icon_label(lv_obj_t * parent, const lv_font_t * font)
{
    lv_obj_t * l = label(parent, font, COL_TEXT, "");
    if(!font) lv_obj_add_flag(l, LV_OBJ_FLAG_HIDDEN);
    return l;
}

static void weather_build(ptdl_widget_t * w, int width)
{
    weather_ui_t * u = w->ui;
    int inner = width - 40;
    lv_obj_set_height(u->base.card, 800);
    u->icon = icon_label(u->base.card, i_xl);
    lv_obj_set_pos(u->icon, 10, 0);
    u->value = label(u->base.card, f_l, COL_TEXT, "");                 /* temperature and condition */
    lv_obj_set_pos(u->value, 260, 8);
    u->clock = label(u->base.card, f_clock, COL_TEXT, "--:--");
    lv_obj_set_pos(u->clock, 256, 50);
    u->date = label(u->base.card, f_m, COL_DIM, "");
    lv_obj_set_pos(u->date, 260, 172);
    u->place = label(u->base.card, f_s, COL_TEXT, "");
    lv_obj_set_size(u->place, 240, 26);
    lv_label_set_long_mode(u->place, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(u->place, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(u->place, 0, 204);
    u->sub = label(u->base.card, f_s, COL_DIM, "");                    /* humidity, wind */
    lv_obj_set_pos(u->sub, 260, 210);

    lv_obj_t * line = box(u->base.card, inner, 2, COL_TRACK, 0);
    lv_obj_set_pos(line, 0, 250);
    int cw = inner / PTDL_FC_HOURLY;
    for(int i = 0; i < PTDL_FC_HOURLY; i++) {
        lv_obj_t * col = box(u->base.card, cw, 150, COL_CARD, 0);
        lv_obj_set_pos(col, i * cw, 262);
        u->h_time[i] = label(col, f_s, COL_DIM, "");
        lv_obj_align(u->h_time[i], LV_ALIGN_TOP_MID, 0, 4);
        u->h_icon[i] = icon_label(col, i_m);
        lv_obj_align(u->h_icon[i], LV_ALIGN_TOP_MID, 0, 36);
        u->h_temp[i] = label(col, f_m, COL_TEXT, "");
        lv_obj_align(u->h_temp[i], LV_ALIGN_TOP_MID, 0, 100);
    }
    line = box(u->base.card, inner, 2, COL_TRACK, 0);
    lv_obj_set_pos(line, 0, 424);
    u->track_w = inner - 330;
    for(int i = 0; i < PTDL_FC_DAILY; i++) {
        int y = 440 + i * 62;
        u->d_day[i] = label(u->base.card, f_m, COL_TEXT, "");
        lv_obj_set_pos(u->d_day[i], 0, y + 6);
        u->d_icon[i] = icon_label(u->base.card, i_s);
        lv_obj_set_pos(u->d_icon[i], 70, y + 4);
        u->d_lo[i] = label(u->base.card, f_m, COL_TEXT, "");
        lv_obj_set_width(u->d_lo[i], 90);
        lv_obj_set_style_text_align(u->d_lo[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(u->d_lo[i], 120, y + 6);
        lv_obj_t * track = box(u->base.card, u->track_w, 24, COL_TRACK, 12);
        lv_obj_set_pos(track, 226, y + 10);
        u->d_fill[i] = box(track, 0, 24, 0x5fc7a8, 12);
        u->d_hi[i] = label(u->base.card, f_m, COL_TEXT, "");
        lv_obj_set_width(u->d_hi[i], 90);
        lv_obj_set_style_text_align(u->d_hi[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(u->d_hi[i], inner - 90, y + 6);
    }
}

/* One row: icon, temperature, clock and the next hours. Leaves room for other widgets on the same tab. */
static void weather_compact_build(ptdl_widget_t * w, int width)
{
    weather_ui_t * u = w->ui;
    int inner = width - 40;
    lv_obj_set_height(u->base.card, 216);
    u->icon = icon_label(u->base.card, i_l);
    lv_obj_set_pos(u->icon, 0, 26);
    u->clock = label(u->base.card, f_xl, COL_TEXT, "--:--");
    lv_obj_set_pos(u->clock, 140, 0);
    u->value = label(u->base.card, f_l, COL_TEXT, "");
    lv_obj_set_pos(u->value, 140, 76);
    lv_obj_set_width(u->value, inner - 140 - 3 * 84 - 8);
    lv_label_set_long_mode(u->value, LV_LABEL_LONG_MODE_DOTS);
    u->date = label(u->base.card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->date, 140, 130);
    lv_obj_set_width(u->date, inner - 140 - 3 * 84 - 8);
    lv_label_set_long_mode(u->date, LV_LABEL_LONG_MODE_DOTS);
    int n = 3, cw = 84;
    for(int i = 0; i < n; i++) {
        lv_obj_t * col = box(u->base.card, cw, 176, COL_CARD, 0);
        lv_obj_set_pos(col, inner - (n - i) * cw, 0);
        u->h_time[i] = label(col, f_s, COL_DIM, "");
        lv_obj_align(u->h_time[i], LV_ALIGN_TOP_MID, 0, 8);
        u->h_icon[i] = icon_label(col, i_m);
        lv_obj_align(u->h_icon[i], LV_ALIGN_TOP_MID, 0, 46);
        u->h_temp[i] = label(col, f_s, COL_TEXT, "");
        lv_obj_align(u->h_temp[i], LV_ALIGN_TOP_MID, 0, 116);
    }
}

static void set_date(weather_ui_t * u, const struct tm * tm)
{
    char date[64];
    fmt_date(date, sizeof date, tm);
    if(u->place || !u->place_txt[0]) lv_label_set_text(u->date, date);
    else lv_label_set_text_fmt(u->date, "%s, %d.%d. · %s", weekday(tm->tm_wday, false), tm->tm_mday, tm->tm_mon + 1, u->place_txt);   /* compact: one line for both */
}

static void fmt_temp(char * out, size_t len, double t, const char * unit)
{
    snprintf(out, len, "%.0f %s", t, unit);
    if(!strncmp(out, "-0 ", 3)) memmove(out, out + 1, strlen(out));
}

static void weather_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    weather_ui_t * u = w->ui;
    char buf[96], t[24];
    const ptdl_entity_t * loc = w->location[0] ? ptdl_entity_get(w->location) : NULL;
    snprintf(u->place_txt, sizeof u->place_txt, "%s", is_unavailable(loc) ? "" : loc->state);
    if(u->place) lv_label_set_text(u->place, u->place_txt);
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    set_date(u, &tm_now);
    const char * unit = ptdl_entity_attr_str(e, "temperature_unit");
    if(!unit) unit = "°C";
    if(is_unavailable(e)) {
        lv_label_set_text(u->value, ptdl_info.lang == PTDL_LANG_DE ? "Keine Wetterdaten" : "No weather data");
        lv_label_set_text(u->icon, "");
        if(u->sub) lv_label_set_text(u->sub, w->entity);
    }
    else {
        const cond_t * c = cond_find(e->state);
        double v;
        set_icon(u->icon, e->state);
        if(ptdl_entity_attr_num(e, "temperature", &v)) fmt_temp(t, sizeof t, v, unit); else t[0] = 0;
        snprintf(buf, sizeof buf, "%s   %s", t, c ? (ptdl_info.lang == PTDL_LANG_DE ? c->de : c->en) : e->state);
        lv_label_set_text(u->value, buf);
        buf[0] = 0;
        if(ptdl_entity_attr_num(e, "humidity", &v)) snprintf(buf, sizeof buf, "%s %.0f %%", ptdl_info.lang == PTDL_LANG_DE ? "Feuchte" : "Humidity", v);
        if(ptdl_entity_attr_num(e, "wind_speed", &v)) {
            const char * wu = ptdl_entity_attr_str(e, "wind_speed_unit");
            snprintf(buf + strlen(buf), sizeof buf - strlen(buf), "%sWind %.0f %s", buf[0] ? "   " : "", v, wu ? wu : "");
        }
        if(u->sub) lv_label_set_text(u->sub, buf);
    }
    for(int i = 0; i < PTDL_FC_HOURLY; i++) {
        bool on = e && i < e->nhourly;
        if(!u->h_time[i]) continue;
        if(on) {
            struct tm tm;
            localtime_r(&e->hourly[i].t, &tm);
            lv_label_set_text_fmt(u->h_time[i], "%02d:%02d", tm.tm_hour, tm.tm_min);
            set_icon(u->h_icon[i], e->hourly[i].condition);
            fmt_temp(t, sizeof t, e->hourly[i].temp, unit);
            lv_label_set_text(u->h_temp[i], t);
        }
        else { lv_label_set_text(u->h_time[i], ""); lv_label_set_text(u->h_icon[i], ""); lv_label_set_text(u->h_temp[i], ""); }
    }
    double lo = 1e9, hi = -1e9;
    for(int i = 0; e && i < e->ndaily; i++) {
        double a = e->daily[i].has_low ? e->daily[i].templow : e->daily[i].temp;
        if(a < lo) lo = a;
        if(e->daily[i].temp > hi) hi = e->daily[i].temp;
    }
    if(hi - lo < 1) hi = lo + 1;
    for(int i = 0; i < PTDL_FC_DAILY; i++) {
        bool on = e && i < e->ndaily;
        if(!u->d_day[i]) continue;
        if(on) {
            const ptdl_forecast_t * f = &e->daily[i];
            struct tm tm;
            localtime_r(&f->t, &tm);
            double a = f->has_low ? f->templow : f->temp;
            lv_label_set_text(u->d_day[i], weekday(tm.tm_wday, false));
            set_icon(u->d_icon[i], f->condition);
            if(f->has_low) { fmt_temp(t, sizeof t, a, unit); lv_label_set_text(u->d_lo[i], t); } else lv_label_set_text(u->d_lo[i], "");
            fmt_temp(t, sizeof t, f->temp, unit);
            lv_label_set_text(u->d_hi[i], t);
            int x0 = (int)((a - lo) / (hi - lo) * u->track_w), x1 = (int)((f->temp - lo) / (hi - lo) * u->track_w);
            if(x1 - x0 < 24) { x0 = x0 > 12 ? x0 - 12 : 0; x1 = x0 + 24; }
            lv_obj_set_pos(u->d_fill[i], x0, 0);
            lv_obj_set_width(u->d_fill[i], x1 - x0);
        }
        else {
            lv_label_set_text(u->d_day[i], ""); lv_label_set_text(u->d_icon[i], "");
            lv_label_set_text(u->d_lo[i], ""); lv_label_set_text(u->d_hi[i], "");
            lv_obj_set_width(u->d_fill[i], 0);
        }
    }
}

/* Clock and date, once a second */
static void weather_tick(ptdl_widget_t * w, const struct tm * tm)
{
    weather_ui_t * u = w->ui;
    lv_label_set_text_fmt(u->clock, "%02d:%02d", tm->tm_hour, tm->tm_min);
    set_date(u, tm);
}

const wdef_t weather_def = {.size = sizeof(weather_ui_t), .build = weather_build, .update = weather_update, .tick = weather_tick};
const wdef_t weather_compact_def = {.size = sizeof(weather_ui_t), .build = weather_compact_build, .update = weather_update, .tick = weather_tick};
