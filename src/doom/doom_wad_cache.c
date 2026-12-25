// SPDX-License-Identifier: GPL-3.0-or-later
#include "doom_wad_cache.h"
#include "doom_serial_proto.h"
#include "../port.h"

typedef struct {
    uint8_t valid, wad;
    uint16_t length;
    uint32_t base, used;
    uint8_t data[DOOM_WAD_CACHE_PAGE];
} cache_page_t;

static cache_page_t pages[DOOM_WAD_CACHE_SLOTS];
static uint8_t transfer[DOOM_WAD_CACHE_PAGE];
static uint32_t clock_hand;
static int pending, pending_slot;
static uint8_t pending_wad;
static uint32_t pending_base;
static int failed;
static uint8_t failed_wad;
static uint32_t failed_base;

void doom_wad_cache_reset(void)
{
    doom_wad_cancel();
    for (unsigned i = 0; i < DOOM_WAD_CACHE_SLOTS; i++) pages[i].valid = 0;
    pending = 0;
    pending_slot = -1;
    failed = 0;
    clock_hand = 1;
}

static int page_find(uint8_t wad, uint32_t base)
{
    for (int i = 0; i < (int)DOOM_WAD_CACHE_SLOTS; i++)
        if (pages[i].valid && pages[i].wad == wad && pages[i].base == base)
            return i;
    return -1;
}

void doom_wad_cache_poll(void)
{
    if (!pending) return;
    int n = doom_wad_take(transfer, sizeof transfer);
    if (!n) return;
    if (n < 0) {
        failed = 1;
        failed_wad = pending_wad;
        failed_base = pending_base;
        pages[pending_slot].valid = 0;
    } else {
        cache_page_t *p = &pages[pending_slot];
        failed = 0;
        p->valid = 1;
        p->wad = pending_wad;
        p->base = pending_base;
        p->length = (uint16_t)n;
        p->used = ++clock_hand;
        for (int i = 0; i < n; i++) p->data[i] = transfer[i];
    }
    pending = 0;
    pending_slot = -1;
}

static int page_request(uint8_t wad, uint32_t base)
{
    if (pending) return 0;
    if (failed && failed_wad == wad && failed_base == base) {
        failed = 0;
        return -1;
    }
    failed = 0;
    int slot = -1;
    uint32_t oldest = 0xFFFFFFFFu;
    for (int i = 0; i < (int)DOOM_WAD_CACHE_SLOTS; i++) {
        if (!pages[i].valid) { slot = i; break; }
        if (pages[i].used < oldest) { oldest = pages[i].used; slot = i; }
    }
    if (slot < 0 || !doom_wad_request(wad, base, DOOM_WAD_CACHE_PAGE))
        return 0;
    pages[slot].valid = 0;
    pending = 1;
    pending_slot = slot;
    pending_wad = wad;
    pending_base = base;
    return 0;
}

int doom_wad_cache_read(uint8_t wad, uint32_t offset, uint8_t *out, unsigned length)
{
    doom_wad_cache_poll();
    if ((wad != 1 && wad != 2) || !out || !length || length > DOOM_WAD_CACHE_PAGE ||
        offset > 0xFFFFFFFFu - length) return -1;

    uint32_t base = offset & ~(DOOM_WAD_CACHE_PAGE - 1u);
    unsigned in_page = (unsigned)(offset - base);
    if (in_page + length > DOOM_WAD_CACHE_PAGE) {
        /* Cross-page reads are serviced one page at a time by the caller. */
        return -1;
    }
    int slot = page_find(wad, base);
    if (slot < 0) return page_request(wad, base);

    cache_page_t *p = &pages[slot];
    if (in_page + length > p->length) return -1; /* EOF: host returned a short final page. */
    p->used = ++clock_hand;
    for (unsigned i = 0; i < length; i++) out[i] = p->data[in_page + i];
    return 1;
}
