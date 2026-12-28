/* Bar: a horizontal bar with a strip for the zones */
#ifndef PTDL_UI_BAR_H
#define PTDL_UI_BAR_H

#include "ui_common.h"

void bar_build(ptdl_widget_t * w, wui_t * u, int width);
void bar_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e);

#endif
