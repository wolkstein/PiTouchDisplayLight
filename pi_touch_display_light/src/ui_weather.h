/* Weather: the large and the compact widget */
#ifndef PTDL_UI_WEATHER_H
#define PTDL_UI_WEATHER_H

#include "ui_common.h"

void weather_build(ptdl_widget_t * w, wui_t * u, int width);
void weather_compact_build(ptdl_widget_t * w, wui_t * u, int width);
void weather_update(ptdl_widget_t * w, wui_t * u, const ptdl_entity_t * e);
void weather_clock(wui_t * u, const struct tm * tm);      /* clock and date, once a second */

#endif
