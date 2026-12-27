#ifndef PTDL_H
#define PTDL_H

#include <stdbool.h>
#include <stdint.h>

#define PTDL_VERSION "0.1.2"

typedef struct {
    char drm_device[128];     /* empty = auto-detect */
    char touch_device[128];   /* empty = auto-detect */
    char drm_used[128];
    char touch_used[160];
    bool ha_token;            /* SUPERVISOR_TOKEN is set */
    bool snapshot;
} ptdl_info_t;

extern ptdl_info_t ptdl_info;

uint32_t ptdl_uptime_ms(void);
void ptdl_ui_create(void);
int ptdl_write_png(const char * path, const uint8_t * px, int w, int h, int stride);

#endif
