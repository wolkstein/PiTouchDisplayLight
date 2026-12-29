/* Value: a large number or text with its unit */
#include "ui_value.h"
#include "ui_number.h"

typedef struct {
    wui_t base;
    lv_obj_t * name, * value, * sub;
} value_ui_t;

static void value_build(ptdl_widget_t * w, int width)
{
    value_ui_t * u = w->ui;
    lv_obj_set_height(u->base.card, 156);
    u->name = label(u->base.card, f_s, COL_DIM, name_of(w));
    u->value = label(u->base.card, f_xl, COL_TEXT, "—");
    lv_obj_set_pos(u->value, 0, 38);
    u->sub = label(u->base.card, f_m, COL_DIM, "");
}

static void value_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    value_ui_t * u = w->ui;
    double v;
    number_text(w, u->value, u->sub, e, &v);
}

const wdef_t value_def = {.size = sizeof(value_ui_t), .build = value_build, .update = value_update};
