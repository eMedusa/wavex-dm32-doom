// SPDX-License-Identifier: GPL-3.0-or-later
/* DoomGeneric platform adapter for the low-memory CMAP256 build. */
#include "doom_platform.h"
#include "doomgeneric.h"

#ifndef CMAP256
#error "WaveX Doom must be built with CMAP256 (8-bit indexed framebuffer)"
#endif

#define QUEUE_SIZE 32u
static wavex_doom_host_t host;
static uint16_t palette565[256];
static unsigned read_pos, write_pos;
static struct { unsigned char key, pressed; } queue[QUEUE_SIZE];

void wavex_doom_clear_keys(void) { read_pos = write_pos = 0; }

void wavex_doom_bind(const wavex_doom_host_t *h)
{
    if (h) host = *h;
    else { host.ticks_ms = 0; host.present = 0; }
    wavex_doom_clear_keys();
}

/* Palette entries are RGB565, matching gfx.c / the LCD driver. */
void wavex_doom_set_palette(const uint16_t palette[256])
{
    if (!palette) return;
    for (unsigned i = 0; i < 256; ++i) palette565[i] = palette[i];
}

/* Drop newest on overflow. The UI should clear/release keys on exit. */
void wavex_doom_key(int pressed, unsigned char key)
{
    unsigned next = (write_pos + 1u) % QUEUE_SIZE;
    if (next == read_pos) return;
    queue[write_pos].key = key;
    queue[write_pos].pressed = !!pressed;
    write_pos = next;
}

void DG_Init(void) { wavex_doom_clear_keys(); }

void DG_DrawFrame(void)
{
    if (host.present && DG_ScreenBuffer)
        host.present(DG_ScreenBuffer, palette565,
                     DOOMGENERIC_RESX, DOOMGENERIC_RESY);
}

uint32_t DG_GetTicksMs(void) { return host.ticks_ms ? host.ticks_ms() : 0; }
/* Cooperative host: the UI owns scheduling; never block the radio loop. */
void DG_SleepMs(uint32_t ms) { (void)ms; }
void DG_SetWindowTitle(const char *title) { (void)title; }

int DG_GetKey(int *pressed, unsigned char *key)
{
    if (read_pos == write_pos) return 0;
    *pressed = queue[read_pos].pressed;
    *key = queue[read_pos].key;
    read_pos = (read_pos + 1u) % QUEUE_SIZE;
    return 1;
}
