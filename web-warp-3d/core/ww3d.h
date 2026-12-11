/* WEB WARS 3D/WEB WARP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * ww3d.h - WEB WARS 3D/WEB WARP 3D: platform independent core.
 *
 * The untouched Web Warp ROM runs in an emulated Vectrex (vxm_vecx.c).
 * Every beam segment it draws is captured, tagged with the game routine
 * that drew it, given a colour and a depth, and redrawn on the real Vectrex
 * once per colour sector and per eye of the 3D Imager wheel.
 * The presentation ("in 3D", "and in COLOR"), the text helpers and the
 * PiTrex driver are FORTRESS OF NARZOD 3D's, which grew out of this one.
 *
 * Coordinates: beam units centred on the screen, x to the right, y up,
 * about +-16500 horizontally and +-20500 vertically.
 * GPLv3 (the emulator core is derived from vecx, GPLv3).
 */
#ifndef WW3D_H
#define WW3D_H
#include <stdint.h>

/* wheel phases in the order they pass in front of the eyes, starting at
   the index: right eye blue, green, red, then left eye blue, green, red */
enum { PH_RB, PH_RG, PH_RR, PH_LB, PH_LG, PH_LR, PH_N };
#define PH_EYE(p)  ((p) >= PH_LB)          /* 0 = right, 1 = left */
#define PH_CHAN(p) ((p) % 3)               /* 0 = blue, 1 = green, 2 = red */
/* where each sector starts, in degrees of wheel turn after the index edge
   (Narrow Escape disc, as Vide models it: per eye blue 60, green 64,
   red 56 degrees, then 180 degrees black while the other eye sees) */
static const uint16_t WW_SECTOR_DEG[PH_N + 1] = { 0, 60, 124, 180, 240, 304, 360 };

typedef struct {
    int16_t x0, y0, x1, y1;   /* beam units, centred */
    uint8_t z;                /* brightness 0..127 */
    uint8_t b;                /* depth band 0 (flat) .. 3 (deepest or nearest), for the drawing order */
} line_t;

/* text in the console's raster font: one horizontal sweep per pixel row,
   as the console prints. 'fill' sweeps per pixel row give solid letters */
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
    uint8_t fast;             /* 1: each row reached from zero instead of the sweep back */
    char s[24];
} text_t;

#define MAXLINES 1200
typedef struct {
    line_t l[MAXLINES];
    int n;
    text_t t[MAXTEXT];
    int nt;
    int np;                 /* the first np lines (the hawk) are drawn first, always */
    int ns;
} dlist_t;

typedef struct {
    dlist_t ph[PH_N];
} turn_t;

typedef struct {
    uint8_t buttons;          /* joystick 1, bit0..3 = buttons 1..4, 1 = pressed */
    int8_t jx, jy;            /* joystick 1, -128..127 */
} input_t;

/* PSG writes of the emulated game, forwarded to the real sound chip.
   Registers 14/15 are never forwarded; in register 7 the caller must keep
   its own port direction bits (port A drives the wheel motor). */
typedef void (*psg_out_fn)(unsigned reg, unsigned val);

/* rom = the player's Web Warp image (8192 bytes, untouched), bios = the
   8192-byte Vectrex system ROM ($E000-$FFFF).
   Returns 1 if ready, 0 if the cartridge is not Web Warp, 2 if the system
   ROM does not look like one. */
int  ww3d_init(const uint8_t *rom, unsigned romlen, const uint8_t *bios, psg_out_fn psg);
/* advance the game (or the presentation) by 'cycles' 1.5 MHz cycles */
void ww3d_run(uint32_t cycles, const input_t *in);
/* the six display lists of one wheel turn, from the latest picture */
void ww3d_compose(turn_t *t);

/* 0: the console starts (the title WEB WARP is shown); 1: "in 3D" and "and
   in COLOR" (the game waits); 2: the game */
int  ww3d_stage(void);
int  ww3d_title_ready(void);
int  ww3d_in_game(void);
int  ww3d_in_intro(void);
void ww3d_skip_intro(void);

/* relief intensity, 0 (flat: colour only) .. 10 (max); 8 = the tuned
   default. Scales every depth the game draws (not the presentation's) */
extern int ww3d_relief;
extern int ww3d_conv;
const uint8_t *ww3d_rom(void);     /* the cartridge (for the COLORS page's drawings) */
extern char ww3d_title[24];          /* the cartridge's title (from its header) */
extern char ww3d_copy[24];           /* the console's copyright line of the cartridge (from its header) */          /* convergence -5..+5 (menu): + further into the screen, - towards the player */
/* 1: no wheel: the plain game, 2D, one colour (green), no presentation */
extern int ww3d_flat;
/* colours of web / hawk / enemies: 0 = they change every 20 creatures
   (AUTO), 1..6 = one of the six combinations, kept */
extern int ww3d_colours;
extern int ww3d_unlocked;
extern int ww3d_save_req;   /* settings to write now (the colour choice just opened): the platform clears it */   /* colour choice open (20 creatures in one game) */
/* the combination in use (0..5) and its three colours (levels 0..16,
   blue, green, red) for web, hawk, enemies: for the menu's preview */
int  ww3d_scheme_now(void);
void ww3d_scheme_levels(int scheme, uint8_t lev[3][3]);

extern int ww3d_last_counts[PH_N];
extern uint32_t ww3d_frames;

/* ---- shared with intro.c / font.c ---- */
void dl_add(dlist_t *d, int x0, int y0, int x1, int y1, int z);
void font_init(const uint8_t *bios);
void font_text(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z);
int  font_glyph_count(int c);
/* row r (0..6) of character c in the console's font (system ROM) */
uint8_t ww3d_font_row(const uint8_t *bios, char c, int r);
/* a text item in the sectors of colour lev[0..2] (blue, green, red, 0..16),
   both eyes, shifted by the disparity d (0 = on the screen) */
void dl_text(turn_t *t, const uint8_t lev[3], const char *s, int nchars, int x, int y,
             int cw, int ch, int fill, int rows, int d, int z);
/* hosts: turns the text items of a list into lines */
void ww3d_text_to_lines(dlist_t *d, const uint8_t *bios);
extern const uint8_t *ww3d_bios;
extern int ww3d_text_fast;            /* dl_text: mark the items 'fast' */
extern int ww3d_text_prio;            /* dl_text: mark the items 'printed first' */

/* depth tuning (beam units of disparity) */
extern int ww_depth_far;      /* at the web's vanishing point (behind the screen) */
extern int ww_depth_max;      /* clamp for what pops out */
extern int ww_depth_conv_s;   /* web scale (per mille of the rim) on the screen plane */
extern int ww_depth_hawk_s;   /* the hawk's scale (per mille), just in front of the rim */
extern int ww_depth_relief;   /* per mille of the web's slope kept inside an object */

/* debugging (hosts) */
int ww3d_dbg_state(void);
#endif
