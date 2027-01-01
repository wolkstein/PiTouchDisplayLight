/* Trip meter: counts what a total has gained since it was started, with an adjustable price */
#include "ui_trip.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    wui_t base;
    lv_obj_t * name, * value, * sub, * state, * since, * go, * go_lbl;
    lv_obj_t * cost, * price, * minus;      /* only with a price */
    bool wide;                  /* room for the unit behind the price */
} trip_ui_t;

static void fmt_duration(char * out, size_t len, long s)
{
    long d = s / 86400, h = s / 3600 % 24, m = s / 60 % 60;
    if(d) snprintf(out, len, "%ld d %ld h", d, h);
    else if(h) snprintf(out, len, "%ld h %02ld min", h, m);
    else snprintf(out, len, "%ld min", m);
}

static void trip_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    trip_ui_t * u = w->ui;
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

    if(u->cost) {
        if(show) {
            snprintf(buf, sizeof buf, "%.2f %s", (v < 0 ? 0 : v) * t->price, w->currency);
            if(ptdl_info.german) for(char * p = buf; *p; p++) if(*p == '.') *p = ',';
            lv_label_set_text(u->cost, buf);
        }
        else lv_label_set_text(u->cost, "");
        snprintf(buf, sizeof buf, u->wide ? "%.1f ct/%s" : "%.1f ct", t->price * 100, unit_of(w, e));
        if(ptdl_info.german) for(char * p = buf; *p; p++) if(*p == '.') *p = ',';
        lv_label_set_text(u->price, buf);
    }
    time_t now = time(NULL);
    long run = t->elapsed + (t->state == PTDL_TRIP_RUNNING && t->from && now > t->from ? (long)(now - t->from) : 0);
    fmt_duration(dur, sizeof dur, run);
    bool de = ptdl_info.german;
    if(t->state == PTDL_TRIP_STOPPED) snprintf(buf, sizeof buf, "%s", de ? "Bereit" : "Ready");
    else {
        bool timed = t->from || t->elapsed;     /* neither: a damaged record, no time is known */
        snprintf(buf, sizeof buf, "%s%s%s", t->state == PTDL_TRIP_RUNNING ? (de ? "Läuft" : "Running") : (de ? "Pausiert" : "Paused"),
                 timed ? "  ·  " : "", timed ? dur : "");
    }
    lv_label_set_text(u->state, buf);
    lv_obj_set_style_text_color(u->state, lv_color_hex(t->state == PTDL_TRIP_RUNNING ? w->color : COL_DIM), 0);
    if(t->since) {
        struct tm tm;
        localtime_r(&t->since, &tm);
        lv_label_set_text_fmt(u->since, de ? "seit %d.%d. %02d:%02d" : "since %d/%d %02d:%02d", tm.tm_mday, tm.tm_mon + 1, tm.tm_hour, tm.tm_min);
    }
    else lv_label_set_text(u->since, ok || is_unavailable(e) == false ? "" : (de ? "Quelle nicht erreichbar" : "Source unavailable"));
    /* A momentary reading such as power in W is not something a trip meter can count */
    const char * sc = ptdl_entity_attr_str(e, "state_class");
    if(sc && !strcmp(sc, "measurement")) {
        lv_label_set_text(u->since, de ? "Quelle ist ein Messwert, kein Zähler" : "Source is a reading, not a meter");
        lv_obj_set_style_text_color(u->since, lv_color_hex(0xf0913a), 0);
    }
    else lv_obj_set_style_text_color(u->since, lv_color_hex(COL_DIM), 0);
    lv_label_set_text(u->go_lbl, t->state == PTDL_TRIP_RUNNING ? (de ? "Pause" : "Pause") : t->state == PTDL_TRIP_PAUSED ? (de ? "Weiter" : "Resume") : "Start");
    lv_obj_set_style_bg_color(u->go, lv_color_hex(t->state == PTDL_TRIP_RUNNING ? COL_TRACK : w->color), 0);
    lv_obj_set_style_text_color(u->go_lbl, lv_color_hex(t->state == PTDL_TRIP_RUNNING ? COL_TEXT : COL_DARK), 0);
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
        if(t->from && now > t->from) t->elapsed += (long)(now - t->from);     /* 0: the start of the run is not known */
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
    trip_update(w, e);
}

static void trip_reset(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    if(ptdl_screen_off) return;
    double price = w->trip.price;               /* the price stays */
    memset(&w->trip, 0, sizeof w->trip);
    w->trip.price = price;
    ptdl_trip_save(w);
    trip_update(w, ptdl_entity_get(w->entity));
}

/* A short tap on the reset button does nothing but say how it works */
static void trip_reset_hint(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    trip_ui_t * u = w->ui;
    if(ptdl_screen_off) return;
    lv_label_set_text(u->since, ptdl_info.german ? "Zum Nullen gedrückt halten" : "Hold to set to zero");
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

/* Price buttons: a tap changes it by 0.1 ct and is saved at once; holding changes it by 1 ct per
 * step and is saved on release, after the last step */
static void trip_price(lv_event_t * ev)
{
    ptdl_widget_t * w = lv_event_get_user_data(ev);
    trip_ui_t * u = w->ui;
    lv_event_code_t code = lv_event_get_code(ev);
    if(ptdl_screen_off) return;
    if(code == LV_EVENT_RELEASED) { ptdl_trip_save(w); return; }
    double step = (code == LV_EVENT_SHORT_CLICKED ? 0.001 : 0.01) * (lv_event_get_target(ev) == u->minus ? -1 : 1);
    double p = round((w->trip.price + step) * 1000) / 1000;
    w->trip.price = p < 0 ? 0 : p > 9.999 ? 9.999 : p;
    trip_update(w, ptdl_entity_get(w->entity));
    if(code == LV_EVENT_SHORT_CLICKED) ptdl_trip_save(w);
}

static void trip_build(ptdl_widget_t * w, int width)
{
    trip_ui_t * u = w->ui;
    int inner = width - 40, bw = (inner - 10) * 3 / 5;
    ptdl_trip_load(w);
    int by = w->price > 0 ? 244 : 172;
    lv_obj_set_height(u->base.card, by + 100);
    u->name = label(u->base.card, f_s, COL_DIM, name_of(w));
    u->value = label(u->base.card, f_xl, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 30);
    u->sub = label(u->base.card, f_m, COL_DIM, "");
    u->state = label(u->base.card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->state, 0, 106);
    u->since = label(u->base.card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->since, 0, 134);
    if(w->price > 0) {
        bool wide = inner > 400;
        int pw = wide ? 190 : 86;               /* room for the price between its two buttons */
        u->wide = wide;
        for(int i = 0; i < 2; i++) {
            lv_obj_t * b = trip_button(u->base.card, i * (56 + pw), 172, 56, COL_TRACK, i ? "+" : "\xE2\x88\x92", NULL);
            if(!i) u->minus = b;
            lv_obj_add_event_cb(b, trip_price, LV_EVENT_SHORT_CLICKED, w);
            lv_obj_add_event_cb(b, trip_price, LV_EVENT_LONG_PRESSED_REPEAT, w);
            lv_obj_add_event_cb(b, trip_price, LV_EVENT_RELEASED, w);
        }
        lv_obj_t * pc = lv_obj_create(u->base.card);
        lv_obj_remove_style_all(pc);
        lv_obj_set_size(pc, pw, 60);
        lv_obj_set_pos(pc, 56, 172);
        lv_obj_remove_flag(pc, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        u->price = label(pc, f_s, COL_TEXT, "");
        lv_obj_center(u->price);
        u->cost = label(u->base.card, wide ? f_l : f_m, COL_TEXT, "");
        lv_obj_align(u->cost, LV_ALIGN_TOP_RIGHT, 0, wide ? 184 : 190);
    }
    u->go = trip_button(u->base.card, 0, by, bw, w->color, "Start", &u->go_lbl);
    lv_obj_add_event_cb(u->go, trip_go, LV_EVENT_CLICKED, w);
    /* Reset needs a long press, so a stray touch cannot wipe the count */
    const char * txt = ptdl_info.german ? (inner > 400 ? "Null (halten)" : "Null") : (inner > 400 ? "Zero (hold)" : "Zero");
    lv_obj_t * r = trip_button(u->base.card, bw + 10, by, inner - bw - 10, COL_TRACK, txt, NULL);
    lv_obj_add_event_cb(r, trip_reset, LV_EVENT_LONG_PRESSED, w);
    lv_obj_add_event_cb(r, trip_reset_hint, LV_EVENT_SHORT_CLICKED, w);
}

/* The running time moves on once a minute */
static void trip_tick(ptdl_widget_t * w, const struct tm * tm)
{
    if(tm->tm_sec == 0) trip_update(w, ptdl_entity_get(w->entity));
}

const wdef_t trip_def = {.size = sizeof(trip_ui_t), .build = trip_build, .update = trip_update, .tick = trip_tick};
