/* Bar: a horizontal bar with a strip that shows where the zones are */
#include "ui_bar.h"
#include "ui_number.h"

typedef struct {
    wui_t base;
    lv_obj_t * name, * value, * sub, * bar;
} bar_ui_t;

static uint32_t zone_color(const ptdl_widget_t * w, double v)
{
    uint32_t c = w->nzones ? w->zones[0].color : w->color;
    for(int i = 0; i < w->nzones; i++) if(v >= w->zones[i].from) c = w->zones[i].color;
    return c;
}

static void bar_build(ptdl_widget_t * w, int width)
{
    bar_ui_t * u = w->ui;
    int inner = width - 40;
    lv_obj_set_height(u->base.card, 156);
    u->name = label(u->base.card, f_s, COL_DIM, name_of(w));
    u->value = label(u->base.card, f_l, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 26);
    u->sub = label(u->base.card, f_s, COL_DIM, "");
    u->bar = lv_bar_create(u->base.card);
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
        lv_obj_t * z = box(u->base.card, (int)((f1 - f0) * inner), 5, w->zones[i].color, 0);
        lv_obj_set_pos(z, (int)(f0 * inner), 110);
    }
}

static void bar_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    bar_ui_t * u = w->ui;
    double v;
    bool ok = number_text(w, u->value, u->sub, e, &v);
    double f = ok ? fraction(w, v) : 0;
    lv_bar_set_value(u->bar, (int32_t)(f * 1000), LV_ANIM_OFF);
    lv_obj_set_style_bg_color(u->bar, lv_color_hex(zone_color(w, v)), LV_PART_INDICATOR);
}

const wdef_t bar_def = {.size = sizeof(bar_ui_t), .build = bar_build, .update = bar_update};
