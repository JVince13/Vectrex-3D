/* FORTRESS OF NARZOD (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/*
 * nz3d.h - FORTRESS OF NARZOD (IN 3D): platform independent core.
 *
 * The untouched Fortress of Narzod ROM runs in an emulated Vectrex (vxm.c).
 * Every beam segment it draws is captured, tagged with the game routine
 * that drew it, given a colour and a depth, and redrawn on the real Vectrex
 * once per colour sector and per eye of the 3D Imager wheel:
 *
 *   decor (roadway, gates, fortress, mountains) ... green
 *   guardians, spikers, war-birds and their shots ... blue
 *   the player's blaster and shots ................. red
 *   the killer (final boss) and its shots ........... red
 *   texts (score, LEVEL, messages) .................. red, flat (no depth)
 *
 * Coordinates: beam units centred on the screen, x to the right, y up,
 * about +-16500 horizontally and +-20500 vertically.
 * GPLv3 (the emulator core is derived from vecx, GPLv3).
 */
#ifndef NZ3D_H
#define NZ3D_H
#include <stdint.h>

/* wheel phases in the order they pass in front of the eyes, starting at
   the index: right eye blue, green, red, then left eye blue, green, red */
enum { PH_RB, PH_RG, PH_RR, PH_LB, PH_LG, PH_LR, PH_N };
#define PH_EYE(p)  ((p) >= PH_LB)          /* 0 = right, 1 = left */
#define PH_CHAN(p) ((p) % 3)               /* 0 = blue, 1 = green, 2 = red */

typedef struct {
    int16_t x0, y0, x1, y1;   /* beam units, centred */
    uint8_t z;                /* brightness 0..127 */
} line_t;

/* text in the console's raster font, as Web Warp (in 3D) draws it: one
   horizontal sweep per pixel row, the dots lit by the VIA shift register
   (the console's own way: crisp letters, no little strokes that wobble).
   'fill' sweeps per pixel row give solid ("surfaced") letters. */
#define MAXTEXT 12
typedef struct {
    int16_t x, y;             /* top-left corner, beam units (eye shift included) */
    int16_t cw, ch;           /* character cell */
    int16_t d;                /* horizontal shift for this eye (already in x) */
    uint8_t z;                /* brightness */
    uint8_t rows;             /* pixel rows drawn (of 7) in the last character */
    uint8_t fill;             /* sweeps per pixel row */
    uint8_t n;                /* characters */
    uint8_t prio;             /* 1: printed first in its sector, before every line (the score) */
    uint8_t fast;             /* 1: each row reached from zero instead of the
                                 sweep back (half the time, for long strings) */
    char s[24];
} text_t;

#define MAXLINES 1200
typedef struct {
    line_t l[MAXLINES];
    int n;
    text_t t[MAXTEXT];
    int nt;
    int np;                 /* the first np lines (the player's ship, the mountains) are drawn first, always */
    int ns;                 /* of which the first ns: the ship (before the texts; the mountains after them) */
} dlist_t;

typedef struct {
    dlist_t ph[PH_N];
} turn_t;

typedef struct {
    uint8_t buttons;          /* joystick 1, bit0..3 = buttons 1..4, 1 = pressed */
    int8_t jx, jy;            /* joystick 1, -128..127 (digital use: +-127) */
} input_t;

/* PSG writes of the emulated game, forwarded to the real sound chip.
   Registers 14/15 are never forwarded; in register 7 the caller must keep
   its own port direction bits (port A drives the wheel motor). */
typedef void (*psg_out_fn)(unsigned reg, unsigned val);

/* rom = the user's Fortress of Narzod image (4096 or 8192 bytes, untouched),
   bios = the 8192-byte Vectrex system ROM ($E000-$FFFF).
   Returns 1 if ready, 0 if the cartridge is not the expected one,
   2 if the system ROM is not the expected one. */
int nz3d_init(const uint8_t *rom, unsigned romlen, const uint8_t *bios, psg_out_fn psg);

/* advance the game (or the intro) by 'cycles' 1.5 MHz cycles of game time */
void nz3d_run(uint32_t cycles, const input_t *in);

/* build the six display lists of one wheel turn from the latest picture */
void nz3d_compose(turn_t *t);

/* depth tuning, in beam units of disparity (right-eye x minus left-eye x)
   at the bottom (near) and at the top (far) of the play field */
extern int nz3d_disp_near, nz3d_disp_far;

/* relief intensity, 0 (flat: colour only) .. 10 (max); 8 = the tuned
   default above. Scales every depth the game draws (not the intro's). */
extern int nz3d_relief;
extern int nz3d_conv;            /* -5..+5: the menu's convergence */
extern int nz3d_classic;
extern int nz3d_flat;
int nz3d_stage(void);
int nz3d_title_ready(void);
int nz3d_in_game(void);

/* 1 before the game (the console's start, the title page); skip: to the game */
int nz3d_in_intro(void);
void nz3d_skip_intro(void);

/* statistics of the last composed turn (lines per phase), for the logs */
extern int nz3d_last_counts[PH_N];

/* ---- shared with intro.c / font.c ---- */
void dl_add(dlist_t *d, int x0, int y0, int x1, int y1, int z);
void font_init(const uint8_t *bios);
/* draw a string with the console's own 5x7 font converted to strokes;
   (x, y) = top-left pixel, cw = character advance, pw = pixel pitch,
   ph = row pitch,
   disp = disparity (0 = on the screen plane), chan = 0 B / 1 G / 2 R */
void font_text(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z);
int font_glyph_count(int c);
/* row r (0..6) of character c in the console's font (system ROM) */
uint8_t nz3d_font_row(const uint8_t *bios, char c, int r);
/* a text item in the sectors of colour lev[0..2] (blue, green, red, 0..16),
   both eyes, shifted by the disparity d (0 = on the screen) */
void dl_text(turn_t *t, const uint8_t lev[3], const char *s, int nchars, int x, int y,
             int cw, int ch, int fill, int rows, int d, int z);
/* hosts: turns the text items of a list into lines */
void nz3d_text_to_lines(dlist_t *d, const uint8_t *bios);
extern const uint8_t *nz3d_bios;
extern int nz3d_text_fast;            /* dl_text: mark the items 'fast' */
extern int nz3d_text_prio;            /* dl_text: mark the items 'printed first' */
extern int nz3d_debug_raster;
#endif
