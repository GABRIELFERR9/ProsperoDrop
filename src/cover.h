#ifndef COVER_H
#define COVER_H

#include <stddef.h>

/* Keeps the pictures in state_dir/covers and drops the ones of a month ago. Returns 1 on success. */
int cover_init(const char *state_dir);

/* Stops the thread that fetches them. */
void cover_stop(void);

/* The icon0.png inside a package of the TorBox account; key is tb_item_key's. A malloc'd PNG the caller frees, or NULL:
 * then *wait is 1 while it is being fetched, and 0 when the package gave none. Never waits for the network. */
unsigned char *cover_get(const char *key, size_t *len, int *wait);

#endif /* COVER_H */
