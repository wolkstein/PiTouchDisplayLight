/* LVGL configuration for Pi Touch Display Light. Anything not set here falls back to the LVGL default. */
#ifndef LV_CONF_H
#define LV_CONF_H

/* Colours: XRGB8888, matches the DRM dumb buffer directly */
#define LV_COLOR_DEPTH 32

/* Memory and strings from the C library instead of the built-in 64 kB pool */
#define LV_USE_STDLIB_MALLOC    LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING    LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF   LV_STDLIB_CLIB

#define LV_DEF_REFR_PERIOD 33
#define LV_DPI_DEF 200

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_ERROR
#define LV_LOG_PRINTF 1

/* A failed assertion must end the process visibly instead of spinning forever */
#define LV_ASSERT_HANDLER_INCLUDE <stdlib.h>
#define LV_ASSERT_HANDLER abort();

/* Linux drivers: DRM/KMS with software rendering into dumb buffers, touch through evdev */
#ifdef PTDL_WITH_DRM
#define LV_USE_LINUX_DRM 1
#define LV_USE_EVDEV 1
#endif

/* TrueType fonts at run time (text and icons); the built-in ASCII fonts are only the fallback */
#define LV_USE_TINY_TTF 1
#define LV_TINY_TTF_CACHE_GLYPH_CNT 160

#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_48 1
#define LV_FONT_DEFAULT &lv_font_montserrat_20

#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif /* LV_CONF_H */
