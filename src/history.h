#ifndef HISTORY_H
#define HISTORY_H

#include "json.h"

/* Loads state_dir/history.json. */
void history_init(const char *state_dir);

/* Records a finished (done = 1) or cancelled download. A known id is ignored. */
void history_add(int id, const char *name, const char *path, long long size, int done);

/* Records a finished/installed/cancelled item with its elapsed duration in seconds.
 * Pass id <= 0 to auto-assign a unique id (used by direct streaming installs). */
void history_add_timed(int id, const char *name, const char *path, long long size, int done,
                       long long elapsed_sec, int installed);

/* Like history_add_timed, also marking who installs it (managed other than 0 skips the page's prompts). */
void history_add_full(int id, const char *name, const char *path, long long size, int done,
                      long long elapsed_sec, int installed, int managed);

/* Tells who to call when a download has finished: its path, and its managed mark. Called with the downloads locked. */
void history_set_done(void (*fn)(const char *path, int managed));

/* The TorBox file a finished download came from, as tb_item_key writes it. */
void history_set_cover(int id, const char *key);

/* The same for the newest record of the file at path. Returns 1 if it has one. */
int history_cover_of(const char *path, char *key, size_t n);

/* A file or folder was moved to `to`, or deleted when to is NULL: the records inside it follow. */
void history_path_changed(const char *from, const char *to);

/* Drops records older than max_days (0 disables auto-clean). Returns how many were removed. */
int history_prune(int max_days);

/* Drops a record; the file stays. Returns 1 if it existed. */
int history_remove(int id);

/* {"history":[{id,name,path,size,time,state}]}, newest first. state: done, missing, deleted, cancelled. */
void history_json(jb_t *b);

/* 1 when a download with this name and size is in the history. */
int history_has_file(const char *name, long long size);

#endif /* HISTORY_H */
