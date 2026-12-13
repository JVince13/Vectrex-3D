/* STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * STAR TREK 3D/STAR SHIP 3D - core: emulation glue, capture, classification, depth,
 * colours and the 6-sector stereo renderer. See ww3d.h and docs/ROM-MAP.md.
 * Its common parts are POLE POSITION 3D 0.9's (github.com/JVince13/vectrex-3D),
 * grown out of HYPERCHASE 3D and WEB WARP 3D.
 * GPLv3.
 */
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "ww3d.h"
#include "vxm_vecx.h"
#include "e6809.h"
#include "intro.h"

int ww_optimize = 1;   /* rewrite the sector lists for speed (picture unchanged) */
int ww_hud_strokes = 1;  /* the panel in strokes (see render_game) */

/* colours inside this file: 2 bits per wheel colour (0..3) */
typedef uint8_t col_t;
#define RGB(r, g, b) ((col_t)((r) | ((g) << 2) | ((b) << 4)))
#define COL_R(c) ((c) & 3)
#define COL_G(c) (((c) >> 2) & 3)
#define COL_B(c) (((c) >> 4) & 3)
#define C_RED    RGB(3, 0, 0)
#define C_GREEN  RGB(0, 3, 0)
#define C_BLUE   RGB(0, 0, 3)
#define C_YELLOW RGB(3, 3, 0)
#define C_WHITE  RGB(3, 3, 3)
/* mixed colours: the same line drawn in several sectors of the same eye
   (same disparity, same relief); levels as in HYPERCHASE 3D */
#define C_VIOLET RGB(2, 0, 3)      /* blue with some red */
#define C_ORANGE RGB(3, 2, 0)      /* red with green, less than yellow (HYPERCHASE 3D's) */
#define C_CYAN   RGB(0, 3, 3)      /* green and blue, both full: the messages */
#define C_SKY    RGB(0, 2, 3)      /* sky blue: blue with some green */
#define C_MAGENTA RGB(3, 0, 3)     /* strong violet: blue and red at full */

int ww3d_relief = 8;        /* 0..10, from the menu */
int ww3d_conv = 0;          /* -5..+5, from the menu: the whole game moved back (+) or forward (-), CONV_STEP a step */
#define CONV_STEP 300
int ww3d_flat = 0;          /* no wheel: plain 2D game, green */
int ww3d_last_counts[PH_N];
uint32_t ww3d_frames;
/* Star Ship runs at its own pace (about 33 pictures a second), and each
   wheel turn shows its latest picture */
int ww3d_frame_lock = 0;
static int stage = 0;       /* 0 console start + title, 1 presentation, 2 game */
static int title_go = 0;    /* the console's title page (the cartridge's header) is up */
char ww3d_title[24];        /* the cartridge's title, read from its header */
char ww3d_copy[24];         /* the console's copyright line of the cartridge (its header's first string, 'g GCE 1983') */
uint8_t ww3d_title_w = 0x50; /* the width of the title's letters, from the header */

extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
extern unsigned e6809_get_x(void);
extern unsigned e6809_get_u(void);
extern void vecx_t2_expire(void);
extern unsigned e6809_get_y(void);
extern unsigned e6809_get_d(void);
extern unsigned vecx_scale(void);
int ww3d_load_q8[3] = { 128, 128, 128 };   /* how full blue, green, red are (set by the platform each turn) */
int ww3d_style = 1;                        /* (Pole Position's mountain; unused here) */

/* depth: HYPERCHASE 3D's, as strong as FORTRESS OF NARZOD 3D: the horizon
   +3200 (behind the screen), the bottom of the screen (the player's car)
   -3100 (in front of it). The screen plane lies this far below the horizon */
/* depth: an object of the game grows as it comes nearer (its size byte,
   7,Y, sets the scale of its lists: the picture's size is proportional to
   it, so it is proportional to 1/distance and the disparity is linear in
   it). Size 0: far behind the screen (+3200, as the horizon of HYPERCHASE
   3D and POLE POSITION 3D); size 40: on the screen; bigger: in front of
   it, down to -3300 (the same limits as the other 3D games) */
int ww_depth_far    = 3200;   /* size 0, the far stars */
int ww_depth_conv_h = 40;     /* this size lies on the screen plane (Narzod's strength, the author's choice; the convergence of the menu moves it all) */
int ww_depth_max    = 3000;   /* the nearest an object may come: just behind the sight */

/* ===================================================================== */
/*  object categories                                                    */
/* ===================================================================== */
enum { K_STAR, K_CROSS, K_LASER, K_TORP, K_STREAM, K_HIT, K_GAUGE, K_ENEMY, K_TEXT, K_OTHER, K_N };

/* drawing call sites of the original program: the cartridge address of the
   JSR into the system routine that drew (see doc/ROM-MAP.md). The objects
   of the course table are recognised by their record, not by their site */
typedef struct { uint16_t lo, hi; uint8_t k; } site_t;
#define NO_SITE 0xFFFFu            /* a site this version of the game does not have */

/* the versions of the cartridge: the same game was sold as STAR SHIP and
   as STAR TREK: THE MOTION PICTURE. STAR SHIP and the STAR TREK dump [a1]
   are one program (only the title differs); the usual STAR TREK dump ("STAR
   TREK - THE GAME") is another build of it: the same code, moved, its
   variables elsewhere, and no PAUSE (button 1 does nothing there). Each has
   its own map of the addresses the port listens to (see doc/ROM-MAP.md) */
typedef struct {
    const char *name;
    uint32_t crc;
    site_t   sites[6];
    uint16_t cart_start;           /* the first instruction after the header */
    uint16_t new_game;             /* a game begins (after the PLAYER / GAME page) */
    uint16_t obj_call, obj_back;   /* JSR [B,X] of the object loop (Y = the record); back in the loop */
    uint16_t shot_made;            /* STA 1,X: a shot is made (X) by a ship (Y) */
    uint16_t boss_made, ship_made; /* the flagship, another ship, made in slot X */
    uint16_t boss_lists, boss_list, boss_star;   /* the flagship: its 6 fixed lists begin, one of them, the star lines */
    uint16_t hole, hole_back1, hole_back2;       /* the black hole, and back from it */
    uint16_t gauge, star;          /* an energy bar (U past its level), one star */
    uint16_t beams_lo, hull_lo, door_lo, door_hi; /* the supply ship's parts */
    uint16_t page_site;            /* the PLAYER / GAME page */
    uint16_t score_site, ships_site;
    uint16_t msg[5];               /* READY CAPTAIN and SECTOR (from RAM), SECTOR, REPLAY, the hidden credit, PAUSE */
    uint16_t obj_tab, ram_sector, ram_round;
    uint8_t  no_demo;              /* STAR TREK - THE GAME: no demonstration after the PLAYER / GAME page (see on_pc) */
} romver_t;

static const romver_t VERSIONS[] = {
    { "STAR SHIP", 0x7967A8CBu,
      { { 0x0323, 0x0336, K_STAR }, { 0x0344, 0x0353, K_LASER }, { 0x035B, 0x0367, K_TORP },
        { 0x0372, 0x0380, K_CROSS }, { 0x03D1, 0x03EA, K_GAUGE }, { 0x0407, 0x041B, K_HIT } },
      0x001C, 0x0049, 0x0581, 0x0583, 0x06DE, 0x07CC, 0x075F, 0x0AFE, 0x0B0E, 0x0B15,
      0x0CB9, 0x0319, 0x01A4, 0x03E3, 0x032D, 0x0BCF, 0x0C08, 0x0C24, 0x0C57,
      0x0042, 0x03A4, 0x03CA, { 0x00E1, 0x020F, 0x0147, 0x015B, 0x0462 },
      0xC8E4, 0xC8AE, 0xC8B5 },
    /* the STAR TREK dump [a1]: STAR SHIP's program under another title */
    { "STAR TREK", 0x563F846Bu,
      { { 0x0323, 0x0336, K_STAR }, { 0x0344, 0x0353, K_LASER }, { 0x035B, 0x0367, K_TORP },
        { 0x0372, 0x0380, K_CROSS }, { 0x03D1, 0x03EA, K_GAUGE }, { 0x0407, 0x041B, K_HIT } },
      0x001C, 0x0049, 0x0581, 0x0583, 0x06DE, 0x07CC, 0x075F, 0x0AFE, 0x0B0E, 0x0B15,
      0x0CB9, 0x0319, 0x01A4, 0x03E3, 0x032D, 0x0BCF, 0x0C08, 0x0C24, 0x0C57,
      0x0042, 0x03A4, 0x03CA, { 0x00E1, 0x020F, 0x0147, 0x015B, 0x0462 },
      0xC8E4, 0xC8AE, 0xC8B5 },
    /* STAR TREK - THE GAME */
    { "STAR TREK - THE GAME", 0x3768D8C3u,
      { { 0x0333, 0x0346, K_STAR }, { 0x035B, 0x036C, K_LASER }, { 0x0373, 0x037F, K_TORP },
        { 0x038B, 0x0399, K_CROSS }, { 0x03E6, 0x0400, K_GAUGE }, { 0x041F, 0x0436, K_HIT } },
      0x0027, 0x0054, 0x0585, 0x0587, 0x06DA, 0x07CC, 0x075B, 0x0B16, 0x0B27, 0x0B2F,
      0x0CDD, 0x0323, 0x0188, 0x03F8, 0x033D, 0x0BEB, 0x0C29, 0x0C47, 0x0C7B,
      0x0051, 0x03B8, 0x03DE, { 0x00F8, 0x020A, 0x015A, NO_SITE, NO_SITE },
      0xC8EF, 0xC8B4, 0xC8A8, 1 },
};
#define N_VERSIONS (int)(sizeof VERSIONS / sizeof VERSIONS[0])
static const romver_t *M = &VERSIONS[0];

int ww3d_rom_version(const uint8_t *d, unsigned n)
{
    if (n < PP_ROM_LEN) return -1;
    uint32_t c = ww3d_rom_crc32(d, PP_ROM_LEN);
    for (int i = 0; i < N_VERSIONS; i++) if (VERSIONS[i].crc == c) return i;
    return -1;
}
const char *ww3d_version_name(int v) { return v >= 0 && v < N_VERSIONS ? VERSIONS[v].name : "?"; }

/* the objects (table $C8E4, 12 bytes each; byte 1 its type, dispatched at
   $0581 through the table $0D53): two kinds of enemy ships, the boss, the
   supply ship, and the enemies' two kinds of shots (made at $06C2 where
   the shooter is: type 4 from a ship of type 0, type 5 from the others,
   either from the boss) */
enum { T_FIGHTER = 0, T_BOSS = 1, T_FIGHTER2 = 2, T_SUPPLY = 3, T_SHOT4 = 4, T_SHOT5 = 5 };
#define OBJ_TAB ((unsigned)M->obj_tab)
#define OBJ_N   11
static uint8_t shot_from[OBJ_N];       /* per slot: the type of the ship that fired it, + 1 (0: unknown) */
/* the flagship's mines: each in a strong colour of its own, drawn when it
   is made (the author's choice) */
static const col_t MINE_POOL[7] = { RGB(3,0,0), RGB(0,3,0), RGB(0,0,3), RGB(3,3,0), RGB(3,0,3), RGB(0,3,3), RGB(3,3,3) };
static uint8_t mine_col[OBJ_N];
static uint32_t mine_rng = 0xC0FFEEu;
/* the flagship (type 1, routine $0ADD): 6 lists of 6 strokes from its
   centre ($0F34, drawn @0B0E), then 4 turned copies of $0F7C (@0B43).
   Lists 0 and 1: the circle of the reactor at the back; strokes 2.1 and
   4.1: the central triangle; 2.4, 3.2-3.4 and 4.4, 5.2-5.4: the long
   triangles on the wings; the rest: the base */
static uint8_t boss_part = 0xFF, boss_k = 0;
#define BOSS_STAR 0xF0

/* colours, Narrow Escape wheel (the author's choices) */
#define COL_STAR     C_WHITE      /* the stars */
#define COL_SIGHT    C_YELLOW     /* the sight */
#define COL_LASER    C_WHITE      /* the shots at the enemies (the author's choice) */
#define COL_CRACK    C_WHITE      /* the broken screen when the ship is hit */
#define COL_TORP     C_YELLOW     /* the beam of button 2 */
#define COL_HOLE     C_SKY        /* the black hole (the tunnel of squares, $C8D8): sky blue, flat (the author's choice) */
#define COL_SUPPLY   C_GREEN      /* the supply ship (type 3) ... */
#define COL_DOOR     C_YELLOW     /* ... its door, which moves around it (the author's choice) */
#define COL_DOCK     C_YELLOW     /* ... the beams while it refuels the player */
/* the enemy flagship (type 1), shot at from behind: its base in a strong
   colour drawn at random each time one is made, never yellow nor white
   (its triangles and its reactor), nor pure green (cyan stays), nor twice
   the same (the author's choice) ... */
static const col_t BOSS_POOL[4] = { RGB(3,0,0), RGB(0,0,3), RGB(3,0,3), RGB(0,3,3) };
static uint8_t boss_ci = 0;
static uint8_t boss_new = 1;   /* the next flagship takes a new colour: at the start of a game, and once one is shot down */
static uint32_t boss_rng = 0xB055u;
#define COL_BOSS     BOSS_POOL[boss_ci]
#define COL_TRI      C_WHITE      /* ... its three isosceles triangles (one central, one on each wing) ... */
#define COL_REACTOR  C_YELLOW     /* ... and its reactor at the back: the circle and the turning star lines */
static col_t boss_colour(uint8_t idx)
{
    if (idx == BOSS_STAR) return COL_REACTOR;
    int part = idx >> 3, k = idx & 7;
    if (part == 0 || part == 1) return COL_REACTOR;
    if ((part == 2 || part == 4) && k == 1) return COL_TRI;
    if ((part == 2 || part == 4) && k == 4) return COL_TRI;
    if ((part == 3 || part == 5) && k >= 2 && k <= 4) return COL_TRI;
    return COL_BOSS;
}

/* the enemies: one colour per shape, drawn at random for each sector (the
   same shape has the same colour all through a sector), the shapes of a
   sector always in different colours, all of them strong ones */
static const col_t ENEMY_POOL[5] = { C_RED, C_GREEN, C_BLUE, C_MAGENTA, C_CYAN };
/* which sectors of the disc each colour of the pool uses (bit 0 red,
   1 green, 2 blue) */
static const uint8_t POOL_SECT[5] = { 1, 2, 4, 5, 6 };
static uint8_t enemy_perm[3];
static unsigned perm_key = 0xFFFFu;
/* the two enemy ships of a sector: two colours that share no sector of the
   disc (the author's rule: if one has blue, the other none; the same for red
   and green), so that each sector draws one kind of enemy ship and its
   shots, never both: red / green, red / blue, red / cyan, green / blue,
   green / magenta. [2] is a fall-back for a shot of unknown origin */
static uint32_t col_rng = 0x5EED1234u;   /* mixed with the console's time: each game draws anew */
static void sector_colours(unsigned key)
{
    if (key == perm_key) return;
    perm_key = key;
    /* drawn when the sector begins (the first time one of its ships is
       drawn), at random, the contrast rule kept (the author's choice) */
    col_rng ^= (uint32_t)cyc_total * 2654435761u + key;
    uint32_t r = col_rng * 2654435761u + 0x9E3779B9u; col_rng = r;
    r = r * 1103515245u + 12345u;
    uint8_t a = (uint8_t)((r >> 16) % 5u);
    uint8_t cand[4]; int n = 0;
    for (uint8_t i = 0; i < 5; i++) if (!(POOL_SECT[a] & POOL_SECT[i])) cand[n++] = i;
    r = r * 1103515245u + 12345u;
    uint8_t b = cand[(r >> 16) % (uint32_t)n];
    r = r * 1103515245u + 12345u;
    if ((r >> 16) & 1) { uint8_t t = a; a = b; b = t; }   /* either ship may have either colour */
    enemy_perm[0] = a; enemy_perm[1] = b; enemy_perm[2] = a;
}
static col_t ship_colour(int type, unsigned key)
{
    sector_colours(key);
    switch (type) {
    case T_FIGHTER:  return ENEMY_POOL[enemy_perm[0]];
    case T_FIGHTER2: return ENEMY_POOL[enemy_perm[1]];
    case T_BOSS:     return COL_BOSS;
    case T_SUPPLY:   return COL_SUPPLY;
    default:         return ENEMY_POOL[enemy_perm[2]];
    }
}
/* type, site of the drawing, sector key, shooter (+1, shots only) */
static col_t enemy_colour(int type, unsigned site, unsigned key, unsigned from)
{
    switch (type) {
    case T_BOSS:                                   /* see boss_colour */
        return COL_BOSS;
    case T_SUPPLY:                                 /* beams @0BCF-0C07, hull @0C08-0C23, door @0C24-0C56 */
        if (site >= M->beams_lo && site < M->hull_lo) return COL_DOCK;
        if (site >= M->door_lo && site < M->door_hi) return COL_DOOR;
        return COL_SUPPLY;
    case T_SHOT4: case T_SHOT5:                    /* a shot: the colour of the ship that fired it */
        if (from == T_BOSS + 1) return C_RED;      /* (the flagship's mines: see mine_col) */
        if (from) return ship_colour((int)from - 1, key);
        return ship_colour(type == T_SHOT4 ? T_FIGHTER : T_FIGHTER2, key);
    default:
        return ship_colour(type, key);
    }
}

/* the energy bars (shield, lasers; full = $FF): blue, yellow from half,
   red from a quarter */
static col_t gauge_colour(unsigned v)
{
    if (v <= 0x3F) return C_RED;
    if (v <= 0x7F) return C_YELLOW;
    return C_BLUE;
}

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* drawing call number in the frame */
    uint16_t site;
    uint8_t type;          /* object: its type */
    uint8_t sc;            /* object: its size (7,Y); else the scale of the list */
    uint8_t idx;           /* star: its number */
    uint8_t pad;
    uint16_t key;          /* object: its sector (colours); bar: its level */
    uint8_t from;          /* shot: the type of its shooter + 1 */
    uint8_t pad2;
} cseg_t;

#define MAXSEG 1400
typedef struct {
    cseg_t s[MAXSEG];
    int n;
    uint8_t ok;
    uint8_t title;         /* the console's title page */
    uint8_t msg;           /* a message screen: READY CAPTAIN, SECTOR... and nothing of the game */
    unsigned long long cyc; /* the console's time when it was complete */
    /* strings printed by the system's Print_Str this frame: the dots it
       draws are turned back into one raster text item */
    struct { uint16_t obj; uint16_t site; uint16_t u; uint8_t n; char s[24]; } tx[16];
    int ntx;
} cframe_t;

static cframe_t fr[2];
static int fr_build = 0;           /* frame being captured */
FILE *ww_dump = 0;
int ww_txtdbg = 0;                 /* host: print the captured strings */
static long fr_no = 0;
static int fr_show = -1;           /* last complete frame */
static unsigned cur_site = 0;
static uint8_t restart_req = 0;    /* the program has jumped to the console's cold start */
static unsigned prev_pc = 0;
static uint16_t cur_obj = 0;
/* the object being drawn (its record Y), or the torpedo stream */
static int     in_obj = 0, in_stream = 0;
static uint8_t cur_type = 0, cur_size = 0, star_no = 0;
static uint16_t cur_key = 0, gauge_val = 0;
static uint8_t  cur_from = 0, cur_mine = 0;
static char    ships_str[3]; static uint8_t ships_pend = 0;   /* Print_Ships' string */
static uint8_t  in_cart_boot = 0;
static uint32_t frames_allowed = 0, frames_done = 0;

static const uint8_t *g_rom;
static psg_out_fn g_psg;

#define CART_END   0x1000          /* 4 KB cartridge */

static uint8_t site_kind(unsigned site)
{
    for (unsigned i = 0; i < sizeof M->sites / sizeof M->sites[0]; i++)
        if (site >= M->sites[i].lo && site < M->sites[i].hi) return M->sites[i].k;
    return K_OTHER;
}

static int capturing(void) { return in_cart_boot || (stage == 0 && title_go); }

static void frame_done(void)
{
    cframe_t *f = &fr[fr_build];
    f->ok = 1; f->title = (uint8_t)!in_cart_boot; f->cyc = cyc_total;
    f->msg = 0;
    for (int i = 0; i < f->ntx; i++) { unsigned st = f->tx[i].site; if (st == M->msg[0] || st == M->msg[1] || st == M->msg[2] || st == M->msg[3]) f->msg = 1; }
    if (ww_dump) { fprintf(ww_dump, "F %ld %d %llu\n", fr_no, f->n, cyc_total); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %04X %d %d %d %04X %d\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].site, f->s[i].k, f->s[i].type, f->s[i].sc, f->s[i].key, f->s[i].from); }
    fr_no++;
    if (in_cart_boot) { ww3d_frames++; frames_done++; }
    fr_show = fr_build;
    fr_build ^= 1;
    fr[fr_build].n = 0;
    fr[fr_build].ntx = 0;
    fr[fr_build].ok = 0;
    cur_obj = 0; star_no = 0;
}

static void on_pc(unsigned pc, unsigned s)
{
    (void)s;
    pc &= 0xffff;
    unsigned from = prev_pc; prev_pc = pc;
    if (pc < CART_END) {
        cur_site = pc;
        if (pc == M->cart_start) {
            if (!in_cart_boot) {
                in_cart_boot = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0;
                /* the cartridge starts: the presentation, while it waits there.
                   A new game also comes back to $0049, never here: the
                   cartridge goes straight on, so does the port */
                if (stage < 2 || restart_req) { restart_req = 0; stage = ww3d_flat ? 2 : 1; if (stage == 1) intro_start(); }
            }
        } else if (pc == M->obj_call) {                                 /* JSR [B,X]: an object, Y = its record */
            unsigned y = e6809_get_y() & 0xffff;
            cur_type = (uint8_t)read8_bus(y + 1); cur_size = (uint8_t)read8_bus(y + 7);
            if (cur_type == T_BOSS && (read8_bus(y) & 0x80)) boss_new = 1;   /* exploding: shot down */
            cur_key = (uint16_t)(read8_bus(M->ram_sector) | (read8_bus(M->ram_round) << 8));   /* sector, round */
            { unsigned sl = (y - OBJ_TAB) / 12u; cur_from = (y >= OBJ_TAB && sl < OBJ_N) ? shot_from[sl] : 0; cur_mine = (y >= OBJ_TAB && sl < OBJ_N) ? mine_col[sl] : 0; }
            boss_part = 0xFF;
            in_obj = 1; in_stream = 0;
        } else if (pc == M->shot_made) {                                 /* STA 1,X: a shot is made (X) by a ship (Y) */
            unsigned x = e6809_get_x() & 0xffff, y = e6809_get_y() & 0xffff, sl = (x - OBJ_TAB) / 12u;
            if (x >= OBJ_TAB && sl < OBJ_N) {
                shot_from[sl] = (uint8_t)(read8_bus(y + 1) + 1);
                mine_rng = mine_rng * 1103515245u + 12345u + (uint32_t)cyc_total;
                uint8_t mc = (uint8_t)((mine_rng >> 16) % 7u);
                if (mc == mine_col[sl]) mc = (uint8_t)((mc + 1u) % 7u);   /* not the same as the last one in this slot */
                mine_col[sl] = mc;
            }
        } else if (pc == M->new_game) {                                   /* a new game: the next flagship takes a new colour */
            boss_new = 1;
            /* STAR TREK - THE GAME reads the buttons as the PLAYER / GAME
               page ends: none pressed (the page timed out) and it plays a
               demonstration, the controller ignored, until a button
               restarts the console. Here the button that skips the
               presentation is kept from the console until let go, so the
               page always timed out: the game looked stuck after NEXT
               SECTOR. Button 4, the one that starts a game, is shown to it */
            if (M->no_demo && !read8_bus(0xC811)) write8_bus(0xC811, 0x08);
        } else if (pc == M->boss_lists) {                                   /* the flagship's 6 fixed lists begin */
            boss_part = 0xFF;
        } else if (pc == M->boss_list) {                                   /* one of them */
            boss_part = (uint8_t)(boss_part + 1u); boss_k = 0;
        } else if (pc == M->boss_star) {                                   /* the turning star lines of its reactor */
            boss_part = 0xFE;
        } else if (pc == M->boss_made) {                                 /* the flagship is made: a new colour only if the last one
                                                          was shot down (or a new game began), then as any ship */
            if (boss_new) {
                boss_rng = boss_rng * 1103515245u + 12345u + (uint32_t)cyc_total;
                uint8_t c = (uint8_t)((boss_rng >> 16) % 3u);
                boss_ci = (uint8_t)((boss_ci + 1u + c) % 4u);   /* one of the three others */
                boss_new = 0;
            }
            unsigned x = e6809_get_x() & 0xffff, sl = (x - OBJ_TAB) / 12u;
            if (x >= OBJ_TAB && sl < OBJ_N) shot_from[sl] = 0;
        } else if (pc == M->ship_made) {                                 /* a ship is made in slot X: not a shot */
            unsigned x = e6809_get_x() & 0xffff, sl = (x - OBJ_TAB) / 12u;
            if (x >= OBJ_TAB && sl < OBJ_N) shot_from[sl] = 0;
        } else if (pc == M->obj_back) {                                   /* back in the object loop */
            in_obj = 0;
        } else if (pc == M->hole) {                                   /* the black hole ($C8D8) */
            in_stream = 1; in_obj = 0;
        } else if (pc == M->hole_back1 || pc == M->hole_back2) {                      /* ... back from it */
            in_stream = 0;
        } else if (pc == M->gauge) {                                   /* an energy bar: U is past its level */
            gauge_val = (uint16_t)read8_bus((e6809_get_u() - 1u) & 0xffff);
        } else if (pc == M->star) {                                   /* one star */
            star_no++;
        }
        return;
    }
    if (pc == 0xF000 && in_cart_boot && from < CART_END) {  /* the program restarts the console */
        in_cart_boot = 0; restart_req = 1;
        stage = 0; title_go = 0;
        return;
    }
    if (pc == 0xF393) {                      /* Print_Ships: its string is built on the stack, and the
                                                calls before Print_Str write over it: kept from here */
        unsigned d = e6809_get_d();
        unsigned a = (d >> 8) & 0xff, b = d & 0xff;
        ships_str[0] = (char)((b > 9 ? 0x3C : b) + 0x30); ships_str[1] = '-'; ships_str[2] = (char)a;
        ships_pend = 1;
    }
    if (pc == 0xF495) {                      /* Print_Str (also from Print_Str_d, _yx, _hwyx, Print_List, Print_Ships) */
        unsigned u = e6809_get_u() & 0xffff;
        /* the console prints the cartridge's title page (its strings are
           in the cartridge): from here its tune plays and the page is shown */
        if (!in_cart_boot && stage == 0 && !title_go && u < CART_END) { title_go = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0; }
        if (!capturing()) { ships_pend = 0; return; }
        cframe_t *f = &fr[fr_build];
        cur_obj++;
        if (f->ntx < 16) {
            int n = 0;
            if (ships_pend) { memcpy(f->tx[f->ntx].s, ships_str, 3); n = 3; }
            else while (n < 23) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; f->tx[f->ntx].s[n++] = (char)ch; }
            f->tx[f->ntx].obj = cur_obj; f->tx[f->ntx].n = (uint8_t)n; f->tx[f->ntx].site = (uint16_t)cur_site; f->tx[f->ntx].u = (uint16_t)u;
            if (n) f->ntx++;
        }
        ships_pend = 0;
        return;
    }
    if (from >= CART_END && pc != 0xF192) return;
    switch (pc) {
    case 0xF192:                             /* Wait_Recal: frame complete */
        if (capturing()) {
            frame_done();
            if (ww3d_frame_lock && stage == 2 && in_cart_boot) vecx_t2_expire();
        }
        break;
    case 0xF410: case 0xF3BC: case 0xF2D5: case 0xF46E:   /* vector list draws */
    case 0xF40E: case 0xF3B7: case 0xF3B1: case 0xF3AD: case 0xF3DF:
    case 0xF3D6: case 0xF3DA: case 0xF3D8: case 0xF40C: case 0xF3B5:
    case 0xF3DD: case 0xF2C1:
    case 0xF373: case 0xF378: case 0xF37A: case 0xF38A: case 0xF393:   /* text */
        cur_obj++;
        break;
    }
}

static void on_vec(long x0, long y0, long x1, long y1, unsigned char z)
{
    cframe_t *f = &fr[fr_build];
    if (f->n >= MAXSEG || z == 0 || !capturing()) return;   /* the console's own boot screen is not shown */
    cseg_t *c = &f->s[f->n++];
    c->x0 = (int16_t)(x0 - ALG_MAX_X / 2);  c->y0 = (int16_t)(ALG_MAX_Y / 2 - y0);
    c->x1 = (int16_t)(x1 - ALG_MAX_X / 2);  c->y1 = (int16_t)(ALG_MAX_Y / 2 - y1);
    c->z = z; c->site = (uint16_t)cur_site;
    c->obj = cur_obj; c->type = 0; c->idx = 0; c->pad = 0; c->key = 0; c->from = 0; c->pad2 = 0;
    c->sc = (uint8_t)vecx_scale();
    if (!in_cart_boot) c->k = K_TEXT;
    else if (in_obj) { c->k = K_ENEMY; c->type = cur_type; c->sc = cur_size; c->key = cur_key; c->from = cur_from; }
    else if (in_stream) c->k = K_STREAM;
    else c->k = site_kind(cur_site);
    if (c->k == K_STAR) c->idx = star_no;
    if (c->k == K_ENEMY && cur_type == T_BOSS) {
        if (boss_part == 0xFE) c->idx = BOSS_STAR;
        else if (boss_part < 6) c->idx = (uint8_t)(boss_part << 3 | (boss_k < 7 ? boss_k++ : 7));
        else c->idx = 0x10;                        /* an explosion: the base's colour */
    }
    if (c->k == K_ENEMY && (cur_type == T_SHOT4 || cur_type == T_SHOT5) && cur_from == T_BOSS + 1) c->idx = (uint8_t)(0x80 | cur_mine);
    if (c->k == K_GAUGE) c->key = gauge_val;
}

static void on_psg(unsigned r, unsigned v)
{
    static int live = 0;
    if (!g_psg || r >= 14) return;
    if (stage != 2 && !(stage == 0 && title_go)) { live = 0; return; }   /* its title tune is heard, nothing before */
    if (!live) {
        /* heard again: the sound chip first gets every register the console
           set meanwhile */
        live = 1;
        for (unsigned i = 0; i < 14; i++) if (i != r) g_psg(i, snd_regs[i] & 0xff);
    }
    g_psg(r, v);
}

/* ===================================================================== */
/*  depth                                                                 */
/* ===================================================================== */
static int disparity_size(int s)
{
    float d = ww_depth_far * (1.0f - (float)s / (float)ww_depth_conv_h);
    if (d < -ww_depth_max) d = (float)-ww_depth_max;
    if (d > ww_depth_far) d = (float)ww_depth_far;
    return (int)d;
}
/* the sight is on the window of the cockpit: the nearest thing of all, out
   of the screen (Narzod's limit, -3300); nothing else comes nearer than
   ww_depth_max. The lasers leave the guns (the corners, in front, just
   behind the window) and go into space, through the sight, far behind */
#define D_SIGHT (-3300)
#define D_STARS  3600                 /* the stars: behind everything else (the farthest object of the game: +3200) ... */
#define D_STARS_NEAR 3100             /* ... a third of them on a plane a little forward */
#define D_GUN   (-3000)               /* the lasers at the corners of the screen */
#define D_SHOT    1600                /* ... and at the centre, far behind the screen */
static int disparity_laser(int x, int y)
{
    float rx = (float)abs(x) / 16000.0f, ry = (float)abs(y) / 20000.0f;
    float r = rx > ry ? rx : ry; if (r > 1) r = 1;
    return (int)(D_SHOT + (D_GUN - D_SHOT) * r);
}
/* ===================================================================== */
/*  renderer                                                             */
/* ===================================================================== */
static void emit(turn_t *t, col_t c, int x0, int y0, int x1, int y1, int d0, int d1, int z)
{
    for (int p = 0; p < PH_N; p++) {
        int lev = PH_CHAN(p) == 0 ? COL_B(c) : PH_CHAN(p) == 1 ? COL_G(c) : COL_R(c);
        if (!lev) continue;
        dlist_t *L = &t->ph[p];
        if (L->n >= MAXLINES) continue;
        int s = PH_EYE(p) ? -1 : 1;            /* right eye +d/2, left eye -d/2 */
        line_t *l = &L->l[L->n++];
        l->x0 = (int16_t)(x0 + s * d0 / 2); l->y0 = (int16_t)y0;
        l->x1 = (int16_t)(x1 + s * d1 / 2); l->y1 = (int16_t)y1;
        int zz = z * lev / 3; if (zz > 127) zz = 127;
        l->z = (uint8_t)zz;
        int dm = abs(d0) > abs(d1) ? abs(d0) : abs(d1);
        l->b = (uint8_t)(dm * 4 / 1900 > 3 ? 3 : dm * 4 / 1900);
    }
}

static void emit_text(turn_t *t, col_t c, const text_t *tt)
{
    for (int p = 0; p < PH_N; p++) {
        int lev = PH_CHAN(p) == 0 ? COL_B(c) : PH_CHAN(p) == 1 ? COL_G(c) : COL_R(c);
        if (!lev) continue;
        dlist_t *L = &t->ph[p];
        if (L->nt >= MAXTEXT) continue;
        text_t *o = &L->t[L->nt++];
        *o = *tt;
        int zz = tt->z * lev / 3; if (zz > 127) zz = 127;
        o->z = (uint8_t)zz;
    }
}

/* the dots of one Print_Str, back to a raster text item: the rows are the
   distinct y of its dots, a dot is the shortest dash, a character cell is
   18 dots (the system's print loop), and the left edge is found from the
   leftmost lit pixel of the string in the font. Characters that lie
   outside the screen (a message scrolling in) are left out: the beam
   never goes there */
#define SCREEN_X 16000
static int tfd_x0;       /* text_from_dots: where the printed string's first character stands (before any is left out) */
static int text_from_dots(const cframe_t *f, int ti, text_t *tt)
{
    uint16_t obj = f->tx[ti].obj;
    int n = f->tx[ti].n, cnt = 0, minx = 1 << 30, ytop = -(1 << 30), ybot = 1 << 30, dot = 1 << 30, z = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->obj != obj) continue;
        int x0 = c->x0 < c->x1 ? c->x0 : c->x1, len = abs(c->x1 - c->x0);
        if (c->y0 != c->y1) continue;
        if (x0 < minx) minx = x0;
        if (c->y0 > ytop) ytop = c->y0;
        if (c->y0 < ybot) ybot = c->y0;
        if (len > 0 && len < dot) dot = len;
        if (c->z > z) z = c->z;
        cnt++;
    }
    if (cnt < 2 || dot >= (1 << 30)) return 0;
    int first = -1, last = -1, lmin = 1 << 30;
    for (int r = 0; r < 7; r++) {
        int any = 0;
        for (int k = 0; k < n; k++) {
            uint8_t b = ww3d_font_row(rom, f->tx[ti].s[k], r);
            for (int j = 0; j < 8; j++) if (b & (0x80 >> j)) { any = 1; if (k * 18 + j < lmin) lmin = k * 18 + j; }
        }
        if (any) { if (first < 0) first = r; last = r; }
    }
    if (lmin >= (1 << 30) || last <= first) return 0;
    int pitch = (ytop - ybot) / (last - first);
    if (pitch <= 0) return 0;
    /* spaces at either end print nothing: leave them out */
    int a = 0, b = n;
    while (a < b && f->tx[ti].s[a] == ' ') a++;
    while (b > a && f->tx[ti].s[b - 1] == ' ') b--;
    int x0 = minx - lmin * dot, cw = 18 * dot;
    tfd_x0 = x0;
    /* and the characters off the screen */
    while (a < b && x0 + a * cw < -SCREEN_X) a++;
    while (b > a && x0 + b * cw > SCREEN_X) b--;
    while (a < b && f->tx[ti].s[a] == ' ') a++;
    while (b > a && f->tx[ti].s[b - 1] == ' ') b--;
    if (a >= b) return 0;
    memset(tt, 0, sizeof *tt);
    tt->x = (int16_t)(x0 + a * cw);
    tt->y = (int16_t)(ytop + (first + 1) * pitch);
    tt->cw = (int16_t)cw;
    tt->ch = (int16_t)(7 * pitch);
    tt->z = (uint8_t)z; tt->rows = 7; tt->fill = 1; tt->n = (uint8_t)(b - a);
    memcpy(tt->s, f->tx[ti].s + a, (size_t)(b - a));
    return 1;
}

/* the game's messages, drawn in strokes (see render_game) */
static int is_message(unsigned site) { for (int i = 0; i < 5; i++) if (site == M->msg[i]) return 1; return 0; }
/* the texts' colours: no sector of the Narrow Escape wheel has room for
   more than two or three printed strings besides its lines, so they are
   shared out: blue holds only the road, green the mountains, red the
   player's car (the heaviest) */
/* the message scrolling to the left (PREPARE TO QUALIFY / RACE): the game
   moves it a few dots each of its frames, about 39 a second, and once its
   first letter has gone off the left it prints the string from the next
   letter, one letter further right. The wheel shows 22 pictures a second:
   it moved one frame's step, then two, and at the left edge the first
   letter came and went. Its place is followed by where the whole message
   would start (the position less one letter per letter dropped), shown
   where it is at the moment of drawing, and the letters off the screen are
   left out from that place, the same way every picture */
static int msg_x0[12];
static void scroll_place(const cframe_t *f, text_t *tt, int ti, int x0)
{
    /* followed from its steady speed: near the left edge the place read
       from its dots is no longer right (the first letter is drawn partly
       off the screen) and swung back and forth by most of a letter */
    static double ax, v; static unsigned long long ac, last_c; static int nref;
    const int cw = tt->cw;
    if (f->cyc != last_c) {                             /* a new frame of the game */
        last_c = f->cyc;
        double pred = nref >= 2 ? ax + v * (double)(f->cyc - ac) : ax;
        if (x0 > -14000) {                              /* the place read from the dots is good */
            if (nref == 0 || f->cyc < ac || f->cyc - ac > 400000 || fabs((double)x0 - pred) > 1500) { ax = x0; ac = f->cyc; nref = 1; }
            else {
                double nv = ((double)x0 - ax) / (double)(f->cyc - ac);
                if (nv < 0) { v = nref >= 2 ? (v * 3 + nv) / 4 : nv; nref = 2; }
                ax = x0; ac = f->cyc;
            }
        }
    }
    double xs = x0;
    if (nref >= 2 && cyc_total >= ac) xs = ax + v * (double)(cyc_total - ac);
    else if (nref == 1) xs = ax;
    /* the letters on the screen, from that place */
    const char *str = f->tx[ti].s; int n = f->tx[ti].n, a = 0, b = n;
    while (a < b && (xs + a * cw < -SCREEN_X || str[a] == ' ')) a++;
    while (b > a && (xs + b * cw > SCREEN_X || str[b - 1] == ' ')) b--;
    if (a >= b) { tt->n = 0; return; }
    tt->x = (int16_t)(xs + a * cw);
    tt->n = (uint8_t)(b - a); memcpy(tt->s, str + a, (size_t)(b - a)); tt->s[b - a] = 0;
}
/* the console's title page, flat, where the console prints it: the
   cartridge's title in blue, the console's copyright line in green (as
   HYPERCHASE 3D), a next line (if any) in red. A fourth
   string does not fit: at 22 turns a second the three sectors of an eye
   print about 16 ms of text, the four lines need 17.5 ms, and every line
   blinked by turns. Three lines are shown steadily; further ones are left
   out (measured in the simulation: no text put off) */
static void render_title(const cframe_t *f, turn_t *t)
{
    int other = 0;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt;
        if (!text_from_dots(f, ti, &tt)) continue;
        tt.z = 127;          /* full brightness (the console prints the title dim), as HYPERCHASE 3D */
        col_t c;
        if (f->tx[ti].u == 0x0011) {
            c = C_BLUE;
            /* centred on the screen (as BERZERK IN COLOR): the header places
               the title where the console's tune leaves it, off centre */
            tt.x = (int16_t)(-((tt.n - 1) * tt.cw + tt.cw * 8 / 18) / 2);
        }
        else { if (other >= 2) continue; c = other++ ? C_RED : C_GREEN; }
        emit_text(t, c, &tt);
    }
}


/* the texts' colours: a printed string takes about 2.3 ms of its sector,
   so they are shared out (measured with host/pitrex_sim.c): the score
   green, the ships left blue, the messages blue (they come between two
   lives, when nobody fires); red, the narrowest sector, prints nothing */
static col_t text_colour(unsigned site)
{
    if (site == M->score_site) return C_GREEN;    /* the score, top centre */
    if (site == M->ships_site) return C_BLUE;     /* the ships left, bottom centre (red is the narrowest sector, green has the score) */
    return C_BLUE;                                /* READY CAPTAIN, SECTOR, PLAYER / GAME, PAUSE ... (the author's choice) */
}

static col_t seg_colour(const cseg_t *c)
{
    switch (c->k) {
    case K_STAR:   return COL_STAR;
    case K_CROSS:  return COL_SIGHT;
    case K_LASER:  return COL_LASER;
    case K_HIT:    return COL_CRACK;
    case K_TORP:   return COL_TORP;
    case K_STREAM: return COL_HOLE;
    case K_GAUGE:  return gauge_colour(c->key);
    case K_ENEMY:
        if (c->type == T_BOSS) return boss_colour(c->idx);
        if (c->idx & 0x80) return MINE_POOL[c->idx & 7];          /* a mine of the flagship */
        return enemy_colour(c->type, c->site, c->key, c->from);   /* an explosion: the colour of what explodes */   /* an explosion: the colour of what explodes */
    default:       return C_YELLOW;
    }
}

/* the depth of a list drawn at the scale of the VIA (the torpedo, the
   stream): the torpedo is drawn at twice the size byte of an object */
static int disparity_scale(int sc) { return disparity_size(sc / 3); }

static void render_game(const cframe_t *f, turn_t *t)
{
    /* printed strings: one raster item each instead of their dots, on the
       screen plane, the score and the ships printed first in their sector */
    static uint16_t txt_stamp[512]; static uint16_t tstamp = 0; tstamp++;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt;
        if (ww_txtdbg) { fprintf(stderr, "tx site %04X u %04X:", f->tx[ti].site, f->tx[ti].u); for (int q = 0; q < 24; q++) fprintf(stderr, " %02X", read8_bus((unsigned)(f->tx[ti].u + q))); fprintf(stderr, "\n"); }
        txt_stamp[f->tx[ti].obj & 511] = tstamp;        /* its dots are never drawn as lines */
        if (!text_from_dots(f, ti, &tt)) continue;
        unsigned st = f->tx[ti].site;
        /* every text every turn (READY CAPTAIN, SECTOR... come when nothing
           else is drawn), but the ships left: in the blue sector, the
           fullest, it yields its turn when the enemies need it */
        tt.prio = (uint8_t)(st != M->ships_site);
        if (st != M->score_site && st != M->ships_site) tt.z = 127;   /* the messages at full brightness */
        col_t tc = text_colour(st);
        /* READY CAPTAIN, SECTOR, REPLAY, PAUSE: printed as the console prints
           them, in sky blue (the author's idea): sky blue is the same print in
           the blue sector and in the green one, so the message is printed
           twice each turn for each eye instead of once (a second print did
           not fit in the blue alone). Printed once, in blue, it looked
           switched off on the console */
        if (is_message(st)) tc = C_SKY;
        /* the PLAYER / GAME page prints four strings: in blue the four did
           not fit and two blinked; its two numbers go to green */
        if (st == M->page_site && tt.n && tt.s[0] >= '0' && tt.s[0] <= '9') tc = C_GREEN;
        emit_text(t, ww3d_flat ? C_GREEN : tc, &tt);
    }
    /* two passes: the sight first (drawn first in its sector, every turn,
       whatever the rest needs), then everything else */
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
        for (int i = 0; i < f->n; i++) {
            const cseg_t *c = &f->s[i];
            if ((c->k == K_CROSS) != (pass == 0)) continue;
            if (txt_stamp[c->obj & 511] == tstamp) continue;       /* drawn as text */
            if (c->k == K_TEXT) continue;                          /* a text the capture missed: never as dots */
            int d0, d1;
            col_t col = seg_colour(c);
            switch (c->k) {
            case K_STAR:                                 /* the farthest of all; about a third a little forward (the author's choice) */
                d0 = d1 = (c->idx % 3u == 0) ? D_STARS_NEAR : D_STARS;
                break;
            case K_CROSS:
                d0 = d1 = D_SIGHT;
                break;
            case K_LASER:                                /* from the guns to the sight */
                d0 = disparity_laser(c->x0, c->y0); d1 = disparity_laser(c->x1, c->y1);
                break;
            case K_TORP:
                d0 = d1 = disparity_scale(c->sc);
                break;
            case K_STREAM:                               /* the black hole: one flat plane, as in 2D (the author's choice) */
                d0 = d1 = 0;
                break;
            case K_ENEMY:
                if (c->type == T_SUPPLY) d0 = d1 = 1200;             /* the supply ship keeps its size: behind the screen */
                else if (c->type == T_SHOT5) d0 = d1 = disparity_size(c->sc / 4);   /* its lists are drawn at a quarter of its size byte */
                else d0 = d1 = disparity_size(c->sc);
                break;
            case K_HIT:                                  /* the broken window: where the sight is */
                d0 = d1 = D_SIGHT;
                break;
            default:                                     /* the bars: on the screen */
                d0 = d1 = 0;
                break;
            }
            if (ww3d_flat) { col = C_GREEN; d0 = d1 = 0; }       /* no wheel: one colour, no relief */
            else {
                /* convergence (menu): the whole game, not the bars on the
                   screen, moved back or forward by the same amount, so the
                   order of the depths stays (the sight the nearest) */
                int cv = c->k == K_GAUGE ? 0 : ww3d_conv * CONV_STEP;
                d0 = (d0 + cv) * ww3d_relief / 8; d1 = (d1 + cv) * ww3d_relief / 8;
            }
            emit(t, col, c->x0, c->y0, c->x1, c->y1, d0, d1, c->z);
        }
    }
}

/* ===================================================================== */
/*  sequencing                                                           */
/* ===================================================================== */
uint32_t ww3d_rom_crc32(const uint8_t *d, unsigned n)
{
    uint32_t c = 0xffffffffu;
    for (unsigned i = 0; i < n; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
    }
    return ~c;
}

int ww3d_stage(void) { return stage; }
/* the console's title page is up AND its first picture is complete: the
   PiTrex holds the cartridge there (silent) while the wheel settles. Held
   as soon as the page began (its first string), it was held before it had
   drawn anything: a black screen for the whole wait, then the page and its
   tune at once */
int ww3d_title_ready(void) { return title_go && fr_show >= 0 && fr[fr_show].title; }
int ww3d_in_game(void) { return stage == 2 && in_cart_boot; }
/* the game shows a message alone (READY CAPTAIN, SECTOR...): the platform
   holds the wheel steady, as in the presentation */
int ww3d_msg_screen(void) { return stage == 2 && in_cart_boot && fr_show >= 0 && fr[fr_show].msg; }
int ww3d_in_intro(void) { return stage < 2; }
void ww3d_skip_intro(void) { stage = 2; }
void ww3d_allow_frame(void) { frames_allowed = frames_done + 1u; }   /* never more than one picture ahead */
int ww3d_waiting(void) { return ww3d_frame_lock && stage == 2 && in_cart_boot && (int32_t)(frames_done - frames_allowed) >= 0; }

void ww3d_wheel_levels(int w, uint8_t lev[3][3])
{
    (void)w;
    const col_t c3[3] = { COL_LASER, C_MAGENTA, COL_SIGHT };      /* the lasers, an enemy, the sight */
    for (int i = 0; i < 3; i++) { lev[i][0] = (uint8_t)(COL_B(c3[i]) * 16 / 3); lev[i][1] = (uint8_t)(COL_G(c3[i]) * 16 / 3); lev[i][2] = (uint8_t)(COL_R(c3[i]) * 16 / 3); }
}

int ww3d_init(const uint8_t *game, unsigned romlen, const uint8_t *bios, psg_out_fn psg)
{
    int v = ww3d_rom_version(game, romlen);
    if (v < 0) return 0;
    M = &VERSIONS[v];
    if (!bios || (((unsigned)bios[0x1FFE] << 8) | bios[0x1FFF]) < 0xE000u) return 2;
    g_rom = game; g_psg = psg;
    memset(cart, 0, sizeof cart);
    memcpy(cart, game, PP_ROM_LEN);           /* the image is used as is */
    memcpy(rom, bios, 8192);
    /* the title, from the cartridge's header (its first title line) */
    { int n = 0; while (n < (int)sizeof ww3d_title - 1 && !(game[0x11 + n] & 0x80)) { ww3d_title[n] = (char)game[0x11 + n]; n++; } ww3d_title[n] = 0; }
    ww3d_title_w = game[0x0E];      /* the width of its letters ($50 STAR SHIP, $40 STAR TREK - THE GAME) */
    { int n = 0; while (n < (int)sizeof ww3d_copy - 1 && !(game[n] & 0x80)) { ww3d_copy[n] = (char)game[n]; n++; } ww3d_copy[n] = 0; }
    font_init(rom);
    intro_init(psg);
    e6809_pc_hook = on_pc;
    vec_hook = on_vec;
    psg_hook = on_psg;
    vecx_reset();
    /* a warm start (the console's own flag, $CBFE = $7321, as after the reset
       button): its VECTREX screen and jingle are skipped, the cartridge
       starts at once */
    vecx_ram()[0x3FE] = 0x73; vecx_ram()[0x3FF] = 0x21;
    in_cart_boot = 0; restart_req = 0; fr_show = -1; fr[0].n = fr[1].n = 0;
    frames_allowed = frames_done = 0;
    memset(shot_from, 0, sizeof shot_from);
    stage = 0; title_go = 0;
    return 1;
}

static void feed_input(const input_t *in)
{
    /* PSG port A bits 0-3 = joystick 1 buttons, active low */
    snd_regs[14] = (snd_regs[14] & 0xf0) | (~in->buttons & 0x0f);
    alg_jch0 = (unsigned)(128 + in->jx);
    alg_jch1 = (unsigned)(128 + in->jy);
}

void ww3d_run(uint32_t cycles, const input_t *in)
{
    static int hold_buttons;
    static const input_t none = { 0, 0, 0 };
    if (stage == 1) {                          /* the presentation; the game waits */
        if (!intro_run(cycles, in)) { stage = 2; hold_buttons = 1; frames_allowed = frames_done; }
        return;
    }
    if (stage == 0) {
        /* before the title page: not shown, not heard, run fast; the
           title page and its tune: at their own pace */
        feed_input(&none); vecx_emu(title_go ? (long)cycles : (long)cycles * 6); return;
    }
    /* the button that skipped the presentation must not also answer the
       game: nothing until it is let go */
    if (hold_buttons && !(in->buttons & 0x0f)) hold_buttons = 0;
    feed_input(hold_buttons ? &none : in);
    /* one picture per turn: the game stops at the end of its picture until
       the next turn allows another (short steps, so it stops right there) */
    while (cycles > 0) {
        if (ww3d_waiting()) return;
        uint32_t c = cycles > 400u ? 400u : cycles;
        vecx_emu((long)c);
        cycles -= c;
    }
}

static void ww3d_optimize(turn_t *t);
void ww3d_compose(turn_t *t)
{
    for (int p = 0; p < PH_N; p++) t->ph[p].n = t->ph[p].nt = t->ph[p].np = t->ph[p].ns = 0;
    /* the cartridge's own title page, where the console prints it (title
       blue, copyright lines green and red): render_title */
    if (stage == 0) { if (title_go && fr_show >= 0 && fr[fr_show].title) { render_title(&fr[fr_show], t);
#ifdef PITREX_SIM
        { static int once; if (!once++) fprintf(stderr, "TITLE first shown\n"); }
#endif
        } goto out; }
    if (stage == 1) { intro_compose(t); goto out; }
    if (restart_req) goto out;      /* the console restarts: the presentation comes again when the cartridge starts */
    if (fr_show < 0 || fr[fr_show].title) goto out;
    render_game(&fr[fr_show], t);
out:
    if (ww_optimize) ww3d_optimize(t);
    for (int p = 0; p < PH_N; p++) ww3d_last_counts[p] = t->ph[p].n;
}

int ww3d_dbg_state(void) { return (int)(frames_done & 0xffff) | stage << 16; }

/* ===================================================================== */
/*  drawing order (FORTRESS OF NARZOD 3D's)                              */
/* ===================================================================== */
/* Lines that cost a whole positioning and show nothing: a zero-length line
   on a corner some other line already reaches, and the same segment drawn
   twice. Isolated dots (shots, stars) are kept. Done over [lo, hi), the
   order kept */
/* Lines kept so far (not dots), by where they start; the dots kept so far;
   the ends of the lines that are not dots: each in a table by the square
   of the screen it falls in (so a look-up compares a handful of lines
   instead of all of them) */
#define PB 256
static inline int pbk(int cx, int cy) { return (cx + cy * 17) & (PB - 1); }
static line_t pr_kept[MAXLINES + 1];
static int16_t pr_head[PB], pr_next[MAXLINES + 1]; static int pr_n;
static int16_t pd_x[MAXLINES], pd_y[MAXLINES], pd_next[MAXLINES], pd_head[PB]; static int pd_n;
static int16_t pe_head[PB], pe_next[2 * MAXLINES], pe_line[2 * MAXLINES], pe_x[2 * MAXLINES], pe_y[2 * MAXLINES]; static int pe_n;
static uint8_t pe_dead[MAXLINES];
static int isdot(const line_t *b) { return abs(b->x1 - b->x0) <= 8 && abs(b->y1 - b->y0) <= 8; }
static void pr_put(const line_t *b)
{
    if (pr_n > MAXLINES) return;
    int h = pbk(b->x0 >> 4, b->y0 >> 4);
    pr_kept[pr_n] = *b; pr_next[pr_n] = pr_head[h]; pr_head[h] = (int16_t)pr_n; pr_n++;
}
static void pd_put(const line_t *b)
{
    if (pd_n >= MAXLINES) return;
    int h = pbk(b->x0 >> 4, b->y0 >> 4);
    pd_x[pd_n] = b->x0; pd_y[pd_n] = b->y0; pd_next[pd_n] = pd_head[h]; pd_head[h] = (int16_t)pd_n; pd_n++;
}
/* a line kept before with its start within 8 of (sx, sy), its end within 8
   of (ex, ey) and drawn at least as bright */
static int pr_seen(int sx, int sy, int ex, int ey, int z)
{
    for (int cx = (sx - 8) >> 4; cx <= (sx + 8) >> 4; cx++)
        for (int cy = (sy - 8) >> 4; cy <= (sy + 8) >> 4; cy++)
            for (int q = pr_head[pbk(cx, cy)]; q >= 0; q = pr_next[q]) {
                const line_t *b = &pr_kept[q];
                if (abs(b->x0 - sx) <= 8 && abs(b->y0 - sy) <= 8 && abs(b->x1 - ex) <= 8 && abs(b->y1 - ey) <= 8 && b->z >= z) return 1;
            }
    return 0;
}
static int pd_seen(int x, int y)
{
    for (int cx = (x - 8) >> 4; cx <= (x + 8) >> 4; cx++)
        for (int cy = (y - 8) >> 4; cy <= (y + 8) >> 4; cy++)
            for (int q = pd_head[pbk(cx, cy)]; q >= 0; q = pd_next[q])
                if (abs(pd_x[q] - x) <= 8 && abs(pd_y[q] - y) <= 8) return 1;
    return 0;
}
static int pe_seen(int x, int y)
{
    for (int cx = (x - 60) >> 6; cx <= (x + 60) >> 6; cx++)
        for (int cy = (y - 60) >> 6; cy <= (y + 60) >> 6; cy++)
            for (int q = pe_head[pbk(cx, cy)]; q >= 0; q = pe_next[q])
                if (!pe_dead[pe_line[q]] && abs(pe_x[q] - x) <= 60 && abs(pe_y[q] - y) <= 60) return 1;
    return 0;
}
static int dl_prune_range(dlist_t *d, int lo, int hi)
{
    line_t *l = d->l;
    int o = lo;
    /* the same segment drawn before (either way round), or a dot on the end
       of a line: looked up in the tables. It used to compare every pair: on
       the console the whole turn's composition took 3.7 ms, most of it
       here, and it ran just before the left eye's blue, whose road was then
       cut short. Same result, line for line, as the pairwise comparison
       (what stands before 'lo' as it now is, what comes after as it was) */
    for (int q = 0; q < PB; q++) pr_head[q] = pd_head[q] = pe_head[q] = -1;
    pr_n = pd_n = pe_n = 0;
    for (int j = 0; j < d->n; j++) {
        const line_t *b = &l[j];
        pe_dead[j] = 0;
        if (isdot(b)) { if (j < lo) pd_put(b); continue; }
        if (j < lo) pr_put(b);
        for (int e = 0; e < 2; e++) {
            int x = e ? b->x1 : b->x0, y = e ? b->y1 : b->y0, h = pbk(x >> 6, y >> 6);
            pe_line[pe_n] = (int16_t)j; pe_x[pe_n] = (int16_t)x; pe_y[pe_n] = (int16_t)y;
            pe_next[pe_n] = pe_head[h]; pe_head[h] = (int16_t)pe_n; pe_n++;
        }
    }
    for (int i = lo; i < hi; i++) {
        const line_t *a = &l[i];
        int dot = isdot(a), drop;
        if (dot) drop = pd_seen(a->x0, a->y0) || pe_seen(a->x0, a->y0);
        else drop = pr_seen(a->x0, a->y0, a->x1, a->y1, a->z) || pr_seen(a->x1, a->y1, a->x0, a->y0, a->z);
        if (!drop) {
            if (o != i) l[o] = l[i];
            if (dot) pd_put(&l[o]); else pr_put(&l[o]);
            o++;
        } else { pe_dead[i] = 1; l[i].x0 = l[i].x1 = l[i].y0 = l[i].y1 = (int16_t)0x7FFF; }
    }
    return o;
}
static void dl_prune(dlist_t *d)
{
    if (d->n > 400) return;
    int np = d->np < d->n ? d->np : d->n;
    int n0 = d->n;
    int a = dl_prune_range(d, 0, np);
    int o = a;
    int b = dl_prune_range(d, np, n0);
    for (int i = np; i < b; i++) d->l[o++] = d->l[i];
    d->np = d->ns = a; d->n = o;
}

/* chains (each line starting where the previous ended) drawn nearest first,
   reversed when their far end is nearer; by depth band: order +1 the flat
   first, -1 the deep first. Next to the edge with the other eye (start of
   blue, end of red) only what has little relief is drawn */
#define MAXCH 600
static void dl_order(dlist_t *d, int order)
{
    static line_t src[MAXLINES];
    static int16_t cs_[MAXCH + 1];
    static uint8_t used[MAXCH], band[MAXCH];
    line_t *L = d->l + d->np;
    int n = d->n - d->np; if (n < 3) return;
    memcpy(src, L, (size_t)n * sizeof(line_t));
    int nc = 0;
    for (int i = 0; i < n && nc < MAXCH; i++)
        if (i == 0 || abs(src[i].x0 - src[i - 1].x1) > 40 || abs(src[i].y0 - src[i - 1].y1) > 40) cs_[nc++] = (int16_t)i;
    if (nc >= MAXCH) return;
    cs_[nc] = (int16_t)n;
    memset(used, 0, (size_t)nc);
    for (int c = 0; c < nc; c++) {
        int b = 0;
        for (int i = cs_[c]; i < cs_[c + 1]; i++) if (src[i].b > b) b = src[i].b;
        band[c] = (uint8_t)(order > 0 ? b : order < 0 ? 3 - b : 0);
    }
    int cx = 0, cy = 0, o = 0, cur_band = 0;
    for (int k = 0; k < nc; k++) {
        int best = -1, rev = 0; long bd = 0x7FFFFFFF;
        for (;;) {
            int any = 0;
            for (int c = 0; c < nc; c++) if (!used[c] && band[c] == cur_band) { any = 1; break; }
            if (any || cur_band >= 3) break;
            cur_band++;
        }
        for (int c = 0; c < nc; c++) {
            if (used[c] || band[c] != cur_band) continue;
            const line_t *a = &src[cs_[c]], *b = &src[cs_[c + 1] - 1];
            long da = labs(a->x0 - cx) > labs(a->y0 - cy) ? labs(a->x0 - cx) : labs(a->y0 - cy);
            long db = labs(b->x1 - cx) > labs(b->y1 - cy) ? labs(b->x1 - cx) : labs(b->y1 - cy);
            if (da < bd) { bd = da; best = c; rev = 0; }
            if (db < bd) { bd = db; best = c; rev = 1; }
        }
        if (best < 0) break;
        used[best] = 1;
        if (!rev) for (int i = cs_[best]; i < cs_[best + 1]; i++) L[o++] = src[i];
        else for (int i = cs_[best + 1] - 1; i >= cs_[best]; i--) {
            line_t l = src[i];
            L[o].x0 = l.x1; L[o].y0 = l.y1; L[o].x1 = l.x0; L[o].y1 = l.y0; L[o].z = l.z; L[o].b = l.b; o++;
        }
        cx = L[o - 1].x1; cy = L[o - 1].y1;
    }
}

/* collinear pieces that touch, one after the other in a list, become one
   line (the picture is the same: same ends, same brightness). Pole
   Position draws its hills, its cars and the snow of its mountain in many
   short aligned strokes: a third of the lines go. Done over [lo, hi) */
static int dl_merge_range(line_t *l, int lo, int hi)
{
    int m = lo;
    for (int i = lo; i < hi; i++) {
        if (m > lo) {
            line_t *p = &l[m - 1];
            if (p->z == l[i].z && abs(p->x1 - l[i].x0) <= 24 && abs(p->y1 - l[i].y0) <= 24) {
                long ax = p->x1 - p->x0, ay = p->y1 - p->y0;
                long bx = l[i].x1 - l[i].x0, by = l[i].y1 - l[i].y0;
                long cr = ax * by - ay * bx, dot = ax * bx + ay * by;
                long la = labs(ax) + labs(ay), lb = labs(bx) + labs(by);
                /* same direction within about 1.5 degrees, neither a dot */
                if (la > 8 && lb > 8 && dot > 0 && labs(cr) * 40 < la * lb) {
                    p->x1 = l[i].x1; p->y1 = l[i].y1; if (l[i].b > p->b) p->b = l[i].b; continue;
                }
            }
        }
        l[m++] = l[i];
    }
    return m;
}
static void dl_merge(dlist_t *d)
{
    int np = d->np < d->n ? d->np : d->n, n0 = d->n;
    int a = dl_merge_range(d->l, 0, np);
    int o = a;
    int b = dl_merge_range(d->l, np, n0);
    for (int i = np; i < b; i++) d->l[o++] = d->l[i];
    d->np = d->ns = a; d->n = o;
}

static void ww3d_optimize(turn_t *t)
{
    /* the game only: the presentation (HYPERCHASE 3D's, which never merged)
       came out with long stray diagonals across the "3D" on the console */
    if (stage == 2) for (int p = 0; p < PH_N; p++) dl_merge(&t->ph[p]);
    for (int p = 0; p < PH_N; p++) dl_prune(&t->ph[p]);
    for (int p = 0; p < PH_N; p++) dl_order(&t->ph[p], p % 3 == 0 ? 1 : p % 3 == 2 ? -1 : 0);
}

void dl_add(dlist_t *d, int x0, int y0, int x1, int y1, int z)
{
    if (d->n >= MAXLINES) return;
    line_t *l = &d->l[d->n++];
    l->x0 = (int16_t)x0; l->y0 = (int16_t)y0; l->x1 = (int16_t)x1; l->y1 = (int16_t)y1;
    l->z = (uint8_t)(z > 127 ? 127 : z); l->b = 0;
}

/* illegal opcode trap of the CPU core: nothing to do (the original
   program never executes one) */
void bad_op(unsigned pc, unsigned op) { (void)pc; (void)op; }
