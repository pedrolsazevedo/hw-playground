/*
 * Shared page shell (nav bar, CSS, head/foot) used by every route.
 */
#ifndef PAGE_H
#define PAGE_H
#include <stddef.h>

extern const char *PAGE_FOOT;

/* Writes the full <head>+nav+<main> opening into `out`, highlighting
 * `active` ("/", "/network", "/wireless", "/system", or "/wizard") with
 * class="active". Pair with PAGE_FOOT to close the page. */
void page_write_header(char *out, size_t out_size, const char *active);

#endif
