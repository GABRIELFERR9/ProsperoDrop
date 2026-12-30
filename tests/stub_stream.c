/* Stands in for stream.c, whose installer exists only on the PS5: nothing is ever streamed */
#include "stream.h"

#include <stdio.h>

int stream_is_pkg_name(const char *name)
{
    (void)name;
    return 0;
}

int stream_is_active(void)
{
    return 0;
}

int stream_start(const char *url, const char *fallback_dir, const char *name, long long known_size, int conns, char *err, size_t errn)
{
    (void)url;
    (void)fallback_dir;
    (void)name;
    (void)known_size;
    (void)conns;
    snprintf(err, errn, "no streaming in the tests");
    return 0;
}

void stream_set_torrent_meta(int is_torrent, int seeds, int peers)
{
    (void)is_torrent;
    (void)seeds;
    (void)peers;
}
