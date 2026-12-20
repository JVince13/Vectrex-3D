/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * intro.c - WEB WARS (IN 3D)/WEB WARP (IN 3D)'s pages around the start of the cartridge:
 *  - the cartridge's title page, as the console shows it, typed in the
 *    console's own letters while the cartridge's own tune plays;
 *  - once the colour choice is open (20 creatures delivered in one game),
 *    the COLORS page before the game: joystick up / down to change the
 *    combination, button 4 starts the game. GPLv3.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "intro.h"

static psg_out_fn psg;
void intro_init(psg_out_fn p) { psg = p; }

static uint8_t last_buttons;
int intro_colors_page = 0;            /* set by ww3d.c before intro_start: the COLORS page is shown */
static int choosing, csel, last_jy;

/* colours: levels 0..16 in blue, green, red */
typedef struct { uint8_t b, g, r; } col_t;
static const col_t C_BLUE = { 16, 0, 0 }, C_RED = { 0, 0, 16 }, C_GREEN = { 0, 16, 0 };

static turn_t *T;

/* the console's sound chip quiet while the game waits on the page */
static void snd(unsigned r, unsigned v) { if (psg) psg(r, v); }
static void silence(void) { snd(8, 0); snd(9, 0); snd(10, 0); snd(7, 0x3F); }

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
    rtext(C_BLUE, ww3d_title, 0, 2600, 1440, 1400, 1, nchars, 7, 0, 127);
    rtext(C_GREEN, ww3d_copy, 0, -2600, 1152, 1050, 1, nchars, 7, 0, 127);   /* both read in the cartridge's header */
}

void intro_start(void)
{
    last_buttons = 0xFF;
    choosing = 0; last_jy = 0; csel = ww3d_colours >= 1 && ww3d_colours <= 6 ? ww3d_colours : 1;
}

/* the COLORS page (at the start of the cartridge, or in the game when the
   choice has just opened) */
void intro_choose(void) { silence(); choosing = 1; last_jy = 0; }

int intro_run(uint32_t cycles, const input_t *in)
{
    (void)cycles;
    uint8_t pressed = (uint8_t)(in->buttons & ~last_buttons & 0x0F);
    if (last_buttons == 0xFF) pressed = 0;
    last_buttons = in->buttons;
    if (!choosing) return 0;
    /* button 4 on the COLORS page: the game starts, with the combination
       shown */
    if (pressed & 0x08) { silence(); ww3d_colours = csel; return 0; }
    /* the combination: joystick up / down (or left / right), one step a
       push */
    int jy = in->jy > 60 || in->jx > 60 ? 1 : in->jy < -60 || in->jx < -60 ? -1 : 0;
    if (jy && jy != last_jy) csel = (csel - 1 + 6 + jy) % 6 + 1;
    last_jy = jy;
    return 1;
}

/* COLORS at the top, the combination's number under it, and
   its preview in the middle of the screen, flat: a bit of web, the hawk,
   an enemy star, each in its colours (the six are in the README). Joystick
   up / down to change, button 4 to start. One text a sector at most */
static void colors_page(void)
{
    char b[16];
    /* COLORS in green, its number in red: the blue keeps only the
       signature and its part of the icons (with three texts there, a blue
       line ran past the end of its sector every turn, in simulation) */
    rtext(C_GREEN, "COLORS", 0, 11000, 1150, 1225, 1, 99, 7, 0, 127);
    snprintf(b, sizeof b, "%d", csel);
    rtext(C_RED, b, 0, 7000, 1440, 1400, 1, 99, 7, 0, 127);
    uint8_t lev[3][3]; ww3d_scheme_levels(csel - 1, lev);
    /* the three, as in the game: the web in miniature, and the hawk and an enemy drone read from the
       cartridge itself (the hawk's first picture, from its table at $1986,
       and the drone's list at $11B9: Draw_VLp lists), so they are the
       game's own drawings, nothing of them copied in this program */
    static int16_t seg[3][64][4]; static int nseg[3] = { -1, -1, -1 };
    if (nseg[0] < 0) {
        const uint8_t *r = ww3d_rom();
        /* the web: the game's own, in miniature, seen from the front as
           it is when the hawk stands at the bottom of it: its rings are an
           open half-octagon (vertices at (5,3), (4.25,1), (3,-1), (1,-3) and
           their mirror images, as the game draws them), each ring 1.67 times
           the next one in, and its 8 spokes from the centre through the
           vertices. 4680 wide */
        static const float VX[8] = { 5.0f, 4.25f, 3.0f, 1.0f, -1.0f, -3.0f, -4.25f, -5.0f };
        static const float VY[8] = { 3.0f, 1.0f, -1.0f, -3.0f, -3.0f, -1.0f, 1.0f, 3.0f };
        int n = 0;
        float f = 468.0f;
        for (int g = 0; g < 6; g++, f /= 1.67f)
            for (int k = 0; k < 7; k++) {
                seg[0][n][0] = (int16_t)(VX[k] * f); seg[0][n][1] = (int16_t)(VY[k] * f);
                seg[0][n][2] = (int16_t)(VX[k + 1] * f); seg[0][n][3] = (int16_t)(VY[k + 1] * f); n++;
            }
        for (int k = 0; k < 8; k++) {
            seg[0][n][0] = (int16_t)(VX[k] * f); seg[0][n][1] = (int16_t)(VY[k] * f);
            seg[0][n][2] = (int16_t)(VX[k] * 468.0f); seg[0][n][3] = (int16_t)(VY[k] * 468.0f); n++;
        }
        nseg[0] = n;
        unsigned lists[2] = { r ? (unsigned)((r[0x1986] << 8) | r[0x1987]) : 0, 0x11B9 };
        for (int q = 0; q < 2; q++) {
            int16_t (*o)[4] = seg[q + 1]; int m = 0;
            if (r && lists[q] >= 0x1000 && lists[q] < 0x1F00) {
                int x = 0, y = 0, minx = 0, maxx = 0, miny = 0, maxy = 0;
                unsigned a = lists[q];
                for (int k = 0; k < 60 && r[a] != 1 && m < 64; k++, a += 3) {
                    int dy = (int8_t)r[a + 1], dx = (int8_t)r[a + 2];
                    if (r[a] == 0xFF) { o[m][0] = (int16_t)x; o[m][1] = (int16_t)y; o[m][2] = (int16_t)(x + dx); o[m][3] = (int16_t)(y + dy); m++; }
                    x += dx; y += dy;
                    if (x < minx) minx = x; if (x > maxx) maxx = x; if (y < miny) miny = y; if (y > maxy) maxy = y;
                }
                /* centred, the larger side 3900 for the hawk, 2535 for the drone */
                int side = q ? 2535 : 3900;
                int w = maxx - minx, h = maxy - miny, big = w > h ? w : h; if (big < 1) big = 1;
                int cx = (minx + maxx) / 2, cy = (miny + maxy) / 2;
                for (int k = 0; k < m; k++)
                    for (int e = 0; e < 4; e += 2) {
                        o[k][e] = (int16_t)((o[k][e] - cx) * side / big);
                        o[k][e + 1] = (int16_t)((o[k][e + 1] - cy) * side / big);
                    }
            }
            if (q == 1 && m) {
                /* the drone: its branches narrower, as it looks on the
                   web, small (drawn this large, its inner corners made it
                   a fat cross): the inner corners pulled in towards the
                   centre, by a quarter (half was too thin) */
                int rmax = 1;
                for (int k = 0; k < m; k++)
                    for (int e = 0; e < 4; e += 2) { int rr = abs(o[k][e]) + abs(o[k][e + 1]); if (rr > rmax) rmax = rr; }
                for (int k = 0; k < m; k++)
                    for (int e = 0; e < 4; e += 2)
                        if ((abs(o[k][e]) + abs(o[k][e + 1])) * 10 < rmax * 7) { o[k][e] = (int16_t)(o[k][e] * 3 / 4); o[k][e + 1] = (int16_t)(o[k][e + 1] * 3 / 4); }
            }
            nseg[q + 1] = m;
        }
    }
    static const int X[3] = { -7600, 0, 7600 };
    const int Y = 0;
    for (int i = 0; i < 3; i++)
        for (int c = 0; c < 3; c++) {
            if (!lev[i][c]) continue;
            int zz = 127 * lev[i][c] / 16;
            for (int j = 0; j < nseg[i]; j++)
                for (int e = 0; e < 2; e++)
                    dl_add(&T->ph[e ? 3 + c : c], X[i] + seg[i][j][0], Y + seg[i][j][1], X[i] + seg[i][j][2], Y + seg[i][j][3], zz);
        }
}

void intro_compose(turn_t *t)
{
    T = t;
    if (choosing) colors_page();
}
