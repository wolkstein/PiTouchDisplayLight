/* The scripted finger: drives LVGL's own touch handling from a script, for tools/test_touch.py. Compiled only
 * into the test build (PTDL_FINGER in CMakeLists.txt), never into a release.
 *
 * PTDL_FINGER_SCRIPT holds the steps, separated by ";", each "<ms> <operation> [arguments]". What they mean is
 * described in docs/development/building.md. The gap between two steps is never shorter than written, only longer
 * when the machine is slow: a step waits until LVGL has read what the finger did before it. */
#include "ptdl.h"
#include "lvgl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define START_MS   30000        /* how long the connection may take, also under valgrind */
#define PATIENCE   5000         /* how long `see` and `gone` wait */

static lv_point_t at;
static bool down, taken;        /* taken: LVGL has read the finger since it last changed */

static void finger_read(lv_indev_t * i, lv_indev_data_t * d)
{
    d->point = at;
    d->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    taken = true;
}

/* As screen_power in main.c leaves the display, without the DRM call */
static void screen(lv_indev_t * in, bool on)
{
    ptdl_screen_off = !on;
    lv_display_enable_invalidation(lv_display_get_default(), on);
    if(!on) return;
    lv_obj_invalidate(lv_screen_active());
    lv_indev_wait_release(in);
}

typedef struct { const char * text; bool found; } search_t;
static lv_obj_tree_walk_res_t search_label(lv_obj_t * o, void * arg)
{
    search_t * s = arg;
    if(lv_obj_check_type(o, &lv_label_class) && strstr(lv_label_get_text(o), s->text) && lv_obj_is_visible(o)) s->found = true;
    return s->found ? LV_OBJ_TREE_WALK_END : LV_OBJ_TREE_WALK_NEXT;
}
static bool shown(const char * text)
{
    search_t s = {.text = text};
    lv_obj_update_layout(lv_screen_active());
    lv_obj_tree_walk(lv_screen_active(), search_label, &s);
    return s.found;
}

static bool shot(const char * name)
{
    char path[128];
    lv_display_t * d = lv_display_get_default();
    lv_refr_now(d);
    snprintf(path, sizeof path, "/out/%s.png", name);
    int w = lv_display_get_horizontal_resolution(d), h = lv_display_get_vertical_resolution(d);
    return ptdl_write_png(path, lv_display_get_buf_active(d)->data, w, h, w * 4) == 0;
}

/* LVGL timers and animations: what a rebuilt panel leaves behind shows as one more than before */
static bool same_timers(void)
{
    static int before = -1;
    int n = lv_anim_count_running();
    for(lv_timer_t * t = lv_timer_get_next(NULL); t; t = lv_timer_get_next(t)) n++;
    if(before < 0) before = n;
    ptdl_log("Finger: %d timers and animations, %d the first time", n, before);
    return n == before;
}

typedef enum { DONE, WAIT, FAILED } result_t;

static result_t step(lv_indev_t * in, const char * op, const char * arg, bool demo, void (*reload)(void))
{
    int x, y;
    if(!strcmp(op, "down") || !strcmp(op, "move")) {
        if(sscanf(arg, "%d %d", &x, &y) != 2 || down != (op[0] == 'm')) return FAILED;
        at.x = x; at.y = y;
        down = true;
        taken = false;
    }
    else if(!strcmp(op, "up")) {
        if(!down) return FAILED;
        down = taken = false;
    }
    else if(!strcmp(op, "see")) return shown(arg) ? DONE : WAIT;
    else if(!strcmp(op, "gone")) return shown(arg) ? WAIT : DONE;
    else if(!strcmp(op, "stall")) usleep(1000 * (useconds_t)atoi(arg));
    else if(!strcmp(op, "reload")) { reload(); if(demo) ptdl_ha_demo(); }
    else if(!strcmp(op, "rebuild")) { ptdl_ui_destroy(); ptdl_ui_create(0); }
    else if(!strcmp(op, "off")) screen(in, false);
    else if(!strcmp(op, "on")) screen(in, true);
    else if(!strcmp(op, "shot")) return shot(arg) ? DONE : FAILED;
    else if(!strcmp(op, "timers")) return same_timers() ? DONE : FAILED;
    else if(strcmp(op, "mock") && strcmp(op, "end")) return FAILED;     /* those two only need the log line */
    return DONE;
}

static void loop_once(bool demo)
{
    if(!demo) ptdl_ha_poll();
    ptdl_places_poll();
    lv_timer_handler();
    usleep(5000);
}

/* The panel is connected and has the states of its entities */
static bool ready(void)
{
    const ptdl_entity_t * e = ptdl_entity_get(ptdl_info.widgets[0].entity);
    return ptdl_ha_state() == PTDL_HA_ONLINE && e && e->known;
}

bool ptdl_finger_run(bool demo, void (*reload)(void))
{
    char * s = getenv("PTDL_FINGER_SCRIPT"), * rest = NULL;
    if(!s) return true;
    while(!demo && !ready()) {
        if(ptdl_uptime_ms() > START_MS) { ptdl_log("ERROR: Finger: no connection"); return false; }
        loop_once(demo);
    }
    lv_indev_t * in = lv_indev_create();
    lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(in, finger_read);
    taken = true;
    lv_refr_now(NULL);          /* the first picture takes longest, so it comes before the clock starts */

    bool ok = true;
    uint32_t base = ptdl_uptime_ms(), last = base, pause = 0;
    for(char * tok = strtok_r(s, ";", &rest); tok && ok;) {
        unsigned ms;
        char op[16] = "";
        int n = 0;
        if(sscanf(tok, "%u %15s %n", &ms, op, &n) < 2) { ptdl_log("ERROR: Finger: cannot read \"%s\"", tok); ok = false; break; }
        uint32_t now = ptdl_uptime_ms();
        /* A main loop that stalls does so before it has read the finger: that is what `stall` is for */
        if(now - base >= ms && (taken || !strcmp(op, "stall"))) {
            result_t r = step(in, op, n ? tok + n : "", demo, reload);
            if(r == DONE) ptdl_log("Finger: [%u] %s", (unsigned)(now - base), tok);
            else if(r == FAILED || now - base >= ms + PATIENCE) { ptdl_log("ERROR: Finger: failed at \"%s\"", tok); ok = false; }
            if(r != WAIT) {
                base = now - ms;
                last = ptdl_uptime_ms();
                tok = strtok_r(NULL, ";", &rest);
                continue;
            }
        }
        loop_once(demo);
        now = ptdl_uptime_ms();
        pause = LV_MAX(pause, now - last);
        last = now;
    }
    lv_indev_delete(in);
    if(ptdl_screen_off) lv_display_enable_invalidation(lv_display_get_default(), true);
    ptdl_ui_destroy();          /* so that valgrind sees what a widget did not free */
    ptdl_ui_create(0);
    ptdl_log("Finger: %s, longest pause of the main loop %u ms", ok ? "done" : "stopped", (unsigned)pause);
    return ok;
}
