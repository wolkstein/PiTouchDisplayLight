/* What the modules of the UI share. Private to ui*.c; the rest of the app uses ptdl.h only. */
#ifndef PTDL_UI_COMMON_H
#define PTDL_UI_COMMON_H

#include "ptdl.h"
#include "lvgl.h"

#define COL_BG    0x0f1318
#define COL_CARD  0x1a2029
#define COL_TRACK 0x2a323d
#define COL_TEXT  0xe6e9ee
#define COL_DIM   0x8b949e
#define COL_DARK  0x0f1318

#define TOP_H     48
#define TAB_H     76
#define FOOTER_ROW 112
#define GAP       12

/* Text fonts by size, icon fonts by size */
extern const lv_font_t * f_s, * f_m, * f_l, * f_xl, * f_clock, * i_s, * i_m, * i_l, * i_xl;

extern int page_h;              /* usable height of a tab page, set before the widgets are built */

typedef struct {
    lv_obj_t * card, * name, * value, * sub, * bar, * arc, * needle, * icon;
    lv_point_precise_t pts[2];
    int d;                      /* gauge diameter */
    lv_obj_t * t_state, * t_since, * t_go, * t_go_lbl, * t_cost, * t_price, * t_minus;     /* trip meter */
    lv_obj_t * p_chip[PTDL_PL_CATS], * p_status, * p_radius, * p_list, * p_detail, * p_wiki, * p_wiki_by;      /* places */
    lv_timer_t * pending;       /* switch: tapped, waiting for Home Assistant to report the new state */
    /* energy */
    lv_obj_t * e_val[5][3], * e_seg[7][3], * e_day[7], * e_sum[7], * e_msg;
    /* weather */
    lv_obj_t * clock, * date, * place;
    char place_txt[64];
    lv_obj_t * h_time[PTDL_FC_HOURLY], * h_icon[PTDL_FC_HOURLY], * h_temp[PTDL_FC_HOURLY];
    lv_obj_t * d_day[PTDL_FC_DAILY], * d_icon[PTDL_FC_DAILY], * d_lo[PTDL_FC_DAILY], * d_fill[PTDL_FC_DAILY], * d_hi[PTDL_FC_DAILY];
    int track_w;
} wui_t;

/* Helpers, defined in ui.c */
lv_obj_t * box(lv_obj_t * parent, int w, int h, uint32_t color, int radius);
lv_obj_t * label(lv_obj_t * parent, const lv_font_t * font, uint32_t color, const char * text);
bool is_unavailable(const ptdl_entity_t * e);
bool state_number(const ptdl_entity_t * e, double * out);
void fmt_number(char * out, size_t len, double v, int decimals);
const char * unit_of(const ptdl_widget_t * w, const ptdl_entity_t * e);
const char * name_of(const ptdl_widget_t * w);
const char * weekday(int wday, bool full);
void fmt_date(char * out, size_t len, const struct tm * tm);

#endif
