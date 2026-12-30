#ifndef AUTO_H
#define AUTO_H

#include "json.h"

/* What a finished download's managed mark says: Easy Setup's, or handed to this module, whatever the night mode is. */
#define MANAGED_EASYSETUP 1
#define MANAGED_AUTO      2

/* Loads state_dir/auto.json and starts the thread that extracts and installs without the page. Returns 1 on success. */
int auto_init(const char *state_dir);

/* Stops it, saving what is left to do. */
void auto_stop(void);

/* Turns the night mode on or off: while on, every download that finishes is extracted and installed. It turns itself
 * off once there is nothing left. */
void auto_set_night(int on);

/* A file has been downloaded to path. Only takes note of it, so it can be called with locks held. */
void auto_file_done(const char *path, int managed);

/* "auto":{night,waiting,installed,failed} for /api/state. */
void auto_json(jb_t *b);

/* 1 while something waits to be extracted or installed here. */
int auto_is_active(void);

/* One round of the work, what the thread does every 2 s. Here for the tests. */
void auto_tick(void);

#endif /* AUTO_H */
