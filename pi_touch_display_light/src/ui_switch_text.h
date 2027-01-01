/* The texts of the switches and push buttons. Included only by ui_switch.c. */
#ifndef PTDL_UI_SWITCH_TEXT_H
#define PTDL_UI_SWITCH_TEXT_H

#include "ptdl.h"

enum {
    SWITCH_ON, SWITCH_OFF,
};

/* The columns: English, German (the order of PTDL_LANG_* in ptdl.h) */
static const ptdl_text_t switch_text[] = {
    [SWITCH_ON] = {"On", "Ein"},
    [SWITCH_OFF] = {"Off", "Aus"},
};

#endif
