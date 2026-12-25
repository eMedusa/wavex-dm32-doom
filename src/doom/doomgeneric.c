// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * WaveX-specific DoomGeneric entry point.
 *
 * Upstream DoomGeneric hard-codes four bytes per framebuffer pixel even when
 * CMAP256 makes pixel_t one byte. Keep the upstream engine/API, but size this
 * allocation from pixel_t so a 160x100 indexed frame uses 16,000 bytes rather
 * than 64,000 bytes.
 */
#include <stdlib.h>
#include "m_argv.h"
#include "doomgeneric.h"

pixel_t *DG_ScreenBuffer = NULL;

void M_FindResponseFile(void);
void D_DoomMain(void);

void doomgeneric_Create(int argc, char **argv)
{
    myargc = argc;
    myargv = argv;

    M_FindResponseFile();

    DG_ScreenBuffer = (pixel_t *)malloc(
        (size_t)DOOMGENERIC_RESX * (size_t)DOOMGENERIC_RESY *
        sizeof(*DG_ScreenBuffer));
    if (!DG_ScreenBuffer)
        return;

    DG_Init();
    D_DoomMain();
}
