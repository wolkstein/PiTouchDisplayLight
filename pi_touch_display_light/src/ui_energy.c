/* Energy per day, week and month, from the sources of the energy dashboard */
#include "ui_energy.h"
#include <math.h>

static const struct { const char * en, * de; uint32_t color; } e_rows[5] = {
    {"Solar", "Solar", 0xf2c94c}, {"Shore power", "Landstrom", 0x4a9eff}, {"Battery out", "Batterie entladen", 0x3fb950},
    {"Battery in", "Batterie geladen", 0xa371f7}, {"Consumption", "Verbrauch", 0xe6e9ee},
};
static const ptdl_ekind_t e_kind[4] = {PTDL_E_SOLAR, PTDL_E_GRID_IN, PTDL_E_BAT_OUT, PTDL_E_BAT_IN};
#define E_CHART_H 150

typedef struct {
    wui_t base;
    lv_obj_t * val[5][3], * seg[7][3], * day[7], * sum[7], * msg;
} energy_ui_t;

static void energy_build(ptdl_widget_t * w, int width)
{
    energy_ui_t * u = w->ui;
    int inner = width - 40;
    static const int col_right[3] = {330, 170, 0};      /* distance of the value columns from the right edge */
    lv_obj_set_height(u->base.card, 620);
    label(u->base.card, f_s, COL_DIM, ptdl_info.lang == PTDL_LANG_DE ? "Energie in kWh" : "Energy in kWh");
    static const char * head_en[] = {"Today", "7 days", "Month"}, * head_de[] = {"Heute", "7 Tage", "Monat"};
    for(int c = 0; c < 3; c++) {
        lv_obj_t * h = label(u->base.card, f_s, COL_DIM, (ptdl_info.lang == PTDL_LANG_DE ? head_de : head_en)[c]);
        lv_obj_set_width(h, 150);
        lv_obj_set_style_text_align(h, LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(h, inner - col_right[c] - 150, 0);
    }
    for(int r = 0; r < 5; r++) {
        int y = 40 + r * 48 + (r == 4 ? 10 : 0);
        lv_obj_t * dot = box(u->base.card, 14, 14, e_rows[r].color, 7);
        lv_obj_set_pos(dot, 0, y + 10);
        lv_obj_t * n = label(u->base.card, f_s, COL_TEXT, ptdl_info.lang == PTDL_LANG_DE ? e_rows[r].de : e_rows[r].en);
        lv_obj_set_pos(n, 26, y + 4);
        for(int c = 0; c < 3; c++) {
            u->val[r][c] = label(u->base.card, r == 4 ? f_l : f_m, COL_TEXT, "—");
            lv_obj_set_width(u->val[r][c], 150);
            lv_obj_set_style_text_align(u->val[r][c], LV_TEXT_ALIGN_RIGHT, 0);
            lv_obj_set_pos(u->val[r][c], inner - col_right[c] - 150, y - (r == 4 ? 6 : 0));
        }
    }
    lv_obj_t * line = box(u->base.card, inner, 2, COL_TRACK, 0);
    lv_obj_set_pos(line, 0, 316);
    lv_obj_t * cap = label(u->base.card, f_s, COL_DIM, ptdl_info.lang == PTDL_LANG_DE ? "Bezug je Tag" : "Supply per day");
    lv_obj_set_pos(cap, 0, 330);
    int cw = inner / 7;
    for(int d = 0; d < 7; d++) {
        lv_obj_t * col = box(u->base.card, cw, E_CHART_H + 64, COL_CARD, 0);
        lv_obj_set_pos(col, d * cw, 366);
        u->sum[d] = label(col, f_s, COL_DIM, "");
        for(int k = 0; k < 3; k++) u->seg[d][k] = box(col, cw - 28, 0, e_rows[k].color, 4);
        u->day[d] = label(col, f_s, COL_DIM, "");
        lv_obj_align(u->day[d], LV_ALIGN_BOTTOM_MID, 0, 0);
    }
    u->msg = label(u->base.card, f_m, 0xf08c2e, "");
    lv_obj_set_width(u->msg, inner);
    lv_label_set_long_mode(u->msg, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_pos(u->msg, 0, 420);
}

static double e_sum(ptdl_ekind_t k, int from, int to)
{
    double s = 0;
    for(int d = from < 0 ? 0 : from; d <= to && d < ptdl_energy.ndays; d++) s += ptdl_energy.kwh[k][d];
    return s;
}

static void e_set(lv_obj_t * l, double v, bool has)
{
    char buf[24];
    if(!has) { lv_label_set_text(l, ""); return; }
    fmt_number(buf, sizeof buf, v, fabs(v) < 100 ? 1 : 0);
    lv_label_set_text(l, buf);
}

static void energy_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    energy_ui_t * u = w->ui;
    const ptdl_energy_t * en = &ptdl_energy;
    bool any = false;
    for(int k = 0; k < PTDL_E_KINDS; k++) any |= en->has[k];
    lv_label_set_text(u->msg, !en->loaded || any ? "" : ptdl_info.lang == PTDL_LANG_DE
                      ? "Im Energie-Dashboard von Home Assistant sind keine Quellen eingerichtet."
                      : "No sources are set up in the Home Assistant energy dashboard.");
    int today = en->ndays - 1, from[3] = {today, today - 6, en->month_first};
    for(int c = 0; c < 3; c++) {
        double v[4], cons;
        for(int r = 0; r < 4; r++) {
            v[r] = e_sum(e_kind[r], from[c], today);
            e_set(u->val[r][c], v[r], en->loaded && en->has[e_kind[r]]);
        }
        cons = v[0] + v[1] + v[2] - v[3] - e_sum(PTDL_E_GRID_OUT, from[c], today);
        e_set(u->val[4][c], cons < 0 ? 0 : cons, en->loaded && any);
    }
    double max = 0.5;
    for(int d = 0; d < 7; d++) {
        int i = today - 6 + d;
        double s = i < 0 ? 0 : en->kwh[PTDL_E_SOLAR][i] + en->kwh[PTDL_E_GRID_IN][i] + en->kwh[PTDL_E_BAT_OUT][i];
        if(s > max) max = s;
    }
    for(int d = 0; d < 7; d++) {
        int i = today - 6 + d, y = E_CHART_H + 30;
        double sum = 0;
        for(int k = 0; k < 3; k++) {
            double v = i < 0 || !en->loaded ? 0 : en->kwh[e_kind[k]][i];
            int h = (int)(v / max * E_CHART_H + 0.5);
            sum += v;
            y -= h;
            lv_obj_set_height(u->seg[d][k], h);
            lv_obj_align(u->seg[d][k], LV_ALIGN_TOP_MID, 0, y);
        }
        if(en->loaded && any && i >= 0) {
            time_t t = en->day0 + (time_t)i * 86400 + 43200;
            struct tm tm;
            localtime_r(&t, &tm);
            lv_label_set_text(u->day[d], weekday(tm.tm_wday, false));
            e_set(u->sum[d], sum, true);
        }
        else { lv_label_set_text(u->day[d], ""); lv_label_set_text(u->sum[d], ""); }
        lv_obj_align(u->sum[d], LV_ALIGN_TOP_MID, 0, y - 28);
    }
}

void ptdl_ui_energy_changed(void)
{
    for(int i = 0; i < ptdl_info.nwidgets; i++) if(ptdl_info.widgets[i].type == PTDL_W_ENERGY && ptdl_info.widgets[i].ui) energy_update(&ptdl_info.widgets[i], NULL);
}

const wdef_t energy_def = {.size = sizeof(energy_ui_t), .build = energy_build, .update = energy_update};
