/* The texts of the weather widgets. Included only by ui_weather.c. */
#ifndef PTDL_UI_WEATHER_TEXT_H
#define PTDL_UI_WEATHER_TEXT_H

#include "ptdl.h"

enum {
    WEATHER_SUNNY, WEATHER_CLEAR_NIGHT, WEATHER_PARTLY_CLOUDY, WEATHER_CLOUDY, WEATHER_FOG, WEATHER_HAIL,
    WEATHER_LIGHTNING, WEATHER_LIGHTNING_RAINY, WEATHER_POURING, WEATHER_RAINY, WEATHER_SNOWY,
    WEATHER_SNOWY_RAINY, WEATHER_WINDY, WEATHER_WINDY_VARIANT, WEATHER_EXCEPTIONAL, WEATHER_NO_DATA,
    WEATHER_HUMIDITY, WEATHER_WIND,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t weather_text[] = {
    [WEATHER_SUNNY] = {"Sunny", "Sonnig"},
    [WEATHER_CLEAR_NIGHT] = {"Clear", "Klar"},
    [WEATHER_PARTLY_CLOUDY] = {"Partly cloudy", "Teils bewölkt"},
    [WEATHER_CLOUDY] = {"Cloudy", "Bewölkt"},
    [WEATHER_FOG] = {"Fog", "Nebel"},
    [WEATHER_HAIL] = {"Hail", "Hagel"},
    [WEATHER_LIGHTNING] = {"Thunderstorm", "Gewitter"},
    [WEATHER_LIGHTNING_RAINY] = {"Thunderstorm", "Gewitter"},
    [WEATHER_POURING] = {"Heavy rain", "Starkregen"},
    [WEATHER_RAINY] = {"Rain", "Regen"},
    [WEATHER_SNOWY] = {"Snow", "Schnee"},
    [WEATHER_SNOWY_RAINY] = {"Sleet", "Schneeregen"},
    [WEATHER_WINDY] = {"Windy", "Windig"},
    [WEATHER_WINDY_VARIANT] = {"Windy", "Windig"},
    [WEATHER_EXCEPTIONAL] = {"Exceptional", "Unwetter"},
    [WEATHER_NO_DATA] = {"No weather data", "Keine Wetterdaten"},
    [WEATHER_HUMIDITY] = {"Humidity", "Feuchte"},
    [WEATHER_WIND] = {"Wind", "Wind"},
};

#endif
