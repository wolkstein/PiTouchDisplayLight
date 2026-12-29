/* What the gauge, bar and value widgets share; only they include this */
#ifndef PTDL_UI_NUMBER_H
#define PTDL_UI_NUMBER_H

#include "ui_common.h"

double fraction(const ptdl_widget_t * w, double v);
bool number_text(ptdl_widget_t * w, lv_obj_t * value, lv_obj_t * sub, const ptdl_entity_t * e, double * v);

#endif
