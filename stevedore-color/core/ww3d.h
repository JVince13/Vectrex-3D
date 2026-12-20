/* STEVEDORE (COLOR) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * ww3d.h - STEVEDORE (COLOR): platform independent core (the names are
 * WEB WARP (IN 3D)'s, from which it grew).
 *
 * The untouched Stevedore ROM (any build) runs in an emulated Vectrex (vxm_vecx.c).
 * Every beam segment it draws is captured, tagged with the game routine
 * that drew it (player, box, target, wall, text), given a colour, and
 * redrawn on the real Vectrex once per colour sector and per eye of the
 * 3D Imager wheel. Colour only: both eyes see the same flat picture.
 *
 * Coordinates: beam units centred on the screen, x to the right, y up,
 * about +-16500 horizontally and +-20500 vertically.
 * GPLv3 (the emulator core is derived from vecx, GPLv3).
 */
#ifndef WW3D_H
#define WW3D_H
#include <stdint.h>

/* wheel phases in the order they pass in front of the eyes, starting at
   the index: the right eye's three colour sectors, then the left eye's.
   Which colour each one is depends on the wheel (wheels.c): blue is
   always the first of an eye's three */
enum { PH_RB, PH_R2, PH_R3, PH_LB, PH_L2, PH_L3, PH_N };
#define PH_EYE(p)  ((p) >= PH_LB)          /* 0 = right, 1 = left */
/* a 3D Imager wheel: where each sector starts, in degrees of wheel turn
   after the index edge, and its colour (0 = blue, 1 = green, 2 = red) */
typedef struct {
    const char *name;
    uint16_t deg[PH_N + 1];
    uint8_t  chan[PH_N];
} wheel_t;
enum { WHEEL_NARROW, WHEEL_MINESTORM, WHEEL_N };
extern const wheel_t WHEELS[WHEEL_N];
extern const wheel_t *ww_wheel;                  /* the wheel in use */
extern int ww3d_wheel;                           /* its number (menu, ww3d.ini) */
void ww3d_set_wheel(int w);
#define WW_SECTOR_DEG (ww_wheel->deg)
#define PH_CHAN(p)  (ww_wheel->chan[(p)])        /* 0 = blue, 1 = green, 2 = red */
/* the sector of colour 'chan' for eye 'eye' (0 = right) */
#define PH_OF(e_, c_) (3 * (e_) + (ww_wheel->chan[0] == (c_) ? 0 : ww_wheel->chan[1] == (c_) ? 1 : 2))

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

/* rom = the player's Stevedore image (32K, 64K or 128K, untouched), bios = the
   8192-byte Vectrex system ROM ($E000-$FFFF).
   Returns 1 if ready, 0 if the cartridge is not Stevedore, 2 if the system
   ROM does not look like one. */
int  ww3d_init(const uint8_t *rom, unsigned romlen, const uint8_t *bios, psg_out_fn psg);
/* advance the game (or the presentation) by 'cycles' 1.5 MHz cycles */
void ww3d_run(uint32_t cycles, const input_t *in);
/* the six display lists of one wheel turn, from the latest picture */
void ww3d_compose(turn_t *t);

/* 0: the console starts (the title HYPERCHASE is shown); 1: "in 3D" and "and
   in COLOR" (the game waits); 2: the game */
int  ww3d_stage(void);
int  ww3d_title_ready(void);
int  ww3d_in_game(void);
int  ww3d_in_intro(void);
void ww3d_skip_intro(void);

/* relief intensity, 0 (flat: colour only) .. 10 (max); 8 = the tuned
   default. Scales every depth the game draws (not the presentation's) */
extern int ww3d_relief;
/* 1: no wheel: the plain game, 2D, one colour (green), no presentation */
extern int ww3d_flat;
/* for the menu's preview: the colours (levels 0..16, blue, green, red)
   of the road, the other cars and the player's car with wheel w */
void ww3d_wheel_levels(int w, uint8_t lev[3][3]);
/* one game picture per wheel turn: the platform calls ww3d_allow_frame()
   once a turn; ww3d_waiting() is 1 when that picture is done (the game then
   waits for the next turn) */
extern int ww3d_frame_lock;
void ww3d_allow_frame(void);
int  ww3d_waiting(void);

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
extern int ww3d_cart_started;        /* the cartridge's own code has run: its title page is over */
extern int ww3d_solved;              /* held on a solved board: the console waits */
extern int ww3d_solved_frac;         /* how far through its hold (0..1000) */
extern int ww3d_solved_ms;           /* how long it is held */
void ww3d_release(void);
void ww3d_hide(void);                 /* show nothing of the console until it has made 2 new pictures */              /* ... until the driver lets it go on */
extern int ww3d_text_prio;            /* dl_text: mark the items 'printed first' */

/* depth tuning (beam units of disparity) */
extern int ww_depth_far;      /* at the horizon (behind the screen) */
extern int ww_depth_conv_h;   /* this far below the horizon lies on the screen plane */
extern int ww_depth_max;
extern int ww3d_conv;          /* convergence -5..+5 (menu): + further into the screen, - towards the player */      /* clamp for what pops out */

/* debugging (hosts) */
int ww3d_dbg_state(void);
#endif
