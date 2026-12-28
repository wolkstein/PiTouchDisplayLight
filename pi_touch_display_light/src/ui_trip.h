/* Trip meter: counts what a total has gained since it was started */
#ifndef PTDL_UI_TRIP_H
#define PTDL_UI_TRIP_H

#include "ui_common.h"

void trip_build(ptdl_widget_t * w, wui_t * u, int width);
void trip_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e);

#endif
