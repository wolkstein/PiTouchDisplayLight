/* Places around the current position: categories, list and details. The data comes from places.c. */
#include "ui_places.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    wui_t base;
    lv_obj_t * chip[PTDL_PL_CATS], * status, * radius, * list;
    lv_obj_t * detail, * wiki, * wiki_by;       /* NULL while no details are open */
    int inner;                  /* width inside the padding */
    int listed;                 /* places in the list, those within the chosen radius */
} places_ui_t;

/* Not part of a widget's own state on purpose: all places widgets share them, and they must survive a
 * reload of the layout, so the chosen category and radius stay when the layout is saved in the editor. */
static const int steps[] = {2, 5, 10, 25, 50};       /* of the radius button, in km */
static int pl_cat, pl_radius[PTDL_PL_CATS] = {10, 5, 25, 5, 10, 10, 10};       /* each one of the steps */
static ptdl_place_t pl_item;            /* the place whose details are open */

static bool places_pos(const ptdl_widget_t * w, double * lat, double * lon)
{
    const char * t = getenv("PTDL_TEST_POSITION");          /* development: "lat,lon" */
    if(!(t && sscanf(t, "%lf,%lf", lat, lon) == 2)) {
        const ptdl_entity_t * e = ptdl_entity_get(w->entity);
        if(!(e && e->known && ptdl_entity_attr_num(e, "latitude", lat) && ptdl_entity_attr_num(e, "longitude", lon))) return false;
    }
    return fabs(*lat) <= 90 && fabs(*lon) <= 180;       /* false for NaN too */
}

static bool places_seen(const ptdl_widget_t * w)
{
    return !ptdl_screen_off && w->tab == ptdl_ui_active_tab();
}

/* Farther apart than what counts as the same place for a search of this radius */
static bool places_moved(double lat0, double lon0, double lat, double lon, int radius)
{
    return ptdl_geo_km(lat0, lon0, lat, lon) > (radius * 0.15 < 1 ? 1 : radius * 0.15);
}

static void fmt_dist(char * out, size_t len, double km)
{
    if(km < 1) snprintf(out, len, "%d m", (int)(km * 100 + 0.5) * 10);
    else {
        snprintf(out, len, "%.*f km", km < 20 ? 1 : 0, km);
        if(ptdl_info.lang == PTDL_LANG_DE) for(char * p = out; *p; p++) if(*p == '.') *p = ',';
    }
}

static const char * dir_name(int d)
{
    static const char * en[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"}, * de[] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
    return (ptdl_info.lang == PTDL_LANG_DE ? de : en)[d & 7];
}

static void places_status(ptdl_widget_t * w)
{
    places_ui_t * u = w->ui;
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    bool de = ptdl_info.lang == PTDL_LANG_DE;
    double lat, lon;
    char buf[160], dist[24];
    uint32_t col = COL_DIM;
    bool loading = false;
    if(!places_pos(w, &lat, &lon)) { snprintf(buf, sizeof buf, de ? "Kein Standort: %s liefert keine Koordinaten" : "No position: %s has no coordinates", w->entity); col = 0xf08c2e; }
    else if(p->state == PTDL_PL_LOADING) { snprintf(buf, sizeof buf, "%s", de ? "Lade Orte ..." : "Loading places ..."); loading = true; }
    else if(p->state == PTDL_PL_ERROR) {
        snprintf(buf, sizeof buf, "%s", p->too_large ? (de ? "Suche zu groß für den Kartendienst" : "Search too large for the map service")
                                                     : (de ? "Kartendienst nicht erreichbar" : "Map service not reachable"));
        col = 0xf08c2e;
    }
    else if(p->state == PTDL_PL_OK) {
        struct tm tm;
        localtime_r(&p->t, &tm);
        fmt_dist(dist, sizeof dist, p->full_km);
        const char * noun = u->listed == 1 ? (de ? "Ort" : "place") : (de ? "Orte" : "places");
        if(!u->listed && places_moved(p->list_lat, p->list_lon, lat, lon, pl_radius[pl_cat]))       /* nothing was searched here */
            snprintf(buf, sizeof buf, "%s", de ? "Standort geändert, zum Suchen tippen" : "Position changed, tap to search");
        else if(p->full_km <= 0) snprintf(buf, sizeof buf, de ? "%d %s, es gibt weitere · %02d:%02d" : "%d %s, there are more · %02d:%02d", u->listed, noun, tm.tm_hour, tm.tm_min);
        else if(p->full_km < p->radius_km) snprintf(buf, sizeof buf, de ? "%d %s, vollständig bis %s · %02d:%02d" : "%d %s, complete up to %s · %02d:%02d", u->listed, noun, dist, tm.tm_hour, tm.tm_min);
        else if(!u->listed) snprintf(buf, sizeof buf, "%s", de ? "Nichts gefunden" : "Nothing found");
        else snprintf(buf, sizeof buf, "%d %s · %02d:%02d", u->listed, noun, tm.tm_hour, tm.tm_min);
    }
    else buf[0] = 0;
    lv_label_set_text(u->status, buf);
    lv_obj_set_style_text_color(u->status, lv_color_hex(col), 0);
    /* While it loads the radius button looks like a switch that waits: a full, still bar behind the label */
    lv_color_t bg = lv_color_hex(COL_BG);
    lv_obj_set_style_bg_color(lv_obj_get_parent(u->radius), loading ? lv_color_mix(lv_color_hex(w->color), bg, LV_OPA_30) : bg, 0);
}

static void places_row_clicked(lv_event_t * ev);

static void places_render(ptdl_widget_t * w)
{
    places_ui_t * u = w->ui;
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    int inner = u->inner;
    double lat = 0, lon = 0;
    bool pos = places_pos(w, &lat, &lon);
    for(int i = 0; i < PTDL_PL_CATS; i++) {
        lv_obj_set_style_bg_color(u->chip[i], lv_color_hex(i == pl_cat ? w->color : COL_TRACK), 0);
        lv_obj_set_style_text_color(lv_obj_get_child(u->chip[i], 0), lv_color_hex(i == pl_cat ? COL_DARK : COL_TEXT), 0);
    }
    lv_label_set_text_fmt(u->radius, ptdl_info.lang == PTDL_LANG_DE ? "Umkreis\n%d km" : "Radius\n%d km", pl_radius[pl_cat]);
    lv_obj_clean(u->list);
    lv_obj_scroll_to_y(u->list, 0, LV_ANIM_OFF);
    if(pl_cat == 5) {           /* always there, with or without internet */
        bool de = ptdl_info.lang == PTDL_LANG_DE;
        lv_obj_t * row = box(u->list, inner, 92, 0x5a1d22, 12);
        lv_obj_set_style_pad_hor(row, 16, 0);
        lv_obj_t * n = label(row, f_l, 0xffffff, de ? "Notruf 112" : "Emergency 112");
        lv_obj_set_pos(n, 0, 6);
        lv_obj_t * s = label(row, f_s, 0xf0c8cb, de ? "Rettungsdienst, Feuerwehr, Polizei · EU-weit, kostenlos" : "Ambulance, fire, police · EU-wide, free of charge");
        lv_obj_set_pos(s, 0, 54);
        /* Advice lines differ from country to country. Only numbers that were checked are listed here;
         * for any other country the row is left out rather than guessed. */
        if(!strcmp(p->country, "DE")) {
            row = box(u->list, inner, 92, 0x1d3a5a, 12);
            lv_obj_set_style_pad_hor(row, 16, 0);
            lv_obj_set_style_margin_top(row, 8, 0);
            n = label(row, f_l, 0xffffff, de ? "Ärztlicher Rat 116 117" : "Medical advice 116 117");
            lv_obj_set_pos(n, 0, 6);
            s = label(row, f_s, 0xc8d8f0, de ? "Bereitschaftsdienst, wenn es kein Notfall ist · Deutschland" : "On-call doctors, when it is not an emergency · Germany");
            lv_obj_set_pos(s, 0, 54);
        }
    }
    u->listed = 0;
    for(int i = 0; i < p->n; i++) {
        const ptdl_place_t * it = &p->items[i];
        char buf[220], dist[24];
        double km = pos ? ptdl_geo_km(lat, lon, it->lat, it->lon) : it->dist_km;
        if(!(km <= pl_radius[pl_cat])) continue;    /* the list may be one for a larger radius; NaN is in none */
        u->listed++;
        lv_obj_t * row = box(u->list, inner, 82, COL_CARD, 0);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(row, lv_color_hex(COL_TRACK), LV_STATE_PRESSED);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_color(row, lv_color_hex(COL_TRACK), 0);
        lv_obj_set_style_border_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_user_data(row, (void *)(intptr_t)i);
        lv_obj_add_event_cb(row, places_row_clicked, LV_EVENT_CLICKED, w);
        const char * kind = ptdl_place_kind(it->kind, ptdl_info.lang == PTDL_LANG_DE);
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
        fmt_dist(dist, sizeof dist, km);
        lv_obj_t * d = label(row, f_m, COL_TEXT, dist);
        lv_obj_align(d, LV_ALIGN_TOP_RIGHT, 0, 6);
        lv_obj_t * c = label(row, f_s, COL_DIM, pos ? dir_name(ptdl_geo_dir(lat, lon, it->lat, it->lon)) : "");
        lv_obj_align(c, LV_ALIGN_TOP_RIGHT, 0, 44);
    }
    places_status(w);
}

/* Takes the list that is there when it holds every place within the chosen radius, and otherwise asks for
 * the places of the chosen category when what is there no longer fits. Without a tap this only happens
 * while the widget can be seen, and at most every ten minutes; once an hour when the same search, neither
 * moved nor with another radius, was too large for the map service. Until then an error stays, even if the
 * list that is there would do: a position that wavers would clear it and search again too soon. A radius that
 * could not be asked for when it was tapped, there being no position, is asked for without that wait. */
static void places_check(ptdl_widget_t * w, bool user, bool wait)
{
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    double lat, lon;
    time_t now = time(NULL);
    int radius = pl_radius[pl_cat];
    bool same = p->radius_km == radius, covered = false;
    if(!user && !places_seen(w)) return;        /* the category belongs to the widget that is shown */
    /* While it loads, only another radius asks again: places.c breaks off the running request */
    if((p->state == PTDL_PL_LOADING && same) || !places_pos(w, &lat, &lon)) return;
    if(p->t && now - p->t <= 86400 && !places_moved(p->list_lat, p->list_lon, lat, lon, radius)) {
        if(p->state == PTDL_PL_OK && same) return;
        covered = p->full_km >= radius;
    }
    if(user) { if(!covered && p->state == PTDL_PL_ERROR && same && now - p->t_try < 5) return; }
    else {
        bool again = p->state == PTDL_PL_ERROR && p->too_large && !places_moved(p->lat, p->lon, lat, lon, radius);
        if(p->state != PTDL_PL_NONE && same && now - p->t_try < (again ? 3600 : 600)) return;
    }
    if(covered) { ptdl_places_use(pl_cat, radius); return; }
    ptdl_places_request(pl_cat, lat, lon, radius, wait);
    if(ptdl_places_get(pl_cat)->state == PTDL_PL_LOADING) places_status(w);
}

static void places_chip(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    if(ptdl_screen_off) return;
    pl_cat = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(ev));
    places_render(w);
    places_check(w, true, false);
}

static void places_radius(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    if(ptdl_screen_off) return;
    int next = steps[0];
    for(int i = 0; i < 5; i++) if(steps[i] > pl_radius[pl_cat]) { next = steps[i]; break; }
    pl_radius[pl_cat] = next;
    places_render(w);
    places_check(w, true, true);
}

static void places_wiki_text(ptdl_widget_t * w)
{
    places_ui_t * u = w->ui;
    if(!u->detail || !u->wiki) return;
    ptdl_pl_state_t st;
    const char * txt = ptdl_places_wiki(pl_item.wiki, &st);
    bool de = ptdl_info.lang == PTDL_LANG_DE;
    lv_label_set_text(u->wiki, st == PTDL_PL_LOADING || st == PTDL_PL_NONE ? (de ? "Lade Wikipedia ..." : "Loading Wikipedia ...") : txt ? txt : (de ? "Kein Wikipedia-Text verfügbar." : "No Wikipedia text available."));
    lv_label_set_text(u->wiki_by, txt ? (de ? "Text: Wikipedia, Lizenz CC BY-SA" : "Text: Wikipedia, licence CC BY-SA") : "");
}

static void places_close(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    places_ui_t * u = w->ui;
    if(ptdl_screen_off || !u->detail) return;
    lv_obj_delete_async(u->detail);
    u->detail = u->wiki = u->wiki_by = NULL;
}

static void detail_line(lv_obj_t * parent, int width, const lv_font_t * font, uint32_t color, const char * prefix, const char * text)
{
    if(!text[0]) return;
    lv_obj_t * l = label(parent, font, color, "");
    lv_obj_set_width(l, width);
    lv_label_set_long_mode(l, LV_LABEL_LONG_MODE_WRAP);
    lv_label_set_text_fmt(l, "%s%s", prefix, text);
}

static void places_open(ptdl_widget_t * w)
{
    places_ui_t * u = w->ui;
    int inner = u->inner;
    bool de = ptdl_info.lang == PTDL_LANG_DE;
    char buf[160], dist[24];
    double lat, lon;
    if(u->detail) lv_obj_delete(u->detail);
    u->wiki = u->wiki_by = NULL;        /* a place without an article sets none */
    lv_obj_t * d = u->detail = box(u->base.card, inner, lv_obj_get_content_height(u->base.card), COL_CARD, 0);
    lv_obj_set_pos(d, 0, 0);
    lv_obj_add_flag(d, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);    /* or a touch reaches what lies under it */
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
        u->wiki = label(d, f_s, COL_TEXT, "");
        lv_obj_set_width(u->wiki, inner);
        lv_label_set_long_mode(u->wiki, LV_LABEL_LONG_MODE_WRAP);
        lv_obj_set_style_text_line_space(u->wiki, 6, 0);
        u->wiki_by = label(d, f_s, COL_DIM, "");
        places_wiki_text(w);
    }
}

static void places_row_clicked(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    const ptdl_places_t * p = ptdl_places_get(pl_cat);
    int i = (int)(intptr_t)lv_obj_get_user_data(lv_event_get_target(ev));
    if(ptdl_screen_off || i < 0 || i >= p->n) return;
    pl_item = p->items[i];
    places_open(w);
}

static void places_build(ptdl_widget_t * w, int width)
{
    places_ui_t * u = w->ui;
    static const char * en[] = {"Sights", "Food", "Camping", "Supplies", "Culture", "Help", "Repair"}, * de[] = {"Sehen", "Essen", "Camping", "Bedarf", "Kultur", "Hilfe", "Technik"};
    static const int slot[PTDL_PL_CATS] = {0, 1, 2, 4, 3, 6, 5};       /* where each category sits: two rows of four, the last place is the radius */
    int inner = width - 40, alone = 1, cw = (inner - 3 * 8) / 4;
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(&ptdl_info.widgets[i] != w && ptdl_info.widgets[i].tab == w->tab) alone = 0;
    int h = alone || page_h < 700 ? page_h : 700;
    const char * tc = getenv("PTDL_TEST_CATEGORY");       /* development */
    if(tc) pl_cat = atoi(tc) % PTDL_PL_CATS;
    u->inner = inner;
    lv_obj_set_height(u->base.card, h);
    for(int i = 0; i < PTDL_PL_CATS; i++) {
        lv_obj_t * c = u->chip[i] = box(u->base.card, cw, 56, COL_TRACK, 12);
        lv_obj_set_pos(c, slot[i] % 4 * (cw + 8), slot[i] / 4 * 64);
        lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_opa(c, LV_OPA_70, LV_STATE_PRESSED);
        lv_obj_set_user_data(c, (void *)(intptr_t)i);
        lv_obj_add_event_cb(c, places_chip, LV_EVENT_CLICKED, w);
        lv_obj_center(label(c, f_s, COL_TEXT, (ptdl_info.lang == PTDL_LANG_DE ? de : en)[i]));
    }
    u->status = label(u->base.card, f_s, COL_DIM, "");
    lv_label_set_long_mode(u->status, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(u->status, inner, 26);
    lv_obj_set_pos(u->status, 0, 130);
    lv_obj_t * r = box(u->base.card, cw, 56, COL_BG, 12);
    lv_obj_set_style_border_width(r, 2, 0);
    lv_obj_set_style_border_color(r, lv_color_hex(COL_TRACK), 0);
    lv_obj_set_style_border_opa(r, LV_OPA_COVER, 0);
    lv_obj_set_pos(r, 3 * (cw + 8), 64);
    lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(r, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(r, places_radius, LV_EVENT_CLICKED, w);
    u->radius = label(r, f_s, COL_TEXT, "");
    lv_obj_set_style_text_align(u->radius, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(u->radius, -2, 0);
    lv_obj_center(u->radius);
    int list_h = h - 40 - 166 - 34;
    u->list = box(u->base.card, inner, list_h, COL_CARD, 0);
    lv_obj_set_pos(u->list, 0, 166);
    lv_obj_add_flag(u->list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(u->list, LV_DIR_VER);
    lv_obj_set_flex_flow(u->list, LV_FLEX_FLOW_COLUMN);
    lv_obj_t * by = label(u->base.card, f_s, COL_DIM, ptdl_info.lang == PTDL_LANG_DE ? "Daten © OpenStreetMap-Mitwirkende" : "Data © OpenStreetMap contributors");
    lv_obj_set_pos(by, 0, 166 + list_h + 8);
    places_render(w);
}

static void places_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    /* A list left empty by the position may have places again at the new one */
    if(!((places_ui_t *)w->ui)->listed && ptdl_places_get(pl_cat)->n) places_render(w); else places_status(w);
    places_check(w, false, false);
}

static void places_tick(ptdl_widget_t * w, const struct tm * tm)
{
    places_ui_t * u = w->ui;
    places_check(w, false, false);
    /* The article of an open detail that waited while the widget was not shown is asked for again; otherwise this does nothing */
    ptdl_pl_state_t st;
    if(u->wiki && pl_item.wiki[0] && places_seen(w)) ptdl_places_wiki(pl_item.wiki, &st);
}

bool ptdl_ui_places_seen(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        const ptdl_widget_t * w = &ptdl_info.widgets[i];
        if(w->type == PTDL_W_PLACES && w->ui && places_seen(w)) return true;
    }
    return false;
}

bool ptdl_ui_places_article_shown(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        const ptdl_widget_t * w = &ptdl_info.widgets[i];
        if(w->type == PTDL_W_PLACES && w->ui && places_seen(w) && ((const places_ui_t *)w->ui)->wiki) return true;
    }
    return false;
}

void ptdl_ui_places_changed(int cat)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) {
        ptdl_widget_t * w = &ptdl_info.widgets[i];
        if(w->type != PTDL_W_PLACES || !w->ui || cat != pl_cat) continue;
        places_render(w);
        if(getenv("PTDL_DEMO_DETAIL") && ptdl_places_get(cat)->n) {       /* development: show the details of the first place */
            pl_item = ptdl_places_get(cat)->items[0];
            places_open(w);
        }
    }
}

void ptdl_ui_places_wiki_changed(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(ptdl_info.widgets[i].type == PTDL_W_PLACES && ptdl_info.widgets[i].ui) places_wiki_text(&ptdl_info.widgets[i]);
}

const wdef_t places_def = {.size = sizeof(places_ui_t), .build = places_build, .update = places_update, .tick = places_tick};
