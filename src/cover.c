/* The pictures of packages that are still in the TorBox account. A package carries its own icon0.png, so only its
 * header and that picture are read, with a few ranges. The page's server answers one request at a time: the reading
 * happens in a thread of its own, and the page asks again until the picture is here. */
#include "cover.h"
#include "http.h"
#include "log.h"
#include "torbox.h"
#include "util.h"

#include <dirent.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define MAX_COVERS  256
#define KEY_MAX     48
#define ICON_MAX    (4 * 1024 * 1024)
#define ENTRIES_MAX 2048
#define ART_MAX     (16 * 1024 * 1024)
#define KEEP_S      (30 * 86400LL)
#define KEEP_ART_S  (7 * 86400LL)  /* a background weighs as much as a hundred covers */
#define ART         "-art"         /* ends the key of a background */

enum { C_FREE, C_WAITING, C_NONE };

typedef struct {
    char key[KEY_MAX];
    int state;
    unsigned order;
} cover_t;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static cover_t g_cover[MAX_COVERS];
static unsigned g_order;
static char g_dir[256];
static pthread_t g_thread;
static volatile int g_running;

static uint32_t be32(const unsigned char *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint32_t le32(const unsigned char *p)
{
    return ((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
}

static int is_art(const char *key)
{
    size_t n = strlen(key), m = strlen(ART);
    return n > m && !strcmp(key + n - m, ART);
}

/* icon0.png, or the background: pic0.png in a PS5 package, pic1.png in a PS4 one */
static int is_wanted(uint32_t id, int art)
{
    return art ? id == 0x1220 || id == 0x1006 : id == 0x1200;
}

/* Only what tb_item_key writes, so that a key can be a file name */
static int key_ok(const char *key)
{
    size_t n = strlen(key);
    return n > 0 && n < KEY_MAX && strspn(key, "abcdefghijklmnopqrstuvwxyz0123456789-") == n;
}

static void file_of(const char *key, char *out, size_t n)
{
    snprintf(out, n, "%s/%s.png", g_dir, key);
}

/* Exactly want bytes from start on. The answer must be the range asked for, not the whole file */
static int read_range(http_sess_t *s, const char *url, long long start, void *buf, size_t want)
{
    http_info_t *info = calloc(1, sizeof(*info));
    if (!info) return 0;
    http_conn_t *c = http_get_reuse(s, url, start, start + (long long)want - 1, 1, NULL, url, info, NULL, 0);
    size_t got = 0;
    if (c && info->status == 206) {
        while (got < want && g_running) {
            int r = http_read(c, (unsigned char *)buf + got, want - got);
            if (r <= 0) break;
            got += (size_t)r;
        }
    }
    if (c) http_close_reuse(c, got == want);
    free(info);
    return got == want;
}

/* The picture of the package at url, malloc'd, or NULL with *read telling whether the package itself was understood */
static unsigned char *read_icon(const char *url, int art, size_t *len, int *read)
{
    unsigned char h[0x100], *table = NULL, *png = NULL;
    http_sess_t *s = http_sess_new();
    long long cnt = 0;
    *read = 0;
    if (!read_range(s, url, 0, h, sizeof(h))) goto out;
    if (memcmp(h, "\x7f" "CNT", 4)) {
        /* The PS5's wrapper says where the package's own header is */
        size_t at = !memcmp(h, "\x7f" "FIH", 4) ? 0x58 : !memcmp(h, "\x7f" "LIH", 4) ? 0x30 : 0;
        *read = 1;
        if (!at) goto out;
        cnt = (long long)(((uint64_t)le32(h + at + 4) << 32) | le32(h + at));
        if (cnt <= 0) goto out;
        *read = 0;
        if (!read_range(s, url, cnt, h, sizeof(h))) goto out;
        *read = 1;
        if (memcmp(h, "\x7f" "CNT", 4)) goto out;
    }
    *read = 1;
    uint32_t count = be32(h + 0x10), at = be32(h + 0x18);
    if (count == 0 || count > ENTRIES_MAX) goto out;
    table = malloc((size_t)count * 32);
    *read = 0;
    if (!table || !read_range(s, url, cnt + at, table, (size_t)count * 32)) goto out;
    *read = 1;
    for (uint32_t i = 0; i < count; i++) {
        const unsigned char *e = table + (size_t)i * 32;
        uint32_t size = be32(e + 20);
        if (!is_wanted(be32(e), art) || size <= 8 || size > (art ? ART_MAX : ICON_MAX)) continue;
        png = malloc(size);
        *read = 0;
        if (!png || !read_range(s, url, cnt + be32(e + 16), png, size)) {
            free(png);
            png = NULL;
            break;
        }
        *read = 1;
        if (memcmp(png, "\x89PNG\r\n\x1a\n", 8)) {
            free(png);
            png = NULL;
            break;
        }
        *len = size;
        break;
    }
out:
    free(table);
    http_sess_free(s);
    return png;
}

static int save(const char *key, const unsigned char *png, size_t len)
{
    char path[320], tmp[330];
    file_of(key, path, sizeof(path));
    snprintf(tmp, sizeof(tmp), "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    int ok = f && fwrite(png, 1, len, f) == len;
    if (f && fclose(f) != 0) ok = 0;
    if (ok && rename(tmp, path) == 0) return 1;
    unlink(tmp);
    return 0;
}

static int fetch(const char *key)
{
    char err[192] = "";
    char item[KEY_MAX];
    int art = is_art(key);
    snprintf(item, sizeof(item), "%.*s", (int)(strlen(key) - (art ? strlen(ART) : 0)), key);
    char *url = malloc(HTTP_URL_MAX), *link = malloc(HTTP_URL_MAX);
    unsigned char *png = NULL;
    size_t len = 0;
    int read = 0, ok = 0;
    if (url && link && tb_item_url(item, url, HTTP_URL_MAX) && tb_file_link(url, link, HTTP_URL_MAX, err, sizeof(err)) == 1)
        png = read_icon(link, art, &len, &read);
    if (png) ok = save(key, png, len);
    log_line("cover: %s %s%s%s", key, ok ? "read" : png ? "not written" : read ? "has no picture" : "not read", err[0] ? ": " : "", err);
    free(png);
    if (link) memset(link, 0, HTTP_URL_MAX);  /* it carries a token */
    free(link);
    free(url);
    return ok;
}

static void *worker(void *arg)
{
    (void)arg;
    while (g_running) {
        char key[KEY_MAX] = "";
        pthread_mutex_lock(&g_lock);
        cover_t *next = NULL;
        for (int i = 0; i < MAX_COVERS; i++)
            if (g_cover[i].state == C_WAITING && (!next || g_cover[i].order < next->order)) next = &g_cover[i];
        if (next) snprintf(key, sizeof(key), "%s", next->key);
        pthread_mutex_unlock(&g_lock);
        if (!key[0]) {
            sleep_ms(200);
            continue;
        }
        int ok = fetch(key);
        pthread_mutex_lock(&g_lock);
        for (int i = 0; i < MAX_COVERS; i++)
            if (g_cover[i].state == C_WAITING && !strcmp(g_cover[i].key, key)) g_cover[i].state = ok ? C_FREE : C_NONE;
        pthread_mutex_unlock(&g_lock);
    }
    return NULL;
}

static void drop_old(void)
{
    char path[600];
    struct stat st;
    long long now = (long long)time(NULL);
    DIR *d = opendir(g_dir);
    if (!d) return;
    for (struct dirent *e; (e = readdir(d)) != NULL;) {
        if (e->d_name[0] == '.') continue;
        snprintf(path, sizeof(path), "%s/%s", g_dir, e->d_name);
        if (stat(path, &st) == 0 && S_ISREG(st.st_mode) && now - (long long)st.st_mtime > (strstr(e->d_name, ART ".") ? KEEP_ART_S : KEEP_S)) unlink(path);
    }
    closedir(d);
}

int cover_init(const char *state_dir)
{
    snprintf(g_dir, sizeof(g_dir), "%s/covers", state_dir);
    mkdir(g_dir, 0755);
    drop_old();
    g_running = 1;
    if (!thread_start(&g_thread, worker, NULL, "cover")) g_running = 0;
    return g_running;
}

void cover_stop(void)
{
    if (!g_running) return;
    g_running = 0;
    pthread_join(g_thread, NULL);
}

static unsigned char *load(const char *key, size_t *len)
{
    char path[320];
    struct stat st;
    file_of(key, path, sizeof(path));
    if (stat(path, &st) != 0 || st.st_size <= 8 || st.st_size > ART_MAX) return NULL;
    FILE *f = fopen(path, "rb");
    unsigned char *b = f ? malloc((size_t)st.st_size) : NULL;
    int ok = b && fread(b, 1, (size_t)st.st_size, f) == (size_t)st.st_size;
    if (f) fclose(f);
    if (!ok) {
        free(b);
        return NULL;
    }
    *len = (size_t)st.st_size;
    /* One that is still looked at is not dropped with the old ones: an archive's cannot be fetched again */
    if ((long long)time(NULL) - (long long)st.st_mtime > KEEP_ART_S / 2) utimes(path, NULL);
    return b;
}

unsigned char *cover_saved(const char *key, size_t *len)
{
    *len = 0;
    return key_ok(key) ? load(key, len) : NULL;
}

void cover_put(const char *key, const unsigned char *png, size_t len)
{
    if (key_ok(key) && len > 8 && len <= ICON_MAX) save(key, png, len);
}

unsigned char *cover_get(const char *key, size_t *len, int *wait)
{
    *len = 0;
    *wait = 0;
    if (!key_ok(key)) return NULL;
    unsigned char *png = load(key, len);
    if (png || !g_running) return png;
    pthread_mutex_lock(&g_lock);
    cover_t *mine = NULL, *room = NULL;
    for (int i = 0; i < MAX_COVERS && !mine; i++) {
        cover_t *c = &g_cover[i];
        if (c->state != C_FREE && !strcmp(c->key, key)) mine = c;
        /* A place that is free, or else the one of the oldest package without a picture */
        else if (c->state == C_FREE ? !room || room->state != C_FREE : c->state == C_NONE && (!room || (room->state == C_NONE && c->order < room->order))) room = c;
    }
    if (!mine && room) {
        snprintf(room->key, sizeof(room->key), "%s", key);
        room->state = C_WAITING;
        room->order = ++g_order;
        mine = room;
    }
    *wait = !mine || mine->state == C_WAITING;
    pthread_mutex_unlock(&g_lock);
    return NULL;
}
