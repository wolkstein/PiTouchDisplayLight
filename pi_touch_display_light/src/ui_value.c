/* Value: a large number or text with its unit */
#include "ui_value.h"
#include "ui_number.h"

void value_build(ptdl_widget_t * w, wui_t * u)
{
    lv_obj_set_height(u->card, 156);
    u->name = label(u->card, f_s, COL_DIM, name_of(w));
    u->value = label(u->card, f_xl, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 38);
    u->sub = label(u->card, f_m, COL_DIM, "");
}

void value_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e)
{
    double v;
    number_text(w, u, e, &v);
}
