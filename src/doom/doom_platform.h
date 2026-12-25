// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef WAVEX_DOOM_PLATFORM_H
#define WAVEX_DOOM_PLATFORM_H
#include <stdint.h>

/* Bind to the host UI before doomgeneric_Create. All callbacks run on the
 * UI thread. Present receives a packed RGB888 frame, valid until it returns. */
typedef struct {
    uint32_t (*ticks_ms)(void);
    void (*present)(const uint32_t *pixels, unsigned width, unsigned height);
} wavex_doom_host_t;

void wavex_doom_bind(const wavex_doom_host_t *host);
void wavex_doom_key(int pressed, unsigned char doom_key);
void wavex_doom_clear_keys(void);
#endif
