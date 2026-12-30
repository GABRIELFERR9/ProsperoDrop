#ifndef TLS_H
#define TLS_H

#include <stddef.h>

/* HTTPS over the OpenSSL the torrent engine brings, for the requests that carry an account's key. The console's
 * own library does not verify with the embedded roots (docs/SPECS.md, "HTTP client"); this one does, and there
 * is no way to ask it not to. */

/* One request, without redirects. The same contract as http_call, but url must be https:// and the server's
 * certificate must be good for its name: otherwise nothing is sent and err says why. */
int tls_call(const char *method, const char *url, const char *auth, const char *type, const char *body, size_t body_len,
             char *out, size_t n, int *status, char *err, size_t errn);

/* Gives up to n bytes of an answer: how many, 0 at its end, -1 when it broke. */
typedef int (*tls_more_t)(void *ctx, char *buf, int n);

/* Reads an HTTP/1.x answer: *status, and its body in out, cut at n - 1 bytes. Returns 0 when it broke off. */
int tls_read_answer(tls_more_t more, void *ctx, char *out, size_t n, int *status);

/* Splits https://host[:port]/path. *path points into url ("" when there is none). Returns 0 for anything else. */
int tls_split_url(const char *url, char *host, size_t hn, char *port, size_t pn, const char **path);

#endif /* TLS_H */
