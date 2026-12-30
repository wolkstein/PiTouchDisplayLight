/* AFERIY P280 power bank: battery, net power and time left, a bar for each of its two inputs and one for
 * the output, DC and AC in two colours. One entity is chosen, the others are found by their names; REQUIREMENTS.md says what the
 * values of the integration really mean. */
#include "ui_aferiy_p280.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define ENDING     "_battery"           /* of the chosen entity; the rest of its id is the prefix of the others */
#define COL_IN     0x3fb950
#define COL_OUT    0xf08c2e             /* the AC output */
#define COL_OUT_DC 0x4a9eff
#define COL_THRU   COL_DIM              /* AC input that goes on to the AC loads */
#define ROW_Y      96
#define ROW_H      36
#define BAR_X      80
#define BAR_H      20
#define TEXT_W     304                  /* right of the bars: the watts and "1001 W charging" */
#define VALUE_W    112
#define PART_W     160                  /* below the output bar: square and watts of one part */

enum { S1, S2, S1_ON, S2_ON, IN_ALL, IN_DC, AC_CHARGE, OUT_ALL, OUT_AC, LEFT_MIN, FULL_MIN, NREAD };
static const struct { const char * domain, * ending, * demo; } reads[NREAD] = {
    [S1] = {"sensor", "_battery_s1", "64"}, [S2] = {"sensor", "_battery_s2", "unknown"},
    [S1_ON] = {"binary_sensor", "_connected_s1", "on"}, [S2_ON] = {"binary_sensor", "_connected_s2", "off"},
    [IN_ALL] = {"sensor", "_total_input_power", "1809"}, [IN_DC] = {"sensor", "_dc_input_power", "0"},
    [AC_CHARGE] = {"sensor", "_ac_input_power", "1001"},            /* only what charges the battery */
    [OUT_ALL] = {"sensor", "_output_power", "831"}, [OUT_AC] = {"sensor", "_total_output_power", "808"},
    [LEFT_MIN] = {"sensor", "_remaining_minutes", "0"}, [FULL_MIN] = {"sensor", "_time_to_full_charge", "25"},
};

enum { DC_IN, AC_IN, OUT, NROWS };
static const struct { const char * en, * de; double full; uint32_t color; } rows[NROWS] = {   /* full scale in W */
    {"DC in", "DC ein", 1200, COL_IN}, {"AC in", "AC ein", 1800, COL_THRU},
    {"Out", "Aus", 3800, COL_OUT},                    /* DC and AC together */
};

typedef struct {
    wui_t base;
    lv_obj_t * level, * extra, * net, * time;       /* NULL when the wrong entity is chosen */
    lv_obj_t * bar[NROWS], * value[NROWS];
    lv_obj_t * charge_bar, * charge;                /* AC in: the part that charges the battery */
    lv_obj_t * dc_bar, * part[2];                   /* output: the DC part of the bar, DC and AC in watts */
    int track, out_track;                           /* length of a full input bar, of the full output bar */
} p280_ui_t;

static bool p280_entity(const ptdl_widget_t * w, int i, char * id, size_t len)
{
    const char * dot = strchr(w->entity, '.');
    size_t n = dot ? strlen(dot + 1) : 0, end = strlen(ENDING);
    if(i < 0 || i >= NREAD || n <= end || strcmp(dot + 1 + n - end, ENDING)) return false;
    snprintf(id, len, "%s.%.*s%s", reads[i].domain, (int)(n - end), dot + 1, reads[i].ending);
    return true;
}

static ptdl_entity_t * get(const ptdl_widget_t * w, int i)
{
    char id[sizeof w->entity];
    return p280_entity(w, i, id, sizeof id) ? ptdl_entity_get(id) : NULL;
}

static bool number(const ptdl_widget_t * w, int i, double * out)
{
    return state_number(get(w, i), out) && isfinite(*out);
}

static void p280_build(ptdl_widget_t * w, int width)
{
    p280_ui_t * u = w->ui;
    lv_obj_t * card = u->base.card;
    int inner = width - 40;
    bool de = ptdl_info.german;
    lv_obj_t * name = label(card, f_s, COL_DIM, w->name[0] ? w->name : de ? "Powerbank" : "Power bank");
    char id[sizeof w->entity];
    if(!p280_entity(w, 0, id, sizeof id)) {
        lv_obj_t * hint = label(card, f_s, COL_OUT, de ? "Bitte den Akkustand wählen (Entität endet auf " ENDING ")"
                                                      : "Choose the battery level (its entity ends in " ENDING ")");
        lv_obj_set_width(hint, inner);
        lv_obj_set_pos(hint, 0, 30);
        lv_obj_set_height(card, 100);
        return;
    }
    lv_obj_set_height(card, 40 + ROW_Y + (NROWS + 1) * ROW_H - (ROW_H - 28));
    lv_obj_set_size(name, inner - 260, 26);
    lv_label_set_long_mode(name, LV_LABEL_LONG_MODE_DOTS);
    u->time = label(card, f_s, COL_TEXT, "");
    lv_obj_align(u->time, LV_ALIGN_TOP_RIGHT, 0, 0);
    u->level = label(card, f_xl, COL_TEXT, "—");
    lv_obj_set_pos(u->level, 0, 24);
    u->extra = label(card, f_m, COL_DIM, "");
    u->net = label(card, f_l, COL_TEXT, "—");
    lv_obj_align(u->net, LV_ALIGN_TOP_RIGHT, 0, 38);
    u->track = inner - BAR_X - TEXT_W;
    u->out_track = inner - BAR_X - VALUE_W - 6;     /* nothing stands right of its number */
    for(int r = 0; r < NROWS; r++) {
        int y = ROW_Y + r * ROW_H;
        lv_obj_set_pos(label(card, f_s, COL_TEXT, de ? rows[r].de : rows[r].en), 0, y + 2);
        int full = r == OUT ? u->out_track : u->track;
        lv_obj_t * track = box(card, full, BAR_H, COL_TRACK, 6);
        lv_obj_set_pos(track, BAR_X, y + 4);
        u->bar[r] = box(track, 0, BAR_H, rows[r].color, 6);
        if(r == AC_IN) u->charge_bar = box(track, 0, BAR_H, COL_IN, 6);
        if(r == OUT) u->dc_bar = box(track, 0, BAR_H, COL_OUT_DC, 6);
        u->value[r] = label(card, f_m, COL_TEXT, "—");
        lv_obj_set_width(u->value[r], VALUE_W);
        lv_obj_set_style_text_align(u->value[r], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_pos(u->value[r], BAR_X + full + 6, y - 2);
    }
    /* The line below the output bar names its two parts, each with a square in its colour */
    for(int k = 0; k < 2; k++) {
        int x = BAR_X + k * PART_W, y = ROW_Y + NROWS * ROW_H;
        lv_obj_set_pos(box(card, 14, 14, k ? COL_OUT : COL_OUT_DC, 3), x, y + 7);
        u->part[k] = label(card, f_s, COL_DIM, "");
        lv_obj_set_pos(u->part[k], x + 22, y + 2);
    }
    u->charge = label(card, f_s, COL_DIM, "");
    lv_obj_set_pos(u->charge, BAR_X + u->track + 6 + VALUE_W + 10, ROW_Y + AC_IN * ROW_H + 2);
}

/* "25 min", "1.7 h", "7 d" */
static void fmt_time(char * out, size_t len, double min)
{
    char n[24];
    if(min < 60) snprintf(out, len, "%.0f min", min);
    else if(min < 48 * 60) { fmt_number(n, sizeof n, min / 60, 1); snprintf(out, len, "%s h", n); }
    else snprintf(out, len, "%.0f %s", min / 1440, ptdl_info.german ? "T" : "d");
}

/* Whole watts, or a dash */
static void set_watts(lv_obj_t * l, bool ok, const char * sign, double v)
{
    char n[24];
    fmt_number(n, sizeof n, v, 0);
    if(ok) lv_label_set_text_fmt(l, "%s%s W", sign, n);
    else lv_label_set_text(l, "—");
    lv_obj_set_style_text_color(l, lv_color_hex(ok ? COL_TEXT : COL_DIM), 0);
}

static void p280_update(ptdl_widget_t * w, const ptdl_entity_t * e)
{
    p280_ui_t * u = w->ui;
    if(!u->level) return;
    bool de = ptdl_info.german;
    char n[24], buf[64];
    double v;

    bool ok = state_number(e, &v) && isfinite(v);
    if(ok) fmt_number(n, sizeof n, v, 0);
    if(ok) lv_label_set_text_fmt(u->level, "%s %%", n);
    else lv_label_set_text(u->level, "—");
    lv_obj_set_style_text_color(u->level, lv_color_hex(ok ? COL_TEXT : COL_DIM), 0);

    /* Expansion batteries: the "connected" entity decides, never the level */
    buf[0] = 0;
    for(int k = 0; k < 2; k++) {
        const ptdl_entity_t * on = get(w, S1_ON + k);
        if(is_unavailable(on) || strcmp(on->state, "on")) continue;
        size_t at = strlen(buf);
        if(number(w, S1 + k, &v)) {
            fmt_number(n, sizeof n, v, 0);
            snprintf(buf + at, sizeof buf - at, "%s+ %s %%", at ? "  " : "", n);
        }
        else snprintf(buf + at, sizeof buf - at, "%s+ —", at ? "  " : "");
    }
    lv_label_set_text(u->extra, buf);
    lv_obj_update_layout(u->level);
    lv_obj_align_to(u->extra, u->level, LV_ALIGN_OUT_RIGHT_BOTTOM, 14, -8);

    double in = 0, dc_in = 0, charge = 0, out = 0, ac_out = 0;
    bool has_in = number(w, IN_ALL, &in), has_dc = number(w, IN_DC, &dc_in), has_charge = number(w, AC_CHARGE, &charge);
    bool has_out = number(w, OUT_ALL, &out), has_ac = number(w, OUT_AC, &ac_out);

    double net = round(in - out);
    set_watts(u->net, has_in && has_out, net > 0 ? "+" : net < 0 ? "−" : "", fabs(net));

    double full = 0, left = 0;
    if(number(w, FULL_MIN, &full)) full = round(full);
    if(number(w, LEFT_MIN, &left)) left = round(left);
    fmt_time(n, sizeof n, full > 0 ? full : left);
    if(full > 0) lv_label_set_text_fmt(u->time, de ? "voll in %s" : "full in %s", n);
    else if(left > 0) lv_label_set_text_fmt(u->time, de ? "reicht noch %s" : "lasts %s", n);
    else lv_label_set_text(u->time, "");

    /* Whole watts before the difference, so that the two parts add up to the number of the row */
    double sum = fmax(round(out), 0), ac = fmax(round(ac_out), 0), dc = fmax(sum - ac, 0);
    const double watts[NROWS] = {[DC_IN] = dc_in, [AC_IN] = in - dc_in, [OUT] = sum};
    const bool has[NROWS] = {[DC_IN] = has_dc, [AC_IN] = has_in && has_dc, [OUT] = has_out && has_ac};
    for(int r = 0; r < NROWS; r++) {
        double p = has[r] ? fmax(watts[r], 0) : 0;
        int full = r == OUT ? u->out_track : u->track;
        int len = (int)(sqrt(fmin(p / rows[r].full, 1)) * full + 0.5);      /* so that a few watts can be seen */
        set_watts(u->value[r], has[r], "", p);
        lv_obj_set_width(u->bar[r], len);
        if(r == OUT) {
            /* The DC part lies on the left of the bar; what stays visible of the bar is the AC part */
            lv_obj_set_width(u->dc_bar, p > 0 ? (int)(len * fmin(dc / p, 1) + 0.5) : 0);
            if(ac <= 0) lv_obj_set_width(u->bar[r], 0);                 /* or its colour shows at the round end */
            for(int k = 0; k < 2; k++) {
                const char * part = k ? "AC" : "DC";
                fmt_number(n, sizeof n, k ? ac : dc, 0);
                if(has[r]) lv_label_set_text_fmt(u->part[k], "%s %s W", part, n);
                else lv_label_set_text_fmt(u->part[k], "%s —", part);
            }
        }
        if(r != AC_IN) continue;
        double c = has_charge ? fmin(fmax(charge, 0), p) : 0;
        lv_obj_set_width(u->charge_bar, p > 0 ? (int)(len * c / p + 0.5) : 0);
        fmt_number(n, sizeof n, c, 0);
        if(has[r] && !has_charge) lv_label_set_text(u->charge, de ? "— laden" : "— charging");
        else if(c >= 0.5) lv_label_set_text_fmt(u->charge, de ? "%s W laden" : "%s W charging", n);
        else lv_label_set_text(u->charge, "");
    }
}

static void demo_state(ptdl_entity_t * e, const char * state)
{
    if(!e) return;
    snprintf(e->state, sizeof e->state, "%s", state);
    e->known = true;
    ptdl_ui_entity_changed(e);
}

static void p280_demo(const ptdl_widget_t * w)
{
    char id[sizeof w->entity];
    if(!p280_entity(w, 0, id, sizeof id)) return;       /* the wrong entity: nothing to invent */
    demo_state(ptdl_entity_get(w->entity), "82");
    for(int i = 0; i < NREAD; i++) demo_state(get(w, i), reads[i].demo);
}

const wdef_t aferiy_p280_def = {.size = sizeof(p280_ui_t), .build = p280_build, .update = p280_update,
                                .entity = p280_entity, .demo = p280_demo};
