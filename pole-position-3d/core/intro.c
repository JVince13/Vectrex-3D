/* POLE POSITION (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * intro.c - POLE POSITION (IN 3D)'s pages around the start of the cartridge:
 *  - the cartridge's title page, as the console shows it, typed in the
 *    console's own letters while the cartridge's own tune plays;
 *  - then the DISPLAY page: COLOR+ (the improved mountain: orange flanks,
 *    white snow) or 3D IMAGER BOX (all green, as on the box); joystick up /
 *    down to choose, button 4 starts the game. GPLv3.
 */
#include <math.h>
#include <string.h>
#include "intro.h"

static psg_out_fn psg;
void intro_init(psg_out_fn p) { psg = p; }

static uint8_t last_buttons;
static int choosing, sel, last_jy;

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
    rtext(C_GREEN, ww3d_copy, 0, -2600, 1152, 1050, 1, nchars, 7, 0, 127);
}

void intro_start(void)
{
    last_buttons = 0xFF;
    choosing = 1; sel = 0; last_jy = 0;               /* COLOR+ by default */
    silence();
}

int intro_run(uint32_t cycles, const input_t *in)
{
    (void)cycles;
    uint8_t pressed = (uint8_t)(in->buttons & ~last_buttons & 0x0F);
    if (last_buttons == 0xFF) pressed = 0;
    last_buttons = in->buttons;
    /* button 4: the game starts, with the choice shown */
    if (pressed & 0x08) { silence(); ww3d_style = sel == 0; return 0; }
    /* the arrow: joystick up / down, one step a push */
    int jy = in->jy > 60 ? 1 : in->jy < -60 ? -1 : 0;
    if (jy && jy != last_jy) sel ^= 1;
    last_jy = jy;
    return 1;
}

/* a text whose first letter starts at x (rtext centres its text) */
static void ltext(col_t c, const char *str, float x, float cy, float cw, float ch)
{
    float cx = x + ((float)strlen(str) - 1 + 8.0f / 18) * cw / 2;
    rtext(c, str, cx, cy, cw, ch, 1, 99, 7, 0, 127);
}

/* DISPLAY, in the top left quarter, its two choices under it and a
   green triangle pointing at the one chosen, which turns green too (the
   other is red); button 4 starts the game. One text in each colour
   (blue, green, red): all show every turn */
static void display_page(void)
{
    const float L = -11000, CW = 900, CH = 1100;
    const float Y0 = 11500, Y1 = 6500, Y2 = 2500;
    ltext(C_BLUE, "DISPLAY", L - 1600, Y0, 1150, 1225);
    /* the line the arrow points at in green, as the arrow; the other in
       red: all green = the choice, button 4 takes it */
    ltext(sel == 0 ? C_GREEN : C_RED, "COLOR+", L, Y1, CW, CH);
    ltext(sel == 1 ? C_GREEN : C_RED, "3D IMAGER BOX", L, Y2, CW, CH);
    /* the middle of the letters: the console's print puts them a little
       above the height asked (the arrow was seen too low) */
    float y = (sel == 0 ? Y1 : Y2) + 1020;   /* measured on the console (two photos, +850 too low, +1150 too high): the middle of the letters */
    int xa = (int)(L - 1500), xb = (int)(L - 500), h = 450;
    const col_t ca = C_GREEN;                         /* the arrow: green */
    for (int chn = 0; chn < 3; chn++) {
        int lev = chn == 0 ? ca.b : chn == 1 ? ca.g : ca.r;
        if (!lev) continue;
        for (int e = 0; e < 2; e++) {
            dlist_t *d = &T->ph[PH_OF(e, chn)];
            dl_add(d, xa, (int)y + h, xb, (int)y, 127);
            dl_add(d, xb, (int)y, xa, (int)y - h, 127);
            dl_add(d, xa, (int)y - h, xa, (int)y + h, 127);
        }
    }
}

void intro_compose(turn_t *t)
{
    T = t;
    if (choosing) display_page();
}
