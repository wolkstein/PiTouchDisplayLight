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
#include <xf86drm.h>
#include <xf86drmMode.h>
#endif

ptdl_info_t ptdl_info;
bool ptdl_screen_off;
static volatile sig_atomic_t stop_flag;

static void on_signal(int sig) { stop_flag = sig; alarm(4); }      /* see on_alarm */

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
/* A stop request that the main loop does not act on within four seconds: leave anyway, and say so.
 * Otherwise the Supervisor kills the process without any trace in the log. */
static void on_alarm(int sig)
{
    put_str("Stopped by signal, but the main loop was blocked: forced exit\n");
    _exit(0);
}

static void install_signal_handlers(void)
{
    signal(SIGALRM, on_alarm);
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

/* A value in kB from a file of "key: N kB" lines: /proc/self/status ("VmRSS" for the memory in use,
 * "VmHWM" for its peak) or /proc/meminfo ("MemAvailable"). -1 if the file or the key is missing. */
static long proc_kb(const char * file, const char * key)
{
    FILE * f = fopen(file, "r");
    char line[128]; long v = -1;
    if(!f) return -1;
    size_t len = strlen(key);
    while(fgets(line, sizeof line, f)) if(!strncmp(line, key, len) && sscanf(line + len, ": %ld", &v) == 1) break;
    fclose(f);
    return v;
}

/* Time since the app started. Not lv_tick_get(): the LVGL DRM driver installs its own
 * tick source, which counts from host boot. */
static int64_t uptime_ms64(void)
{
    static struct timespec t0;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    if(!t0.tv_sec && !t0.tv_nsec) t0 = ts;
    return (int64_t)(ts.tv_sec - t0.tv_sec) * 1000 + (ts.tv_nsec - t0.tv_nsec) / 1000000;
}
/* Starts again at 0 after 49.7 days: only ever compare a difference of two of these with a duration */
uint32_t ptdl_uptime_ms(void) { return (uint32_t)uptime_ms64(); }
/* For showing how long the app has run: does not start again */
uint32_t ptdl_uptime_s(void) { return (uint32_t)(uptime_ms64() / 1000); }
static uint32_t tick_cb(void) { return ptdl_uptime_ms(); }

/* Local time; TZ may only be set once Home Assistant has answered, so a date is printed with its zone */
static void time_now(char * out, size_t len, const char * fmt)
{
    time_t t = time(NULL);
    struct tm tm = {0};
    localtime_r(&t, &tm);
    if(!strftime(out, len, fmt, &tm)) out[0] = 0;
}
#define DATE_FMT "%F %T %Z"

/* The record of runs: a short file that survives restarts, written directly, so that it does not depend
 * on standard output. A start without a stop line after it is a run that did not end in order.
 * NULL: no record. */
#define RUNS_KEEP 20        /* lines after a start */
static const char * runs_file;

static void runs_append(const char * event)
{
    if(!runs_file) return;
    char date[40];
    time_now(date, sizeof date, DATE_FMT);
    FILE * f = fopen(runs_file, "a");
    bool ok = f && fprintf(f, "%s %s\n", date, event) > 0;
    if(f && fclose(f) != 0) ok = false;
    if(!ok) {
        const char * path = runs_file;
        runs_file = NULL;       /* say it once */
        ptdl_log("Runs: cannot write %s (%s)", path, strerror(errno));
    }
}

void ptdl_log(const char * fmt, ...)
{
    static bool lost;
    va_list ap;
    char now[16];
    time_now(now, sizeof now, "%T ");
    fputs(now, stdout);
    va_start(ap, fmt);
    vfprintf(stdout, fmt, ap);
    va_end(ap);
    fputc('\n', stdout);
    fflush(stdout);
    /* The app runs on without its log; the record says so, once. Kept until there is a record. */
    if(runs_file && ferror(stdout)) {
        clearerr(stdout);
        if(!lost) { lost = true; runs_append("log output lost"); }
    }
}

/* Shows the earlier runs and adds this one. A file that cannot be used means no record, nothing more. */
static void runs_start(const char * path)
{
    char old[2048], tmp[256], date[40];
    size_t len = 0;
    FILE * f = fopen(path, "r");
    if(f) {
        len = fread(old, 1, sizeof old, f);
        bool failed = ferror(f);
        fclose(f);
        if(failed || len == sizeof old) {
            ptdl_log("Runs: %s %s, no record", path, failed ? "cannot be read" : "is too large");
            return;
        }
    }
    else if(errno != ENOENT) { ptdl_log("Runs: cannot read %s (%s), no record", path, strerror(errno)); return; }
    if(len && old[len - 1] != '\n') old[len++] = '\n';       /* a line cut short */

    int lines = 0;
    for(size_t i = 0; i < len; i++) if(old[i] == '\n') lines++;
    size_t keep = 0;                                        /* where the lines that stay begin */
    for(; lines > RUNS_KEEP - 1; lines--) keep = (size_t)((char *)memchr(old + keep, '\n', len - keep) - old) + 1;

    time_now(date, sizeof date, DATE_FMT);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    f = fopen(tmp, "w");
    bool ok = f && fwrite(old + keep, 1, len - keep, f) == len - keep && fprintf(f, "%s start %s\n", date, PTDL_VERSION) > 0;
    if(f && fclose(f) != 0) ok = false;
    if(ok && rename(tmp, path) == 0) runs_file = path;
    else ptdl_log("Runs: cannot write %s (%s)", path, strerror(errno));

    /* Printed last: the file is complete before a lost standard output can add to it */
    if(len) ptdl_log("Earlier runs:");
    for(size_t i = 0; i < len;) {
        size_t n = (size_t)((char *)memchr(old + i, '\n', len - i) - (old + i));
        ptdl_log("  %.*s", (int)n, old + i);
        i += n + 1;
    }
}

static void runs_stop(void)
{
    char event[64];
    snprintf(event, sizeof event, "stop signal %d after %u s", (int)stop_flag, (unsigned)ptdl_uptime_s());
    runs_append(event);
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

/* The editor saved a new layout: build the panel again in place */
static void reload_panel(void)
{
    ptdl_reload_requested = false;
    int tab = ptdl_ui_active_tab();
    ptdl_ui_destroy();
    ptdl_config_reload_panel();
    ptdl_ha_reset();
    ptdl_ui_create(tab);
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

/* Display power. The connector is switched off through its DPMS property, which also turns the
 * backlight of a DSI panel off; touch keeps running and wakes the display again.
 * LVGL keeps the DRM file descriptor to itself. Its driver data starts with these two fields
 * (lv_linux_drm.c of the LVGL version pinned in the Dockerfile). */
typedef struct { int fd; uint32_t conn_id; } drm_head_t;
static int power_fd = -1;
static uint32_t power_conn, power_prop;
static unsigned power_failed;       /* tries to switch on that failed since the last switch that worked */
static uint32_t power_failed_ms;    /* uptime of the last of them */

static void power_init(lv_display_t * disp)
{
    const drm_head_t * h = lv_display_get_driver_data(disp);
    if(!h || h->fd < 0) return;
    drmModeObjectProperties * props = drmModeObjectGetProperties(h->fd, h->conn_id, DRM_MODE_OBJECT_CONNECTOR);
    for(uint32_t i = 0; props && i < props->count_props; i++) {
        drmModePropertyRes * p = drmModeGetProperty(h->fd, props->props[i]);
        if(p && !strcmp(p->name, "DPMS")) { power_fd = h->fd; power_conn = h->conn_id; power_prop = p->prop_id; }
        drmModeFreeProperty(p);
    }
    drmModeFreeObjectProperties(props);
    if(power_fd < 0) ptdl_log("Display: connector has no DPMS property, the display cannot be switched off");
}

/* A failed switch-off ends display power: the display stays on. A failed switch-on leaves it dark, so the
 * main loop tries again; only the first failure is logged. */
static void screen_power(lv_display_t * disp, bool on)
{
    if(power_fd < 0) return;
    if(drmModeConnectorSetProperty(power_fd, power_conn, power_prop, on ? DRM_MODE_DPMS_ON : DRM_MODE_DPMS_OFF) != 0) {
        if(!on) {
            ptdl_log("Display: switching off failed (%s)", strerror(errno));
            power_fd = -1;
            return;
        }
        if(!power_failed++) ptdl_log("Display: switching on failed (%s), trying again", strerror(errno));
        power_failed_ms = ptdl_uptime_ms();
        return;
    }
    ptdl_screen_off = !on;
    /* While the display is off nothing may be drawn: a page flip on a disabled output fails.
     * Pausing the refresh timer is not enough, every invalidation resumes it. */
    lv_display_enable_invalidation(disp, on);
    if(on) {
        lv_obj_invalidate(lv_screen_active());
        for(lv_indev_t * in = lv_indev_get_next(NULL); in; in = lv_indev_get_next(in)) lv_indev_wait_release(in);   /* the waking touch must not press a button */
    }
    if(power_failed) ptdl_log("Display: on, after %u failed tries", power_failed);
    else ptdl_log("Display: %s", on ? "on" : "off");
    power_failed = 0;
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

    if(ptdl_info.hardware_test) { ptdl_log("Showing the hardware test screen"); ptdl_test_create(); }
    else { ptdl_ha_init(); ptdl_ui_create(0); ptdl_web_init(); }
    ptdl_log("Panel is running");
    uint32_t beat_ms = 0, beat_wait = 5000, off_after = (uint32_t)ptdl_info.screen_off_minutes * 60000;
    unsigned long loops = 0;
    if(!ptdl_info.hardware_test) power_init(disp);
    while(!stop_flag) {
        if(power_fd >= 0) {
            bool idle = off_after && lv_display_get_inactive_time(disp) >= off_after;
            /* a switch-on that failed is tried again at most once a second */
            if(idle != ptdl_screen_off && (!power_failed || ptdl_uptime_ms() - power_failed_ms >= 1000))
                screen_power(disp, !idle);
        }
        if(!ptdl_info.hardware_test) {
            ptdl_ha_poll();
            ptdl_web_poll();
            ptdl_places_poll();
            if(ptdl_reload_requested) {
                reload_panel();
                off_after = (uint32_t)ptdl_info.screen_off_minutes * 60000;
                lv_display_trigger_activity(disp);      /* show the result, also when the display was off */
                if(ptdl_screen_off) screen_power(disp, true);
            }
        }
        uint32_t t = lv_timer_handler();
        if(t == LV_NO_TIMER_READY || t > 100) t = LV_DEF_REFR_PERIOD;
        usleep(t * 1000);
        loops++;
        uint32_t now = ptdl_uptime_ms();
        if(now - beat_ms >= beat_wait) {
            char sys[40] = "";     /* left out when /proc/meminfo cannot be read */
            long avail = proc_kb("/proc/meminfo", "MemAvailable");
            if(avail >= 0) snprintf(sys, sizeof sys, ", system %ld MB free", avail / 1024);
            double rss = proc_kb("/proc/self/status", "VmRSS") / 1024.0;
            uint32_t s = ptdl_uptime_s();
            if(beat_wait < 40000) ptdl_log("Alive: uptime %u s, RSS %.1f MB%s, %lu loops", (unsigned)s, rss, sys, loops);
            else ptdl_log("Alive: uptime %u min, RSS %.1f MB%s, %lu loops", (unsigned)(s / 60), rss, sys, loops);
            beat_ms = now;
            if(beat_wait == 5000) beat_wait = 15000;        /* early beats at 5 s and 20 s, then at 60 s */
            else if(beat_wait == 15000) beat_wait = 40000;
            else if(beat_wait < 600000) beat_wait = s < 600 ? 60000 : 600000;   /* once at 600 s it stays */
        }
    }
    if(ptdl_screen_off) screen_power(disp, true);
    ptdl_log("Stopped by signal %d after %u s.", (int)stop_flag, (unsigned)ptdl_uptime_s());
    runs_stop();
    return 0;
}
#endif

/* Development mode: renders the UI into a PNG without any hardware */
static void snap_flush(lv_display_t * d, const lv_area_t * a, uint8_t * px) { lv_display_flush_ready(d); }

/* One line "State: entity_id = state" for every entity of the layout that has a state, each once */
static void print_states(void)
{
    const char * ids[2 * (PTDL_MAX_WIDGETS + PTDL_MAX_FOOTER)];
    int n = 0;
    for(int i = 0; i < ptdl_info.nwidgets + ptdl_info.nfooter; i++) {
        const ptdl_widget_t * wd = i < ptdl_info.nwidgets ? &ptdl_info.widgets[i] : &ptdl_info.footer[i - ptdl_info.nwidgets];
        const char * both[] = {wd->entity, wd->location};
        for(int k = 0; k < 2; k++) {
            int seen = 0;
            while(seen < n && strcmp(ids[seen], both[k])) seen++;
            if(seen < n) continue;
            ids[n++] = both[k];
            const ptdl_entity_t * e = ptdl_entity_get(both[k]);
            if(e && e->known) ptdl_log("State: %s = %s", e->id, e->state);
        }
    }
}

/* Lets the snapshot talk to Home Assistant for a while */
static void poll_ha(int ms)
{
    for(int i = 0; i < ms / 20; i++) { ptdl_ha_poll(); usleep(20000); }
}

static int run_snapshot(const char * out, int w, int h, bool demo, int tab, int run_s, const char * press, bool states)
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
        else poll_ha(2000);             /* give a real server two seconds */
        if(press) {
            if(!ptdl_ui_press(press)) { ptdl_log("ERROR: no switch or button for %s", press); return 1; }
            ptdl_log("Pressed: %s", press);
            if(!demo) poll_ha(1000);    /* for the state Home Assistant reports back */
        }
#ifdef PTDL_FINGER
        if(!ptdl_finger_run(demo, reload_panel)) return 1;
#endif
        if(run_s) ptdl_web_init();
        for(uint32_t start = ptdl_uptime_ms(); (int32_t)(ptdl_uptime_ms() - start) < run_s * 1000 && !stop_flag;) {   /* development: serve the editor */
            if(!demo) ptdl_ha_poll();
            ptdl_web_poll();
            ptdl_places_poll();
            if(ptdl_reload_requested) { reload_panel(); if(demo) ptdl_ha_demo(); }
            lv_timer_handler();
            usleep(20000);
        }
    }
    if(states) print_states();
    for(int i = 0; i < 5; i++) { lv_timer_handler(); usleep(20000); }
    lv_refr_now(disp);
    if(ptdl_write_png(out, buf, w, h, w * 4) != 0) { ptdl_log("ERROR: cannot write %s", out); return 1; }
    ptdl_log("Snapshot written: %s (%dx%d)", out, w, h);
    ptdl_log("Peak memory: %ld kB", proc_kb("/proc/self/status", "VmHWM"));     /* tools/check.py holds it against a limit */
    runs_stop();
    return 0;
}

static void usage(const char * prog)
{
    fprintf(stderr, "Usage: %s [--snapshot image.png] [--size WxH] [--options file.json] [--tab N] [--demo] [--run SECONDS]\n"
                    "       with --snapshot: [--press ENTITY_ID] [--states]\n", prog);
}

int main(int argc, char ** argv)
{
    const char * snap = NULL, * press = NULL;
    const char * options = "/data/options.json";
    int w = 720, h = 1280, tab = 0, run_s = 0;
    bool demo = false, states = false, have_options = false;
    for(int i = 1; i < argc; i++) {
        if(!strcmp(argv[i], "--snapshot") && i + 1 < argc) snap = argv[++i];
        else if(!strcmp(argv[i], "--size") && i + 1 < argc) sscanf(argv[++i], "%dx%d", &w, &h);
        else if(!strcmp(argv[i], "--options") && i + 1 < argc) { options = argv[++i]; have_options = true; }
        else if(!strcmp(argv[i], "--tab") && i + 1 < argc) tab = atoi(argv[++i]);
        else if(!strcmp(argv[i], "--demo")) demo = true;
        else if(!strcmp(argv[i], "--run") && i + 1 < argc) run_s = atoi(argv[++i]);
        else if(!strcmp(argv[i], "--press") && i + 1 < argc) press = argv[++i];
        else if(!strcmp(argv[i], "--states")) states = true;
        else { usage(argv[0]); return 2; }
    }
    if((press || states) && !snap) { usage(argv[0]); return 2; }     /* test aids of the snapshot mode */
    setvbuf(stdout, NULL, _IOLBF, 0);   /* LVGL logs through printf: do not lose them in a pipe buffer */
    setvbuf(stderr, NULL, _IONBF, 0);
    char date[40];
    time_now(date, sizeof date, DATE_FMT);
    ptdl_log("Pi Touch Display Light %s (process %d), %s", PTDL_VERSION, (int)getpid(), date);
    long mem_total = proc_kb("/proc/meminfo", "MemTotal"), mem_avail = proc_kb("/proc/meminfo", "MemAvailable");
    if(mem_total >= 0 && mem_avail >= 0) ptdl_log("System: %ld MB RAM, %ld MB available", mem_total / 1024, mem_avail / 1024);
    install_signal_handlers();
    ptdl_uptime_ms();
    const char * runs = getenv("PTDL_RUNS_FILE");     /* a snapshot writes a record only when asked to */
    if(!runs && !snap) runs = "/data/runs.log";
    if(runs) runs_start(runs);
    ptdl_info.ha_token = getenv("SUPERVISOR_TOKEN") != NULL;
    ptdl_info.snapshot = snap != NULL;
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    if(!snap || have_options) ptdl_config_load(options);
    else ptdl_config_load("/nonexistent");

    lv_init();
    lv_tick_set_cb(tick_cb);
    if(snap) return run_snapshot(snap, w, h, demo, tab, run_s, press, states);
#ifdef PTDL_WITH_DRM
    return run_drm();
#else
    ptdl_log("Built without DRM: only --snapshot is available");
    return 2;
#endif
}
