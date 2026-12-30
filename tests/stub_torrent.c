/* Stands in for torrent.cpp, whose engine (libtorrent) is only built for the PS5: there is never a torrent */
#include "torrent.h"

#include <stdio.h>

static int none(char *err, size_t errn)
{
    snprintf(err, errn, "no torrents in the host build");
    return 0;
}

int tor_init(const char *state_dir, long long (*http_speed)(void))
{
    (void)state_dir;
    (void)http_speed;
    return 1;
}

void tor_stop(void) {}

int tor_add_link(const char *link, const char *dir, char *err, size_t errn)
{
    (void)link;
    (void)dir;
    return none(err, errn);
}

int tor_add_data(const void *data, size_t len, const char *dir, char *err, size_t errn)
{
    (void)data;
    (void)len;
    (void)dir;
    return none(err, errn);
}

int tor_add_path(const char *path, const char *dir, char *err, size_t errn)
{
    (void)path;
    (void)dir;
    return none(err, errn);
}

int tor_start(int id, const int *files, int n, const char *dir, char *err, size_t errn)
{
    (void)id;
    (void)files;
    (void)n;
    (void)dir;
    return none(err, errn);
}

int tor_set_files(int id, const int *files, int n, char *err, size_t errn)
{
    (void)id;
    (void)files;
    (void)n;
    return none(err, errn);
}

int tor_pause(int id) { (void)id; return 0; }
int tor_resume(int id) { (void)id; return 0; }
int tor_check(int id) { (void)id; return 0; }
int tor_seed(int id, int on, int goal) { (void)id; (void)on; (void)goal; return 0; }
int tor_remove(int id, int files) { (void)id; (void)files; return 0; }
int tor_settings(const char *json) { (void)json; return 0; }

void tor_state_json(jb_t *b)
{
    jb_printf(b, "\"torrents\":[],\"torrent\":{}");
}

int tor_detail_json(int id, jb_t *b) { (void)id; (void)b; return 0; }
int tor_is_active(void) { return 0; }
int tor_wants_awake(void) { return 0; }
int tor_busy_path(const char *path) { (void)path; return 0; }
int tor_unfinished_path(const char *path) { (void)path; return 0; }
int tor_let_go(const char *path) { (void)path; return 0; }
void tor_let_go_end(int token) { (void)token; }
void tor_path_changed(const char *from, const char *to) { (void)from; (void)to; }
void tor_woke(void) {}
