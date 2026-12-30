#include "tls.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 1024
#define HEAD_LINES   256

/* ---------------------------------------------------------------- the answer (both builds) */

typedef struct {
    tls_more_t more;
    void *ctx;
    int at, have, ended;       /* ended: 1 at the end, -1 when it broke */
    char buf[4096];
} reader_t;

static int fill(reader_t *r)
{
    if (r->at < r->have) return 1;
    if (r->ended) return 0;
    int k = r->more(r->ctx, r->buf, (int)sizeof(r->buf));
    if (k <= 0) {
        r->ended = k < 0 ? -1 : 1;
        return 0;
    }
    r->at = 0;
    r->have = k;
    return 1;
}

/* A line without its end. What does not fit is dropped. */
static int read_line(reader_t *r, char *line, size_t n)
{
    size_t o = 0;
    while (fill(r)) {
        char c = r->buf[r->at++];
        if (c == '\n') {
            if (o && line[o - 1] == '\r') o--;
            line[o] = 0;
            return 1;
        }
        if (o + 1 < n) line[o++] = c;
    }
    return 0;
}

/* Copies up to want bytes of the body (want < 0: until the answer ends). Returns 0 when it ended before them. */
static int read_body(reader_t *r, long long want, char *out, size_t n, size_t *got)
{
    while (want != 0) {
        if (*got + 1 >= n) return 1;
        if (!fill(r)) return want < 0 && r->ended == 1;
        size_t k = (size_t)(r->have - r->at);
        if (want > 0 && (long long)k > want) k = (size_t)want;
        if (k > n - 1 - *got) k = n - 1 - *got;
        memcpy(out + *got, r->buf + r->at, k);
        *got += k;
        r->at += (int)k;
        if (want > 0) want -= (long long)k;
    }
    return 1;
}

static int same_word(const char *a, const char *b)
{
    while (*a && *b && tolower((unsigned char)*a) == *b) {
        a++;
        b++;
    }
    return !*a && !*b;
}

static int read_chunks(reader_t *r, char *line, size_t ln, char *out, size_t n, size_t *got)
{
    for (;;) {
        char *end;
        if (!read_line(r, line, ln) || !isxdigit((unsigned char)line[0])) return 0;
        long long size = strtoll(line, &end, 16);
        if (size < 0 || (*end && *end != ';' && *end != ' ')) return 0;
        if (size == 0) return 1;
        if (!read_body(r, size, out, n, got)) return 0;
        if (*got + 1 >= n) return 1;
        if (!read_line(r, line, ln) || line[0]) return 0;
    }
}

int tls_read_answer(tls_more_t more, void *ctx, char *out, size_t n, int *status)
{
    char line[LINE_MAX_LEN];
    size_t got = 0;
    int ok = 0;
    reader_t *r = calloc(1, sizeof(*r));
    *status = 0;
    if (n) out[0] = 0;
    if (!r || !n) {
        free(r);
        return 0;
    }
    r->more = more;
    r->ctx = ctx;
    long long length = -1;
    int chunked = 0, code = 0, lines = 0;
    for (;;) {
        /* 1xx answers come before the real one */
        if (!read_line(r, line, sizeof(line)) || strncmp(line, "HTTP/1.", 7) != 0) goto done;
        const char *sp = strchr(line, ' ');
        code = sp ? atoi(sp + 1) : 0;
        if (code < 100 || code > 599) goto done;
        length = -1;
        chunked = 0;
        for (;;) {
            if (++lines > HEAD_LINES || !read_line(r, line, sizeof(line))) goto done;
            if (!line[0]) break;
            char *v = strchr(line, ':');
            if (!v) continue;
            *v++ = 0;
            while (*v == ' ' || *v == '\t') v++;
            if (same_word(line, "content-length") && isdigit((unsigned char)*v)) length = strtoll(v, NULL, 10);
            else if (same_word(line, "transfer-encoding") && same_word(v, "chunked")) chunked = 1;
        }
        if (code >= 200) break;
    }
    if (code == 204 || code == 304) ok = 1;
    else if (chunked) ok = read_chunks(r, line, sizeof(line), out, n, &got);
    else ok = read_body(r, length, out, n, &got);
    if (ok) *status = code;
done:
    out[ok ? got : 0] = 0;
    free(r);
    return ok;
}

int tls_split_url(const char *url, char *host, size_t hn, char *port, size_t pn, const char **path)
{
    if (strncmp(url, "https://", 8) != 0) return 0;
    const char *h = url + 8;
    size_t all = strcspn(h, "/?#"), len = strcspn(h, ":/?#");
    if (!len || len >= hn || memchr(h, '@', all)) return 0;
    memcpy(host, h, len);
    host[len] = 0;
    snprintf(port, pn, "443");
    if (h[len] == ':') {
        size_t d = strspn(h + len + 1, "0123456789");
        if (!d || len + 1 + d != all || d >= pn) return 0;
        memcpy(port, h + len + 1, d);
        port[d] = 0;
    }
    *path = h + all;
    return 1;
}

/* ---------------------------------------------------------------- the connection */

/* The host tests have no OpenSSL but for test_tls_live, which is built with TLS_LIVE */
#if defined(__PROSPERO__) || defined(TLS_LIVE)

#include "certs_pem.h" /* generated from assets/certs/mozilla-roots.pem by tools/embed_web.py */
#include "log.h"
#include "util.h"

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define AGENT       "ProsperoDrop"
#define CONNECT_MS  20000
#define ANSWER_S    30

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static SSL_CTX *g_ctx;

static SSL_CTX *make_ctx(void)
{
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    BIO *pem = BIO_new_mem_buf(CERTS_PEM, (int)CERTS_PEM_LEN);
    int roots = 0;
    if (ctx && pem) {
        X509 *x;
        while ((x = PEM_read_bio_X509(pem, NULL, NULL, NULL)) != NULL) {
            if (X509_STORE_add_cert(SSL_CTX_get_cert_store(ctx), x) == 1) roots++;
            X509_free(x);
        }
        ERR_clear_error(); /* the end of the list is told as an error */
    }
    BIO_free(pem);
    if (!roots || SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION) != 1) {
        log_line("tls: could not start (%d roots)", roots);
        SSL_CTX_free(ctx);
        return NULL;
    }
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
    log_line("tls: %d roots loaded", roots);
    return ctx;
}

static SSL_CTX *get_ctx(void)
{
    pthread_mutex_lock(&g_lock);
    if (!g_ctx) g_ctx = make_ctx();
    SSL_CTX *ctx = g_ctx;
    pthread_mutex_unlock(&g_lock);
    return ctx;
}

static int connect_one(const struct addrinfo *a)
{
    int fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
    if (fd < 0) return -1;
    int flags = fcntl(fd, F_GETFL, 0), e = 0;
    socklen_t len = sizeof(e);
    struct pollfd p = { fd, POLLOUT, 0 };
    int ok = flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0;
    if (ok && connect(fd, a->ai_addr, a->ai_addrlen) != 0)
        ok = errno == EINPROGRESS && poll(&p, 1, CONNECT_MS) > 0 &&
             getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &len) == 0 && e == 0;
    struct timeval tv = { .tv_sec = ANSWER_S, .tv_usec = 0 };
    if (ok) ok = fcntl(fd, F_SETFL, flags) == 0 && setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) == 0 &&
                 setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) == 0;
    if (!ok) {
        close(fd);
        return -1;
    }
    return fd;
}

static int connect_to(const char *host, const char *port)
{
    struct addrinfo hints, *list = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &list) != 0) return -1;
    int fd = -1;
    for (struct addrinfo *a = list; a && fd < 0; a = a->ai_next) fd = connect_one(a);
    freeaddrinfo(list);
    return fd;
}

static int more_tls(void *ctx, char *buf, int n)
{
    SSL *ssl = ctx;
    int r = SSL_read(ssl, buf, n);
    if (r > 0) return r;
    return SSL_get_error(ssl, r) == SSL_ERROR_ZERO_RETURN ? 0 : -1;
}

static int send_all(SSL *ssl, const char *p, size_t n)
{
    while (n > 0) {
        int r = SSL_write(ssl, p, n > 16384 ? 16384 : (int)n);
        if (r <= 0) return 0;
        p += r;
        n -= (size_t)r;
    }
    return 1;
}

/* The secure connection, or NULL with err set. Nothing of the request was sent yet. */
static SSL *shake_hands(SSL_CTX *ctx, int fd, const char *host, char *err, size_t errn)
{
    SSL *ssl = SSL_new(ctx);
    if (!ssl || SSL_set_tlsext_host_name(ssl, host) != 1 || SSL_set1_host(ssl, host) != 1 || SSL_set_fd(ssl, fd) != 1) {
        snprintf(err, errn, "%s: secure connection failed", host);
        SSL_free(ssl);
        return NULL;
    }
    if (SSL_connect(ssl) == 1) return ssl;
    long why = SSL_get_verify_result(ssl);
    if (why == X509_V_ERR_CERT_NOT_YET_VALID || why == X509_V_ERR_CERT_HAS_EXPIRED)
        snprintf(err, errn, "%s: certificate out of date, check the console's clock", host);
    else if (why != X509_V_OK)
        snprintf(err, errn, "%s: certificate not trusted (%s)", host, X509_verify_cert_error_string(why));
    else
        snprintf(err, errn, "%s: secure connection failed", host);
    SSL_free(ssl);
    return NULL;
}

int tls_call(const char *method, const char *url, const char *auth, const char *type, const char *body, size_t body_len,
             char *out, size_t n, int *status, char *err, size_t errn)
{
    char host[256], port[8];
    const char *path;
    *status = 0;
    if (n) out[0] = 0;
    if (!tls_split_url(url, host, sizeof(host), port, sizeof(port), &path)) {
        snprintf(err, errn, "the address of the API is not https");
        return 0;
    }
    SSL_CTX *ctx = get_ctx();
    size_t cap = strlen(path) + (auth ? strlen(auth) : 0) + (type ? strlen(type) : 0) + 1024;
    char *head = ctx ? malloc(cap) : NULL;
    if (!head) {
        snprintf(err, errn, "secure connections did not start");
        return 0;
    }
    if (!body) body_len = 0;
    int len = snprintf(head, cap, "%s %s%.*s HTTP/1.1\r\nHost: %s%s%s\r\nUser-Agent: " AGENT "\r\nAccept: */*\r\nConnection: close\r\n",
                       method, path[0] == '/' ? "" : "/", (int)strcspn(path, "#"), path, host, strcmp(port, "443") ? ":" : "",
                       strcmp(port, "443") ? port : "");
    if (auth && auth[0]) len += snprintf(head + len, cap - (size_t)len, "Authorization: %s\r\n", auth);
    if (type) len += snprintf(head + len, cap - (size_t)len, "Content-Type: %s\r\n", type);
    if (body || strcmp(method, "GET") != 0) len += snprintf(head + len, cap - (size_t)len, "Content-Length: %zu\r\n", body_len);
    len += snprintf(head + len, cap - (size_t)len, "\r\n");

    int ok = 0, fd = connect_to(host, port);
    if (fd < 0) {
        snprintf(err, errn, "%s: no answer", host);
    } else {
        ERR_clear_error();
        SSL *ssl = shake_hands(ctx, fd, host, err, errn);
        if (ssl) {
            ok = send_all(ssl, head, (size_t)len) && send_all(ssl, body, body_len) && tls_read_answer(more_tls, ssl, out, n, status);
            if (!ok) snprintf(err, errn, "%s: the answer broke off", host);
            SSL_free(ssl);
        }
        ERR_clear_error();
        close(fd);
    }
    OPENSSL_cleanse(head, cap);
    free(head);
    return ok;
}

#endif
