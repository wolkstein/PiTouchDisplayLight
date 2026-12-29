/* Switch and push button, on a tab or in the footer */
#include "ui_switch.h"
#include <string.h>

typedef struct {
    wui_t base;
    lv_obj_t * name, * value;
    lv_timer_t * pending;       /* tapped, waiting for Home Assistant to report the new state */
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
static void switch_clicked(lv_event_t * e)
{
    ptdl_widget_t * w = lv_event_get_user_data(e);
    switch_ui_t * u = w->ui;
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

static void switch_build(ptdl_widget_t * w, int width)
{
    switch_ui_t * u = w->ui;
    lv_obj_set_style_border_width(u->base.card, 3, 0);
    lv_obj_set_style_border_opa(u->base.card, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(u->base.card, 8, 0);
    lv_obj_set_height(u->base.card, w->tab < 0 ? FOOTER_ROW : 124);
    lv_obj_add_flag(u->base.card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(u->base.card, LV_OPA_70, LV_STATE_PRESSED);
    lv_obj_add_event_cb(u->base.card, switch_clicked, LV_EVENT_CLICKED, w);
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
    if(u->pending) { lv_timer_delete(u->pending); u->pending = NULL; }
    bool gone = push ? !e || !e->known || !strcmp(e->state, "unavailable") : is_unavailable(e), on = !gone && !push && !strcmp(e->state, "on");
    lv_obj_set_style_bg_color(u->base.card, lv_color_hex(on ? w->color : COL_CARD), 0);
    lv_obj_set_style_text_color(u->name, lv_color_hex(on ? COL_DARK : gone ? COL_DIM : COL_TEXT), 0);
    lv_obj_set_style_text_color(u->value, lv_color_hex(on ? COL_DARK : COL_DIM), 0);
    lv_obj_set_style_border_color(u->base.card, lv_color_hex(gone ? COL_TRACK : w->color), 0);
    const char * txt = gone ? "—" : push ? "" : on ? (ptdl_info.german ? "Ein" : "On") : !strcmp(e->state, "off") ? (ptdl_info.german ? "Aus" : "Off") : e->state;
    lv_label_set_text(u->value, txt);
}

/* The timer is not an LVGL object, so it does not go away with the card */
static void switch_destroy(ptdl_widget_t * w)
{
    switch_ui_t * u = w->ui;
    if(u->pending) lv_timer_delete(u->pending);
}

const wdef_t switch_def = {.size = sizeof(switch_ui_t), .build = switch_build, .update = switch_update, .destroy = switch_destroy};
