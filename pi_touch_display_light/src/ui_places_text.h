/* The texts of the places widget. Included only by ui_places.c. */
#ifndef PTDL_UI_PLACES_TEXT_H
#define PTDL_UI_PLACES_TEXT_H

#include "ptdl.h"

enum {
    PLACES_SIGHTS, PLACES_FOOD, PLACES_CAMPING, PLACES_SUPPLIES, PLACES_CULTURE, PLACES_HELP, PLACES_REPAIR,
    PLACES_N, PLACES_NE, PLACES_E, PLACES_SE, PLACES_S, PLACES_SW, PLACES_W, PLACES_NW, PLACES_METRES,
    PLACES_KM, PLACES_RADIUS, PLACES_NO_POSITION, PLACES_LOADING, PLACES_TOO_LARGE, PLACES_UNREACHABLE,
    PLACES_ONE, PLACES_MANY, PLACES_MOVED, PLACES_THERE_ARE_MORE, PLACES_COMPLETE_TO, PLACES_NOTHING,
    PLACES_EMERGENCY, PLACES_EMERGENCY_WHO, PLACES_ADVICE, PLACES_ADVICE_WHO, PLACES_BACK, PLACES_ADDRESS,
    PLACES_OPEN, PLACES_PHONE, PLACES_WEB, PLACES_COORDINATES, PLACES_WIKI_LOADING, PLACES_WIKI_NONE,
    PLACES_WIKI_BY, PLACES_DATA_BY,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t places_ui_text[] = {
    [PLACES_SIGHTS] = {"Sights", "Sehen"},
    [PLACES_FOOD] = {"Food", "Essen"},
    [PLACES_CAMPING] = {"Camping", "Camping"},
    [PLACES_SUPPLIES] = {"Supplies", "Bedarf"},
    [PLACES_CULTURE] = {"Culture", "Kultur"},
    [PLACES_HELP] = {"Help", "Hilfe"},
    [PLACES_REPAIR] = {"Repair", "Technik"},
    /* compass directions, clockwise from north, in this order */
    [PLACES_N] = {"N", "N"},
    [PLACES_NE] = {"NE", "NO"},
    [PLACES_E] = {"E", "O"},
    [PLACES_SE] = {"SE", "SO"},
    [PLACES_S] = {"S", "S"},
    [PLACES_SW] = {"SW", "SW"},
    [PLACES_W] = {"W", "W"},
    [PLACES_NW] = {"NW", "NW"},
    [PLACES_METRES] = {"m", "m"},
    [PLACES_KM] = {"km", "km"},
    /* A printf format, in every language with the same %d: the radius in km */
    [PLACES_RADIUS] = {"Radius\n%d km", "Umkreis\n%d km"},
    /* A printf format, in every language with the same %s: the id of the entity */
    [PLACES_NO_POSITION] = {"No position: %s has no coordinates", "Kein Standort: %s liefert keine Koordinaten"},
    [PLACES_LOADING] = {"Loading places ...", "Lade Orte ..."},
    [PLACES_TOO_LARGE] = {"Search too large for the map service", "Suche zu groß für den Kartendienst"},
    [PLACES_UNREACHABLE] = {"Map service not reachable", "Kartendienst nicht erreichbar"},
    [PLACES_ONE] = {"place", "Ort"},
    [PLACES_MANY] = {"places", "Orte"},
    [PLACES_MOVED] = {"Position changed, tap to search", "Standort geändert, zum Suchen tippen"},
    /* A printf format, in every language with the same arguments: count (%d), the word for it (%s), hour, minute (%02d) */
    [PLACES_THERE_ARE_MORE] = {"%d %s, there are more · %02d:%02d", "%d %s, es gibt weitere · %02d:%02d"},
    /* A printf format, in every language with the same arguments: count (%d), the word for it (%s), distance (%s), hour, minute (%02d) */
    [PLACES_COMPLETE_TO] = {"%d %s, complete up to %s · %02d:%02d", "%d %s, vollständig bis %s · %02d:%02d"},
    [PLACES_NOTHING] = {"Nothing found", "Nichts gefunden"},
    [PLACES_EMERGENCY] = {"Emergency 112", "Notruf 112"},
    [PLACES_EMERGENCY_WHO] = {"Ambulance, fire, police · EU-wide, free of charge", "Rettungsdienst, Feuerwehr, Polizei · EU-weit, kostenlos"},
    [PLACES_ADVICE] = {"Medical advice 116 117", "Ärztlicher Rat 116 117"},
    [PLACES_ADVICE_WHO] = {"On-call doctors, when it is not an emergency · Germany", "Bereitschaftsdienst, wenn es kein Notfall ist · Deutschland"},
    [PLACES_BACK] = {"\xE2\x80\xB9  Back to the list", "\xE2\x80\xB9  Zurück zur Liste"},
    [PLACES_ADDRESS] = {"Address: ", "Adresse: "},
    [PLACES_OPEN] = {"Open: ", "Geöffnet: "},
    [PLACES_PHONE] = {"Phone: ", "Telefon: "},
    [PLACES_WEB] = {"Web: ", "Web: "},
    [PLACES_COORDINATES] = {"Coordinates: ", "Koordinaten: "},
    [PLACES_WIKI_LOADING] = {"Loading Wikipedia ...", "Lade Wikipedia ..."},
    [PLACES_WIKI_NONE] = {"No Wikipedia text available.", "Kein Wikipedia-Text verfügbar."},
    [PLACES_WIKI_BY] = {"Text: Wikipedia, licence CC BY-SA", "Text: Wikipedia, Lizenz CC BY-SA"},
    [PLACES_DATA_BY] = {"Data © OpenStreetMap contributors", "Daten © OpenStreetMap-Mitwirkende"},
};

#endif
