/* Milestone 1: hardware test. Shows that display, colours and touch work inside the HAOS container. */
#include "ptdl.h"
#include "lvgl.h"
#include <stdio.h>
#include <string.h>

static lv_obj_t * lbl_touch;
static lv_obj_t * lbl_status;
static lv_obj_t * lbl_count;
static lv_obj_t * dot;
static int taps;
static int corners_hit;

static long rss_kb(void)
{
    FILE * f = fopen("/proc/self/status", "r");
    char line[128]; long v = -1;
    if(!f) return -1;
    while(fgets(line, sizeof line, f)) if(sscanf(line, "VmRSS: %ld", &v) == 1) break;
    fclose(f);
    return v;
}

static void status_timer(lv_timer_t * t)
{
    uint32_t s = ptdl_uptime_ms() / 1000;
    lv_label_set_text_fmt(lbl_status,
                          "Display: %dx%d  (%s)\nTouch: %s\nHome Assistant: %s\nMemory (RSS): %.1f MB\nUptime: %u:%02u:%02u",
                          (int)lv_display_get_horizontal_resolution(lv_display_get_default()), (int)lv_display_get_vertical_resolution(lv_display_get_default()),
                          ptdl_info.drm_used[0] ? ptdl_info.drm_used : "-",
                          ptdl_info.touch_used[0] ? ptdl_info.touch_used : "not found",
                          ptdl_info.ha_token ? "token present" : "no token",
                          rss_kb() / 1024.0, (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
}

static void touch_cb(lv_event_t * e)
{
    lv_indev_t * indev = lv_indev_active();
    if(!indev) return;
    lv_point_t p;
    lv_indev_get_point(indev, &p);
    lv_label_set_text_fmt(lbl_touch, "Touch: x=%d  y=%d", (int)p.x, (int)p.y);
    lv_obj_set_hidden(dot, false);
    lv_obj_set_pos(dot, p.x - 20, p.y - 20);
}

static void corner_cb(lv_event_t * e)
{
    lv_obj_t * o = lv_event_get_target_obj(e);
    if(lv_obj_has_state(o, LV_STATE_USER_1)) return;
    lv_obj_add_state(o, LV_STATE_USER_1);
    lv_obj_set_style_bg_color(o, lv_color_hex(0x2ecc71), 0);
    corners_hit++;
}

static void button_cb(lv_event_t * e)
{
    lv_label_set_text_fmt(lbl_count, "Taps: %d   Corners: %d/4", ++taps, corners_hit);
}

static lv_obj_t * corner(lv_obj_t * parent, lv_align_t align)
{
    lv_obj_t * o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    lv_obj_set_size(o, 90, 90);
    lv_obj_align(o, align, 0, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(0xc0392b), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(o, corner_cb, LV_EVENT_PRESSED, NULL);
    return o;
}

void ptdl_test_create(void)
{
    lv_obj_t * scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x101216), 0);
    lv_obj_set_style_text_color(scr, lv_color_hex(0xe8e8ea), 0);
    lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr, touch_cb, LV_EVENT_PRESSING, NULL);
    int32_t w = lv_display_get_horizontal_resolution(lv_display_get_default());

    corner(scr, LV_ALIGN_TOP_LEFT); corner(scr, LV_ALIGN_TOP_RIGHT);
    corner(scr, LV_ALIGN_BOTTOM_LEFT); corner(scr, LV_ALIGN_BOTTOM_RIGHT);

    lv_obj_t * title = lv_label_create(scr);
    lv_label_set_text(title, "Pi Touch Display Light");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_48, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 120);

    lv_obj_t * sub = lv_label_create(scr);
    lv_label_set_text(sub, "Hardware test  " PTDL_VERSION);
    lv_obj_set_style_text_color(sub, lv_color_hex(0x9aa0a6), 0);
    lv_obj_align(sub, LV_ALIGN_TOP_MID, 0, 185);

    /* Colour bars: swapped colour channels show up immediately */
    static const uint32_t cols[] = {0xff0000, 0x00ff00, 0x0000ff, 0xffffff, 0x808080, 0xffff00, 0x00ffff, 0xff00ff};
    static const char * names[] = {"R", "G", "B", "W", "50%", "Ye", "Cy", "Ma"};
    int32_t bw = (w - 80) / 8;
    for(int i = 0; i < 8; i++) {
        lv_obj_t * b = lv_obj_create(scr);
        lv_obj_remove_style_all(b);
        lv_obj_set_size(b, bw, 110);
        lv_obj_set_pos(b, 40 + i * bw, 250);
        lv_obj_set_style_bg_color(b, lv_color_hex(cols[i]), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_t * l = lv_label_create(b);
        lv_label_set_text(l, names[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(l, lv_color_hex(i == 2 || i == 0 || i == 4 ? 0xffffff : 0x000000), 0);
        lv_obj_center(l);
    }

    lbl_status = lv_label_create(scr);
    lv_obj_set_style_text_line_space(lbl_status, 10, 0);
    lv_obj_set_pos(lbl_status, 40, 410);
    lv_label_set_text(lbl_status, "");

    lbl_touch = lv_label_create(scr);
    lv_label_set_text(lbl_touch, "Touch: no input yet");
    lv_obj_set_style_text_font(lbl_touch, &lv_font_montserrat_28, 0);
    lv_obj_set_pos(lbl_touch, 40, 640);

    lv_obj_t * hint = lv_label_create(scr);
    lv_label_set_text(hint, "Tap the four red corners one after another.\nThey turn green when touch is correct there.");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x9aa0a6), 0);
    lv_obj_set_pos(hint, 40, 700);

    lv_obj_t * slider = lv_slider_create(scr);
    lv_obj_set_size(slider, w - 160, 24);
    lv_obj_align(slider, LV_ALIGN_TOP_MID, 0, 830);
    lv_slider_set_value(slider, 40, LV_ANIM_OFF);

    lv_obj_t * btn = lv_button_create(scr);
    lv_obj_set_size(btn, 360, 110);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 920);
    lv_obj_add_event_cb(btn, button_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t * bl = lv_label_create(btn);
    lv_label_set_text(bl, "Tap");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_28, 0);
    lv_obj_center(bl);

    lbl_count = lv_label_create(scr);
    lv_label_set_text(lbl_count, "Taps: 0   Corners: 0/4");
    lv_obj_align(lbl_count, LV_ALIGN_TOP_MID, 0, 1060);

    dot = lv_obj_create(scr);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 40, 40);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(dot, 3, 0);
    lv_obj_set_style_border_color(dot, lv_color_hex(0xf1c40f), 0);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN | LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_remove_flag(dot, LV_OBJ_FLAG_CLICKABLE);

    lv_timer_create(status_timer, 1000, NULL);
    status_timer(NULL);
}
