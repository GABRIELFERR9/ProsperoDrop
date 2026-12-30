#ifndef PAIR_H
#define PAIR_H

#include <stddef.h>

/* Which phones and PCs may use the page. The console shows a PIN; a device that gives it gets a token, which its
 * browser sends from then on. Only the thread of web.c calls these after pair_init. */

#define PAIR_TOKEN_MAX 65

/* Loads state_dir/pair.json and makes this run's PIN. */
void pair_init(const char *state_dir);

/* The six digits, or "" when none could be made: then no new device gets in. */
const char *pair_pin(void);

/* Checks a PIN. Returns 1 with a new token, saved; 0 when it is wrong, or, with *wait_s set, when there were too
 * many wrong ones. now in milliseconds. */
int pair_try(const char *pin, long long now, char *token, size_t n, int *wait_s);

/* 1 when the token is a paired device's. */
int pair_ok(const char *token);

/* How many devices are paired. */
int pair_count(void);

/* Every device has to give the PIN again. */
void pair_forget_all(void);

#endif /* PAIR_H */
