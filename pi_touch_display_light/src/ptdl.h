#ifndef PTDL_H
#define PTDL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

#define PTDL_VERSION "0.7.9"

#define PTDL_MAX_TABS     8
#define PTDL_MAX_WIDGETS  48
#define PTDL_MAX_FOOTER   24
#define PTDL_MAX_ZONES    8
#define PTDL_MAX_ENTITIES 64
#define PTDL_FC_HOURLY    6
#define PTDL_FC_DAILY     5

/* Languages of the panel. The texts of the widgets are in their dictionaries, *_text.h; what belongs
 * to a language as such is in the table in config.c */
enum { PTDL_LANG_EN, PTDL_LANG_DE, PTDL_LANG_N };
typedef const char * const ptdl_text_t[PTDL_LANG_N];     /* one text, in the order of the languages */

typedef enum { PTDL_W_WEATHER, PTDL_W_GAUGE, PTDL_W_BAR, PTDL_W_VALUE, PTDL_W_SWITCH, PTDL_W_WEATHER_COMPACT, PTDL_W_ENERGY, PTDL_W_TRIP, PTDL_W_PLACES,
               PTDL_W_AFERIY_P280 } ptdl_wtype_t;

typedef struct { double from; uint32_t color; } ptdl_zone_t;

/* Trip meter: counts what a total (for example an energy meter in kWh) has gained since it was
 * started, like a stopwatch. Survives restarts. */
typedef enum { PTDL_TRIP_STOPPED, PTDL_TRIP_RUNNING, PTDL_TRIP_PAUSED } ptdl_trip_state_t;
typedef struct {
    ptdl_trip_state_t state;
    double acc;                 /* counted before the current run */
    double base;                /* reading of the entity when the current run began */
    double last;                /* last reading seen */
    bool has_last;
    time_t since;               /* first start after the last reset */
    long elapsed;               /* seconds counted before the current run */
    time_t from;                /* start of the current run */
    double price;               /* cost per unit, adjustable on the panel */
} ptdl_trip_t;

typedef struct {
    ptdl_wtype_t type;
    int tab;                    /* index into tabs, -1 = footer */
    char entity[96];
    char location[96];          /* weather: entity whose state names the place */
    char name[64];
    char unit[16];
    double min, max;
    int decimals;               /* -1 = automatic */
    int div;                    /* width: 1 = full, 2 = half, 3 = third, 4 = quarter */
    uint32_t color;
    ptdl_zone_t zones[PTDL_MAX_ZONES];
    int nzones;
    double price;               /* trip meter: cost per unit, 0 = do not show a cost */
    char currency[8];
    int hold_ms;                /* switch: how long the finger must stay before it acts, 0 = a tap */
    ptdl_trip_t trip;
    void * ui;                  /* the widget's own state: owned by its module, freed by ui.c */
} ptdl_widget_t;

typedef struct {
    char drm_device[128];       /* empty = auto-detect */
    char touch_device[128];     /* empty = auto-detect */
    char drm_used[128];
    char touch_used[160];
    bool ha_token;              /* SUPERVISOR_TOKEN is set */
    bool snapshot;
    bool hardware_test;
    int lang;                   /* PTDL_LANG_* */
    int screen_off_minutes;     /* 0 = display stays on */
    char tabs[PTDL_MAX_TABS][32];
    int ntabs;
    ptdl_widget_t widgets[PTDL_MAX_WIDGETS];
    int nwidgets;
    ptdl_widget_t footer[PTDL_MAX_FOOTER];
    int nfooter;
    int footer_columns;         /* 0 = all in one row */
    char places_server[160];    /* places widget: own Overpass server, empty = the built-in ones */
} ptdl_info_t;

extern ptdl_info_t ptdl_info;
extern bool ptdl_screen_off;     /* display is switched off; touches only wake it */

/* A time from outside, in seconds since 1970, must be below this (the year 10000) to be taken */
#define PTDL_TIME_END 253402300800.0

/* One Home Assistant entity as far as the panel needs it */
typedef struct {
    time_t t;
    char condition[24];
    double temp, templow;
    bool has_low;
} ptdl_forecast_t;

typedef struct {
    char id[96];
    char state[64];
    bool known;                 /* a state has been received */
    void * attrs;               /* cJSON object or NULL */
    ptdl_forecast_t hourly[PTDL_FC_HOURLY];
    int nhourly;
    ptdl_forecast_t daily[PTDL_FC_DAILY];
    int ndaily;
} ptdl_entity_t;

/* Energy per day, taken from the sources of the Home Assistant energy dashboard */
typedef enum { PTDL_E_SOLAR, PTDL_E_GRID_IN, PTDL_E_GRID_OUT, PTDL_E_BAT_OUT, PTDL_E_BAT_IN, PTDL_E_KINDS } ptdl_ekind_t;
#define PTDL_E_DAYS 40
typedef struct {
    bool loaded;                /* an answer has arrived */
    bool has[PTDL_E_KINDS];     /* a source of this kind is configured */
    double kwh[PTDL_E_KINDS][PTDL_E_DAYS];
    time_t day0;                /* local midnight of kwh[][0] */
    int ndays;                  /* last entry is today */
    int month_first;            /* index of the first day of the current month */
} ptdl_energy_t;
extern ptdl_energy_t ptdl_energy;

/* Places around the current position (places.c, places_fetch.c) */
#define PTDL_PL_CATS 7          /* sights, food, camping, supplies, culture, medical help, repair */
#define PTDL_PL_MAX  60         /* nearest places kept per category */
typedef struct {
    char name[72];
    int8_t kind;                /* see ptdl_place_kind() */
    bool notable;               /* listed first: a sight with a Wikipedia article, a hospital */
    double lat, lon;
    float dist_km;              /* from the position of the request */
    char info[120], addr[96], hours[120], web[96], phone[32], wiki[96];
} ptdl_place_t;
typedef enum { PTDL_PL_NONE, PTDL_PL_LOADING, PTDL_PL_OK, PTDL_PL_ERROR } ptdl_pl_state_t;
typedef struct {
    ptdl_pl_state_t state;
    ptdl_place_t * items;
    int n;
    double list_lat, list_lon;  /* the position the list was fetched for */
    float full_km;              /* up to this distance the list holds every place; 0: not known, the server's own limit was reached */
    double lat, lon;            /* position and radius of the last request */
    int radius_km;              /* ... or the radius answered from the list since */
    time_t t, t_try;            /* last answer; last request or answer from the list */
    bool too_large;             /* state ERROR: the map server could not finish the search */
    char country[4];            /* medical help: ISO code of the country the position is in, as far as known */
    char err[80];
} ptdl_places_t;
void ptdl_places_request(int cat, double lat, double lon, int radius_km, bool wait);     /* wait: more taps may follow */
void ptdl_places_use(int cat, int radius_km);        /* the list that is there answers this radius */
const ptdl_places_t * ptdl_places_get(int cat);
const char * ptdl_places_wiki(const char * tag, ptdl_pl_state_t * state);
void ptdl_places_poll(void);
void ptdl_places_demo(void);
const char * ptdl_place_kind(int kind);
double ptdl_geo_km(double lat1, double lon1, double lat2, double lon2);
int ptdl_geo_dir(double lat1, double lon1, double lat2, double lon2);

typedef enum { PTDL_HA_OFFLINE, PTDL_HA_CONNECTING, PTDL_HA_ONLINE, PTDL_HA_NO_TOKEN, PTDL_HA_AUTH_FAILED } ptdl_ha_state_t;

void ptdl_log(const char * fmt, ...) __attribute__((format(printf, 1, 2)));
uint32_t ptdl_uptime_ms(void);
uint32_t ptdl_uptime_s(void);
int ptdl_write_png(const char * path, const uint8_t * px, int w, int h, int stride);

/* config.c */
void ptdl_config_load(const char * path);
void ptdl_config_reload_panel(void);
char * ptdl_config_panel_json(void);      /* free with free() */
int ptdl_config_panel_save(const char * json, size_t len);
void ptdl_trip_load(ptdl_widget_t * w);
void ptdl_trip_save(const ptdl_widget_t * w);
uint32_t ptdl_color_parse(const char * s, uint32_t fallback);
const char * ptdl_tr(const ptdl_text_t t);     /* in the current language; English where the row has none */
bool ptdl_decimal_comma(void);                 /* the current language writes one */
const char * ptdl_lang_code(void);             /* of the current language, such as "de" */

/* ha.c */
void ptdl_ha_init(void);
void ptdl_ha_reset(void);                  /* after the layout changed */
ptdl_ha_state_t ptdl_ha_state(void);
const char * ptdl_ha_entities_json(bool refresh);   /* NULL while the list is being fetched */
void ptdl_ha_poll(void);
void ptdl_ha_demo(void);
void ptdl_ha_activate(const char * entity_id);
bool ptdl_is_push_entity(const char * entity_id);
ptdl_entity_t * ptdl_entity_get(const char * id);
bool ptdl_entity_attr_num(const ptdl_entity_t * e, const char * key, double * out);
const char * ptdl_entity_attr_str(const ptdl_entity_t * e, const char * key);

/* ui.c, test.c */
void ptdl_ui_create(int start_tab);
void ptdl_ui_destroy(void);
int ptdl_ui_active_tab(void);
void ptdl_ui_entity_changed(const ptdl_entity_t * e);
bool ptdl_ui_widget_entity(const ptdl_widget_t * w, int i, char * id, size_t len);   /* the i-th entity besides w->entity, false when there is none */
bool ptdl_ui_widget_demo(const ptdl_widget_t * w);   /* false when the widget has no demo of its own */
void ptdl_ui_ha_state(ptdl_ha_state_t s);
bool ptdl_ui_press(const char * entity_id);      /* snapshot mode: click a switch or button */
void ptdl_ui_energy_changed(void);
void ptdl_ui_places_changed(int cat);
void ptdl_ui_places_wiki_changed(void);
bool ptdl_ui_places_seen(void);      /* a places widget is on the screen: only then is anything requested */
bool ptdl_ui_places_article_shown(void);     /* ... with details open that have an article */
void ptdl_test_create(void);

#ifdef PTDL_FINGER                         /* test build only: tools/check/touch/finger.c */
bool ptdl_finger_run(bool demo, void (*reload)(void));     /* false: the script failed */
#endif

/* web.c: the layout editor, served through Home Assistant ingress */
extern bool ptdl_reload_requested;
void ptdl_web_init(void);
void ptdl_web_poll(void);

/* ws.c: minimal WebSocket client (plain TCP, text frames) */
typedef struct {
    int fd;
    uint8_t * rx; size_t rx_len, rx_cap;
    char * msg; size_t msg_len, msg_cap;
} ptdl_ws_t;
typedef void (*ptdl_ws_msg_cb)(const char * text, size_t len);
int ptdl_ws_open(ptdl_ws_t * ws, const char * host, const char * port, const char * path);
int ptdl_ws_send(ptdl_ws_t * ws, const char * text);
int ptdl_ws_poll(ptdl_ws_t * ws, ptdl_ws_msg_cb cb);   /* <0: connection is gone */
void ptdl_ws_close(ptdl_ws_t * ws);

#endif
