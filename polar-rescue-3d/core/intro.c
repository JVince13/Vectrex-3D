/* POLAR RESCUE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * intro.c - the cartridge's title page, as the console shows it, typed in
 * the console's own letters while the cartridge's own tune plays; the game
 * follows it directly. GPLv3.
 */
#include <math.h>
#include <string.h>
#include "intro.h"

/* colours: levels 0..16 in blue, green, red */
typedef struct { uint8_t b, g, r; } col_t;
static const col_t C_BLUE = { 16, 0, 0 }, C_GREEN = { 0, 16, 0 };

static turn_t *T;

/* raster text, centred on (cx, cy) */
static void rtext(col_t c, const char *str, float cx, float cy, float cw, float ch, int fill,
                  int nchars, int rows, float d, int z)
{
    const uint8_t lev[3] = { c.b, c.g, c.r };
    float x0 = cx - ((float)strlen(str) - 1 + 8.0f / 18) * cw / 2;
    dl_text(T, lev, str, nchars, (int)lrintf(x0), (int)lrintf(cy + ch / 2), (int)lrintf(cw), (int)lrintf(ch),
            fill, rows, (int)lrintf(d), z);
}

void intro_title(turn_t *t, int nchars)
{
    T = t;
    /* printed exactly like the cartridge's PLAYER page, which shows on the
       console: same size, full brightness, no "fast" mark */
    ww3d_text_fast = 0;
    rtext(C_BLUE, ww3d_title, 0, 2600, 1440.0f * ww3d_title_w / 0x50, 1400, 1, nchars, 7, 0, 127);
    rtext(C_GREEN, ww3d_copy, 0, -2600, 1152, 1050, 1, nchars, 7, 0, 127);
}
