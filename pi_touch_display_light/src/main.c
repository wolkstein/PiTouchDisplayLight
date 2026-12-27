/* Pi Touch Display Light: LVGL straight onto DRM/KMS, touch through evdev. No X11, no Wayland, no browser. */
#include "ptdl.h"
#include "lvgl.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef PTDL_WITH_DRM
#include <linux/input.h>
#include <sys/ioctl.h>
#endif

ptdl_info_t ptdl_info;
static volatile sig_atomic_t stop_flag;

static void on_signal(int sig) { stop_flag = sig; }

/* Fatal signals: say what happened before dying, the log is the only trace we get on the device */
static void put_str(const char * s) { if(write(STDOUT_FILENO, s, strlen(s)) < 0) {} }
static void put_hex(unsigned long v)
{
    char b[2 + 2 * sizeof v + 1];
    int n = 0;
    b[n++] = '0'; b[n++] = 'x';
    for(int i = 2 * (int)sizeof v - 1; i >= 0; i--) b[n++] = "0123456789abcdef"[(v >> (4 * i)) & 15];
    b[n] = 0;
    put_str(b);
}
static void on_fatal(int sig, siginfo_t * si, void * ctx)
{
    put_str("FATAL: signal ");
    put_str(sig == SIGSEGV ? "SIGSEGV" : sig == SIGBUS ? "SIGBUS" : sig == SIGFPE ? "SIGFPE" : sig == SIGILL ? "SIGILL" : sig == SIGABRT ? "SIGABRT" : "?");
    put_str(" at address ");
    put_hex((unsigned long)si->si_addr);
    put_str("\n");
    signal(sig, SIG_DFL);
    raise(sig);
}
static void install_signal_handlers(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_fatal;
    sa.sa_flags = SA_SIGINFO | SA_RESETHAND;
    static const int fatal[] = {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT};
    for(unsigned i = 0; i < sizeof fatal / sizeof fatal[0]; i++) sigaction(fatal[i], &sa, NULL);
    static const int stop[] = {SIGTERM, SIGINT, SIGHUP, SIGQUIT};
    for(unsigned i = 0; i < sizeof stop / sizeof stop[0]; i++) signal(stop[i], on_signal);
    signal(SIGPIPE, SIG_IGN);
}

static long rss_kb(void)
{
    FILE * f = fopen("/proc/self/status", "r");
    char line[128]; long v = -1;
    if(!f) return -1;
    while(fgets(line, sizeof line, f)) if(sscanf(line, "VmRSS: %ld", &v) == 1) break;
    fclose(f);
    return v;
}

/* Milliseconds since the app started. Not lv_tick_get(): the LVGL DRM driver installs its own
 * tick source, which counts from host boot. */
uint32_t ptdl_uptime_ms(void)
{
    static struct timespec t0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    if(!t0.tv_sec && !t0.tv_nsec) t0 = ts;
    return (uint32_t)((ts.tv_sec - t0.tv_sec) * 1000 + (ts.tv_nsec - t0.tv_nsec) / 1000000);
}
static uint32_t tick_cb(void) { return ptdl_uptime_ms(); }

void ptdl_log(const char * fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
}

static void list_dir(const char * dir)
{
    DIR * d = opendir(dir);
    if(!d) { ptdl_log("  %s: %s", dir, strerror(errno)); return; }
    char line[1024] = "";
    struct dirent * e;
    while((e = readdir(d))) {
        if(e->d_name[0] == '.') continue;
        if(strlen(line) + strlen(e->d_name) + 2 < sizeof line) { strcat(line, e->d_name); strcat(line, " "); }
    }
    closedir(d);
    ptdl_log("  %s: %s", dir, line[0] ? line : "(empty)");
}

#ifdef PTDL_WITH_DRM
#define BIT_SET(arr, bit) ((arr[(bit) / (8 * sizeof(long))] >> ((bit) % (8 * sizeof(long)))) & 1)

/* Finds the first input device that reports absolute multitouch or touch coordinates */
static bool find_touch(char * out, size_t out_len, char * name, size_t name_len)
{
    bool found = false;
    for(int i = 0; i < 32; i++) {
        char path[64];
        snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if(fd < 0) {
            if(errno != ENOENT) ptdl_log("  %s: %s", path, strerror(errno));
            continue;
        }
        unsigned long absbits[(ABS_MAX / (8 * sizeof(long))) + 1] = {0};
        unsigned long keybits[(KEY_MAX / (8 * sizeof(long))) + 1] = {0};
        char n[128] = "?";
        ioctl(fd, EVIOCGNAME(sizeof n), n);
        ioctl(fd, EVIOCGBIT(EV_ABS, sizeof absbits), absbits);
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keybits), keybits);
        bool mt = BIT_SET(absbits, ABS_MT_POSITION_X) && BIT_SET(absbits, ABS_MT_POSITION_Y);
        bool st = BIT_SET(absbits, ABS_X) && BIT_SET(absbits, ABS_Y) && BIT_SET(keybits, BTN_TOUCH);
        ptdl_log("  %s: \"%s\"%s", path, n, mt ? " [multitouch]" : st ? " [touch]" : "");
        if((mt || st) && !found) {
            snprintf(out, out_len, "%s", path);
            snprintf(name, name_len, "%s", n);
            found = true;
        }
        close(fd);
    }
    return found;
}

static int run_drm(void)
{
    ptdl_log("Devices in the container:");
    list_dir("/dev/dri");
    list_dir("/dev/input");

    lv_display_t * disp = lv_linux_drm_create();
    if(!disp) { ptdl_log("ERROR: could not create the DRM display"); return 1; }
    char * auto_path = NULL;
    const char * path = ptdl_info.drm_device;
    if(!path[0]) {
        auto_path = lv_linux_drm_find_device_path();
        path = auto_path;
    }
    if(!path) { ptdl_log("ERROR: no DRM card with a connected display found"); return 1; }
    ptdl_log("Display: opening %s", path);
    if(lv_linux_drm_set_file(disp, path, -1) != LV_RESULT_OK) {
        ptdl_log("ERROR: could not set up %s as display (%s)", path, strerror(errno));
        return 1;
    }
    snprintf(ptdl_info.drm_used, sizeof ptdl_info.drm_used, "%s", path);
    if(auto_path) lv_free(auto_path);
    ptdl_log("Display: %dx%d", (int)lv_display_get_horizontal_resolution(disp), (int)lv_display_get_vertical_resolution(disp));

    ptdl_log("Input devices:");
    char tpath[128] = "", tname[128] = "";
    if(ptdl_info.touch_device[0]) snprintf(tpath, sizeof tpath, "%s", ptdl_info.touch_device);
    else find_touch(tpath, sizeof tpath, tname, sizeof tname);
    if(tpath[0]) {
        lv_indev_t * touch = lv_evdev_create(LV_INDEV_TYPE_POINTER, tpath);
        if(touch) {
            lv_indev_set_display(touch, disp);
            snprintf(ptdl_info.touch_used, sizeof ptdl_info.touch_used, "%s %s", tpath, tname);
            ptdl_log("Touch: %s", ptdl_info.touch_used);
        }
        else ptdl_log("WARNING: could not open %s (%s)", tpath, strerror(errno));
    }
    else ptdl_log("WARNING: no touch device found, display runs without input");

    if(ptdl_info.hardware_test) ptdl_test_create();
    else { ptdl_ha_init(); ptdl_ui_create(0); }
    uint32_t next_beat = 60000;
    unsigned long loops = 0;
    while(!stop_flag) {
        if(!ptdl_info.hardware_test) ptdl_ha_poll();
        uint32_t t = lv_timer_handler();
        if(t == LV_NO_TIMER_READY || t > 100) t = LV_DEF_REFR_PERIOD;
        usleep(t * 1000);
        loops++;
        uint32_t now = ptdl_uptime_ms();
        if(now >= next_beat) {
            ptdl_log("Alive: uptime %u min, RSS %.1f MB, %lu loops", (unsigned)(now / 60000), rss_kb() / 1024.0, loops);
            next_beat += now < 600000 ? 60000 : 600000;
        }
    }
    ptdl_log("Stopped by signal %d after %u s.", (int)stop_flag, (unsigned)(ptdl_uptime_ms() / 1000));
    return 0;
}
#endif

/* Development mode: renders the UI into a PNG without any hardware */
static void snap_flush(lv_display_t * d, const lv_area_t * a, uint8_t * px) { lv_display_flush_ready(d); }

static int run_snapshot(const char * out, int w, int h, bool demo, int tab)
{
    size_t size = (size_t)w * h * 4;
    uint8_t * buf = calloc(1, size);
    lv_display_t * disp = lv_display_create(w, h);
    if(!buf || !disp) return 1;
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(disp, buf, NULL, size, LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp, snap_flush);
    snprintf(ptdl_info.drm_used, sizeof ptdl_info.drm_used, "snapshot");
    if(ptdl_info.hardware_test) ptdl_test_create();
    else {
        ptdl_ha_init();
        ptdl_ui_create(tab);
        if(demo) ptdl_ha_demo();
        else for(int i = 0; i < 100; i++) { ptdl_ha_poll(); usleep(20000); }   /* give a real server two seconds */
    }
    for(int i = 0; i < 5; i++) { lv_timer_handler(); usleep(20000); }
    lv_refr_now(disp);
    if(ptdl_write_png(out, buf, w, h, w * 4) != 0) { ptdl_log("ERROR: cannot write %s", out); return 1; }
    ptdl_log("Snapshot written: %s (%dx%d)", out, w, h);
    return 0;
}

int main(int argc, char ** argv)
{
    const char * snap = NULL;
    const char * options = "/data/options.json";
    int w = 720, h = 1280, tab = 0;
    bool demo = false, have_options = false;
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "--snapshot") && i + 1 < argc) snap = argv[++i];
        else if(!strcmp(argv[i], "--size") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &w, &h);
        else if(!strcmp(argv[i], "--options") && i + 1 < argc) { options = argv[++i]; have_options = true; }
        else if(!strcmp(argv[i], "--tab") && i + 1 < argc) tab = atoi(argv[++i]);
        else if(!strcmp(argv[i], "--demo")) demo = true;
        else { fprintf(stderr, "Usage: %s [--snapshot image.png] [--size WxH] [--options file.json] [--tab N] [--demo]\n", argv[0]); return 2; }
    }
    setvbuf(stdout, NULL, _IOLBF, 0);   /* LVGL logs through printf: do not lose them in a pipe buffer */
    setvbuf(stderr, NULL, _IONBF, 0);
    ptdl_log("Pi Touch Display Light %s", PTDL_VERSION);
    install_signal_handlers();
    ptdl_uptime_ms();
    ptdl_info.ha_token = getenv("SUPERVISOR_TOKEN") != NULL;
    ptdl_info.snapshot = snap != NULL;
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    if(!snap || have_options) ptdl_config_load(options);
    else ptdl_config_load("/nonexistent");

    lv_init();
    lv_tick_set_cb(tick_cb);
    if(snap) return run_snapshot(snap, w, h, demo, tab);
#ifdef PTDL_WITH_DRM
    return run_drm();
#else
    ptdl_log("Built without DRM: only --snapshot is available");
    return 2;
#endif
}
