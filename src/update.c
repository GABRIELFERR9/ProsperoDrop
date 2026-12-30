#include "update.h"
#include "http.h"
#include "log.h"
#include "settings.h"
#include "ui_text.h"
#include "util.h"
#include "version.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include <mbedtls/sha256.h>

#define RELEASE_API   "https://api.github.com/repos/GABRIELFERR9/ProsperoDrop/releases/latest"
#define RELEASES_API  "https://api.github.com/repos/GABRIELFERR9/ProsperoDrop/releases?per_page=10"
#define ASSET_PREFIX  "QuestDrop"
#define ASSET_SUFFIX  ".elf"
#define ASSET_NAME    "QuestDrop.elf"
#define VERSION_FILE  "version.txt"
#define ELFLDR_PORT   9021
#define ANSWER_MAX    (512 * 1024)
#define NOTES_MAX     2048
#define ELF_MIN       (100 * 1024)
#define ELF_MAX       (64 * 1024 * 1024)
#define FIRST_CHECK_S 10
#define CHECK_EVERY_S (6 * 3600)
#define CHECK_BETA_S  (5 * 60)
#define MARK_PREFIX   "questdrop-version:"

/* In the binary so that a later update can tell this copy's version from its file */
static const char MARK[] = MARK_PREFIX PSDM_VERSION;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_thread;
static int g_started, g_stop, g_install_now, g_check_now;
static int (*g_busy)(void);
static char g_dir[300];
static char g_latest[64], g_url[HTTP_URL_MAX], g_sha[65], g_notes[NOTES_MAX], g_state[16] = "idle", g_error[192];
static int g_prerelease;
static long long g_loaded, g_total = -1;

/* ---------------------------------------------------------------- versions and answers */

static const char *skip_v(const char *s)
{
    return (s[0] == 'v' || s[0] == 'V') ? s + 1 : s;
}

int upd_version_cmp(const char *a, const char *b)
{
    a = skip_v(a);
    b = skip_v(b);
    for (int i = 0; i < 3; i++) {
        long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
        if (x != y) return x < y ? -1 : 1;
        if (*a == '.') a++;
        if (*b == '.') b++;
    }
    return 0;
}

static int pre_rank(const char *suf)
{
    if (!suf || !suf[0]) return 4;
    if (!strncasecmp(suf, "rc", 2)) return 3;
    if (!strncasecmp(suf, "beta", 4)) return 2;
    if (!strncasecmp(suf, "alpha", 5)) return 0;
    return 1;
}

static int pre_num(const char *suf)
{
    while (*suf && !isdigit((unsigned char)*suf)) suf++;
    return *suf ? (int)strtol(suf, NULL, 10) : 0;
}

static int release_version_cmp(const char *a, const char *b)
{
    int c = upd_version_cmp(a, b);
    if (c != 0) return c;
    const char *pa = strchr(skip_v(a), '-');
    const char *pb = strchr(skip_v(b), '-');
    pa = pa ? pa + 1 : "";
    pb = pb ? pb + 1 : "";
    int ra = pre_rank(pa), rb = pre_rank(pb);
    if (ra != rb) return ra < rb ? -1 : 1;
    if (ra == 4) return 0;
    int na = pre_num(pa), nb = pre_num(pb);
    if (na != nb) return na < nb ? -1 : 1;
    return strcasecmp(pa, pb);
}

static int is_release_asset(const char *name)
{
    size_t n = strlen(name), pn = strlen(ASSET_PREFIX), sn = strlen(ASSET_SUFFIX);
    return n >= pn + sn && !strncmp(name, ASSET_PREFIX, pn) && !strcmp(name + n - sn, ASSET_SUFFIX);
}

int upd_parse_release(const char *json, char *tag, size_t tn, char *url, size_t un, char *sha, size_t sn, char *err, size_t errn)
{
    char name[128], digest[96];
    const char *p, *item;
    if (!json_str(json, "tag_name", tag, tn) || !tag[0]) {
        snprintf(err, errn, "the answer has no release");
        return 0;
    }
    for (p = json_get(json, "assets"); p && (p = json_next(p, &item)) != NULL;) {
        if (!json_str(item, "name", name, sizeof(name)) || !is_release_asset(name)) continue;
        if (!json_str(item, "browser_download_url", url, un) || strncmp(url, "https://", 8) != 0) break;
        if (!json_str(item, "digest", digest, sizeof(digest)) || strncmp(digest, "sha256:", 7) != 0 || strlen(digest + 7) != 64 || sn < 65) {
            snprintf(err, errn, "the release gives no SHA-256 for %s", name);
            return 0;
        }
        for (int i = 0; i < 64; i++) sha[i] = (char)tolower((unsigned char)digest[7 + i]);
        sha[64] = 0;
        return 1;
    }
    snprintf(err, errn, "the release has no %s", ASSET_NAME);
    return 0;
}

static void hex(const unsigned char *in, size_t n, char *out)
{
    static const char d[] = "0123456789abcdef";
    for (size_t i = 0; i < n; i++) {
        out[2 * i] = d[in[i] >> 4];
        out[2 * i + 1] = d[in[i] & 15];
    }
    out[2 * n] = 0;
}

int upd_file_ok(const char *path, const char *sha, char *err, size_t errn)
{
    static unsigned char buf[16384];
    unsigned char sum[32];
    char got[65];
    struct stat st;
    if (stat(path, &st) != 0 || st.st_size < ELF_MIN || st.st_size > ELF_MAX) {
        snprintf(err, errn, "the file has the wrong size");
        return 0;
    }
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(err, errn, "the file cannot be read");
        return 0;
    }
    mbedtls_sha256_context h;
    mbedtls_sha256_init(&h);
    mbedtls_sha256_starts(&h, 0);
    size_t n, total = 0;
    int elf = 0;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        if (!total) elf = n >= 4 && !memcmp(buf, "\x7f" "ELF", 4);
        mbedtls_sha256_update(&h, buf, n);
        total += n;
    }
    fclose(f);
    mbedtls_sha256_finish(&h, sum);
    mbedtls_sha256_free(&h);
    hex(sum, sizeof(sum), got);
    if (!elf) {
        snprintf(err, errn, "the file is not an ELF");
        return 0;
    }
    if (strcmp(got, sha) != 0) {
        snprintf(err, errn, "the file's SHA-256 does not match the release");
        return 0;
    }
    return 1;
}

/* ---------------------------------------------------------------- the user's own copies */

static const unsigned char *find(const unsigned char *h, size_t hn, const char *needle)
{
    size_t nn = strlen(needle);
    for (size_t i = 0; nn && i + nn <= hn; i++)
        if (h[i] == (unsigned char)needle[0] && !memcmp(h + i, needle, nn)) return h + i;
    return NULL;
}

/* 1 when path is a copy of PS5 Download Manager, with its version in out: every build answers "ps5dm-ok"
 * to /ping and carries its name. Builds after 1.3.0 also carry MARK; out is "" for the ones before it. */
static int copy_version(const char *path, char *out, size_t outn)
{
    enum { CHUNK = 65536, OVER = 128 };
    struct stat st;
    out[0] = 0;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < ELF_MIN || st.st_size > ELF_MAX) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    unsigned char *buf = malloc(CHUNK);
    if (!buf) {
        fclose(f);
        return 0;
    }
    size_t pn = strlen(MARK_PREFIX), have = fread(buf, 1, CHUNK, f);
    int has_sig = 0, has_name = 0, eof = have < CHUNK;
    if (have >= 4 && !memcmp(buf, "\x7f" "ELF", 4)) {
        for (;;) {
            if (!has_sig && find(buf, have, "questdrop-ok")) has_sig = 1;
            if (!has_name && find(buf, have, PSDM_NAME)) has_name = 1;
            if (!out[0]) {
                /* The prefix is also in the binary on its own, for this search: the mark is the one with a version.
                 * Wait for the next chunk if a match starts too close to the end, so the version is not cut in half. */
                const unsigned char *m = find(buf, have, MARK_PREFIX);
                while (m && !(m + pn < buf + have && isdigit(m[pn])))
                    m = find(m + 1, (size_t)(buf + have - m - 1), MARK_PREFIX);
                if (m && (eof || m + pn + outn <= buf + have)) {
                    size_t i = 0;
                    for (m += pn; i < outn - 1 && m + i < buf + have && (isalnum(m[i]) || m[i] == '.' || m[i] == '-'); i++)
                        out[i] = (char)m[i];
                    out[i] = 0;
                }
            }
            if ((has_sig && has_name && out[0]) || eof) break;
            size_t keep = have > OVER ? OVER : have;
            memmove(buf, buf + have - keep, keep);
            size_t r = fread(buf + keep, 1, CHUNK - keep, f);
            have = keep + r;
            eof = r < CHUNK - keep;
        }
    }
    fclose(f);
    free(buf);
    if (!(has_sig && has_name)) out[0] = 0;
    return has_sig && has_name;
}

/* Sends the ELF to the loader's elfldr, which starts it; the new copy then stops this one */
static int launch_to(const char *path, int port, char *err, size_t errn)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    struct timeval tv = { .tv_sec = 10 };
    struct sockaddr_in a;
    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s < 0 || setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) != 0 ||
        connect(s, (struct sockaddr *)&a, sizeof(a)) != 0) {
        snprintf(err, errn, "no loader answers on port %d (%s)", port, strerror(errno));
        if (s >= 0) close(s);
        return 0;
    }
    FILE *f = fopen(path, "rb");
    unsigned char *buf = f ? malloc(16384) : NULL;
    size_t n;
    int ok = buf != NULL;
    while (ok && (n = fread(buf, 1, 16384, f)) > 0) {
        for (size_t off = 0; ok && off < n;) {
            ssize_t w = send(s, buf + off, n - off, 0);
            if (w <= 0) ok = 0;
            else off += (size_t)w;
        }
    }
    free(buf);
    if (f) fclose(f);
    close(s);
    if (!ok) snprintf(err, errn, "the loader did not take the file");
    return ok;
}

/* At startup: if a newer copy of PS5 Download Manager is already waiting in update_dir (from a
 * previous update), hand over to it through elfldr so starting an older copy from USB, Payload
 * Manager, ProsperoMgr or anywhere else still runs the updated version, even offline. */
int upd_handoff_to(const char *update_dir, int port)
{
    char elf[400], vpath[400], ver[64] = "", err[192] = "";
    snprintf(elf, sizeof(elf), "%s/%s", update_dir, ASSET_NAME);
    snprintf(vpath, sizeof(vpath), "%s/%s", update_dir, VERSION_FILE);
    if (!copy_version(elf, ver, sizeof(ver))) return 0;
    if (!ver[0]) {
        /* Builds up to 1.3.0 carry no embedded version mark: fall back to version.txt saved at download */
        FILE *f = fopen(vpath, "rb");
        if (f) {
            size_t n = fread(ver, 1, sizeof(ver) - 1, f);
            fclose(f);
            ver[n] = 0;
            ver[strcspn(ver, "\r\n")] = 0;
        }
    }
    if (!ver[0]) return 0;
    int cmp = release_version_cmp(ver, PSDM_VERSION);
    if (cmp < 0) {
        /* A newer copy was started by hand: drop the stale staged update */
        unlink(elf);
        unlink(vpath);
        return 0;
    }
    if (cmp == 0) return 0;
    log_line("update: newer copy %s waiting in %s, handing over", ver, elf);
    if (!launch_to(elf, port, err, sizeof(err))) {
        log_line("update: hand-over failed (%s), staying on %s", err, PSDM_VERSION);
        return 0;
    }
    return 1;
}

int upd_handoff(const char *state_dir)
{
#ifdef __PROSPERO__
    char dir[320];
    snprintf(dir, sizeof(dir), "%s/update", state_dir);
    return upd_handoff_to(dir, ELFLDR_PORT);
#else
    (void)state_dir;
    return 0;
#endif
}

/* ---------------------------------------------------------------- state */

static void set_state(const char *state, const char *error)
{
    pthread_mutex_lock(&g_lock);
    snprintf(g_state, sizeof(g_state), "%s", state);
    snprintf(g_error, sizeof(g_error), "%s", error ? error : "");
    pthread_mutex_unlock(&g_lock);
}

static int newer_locked(void)
{
    return g_latest[0] && release_version_cmp(g_latest, PSDM_VERSION) > 0;
}

void upd_json(jb_t *b)
{
    pthread_mutex_lock(&g_lock);
    jb_printf(b, "\"update\":{\"current\":");
    jb_str(b, PSDM_VERSION);
    jb_printf(b, ",\"latest\":");
    jb_str(b, g_latest);
    jb_printf(b, ",\"available\":%s,\"prerelease\":%s,\"state\":\"%s\",\"error\":",
              newer_locked() ? "true" : "false", g_prerelease ? "true" : "false", g_state);
    jb_str(b, g_error);
    jb_printf(b, ",\"loaded\":%lld,\"total\":%lld,\"notes\":", g_loaded, g_total);
    jb_str(b, g_notes);
    jb_printf(b, "}");
    pthread_mutex_unlock(&g_lock);
}

/* ---------------------------------------------------------------- the work */

static void check(void)
{
    static char url[HTTP_URL_MAX], notes[NOTES_MAX];
    char *answer = malloc(ANSWER_MAX), err[192] = "", tag[64], sha[65];
    int status = 0, want_beta = settings_beta_updates(), best_pre = 0;
    if (!answer) return;
    set_state("checking", NULL);
    const char *api_url = want_beta ? RELEASES_API : RELEASE_API;
    if (!http_call("GET", api_url, 0, NULL, NULL, NULL, 0, answer, ANSWER_MAX, &status, err, sizeof(err))) {
        log_line("update: GitHub did not answer (%s)", err);
        set_state("idle", NULL);
    } else if (status != 200) {
        log_line("update: GitHub answered HTTP %d", status);
        set_state("idle", NULL);
    } else if (!want_beta) {
        if (!upd_parse_release(answer, tag, sizeof(tag), url, sizeof(url), sha, sizeof(sha), err, sizeof(err))) {
            log_line("update: %s", err);
            set_state("idle", NULL);
        } else {
            if (!json_str(answer, "body", notes, sizeof(notes))) notes[0] = 0;
            pthread_mutex_lock(&g_lock);
            int changed = strcmp(g_latest, skip_v(tag)) != 0 || g_prerelease != 0;
            snprintf(g_latest, sizeof(g_latest), "%s", skip_v(tag));
            snprintf(g_url, sizeof(g_url), "%s", url);
            snprintf(g_sha, sizeof(g_sha), "%s", sha);
            snprintf(g_notes, sizeof(g_notes), "%s", notes);
            g_prerelease = 0;
            int newer = newer_locked();
            snprintf(g_state, sizeof(g_state), "idle");
            g_error[0] = 0;
            pthread_mutex_unlock(&g_lock);
            if (changed) log_line("update: latest release %s, this is %s%s", skip_v(tag), PSDM_VERSION, newer ? ": newer one found" : "");
        }
    } else {
        static char best_url[HTTP_URL_MAX], best_notes[NOTES_MAX];
        char best_tag[64] = "", best_sha[65] = "";
        const char *p = strchr(answer, '['), *item = NULL;
        while (p && (p = json_next(p, &item)) != NULL) {
            if (*item != '{' || json_bool(item, "draft", 0)) continue;
            char it_tag[64] = "", it_sha[65] = "", it_err[192] = "";
            if (!upd_parse_release(item, it_tag, sizeof(it_tag), url, sizeof(url), it_sha, sizeof(it_sha), it_err, sizeof(it_err)))
                continue;
            if (!best_tag[0] || release_version_cmp(it_tag, best_tag) > 0) {
                snprintf(best_tag, sizeof(best_tag), "%s", it_tag);
                snprintf(best_url, sizeof(best_url), "%s", url);
                snprintf(best_sha, sizeof(best_sha), "%s", it_sha);
                best_pre = json_bool(item, "prerelease", 0);
                if (!json_str(item, "body", best_notes, sizeof(best_notes))) best_notes[0] = 0;
            }
        }
        if (!best_tag[0]) {
            log_line("update: no valid release found in beta feed");
            set_state("idle", NULL);
        } else {
            pthread_mutex_lock(&g_lock);
            int changed = strcmp(g_latest, skip_v(best_tag)) != 0 || g_prerelease != best_pre;
            snprintf(g_latest, sizeof(g_latest), "%s", skip_v(best_tag));
            snprintf(g_url, sizeof(g_url), "%s", best_url);
            snprintf(g_sha, sizeof(g_sha), "%s", best_sha);
            snprintf(g_notes, sizeof(g_notes), "%s", best_notes);
            g_prerelease = best_pre;
            int newer = newer_locked();
            snprintf(g_state, sizeof(g_state), "idle");
            g_error[0] = 0;
            pthread_mutex_unlock(&g_lock);
            if (changed) log_line("update: best %s release %s, this is %s%s", best_pre ? "beta" : "stable", skip_v(best_tag), PSDM_VERSION, newer ? ": newer one found" : "");
        }
    }
    free(answer);
}

static void install(void)
{
    static char url[HTTP_URL_MAX], buf[16384];
    char sha[65], version[64], part[400], elf[400], vpath[400], err[192] = "", where[300];
    pthread_mutex_lock(&g_lock);
    snprintf(url, sizeof(url), "%s", g_url);
    snprintf(sha, sizeof(sha), "%s", g_sha);
    snprintf(version, sizeof(version), "%s", g_latest);
    g_loaded = 0;
    g_total = -1;
    snprintf(g_state, sizeof(g_state), "downloading");
    g_error[0] = 0;
    pthread_mutex_unlock(&g_lock);
    mkdir(g_dir, 0777);
    snprintf(part, sizeof(part), "%s/%s.part", g_dir, ASSET_NAME);
    snprintf(elf, sizeof(elf), "%s/%s", g_dir, ASSET_NAME);
    http_url_for_log(url, where, sizeof(where));
    log_line("update: downloading %s from %s", version, where);

    /* The file's certificate is not checked: the PS5 does not verify with the embedded roots, and its own
     * list failed release-assets.githubusercontent.com (PS5, 10 Dec). The SHA-256 it must match came from
     * api.github.com, which is checked, so a changed file is still refused (maintainer, 10 Dec). */
    http_info_t info;
    http_conn_t *c = http_get(url, -1, -1, 1, NULL, NULL, &info, NULL, 0);
    FILE *f = c ? fopen(part, "wb") : NULL;
    int ok = f != NULL;
    if (!c) snprintf(err, sizeof(err), "download failed: %s", info.error[0] ? info.error : "no answer");
    else if (!f) snprintf(err, sizeof(err), "cannot write %s", part);
    if (c) {
        pthread_mutex_lock(&g_lock);
        g_total = info.length;
        pthread_mutex_unlock(&g_lock);
    }
    int n;
    long long got = 0;
    while (ok && (n = http_read(c, buf, sizeof(buf))) > 0) {
        got += n;
        if (got > ELF_MAX || fwrite(buf, 1, (size_t)n, f) != (size_t)n) ok = 0;
        pthread_mutex_lock(&g_lock);
        g_loaded = got;
        pthread_mutex_unlock(&g_lock);
    }
    if (ok && n < 0) ok = 0;
    if (f && fclose(f) != 0) ok = 0;
    if (c) http_close(c);
    if (c && f && !ok && !err[0]) snprintf(err, sizeof(err), "the download stopped");
    if (ok && (!upd_file_ok(part, sha, err, sizeof(err)) || rename(part, elf) != 0)) {
        if (!err[0]) snprintf(err, sizeof(err), "cannot keep the file");
        ok = 0;
    }
    if (!ok) {
        unlink(part);
        log_line("update: %s not installed: %s", version, err);
        set_state("error", err);
        return;
    }

    snprintf(vpath, sizeof(vpath), "%s/%s", g_dir, VERSION_FILE);
    FILE *vf = fopen(vpath, "wb");
    if (vf) {
        fprintf(vf, "%s\n", version);
        fclose(vf);
    }

    log_line("update: %s checked (SHA-256 matches), starting", version);
    set_state("launching", NULL);
    notify_ps5(ui_text(UI_UPDATING), version);
    if (!launch_to(elf, ELFLDR_PORT, err, sizeof(err))) {
        log_line("update: %s; it waits in %s", err, elf);
        set_state("manual", err);
        notify_ps5(ui_text(UI_UPDATE_MANUAL), version);
    }
    /* On success the new copy stops this one within seconds */
}

/* Only the user starts an update, from the page (maintainer, 10 Dec) */
static void *loop(void *arg)
{
    (void)arg;
    long long next_check = now_ms() + FIRST_CHECK_S * 1000LL;
    while (!__atomic_load_n(&g_stop, __ATOMIC_RELAXED)) {
        sleep_ms(1000);
        long long now = now_ms();
        int manual = __atomic_exchange_n(&g_check_now, 0, __ATOMIC_RELAXED);
        long long interval = settings_beta_updates() ? CHECK_BETA_S : CHECK_EVERY_S;
        if (manual || (now >= next_check && settings_auto_update_check())) {
            next_check = now + interval * 1000LL;
            check();
        } else if (now >= next_check) {
            next_check = now + interval * 1000LL;
            log_line("update: automatic check skipped (disabled in settings)");
        }
        if (__atomic_exchange_n(&g_install_now, 0, __ATOMIC_RELAXED)) install();
    }
    return NULL;
}

void upd_init(const char *state_dir, int (*busy)(void))
{
    g_busy = busy;
    snprintf(g_dir, sizeof(g_dir), "%s/update", state_dir);
    mkdir(g_dir, 0777);
    log_line("update: this is %s", MARK + strlen(MARK_PREFIX));
#ifdef __PROSPERO__
    g_started = thread_start(&g_thread, loop, NULL, "update");
#else
    /* The host build has no HTTPS: GitHub is not asked */
    (void)loop;
#endif
}

void upd_stop(void)
{
    __atomic_store_n(&g_stop, 1, __ATOMIC_RELAXED);
    if (g_started) pthread_join(g_thread, NULL);
    g_started = 0;
}

int upd_start(char *err, size_t errn)
{
    pthread_mutex_lock(&g_lock);
    int newer = newer_locked(), busy = !strcmp(g_state, "downloading") || !strcmp(g_state, "launching");
    pthread_mutex_unlock(&g_lock);
    if (!g_started) {
        snprintf(err, errn, "updates work on the PS5 only");
        return 0;
    }
    if (!newer || busy) {
        snprintf(err, errn, busy ? "an update is already running" : "this is the newest version");
        return 0;
    }
    if (g_busy && g_busy()) {
        snprintf(err, errn, "busy");
        log_line("update: refused, the console is working");
        return 0;
    }
    __atomic_store_n(&g_install_now, 1, __ATOMIC_RELAXED);
    return 1;
}

int upd_check_now(char *err, size_t errn)
{
    if (!g_started) {
        snprintf(err, errn, "updates work on the PS5 only");
        return 0;
    }
    pthread_mutex_lock(&g_lock);
    int busy = !strcmp(g_state, "checking") || !strcmp(g_state, "downloading") || !strcmp(g_state, "launching");
    if (!busy) {
        snprintf(g_state, sizeof(g_state), "checking");
        g_error[0] = 0;
    }
    pthread_mutex_unlock(&g_lock);
    if (busy) {
        snprintf(err, errn, "an update is already running");
        return 0;
    }
    __atomic_store_n(&g_check_now, 1, __ATOMIC_RELAXED);
    return 1;
}
