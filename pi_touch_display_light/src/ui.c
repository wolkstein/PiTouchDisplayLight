/* The panel: tabs with configurable widgets, a footer with switches that is always visible. */
#include "ptdl.h"
#include "lvgl.h"
#include <fcntl.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#define COL_BG    0x0f1318
#define COL_CARD  0x1a2029
#define COL_TRACK 0x2a323d
#define COL_TEXT  0xe6e9ee
#define COL_DIM   0x8b949e
#define COL_DARK  0x0f1318

#define TOP_H     48
#define TAB_H     76
#define FOOTER_ROW 112
#define GAP       12
#define GAUGE_SWEEP 270

/* Text fonts by size, icon fonts by size */
static const lv_font_t * f_s, * f_m, * f_l, * f_xl, * f_clock, * i_s, * i_m, * i_l, * i_xl;

typedef struct {
    lv_obj_t * card, * name, * value, * sub, * bar, * arc, * needle, * icon;
    lv_point_precise_t pts[2];
    int d;                      /* gauge diameter */
    lv_obj_t * t_state, * t_since, * t_go, * t_go_lbl, * t_cost, * t_price, * t_minus;     /* trip meter */
    lv_obj_t * p_chip[PTDL_PL_CATS], * p_status, * p_radius, * p_list, * p_detail, * p_wiki, * p_wiki_by;      /* places */
    lv_timer_t * pending;       /* switch: tapped, waiting for Home Assistant to report the new state */
    /* energy */
    lv_obj_t * e_val[5][3], * e_seg[7][3], * e_day[7], * e_sum[7], * e_msg;
    /* weather */
    lv_obj_t * clock, * date, * place;
    char place_txt[64];
    lv_obj_t * h_time[PTDL_FC_HOURLY], * h_icon[PTDL_FC_HOURLY], * h_temp[PTDL_FC_HOURLY];
    lv_obj_t * d_day[PTDL_FC_DAILY], * d_icon[PTDL_FC_DAILY], * d_lo[PTDL_FC_DAILY], * d_fill[PTDL_FC_DAILY], * d_hi[PTDL_FC_DAILY];
    int track_w;
} wui_t;

static lv_obj_t * lbl_time, * lbl_ha, * tabview;
static lv_timer_t * clock_tm;
static bool fonts_loaded;

/* ---------- fonts ---------- */

static const void * map_file(const char * path, size_t * size)
{
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if(fd < 0) return NULL;
    struct stat st;
    void * p = fstat(fd, &st) == 0 && st.st_size > 0 ? mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
    close(fd);
    if(p == MAP_FAILED) return NULL;
    *size = (size_t)st.st_size;
    return p;
}

static const lv_font_t * ttf(const void * data, size_t size, int px, const lv_font_t * fallback)
{
    lv_font_t * f = data ? lv_tiny_ttf_create_data(data, size, px) : NULL;
    return f ? f : fallback;
}

static void load_fonts(void)
{
    const char * dir = getenv("PTDL_FONT_DIR");
    if(!dir) dir = "/usr/share/pi-touch-display-light";
    char path[256];
    size_t n_text = 0, n_bold = 0, n_icon = 0;
    snprintf(path, sizeof path, "%s/DejaVuSans.ttf", dir);
    const void * text = map_file(path, &n_text);
    snprintf(path, sizeof path, "%s/DejaVuSans-Bold.ttf", dir);
    const void * bold = map_file(path, &n_bold);
    snprintf(path, sizeof path, "%s/materialdesignicons.ttf", dir);
    const void * icon = map_file(path, &n_icon);
    if(!text || !icon) ptdl_log("Fonts: files in %s missing, falling back to built-in ASCII fonts without icons", dir);
    f_s = ttf(text, n_text, 20, &lv_font_montserrat_14);
    f_m = ttf(text, n_text, 26, &lv_font_montserrat_20);
    f_l = ttf(bold ? bold : text, bold ? n_bold : n_text, 36, &lv_font_montserrat_28);
    f_xl = ttf(bold ? bold : text, bold ? n_bold : n_text, 56, &lv_font_montserrat_48);
    f_clock = ttf(text, n_text, 104, &lv_font_montserrat_48);
    i_s = ttf(icon, n_icon, 34, NULL);
    i_m = ttf(icon, n_icon, 48, NULL);
    i_l = ttf(icon, n_icon, 120, NULL);
    i_xl = ttf(icon, n_icon, 190, NULL);
}

/* ---------- helpers ---------- */

static lv_obj_t * box(lv_obj_t * parent, int w, int h, uint32_t color, int radius)
{
    lv_obj_t * o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, radius, 0);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}

static lv_obj_t * label(lv_obj_t * parent, const lv_font_t * font, uint32_t color, const char * text)
{
    lv_obj_t * l = lv_label_create(parent);
    if(font) lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_label_set_text(l, text);
    return l;
}

static bool is_unavailable(const ptdl_entity_t * e)
{
    return !e || !e->known || !strcmp(e->state, "unavailable") || !strcmp(e->state, "unknown");
}

static bool state_number(const ptdl_entity_t * e, double * out)
{
    if(is_unavailable(e)) return false;
    char * end;
    double v = strtod(e->state, &end);
    if(end == e->state || *end) return false;
    *out = v;
    return true;
}

static void fmt_number(char * out, size_t len, double v, int decimals)
{
    if(decimals < 0) decimals = fabs(v - round(v)) < 0.05 || fabs(v) >= 1000 ? 0 : 1;
    snprintf(out, len, "%.*f", decimals, v);
    if(!strcmp(out, "-0")) snprintf(out, len, "0");
    if(ptdl_info.german) for(char * p = out; *p; p++) if(*p == '.') *p = ',';
}

static uint32_t zone_color(const ptdl_widget_t * w, double v)
{
    uint32_t c = w->nzones ? w->zones[0].color : w->color;
    for(int i = 0; i < w->nzones; i++) if(v >= w->zones[i].from) c = w->zones[i].color;
    return c;
}

static double fraction(const ptdl_widget_t * w, double v)
{
    double f = (v - w->min) / (w->max - w->min);
    return f < 0 ? 0 : f > 1 ? 1 : f;
}

static const char * unit_of(const ptdl_widget_t * w, const ptdl_entity_t * e)
{
    if(w->unit[0]) return w->unit;
    const char * u = ptdl_entity_attr_str(e, "unit_of_measurement");
    return u ? u : "";
}

static const char * name_of(const ptdl_widget_t * w)
{
    return w->name[0] ? w->name : w->entity;
}

/* ---------- weather ---------- */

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

static const char * weekday(int wday, bool full)
{
    static const char * en[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char * de[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
    static const char * en_f[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char * de_f[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
    return (ptdl_info.german ? (full ? de_f : de) : (full ? en_f : en))[wday % 7];
}

static void fmt_date(char * out, size_t len, const struct tm * tm)
{
    static const char * en[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    static const char * de[] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"};
    if(ptdl_info.german) snprintf(out, len, "%s, %d. %s", weekday(tm->tm_wday, true), tm->tm_mday, de[tm->tm_mon % 12]);
    else snprintf(out, len, "%s, %d %s", weekday(tm->tm_wday, true), tm->tm_mday, en[tm->tm_mon % 12]);
}

static void weather_build(ptdl_widget_t * w, wui_t * u, int width)
{
    int inner = width - 40;
    lv_obj_set_height(u->card, 800);
    u->icon = icon_label(u->card, i_xl);
    lv_obj_set_pos(u->icon, 10, 0);
    u->value = label(u->card, f_l, COL_TEXT, "");                 /* temperature and condition */
    lv_obj_set_pos(u->value, 260, 8);
    u->clock = label(u->card, f_clock, COL_TEXT, "--:--");
    lv_obj_set_pos(u->clock, 256, 50);
    u->date = label(u->card, f_m, COL_DIM, "");
    lv_obj_set_pos(u->date, 260, 172);
    u->place = label(u->card, f_s, COL_TEXT, "");
    lv_obj_set_size(u->place, 240, 26);
    lv_label_set_long_mode(u->place, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(u->place, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(u->place, 0, 204);
    u->sub = label(u->card, f_s, COL_DIM, "");                    /* humidity, wind */
    lv_obj_set_pos(u->sub, 260, 210);

    lv_obj_t * line = box(u->card, inner, 2, COL_TRACK, 0);
    lv_obj_set_pos(line, 0, 250);
    int cw = inner / PTDL_FC_HOURLY;
    for(int i = 0; i < PTDL_FC_HOURLY; i++) {
        lv_obj_t * col = box(u->card, cw, 150, COL_CARD, 0);
        lv_obj_set_pos(col, i * cw, 262);
        u->h_time[i] = label(col, f_s, COL_DIM, "");
        lv_obj_align(u->h_time[i], LV_ALIGN_TOP_MID, 0, 4);
        u->h_icon[i] = icon_label(col, i_m);
        lv_obj_align(u->h_icon[i], LV_ALIGN_TOP_MID, 0, 36);
        u->h_temp[i] = label(col, f_m, COL_TEXT, "");
        lv_obj_align(u->h_temp[i], LV_ALIGN_TOP_MID, 0, 100);
    }
    line = box(u->card, inner, 2, COL_TRACK, 0);
    lv_obj_set_pos(line, 0, 424);
    u->track_w = inner - 330;
    for(int i = 0; i < PTDL_FC_DAILY; i++) {
        int y = 440 + i * 62;
        u->d_day[i] = label(u->card, f_m, COL_TEXT, "");
        lv_obj_set_pos(u->d_day[i], 0, y + 6);
        u->d_icon[i] = icon_label(u->card, i_s);
        lv_obj_set_pos(u->d_icon[i], 70, y + 4);
        u->d_lo[i] = label(u->card, f_m, COL_TEXT, "");
        lv_obj_set_width(u->d_lo[i], 90);
        lv_obj_set_style_text_align(u->d_lo[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(u->d_lo[i], 120, y + 6);
        lv_obj_t * track = box(u->card, u->track_w, 24, COL_TRACK, 12);
        lv_obj_set_pos(track, 226, y + 10);
        u->d_fill[i] = box(track, 0, 24, 0x5fc7a8, 12);
        u->d_hi[i] = label(u->card, f_m, COL_TEXT, "");
        lv_obj_set_width(u->d_hi[i], 90);
        lv_obj_set_style_text_align(u->d_hi[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(u->d_hi[i], inner - 90, y + 6);
    }
}

/* One row: icon, temperature, clock and the next hours. Leaves room for other widgets on the same tab. */
static void weather_compact_build(ptdl_widget_t * w, wui_t * u, int width)
{
    int inner = width - 40;
    lv_obj_set_height(u->card, 216);
    u->icon = icon_label(u->card, i_l);
    lv_obj_set_pos(u->icon, 0, 26);
    u->clock = label(u->card, f_xl, COL_TEXT, "--:--");
    lv_obj_set_pos(u->clock, 140, 0);
    u->value = label(u->card, f_l, COL_TEXT, "");
    lv_obj_set_pos(u->value, 140, 76);
    lv_obj_set_width(u->value, inner - 140 - 3 * 84 - 8);
    lv_label_set_long_mode(u->value, LV_LABEL_LONG_MODE_DOTS);
    u->date = label(u->card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->date, 140, 130);
    lv_obj_set_width(u->date, inner - 140 - 3 * 84 - 8);
    lv_label_set_long_mode(u->date, LV_LABEL_LONG_MODE_DOTS);
    int n = 3, cw = 84;
    for(int i = 0; i < n; i++) {
        lv_obj_t * col = box(u->card, cw, 176, COL_CARD, 0);
        lv_obj_set_pos(col, inner - (n - i) * cw, 0);
        u->h_time[i] = label(col, f_s, COL_DIM, "");
        lv_obj_align(u->h_time[i], LV_ALIGN_TOP_MID, 0, 8);
        u->h_icon[i] = icon_label(col, i_m);
        lv_obj_align(u->h_icon[i], LV_ALIGN_TOP_MID, 0, 46);
        u->h_temp[i] = label(col, f_s, COL_TEXT, "");
        lv_obj_align(u->h_temp[i], LV_ALIGN_TOP_MID, 0, 116);
    }
}

static void set_date(wui_t * u, const struct tm * tm)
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

static void weather_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e)
{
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
        lv_label_set_text(u->value, ptdl_info.german ? "Keine Wetterdaten" : "No weather data");
        lv_label_set_text(u->icon, "");
        if(u->sub) lv_label_set_text(u->sub, e ? e->id : "");
    }
    else {
        const cond_t * c = cond_find(e->state);
        double v;
        set_icon(u->icon, e->state);
        if(ptdl_entity_attr_num(e, "temperature", &v)) fmt_temp(t, sizeof t, v, unit); else t[0] = 0;
        snprintf(buf, sizeof buf, "%s   %s", t, c ? (ptdl_info.german ? c->de : c->en) : e->state);
        lv_label_set_text(u->value, buf);
        buf[0] = 0;
        if(ptdl_entity_attr_num(e, "humidity", &v)) snprintf(buf, sizeof buf, "%s %.0f %%", ptdl_info.german ? "Feuchte" : "Humidity", v);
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

/* ---------- gauge, bar, value ---------- */

static lv_obj_t * arc_segment(lv_obj_t * parent, int d, double f0, double f1, uint32_t color, int width)
{
    lv_obj_t * a = lv_arc_create(parent);
    lv_obj_remove_style_all(a);
    lv_obj_set_size(a, d, d);
    lv_obj_align(a, LV_ALIGN_TOP_MID, 0, 40);
    lv_arc_set_rotation(a, 135);
    lv_arc_set_bg_angles(a, (lv_value_precise_t)(f0 * GAUGE_SWEEP), (lv_value_precise_t)(f1 * GAUGE_SWEEP));
    lv_obj_set_style_arc_color(a, lv_color_hex(color), 0);
    lv_obj_set_style_arc_width(a, width, 0);
    lv_obj_set_style_arc_opa(a, LV_OPA_COVER, 0);
    lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_remove_flag(a, LV_OBJ_FLAG_CLICKABLE);
    return a;
}

static void gauge_build(ptdl_widget_t * w, wui_t * u, int width)
{
    bool small = width < 300;
    int d = u->d = small ? width - 48 : 250, th = small ? 16 : 22;
    if(small) lv_obj_set_style_pad_all(u->card, 12, 0);
    lv_obj_set_height(u->card, d + (small ? 64 : 86));
    u->name = label(u->card, f_s, COL_DIM, name_of(w));
    lv_obj_set_width(u->name, lv_pct(100));
    lv_label_set_long_mode(u->name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(u->name, LV_TEXT_ALIGN_CENTER, 0);
    arc_segment(u->card, d, 0, 1, COL_TRACK, th);
    for(int i = 0; i < w->nzones; i++) {
        double f0 = i == 0 ? 0 : fraction(w, w->zones[i].from), f1 = i + 1 < w->nzones ? fraction(w, w->zones[i + 1].from) : 1;
        if(f1 > f0) arc_segment(u->card, d, f0, f1, w->zones[i].color, th);
    }
    if(!w->nzones) {                 /* no zones: the arc fills up to the value */
        u->arc = arc_segment(u->card, d, 0, 1, COL_TRACK, th);
        lv_arc_set_range(u->arc, 0, 1000);
        lv_arc_set_bg_angles(u->arc, 0, GAUGE_SWEEP);
        lv_obj_set_style_arc_color(u->arc, lv_color_hex(w->color), LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(u->arc, th, LV_PART_INDICATOR);
        lv_obj_set_style_arc_opa(u->arc, LV_OPA_COVER, LV_PART_INDICATOR);
    }
    u->needle = lv_line_create(u->card);
    lv_obj_align(u->needle, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_size(u->needle, d, d);
    lv_obj_set_style_line_width(u->needle, small ? 5 : 6, 0);
    lv_obj_set_style_line_rounded(u->needle, true, 0);
    lv_obj_set_style_line_color(u->needle, lv_color_hex(COL_TEXT), 0);
    u->value = label(u->card, f_l, COL_TEXT, "—");
    lv_obj_align(u->value, LV_ALIGN_TOP_MID, 0, 40 + d / 2 + (small ? 14 : 34));
    u->sub = label(u->card, f_s, COL_DIM, "");
    lv_obj_align(u->sub, LV_ALIGN_TOP_MID, 0, 40 + d / 2 + (small ? 54 : 78));
    if(small) return;
    char buf[24];
    fmt_number(buf, sizeof buf, w->min, -1);
    lv_obj_t * l = label(u->card, f_s, COL_DIM, buf);
    lv_obj_align(l, LV_ALIGN_TOP_MID, -d / 2 + 26, 40 + d - 22);
    fmt_number(buf, sizeof buf, w->max, -1);
    l = label(u->card, f_s, COL_DIM, buf);
    lv_obj_align(l, LV_ALIGN_TOP_MID, d / 2 - 26, 40 + d - 22);
}

static void bar_build(ptdl_widget_t * w, wui_t * u, int width)
{
    int inner = width - 40;
    lv_obj_set_height(u->card, 156);
    u->name = label(u->card, f_s, COL_DIM, name_of(w));
    u->value = label(u->card, f_l, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 26);
    u->sub = label(u->card, f_s, COL_DIM, "");
    u->bar = lv_bar_create(u->card);
    lv_obj_remove_style_all(u->bar);
    lv_obj_set_size(u->bar, inner, 26);
    lv_obj_set_pos(u->bar, 0, 78);
    lv_bar_set_range(u->bar, 0, 1000);
    lv_obj_set_style_bg_color(u->bar, lv_color_hex(COL_TRACK), 0);
    lv_obj_set_style_bg_opa(u->bar, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(u->bar, 8, 0);
    lv_obj_set_style_bg_opa(u->bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(u->bar, 8, LV_PART_INDICATOR);
    for(int i = 0; i < w->nzones; i++) {        /* thin strip that shows where the zones are */
        double f0 = i == 0 ? 0 : fraction(w, w->zones[i].from), f1 = i + 1 < w->nzones ? fraction(w, w->zones[i + 1].from) : 1;
        if(f1 <= f0) continue;
        lv_obj_t * z = box(u->card, (int)((f1 - f0) * inner), 5, w->zones[i].color, 0);
        lv_obj_set_pos(z, (int)(f0 * inner), 110);
    }
}

static void value_build(ptdl_widget_t * w, wui_t * u)
{
    lv_obj_set_height(u->card, 156);
    u->name = label(u->card, f_s, COL_DIM, name_of(w));
    u->value = label(u->card, f_xl, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 38);
    u->sub = label(u->card, f_m, COL_DIM, "");
}

static void number_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e)
{
    double v = 0;
    bool ok = state_number(e, &v);
    char buf[72];
    if(ok) fmt_number(buf, sizeof buf, v, w->decimals);
    else snprintf(buf, sizeof buf, "%s", is_unavailable(e) || w->type != PTDL_W_VALUE ? "—" : e->state);
    lv_label_set_text(u->value, buf);
    lv_obj_set_style_text_color(u->value, lv_color_hex(ok || !is_unavailable(e) ? COL_TEXT : COL_DIM), 0);
    lv_label_set_text(u->sub, unit_of(w, e));
    if(w->type != PTDL_W_GAUGE) {     /* unit follows the number on the same baseline */
        lv_obj_update_layout(u->value);
        lv_obj_align_to(u->sub, u->value, LV_ALIGN_OUT_RIGHT_BOTTOM, 8, w->type == PTDL_W_VALUE ? -8 : -4);
    }
    double f = ok ? fraction(w, v) : 0;
    if(u->bar) {
        lv_bar_set_value(u->bar, (int32_t)(f * 1000), LV_ANIM_OFF);
        lv_obj_set_style_bg_color(u->bar, lv_color_hex(zone_color(w, v)), LV_PART_INDICATOR);
    }
    if(u->arc) lv_arc_set_value(u->arc, (int32_t)(f * 1000));
    if(u->needle) {
        double a = (135 + f * GAUGE_SWEEP) * M_PI / 180, c = u->d / 2.0, r0 = c * 0.3, r1 = c - (u->d < 200 ? 22 : 30);
        u->pts[0] = (lv_point_precise_t){(lv_value_precise_t)(c + cos(a) * r0), (lv_value_precise_t)(c + sin(a) * r0)};
        u->pts[1] = (lv_point_precise_t){(lv_value_precise_t)(c + cos(a) * r1), (lv_value_precise_t)(c + sin(a) * r1)};
        lv_line_set_points(u->needle, u->pts, 2);
        lv_obj_set_style_line_opa(u->needle, ok ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

/* ---------- switch ---------- */

static void widget_update(ptdl_widget_t * w, const ptdl_entity_t * e);

static void switch_pending_over(lv_timer_t * t)
{
    ptdl_widget_t * w = lv_timer_get_user_data(t);
    ((wui_t *)w->ui)->pending = NULL;           /* the timer deletes itself after this call */
    widget_update(w, ptdl_entity_get(w->entity));
}

/* The button never guesses: it shows "..." until Home Assistant reports the state the device
 * really has, or falls back to the last known state when nothing comes back. */
static void switch_clicked(lv_event_t * e)
{
    ptdl_widget_t * w = lv_event_get_user_data(e);
    wui_t * u = w->ui;
    if(ptdl_screen_off) return;                /* a tap on the dark display must never switch anything */
    if(ptdl_ha_state() != PTDL_HA_ONLINE) return;
    ptdl_ha_activate(w->entity);
    lv_label_set_text(u->value, "...");
    if(u->pending) lv_timer_reset(u->pending);
    else {
        u->pending = lv_timer_create(switch_pending_over, ptdl_is_push_entity(w->entity) ? 1000 : 10000, w);
        lv_timer_set_repeat_count(u->pending, 1);
    }
}

static void switch_build(ptdl_widget_t * w, wui_t * u, int width)
{
    lv_obj_set_height(u->card, w->tab < 0 ? FOOTER_ROW : 124);
    lv_obj_add_flag(u->card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(u->card, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(u->card, switch_clicked, LV_EVENT_CLICKED, w);
    u->name = label(u->card, width < 300 ? f_s : f_m, COL_TEXT, name_of(w));
    lv_obj_set_width(u->name, lv_pct(100));
    lv_label_set_long_mode(u->name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(u->name, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(u->name, LV_ALIGN_CENTER, 0, -16);
    u->value = label(u->card, f_s, COL_DIM, "—");
    lv_obj_align(u->value, LV_ALIGN_CENTER, 0, 22);
}

static void switch_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e)
{
    bool push = ptdl_is_push_entity(w->entity);
    if(u->pending) { lv_timer_delete(u->pending); u->pending = NULL; }
    bool gone = push ? !e || !e->known || !strcmp(e->state, "unavailable") : is_unavailable(e), on = !gone && !push && !strcmp(e->state, "on");
    lv_obj_set_style_bg_color(u->card, lv_color_hex(on ? w->color : COL_CARD), 0);
    lv_obj_set_style_text_color(u->name, lv_color_hex(on ? COL_DARK : gone ? COL_DIM : COL_TEXT), 0);
    lv_obj_set_style_text_color(u->value, lv_color_hex(on ? COL_DARK : COL_DIM), 0);
    lv_obj_set_style_border_color(u->card, lv_color_hex(gone ? COL_TRACK : w->color), 0);
    const char * txt = gone ? "—" : push ? "" : on ? (ptdl_info.german ? "Ein" : "On") : !strcmp(e->state, "off") ? (ptdl_info.german ? "Aus" : "Off") : e->state;
    lv_label_set_text(u->value, txt);
}

/* ---------- trip meter ---------- */

static void fmt_duration(char * out, size_t len, long s)
{
    long d = s / 86400, h = s / 3600 % 24, m = s / 60 % 60;
    if(d) snprintf(out, len, "%ld d %ld h", d, h);
    else if(h) snprintf(out, len, "%ld h %02ld min", h, m);
    else snprintf(out, len, "%ld min", m);
}

static void trip_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e)
{
    ptdl_trip_t * t = &w->trip;
    double cur = 0;
    bool ok = state_number(e, &cur);
    if(ok) {
        /* The source went down, so it was reset or replaced: keep what was counted and go on from its
         * new reading. The count itself never goes down. */
        if(t->state == PTDL_TRIP_RUNNING && cur < (t->has_last ? t->last : t->base) - 1e-9) {
            if(t->has_last && t->last > t->base) t->acc += t->last - t->base;
            t->base = cur;
            ptdl_trip_save(w);
        }
        t->last = cur;
        t->has_last = true;
    }
    char buf[64], dur[32];
    bool show = t->state != PTDL_TRIP_RUNNING || ok || t->has_last;
    double v = t->acc + (t->state == PTDL_TRIP_RUNNING ? (ok ? cur : t->last) - t->base : 0);
    if(show) fmt_number(buf, sizeof buf, v < 0 ? 0 : v, w->decimals < 0 ? 2 : w->decimals); else snprintf(buf, sizeof buf, "—");
    lv_label_set_text(u->value, buf);
    lv_obj_set_style_text_color(u->value, lv_color_hex(t->state == PTDL_TRIP_RUNNING && !ok ? COL_DIM : COL_TEXT), 0);
    lv_label_set_text(u->sub, unit_of(w, e));
    lv_obj_update_layout(u->value);
    lv_obj_align_to(u->sub, u->value, LV_ALIGN_OUT_RIGHT_BOTTOM, 8, -8);

    if(u->t_cost) {
        if(show) {
            snprintf(buf, sizeof buf, "%.2f %s", (v < 0 ? 0 : v) * t->price, w->currency);
            if(ptdl_info.german) for(char * p = buf; *p; p++) if(*p == '.') *p = ',';
            lv_label_set_text(u->t_cost, buf);
        }
        else lv_label_set_text(u->t_cost, "");
        snprintf(buf, sizeof buf, u->d ? "%.1f ct/%s" : "%.1f ct", t->price * 100, unit_of(w, e));
        if(ptdl_info.german) for(char * p = buf; *p; p++) if(*p == '.') *p = ',';
        lv_label_set_text(u->t_price, buf);
    }
    time_t now = time(NULL);
    long run = t->elapsed + (t->state == PTDL_TRIP_RUNNING && now > t->from ? (long)(now - t->from) : 0);
    fmt_duration(dur, sizeof dur, run);
    bool de = ptdl_info.german;
    if(t->state == PTDL_TRIP_STOPPED) snprintf(buf, sizeof buf, "%s", de ? "Bereit" : "Ready");
    else snprintf(buf, sizeof buf, "%s  ·  %s", t->state == PTDL_TRIP_RUNNING ? (de ? "Läuft" : "Running") : (de ? "Pausiert" : "Paused"), dur);
    lv_label_set_text(u->t_state, buf);
    lv_obj_set_style_text_color(u->t_state, lv_color_hex(t->state == PTDL_TRIP_RUNNING ? w->color : COL_DIM), 0);
    if(t->since) {
        struct tm tm;
        localtime_r(&t->since, &tm);
        lv_label_set_text_fmt(u->t_since, de ? "seit %d.%d. %02d:%02d" : "since %d/%d %02d:%02d", tm.tm_mday, tm.tm_mon + 1, tm.tm_hour, tm.tm_min);
    }
    else lv_label_set_text(u->t_since, ok || is_unavailable(e) == false ? "" : (de ? "Quelle nicht erreichbar" : "Source unavailable"));
    /* A momentary reading such as power in W is not something a trip meter can count */
    const char * sc = ptdl_entity_attr_str(e, "state_class");
    if(sc && !strcmp(sc, "measurement")) {
        lv_label_set_text(u->t_since, de ? "Quelle ist ein Messwert, kein Zähler" : "Source is a reading, not a meter");
        lv_obj_set_style_text_color(u->t_since, lv_color_hex(0xf0913a), 0);
    }
    else lv_obj_set_style_text_color(u->t_since, lv_color_hex(COL_DIM), 0);
    lv_label_set_text(u->t_go_lbl, t->state == PTDL_TRIP_RUNNING ? (de ? "Pause" : "Pause") : t->state == PTDL_TRIP_PAUSED ? (de ? "Weiter" : "Resume") : "Start");
    lv_obj_set_style_bg_color(u->t_go, lv_color_hex(t->state == PTDL_TRIP_RUNNING ? COL_TRACK : w->color), 0);
    lv_obj_set_style_text_color(u->t_go_lbl, lv_color_hex(t->state == PTDL_TRIP_RUNNING ? COL_TEXT : COL_DARK), 0);
}

static void trip_go(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    ptdl_trip_t * t = &w->trip;
    const ptdl_entity_t * e = ptdl_entity_get(w->entity);
    double cur = 0;
    bool ok = state_number(e, &cur);
    time_t now = time(NULL);
    if(ptdl_screen_off) return;
    if(t->state == PTDL_TRIP_RUNNING) {                       /* pause */
        if(ok || t->has_last) t->acc += (ok ? cur : t->last) - t->base;
        if(now > t->from) t->elapsed += (long)(now - t->from);
        t->state = PTDL_TRIP_PAUSED;
    }
    else {                                                      /* start or resume: needs a reading to count from */
        if(!ok) return;
        if(t->state == PTDL_TRIP_STOPPED) { t->acc = 0; t->elapsed = 0; t->since = now; }
        t->base = cur;
        t->from = now;
        t->state = PTDL_TRIP_RUNNING;
    }
    ptdl_trip_save(w);
    trip_update(w, w->ui, e);
}

static void trip_reset(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    if(ptdl_screen_off) return;
    double price = w->trip.price;               /* the price stays */
    memset(&w->trip, 0, sizeof w->trip);
    w->trip.price = price;
    ptdl_trip_save(w);
    trip_update(w, w->ui, ptdl_entity_get(w->entity));
}

/* A short tap on the reset button does nothing but say how it works */
static void trip_reset_hint(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    wui_t * u = w->ui;
    if(ptdl_screen_off) return;
    lv_label_set_text(u->t_since, ptdl_info.german ? "Zum Nullen gedrückt halten" : "Hold to set to zero");
}

static lv_obj_t * trip_button(lv_obj_t * parent, int x, int y, int bw, uint32_t color, const char * text, lv_obj_t ** lbl)
{
    lv_obj_t * b = box(parent, bw, 60, color, 12);
    lv_obj_set_pos(b, x, y);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(b, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_t * l = label(b, f_s, COL_TEXT, text);
    lv_obj_center(l);
    if(lbl) *lbl = l;
    return b;
}

/* Price buttons: a tap changes it by 0.1 ct, holding by 1 ct per step; saved on release */
static void trip_price(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    wui_t * u = w->ui;
    lv_event_code_t code = lv_event_get_code(ev);
    if(ptdl_screen_off) return;
    if(code == LV_EVENT_RELEASED) { ptdl_trip_save(w); return; }
    double step = (code == LV_EVENT_SHORT_CLICKED ? 0.001 : 0.01) * (lv_event_get_target(ev) == u->t_minus ? -1 : 1);
    double p = round((w->trip.price + step) * 1000) / 1000;
    w->trip.price = p < 0 ? 0 : p > 9.999 ? 9.999 : p;
    trip_update(w, u, ptdl_entity_get(w->entity));
}

static void trip_build(ptdl_widget_t * w, wui_t * u, int width)
{
    int inner = width - 40, bw = (inner - 10) * 3 / 5;
    ptdl_trip_load(w);
    int by = w->price > 0 ? 244 : 172;
    lv_obj_set_height(u->card, by + 100);
    u->name = label(u->card, f_s, COL_DIM, name_of(w));
    u->value = label(u->card, f_xl, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 30);
    u->sub = label(u->card, f_m, COL_DIM, "");
    u->t_state = label(u->card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->t_state, 0, 106);
    u->t_since = label(u->card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->t_since, 0, 134);
    if(w->price > 0) {
        bool wide = inner > 400;
        int pw = wide ? 190 : 86;               /* room for the price between its two buttons */
        u->d = wide;
        for(int i = 0; i < 2; i++) {
            lv_obj_t * b = trip_button(u->card, i * (56 + pw), 172, 56, COL_TRACK, i ? "+" : "\xE2\x88\x92", NULL);
            if(!i) u->t_minus = b;
            lv_obj_add_event_cb(b, trip_price, LV_EVENT_SHORT_CLICKED, w);
            lv_obj_add_event_cb(b, trip_price, LV_EVENT_LONG_PRESSED_REPEAT, w);
            lv_obj_add_event_cb(b, trip_price, LV_EVENT_RELEASED, w);
        }
        lv_obj_t * pc = lv_obj_create(u->card);
        lv_obj_remove_style_all(pc);
        lv_obj_set_size(pc, pw, 60);
        lv_obj_set_pos(pc, 56, 172);
        lv_obj_remove_flag(pc, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        u->t_price = label(pc, f_s, COL_TEXT, "");
        lv_obj_center(u->t_price);
        u->t_cost = label(u->card, wide ? f_l : f_m, COL_TEXT, "");
        lv_obj_align(u->t_cost, LV_ALIGN_TOP_RIGHT, 0, wide ? 184 : 190);
    }
    u->t_go = trip_button(u->card, 0, by, bw, w->color, "Start", &u->t_go_lbl);
    lv_obj_add_event_cb(u->t_go, trip_go, LV_EVENT_CLICKED, w);
    /* Reset needs a long press, so a stray touch cannot wipe the count */
    const char * txt = ptdl_info.german ? (inner > 400 ? "Null (halten)" : "Null") : (inner > 400 ? "Zero (hold)" : "Zero");
    lv_obj_t * r = trip_button(u->card, bw + 10, by, inner - bw - 10, COL_TRACK, txt, NULL);
    lv_obj_add_event_cb(r, trip_reset, LV_EVENT_LONG_PRESSED, w);
    lv_obj_add_event_cb(r, trip_reset_hint, LV_EVENT_SHORT_CLICKED, w);
}

/* ---------- energy ---------- */

static const struct { const char * en, * de; uint32_t color; } e_rows[5] = {
    {"Solar", "Solar", 0xf2c94c}, {"Shore power", "Landstrom", 0x4a9eff}, {"Battery out", "Batterie entladen", 0x3fb950},
    {"Battery in", "Batterie geladen", 0xa371f7}, {"Consumption", "Verbrauch", 0xe6e9ee},
};
static const ptdl_ekind_t e_kind[4] = {PTDL_E_SOLAR, PTDL_E_GRID_IN, PTDL_E_BAT_OUT, PTDL_E_BAT_IN};
#define E_CHART_H 150

static void energy_build(wui_t * u, int width)
{
    int inner = width - 40;
    static const int col_right[3] = {330, 170, 0};      /* distance of the value columns from the right edge */
    lv_obj_set_height(u->card, 620);
    label(u->card, f_s, COL_DIM, ptdl_info.german ? "Energie in kWh" : "Energy in kWh");
    static const char * head_en[] = {"Today", "7 days", "Month"}, * head_de[] = {"Heute", "7 Tage", "Monat"};
    for(int c = 0; c < 3; c++) {
        lv_obj_t * h = label(u->card, f_s, COL_DIM, (ptdl_info.german ? head_de : head_en)[c]);
        lv_obj_set_width(h, 150);
        lv_obj_set_style_text_align(h, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(h, inner - col_right[c] - 150, 0);
    }
    for(int r = 0; r < 5; r++) {
        int y = 40 + r * 48 + (r == 4 ? 10 : 0);
        lv_obj_t * dot = box(u->card, 14, 14, e_rows[r].color, 7);
        lv_obj_set_pos(dot, 0, y + 10);
        lv_obj_t * n = label(u->card, f_s, COL_TEXT, ptdl_info.german ? e_rows[r].de : e_rows[r].en);
        lv_obj_set_pos(n, 26, y + 4);
        for(int c = 0; c < 3; c++) {
            u->e_val[r][c] = label(u->card, r == 4 ? f_l : f_m, COL_TEXT, "—");
            lv_obj_set_width(u->e_val[r][c], 150);
            lv_obj_set_style_text_align(u->e_val[r][c], LV_TEXT_ALIGN_RIGHT, 0);
            lv_obj_set_pos(u->e_val[r][c], inner - col_right[c] - 150, y - (r == 4 ? 6 : 0));
        }
    }
    lv_obj_t * line = box(u->card, inner, 2, COL_TRACK, 0);
    lv_obj_set_pos(line, 0, 316);
    lv_obj_t * cap = label(u->card, f_s, COL_DIM, ptdl_info.german ? "Bezug je Tag" : "Supply per day");
    lv_obj_set_pos(cap, 0, 330);
    int cw = inner / 7;
    for(int d = 0; d < 7; d++) {
        lv_obj_t * col = box(u->card, cw, E_CHART_H + 64, COL_CARD, 0);
        lv_obj_set_pos(col, d * cw, 366);
        u->e_sum[d] = label(col, f_s, COL_DIM, "");
        for(int k = 0; k < 3; k++) u->e_seg[d][k] = box(col, cw - 28, 0, e_rows[k].color, 4);
        u->e_day[d] = label(col, f_s, COL_DIM, "");
        lv_obj_align(u->e_day[d], LV_ALIGN_BOTTOM_MID, 0, 0);
    }
    u->e_msg = label(u->card, f_m, 0xf08c2e, "");
    lv_obj_set_width(u->e_msg, inner);
    lv_label_set_long_mode(u->e_msg, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_pos(u->e_msg, 0, 420);
}

static double e_sum(ptdl_ekind_t k, int from, int to)
{
    double s = 0;
    for(int d = from < 0 ? 0 : from; d <= to && d < ptdl_energy.ndays; d++) s += ptdl_energy.kwh[k][d];
    return s;
}

static void e_set(lv_obj_t * l, double v, bool has)
{
    char buf[24];
    if(!has) { lv_label_set_text(l, ""); return; }
    fmt_number(buf, sizeof buf, v, fabs(v) < 100 ? 1 : 0);
    lv_label_set_text(l, buf);
}

static void energy_update(wui_t * u)
{
    const ptdl_energy_t * en = &ptdl_energy;
    bool any = false;
    for(int k = 0; k < PTDL_E_KINDS; k++) any |= en->has[k];
    lv_label_set_text(u->e_msg, !en->loaded || any ? "" : ptdl_info.german
                      ? "Im Energie-Dashboard von Home Assistant sind keine Quellen eingerichtet."
                      : "No sources are set up in the Home Assistant energy dashboard.");
    int today = en->ndays - 1, from[3] = {today, today - 6, en->month_first};
    for(int c = 0; c < 3; c++) {
        double v[4], cons;
        for(int r = 0; r < 4; r++) {
            v[r] = e_sum(e_kind[r], from[c], today);
            e_set(u->e_val[r][c], v[r], en->loaded && en->has[e_kind[r]]);
        }
        cons = v[0] + v[1] + v[2] - v[3] - e_sum(PTDL_E_GRID_OUT, from[c], today);
        e_set(u->e_val[4][c], cons < 0 ? 0 : cons, en->loaded && any);
    }
    double max = 0.5;
    for(int d = 0; d < 7; d++) {
        int i = today - 6 + d;
        double s = i < 0 ? 0 : en->kwh[PTDL_E_SOLAR][i] + en->kwh[PTDL_E_GRID_IN][i] + en->kwh[PTDL_E_BAT_OUT][i];
        if(s > max) max = s;
    }
    for(int d = 0; d < 7; d++) {
        int i = today - 6 + d, y = E_CHART_H + 30;
        double sum = 0;
        for(int k = 0; k < 3; k++) {
            double v = i < 0 || !en->loaded ? 0 : en->kwh[e_kind[k]][i];
            int h = (int)(v / max * E_CHART_H + 0.5);
            sum += v;
            y -= h;
            lv_obj_set_height(u->e_seg[d][k], h);
            lv_obj_align(u->e_seg[d][k], LV_ALIGN_TOP_MID, 0, y);
        }
        if(en->loaded && any && i >= 0) {
            time_t t = en->day0 + (time_t)i * 86400 + 43200;
            struct tm tm;
            localtime_r(&t, &tm);
            lv_label_set_text(u->e_day[d], weekday(tm.tm_wday, false));
            e_set(u->e_sum[d], sum, true);
        }
        else { lv_label_set_text(u->e_day[d], ""); lv_label_set_text(u->e_sum[d], ""); }
        lv_obj_align(u->e_sum[d], LV_ALIGN_TOP_MID, 0, y - 28);
    }
}

/* ---------- places ---------- */

static int pl_cat, pl_radius[PTDL_PL_CATS] = {10, 3, 25, 5, 15, 10, 10}, page_h;
static ptdl_place_t pl_item;            /* the place whose details are open */

static bool places_pos(const ptdl_widget_t * w, double * lat, double * lon)
{
    const char * t = getenv("PTDL_TEST_POSITION");          /* development: "lat,lon" */
    if(t && sscanf(t, "%lf,%lf", lat, lon) == 2) return true;
    const ptdl_entity_t * e = ptdl_entity_get(w->entity);
    return e && e->known && ptdl_entity_attr_num(e, "latitude", lat) && ptdl_entity_attr_num(e, "longitude", lon);
}

static void fmt_dist(char * out, size_t len, double km)
{
    if(km < 1) snprintf(out, len, "%d m", (int)(km * 100 + 0.5) * 10);
    else {
        snprintf(out, len, "%.*f km", km < 20 ? 1 : 0, km);
        if(ptdl_info.german) for(char * p = out; *p; p++) if(*p == '.') *p = ',';
    }
}

static const char * dir_name(int d)
{
    static const char * en[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}, * de[] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
    return (ptdl_info.german ? de : en)[d & 7];
}

static void places_status(ptdl_widget_t * w, wui_t * u)
{
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    bool de = ptdl_info.german;
    double lat, lon;
    char buf[160];
    uint32_t col = COL_DIM;
    if(!places_pos(w, &lat, &lon)) { snprintf(buf, sizeof buf, de ? "Kein Standort: %s liefert keine Koordinaten" : "No position: %s has no coordinates", w->entity); col = 0xf08c2e; }
    else if(p->state == PTDL_PL_LOADING) snprintf(buf, sizeof buf, "%s", de ? "Lade Orte ..." : "Loading places ...");
    else if(p->state == PTDL_PL_ERROR) { snprintf(buf, sizeof buf, "%s", de ? "Kartendienst nicht erreichbar" : "Map service not reachable"); col = 0xf08c2e; }
    else if(p->state == PTDL_PL_OK) {
        struct tm tm;
        localtime_r(&p->t, &tm);
        if(!p->n) snprintf(buf, sizeof buf, "%s", de ? "Nichts gefunden" : "Nothing found");
        else if(p->truncated) snprintf(buf, sizeof buf, de ? "Die nächsten %d · %02d:%02d" : "Nearest %d · %02d:%02d", p->n, tm.tm_hour, tm.tm_min);
        else snprintf(buf, sizeof buf, de ? "%d Orte · %02d:%02d" : "%d places · %02d:%02d", p->n, tm.tm_hour, tm.tm_min);
    }
    else buf[0] = 0;
    lv_label_set_text(u->p_status, buf);
    lv_obj_set_style_text_color(u->p_status, lv_color_hex(col), 0);
}

static void places_row_clicked(lv_event_t * ev);

static void places_render(ptdl_widget_t * w, wui_t * u)
{
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    int inner = u->track_w;
    double lat = 0, lon = 0;
    bool pos = places_pos(w, &lat, &lon);
    for(int i = 0; i < PTDL_PL_CATS; i++) {
        lv_obj_set_style_bg_color(u->p_chip[i], lv_color_hex(i == pl_cat ? w->color : COL_TRACK), 0);
        lv_obj_set_style_text_color(lv_obj_get_child(u->p_chip[i], 0), lv_color_hex(i == pl_cat ? COL_DARK : COL_TEXT), 0);
    }
    lv_label_set_text_fmt(u->p_radius, ptdl_info.german ? "Umkreis\n%d km" : "Radius\n%d km", pl_radius[pl_cat]);
    places_status(w, u);
    lv_obj_clean(u->p_list);
    lv_obj_scroll_to_y(u->p_list, 0, LV_ANIM_OFF);
    if(pl_cat == 5) {           /* always there, with or without internet */
        bool de = ptdl_info.german;
        lv_obj_t * row = box(u->p_list, inner, 92, 0x5a1d22, 12);
        lv_obj_set_style_pad_hor(row, 16, 0);
        lv_obj_t * n = label(row, f_l, 0xffffff, de ? "Notruf 112" : "Emergency 112");
        lv_obj_set_pos(n, 0, 6);
        lv_obj_t * s = label(row, f_s, 0xf0c8cb, de ? "Rettungsdienst, Feuerwehr, Polizei · EU-weit, kostenlos" : "Ambulance, fire, police · EU-wide, free of charge");
        lv_obj_set_pos(s, 0, 54);
        /* Advice lines differ from country to country. Only numbers that were checked are listed here;
         * for any other country the row is left out rather than guessed. */
        if(!strcmp(p->country, "DE")) {
            row = box(u->p_list, inner, 92, 0x1d3a5a, 12);
            lv_obj_set_style_pad_hor(row, 16, 0);
            lv_obj_set_style_margin_top(row, 8, 0);
            n = label(row, f_l, 0xffffff, de ? "Ärztlicher Rat 116 117" : "Medical advice 116 117");
            lv_obj_set_pos(n, 0, 6);
            s = label(row, f_s, 0xc8d8f0, de ? "Bereitschaftsdienst, wenn es kein Notfall ist · Deutschland" : "On-call doctors, when it is not an emergency · Germany");
            lv_obj_set_pos(s, 0, 54);
        }
    }
    for(int i = 0; i < p->n; i++) {
        const ptdl_place_t * it = &p->items[i];
        char buf[220], dist[24];
        lv_obj_t * row = box(u->p_list, inner, 82, COL_CARD, 0);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(row, lv_color_hex(COL_TRACK), LV_STATE_PRESSED);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_color(row, lv_color_hex(COL_TRACK), 0);
        lv_obj_set_style_border_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_user_data(row, (void *)(intptr_t)i);
        lv_obj_add_event_cb(row, places_row_clicked, LV_EVENT_CLICKED, w);
        const char * kind = ptdl_place_kind(it->kind, ptdl_info.german);
        snprintf(buf, sizeof buf, "%s%s", it->notable ? "\xE2\x98\x85 " : "", it->name[0] ? it->name : kind);
        lv_obj_t * n = label(row, f_m, COL_TEXT, buf);
        lv_label_set_long_mode(n, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_size(n, inner - 130, 32);
        lv_obj_set_pos(n, 0, 6);
        snprintf(buf, sizeof buf, "%s%s%s", it->name[0] ? kind : "", it->name[0] && it->info[0] ? " · " : "", it->info);
        lv_obj_t * s = label(row, f_s, COL_DIM, buf);
        lv_label_set_long_mode(s, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_set_size(s, inner - 130, 26);
        lv_obj_set_pos(s, 0, 44);
        fmt_dist(dist, sizeof dist, pos ? ptdl_geo_km(lat, lon, it->lat, it->lon) : it->dist_km);
        lv_obj_t * d = label(row, f_m, COL_TEXT, dist);
        lv_obj_align(d, LV_ALIGN_TOP_RIGHT, 0, 6);
        lv_obj_t * c = label(row, f_s, COL_DIM, pos ? dir_name(ptdl_geo_dir(lat, lon, it->lat, it->lon)) : "");
        lv_obj_align(c, LV_ALIGN_TOP_RIGHT, 0, 44);
    }
}

/* Asks for the places of the chosen category when what is there no longer fits. Without a tap
 * this only happens while the widget can be seen, and at most every ten minutes. */
static void places_check(ptdl_widget_t * w, wui_t * u, bool user)
{
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    double lat, lon;
    time_t now = time(NULL);
    int radius = pl_radius[pl_cat];
    if(p->state == PTDL_PL_LOADING || !places_pos(w, &lat, &lon)) return;
    double moved = p->state == PTDL_PL_NONE ? 0 : ptdl_geo_km(p->lat, p->lon, lat, lon), far = radius * 0.15 < 1 ? 1 : radius * 0.15;
    bool stale = p->state != PTDL_PL_OK || p->radius_km != radius || moved > far || now - p->t > 86400;
    if(!stale) return;
    if(user) { if(p->state == PTDL_PL_ERROR && p->radius_km == radius && now - p->t_try < 5) return; }
    else {
        if(ptdl_screen_off || w->tab != ptdl_ui_active_tab()) return;
        if(p->state != PTDL_PL_NONE && now - p->t_try < 600) return;
    }
    ptdl_places_request(pl_cat, lat, lon, radius);
    if(ptdl_places_get(pl_cat)->state == PTDL_PL_LOADING) places_status(w, u);
}

static void places_chip(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    if(ptdl_screen_off) return;
    pl_cat = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(ev));
    places_render(w, w->ui);
    places_check(w, w->ui, true);
}

static void places_radius(lv_event_t * ev)
{
    static const int steps[] = {2, 5, 10, 25, 50};
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    if(ptdl_screen_off) return;
    int next = steps[0];
    for(int i = 0; i < 5; i++) if(steps[i] > pl_radius[pl_cat]) { next = steps[i]; break; }
    pl_radius[pl_cat] = next;
    places_render(w, w->ui);
    places_check(w, w->ui, true);
}

static void places_wiki_text(wui_t * u)
{
    if(!u->p_detail || !u->p_wiki) return;
    ptdl_pl_state_t st;
    const char * txt = ptdl_places_wiki(pl_item.wiki, &st);
    bool de = ptdl_info.german;
    lv_label_set_text(u->p_wiki, st == PTDL_PL_LOADING ? (de ? "Lade Wikipedia ..." : "Loading Wikipedia ...") : txt ? txt : (de ? "Kein Wikipedia-Text verfügbar." : "No Wikipedia text available."));
    lv_label_set_text(u->p_wiki_by, txt ? (de ? "Text: Wikipedia, Lizenz CC BY-SA" : "Text: Wikipedia, licence CC BY-SA") : "");
}

static void places_close(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    wui_t * u = w->ui;
    if(ptdl_screen_off || !u->p_detail) return;
    lv_obj_delete_async(u->p_detail);
    u->p_detail = u->p_wiki = u->p_wiki_by = NULL;
}

static void detail_line(lv_obj_t * parent, int width, const lv_font_t * font, uint32_t color, const char * prefix, const char * text)
{
    if(!text[0]) return;
    lv_obj_t * l = label(parent, font, color, "");
    lv_obj_set_width(l, width);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text_fmt(l, "%s%s", prefix, text);
}

static void places_open(ptdl_widget_t * w, wui_t * u)
{
    int inner = u->track_w;
    bool de = ptdl_info.german;
    char buf[160], dist[24];
    double lat, lon;
    if(u->p_detail) lv_obj_delete(u->p_detail);
    lv_obj_t * d = u->p_detail = box(u->card, inner, lv_obj_get_content_height(u->card), COL_CARD, 0);
    lv_obj_set_pos(d, 0, 0);
    lv_obj_add_flag(d, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(d, LV_DIR_VER);
    lv_obj_set_flex_flow(d, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(d, 12, 0);
    lv_obj_t * back = box(d, inner, 60, COL_TRACK, 12);
    lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(back, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(back, places_close, LV_EVENT_CLICKED, w);
    lv_obj_center(label(back, f_s, COL_TEXT, de ? "\xE2\x80\xB9  Zurück zur Liste" : "\xE2\x80\xB9  Back to the list"));
    const char * kind = ptdl_place_kind(pl_item.kind, de);
    detail_line(d, inner, f_l, COL_TEXT, "", pl_item.name[0] ? pl_item.name : kind);
    bool pos = places_pos(w, &lat, &lon);
    fmt_dist(dist, sizeof dist, pos ? ptdl_geo_km(lat, lon, pl_item.lat, pl_item.lon) : pl_item.dist_km);
    snprintf(buf, sizeof buf, "%s · %s%s%s", kind, dist, pos ? " " : "", pos ? dir_name(ptdl_geo_dir(lat, lon, pl_item.lat, pl_item.lon)) : "");
    detail_line(d, inner, f_m, w->color, "", buf);
    detail_line(d, inner, f_s, COL_TEXT, "", pl_item.info);
    detail_line(d, inner, f_s, COL_TEXT, de ? "Adresse: " : "Address: ", pl_item.addr);
    detail_line(d, inner, f_s, COL_TEXT, de ? "Geöffnet: " : "Open: ", pl_item.hours);
    detail_line(d, inner, f_s, COL_TEXT, de ? "Telefon: " : "Phone: ", pl_item.phone);
    detail_line(d, inner, f_s, COL_TEXT, "Web: ", pl_item.web);
    snprintf(buf, sizeof buf, "%.5f, %.5f", pl_item.lat, pl_item.lon);
    detail_line(d, inner, f_s, COL_DIM, de ? "Koordinaten: " : "Coordinates: ", buf);
    if(pl_item.wiki[0]) {
        lv_obj_t * line = box(d, inner, 2, COL_TRACK, 0);
        (void)line;
        u->p_wiki = label(d, f_s, COL_TEXT, "");
        lv_obj_set_width(u->p_wiki, inner);
        lv_label_set_long_mode(u->p_wiki, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_line_space(u->p_wiki, 6, 0);
        u->p_wiki_by = label(d, f_s, COL_DIM, "");
        places_wiki_text(u);
    }
}

static void places_row_clicked(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    int i = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(ev));
    if(ptdl_screen_off || i < 0 || i >= p->n) return;
    pl_item = p->items[i];
    places_open(w, w->ui);
}

static void places_build(ptdl_widget_t * w, wui_t * u, int width)
{
    static const char * en[] = {"Sights", "Food", "Camping", "Supplies", "Culture", "Help", "Repair"}, * de[] = {"Sehen", "Essen", "Camping", "Bedarf", "Kultur", "Hilfe", "Technik"};
    static const int slot[PTDL_PL_CATS] = {0, 1, 2, 4, 3, 6, 5};       /* where each category sits: two rows of four, the last place is the radius */
    int inner = width - 40, alone = 1, cw = (inner - 3 * 8) / 4;
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(&ptdl_info.widgets[i] != w && ptdl_info.widgets[i].tab == w->tab) alone = 0;
    int h = alone || page_h < 700 ? page_h : 700;
    const char * tc = getenv("PTDL_TEST_CATEGORY");       /* development */
    if(tc) pl_cat = atoi(tc) % PTDL_PL_CATS;
    u->track_w = inner;
    lv_obj_set_height(u->card, h);
    for(int i = 0; i < PTDL_PL_CATS; i++) {
        lv_obj_t * c = u->p_chip[i] = box(u->card, cw, 56, COL_TRACK, 12);
        lv_obj_set_pos(c, slot[i] % 4 * (cw + 8), slot[i] / 4 * 64);
        lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_opa(c, LV_OPA_70, LV_STATE_PRESSED);
        lv_obj_set_user_data(c, (void *)(intptr_t)i);
        lv_obj_add_event_cb(c, places_chip, LV_EVENT_CLICKED, w);
        lv_obj_center(label(c, f_s, COL_TEXT, (ptdl_info.german ? de : en)[i]));
    }
    u->p_status = label(u->card, f_s, COL_DIM, "");
    lv_label_set_long_mode(u->p_status, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(u->p_status, inner, 26);
    lv_obj_set_pos(u->p_status, 0, 130);
    lv_obj_t * r = box(u->card, cw, 56, COL_BG, 12);
    lv_obj_set_style_border_width(r, 2, 0);
    lv_obj_set_style_border_color(r, lv_color_hex(COL_TRACK), 0);
    lv_obj_set_style_border_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, 3 * (cw + 8), 64);
    lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(r, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(r, places_radius, LV_EVENT_CLICKED, w);
    u->p_radius = label(r, f_s, COL_TEXT, "");
    lv_obj_set_style_text_align(u->p_radius, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(u->p_radius, -2, 0);
    lv_obj_center(u->p_radius);
    int list_h = h - 40 - 166 - 34;
    u->p_list = box(u->card, inner, list_h, COL_CARD, 0);
    lv_obj_set_pos(u->p_list, 0, 166);
    lv_obj_add_flag(u->p_list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(u->p_list, LV_DIR_VER);
    lv_obj_set_flex_flow(u->p_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_t * by = label(u->card, f_s, COL_DIM, ptdl_info.german ? "Daten © OpenStreetMap-Mitwirkende" : "Data © OpenStreetMap contributors");
    lv_obj_set_pos(by, 0, 166 + list_h + 8);
    places_render(w, u);
}

void ptdl_ui_places_changed(int cat)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        ptdl_widget_t * w = &ptdl_info.widgets[i];
        if(w->type != PTDL_W_PLACES || !w->ui || cat != pl_cat) continue;
        places_render(w, w->ui);
        if(getenv("PTDL_DEMO_DETAIL") && ptdl_places_get(cat)->n) {       /* development: show the details of the first place */
            pl_item = ptdl_places_get(cat)->items[0];
            places_open(w, w->ui);
        }
    }
}

void ptdl_ui_places_wiki_changed(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(ptdl_info.widgets[i].type == PTDL_W_PLACES && ptdl_info.widgets[i].ui) places_wiki_text(ptdl_info.widgets[i].ui);
}

/* ---------- common ---------- */

static void widget_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    wui_t * u = w->ui;
    if(!u) return;
    switch(w->type) {
        case PTDL_W_WEATHER: case PTDL_W_WEATHER_COMPACT: weather_update(w, u, e); break;
        case PTDL_W_SWITCH: switch_update(w, u, e); break;
        case PTDL_W_ENERGY: energy_update(u); break;
        case PTDL_W_TRIP: trip_update(w, u, e); break;
        case PTDL_W_PLACES: places_status(w, u); places_check(w, u, false); break;
        default: number_update(w, u, e); break;
    }
}

static void widget_build(ptdl_widget_t * w, lv_obj_t * parent, int width)
{
    wui_t * u = calloc(1, sizeof *u);
    if(!u) return;
    w->ui = u;
    u->card = box(parent, width, 156, COL_CARD, 18);
    lv_obj_set_style_pad_all(u->card, 20, 0);
    if(w->type == PTDL_W_SWITCH) {
        lv_obj_set_style_border_width(u->card, 3, 0);
        lv_obj_set_style_border_opa(u->card, LV_OPA_COVER, 0);
        lv_obj_set_style_pad_all(u->card, 8, 0);
    }
    switch(w->type) {
        case PTDL_W_WEATHER: weather_build(w, u, width); break;
        case PTDL_W_WEATHER_COMPACT: weather_compact_build(w, u, width); break;
        case PTDL_W_ENERGY: energy_build(u, width); break;
        case PTDL_W_TRIP: trip_build(w, u, width); break;
        case PTDL_W_PLACES: places_build(w, u, width); break;
        case PTDL_W_GAUGE: gauge_build(w, u, width); break;
        case PTDL_W_BAR: bar_build(w, u, width); break;
        case PTDL_W_VALUE: value_build(w, u); break;
        case PTDL_W_SWITCH: switch_build(w, u, width); break;
    }
    widget_update(w, ptdl_entity_get(w->entity));
}

void ptdl_ui_entity_changed(const ptdl_entity_t * e)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        ptdl_widget_t * w = &ptdl_info.widgets[i];
        if(!strcmp(w->entity, e->id)) widget_update(w, e);
        else if(w->location[0] && !strcmp(w->location, e->id)) widget_update(w, ptdl_entity_get(w->entity));
    }
    for(int i = 0; i < ptdl_info.nfooter; i++) if(!strcmp(ptdl_info.footer[i].entity, e->id)) widget_update(&ptdl_info.footer[i], e);
}

/* Development: clicks the switch or button of an entity as a finger would, so the real handler runs.
 * Only switch widgets and footer buttons call a service. */
bool ptdl_ui_press(const char * entity_id)
{
    for(int i = 0; i < ptdl_info.nwidgets + ptdl_info.nfooter; i++) {
        ptdl_widget_t * w = i < ptdl_info.nwidgets ? &ptdl_info.widgets[i] : &ptdl_info.footer[i - ptdl_info.nwidgets];
        wui_t * u = w->ui;
        if(!u || w->type != PTDL_W_SWITCH || strcmp(w->entity, entity_id)) continue;
        lv_obj_send_event(u->card, LV_EVENT_CLICKED, NULL);
        return true;
    }
    return false;
}

void ptdl_ui_energy_changed(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(ptdl_info.widgets[i].type == PTDL_W_ENERGY && ptdl_info.widgets[i].ui) energy_update(ptdl_info.widgets[i].ui);
}

void ptdl_ui_ha_state(ptdl_ha_state_t s)
{
    if(!lbl_ha) return;
    static const char * en[] = {"Home Assistant offline", "Connecting ...", "", "No Home Assistant token", "Home Assistant refused login"};
    static const char * de[] = {"Home Assistant offline", "Verbinde ...", "", "Kein Home-Assistant-Token", "Home Assistant lehnt Anmeldung ab"};
    lv_label_set_text(lbl_ha, (ptdl_info.german ? de : en)[s]);
}

static void clock_timer(lv_timer_t * t)
{
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    char date[64];
    fmt_date(date, sizeof date, &tm);
    lv_label_set_text_fmt(lbl_time, "%02d:%02d   %s", tm.tm_hour, tm.tm_min, date);
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        wui_t * u = ptdl_info.widgets[i].ui;
        if(u && ptdl_info.widgets[i].type == PTDL_W_TRIP && tm.tm_sec == 0)       /* running time, once a minute */
            trip_update(&ptdl_info.widgets[i], u, ptdl_entity_get(ptdl_info.widgets[i].entity));
        if(u && ptdl_info.widgets[i].type == PTDL_W_PLACES) places_check(&ptdl_info.widgets[i], u, false);
        if(!u || !u->clock) continue;
        lv_label_set_text_fmt(u->clock, "%02d:%02d", tm.tm_hour, tm.tm_min);
        set_date(u, &tm);
    }
}

void ptdl_ui_create(int start_tab)
{
    if(!fonts_loaded) load_fonts();
    fonts_loaded = true;
    lv_display_t * disp = lv_display_get_default();
    int W = lv_display_get_horizontal_resolution(disp), H = lv_display_get_vertical_resolution(disp);
    lv_theme_t * th = lv_theme_default_init(disp, lv_color_hex(0x4a9eff), lv_color_hex(0x8b949e), true, f_m);
    lv_display_set_theme(disp, th);
    lv_obj_t * scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(COL_BG), 0);
    lv_obj_set_style_text_color(scr, lv_color_hex(COL_TEXT), 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lbl_time = label(scr, f_s, COL_DIM, "");
    lv_obj_set_pos(lbl_time, 16, 12);
    lbl_ha = label(scr, f_s, 0xf08c2e, "");
    lv_obj_align(lbl_ha, LV_ALIGN_TOP_RIGHT, -16, 12);

    int fcols = ptdl_info.footer_columns ? ptdl_info.footer_columns : ptdl_info.nfooter > 6 ? 4 : ptdl_info.nfooter;
    int frows = ptdl_info.nfooter ? (ptdl_info.nfooter + fcols - 1) / fcols : 0;
    int footer_h = frows ? frows * (FOOTER_ROW + GAP) + GAP : 0;
    page_h = H - TOP_H - footer_h - (ptdl_info.ntabs > 1 ? TAB_H : 0) - 2 * GAP;
    lv_obj_t * tv = tabview = lv_tabview_create(scr);
    lv_obj_set_pos(tv, 0, TOP_H);
    lv_obj_set_size(tv, W, H - TOP_H - footer_h);
    lv_obj_set_style_bg_color(tv, lv_color_hex(COL_BG), 0);
    lv_tabview_set_tab_bar_size(tv, ptdl_info.ntabs > 1 ? TAB_H : 0);
    lv_obj_set_style_bg_color(lv_tabview_get_tab_bar(tv), lv_color_hex(COL_BG), 0);
    lv_obj_t * pages[PTDL_MAX_TABS] = {0};
    for(int i = 0; i < ptdl_info.ntabs; i++) {
        lv_obj_t * p = pages[i] = lv_tabview_add_tab(tv, ptdl_info.tabs[i]);
        lv_obj_set_style_bg_opa(p, LV_OPA_TRANSP, 0);
        lv_obj_set_style_pad_all(p, GAP, 0);
        lv_obj_set_style_pad_gap(p, GAP, 0);
        lv_obj_set_flex_flow(p, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_scroll_dir(p, LV_DIR_VER);
    }
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        ptdl_widget_t * w = &ptdl_info.widgets[i];
        if(w->tab < 0 || w->tab >= ptdl_info.ntabs || !pages[w->tab]) continue;
        widget_build(w, pages[w->tab], (W - (w->div + 1) * GAP) / w->div);
    }
    if(start_tab > 0 && start_tab < ptdl_info.ntabs) lv_tabview_set_active(tv, (uint32_t)start_tab, LV_ANIM_OFF);

    if(ptdl_info.nfooter) {
        lv_obj_t * foot = box(scr, W, footer_h, COL_BG, 0);
        lv_obj_set_pos(foot, 0, H - footer_h);
        lv_obj_set_style_pad_all(foot, GAP, 0);
        lv_obj_set_style_pad_gap(foot, GAP, 0);
        lv_obj_set_flex_flow(foot, LV_FLEX_FLOW_ROW_WRAP);
        int bw = (W - GAP * (fcols + 1)) / fcols;
        for(int i = 0; i < ptdl_info.nfooter; i++) widget_build(&ptdl_info.footer[i], foot, bw);
    }
    clock_tm = lv_timer_create(clock_timer, 1000, NULL);
    clock_timer(NULL);
    ptdl_ui_ha_state(ptdl_ha_state());
}

int ptdl_ui_active_tab(void)
{
    return tabview ? (int)lv_tabview_get_tab_active(tabview) : 0;
}

/* Removes everything, so the layout can be loaded again */
void ptdl_ui_destroy(void)
{
    if(clock_tm) lv_timer_delete(clock_tm);
    clock_tm = NULL;
    lv_obj_clean(lv_screen_active());
    lbl_time = lbl_ha = tabview = NULL;
    for(int i = 0; i < ptdl_info.nwidgets + ptdl_info.nfooter; i++) {
        ptdl_widget_t * w = i < ptdl_info.nwidgets ? &ptdl_info.widgets[i] : &ptdl_info.footer[i - ptdl_info.nwidgets];
        wui_t * u = w->ui;
        if(u && u->pending) lv_timer_delete(u->pending);
        free(u);
        w->ui = NULL;
    }
}
