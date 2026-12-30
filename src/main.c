#include "alldebrid.h"
#include "auto.h"
#include "catch.h"
#include "cover.h"
#include "dl.h"
#include "easysetup.h"
#include "exhistory.h"
#include "fs.h"
#include "history.h"
#include "http.h"
#include "launcher.h"
#include "log.h"
#include "pair.h"
#include "pkg.h"
#include "platform.h"
#include "saved.h"
#include "settings.h"
#include "stream.h"
#include "torbox.h"
#include "torrent.h"
#include "realdebrid.h"
#include "ui_text.h"
#include "update.h"
#include "util.h"
#include "version.h"
#include "web.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define GAP_MS    3000
#define AWAKE_MS  25000

static char STATE_DIR[256], LOG_PATH[300], STOP_FLAG[300], PID_FILE[300];

static volatile sig_atomic_t g_running = 1;

static void on_signal(int sig)
{
    (void)sig;
    g_running = 0;
}

/* A copy already running is asked to stop with the flag file. If it is still there after 10 s, it
 * is ended by its pid, but only when that pid carries our own process name. */
static void replace_running_copy(void)
{
    int fd = open(STOP_FLAG, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) close(fd);
    int pfd = open(PID_FILE, O_RDONLY);
    if (pfd >= 0) {
        char buf[32];
        ssize_t r = read(pfd, buf, sizeof(buf) - 1);
        close(pfd);
        pid_t old = r > 0 ? (pid_t)atoi((buf[r] = 0, buf)) : 0;
        if (old > 1 && old != getpid() && kill(old, 0) == 0) {
            char mine[24] = "", theirs[24] = "";
            int named = platform_process_name(getpid(), mine, sizeof(mine)) && platform_process_name(old, theirs, sizeof(theirs));
            log_line("main: pid %d from the last run is alive (\"%s\", we are \"%s\")", (int)old, theirs, mine);
            if (named && strcmp(mine, theirs) == 0) {
                /* It saves its downloads before leaving: give it time */
                int t = 0;
                for (; t < 100 && kill(old, 0) == 0; t++) sleep_ms(100);
                if (kill(old, 0) == 0) {
                    log_line("main: the old copy did not stop in 10 s, ending it");
                    kill(old, SIGKILL);
                    sleep_ms(300);
                } else {
                    log_line("main: the old copy stopped after %d ms", t * 100);
                }
            } else {
                log_line("main: that pid is another process, left alone");
                sleep_ms(500);
            }
        }
    }
    unlink(STOP_FLAG);
    pfd = open(PID_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (pfd >= 0) {
        char buf[32];
        int n = snprintf(buf, sizeof(buf), "%d\n", (int)getpid());
        if (write(pfd, buf, (size_t)n) != n) log_line("main: pid file not written");
        close(pfd);
    }
}

/* /data/ps5dm on the console. A PC run (browser checks of the page) keeps everything in
 * $PS5DM_HOME, which is then its only drive. */
static void set_paths(void)
{
#ifdef __PROSPERO__
    snprintf(STATE_DIR, sizeof(STATE_DIR), "%s", platform_state_dir());
    mkdir("/data", 0755);
#else
    const char *home = getenv("PS5DM_HOME");
    static char root[256];
    snprintf(root, sizeof(root), "%s", home && home[0] ? home : "/tmp/questdrop-home");
    mkdir(root, 0755);
    const char *roots[] = { root };
    fs_set_roots(roots, 1);
    snprintf(STATE_DIR, sizeof(STATE_DIR), "%s/questdrop", root);
#endif
    mkdir(STATE_DIR, 0755);
    snprintf(LOG_PATH, sizeof(LOG_PATH), "%s/questdrop.txt", STATE_DIR);
    snprintf(STOP_FLAG, sizeof(STOP_FLAG), "%s/stop", STATE_DIR);
    snprintf(PID_FILE, sizeof(PID_FILE), "%s/questdrop.pid", STATE_DIR);
}

static void trim_log(void)
{
    struct stat st;
    if (stat(LOG_PATH, &st) == 0 && st.st_size > LOG_MAX_BYTES) {
        char old[320];
        snprintf(old, sizeof(old), "%s.old", LOG_PATH);
        rename(LOG_PATH, old);
    }
}

static void path_changed(const char *from, const char *to)
{
    history_path_changed(from, to);
    settings_path_changed(from, to);
    exhist_path_changed(from, to);
    pkg_path_changed(from, to);
    tor_path_changed(from, to);
}

/* What a download writes and what the PS5 is installing stay where they are */
/* An update waits while the console works */
/* The picture of the first package that came out of an archive of the TorBox account becomes the archive's own */
static void extraction_added(const exhist_t *e)
{
    char key[48], pkg[FS_PATH_MAX];
    size_t len = 0;
    if (e->npkg <= 0 || !history_cover_of(e->archive, key, sizeof(key))) return;
    int n = snprintf(pkg, sizeof(pkg), "%s/%s", e->out, e->pkg[0]);
    unsigned char *png = n > 0 && (size_t)n < sizeof(pkg) ? pkg_icon(pkg, &len) : NULL;
    if (png) cover_put(key, png, len);
    free(png);
}

static int console_busy(void)
{
    return dl_is_active() || fs_job_running() || pkg_is_active() || stream_is_active() || easysetup_is_active() || catch_is_active() || tb_is_active() || rd_is_active() || ad_is_active() || tor_is_active() || auto_is_active();
}

static int busy_path(const char *path)
{
    return dl_busy_path(path) || pkg_busy_path(path) || tor_busy_path(path);
}

/* A link of a page, just given by the user: the PS5's browser opens it */
static int open_page(int id)
{
    char err[192] = "";
    int ok = catch_start(id, PSDM_PORT, err, sizeof(err));
    if (!ok) log_line("main: the page of download %d was not opened: %s", id, err);
    return ok;
}

int main(void)
{
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);
    signal(SIGPIPE, SIG_IGN);

    set_paths();
    trim_log();
    log_init(LOG_PATH);
    log_thread_name("main");
    log_catch_crashes(ui_text(UI_CRASH));

    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    log_line("==================================================");
    log_line("%s %s (build %d), %04d-%02d-%02d %02d:%02d", PSDM_NAME, PSDM_VERSION, PSDM_BUILD, tm.tm_year + 1900,
             tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min);
    if (upd_handoff(STATE_DIR)) {
        log_close();
        return 0;
    }

    char ip[INET_ADDRSTRLEN];
    int have_ip = local_ipv4(ip, sizeof(ip));
    if (have_ip) notify_ps5(ui_text(UI_RUNNING_IP), PSDM_VERSION, ip, PSDM_PORT);
    else notify_ps5(ui_text(UI_RUNNING), PSDM_VERSION);
    log_line("main: address %s, page port %d, language %s", have_ip ? ip : "(none)", PSDM_PORT, ui_lang_code());

    log_step("replacing a running copy");
    replace_running_copy();
    log_step("raising rights");
    platform_elevate_rights();
#ifdef __PROSPERO__
    mkdir("/data/homebrew", 0777);
#endif
    log_step("starting HTTP");
    if (!http_init()) log_line("main: the HTTP library did not start: downloads will fail");
    log_step("starting downloads");
    fs_set_busy_check(busy_path);
    fs_set_changed(path_changed);
    fs_set_let_go(tor_let_go, tor_let_go_end);
    pkg_set_changed(path_changed);
    pkg_set_skip(tor_unfinished_path);
    settings_init(STATE_DIR);
    history_init(STATE_DIR);
    saved_init(STATE_DIR);
    exhist_init(STATE_DIR);
    history_set_done(auto_file_done);
    exhist_set_added(extraction_added);
    dl_set_page_opener(open_page);
    if (!dl_init(STATE_DIR)) log_line("main: the download queue did not start");
    if (!pkg_init(STATE_DIR)) log_line("main: the package installer did not start");
    if (!tb_init(STATE_DIR)) log_line("main: TorBox did not start");
    if (!cover_init(STATE_DIR)) log_line("main: the pictures of the TorBox packages will not show");
    if (!rd_init(STATE_DIR)) log_line("main: Real-Debrid did not start");
    if (!ad_init(STATE_DIR)) log_line("main: AllDebrid did not start");
    if (!tor_init(STATE_DIR, dl_speed)) log_line("main: native torrents did not start");
    int keep_days = settings_history_days();
    if (keep_days > 0) {
        history_prune(keep_days);
        exhist_prune(keep_days);
        pkg_prune(keep_days);
    }
    if (!stream_init(PSDM_STREAM_PORT, STATE_DIR)) log_line("main: direct streaming proxy did not start");
    if (!easysetup_init(STATE_DIR)) log_line("main: Easy Setup did not start");
    if (!auto_init(STATE_DIR)) log_line("main: the night mode did not start");
    log_step("starting the page");
    pair_init(STATE_DIR);
    if (!web_init(PSDM_PORT, LOG_PATH)) log_line("main: the page did not start");
    if (pair_pin()[0]) notify_ps5_private(ui_text(UI_PIN), pair_pin());
    upd_init(STATE_DIR, console_busy);
    log_step("installing the tile");
    launcher_install(PSDM_PORT);
    log_step("running");
    log_line("main: started");

    long long last = now_ms(), awake = 0, last_prune = now_ms();
    int replaced = 0;
    while (g_running && !web_exit_requested()) {
        if (access(STOP_FLAG, F_OK) == 0) {
            unlink(STOP_FLAG);
            log_line("main: asked to stop by a newer copy");
            replaced = 1;
            break;
        }
        sleep_ms(250);
        long long now = now_ms();
        /* A loop that ticks every 250 ms going silent for seconds means the console slept */
        if (now - last > GAP_MS) {
            log_line("main: the loop stood still for %lld ms (rest mode?)", now - last);
            tor_woke();
        }
        last = now;
        if (now - last_prune >= 3600000LL) {
            last_prune = now;
            int pd = settings_history_days();
            if (pd > 0) {
                history_prune(pd);
                exhist_prune(pd);
                pkg_prune(pd);
            }
        }
        dl_set_reserved(tor_is_active() ? settings_limit() / 10 : 0);
        if (now - awake >= AWAKE_MS && (console_busy() || tor_wants_awake())) {
            awake = now;
            platform_keep_awake();
        }
    }

    log_step("stopping");
    log_line("main: shutting down");
    upd_stop();
    catch_stop();
    auto_stop();
    easysetup_stop();
    stream_stop();
    tor_stop();
    cover_stop();
    tb_stop();
    rd_stop();
    ad_stop();
    dl_stop();
    fs_stop();
    pkg_stop();
    web_cleanup();
    unlink(PID_FILE);
    /* A copy replaced by a newer one says nothing: its "stopped" came after the new copy's "running",
     * and read as the new one stopping (PS5, 10 Dec) */
    if (!replaced) notify_ps5("%s", ui_text(UI_STOPPED));
    log_line("main: stopped%s", replaced ? " for the newer copy" : "");
    log_close();
    return 0;
}
