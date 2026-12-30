/* One request of tls.c to a server started by tests/tls_live.sh.
 * Usage: test_tls_live <url> <part of the error, or "ok"> */
#include "log.h"
#include "tls.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    static char out[65536];
    char err[256] = "";
    int status = 0;
    if (argc != 3) return 2;
    signal(SIGPIPE, SIG_IGN);
    int ok = tls_call("GET", argv[1], "Bearer not-a-real-key", NULL, NULL, 0, out, sizeof(out), &status, err, sizeof(err));
    int good = !strcmp(argv[2], "ok") ? ok && status >= 200 && status < 600 : !ok && strstr(err, argv[2]) != NULL;
    printf("%s: %s: %s, HTTP %d%s%s\n", good ? "ok" : "FAIL", argv[1], ok ? "answered" : "refused", status, err[0] ? ", " : "", err);
    return !good;
}
