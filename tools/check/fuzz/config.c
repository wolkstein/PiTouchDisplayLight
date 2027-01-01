/* config.c: an input is a JSON file, and is read as each of the three there are: as the options of the app, as a layout
 * that the editor saves and the app reads again, and as the stored trip meters. */
#include "fuzz.h"
#include <cjson/cJSON.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The files: what is in options, panel and trips, and what the app has written last */
static struct { const char * p; size_t len; } options_file, panel_saved, trip_saved;
static char * written;
static size_t written_len;

static FILE * fake_open(const char * path, const char * mode)
{
    if(mode[0] == 'w') { free(written); written = NULL; return open_memstream(&written, &written_len); }
    const char * p = strstr(path, "trips") ? trip_saved.p : strstr(path, "panel") ? panel_saved.p : options_file.p;
    size_t len = strstr(path, "trips") ? trip_saved.len : strstr(path, "panel") ? panel_saved.len : options_file.len;
    return p ? fmemopen((void *)p, len, mode) : NULL;
}

#define fopen(path, mode) fake_open(path, mode)
#define rename(from, to) 0
#include "src/config.c"

static void check_widgets(const ptdl_widget_t * w, int n, int max)
{
    fuzz_require(n >= 0 && n <= max, "more widgets than fit");
    for(int i = 0; i < n; i++) {
        fuzz_require(w[i].tab >= -1 && w[i].tab < ptdl_info.ntabs, "a widget on a tab that does not exist");
        fuzz_require(w[i].nzones >= 0 && w[i].nzones <= PTDL_MAX_ZONES, "more zones than fit");
        fuzz_require(w[i].hold_ms >= 0 && w[i].hold_ms <= 5000, "a hold time out of its range");
    }
}

static void check_panel(void)
{
    fuzz_require(ptdl_info.ntabs >= 0 && ptdl_info.ntabs <= PTDL_MAX_TABS, "more tabs than fit");
    check_widgets(ptdl_info.widgets, ptdl_info.nwidgets, PTDL_MAX_WIDGETS);
    check_widgets(ptdl_info.footer, ptdl_info.nfooter, PTDL_MAX_FOOTER);
    char * j = ptdl_config_panel_json();                /* what the editor gets */
    fuzz_read_str(j);
    free(j);
}

static void forget(void)
{
    cJSON_Delete(panel);
    cJSON_Delete(options_panel);
    cJSON_Delete(trips);
    panel = options_panel = trips = NULL;
    free(written);
    written = NULL;
    written_len = 0;
    memset(&ptdl_info, 0, sizeof ptdl_info);
}

int LLVMFuzzerTestOneInput(const uint8_t * data, size_t size)
{
    char * text = fuzz_text(data, size);
    options_file.p = text;
    options_file.len = size;
    ptdl_config_load("/data/options.json");
    check_panel();

    if(ptdl_config_panel_save(text, size) == 0) {
        char * saved = written;
        written = NULL;
        panel_saved.p = saved;
        panel_saved.len = written_len;
        ptdl_config_reload_panel();
        check_panel();
        panel_saved.p = NULL;
        free(saved);
    }

    trip_saved.p = text;
    trip_saved.len = size;
    ptdl_widget_t w = {.type = PTDL_W_TRIP, .entity = "sensor.mock_total", .name = "Trip", .price = 0.3};
    ptdl_trip_load(&w);
    ptdl_trip_save(&w);
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(ptdl_info.widgets[i].type == PTDL_W_TRIP) ptdl_trip_load(&ptdl_info.widgets[i]);
    trip_saved.p = NULL;

    forget();
    free(text);
    return 0;
}
