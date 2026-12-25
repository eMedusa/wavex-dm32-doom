// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef WAVEX_DOOM_WAD_CACHE_H
#define WAVEX_DOOM_WAD_CACHE_H
#include <stdint.h>

/* Four 256-byte pages (1 KiB total), filled asynchronously over the cable. */
#define DOOM_WAD_CACHE_PAGE 256u
#define DOOM_WAD_CACHE_SLOTS 4u

void doom_wad_cache_reset(void);
void doom_wad_cache_poll(void);
/* Returns 1 when all requested bytes were copied, 0 while a page is loading,
 * or -1 for invalid arguments / an unavailable range. Requests up to 256 bytes. */
int doom_wad_cache_read(uint8_t wad_id, uint32_t offset,
                        uint8_t *out, unsigned length);
#endif
