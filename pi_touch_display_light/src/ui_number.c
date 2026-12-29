/* What the gauge, bar and value widgets share */
#include "ui_number.h"
#include <stdio.h>

/* Where a value lies between min and max, 0 to 1 */
double fraction(const ptdl_widget_t * w, double v)
{
    double f = (v - w->min) / (w->max - w->min);
    return f < 0 ? 0 : f > 1 ? 1 : f;
}

/* Shows the number and its unit; false when the entity has no number, v is 0 then */
bool number_text(ptdl_widget_t * w, lv_obj_t * value, lv_obj_t * sub, const ptdl_entity_t * e, double * v)
{
    *v = 0;
    bool ok = state_number(e, v);
    char buf[72];
    if(ok) fmt_number(buf, sizeof buf, *v, w->decimals);
    else snprintf(buf, sizeof buf, "%s", is_unavailable(e) || w->type != PTDL_W_VALUE ? "—" : e->state);
    lv_label_set_text(value, buf);
    lv_obj_set_style_text_color(value, lv_color_hex(ok || !is_unavailable(e) ? COL_TEXT : COL_DIM), 0);
    lv_label_set_text(sub, unit_of(w, e));
    if(w->type != PTDL_W_GAUGE) {     /* unit follows the number on the same baseline */
        lv_obj_update_layout(value);
        lv_obj_align_to(sub, value, LV_ALIGN_OUT_RIGHT_BOTTOM, 8, w->type == PTDL_W_VALUE ? -8 : -4);
    }
    return ok;
}
