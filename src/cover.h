#ifndef COVER_H
#define COVER_H

#include <stddef.h>

/* Keeps the pictures in state_dir/covers and drops the ones of a month ago. Returns 1 on success. */
int cover_init(const char *state_dir);

/* Stops the thread that fetches them. */
void cover_stop(void);

/* The icon0.png inside a package of the TorBox account; key is tb_item_key's, and with "-art" after it the picture is
 * the package's background instead. A malloc'd PNG the caller frees, or NULL:
 * then *wait is 1 while it is being fetched, and 0 when the package gave none. Never waits for the network. */
unsigned char *cover_get(const char *key, size_t *len, int *wait);

/* The same, only when the picture is here already: archives have none to fetch. */
unsigned char *cover_saved(const char *key, size_t *len);

/* Keeps a picture for key, as the one of an archive once it was extracted. */
void cover_put(const char *key, const unsigned char *png, size_t len);

#endif /* COVER_H */
