/* The panel: tabs with configurable widgets, a footer with switches that is always visible.
 * Each widget is a module of its own, ui_<name>.c. */
#include "ui_bar.h"
#include "ui_energy.h"
#include "ui_gauge.h"
#include "ui_places.h"
#include "ui_switch.h"
#include "ui_trip.h"
#include "ui_value.h"
#include "ui_weather.h"
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

const lv_font_t * f_s, * f_m, * f_l, * f_xl, * f_clock, * i_s, * i_m, * i_l, * i_xl;
int page_h;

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

lv_obj_t * box(lv_obj_t * parent, int w, int h, uint32_t color, int radius)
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

lv_obj_t * label(lv_obj_t * parent, const lv_font_t * font, uint32_t color, const char * text)
{
    lv_obj_t * l = lv_label_create(parent);
    if(font) lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_label_set_text(l, text);
    return l;
}

bool is_unavailable(const ptdl_entity_t * e)
{
    return !e || !e->known || !strcmp(e->state, "unavailable") || !strcmp(e->state, "unknown");
}

bool state_number(const ptdl_entity_t * e, double * out)
{
    if(is_unavailable(e)) return false;
    char * end;
    double v = strtod(e->state, &end);
    if(end == e->state || *end) return false;
    *out = v;
    return true;
}

void fmt_number(char * out, size_t len, double v, int decimals)
{
    if(decimals < 0) decimals = fabs(v - round(v)) < 0.05 || fabs(v) >= 1000 ? 0 : 1;
    snprintf(out, len, "%.*f", decimals, v);
    if(!strcmp(out, "-0")) snprintf(out, len, "0");
    if(ptdl_info.german) for(char * p = out; *p; p++) if(*p == '.') *p = ',';
}

const char * unit_of(const ptdl_widget_t * w, const ptdl_entity_t * e)
{
    if(w->unit[0]) return w->unit;
    const char * u = ptdl_entity_attr_str(e, "unit_of_measurement");
    return u ? u : "";
}

const char * name_of(const ptdl_widget_t * w)
{
    return w->name[0] ? w->name : w->entity;
}

const char * weekday(int wday, bool full)
{
    static const char * en[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    static const char * de[] = {"So", "Mo", "Di", "Mi", "Do", "Fr", "Sa"};
    static const char * en_f[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char * de_f[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
    return (ptdl_info.german ? (full ? de_f : de) : (full ? en_f : en))[wday % 7];
}

void fmt_date(char * out, size_t len, const struct tm * tm)
{
    static const char * en[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    static const char * de[] = {"Januar", "Februar", "März", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"};
    if(ptdl_info.german) snprintf(out, len, "%s, %d. %s", weekday(tm->tm_wday, true), tm->tm_mday, de[tm->tm_mon % 12]);
    else snprintf(out, len, "%s, %d %s", weekday(tm->tm_wday, true), tm->tm_mday, en[tm->tm_mon % 12]);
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
        case PTDL_W_PLACES: places_update(w, u); break;
        case PTDL_W_GAUGE: gauge_update(w, u, e); break;
        case PTDL_W_BAR: bar_update(w, u, e); break;
        case PTDL_W_VALUE: value_update(w, u, e); break;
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
        if(u && u->clock) weather_clock(u, &tm);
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
