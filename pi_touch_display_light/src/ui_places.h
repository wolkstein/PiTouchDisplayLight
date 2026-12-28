/* Places around the current position */
#ifndef PTDL_UI_PLACES_H
#define PTDL_UI_PLACES_H

#include "ui_common.h"

void places_build(ptdl_widget_t * w, wui_t * u, int width);
void places_update(ptdl_widget_t * w, wui_t * u);
void places_check(ptdl_widget_t * w, wui_t * u, bool user);      /* asks for new places when needed */

#endif
