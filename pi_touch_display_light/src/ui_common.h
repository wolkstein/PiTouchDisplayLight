/* What the modules of the UI share. Private to ui*.c and integrations/; the rest of the app uses ptdl.h only. */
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

/* First member of every widget's own state, so the common part can reach the card */
typedef struct { lv_obj_t * card; } wui_t;

/* What the common part knows about a widget type. The functions find the widget's state in w->ui. */
typedef struct {
    size_t size;                                                  /* of the widget's state */
    void (*build)(ptdl_widget_t * w, int width);
    void (*update)(ptdl_widget_t * w, const ptdl_entity_t * e);
    void (*tick)(ptdl_widget_t * w, const struct tm * tm);        /* once a second, or NULL */
    void (*destroy)(ptdl_widget_t * w);                           /* before the state is freed, or NULL */
    /* Writes the id of the i-th entity the widget reads besides w->entity; false when there is none. Or NULL.
     * Called before the widget is built, so w->ui may not be used */
    bool (*entity)(const ptdl_widget_t * w, int i, char * id, size_t len);
    /* Demo mode: gives the widget's entities their demo states. Or NULL */
    void (*demo)(const ptdl_widget_t * w);
} wdef_t;

/* Helpers, defined in ui.c */
lv_obj_t * box(lv_obj_t * parent, int w, int h, uint32_t color, int radius);
lv_obj_t * label(lv_obj_t * parent, const lv_font_t * font, uint32_t color, const char * text);
bool is_unavailable(const ptdl_entity_t * e);
bool state_number(const ptdl_entity_t * e, double * out);
void fmt_number(char * out, size_t len, double v, int decimals);
void localize_decimal(char * s);     /* points become commas where the language writes a decimal comma */
const char * unit_of(const ptdl_widget_t * w, const ptdl_entity_t * e);
const char * name_of(const ptdl_widget_t * w);
const char * weekday(int wday, bool full);
void fmt_date(char * out, size_t len, const struct tm * tm);

#endif
