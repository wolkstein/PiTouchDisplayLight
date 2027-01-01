/* The texts of the power bank widget. Included only by ui_aferiy_p280.c. */
#ifndef PTDL_UI_AFERIY_P280_TEXT_H
#define PTDL_UI_AFERIY_P280_TEXT_H

#include "ptdl.h"

enum {
    P280_NAME, P280_CHOOSE, P280_DC_IN, P280_AC_IN, P280_OUT, P280_DC, P280_AC, P280_WATTS, P280_MINUTES,
    P280_HOURS, P280_DAYS, P280_FULL_IN, P280_LASTS, P280_CHARGING, P280_CHARGING_UNKNOWN,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t p280_text[] = {
    [P280_NAME] = {"Power bank", "Powerbank"},
    /* A printf format, in every language with the same %s: how the id of the entity to choose ends */
    [P280_CHOOSE] = {"Choose the battery level (its entity ends in %s)", "Bitte den Akkustand wählen (Entität endet auf %s)"},
    [P280_DC_IN] = {"DC in", "DC ein"},
    [P280_AC_IN] = {"AC in", "AC ein"},
    [P280_OUT] = {"Out", "Aus"},
    [P280_DC] = {"DC", "DC"},
    [P280_AC] = {"AC", "AC"},
    [P280_WATTS] = {"W", "W"},
    [P280_MINUTES] = {"min", "min"},
    [P280_HOURS] = {"h", "h"},
    [P280_DAYS] = {"d", "T"},
    /* A printf format, in every language with the same %s: a time such as "25 min" */
    [P280_FULL_IN] = {"full in %s", "voll in %s"},
    /* A printf format, in every language with the same %s: a time */
    [P280_LASTS] = {"lasts %s", "reicht noch %s"},
    /* A printf format, in every language with the same %s: the watts, without their unit */
    [P280_CHARGING] = {"%s W charging", "%s W laden"},
    [P280_CHARGING_UNKNOWN] = {"— charging", "— laden"},
};

#endif
