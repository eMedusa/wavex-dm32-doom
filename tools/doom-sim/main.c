// SPDX-License-Identifier: GPL-3.0-or-later
#include <SDL.h>
#include "doomgeneric.h"
#include "doomkeys.h"
#include "doom_platform.h"

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static uint32_t ticks(void) { return SDL_GetTicks(); }
static void present(const uint32_t *pixels, unsigned w, unsigned h)
{
    SDL_UpdateTexture(texture, NULL, pixels, (int)w * 4);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}
static unsigned char keymap(SDL_Keycode k)
{
    switch (k) {
    case SDLK_UP: return KEY_UPARROW;
    case SDLK_DOWN: return KEY_DOWNARROW;
    case SDLK_LEFT: return KEY_LEFTARROW;
    case SDLK_RIGHT: return KEY_RIGHTARROW;
    case SDLK_LCTRL: case SDLK_RCTRL: return KEY_FIRE;
    case SDLK_SPACE: return KEY_USE;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return KEY_RSHIFT;
    case SDLK_LALT: case SDLK_RALT: return KEY_LALT;
    case SDLK_RETURN: return KEY_ENTER;
    case SDLK_ESCAPE: return KEY_ESCAPE;
    case SDLK_TAB: return KEY_TAB;
    default: return k >= 32 && k <= 126 ? (unsigned char)k : 0;
    }
}
int main(int argc, char **argv)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return 1;
    window = SDL_CreateWindow("WaveX Doom simulator", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, DOOMGENERIC_RESX * 2, DOOMGENERIC_RESY * 2, 0);
    if (!window) return 1;
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer) return 1;
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING, DOOMGENERIC_RESX, DOOMGENERIC_RESY);
    if (!texture) return 1;
    wavex_doom_host_t host = { ticks, present };
    wavex_doom_bind(&host);
    doomgeneric_Create(argc, argv);
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) goto done;
            if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                unsigned char k = keymap(e.key.keysym.sym);
                if (k && !e.key.repeat) wavex_doom_key(e.type == SDL_KEYDOWN, k);
            }
        }
        doomgeneric_Tick();
        SDL_Delay(1);
    }
done:
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
