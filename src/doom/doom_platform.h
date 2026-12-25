// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef WAVEX_DOOM_PLATFORM_H
#define WAVEX_DOOM_PLATFORM_H
#include <stdint.h>

/* CMAP256 build: Doom renders one palette index per pixel. The host converts
 * the frame to the radio's native RGB565 format while presenting it. */
typedef struct {
    uint32_t (*ticks_ms)(void);
    void (*present)(const uint8_t *pixels, const uint16_t *palette,
                    unsigned width, unsigned height);
} wavex_doom_host_t;

void wavex_doom_bind(const wavex_doom_host_t *host);
void wavex_doom_set_palette(const uint16_t palette[256]);
void wavex_doom_key(int pressed, unsigned char doom_key);
void wavex_doom_clear_keys(void);
#endif
