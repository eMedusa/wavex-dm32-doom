// SPDX-License-Identifier: GPL-3.0-or-later
/* DoomGeneric platform adapter. Build with the engine's doomgeneric.h.
 * The engine must use 32-bit pixels (not CMAP256). */
#include "doom_platform.h"
#include "doomgeneric.h"

#ifdef CMAP256
#error "WaveX Doom adapter requires 32-bit pixels"
#endif

#define QUEUE_SIZE 32u
static wavex_doom_host_t host;
static unsigned read_pos, write_pos;
static struct { unsigned char key, pressed; } queue[QUEUE_SIZE];

void wavex_doom_clear_keys(void) { read_pos = write_pos = 0; }
void wavex_doom_bind(const wavex_doom_host_t *h)
{
    if (h) host = *h;
    else { host.ticks_ms = 0; host.present = 0; }
    wavex_doom_clear_keys();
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
        host.present(DG_ScreenBuffer, DOOMGENERIC_RESX, DOOMGENERIC_RESY);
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
