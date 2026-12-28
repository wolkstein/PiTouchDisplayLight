/* Switch and push button, on a tab or in the footer */
#ifndef PTDL_UI_SWITCH_H
#define PTDL_UI_SWITCH_H

#include "ui_common.h"

void switch_build(ptdl_widget_t * w, wui_t * u, int width);
void switch_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e);

#endif
