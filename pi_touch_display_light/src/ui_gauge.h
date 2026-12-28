/* Gauge: a needle over an arc with coloured zones */
#ifndef PTDL_UI_GAUGE_H
#define PTDL_UI_GAUGE_H

#include "ui_common.h"

void gauge_build(ptdl_widget_t * w, wui_t * u, int width);
void gauge_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e);

#endif
