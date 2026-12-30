/* Covers of packages in the TorBox account, against a server on this machine that stands in for TorBox and its CDN */
#include "cover.h"
#include "settings.h"
#include "torbox.h"
#include "util.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static int g_checks, g_failures, g_port, g_listen;
static volatile int g_links;
static volatile long long g_sent;
static unsigned char g_ps5[0x3000], g_ps4[0x1000];

static const unsigned char k_png[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13, 'I', 'H', 'D', 'R', 1, 2, 3 };

static void check(int ok, const char *what)
{
    g_checks++;
    if (!ok) {
        g_failures++;
        printf("FAIL: %s\n", what);
    }
}

static void be32(unsigned char *p, unsigned v)
{
    for (int i = 0; i < 4; i++) p[i] = (unsigned char)(v >> (24 - 8 * i));
}

/* One entry, the picture when it has one */
static void make_cnt(unsigned char *c, unsigned id)
{
    memcpy(c, "\x7f" "CNT", 4);
    be32(c + 0x10, 1);
    be32(c + 0x18, 0x100);
    be32(c + 0x100, id);
    be32(c + 0x110, 0x800);
    be32(c + 0x114, sizeof(k_png));
    memcpy(c + 0x800, k_png, sizeof(k_png));
}

static void answer(int fd)
{
    char req[2048], out[512];
    size_t got = 0;
    while (got + 1 < sizeof(req)) {
        ssize_t r = read(fd, req + got, sizeof(req) - 1 - got);
        if (r <= 0) return;
        got += (size_t)r;
        req[got] = 0;
        if (strstr(req, "\r\n\r\n")) break;
    }
    if (strstr(req, "/requestdl?")) {
        char body[200];
        g_links++;
        const char *file = strstr(req, "torrent_id=7&file_id=2") ? "ps5" : strstr(req, "web_id=9&file_id=0") ? "ps4" : NULL;
        int n = file ? snprintf(body, sizeof(body), "{\"success\":true,\"data\":\"http://127.0.0.1:%d/%s.pkg\"}", g_port, file)
                     : snprintf(body, sizeof(body), "{\"success\":false,\"error\":\"ITEM_NOT_FOUND\",\"detail\":\"gone\",\"data\":null}");
        int h = snprintf(out, sizeof(out), "HTTP/1.1 %s\r\nContent-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
                         file ? "200 OK" : "404 Not Found", n, body);
        if (write(fd, out, (size_t)h) != h) return;
        return;
    }
    const unsigned char *f = strstr(req, "/ps5.pkg") ? g_ps5 : g_ps4;
    long size = f == g_ps5 ? (long)sizeof(g_ps5) : (long)sizeof(g_ps4), a = 0, b = size - 1;
    const char *range = strstr(req, "bytes=");
    if (range) sscanf(range, "bytes=%ld-%ld", &a, &b);
    if (a < 0 || b >= size || a > b) return;
    int h = snprintf(out, sizeof(out), "HTTP/1.1 206 Partial Content\r\nContent-Type: application/octet-stream\r\nContent-Length: %ld\r\n"
                     "Content-Range: bytes %ld-%ld/%ld\r\nConnection: close\r\n\r\n", b - a + 1, a, b, size);
    g_sent += b - a + 1;
    if (write(fd, out, (size_t)h) == h && write(fd, f + a, (size_t)(b - a + 1)) < 0) return;
}

static void *serve(void *arg)
{
    (void)arg;
    for (;;) {
        int fd = accept(g_listen, NULL, NULL);
        if (fd < 0) return NULL;
        answer(fd);
        close(fd);
    }
}

/* Asks as the page does: again until there is an answer */
static unsigned char *ask(const char *key, size_t *len, int *first_wait)
{
    int wait = 0;
    unsigned char *png = cover_get(key, len, &wait);
    if (first_wait) *first_wait = !png && wait;
    for (int i = 0; !png && wait && i < 200; i++) {
        sleep_ms(50);
        png = cover_get(key, len, &wait);
    }
    return png;
}

static void test_item_key_and_url_go_both_ways(void)
{
    /* arrange */
    char url[512], key[48], again[48];
    /* act */
    int ok = tb_item_url("torrent-7-2", url, sizeof(url)) && tb_item_key(url, key, sizeof(key));
    int web = tb_item_url("webdl-9-0", url, sizeof(url)) && strstr(url, "/webdl/requestdl?web_id=9&file_id=0") && tb_item_key(url, again, sizeof(again));
    int other = tb_item_key("https://example.com/torrents/requestdl?torrent_id=7&file_id=2", again, sizeof(again));
    /* assert */
    check(ok && !strcmp(key, "torrent-7-2"), "key: a torrent's file");
    check(web, "key: a web download's file");
    check(!other && !again[0], "key: a link of another site has none");
    check(!tb_item_url("usenet-1-1", url, sizeof(url)) && !tb_item_url("torrent-x", url, sizeof(url)), "key: anything else is refused");
}

static void test_cover_get_reads_only_the_picture_and_keeps_it(void)
{
    /* arrange */
    size_t len = 0;
    int waited = 0;
    /* act */
    unsigned char *png = ask("torrent-7-2", &len, &waited);
    int links = g_links;
    long long sent = g_sent;
    size_t len2 = 0;
    unsigned char *kept = ask("torrent-7-2", &len2, NULL);
    /* assert */
    check(waited, "cover: the first question does not wait for the network");
    check(png && len == sizeof(k_png) && !memcmp(png, k_png, len), "cover: the picture inside a PS5 package");
    check(sent > 0 && sent < 2048, "cover: a few ranges, not the package");
    check(kept && len2 == len && g_links == links, "cover: kept, not asked again");
    free(png);
    free(kept);
}

static void test_cover_get_without_a_picture_says_so_once(void)
{
    /* arrange */
    size_t len = 0;
    int wait = 1;
    /* act */
    unsigned char *none = ask("webdl-9-0", &len, NULL), *gone = ask("torrent-1-1", &len, NULL);
    int links = g_links;
    unsigned char *again = cover_get("webdl-9-0", &len, &wait), *bad = cover_get("../settings", &len, &wait);
    /* assert */
    check(!none && !gone, "cover: none for a package without a picture, nor for one that is gone");
    check(!again && !wait && g_links == links, "cover: not asked again");
    check(!bad && !wait, "cover: a key that is a path is refused");
}

static void test_cover_get_with_art_reads_the_background(void)
{
    /* arrange */
    size_t len = 0, none_len = 0;
    /* act */
    unsigned char *art = ask("webdl-9-0-art", &len, NULL), *none = ask("torrent-7-2-art", &none_len, NULL);
    /* assert */
    check(art && len == sizeof(k_png) && !memcmp(art, k_png, len), "cover: the background of a PS4 package");
    check(!none, "cover: the icon is not given for a background");
    free(art);
}

int main(void)
{
    char dir[] = "/tmp/test_cover_XXXXXX", base[64];
    pthread_t t;
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    socklen_t n = sizeof(a);
    g_listen = socket(AF_INET, SOCK_STREAM, 0);
    if (!mkdtemp(dir) || bind(g_listen, (struct sockaddr *)&a, sizeof(a)) || listen(g_listen, 8) || getsockname(g_listen, (struct sockaddr *)&a, &n)) return 1;
    g_port = ntohs(a.sin_port);
    snprintf(base, sizeof(base), "http://127.0.0.1:%d", g_port);
    setenv("PS5DM_TORBOX", base, 1);
    memcpy(g_ps5, "\x7f" "FIH", 4);
    g_ps5[0x59] = 0x10;  /* its header is at 0x1000 */
    make_cnt(g_ps5 + 0x1000, 0x1200);
    make_cnt(g_ps4, 0x1006);
    pthread_create(&t, NULL, serve, NULL);
    settings_init(dir);
    settings_set_torbox_key("test-key");
    check(cover_init(dir), "cover: starts");

    test_item_key_and_url_go_both_ways();
    test_cover_get_reads_only_the_picture_and_keeps_it();
    test_cover_get_without_a_picture_says_so_once();
    test_cover_get_with_art_reads_the_background();

    cover_stop();
    printf("test_cover: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
