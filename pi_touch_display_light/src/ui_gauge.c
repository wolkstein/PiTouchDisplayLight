/* Gauge: a needle over an arc with coloured zones, or an arc that fills up when there are none */
#include "ui_gauge.h"
#include "ui_number.h"
#include <math.h>

#define GAUGE_SWEEP 270

typedef struct {
    wui_t base;
    lv_obj_t * name, * value, * sub, * arc, * needle;       /* arc: only without zones */
    lv_point_precise_t pts[2];
    int d;                      /* diameter */
} gauge_ui_t;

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

static void gauge_build(ptdl_widget_t * w, int width)
{
    gauge_ui_t * u = w->ui;
    bool small = width < 300;
    int d = u->d = small ? width - 48 : 250, th = small ? 16 : 22;
    if(small) lv_obj_set_style_pad_all(u->base.card, 12, 0);
    lv_obj_set_height(u->base.card, d + (small ? 64 : 86));
    u->name = label(u->base.card, f_s, COL_DIM, name_of(w));
    lv_obj_set_width(u->name, lv_pct(100));
    lv_label_set_long_mode(u->name, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_style_text_align(u->name, LV_TEXT_ALIGN_CENTER, 0);
    arc_segment(u->base.card, d, 0, 1, COL_TRACK, th);
    for(int i = 0; i < w->nzones; i++) {
        double f0 = i == 0 ? 0 : fraction(w, w->zones[i].from), f1 = i + 1 < w->nzones ? fraction(w, w->zones[i + 1].from) : 1;
        if(f1 > f0) arc_segment(u->base.card, d, f0, f1, w->zones[i].color, th);
    }
    if(!w->nzones) {                 /* no zones: the arc fills up to the value */
        u->arc = arc_segment(u->base.card, d, 0, 1, COL_TRACK, th);
        lv_arc_set_range(u->arc, 0, 1000);
        lv_arc_set_bg_angles(u->arc, 0, GAUGE_SWEEP);
        lv_obj_set_style_arc_color(u->arc, lv_color_hex(w->color), LV_PART_INDICATOR);
        lv_obj_set_style_arc_width(u->arc, th, LV_PART_INDICATOR);
        lv_obj_set_style_arc_opa(u->arc, LV_OPA_COVER, LV_PART_INDICATOR);
    }
    u->needle = lv_line_create(u->base.card);
    lv_obj_align(u->needle, LV_ALIGN_TOP_MID, 0, 40);
    lv_obj_set_size(u->needle, d, d);
    lv_obj_set_style_line_width(u->needle, small ? 5 : 6, 0);
    lv_obj_set_style_line_rounded(u->needle, true, 0);
    lv_obj_set_style_line_color(u->needle, lv_color_hex(COL_TEXT), 0);
    u->value = label(u->base.card, f_l, COL_TEXT, "—");
    lv_obj_align(u->value, LV_ALIGN_TOP_MID, 0, 40 + d / 2 + (small ? 14 : 34));
    u->sub = label(u->base.card, f_s, COL_DIM, "");
    lv_obj_align(u->sub, LV_ALIGN_TOP_MID, 0, 40 + d / 2 + (small ? 54 : 78));
    if(small) return;
    char buf[24];
    fmt_number(buf, sizeof buf, w->min, -1);
    lv_obj_t * l = label(u->base.card, f_s, COL_DIM, buf);
    lv_obj_align(l, LV_ALIGN_TOP_MID, -d / 2 + 26, 40 + d - 22);
    fmt_number(buf, sizeof buf, w->max, -1);
    l = label(u->base.card, f_s, COL_DIM, buf);
    lv_obj_align(l, LV_ALIGN_TOP_MID, d / 2 - 26, 40 + d - 22);
}

static void gauge_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    gauge_ui_t * u = w->ui;
    double v;
    bool ok = number_text(w, u->value, u->sub, e, &v);
    double f = ok ? fraction(w, v) : 0;
    if(u->arc) lv_arc_set_value(u->arc, (int32_t)(f * 1000));
    double a = (135 + f * GAUGE_SWEEP) * M_PI / 180, c = u->d / 2.0, r0 = c * 0.3, r1 = c - (u->d < 200 ? 22 : 30);
    u->pts[0] = (lv_point_precise_t){(lv_value_precise_t)(c + cos(a) * r0), (lv_value_precise_t)(c + sin(a) * r0)};
    u->pts[1] = (lv_point_precise_t){(lv_value_precise_t)(c + cos(a) * r1), (lv_value_precise_t)(c + sin(a) * r1)};
    lv_line_set_points(u->needle, u->pts, 2);
    lv_obj_set_style_line_opa(u->needle, ok ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
}

const wdef_t gauge_def = {.size = sizeof(gauge_ui_t), .build = gauge_build, .update = gauge_update};
