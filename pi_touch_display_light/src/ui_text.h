/* The texts of the common part: weekdays, months, the date and the state of the connection.
 * Included only by ui.c. A widget reaches the date through weekday() and fmt_date(). */
#ifndef PTDL_UI_TEXT_H
#define PTDL_UI_TEXT_H

#include "ptdl.h"

enum {
    UI_SUN, UI_MON, UI_TUE, UI_WED, UI_THU, UI_FRI, UI_SAT,     /* Sunday first, as tm_wday */
    UI_SUNDAY, UI_MONDAY, UI_TUESDAY, UI_WEDNESDAY, UI_THURSDAY, UI_FRIDAY, UI_SATURDAY,
    UI_JANUARY, UI_FEBRUARY, UI_MARCH, UI_APRIL, UI_MAY, UI_JUNE,
    UI_JULY, UI_AUGUST, UI_SEPTEMBER, UI_OCTOBER, UI_NOVEMBER, UI_DECEMBER,
    UI_DATE,
    UI_HA_OFFLINE, UI_HA_CONNECTING, UI_HA_ONLINE, UI_HA_NO_TOKEN, UI_HA_AUTH_FAILED,     /* as ptdl_ha_state_t */
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t ui_text[] = {
    [UI_SUN] = {"Sun", "So"},
    [UI_MON] = {"Mon", "Mo"},
    [UI_TUE] = {"Tue", "Di"},
    [UI_WED] = {"Wed", "Mi"},
    [UI_THU] = {"Thu", "Do"},
    [UI_FRI] = {"Fri", "Fr"},
    [UI_SAT] = {"Sat", "Sa"},
    [UI_SUNDAY] = {"Sunday", "Sonntag"},
    [UI_MONDAY] = {"Monday", "Montag"},
    [UI_TUESDAY] = {"Tuesday", "Dienstag"},
    [UI_WEDNESDAY] = {"Wednesday", "Mittwoch"},
    [UI_THURSDAY] = {"Thursday", "Donnerstag"},
    [UI_FRIDAY] = {"Friday", "Freitag"},
    [UI_SATURDAY] = {"Saturday", "Samstag"},
    [UI_JANUARY] = {"January", "Januar"},
    [UI_FEBRUARY] = {"February", "Februar"},
    [UI_MARCH] = {"March", "März"},
    [UI_APRIL] = {"April", "April"},
    [UI_MAY] = {"May", "Mai"},
    [UI_JUNE] = {"June", "Juni"},
    [UI_JULY] = {"July", "Juli"},
    [UI_AUGUST] = {"August", "August"},
    [UI_SEPTEMBER] = {"September", "September"},
    [UI_OCTOBER] = {"October", "Oktober"},
    [UI_NOVEMBER] = {"November", "November"},
    [UI_DECEMBER] = {"December", "Dezember"},
    /* A printf format, in every language with the same arguments: weekday (%s), day (%d), month (%s) */
    [UI_DATE] = {"%s, %d %s", "%s, %d. %s"},
    [UI_HA_OFFLINE] = {"Home Assistant offline", "Home Assistant offline"},
    [UI_HA_CONNECTING] = {"Connecting ...", "Verbinde ..."},
    [UI_HA_ONLINE] = {"", ""},
    [UI_HA_NO_TOKEN] = {"No Home Assistant token", "Kein Home-Assistant-Token"},
    [UI_HA_AUTH_FAILED] = {"Home Assistant refused login", "Home Assistant lehnt Anmeldung ab"},
};

#endif
