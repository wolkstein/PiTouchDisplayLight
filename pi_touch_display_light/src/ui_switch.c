/* Switch and push button, on a tab or in the footer */
#include "ui_switch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PAD    8
#define BORDER 3
/* Opacity of the bar of a hold: turning on, the widget's colour; turning off, the colour of a button that is off */
#define HOLD_OPA_ON  LV_OPA_30
#define HOLD_OPA_OFF LV_OPA_40

typedef struct {
    wui_t base;
    lv_obj_t * name, * value;
    lv_timer_t * pending;       /* tapped, waiting for Home Assistant to report the new state */
    lv_obj_t * bar;             /* progress of a hold; a full one stays until Home Assistant has answered */
    bool holding;               /* the finger is down and the hold still counts */
    uint32_t held, seen;        /* ms counted so far, when it was last counted */
    char was[sizeof ((ptdl_entity_t *)0)->state];      /* state of the entity when the hold began */
    bool on;                    /* state shown */
} switch_ui_t;

static void switch_update(ptdl_widget_t * w, const ptdl_entity_t * e);

static void switch_pending_over(lv_timer_t * t)
{
    ptdl_widget_t * w = lv_timer_get_user_data(t);
    switch_ui_t * u = w->ui;
    u->pending = NULL;           /* the timer deletes itself after this call */
    switch_update(w, ptdl_entity_get(w->entity));
}

/* The button never guesses: it shows "..." until Home Assistant reports the state the device
 * really has, or falls back to the last known state when nothing comes back. */
static void switch_act(ptdl_widget_t * w)
{
    switch_ui_t * u = w->ui;
    ptdl_ha_activate(w->entity);
    lv_label_set_text(u->value, "...");
    if(u->pending) lv_timer_reset(u->pending);
    else {
        u->pending = lv_timer_create(switch_pending_over, ptdl_is_push_entity(w->entity) ? 1000 : 10000, w);
        lv_timer_set_repeat_count(u->pending, 1);
    }
}

static bool can_act(void)
{
    if(ptdl_screen_off) return false;          /* a touch of the dark display must never switch anything */
    return ptdl_ha_state() == PTDL_HA_ONLINE;
}

static void switch_clicked(lv_event_t * e)
{
    if(can_act()) switch_act(lv_event_get_user_data(e));
}

/* ---------- hold time: the finger has to stay before the button acts ---------- */

/* Whether a button of this entity waits for an answer; the same entity can be on a tab and in the footer */
static bool waiting(const char * entity)
{
    for(int i = 0; i < ptdl_info.nwidgets + ptdl_info.nfooter; i++) {
        const ptdl_widget_t * w = i < ptdl_info.nwidgets ? &ptdl_info.widgets[i] : &ptdl_info.footer[i - ptdl_info.nwidgets];
        if(w->type == PTDL_W_SWITCH && w->ui && ((const switch_ui_t *)w->ui)->pending && !strcmp(w->entity, entity)) return true;
    }
    return false;
}

/* No hold begins while an answer is awaited: a second call would undo the first */
static bool can_hold(const ptdl_widget_t * w)
{
    return can_act() && !waiting(w->entity);
}

/* An entity that is triggered has no state a hold could be about: its state is the time of the last trigger */
static const char * hold_state(const ptdl_widget_t * w)
{
    const ptdl_entity_t * e = ptdl_entity_get(w->entity);
    return !e || !e->known || ptdl_is_push_entity(w->entity) ? "" : e->state;
}

static void hold_clear(switch_ui_t * u)
{
    u->holding = false;
    if(u->bar) lv_obj_delete(u->bar);
    u->bar = NULL;
}

static void hold_begin(ptdl_widget_t * w)
{
    switch_ui_t * u = w->ui;
    hold_clear(u);
    u->holding = true;
    u->held = 0;
    u->seen = ptdl_uptime_ms();
    snprintf(u->was, sizeof u->was, "%s", hold_state(w));
}

/* The bar shows the state the hold leads to, weakened. It is a window that grows over a shape with the
 * size and the corners of the card: LVGL cuts a child off at its parent's edges, not at round corners. */
static void hold_show(ptdl_widget_t * w, int held)
{
    switch_ui_t * u = w->ui;
    lv_obj_t * card = u->base.card;
    int cw = lv_obj_get_width(card), ch = lv_obj_get_height(card);
    if(!u->bar) {
        u->bar = box(card, 0, ch, 0, 0);
        lv_obj_set_style_bg_opa(u->bar, LV_OPA_TRANSP, 0);
        lv_obj_set_pos(u->bar, -(PAD + BORDER), -(PAD + BORDER));
        lv_obj_move_to_index(u->bar, 0);       /* behind the labels */
        lv_obj_t * shape = box(u->bar, cw, ch, u->on ? COL_CARD : w->color, lv_obj_get_style_radius(card, 0));
        lv_obj_set_style_bg_opa(shape, u->on ? HOLD_OPA_OFF : HOLD_OPA_ON, 0);
    }
    lv_obj_set_width(u->bar, cw * held / w->hold_ms);
}

static void hold_done(ptdl_widget_t * w)
{
    switch_ui_t * u = w->ui;
    u->holding = false;                        /* once, however long the finger stays */
    hold_show(w, w->hold_ms);
    switch_act(w);
}

/* Counted from LV_EVENT_PRESSING, which comes with every reading of the touch while the finger is on the
 * button, and not by a timer or an animation: without a finger nothing runs, and nothing can act. */
static void switch_hold(lv_event_t * e)
{
    ptdl_widget_t * w = lv_event_get_user_data(e);
    switch_ui_t * u = w->ui;
    uint32_t now;
    switch(lv_event_get_code(e)) {
        case LV_EVENT_PRESSED:
            if(can_hold(w)) hold_begin(w);
            break;
        case LV_EVENT_PRESSING:
            if(!u->holding) break;
            /* The start of a scroll sends the button no event, it only shows here */
            if(!can_act() || lv_indev_get_scroll_obj(lv_event_get_indev(e))) { hold_clear(u); break; }
            now = ptdl_uptime_ms();
            u->held += LV_MIN(now - u->seen, 100);     /* after a pause of the main loop nobody knows where the finger was */
            u->seen = now;
            if(u->held < (uint32_t)w->hold_ms) hold_show(w, (int)u->held);
            else hold_done(w);
            break;
        case LV_EVENT_RELEASED:
        case LV_EVENT_PRESS_LOST:              /* the finger slid off the button */
        case LV_EVENT_INDEV_RESET:             /* LVGL dropped the touch */
            if(u->holding) hold_clear(u);
            break;
        case LV_EVENT_CLICKED:                 /* a finger's comes after the release; without one it is ptdl_ui_press */
            if(!lv_event_get_indev(e) && can_hold(w)) { hold_begin(w); hold_done(w); }
            break;
        default:
            break;
    }
}

/* Development: the bar as a finger would show it that has held for so many percent of the time */
static void hold_test(ptdl_widget_t * w)
{
    const char * s = ptdl_info.snapshot ? getenv("PTDL_TEST_HOLD") : NULL;
    if(!s) return;
    lv_obj_update_layout(((switch_ui_t *)w->ui)->base.card);
    hold_show(w, w->hold_ms * LV_CLAMP(0, atoi(s), 100) / 100);
}

static void switch_build(ptdl_widget_t * w, int width)
{
    switch_ui_t * u = w->ui;
    lv_obj_set_style_border_width(u->base.card, BORDER, 0);
    lv_obj_set_style_border_opa(u->base.card, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(u->base.card, PAD, 0);
    lv_obj_set_height(u->base.card, w->tab < 0 ? FOOTER_ROW : 124);
    lv_obj_add_flag(u->base.card, LV_OBJ_FLAG_CLICKABLE);
    if(w->hold_ms) {                            /* the bar takes the place of the pressed look */
        lv_obj_remove_flag(u->base.card, LV_OBJ_FLAG_PRESS_LOCK);     /* otherwise a finger that slides off still counts */
        lv_obj_set_style_border_post(u->base.card, true, 0);           /* the border stays in front of the bar */
        lv_obj_add_event_cb(u->base.card, switch_hold, LV_EVENT_ALL, w);
    }
    else {
        lv_obj_set_style_bg_opa(u->base.card, LV_OPA_70, LV_STATE_PRESSED);
        lv_obj_add_event_cb(u->base.card, switch_clicked, LV_EVENT_CLICKED, w);
    }
    u->name = label(u->base.card, width < 300 ? f_s : f_m, COL_TEXT, name_of(w));
    lv_obj_set_width(u->name, lv_pct(100));
    lv_label_set_long_mode(u->name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(u->name, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(u->name, LV_ALIGN_CENTER, 0, -16);
    u->value = label(u->base.card, f_s, COL_DIM, "—");
    lv_obj_align(u->value, LV_ALIGN_CENTER, 0, 22);
}

static void switch_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    switch_ui_t * u = w->ui;
    bool push = ptdl_is_push_entity(w->entity);
    if(w->hold_ms) {
        bool same = !strcmp(hold_state(w), u->was);
        if(u->pending && same && !push) return;        /* only an attribute changed: that is not the answer */
        if(!u->holding || !same) hold_clear(u);        /* the bar showed where the hold leads from the state it began with */
    }
    if(u->pending) { lv_timer_delete(u->pending); u->pending = NULL; }
    bool gone = push ? !e || !e->known || !strcmp(e->state, "unavailable") : is_unavailable(e), on = !gone && !push && !strcmp(e->state, "on");
    u->on = on;
    lv_obj_set_style_bg_color(u->base.card, lv_color_hex(on ? w->color : COL_CARD), 0);
    lv_obj_set_style_text_color(u->name, lv_color_hex(on ? COL_DARK : gone ? COL_DIM : COL_TEXT), 0);
    lv_obj_set_style_text_color(u->value, lv_color_hex(on ? COL_DARK : COL_DIM), 0);
    lv_obj_set_style_border_color(u->base.card, lv_color_hex(gone ? COL_TRACK : w->color), 0);
    const char * txt = gone ? "—" : push ? "" : on ? (ptdl_info.lang == PTDL_LANG_DE ? "Ein" : "On") : !strcmp(e->state, "off") ? (ptdl_info.lang == PTDL_LANG_DE ? "Aus" : "Off") : e->state;
    lv_label_set_text(u->value, txt);
    if(w->hold_ms) hold_test(w);
}

/* The timer is not an LVGL object, so it does not go away with the card */
static void switch_destroy(ptdl_widget_t * w)
{
    switch_ui_t * u = w->ui;
    if(u->pending) lv_timer_delete(u->pending);
}

const wdef_t switch_def = {.size = sizeof(switch_ui_t), .build = switch_build, .update = switch_update, .destroy = switch_destroy};
