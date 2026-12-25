// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "doom_wad_cache.h"

static int reqs, ready, reply_len;
static uint8_t reply[256], req_wad;
static uint32_t req_offset;
void doom_wad_cancel(void) { ready = 0; }
int doom_wad_request(uint8_t wad, uint32_t offset, uint16_t length)
{
    assert(length == 256);
    reqs++; req_wad = wad; req_offset = offset;
    return 1;
}
int doom_wad_take(uint8_t *out, unsigned capacity)
{
    if (!ready) return 0;
    assert(capacity >= (unsigned)reply_len);
    memcpy(out, reply, (size_t)reply_len);
    ready = 0;
    return reply_len;
}
int main(void)
{
    uint8_t out[16];
    doom_wad_cache_reset();
    assert(doom_wad_cache_read(1, 20, out, 8) == 0);
    assert(reqs == 1 && req_wad == 1 && req_offset == 0);
    for (int i = 0; i < 256; i++) reply[i] = (uint8_t)i;
    reply_len = 256; ready = 1;
    doom_wad_cache_poll();
    assert(doom_wad_cache_read(1, 20, out, 8) == 1);
    for (int i = 0; i < 8; i++) assert(out[i] == (uint8_t)(20 + i));
    assert(doom_wad_cache_read(1, 250, out, 8) == -1);

    doom_wad_cache_reset();
    assert(doom_wad_cache_read(2, 0x120, out, 4) == 0);
    assert(reqs == 2 && req_wad == 2 && req_offset == 0x100);
    reply_len = 40; for (int i = 0; i < reply_len; i++) reply[i] = (uint8_t)(0x80 + i);
    ready = 1; doom_wad_cache_poll();
    assert(doom_wad_cache_read(2, 0x120, out, 4) == 1);
    for (int i = 0; i < 4; i++) assert(out[i] == (uint8_t)(0x80 + 0x20 + i));
    assert(doom_wad_cache_read(2, 0x128, out, 16) == -1); /* short final page */
    puts("Doom WAD cache: OK");
    return 0;
}
