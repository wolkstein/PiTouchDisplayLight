/* ha.c: the messages of Home Assistant. An input is a list of them, one in each line, that arrive after the login.
 * The requests they answer have these numbers: 1 get_config, 2 subscribe_entities, 3 and 4 the forecasts of
 * weather.mock by hour and by day, 5 get_states; after the answer to 1 comes 6 energy/get_prefs, after that 7 the
 * statistics. */
#define _GNU_SOURCE
#include "fuzz.h"
#include <cjson/cJSON.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static time_t fixed_time(time_t * t)
{
    if(t) *t = FUZZ_NOW;
    return FUZZ_NOW;
}

#define time(t) fixed_time(t)
#include "src/ha.c"

/* ws.c: the connection is there and takes everything */
int ptdl_ws_open(ptdl_ws_t * w, const char * host, const char * port, const char * path) { return -1; }
int ptdl_ws_poll(ptdl_ws_t * w, ptdl_ws_msg_cb cb) { return 0; }
int ptdl_ws_send(ptdl_ws_t * w, const char * text) { fuzz_read_str(text); return 0; }
void ptdl_ws_close(ptdl_ws_t * w) { w->fd = -1; }

/* The panel: reads what the widgets read */
void ptdl_ui_entity_changed(const ptdl_entity_t * e)
{
    static const char * keys[] = {"temperature", "humidity", "friendly_name", "unit_of_measurement", "latitude"};
    fuzz_require(e->nhourly >= 0 && e->nhourly <= PTDL_FC_HOURLY && e->ndaily >= 0 && e->ndaily <= PTDL_FC_DAILY, "more forecasts than fit");
    fuzz_read_str(e->state);
    double v;
    for(size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        ptdl_entity_attr_num(e, keys[i], &v);
        fuzz_read_str(ptdl_entity_attr_str(e, keys[i]));
    }
}

void ptdl_ui_energy_changed(void)
{
    fuzz_require(ptdl_energy.ndays >= 0 && ptdl_energy.ndays <= PTDL_E_DAYS, "more days than fit");
    fuzz_require(!ptdl_energy.ndays || (ptdl_energy.month_first >= 0 && ptdl_energy.month_first < ptdl_energy.ndays), "the month begins outside the days");
}

void ptdl_ui_ha_state(ptdl_ha_state_t s) {}
bool ptdl_ui_widget_entity(const ptdl_widget_t * w, int i, char * id, size_t len) { return false; }
bool ptdl_ui_widget_demo(const ptdl_widget_t * w) { return false; }
void ptdl_places_demo(void) {}

static void receive(const char * text) { on_message(text, strlen(text)); }

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
    ptdl_info.nwidgets = 3;
    ptdl_info.widgets[0] = (ptdl_widget_t){.type = PTDL_W_WEATHER, .entity = "weather.mock", .location = "sensor.mock_place"};
    ptdl_info.widgets[1] = (ptdl_widget_t){.type = PTDL_W_GAUGE, .entity = "sensor.mock_level"};
    ptdl_info.widgets[2] = (ptdl_widget_t){.type = PTDL_W_ENERGY};
    ptdl_info.nfooter = 1;
    ptdl_info.footer[0] = (ptdl_widget_t){.type = PTDL_W_SWITCH, .tab = -1, .entity = "switch.mock_pump"};
    setenv("TZ", "UTC", 1);
    tzset();

    /* As after a start, with the login done */
    next_id = id_config = id_entities = id_prefs = id_stats = id_states = 0;
    memset(id_fc, 0, sizeof id_fc);
    state = PTDL_HA_CONNECTING;
    ptdl_ha_reset();
    ws.fd = 3;
    receive("{\"type\":\"auth_required\"}");
    receive("{\"type\":\"auth_ok\",\"ha_version\":\"mock\"}");
    ptdl_ha_entities_json(true);

    for(char * line; (line = fuzz_line(&data, &size));) {
        receive(line);
        free(line);
    }

    fuzz_read_str(ptdl_ha_entities_json(false));
    ptdl_ha_reset();
    cJSON_free(ent_json);
    ent_json = NULL;
    return 0;
}
