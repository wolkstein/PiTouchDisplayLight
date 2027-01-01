/* The texts of the trip widget. Included only by ui_trip.c. */
#ifndef PTDL_UI_TRIP_TEXT_H
#define PTDL_UI_TRIP_TEXT_H

#include "ptdl.h"

enum {
    TRIP_READY, TRIP_RUNNING, TRIP_PAUSED,
    TRIP_DAYS, TRIP_HOURS, TRIP_MINUTES, TRIP_CENT,
    TRIP_SINCE, TRIP_NO_SOURCE, TRIP_NOT_A_METER, TRIP_HOLD_HINT,
    TRIP_START, TRIP_PAUSE, TRIP_RESUME, TRIP_ZERO_HOLD, TRIP_ZERO,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t trip_text[] = {
    [TRIP_READY] = {"Ready", "Bereit"},
    [TRIP_RUNNING] = {"Running", "Läuft"},
    [TRIP_PAUSED] = {"Paused", "Pausiert"},
    [TRIP_DAYS] = {"d", "d"},
    [TRIP_HOURS] = {"h", "h"},
    [TRIP_MINUTES] = {"min", "min"},
    [TRIP_CENT] = {"ct", "ct"},
    /* A printf format, in every language with the same four %d: day, month, hour, minute */
    [TRIP_SINCE] = {"since %d/%d %02d:%02d", "seit %d.%d. %02d:%02d"},
    [TRIP_NO_SOURCE] = {"Source unavailable", "Quelle nicht erreichbar"},
    [TRIP_NOT_A_METER] = {"Source is a reading, not a meter", "Quelle ist ein Messwert, kein Zähler"},
    [TRIP_HOLD_HINT] = {"Hold to set to zero", "Zum Nullen gedrückt halten"},
    [TRIP_START] = {"Start", "Start"},
    [TRIP_PAUSE] = {"Pause", "Pause"},
    [TRIP_RESUME] = {"Resume", "Weiter"},
    [TRIP_ZERO_HOLD] = {"Zero (hold)", "Null (halten)"},     /* on a wide button */
    [TRIP_ZERO] = {"Zero", "Null"},
};

#endif
