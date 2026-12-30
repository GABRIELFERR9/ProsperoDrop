#include "pair.h"
#include "fs.h"
#include "json.h"
#include "log.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <mbedtls/sha256.h>
#ifdef __PROSPERO__
#include <openssl/rand.h>
#endif

#define DEVICES_MAX 16
#define TRIES_MAX   5
#define WAIT_MS     60000

/* The file has the tokens' SHA-256, oldest first: reading it lets nobody in */
static char g_hash[DEVICES_MAX][65];
static int g_n, g_wrong;
static long long g_closed_until;
static char g_pin[8], g_file[FS_PATH_MAX + 16];

static int random_bytes(unsigned char *out, size_t n)
{
#ifdef __PROSPERO__
    return RAND_bytes(out, (int)n) == 1;
#else
    FILE *f = fopen("/dev/urandom", "rb");
    int ok = f && fread(out, 1, n, f) == n;
    if (f) fclose(f);
    return ok;
#endif
}

static void to_hex(const unsigned char *b, size_t n, char *out)
{
    for (size_t i = 0; i < n; i++) snprintf(out + i * 2, 3, "%02x", b[i]);
}

static int hash_of(const char *token, char out[65])
{
    unsigned char d[32];
    if (mbedtls_sha256((const unsigned char *)token, strlen(token), d, 0) != 0) return 0;
    to_hex(d, sizeof(d), out);
    return 1;
}

static void make_pin(void)
{
    uint32_t v;
    g_pin[0] = 0;
    for (int i = 0; i < 64; i++) {
        if (!random_bytes((unsigned char *)&v, sizeof(v))) break;
        if (v >= 4294000000u) continue; /* the rest would make some PINs likelier */
        snprintf(g_pin, sizeof(g_pin), "%06u", (unsigned)(v % 1000000u));
        return;
    }
    log_line("pair: no random numbers: no new device can be paired");
}

static int save(void)
{
    jb_t b;
    char tmp[FS_PATH_MAX + 24];
    jb_init(&b);
    jb_printf(&b, "{\"devices\":[");
    for (int i = 0; i < g_n; i++) jb_printf(&b, "%s\"%s\"", i ? "," : "", g_hash[i]);
    jb_printf(&b, "]}");
    snprintf(tmp, sizeof(tmp), "%s.tmp", g_file);
    FILE *f = b.failed ? NULL : fopen(tmp, "wb");
    int ok = f && fwrite(b.buf, 1, b.len, f) == b.len;
    if (f && fclose(f) != 0) ok = 0;
    if (ok) ok = rename(tmp, g_file) == 0;
    if (!ok) log_line("pair: not saved (%s)", strerror(errno));
    jb_free(&b);
    return ok;
}

void pair_init(const char *state_dir)
{
    char buf[DEVICES_MAX * 80 + 64];
    const char *p, *item;
    snprintf(g_file, sizeof(g_file), "%s/pair.json", state_dir);
    g_n = g_wrong = 0;
    g_closed_until = 0;
    FILE *f = fopen(g_file, "rb");
    if (f) {
        size_t n = fread(buf, 1, sizeof(buf) - 1, f);
        buf[n] = 0;
        fclose(f);
        for (p = json_get(buf, "devices"); p && g_n < DEVICES_MAX && (p = json_next(p, &item)) != NULL;)
            if (json_str_at(item, g_hash[g_n], sizeof(g_hash[0])) && strlen(g_hash[g_n]) == 64) g_n++;
    }
    make_pin();
    log_line("pair: %d paired device(s)", g_n);
}

const char *pair_pin(void)
{
    return g_pin;
}

int pair_try(const char *pin, long long now, char *token, size_t n, int *wait_s)
{
    unsigned char raw[32];
    char hash[65];
    *wait_s = 0;
    token[0] = 0;
    if (now < g_closed_until) {
        *wait_s = (int)((g_closed_until - now + 999) / 1000);
        return 0;
    }
    if (!g_pin[0] || strcmp(pin, g_pin) != 0) {
        if (++g_wrong >= TRIES_MAX) {
            g_wrong = 0;
            g_closed_until = now + WAIT_MS;
            *wait_s = WAIT_MS / 1000;
        }
        log_line("pair: wrong PIN%s", *wait_s ? ", closed for a minute" : "");
        return 0;
    }
    if (n < PAIR_TOKEN_MAX || !random_bytes(raw, sizeof(raw))) return 0;
    to_hex(raw, sizeof(raw), token);
    if (!hash_of(token, hash)) {
        token[0] = 0;
        return 0;
    }
    g_wrong = 0;
    if (g_n == DEVICES_MAX) {
        memmove(g_hash[0], g_hash[1], sizeof(g_hash[0]) * (DEVICES_MAX - 1));
        g_n--;
    }
    memcpy(g_hash[g_n++], hash, sizeof(hash));
    save();
    log_line("pair: a device was paired, %d in all", g_n);
    return 1;
}

int pair_ok(const char *token)
{
    char hash[65];
    if (strlen(token) != PAIR_TOKEN_MAX - 1 || !hash_of(token, hash)) return 0;
    for (int i = 0; i < g_n; i++)
        if (!strcmp(g_hash[i], hash)) return 1;
    return 0;
}

int pair_count(void)
{
    return g_n;
}

void pair_forget_all(void)
{
    g_n = 0;
    save();
    log_line("pair: every device was forgotten");
}
