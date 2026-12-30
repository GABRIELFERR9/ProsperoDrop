/* The answers and addresses of tls.c, without a network */
#include "tls.h"

#include <stdio.h>
#include <string.h>

static int g_checks, g_failures;

static void check(int ok, const char *what)
{
    g_checks++;
    if (!ok) {
        g_failures++;
        printf("FAIL: %s\n", what);
    }
}

typedef struct {
    const char *text;
    size_t at, step;
    int broken;                  /* the connection breaks where the text ends */
} feed_t;

static int feed(void *ctx, char *buf, int n)
{
    feed_t *f = ctx;
    size_t left = strlen(f->text) - f->at, k = f->step < (size_t)n ? f->step : (size_t)n;
    if (!left) return f->broken ? -1 : 0;
    if (k > left) k = left;
    memcpy(buf, f->text + f->at, k);
    f->at += k;
    return (int)k;
}

static int answer(const char *text, size_t step, int broken, char *out, size_t n, int *status)
{
    feed_t f = { text, 0, step, broken };
    return tls_read_answer(feed, &f, out, n, status);
}

static void test_tls_read_answer_whole_answers_give_their_body(void)
{
    /* arrange */
    static const char *plain = "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhelloEXTRA";
    static const char *chunked = "HTTP/1.1 403 Forbidden\r\ntransfer-encoding: Chunked\r\n\r\n5\r\nhello\r\n6;x=1\r\n world\r\n0\r\n\r\n";
    static const char *open_end = "HTTP/1.0 200 OK\r\n\r\nto the end";
    static const char *early = "HTTP/1.1 103 Early Hints\r\nLink: x\r\n\r\nHTTP/1.1 204 No Content\r\n\r\n";
    char out[64];
    int st;
    /* act, assert: whole, and one byte at a time */
    for (size_t step = 1; step <= 4096; step += 4095) {
        check(answer(plain, step, 1, out, sizeof(out), &st) && st == 200 && !strcmp(out, "hello"), "Content-Length ends the body");
        check(answer(chunked, step, 1, out, sizeof(out), &st) && st == 403 && !strcmp(out, "hello world"), "the chunks are joined");
        check(answer(open_end, step, 0, out, sizeof(out), &st) && st == 200 && !strcmp(out, "to the end"), "without a length it goes to the end");
        check(answer(early, step, 0, out, sizeof(out), &st) && st == 204 && !out[0], "a 1xx answer is passed over");
    }
}

static void test_tls_read_answer_too_big_is_cut(void)
{
    /* arrange */
    char out[4];
    int st;
    /* act, assert */
    check(answer("HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello", 99, 0, out, sizeof(out), &st) && !strcmp(out, "hel"), "a body is cut to fit");
    check(answer("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n0\r\n\r\n", 99, 0, out, sizeof(out), &st) && !strcmp(out, "hel"),
          "a chunk is cut to fit");
}

static void test_tls_read_answer_broken_answers_are_refused(void)
{
    /* arrange */
    static const char *bad[] = {
        "", "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhel", "HTTP/1.1 200 OK\r\nContent-Le", "SSH-2.0-x\r\n\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhel", "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n-5\r\nhello\r\n",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\nhello\r\n",
    };
    char out[64];
    int st;
    /* act, assert */
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
        check(!answer(bad[i], 7, 0, out, sizeof(out), &st) && st == 0 && !out[0], "an answer that breaks off is refused");
    check(!answer("HTTP/1.0 200 OK\r\n\r\nhalf", 7, 1, out, sizeof(out), &st), "a broken connection is not the end of the body");
}

static void test_tls_split_url_takes_only_https(void)
{
    /* arrange */
    char host[32], port[8];
    const char *path;
    /* act, assert */
    check(tls_split_url("https://api.torbox.app/v1/api/user/me?a=1", host, sizeof(host), port, sizeof(port), &path) &&
          !strcmp(host, "api.torbox.app") && !strcmp(port, "443") && !strcmp(path, "/v1/api/user/me?a=1"), "host, port and path");
    check(tls_split_url("https://localhost:8443", host, sizeof(host), port, sizeof(port), &path) && !strcmp(port, "8443") && !*path, "a port, and no path");
    check(!tls_split_url("http://api.torbox.app/", host, sizeof(host), port, sizeof(port), &path), "plain http is refused");
    check(!tls_split_url("https://api.torbox.app@evil.example/", host, sizeof(host), port, sizeof(port), &path), "a user name is refused");
    check(!tls_split_url("https://api.torbox.app:44x/", host, sizeof(host), port, sizeof(port), &path), "a bad port is refused");
    check(!tls_split_url("https:///x", host, sizeof(host), port, sizeof(port), &path), "no host is refused");
}

int main(void)
{
    test_tls_read_answer_whole_answers_give_their_body();
    test_tls_read_answer_too_big_is_cut();
    test_tls_read_answer_broken_answers_are_refused();
    test_tls_split_url_takes_only_https();
    printf("test_tls: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures != 0;
}
