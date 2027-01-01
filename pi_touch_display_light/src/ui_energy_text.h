/* The texts of the energy widget. Included only by ui_energy.c. */
#ifndef PTDL_UI_ENERGY_TEXT_H
#define PTDL_UI_ENERGY_TEXT_H

#include "ptdl.h"

enum {
    ENERGY_TITLE, ENERGY_TODAY, ENERGY_WEEK, ENERGY_MONTH, ENERGY_SOLAR, ENERGY_SHORE, ENERGY_BATTERY_OUT,
    ENERGY_BATTERY_IN, ENERGY_CONSUMPTION, ENERGY_PER_DAY, ENERGY_NO_SOURCES,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t energy_text[] = {
    [ENERGY_TITLE] = {"Energy in kWh", "Energie in kWh"},
    [ENERGY_TODAY] = {"Today", "Heute"},
    [ENERGY_WEEK] = {"7 days", "7 Tage"},
    [ENERGY_MONTH] = {"Month", "Monat"},
    [ENERGY_SOLAR] = {"Solar", "Solar"},
    [ENERGY_SHORE] = {"Shore power", "Landstrom"},
    [ENERGY_BATTERY_OUT] = {"Battery out", "Batterie entladen"},
    [ENERGY_BATTERY_IN] = {"Battery in", "Batterie geladen"},
    [ENERGY_CONSUMPTION] = {"Consumption", "Verbrauch"},
    [ENERGY_PER_DAY] = {"Supply per day", "Bezug je Tag"},
    [ENERGY_NO_SOURCES] = {"No sources are set up in the Home Assistant energy dashboard.", "Im Energie-Dashboard von Home Assistant sind keine Quellen eingerichtet."},
};

#endif
