/* Extracts and installs what was downloaded, without the page: its countdowns only run while a browser has it open.
 * It works for the night mode, and for a game downloaded together with its updates and DLC, which must be installed
 * in order. */
#include "auto.h"
#include "dl.h"
#include "easysetup.h"
#include "exhistory.h"
#include "extract.h"
#include "fs.h"
#include "log.h"
#include "pkg.h"
#include "platform.h"
#include "settings.h"
#include "torbox.h"
#include "ui_text.h"
#include "util.h"

#include <ctype.h>
#include <mbedtls/sha256.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ITEMS  128
#define TICK_MS    2000
#define QUIET_ENDS 5   /* rounds with nothing to do before the night mode turns itself off */

enum { A_FREE, A_ARCHIVE, A_EXTRACTING, A_PACKAGE, A_INSTALLING, A_EXPECTED };  /* expected: a homebrew on its way, path is only its name */

typedef struct {
    int state, looked, homebrew;
    char path[FS_PATH_MAX];
    char title[16], kind[8], sha[65];
} item_t;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static item_t g_item[MAX_ITEMS];
static int g_night, g_ok, g_failed, g_worked, g_quiet, g_dirty;
static char g_file[256], g_last[256], g_why[192];
static pthread_t g_thread;
static volatile int g_running;

static int ends_with(const char *s, const char *end)
{
    size_t n = strlen(s), m = strlen(end);
    return n >= m && !strcasecmp(s + n - m, end);
}

static int is_package(const char *path)
{
    return ends_with(path, ".pkg") || ends_with(path, ".fpkg");
}

/* 1 for an archive to open: whole, or the first of its parts. *parts says whether others may still be on the way */
static int is_first_part(const char *path, int *parts)
{
    *parts = 0;
    if (ends_with(path, ".zip") || ends_with(path, ".7z") || ends_with(path, ".tar") || ends_with(path, ".tar.gz") ||
        ends_with(path, ".tgz") || ends_with(path, ".tar.xz") || ends_with(path, ".txz")) return 1;
    *parts = 1;
    if (ends_with(path, ".001")) return 1;
    if (!ends_with(path, ".rar")) return 0;
    const char *end = path + strlen(path) - 4, *d = end;
    while (d > path && isdigit((unsigned char)d[-1])) d--;
    if (d == end || d - path < 5 || strncasecmp(d - 5, ".part", 5)) return 1;
    return atoi(d) == 1;
}

static void folder_of(const char *path, char *out, size_t n)
{
    snprintf(out, n, "%s", path);
    char *slash = strrchr(out, '/');
    if (slash && slash != out) *slash = 0;
}

/* ---------- kept over a restart ---------- */

static void save(void)
{
    jb_t b;
    jb_init(&b);
    pthread_mutex_lock(&g_lock);
    g_dirty = 0;
    jb_printf(&b, "{\"night\":%s,\"items\":[", g_night ? "true" : "false");
    for (int i = 0, n = 0; i < MAX_ITEMS; i++) {
        if (g_item[i].state == A_FREE) continue;
        jb_printf(&b, "%s{\"state\":%d,\"homebrew\":%s,\"path\":", n++ ? "," : "", g_item[i].state, g_item[i].homebrew ? "true" : "false");
        jb_str(&b, g_item[i].path);
        jb_printf(&b, ",\"sha\":\"%s\"", g_item[i].sha);
        jb_printf(&b, "}");
    }
    jb_printf(&b, "]}");
    pthread_mutex_unlock(&g_lock);
    char tmp[270];
    snprintf(tmp, sizeof(tmp), "%s.tmp", g_file);
    FILE *f = fopen(tmp, "wb");
    int ok = f && fwrite(b.buf, 1, b.len, f) == b.len;
    if (f && fclose(f) != 0) ok = 0;
    if (!ok || rename(tmp, g_file) != 0) log_line("auto: the list was not saved");
    jb_free(&b);
}

static void load(void)
{
    FILE *f = fopen(g_file, "rb");
    char *s = f ? calloc(1, 512 * 1024) : NULL;
    if (s && fread(s, 1, 512 * 1024 - 1, f) > 0) {
        const char *item, *p = json_get(s, "items");
        g_night = json_bool(s, "night", 0);
        if (p && *p != '[') p = NULL;
        for (int n = 0; p && n < MAX_ITEMS && (p = json_next(p, &item)) != NULL;) {
            item_t *t = &g_item[n];
            int state = (int)json_num(item, "state", 0);
            if (state <= A_FREE || state > A_EXPECTED || !json_str(item, "path", t->path, sizeof(t->path))) continue;
            /* An extraction does not go on where it was */
            json_str(item, "sha", t->sha, sizeof(t->sha));
            t->homebrew = json_bool(item, "homebrew", 0);
            t->state = state == A_EXTRACTING ? A_ARCHIVE : state;
            n++;
        }
    }
    free(s);
    if (f) fclose(f);
}

/* ---------- what there is to do ---------- */

static void add(const char *path, int state, int homebrew)
{
    pthread_mutex_lock(&g_lock);
    item_t *room = NULL;
    int known = 0;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (g_item[i].state == A_FREE) room = room ? room : &g_item[i];
        else if (!strcmp(g_item[i].path, path)) known = 1;
    }
    if (room && !known && strlen(path) < sizeof(room->path)) {
        memset(room, 0, sizeof(*room));
        snprintf(room->path, sizeof(room->path), "%s", path);
        room->state = state;
        room->homebrew = homebrew;
        g_worked = g_dirty = 1;
        g_last[0] = 0;
    }
    pthread_mutex_unlock(&g_lock);
}

int auto_expect(const char *name, const char *sha256)
{
    if (!name[0] || strlen(sha256) != 64 || strspn(sha256, "0123456789abcdef") != 64) return 0;
    add(name, A_EXPECTED, 1);
    int ok = 0;
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (g_item[i].state != A_EXPECTED || strcmp(g_item[i].path, name)) continue;
        snprintf(g_item[i].sha, sizeof(g_item[i].sha), "%s", sha256);
        ok = 1;
    }
    pthread_mutex_unlock(&g_lock);
    return ok;
}

/* The one that was expected with this name is here */
static void arrived(const char *path)
{
    const char *slash = strrchr(path, '/');
    pthread_mutex_lock(&g_lock);
    for (int i = 0; slash && i < MAX_ITEMS; i++) {
        if (g_item[i].state != A_EXPECTED || strcmp(g_item[i].path, slash + 1) || strlen(path) >= sizeof(g_item[i].path)) continue;
        snprintf(g_item[i].path, sizeof(g_item[i].path), "%s", path);
        g_item[i].state = A_ARCHIVE;
        g_dirty = 1;
        break;
    }
    pthread_mutex_unlock(&g_lock);
}

void auto_file_done(const char *path, int managed)
{
    int parts;
    pthread_mutex_lock(&g_lock);
    int mine = managed == MANAGED_AUTO || managed == MANAGED_HOMEBREW || (g_night && managed == 0);
    pthread_mutex_unlock(&g_lock);
    if (!mine || !path) return;
    if (managed == MANAGED_HOMEBREW) {
        arrived(path);
        return;
    }
    if (is_package(path)) add(path, A_PACKAGE, 0);
    else if (is_first_part(path, &parts)) add(path, A_ARCHIVE, 0);
}

static void set_state(int i, int state)
{
    pthread_mutex_lock(&g_lock);
    g_item[i].state = state;
    g_dirty = 1;
    pthread_mutex_unlock(&g_lock);
}

static void finish(int i, int ok, const char *why)
{
    const char *name = strrchr(g_item[i].path, '/');
    log_line("auto: %s %s%s%s", name ? name + 1 : g_item[i].path, ok ? "done" : "failed", why && why[0] ? ": " : "", why ? why : "");
    pthread_mutex_lock(&g_lock);
    if (ok) g_ok++;
    else {
        g_failed++;
        snprintf(g_last, sizeof(g_last), "%s", name ? name + 1 : g_item[i].path);
        snprintf(g_why, sizeof(g_why), "%s", why ? why : "");
    }
    g_item[i].state = A_FREE;
    g_dirty = 1;
    pthread_mutex_unlock(&g_lock);
}

/* Only the thread changes the state of an item that is there, so it reads them without the lock */
static int any(int state)
{
    for (int i = 0; i < MAX_ITEMS; i++)
        if (g_item[i].state == state) return 1;
    return 0;
}

static void extracted(int i)
{
    char out[FS_PATH_MAX] = "", err[192] = "";
    char (*pkgs)[FS_PATH_MAX] = calloc(EXHIST_PKGS, sizeof(*pkgs));
    int ok = 0, n = 0;
    /* One that needs a password leaves no record */
    int found = pkgs && exhist_last_pkgs(g_item[i].path, &ok, out, sizeof(out), pkgs, EXHIST_PKGS, &n, err, sizeof(err));
    for (int k = 0; found && ok && k < n; k++) add(pkgs[k], A_PACKAGE, 0);
    if (!found || !ok) finish(i, 0, err[0] ? err : "not extracted");
    else if (n > 0) set_state(i, A_FREE);  /* its packages are what counts */
    else finish(i, 1, "");
    free(pkgs);
}

/* Its bytes are the ones its author published */
static __attribute__((noinline)) int is_genuine(const item_t *t)
{
    unsigned char sum[32];
    char hex[65];
    size_t n;
    unsigned char *buf = malloc(256 * 1024);
    FILE *f = fopen(t->path, "rb");
    mbedtls_sha256_context h;
    mbedtls_sha256_init(&h);
    mbedtls_sha256_starts(&h, 0);
    while (f && buf && (n = fread(buf, 1, 256 * 1024, f)) > 0) mbedtls_sha256_update(&h, buf, n);
    int ok = f && buf && !ferror(f);
    mbedtls_sha256_finish(&h, sum);
    mbedtls_sha256_free(&h);
    if (f) fclose(f);
    free(buf);
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", sum[i]);
    return ok && !strcmp(hex, t->sha);
}

static void extract_one(void)
{
    char dir[FS_PATH_MAX], err[192] = "";
    int parts;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (g_item[i].state != A_ARCHIVE) continue;
        folder_of(g_item[i].path, dir, sizeof(dir));
        is_first_part(g_item[i].path, &parts);
        if (parts && dl_busy_path(dir)) continue;
        if (g_item[i].homebrew && !is_genuine(&g_item[i])) {
            finish(i, 0, "not_genuine");
            continue;
        }
        if (extract_start_managed(g_item[i].path, dir, "", !g_item[i].homebrew, g_item[i].homebrew || settings_arc_auto_delete(), 1, err, sizeof(err))) {
            set_state(i, A_EXTRACTING);
            return;
        }
        finish(i, 0, err);
    }
}

static int base_on_the_way(const char *title)
{
    for (int i = 0; i < MAX_ITEMS; i++)
        if ((g_item[i].state == A_PACKAGE || g_item[i].state == A_INSTALLING) && !strcmp(g_item[i].kind, "game") &&
            !strcmp(g_item[i].title, title)) return 1;
    return 0;
}

static __attribute__((noinline)) void look(int i)
{
    char err[192] = "";
    pkg_info_t *info = calloc(1, sizeof(*info));
    int ok = info && pkg_read(g_item[i].path, info, err, sizeof(err));
    pthread_mutex_lock(&g_lock);
    g_item[i].looked = 1;
    if (ok) {
        snprintf(g_item[i].title, sizeof(g_item[i].title), "%s", info->title_id);
        snprintf(g_item[i].kind, sizeof(g_item[i].kind), "%s", info->kind);
    }
    pthread_mutex_unlock(&g_lock);
    free(info);
    if (!ok) finish(i, 0, err);
}

static void install(void)
{
    char state[24], err[192];
    for (int i = 0; i < MAX_ITEMS; i++)
        if ((g_item[i].state == A_PACKAGE || g_item[i].state == A_INSTALLING) && !g_item[i].looked) {
            /* One installed before a restart may be gone already: its record tells how it went */
            if (g_item[i].state == A_INSTALLING) g_item[i].looked = 1;
            else look(i);
        }
    for (int i = 0; i < MAX_ITEMS; i++) {
        item_t *t = &g_item[i];
        err[0] = 0;
        if (t->state == A_INSTALLING) {
            if (!pkg_install_status(t->path, state, sizeof(state), err, sizeof(err))) finish(i, 0, "its installation is not known");
            else if (!strcmp(state, "done")) finish(i, 1, "");
            else if (strcmp(state, "waiting") && strcmp(state, "installing")) finish(i, 0, err[0] ? err : state);
            continue;
        }
        if (t->state != A_PACKAGE) continue;
        if (strcmp(t->kind, "game") && !pkg_is_title_installed(t->title, NULL, 0)) {
            /* An update or a DLC goes after its game */
            if (base_on_the_way(t->title) || any(A_ARCHIVE) || any(A_EXTRACTING) || dl_is_active() || tb_is_active()) continue;
            finish(i, 0, "no_game");
            continue;
        }
        if (strcmp(t->kind, "game") && base_on_the_way(t->title)) continue;
        int skipped = 0;
        if (!pkg_install_ex(t->path, settings_pkg_auto_delete(), 1, &skipped, err, sizeof(err))) finish(i, 0, err);
        else if (skipped) finish(i, 1, "already installed");
        else set_state(i, A_INSTALLING);
    }
}

int auto_is_active(void)
{
    return any(A_ARCHIVE) || any(A_EXTRACTING) || any(A_PACKAGE) || any(A_INSTALLING);
}

static void end_of_night(void)
{
    pthread_mutex_lock(&g_lock);
    int ok = g_ok, failed = g_failed;
    g_night = g_worked = g_quiet = 0;
    g_dirty = 1;
    pthread_mutex_unlock(&g_lock);
    log_line("auto: the night mode ended, %d done and %d failed", ok, failed);
    notify_ps5(ui_text(UI_NIGHT_DONE), ok, failed);
}

void auto_tick(void)
{
    if (!easysetup_is_active()) {
        for (int i = 0; i < MAX_ITEMS; i++)
            if (g_item[i].state == A_EXTRACTING && !fs_job_running()) extracted(i);
        if (!any(A_EXTRACTING) && !fs_job_running()) extract_one();
        install();
    }
    int busy = auto_is_active() || dl_is_active() || tb_is_active() || easysetup_is_active() || fs_job_running() || pkg_is_active();
    pthread_mutex_lock(&g_lock);
    if (busy) {
        g_quiet = 0;
        if (g_night) g_worked = 1;
    } else {
        g_quiet++;
    }
    int over = g_night && g_worked && g_quiet >= QUIET_ENDS, dirty = g_dirty;
    pthread_mutex_unlock(&g_lock);
    if (over) end_of_night();
    if (over || dirty) save();
}

void auto_set_night(int on)
{
    pthread_mutex_lock(&g_lock);
    if (on && !g_night) g_ok = g_failed = g_worked = g_quiet = 0;
    g_night = on ? 1 : 0;
    g_dirty = 1;
    pthread_mutex_unlock(&g_lock);
    log_line("auto: night mode %s", on ? "on" : "off");
}

void auto_json(jb_t *b)
{
    pthread_mutex_lock(&g_lock);
    int waiting = 0;
    for (int i = 0; i < MAX_ITEMS; i++) waiting += g_item[i].state != A_FREE && g_item[i].state != A_EXPECTED;
    jb_printf(b, "\"auto\":{\"night\":%s,\"waiting\":%d,\"installed\":%d,\"failed\":%d,\"last\":", g_night ? "true" : "false", waiting, g_ok, g_failed);
    if (g_last[0]) {
        jb_printf(b, "{\"name\":");
        jb_str(b, g_last);
        jb_printf(b, ",\"error\":");
        jb_str(b, g_why);
        jb_printf(b, "}}");
    } else {
        jb_printf(b, "null}");
    }
    pthread_mutex_unlock(&g_lock);
}

static void *worker(void *arg)
{
    (void)arg;
    while (g_running) {
        for (int i = 0; i < TICK_MS / 100 && g_running; i++) sleep_ms(100);
        if (g_running) auto_tick();
    }
    return NULL;
}

int auto_init(const char *state_dir)
{
    snprintf(g_file, sizeof(g_file), "%s/auto.json", state_dir);
    load();
    g_running = 1;
    if (!thread_start(&g_thread, worker, NULL, "auto")) g_running = 0;
    return g_running;
}

void auto_stop(void)
{
    if (!g_running) return;
    g_running = 0;
    pthread_join(g_thread, NULL);
    save();
}
