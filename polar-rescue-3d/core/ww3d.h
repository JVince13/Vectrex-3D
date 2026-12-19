/* POLAR RESCUE 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * ww3d.h - POLAR RESCUE 3D: platform independent core (the names are
 * WEB WARP 3D's, from which it grew through HYPERCHASE 3D and POLE
 * POSITION 3D 0.9).
 *
 * The untouched Polar Rescue ROM runs in an emulated Vectrex (vxm_vecx.c).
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
    uint8_t again;            /* 1: printed a second time at the same place: the same dots, twice the light (STAR SHIP 3D's messages) */
    uint8_t rowsel;           /* 0: its 7 rows of dots; 1: rows 1, 3, 5, 7 only; 2: rows 2, 4, 6 only (POLAR RESCUE 3D's launch message, its rows shared between two colours) */
    char s[24];
} text_t;

#define MAXLINES 1200
typedef struct {
    line_t l[MAXLINES];
    int n;
    text_t t[MAXTEXT];
    int nt;
    int np;                 /* the first np lines are drawn first, always */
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

/* Polar Rescue (1983, GCE): 8192 bytes, two versions known: CRC32 A7471784
   (BATTLE MODE / DOCKING MODE) and AD844645 (RED ALERT / DOCKING) */
#define PP_ROM_LEN 8192u
#define PP_CRC     0xAD844645u
/* rom = your own Polar Rescue image (8192 bytes, untouched), bios = the
   8192-byte Vectrex system ROM ($E000-$FFFF).
   Returns 1 if ready, 0 if the cartridge is not Polar Rescue, 2 if the
   system ROM does not look like one. */
int  ww3d_init(const uint8_t *rom, unsigned romlen, const uint8_t *bios, psg_out_fn psg);
/* advance the game (or the presentation) by 'cycles' 1.5 MHz cycles */
void ww3d_run(uint32_t cycles, const input_t *in);
/* the six display lists of one wheel turn, from the latest picture */
void ww3d_compose(turn_t *t);

/* 0: the console starts (the cartridge's title page is shown); 1: "in 3D" and "and
   in COLOR" (the game waits); 2: the game */
int  ww3d_stage(void);
int  ww3d_title_ready(void);
int  ww3d_in_game(void);
int  ww3d_msg_screen(void);     /* a message alone on the screen: hold the wheel steady */
int  ww3d_in_intro(void);
void ww3d_skip_intro(void);

/* relief intensity, 0 (flat: colour only) .. 10 (max); 8 = the tuned
   default. Scales every depth the game draws (not the presentation's) */
extern int ww3d_relief;
extern int ww3d_load_q8[3];   /* how full blue, green, red are (256 = full), set by the platform each turn */
extern int ww3d_style;        /* the mountain: 0 classic (green), 1 improved (orange flanks, white snow) */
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
extern int ww3d_conv;          /* convergence -5..+5 (menu): + further into the screen, - towards the player */
extern char ww3d_title[24];
extern char ww3d_copy[24];           /* the console's copyright line of the cartridge (from its header) */          /* the cartridge's title (from its header) */
uint32_t ww3d_rom_crc32(const uint8_t *d, unsigned n);
/* which version of the cartridge (0 POLAR RESCUE, 1 POLAR RESCUE RED
   ALERT), -1 if none */
int ww3d_rom_version(const uint8_t *d, unsigned n);
const char *ww3d_version_name(int v);
extern uint8_t ww3d_title_w;
extern uint32_t ww3d_frames;

/* ---- shared with intro.c / font.c ---- */
void dl_add(dlist_t *d, int x0, int y0, int x1, int y1, int z);
void font_init(const uint8_t *bios);
void font_text(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z);
void font_letters(turn_t *t, int chan, const char *s, int n, int x, int y, int adv, int cw, int ch, int disp, int z);
void font_text_rows(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z);   /* a message in the console's letters, row by row (font.c) */
void font_digits(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z);   /* the panel: vector digits */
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
extern int ww3d_text_rowsel;          /* dl_text: the rows printed (text_t.rowsel) */

/* depth tuning (beam units of disparity) */
extern int ww_depth_far;      /* the farthest (behind the screen): an object of size 0, the stars */
extern int ww_depth_conv_h;   /* an object of this size lies on the screen plane */
extern int ww_depth_max;      /* clamp for what pops out */

/* debugging (hosts) */
int ww3d_dbg_state(void);
#endif
