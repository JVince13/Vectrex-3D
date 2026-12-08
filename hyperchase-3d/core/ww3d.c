/* HYPERCHASE 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * HYPERCHASE 3D - core: emulation glue, capture, classification, depth,
 * colours and the 6-sector stereo renderer. See ww3d.h and doc/ROM-MAP.md.
 * Grown out of WEB WARP 3D (same structure, same renderer).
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

int ww3d_relief = 8;        /* 0..10, from the menu */
int ww3d_conv = 0;          /* -5..+5, from the menu: the whole game moved back (+) or forward (-), CONV_STEP a step (as STAR SHIP 3D) */
#define CAR_ZOOM 1
#define CONV_STEP 300
int ww3d_flat = 0;          /* no wheel: plain 2D game, green */
int ww3d_last_counts[PH_N];
uint32_t ww3d_frames;
int ww3d_frame_lock = 1;    /* one game picture per wheel turn */
static int stage = 0;       /* 0 console start + title, 1 presentation, 2 game */
static int title_go = 0;    /* the console's title page (HYPERCHASE / (c) GCE 1982) is up */

extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
extern unsigned e6809_get_x(void);
extern unsigned e6809_get_u(void);
extern void vecx_t2_expire(void);

/* depth, a strong relief: the horizon well behind the screen, the road
   comes forward and the player's car stands out of it */
/* as strong as FORTRESS OF NARZOD 3D (+3200 far, -3100 near): the horizon
   +3200, the bottom of the screen (about 21000 below the horizon, the
   player's car) -3100; the first version (+1200 / -1600) was found weaker
   than the other two games */
int ww_depth_far    = 3200;   /* at the horizon */
int ww_depth_conv_h = 10700;  /* this far below the horizon: on the screen plane */
int ww_depth_max    = 3300;   /* the nearest: crossed disparity limit */

/* ===================================================================== */
/*  object categories                                                    */
/* ===================================================================== */
enum { K_ROAD, K_HORIZON, K_SCEN, K_CAR, K_PLAYER, K_PEXPL, K_GAUGE, K_TEXT, K_OTHER, K_N };

/* drawing call sites of the original program: the cartridge address of the
   JSR into the system routine that drew (see doc/ROM-MAP.md) */
typedef struct { uint16_t lo, hi; uint8_t k; } site_t;
static const site_t SITES[] = {
    { 0x07A9, 0x07CA, K_PEXPL   },   /* the player's car blown up (8 pieces, @07BA)     */
    { 0x0CB4, 0x0CBA, K_PLAYER  },   /* the player's car (Draw_VLp_scale @0CB7, $C911)  */
    { 0x0CD0, 0x0CDC, K_ROAD    },   /* road edge, right (Draw_Line_d @0CD9)            */
    { 0x0CF2, 0x0CFE, K_ROAD    },   /* road edge, left (@0CFB)                         */
    { 0x0D25, 0x0D2E, K_ROAD    },   /* centre-line dashes (@0D2B)                      */
    { 0x0D71, 0x0D7E, K_SCEN    },   /* scenery (Draw_VLp_scale @0D7B, table $081B)     */
    { 0x0D9C, 0x0DB4, K_CAR     },   /* the other cars (@0DB1)                          */
    { 0x0DC6, 0x0DCC, K_GAUGE   },   /* bottom bar (@0DC9)                              */
    { 0x0DDF, 0x0DE8, K_GAUGE   },   /* second player's bar (@0DE5)                     */
    { 0x0E1E, 0x0E2B, K_HORIZON },   /* horizon, right (@0E28)                          */
    { 0x0E45, 0x0E52, K_HORIZON },   /* horizon, left (@0E4F)                           */
    { 0x0DF4, 0x0DFA, K_TEXT    },   /* texts (Print_Str_d @0DF7)                       */
    { 0x0E67, 0x0EAB, K_TEXT    },   /* scores, times (@0E6D/0E76/0E81/0E8C/0E95/0E9E)  */
    { 0x0020, 0x0023, K_TEXT    },   /* game select screen (Select_Game @0020)          */
};

/* scenery shapes (object type & $3F, list from the table at $081B), named
   by the author */
enum { S_FIR, S_LAMP, S_TUNNEL, S_GRASS, S_GRASS2, S_POLE, S_SIGN, S_ROCK, S_TREE, S_N };
#define N_SHAPES 13
static const uint8_t SCEN_SHAPE[N_SHAPES] = {
    S_FIR, S_FIR,          /* 0, 1   fir trees ($0927, $094C)                    */
    S_LAMP, S_LAMP,        /* 2, 3   street lamps ($09A5, $09BE)                 */
    S_TUNNEL, S_TUNNEL,    /* 4, 5   tunnel, right and left halves ($08FE, $08E8) */
    S_GRASS,               /* 6      grass ($087F)                               */
    S_GRASS2,              /* 7      grass, the other tuft ($08A7)               */
    S_POLE,                /* 8      telegraph pole ($0914)                      */
    S_SIGN,                /* 9      barrier: a post, two rails ($08CC)          */
    S_ROCK, S_ROCK,        /* 10, 11 rocks ($0835, $085A)                        */
    S_TREE,                /* 12     round tree with a straight trunk, among the
                                     fir trees, in rows: the hedges ($0971; the
                                     table at $081B has 13 entries, not 12) */
};

/* mixed colours: the same line drawn in several sectors of the same eye
   (same disparity, same relief); levels as in WEB WARP 3D's trophies */
#define C_BROWN  RGB(2, 1, 0)      /* dark red with a little green */
#define C_VIOLET RGB(2, 0, 3)      /* blue with some red ("purple") */
#define C_PINK   RGB(3, 1, 2)      /* red, some blue, a touch of green (brighter, more pink than magenta) */
#define C_ORANGE RGB(3, 2, 0)      /* red with green, less than yellow (yellow-orange) */
#define C_RORANGE RGB(3, 1, 0)     /* bright orange: full red, a little green */
#define C_DKGREEN RGB(0, 2, 0)     /* dark green: the green at two thirds */

/* colours per wheel */
typedef struct { col_t road, horizon, car, player, gauge, text, scen[S_N]; } palette_t;
static const palette_t PAL[WHEEL_N] = {
    /* Narrow Escape wheel (the author's choice): road green; fir trees
       green; grass green, one tuft in three yellow, pink or orange (see
       FLOWERS); poles violet; lamps blue;
       tunnel and rocks brown; the other cars blue, the player's car red */
    { C_GREEN, C_GREEN, C_BLUE, C_RED, C_BLUE, C_GREEN,
      /* fir      lamp    tunnel   grass    grass 7   pole      sign    rock     tree */
      { C_GREEN, C_BLUE, C_BROWN, C_GREEN, C_GREEN, C_VIOLET, C_BLUE, C_BROWN, C_GREEN } },
    /* Mine Storm wheel (red only 14 degrees): everything green but the other
       cars, blue, and the player's car, red */
    { C_GREEN, C_GREEN, C_BLUE, C_RED, C_BLUE, C_GREEN,
      { C_GREEN, C_GREEN, C_GREEN, C_GREEN, C_GREEN, C_GREEN, C_GREEN, C_GREEN, C_GREEN } },
};

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* drawing call number in the frame */
    uint16_t site;
    uint8_t shape;         /* scenery: S_..., else 0 */
    uint8_t flower;        /* grass: 0 green, 1 yellow, 2 pink, 3 orange */
    uint8_t seed;          /* the road object's own number (random but fixed details) */
} cseg_t;

#define MAXSEG 1400
typedef struct {
    cseg_t s[MAXSEG];
    int n;
    uint8_t ok;
    /* strings printed by the system's Print_Str this frame: the dots it
       draws are turned back into one raster text item */
    struct { uint16_t obj; uint8_t n; char s[24]; } tx[16];
    int ntx;
} cframe_t;

static cframe_t fr[2];
static int fr_build = 0;           /* frame being captured */
FILE *ww_dump = 0;                 /* host: every captured frame, for comparisons */
static long fr_no = 0;
static int fr_show = -1;           /* last complete frame */
static unsigned cur_site = 0;
static uint8_t restart_req = 0;    /* the program has jumped to the console's cold start */
static unsigned prev_pc = 0;
static uint16_t cur_obj = 0;
static uint16_t cur_u = 0;         /* the road object being drawn ($0D3F: 0,U = its type) */
/* grass along the course: two tufts in three green, the third yellow, pink
   or orange in turn, fixed for each tuft from the moment it appears far
   away until it has passed (a tuft's slot in the object list keeps its
   colour; a slot is a new tuft when its scale starts again from small or
   its shape changes) */
static const uint8_t FLOWERS[9] = { 0, 0, 1, 0, 0, 2, 0, 0, 3 };
static uint8_t slot_flower[512], slot_scale[512], slot_type[512], slot_seed[512];
static uint16_t slot_rec[512];     /* the object's record in the course data ($03E0-$06A3) */
static uint8_t seed_n = 0, cur_seed = 0;
static uint8_t flower_n = 0, cur_flower = 0;
/* street lamps come in series along the road: the lamps (the four strokes of
   the diamond at the top) are yellow in the first series, white in the next,
   and so on in turn. A new series starts with the first lamp that appears
   after any other scenery but grass */
static uint8_t lamp_series = 0, last_was_lamp = 0;
/* the round trees (12) stand in rows among the fir trees, the hedges. Each row follows one pattern,
   the next row the next pattern of the cycle: all green, all yellow, all
   yellow-orange, or mixed within the row (yellow and green, or yellow,
   yellow-orange and green), tree after tree as they appear. A new row
   starts after any other scenery but grass, as for the lamps.
   Colours: 0 green, 1 yellow, 3 yellow-orange, 8 an autumn tree: its
   strokes yellow, one in three red. The cycle starts with the green rows
   and their autumn trees, so that they come early in the race */
static const uint8_t HEDGE_PAT[5][6] = {
    { 0, 8, 0, 0, 0, 8 },          /* green, with some autumn trees */
    { 1, 0, 8, 1, 0, 1 },          /* yellow and green, an autumn tree */
    { 1, 1, 1, 1, 1, 1 },          /* yellow */
    { 1, 3, 0, 3, 1, 0 },          /* yellow, yellow-orange and green */
    { 3, 3, 3, 3, 3, 3 },          /* yellow-orange */
};
static const uint8_t HEDGE_CYCLE[8] = { 0, 1, 2, 3, 0, 1, 4, 3 };
static uint8_t hedge_n = 0, hedge_pat = 0, hedge_i = 0, last_was_tree = 0;
/* fir trees: all green (the dark green mixed in was given up) */
/* telegraph poles: four series on a lap of the course (course data from
   $03E0 to $06A4, read at $02EF): $03FC-$0405 violet, $041D-$0423 (single
   poles among fir trees) pink, $048A-$0493 violet, and the last one,
   $056E-$058D (eight poles), bright orange. Known from the object's record */
static uint8_t pole_series = 0, last_was_pole = 0;
/* barrier panels (9): red and white, one panel after the other */
static uint8_t barrier_n = 0;
static uint8_t  in_cart_boot = 0;
static uint32_t frames_allowed = 0, frames_done = 0;

static const uint8_t *g_rom;
static psg_out_fn g_psg;

static uint8_t site_kind(unsigned site)
{
    for (unsigned i = 0; i < sizeof SITES / sizeof SITES[0]; i++)
        if (site >= SITES[i].lo && site < SITES[i].hi) return SITES[i].k;
    return K_OTHER;
}

static void on_pc(unsigned pc, unsigned s)
{
    (void)s;
    pc &= 0xffff;
    unsigned from = prev_pc; prev_pc = pc;
    if (pc < 0x1000) {
        cur_site = pc;
        if (pc == 0x001D && !in_cart_boot) {
            in_cart_boot = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0;
            /* the cartridge starts: the presentation, while it waits there */
            if (stage < 2 || restart_req) { restart_req = 0; stage = ww3d_flat ? 2 : 1; if (stage == 1) intro_start(); }
        }
        if (pc == 0x032D) {                                   /* a scenery object is created from the course */
            unsigned x = e6809_get_x() & 0xffff;
            slot_rec[(x - 0xC800u) & 511u] = (uint16_t)((e6809_get_u() - 1u) & 0xffff);
        }
        if (pc == 0x0D3F) {                                   /* next road object */
            cur_u = (uint16_t)e6809_get_u();
            unsigned sl = (cur_u - 0xC800u) & 511u;
            uint8_t ty = (uint8_t)vecx_ram_read(cur_u), sc = (uint8_t)vecx_ram_read((uint16_t)(cur_u + 4));
            if (ty != slot_type[sl] || sc + 8u < slot_scale[sl]) {          /* a new object in this slot */
                slot_type[sl] = ty; slot_seed[sl] = seed_n++;
                unsigned t = ty & 0x3F;
#ifdef PITREX_SIM
                if (getenv("GRASSTEST") && (t == 2 || t == 3)) t = (unsigned)atoi(getenv("GRASSTEST"));     /* host test: the lamps taken for another shape */
#endif
                if ((ty & 0x80) && (t == 6 || t == 7)) { slot_flower[sl] = FLOWERS[flower_n]; flower_n = (uint8_t)((flower_n + 1) % 9); }
                else if ((ty & 0x80) && (t == 2 || t == 3)) {
                    if (!last_was_lamp) lamp_series++;
                    last_was_lamp = 1; last_was_tree = last_was_pole = 0;
                    slot_flower[sl] = (uint8_t)(2 - (lamp_series & 1));   /* 1: yellow (the first series), 2: white */
                }
                else if ((ty & 0x80) && (t == 0 || t == 1)) {      /* fir trees */
                    slot_flower[sl] = 0;
                    last_was_lamp = last_was_tree = last_was_pole = 0;
                }
                else if ((ty & 0x80) && t == 8) {                   /* telegraph poles, in series */
                    unsigned rec = slot_rec[sl];
                    last_was_pole = 1; last_was_lamp = last_was_tree = 0;
                    slot_flower[sl] = rec >= 0x056E && rec <= 0x058D ? 5      /* the last series: bright orange */
                                    : rec >= 0x041D && rec <= 0x0423 ? 9      /* the second: pink */
                                    : 0;                                      /* violet */
#ifdef PITREX_SIM
                    if (getenv("DBGPOLE")) fprintf(stderr, "POLE rec %04X colour %u\n", rec, slot_flower[sl]);
#endif
                }
                else if ((ty & 0x80) && t == 9) {                   /* barrier panels: red, white, red... */
                    slot_flower[sl] = (uint8_t)(6 + (barrier_n++ & 1));  /* 6: red, 7: white */
                    last_was_lamp = last_was_tree = last_was_pole = 0;
                }
                else if ((ty & 0x80) && t == 12) {                  /* the round trees, in rows */
#ifdef PITREX_SIM
                    if (getenv("HEDGETEST") && !hedge_n) hedge_n = (uint8_t)atoi(getenv("HEDGETEST"));   /* host test: start the cycle further */
#endif
                    if (!last_was_tree) { hedge_pat = HEDGE_CYCLE[hedge_n]; hedge_n = (uint8_t)((hedge_n + 1) & 7); hedge_i = 0; }
                    last_was_tree = 1; last_was_lamp = last_was_pole = 0;
                    slot_flower[sl] = HEDGE_PAT[hedge_pat][hedge_i]; hedge_i = (uint8_t)((hedge_i + 1) % 6);
                }
                else { slot_flower[sl] = 0; if (ty & 0x80) last_was_lamp = last_was_tree = last_was_pole = 0; }
            }
            slot_scale[sl] = sc;
            cur_flower = slot_flower[sl]; cur_seed = slot_seed[sl];
        }
        return;
    }
    if (pc == 0xF000 && in_cart_boot && from < 0x1000) {  /* game over: the program restarts the console */
        in_cart_boot = 0; restart_req = 1;
        /* and the console's title page again (HYPERCHASE / GCE 1982) */
        stage = 0; title_go = 0;
        return;
    }
    if (pc == 0xF495 && !in_cart_boot && stage == 0 && !title_go) {
        /* the console prints the cartridge's title page: from here its tune
           plays and the page is shown */
        unsigned u = e6809_get_u() & 0xffff;
        if (read8_bus(u) == 'H' && read8_bus(u + 1) == 'Y' && read8_bus(u + 2) == 'P') title_go = 1;
    }
    if (pc == 0xF495 && in_cart_boot) {      /* Print_Str (also from Print_Str_d, _yx, _hwyx, Print_List) */
        cframe_t *f = &fr[fr_build];
        cur_obj++;
        if (f->ntx < 16) {
            unsigned u = e6809_get_u() & 0xffff; int n = 0;
            while (n < 24) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; f->tx[f->ntx].s[n++] = (char)ch; }
            f->tx[f->ntx].obj = cur_obj; f->tx[f->ntx].n = (uint8_t)n;
            if (n) f->ntx++;
        }
        return;
    }
    if (from >= 0x1000 && pc != 0xF192) return;
    switch (pc) {
    case 0xF192:                             /* Wait_Recal: frame complete */
        if (in_cart_boot) {
            fr[fr_build].ok = 1;
            if (ww_dump) { const cframe_t *f = &fr[fr_build]; fprintf(ww_dump, "F %ld %d %llu\n", fr_no, f->n, cyc_total); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %04X\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].site); }
            fr_no++; ww3d_frames++; frames_done++;
            fr_show = fr_build;
            fr_build ^= 1;
            fr[fr_build].n = 0;
            fr[fr_build].ntx = 0;
            fr[fr_build].ok = 0;
            cur_obj = 0;
            /* one picture per turn: the game does not wait for its own
               refresh timer (the wheel is the clock) */
            if (ww3d_frame_lock && stage == 2) vecx_t2_expire();
        }
        break;
    case 0xF410: case 0xF3BC: case 0xF2D5: case 0xF46E:   /* vector list draws */
    case 0xF40E: case 0xF3B7: case 0xF3B1: case 0xF3AD: case 0xF3DF:
    case 0xF3D6: case 0xF3DA:
    case 0xF373: case 0xF378: case 0xF37A: case 0xF38A: case 0xF393:   /* text */
        cur_obj++;
        break;
    }
}

static void on_vec(long x0, long y0, long x1, long y1, unsigned char z)
{
    cframe_t *f = &fr[fr_build];
    if (f->n >= MAXSEG || z == 0 || !in_cart_boot) return;   /* the console's own boot screen is not shown */
    cseg_t *c = &f->s[f->n++];
    c->x0 = (int16_t)(x0 - ALG_MAX_X / 2);  c->y0 = (int16_t)(ALG_MAX_Y / 2 - y0);
    c->x1 = (int16_t)(x1 - ALG_MAX_X / 2);  c->y1 = (int16_t)(ALG_MAX_Y / 2 - y1);
    c->z = z; c->site = (uint16_t)cur_site;
    c->k = site_kind(cur_site);
    c->shape = 0;
    c->flower = 0; c->seed = cur_seed;
    if (c->k == K_SCEN) { unsigned t = vecx_ram_read(cur_u) & 0x3F;
#ifdef PITREX_SIM
        if (getenv("GRASSTEST") && (t == 2 || t == 3)) t = (unsigned)atoi(getenv("GRASSTEST"));
#endif
        c->shape = t < N_SHAPES ? SCEN_SHAPE[t] : S_FIR; c->flower = cur_flower; }
    c->obj = cur_obj;
}

static void on_psg(unsigned r, unsigned v)
{
    static int live = 0;
    if (!g_psg || r >= 14) return;
    if (stage != 2 && !(stage == 0 && title_go)) { live = 0; return; }   /* its title tune is heard, nothing before */
    if (!live) {
        /* heard again: the sound chip first gets every register the console
           set meanwhile (after a game it still held the game's settings) */
        live = 1;
        for (unsigned i = 0; i < 14; i++) if (i != r) g_psg(i, snd_regs[i] & 0xff);
    }
    g_psg(r, v);
}

/* ===================================================================== */
/*  depth                                                                 */
/* ===================================================================== */
/* The game's engine projects everything towards a vanishing point (the
   "apex", Peer Johannsen's analysis), where the two road edges meet on the
   horizon. A point of the ground at screen distance h below the horizon is
   at depth ~ 1/h, so its disparity is linear in h. An object (tree, car)
   stands on the ground: all of it takes the depth of its lowest point. */
static float vp_x = 0, vp_y = 8000;

static void find_vanishing_point(const cframe_t *f)
{
    double a11 = 0, a12 = 0, a22 = 0, b1 = 0, b2 = 0; int n = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k != K_ROAD || c->site >= 0x0D00) continue;     /* the two edges */
        double dx = c->x1 - c->x0, dy = c->y1 - c->y0, L = sqrt(dx * dx + dy * dy);
        if (L < 2000) continue;
        double nx = -dy / L, ny = dx / L, d = nx * c->x0 + ny * c->y0;
        a11 += nx * nx; a12 += nx * ny; a22 += ny * ny; b1 += nx * d; b2 += ny * d; n++;
    }
    double det = a11 * a22 - a12 * a12;
    if (n >= 2 && fabs(det) > 1e-3) {
        float x = (float)((b1 * a22 - b2 * a12) / det), y = (float)((a11 * b2 - a12 * b1) / det);
        if (y > -2000 && y < 18000 && x > -20000 && x < 20000) { vp_x = x; vp_y = y; }
    }
}

static int disparity_h(float h)
{
    if (h < 0) h = 0;
    float d = ww_depth_far * (1.0f - h / (float)ww_depth_conv_h);
    if (d < -ww_depth_max) d = (float)-ww_depth_max;
    return (int)d;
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
   leftmost lit pixel of the string in the font */
static int text_from_dots(const cframe_t *f, int ti, text_t *tt, int *kind, int *site)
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
        *kind = c->k; *site = c->site;
        cnt++;
    }
    if (cnt < 2 || dot >= (1 << 30)) return 0;
    int lit_rows = 0, first = -1, last = -1, lmin = 1 << 30;
    for (int r = 0; r < 7; r++) {
        int any = 0;
        for (int k = 0; k < n; k++) {
            uint8_t b = ww3d_font_row(rom, f->tx[ti].s[k], r);
            for (int j = 0; j < 8; j++) if (b & (0x80 >> j)) { any = 1; if (k * 18 + j < lmin) lmin = k * 18 + j; }
        }
        if (any) { lit_rows++; if (first < 0) first = r; last = r; }
    }
    if (lmin >= (1 << 30) || last <= first) return 0;
    int pitch = (ytop - ybot) / (last - first);
    if (pitch <= 0) return 0;
    /* spaces at either end print nothing: leave them out */
    int a = 0, b = n;
    while (a < b && f->tx[ti].s[a] == ' ') a++;
    while (b > a && f->tx[ti].s[b - 1] == ' ') b--;
    if (a >= b) return 0;
    memset(tt, 0, sizeof *tt);
    tt->x = (int16_t)(minx - lmin * dot + a * 18 * dot);
    tt->y = (int16_t)(ytop + (first + 1) * pitch);
    tt->cw = (int16_t)(18 * dot);
    tt->ch = (int16_t)(7 * pitch);
    tt->z = (uint8_t)z; tt->rows = 7; tt->fill = 1; tt->n = (uint8_t)(b - a);
    memcpy(tt->s, f->tx[ti].s + a, (size_t)(b - a));
    (void)lit_rows;
    return 1;
}


static col_t kind_colour(const cseg_t *c, const palette_t *pl)
{
    switch (c->k) {
    case K_ROAD:    return pl->road;
    case K_HORIZON: return pl->horizon;
    case K_SCEN:
        /* the Narrow Escape wheel: one grass tuft in three in flower */
        if (ww3d_wheel == WHEEL_NARROW && c->shape == S_TREE && c->flower == 8) return C_YELLOW;   /* autumn (red strokes: render_game) */
        if (ww3d_wheel == WHEEL_NARROW && (c->shape == S_GRASS || c->shape == S_GRASS2 || c->shape == S_TREE) && c->flower)
            return c->flower == 1 ? C_YELLOW : c->flower == 2 ? C_PINK : C_ORANGE;
        if (ww3d_wheel == WHEEL_NARROW && c->shape == S_POLE && c->flower == 5) return C_RORANGE;
        if (ww3d_wheel == WHEEL_NARROW && c->shape == S_POLE && c->flower == 9) return C_PINK;
        if (ww3d_wheel == WHEEL_NARROW && c->shape == S_SIGN && c->flower >= 6) return c->flower == 6 ? C_RED : C_WHITE;
        return pl->scen[c->shape < S_N ? c->shape : 0];
    case K_CAR:     return pl->car;
    case K_PLAYER: case K_PEXPL: return pl->player;   /* an explosion has the colour of what explodes */
    case K_GAUGE:   return pl->gauge;
    case K_TEXT:    return pl->text;
    default:        return pl->road;
    }
}

static void render_game(const cframe_t *f, turn_t *t)
{
    const palette_t *pl = &PAL[ww3d_wheel];
    find_vanishing_point(f);
    /* per object: the lowest point (where it stands on the ground) */
    static int16_t obj_low[512], obj_high[512], obj_xl[512], obj_xr[512]; static uint16_t obj_seen[512]; static uint16_t stamp = 0;
    stamp++;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        unsigned o = c->obj & 511;
        int lo = c->y0 < c->y1 ? c->y0 : c->y1, hi = c->y0 < c->y1 ? c->y1 : c->y0;
        int xl = c->x0 < c->x1 ? c->x0 : c->x1, xr = c->x0 < c->x1 ? c->x1 : c->x0;
        if (obj_seen[o] != stamp) { obj_seen[o] = stamp; obj_low[o] = (int16_t)lo; obj_high[o] = (int16_t)hi; obj_xl[o] = (int16_t)xl; obj_xr[o] = (int16_t)xr; }
        else { if (lo < obj_low[o]) obj_low[o] = (int16_t)lo; if (hi > obj_high[o]) obj_high[o] = (int16_t)hi;
               if (xl < obj_xl[o]) obj_xl[o] = (int16_t)xl; if (xr > obj_xr[o]) obj_xr[o] = (int16_t)xr; }
    }
    /* the player's car comes out of the screen: seen nearer with the same
       size on the screen, it would look smaller than in the flat game. It is
       enlarged in proportion to its crossed disparity, as much as the eyes
       make it nearer: 1 + |d| / E, E = the distance between the eyes in beam
       units (65 mm on a screen of about 240 mm for 32000 units: 8700).
       Around the middle of its bottom edge, so it stays on the road */
    float pz = 1.0f; int pcx = 0, pby = 0;
    if (!ww3d_flat && CAR_ZOOM) {
        int x0 = 32767, x1 = -32768, y0 = 32767, n = 0;
        for (int i = 0; i < f->n; i++) {
            const cseg_t *c = &f->s[i];
            if (c->k != K_PLAYER) continue;
            n++;
            if (c->x0 < x0) x0 = c->x0; if (c->x1 < x0) x0 = c->x1;
            if (c->x0 > x1) x1 = c->x0; if (c->x1 > x1) x1 = c->x1;
            if (c->y0 < y0) y0 = c->y0; if (c->y1 < y0) y0 = c->y1;
        }
        if (n) {
            pcx = (x0 + x1) / 2; pby = y0;
            int d = (disparity_h(vp_y - y0) + ww3d_conv * CONV_STEP) * ww3d_relief / 8;
            if (d < 0) pz = 1.0f + (float)(-d) / 8700.0f;
            /* the Mine Storm wheel's red is 14 degrees: even enlarged by 10 %
               the car no longer fits in it (cut ten times as often in the
               host simulation); there it keeps its size */
            if (ww3d_wheel == WHEEL_MINESTORM) pz = 1.0f;
        }
    }

    /* printed strings: one raster item each instead of their dots, on the
       screen plane */
    static uint16_t txt_stamp[512]; static uint16_t tstamp = 0; tstamp++;
    int n_other = 0;
    unsigned au_obj = 0xffff, au_i = 0;          /* the autumn tree being drawn */
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt; int kind = K_TEXT, site = 0;
        if (!text_from_dots(f, ti, &tt, &kind, &site)) continue;
        txt_stamp[f->tx[ti].obj & 511] = tstamp;
        tt.prio = 1;                                   /* score and times: printed first */
        /* raster text is slow to print on the PiTrex (about 2.5 ms a
           string): the string of @0DF7 goes to the blue sectors, which hold
           only the bar, the others stay in the text colour */
        /* with the Narrow Escape wheel no sector has room for two: the
           others go one to green, the next to red */
        col_t tc = (site >= 0x0DF4 && site < 0x0DFA) ? C_BLUE
                 : (ww3d_wheel == WHEEL_NARROW && (n_other++ & 1)) ? C_RED : pl->text;
        emit_text(t, ww3d_flat ? C_GREEN : tc, &tt);
    }
    /* two passes: the player's car first (drawn first in its sector, every
       turn, whatever the rest needs), then everything else */
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
        for (int i = 0; i < f->n; i++) {
            const cseg_t *c = &f->s[i];
            int is_p = c->k == K_PLAYER || c->k == K_PEXPL;
            if (is_p != (pass == 0)) continue;
            if (txt_stamp[c->obj & 511] == tstamp) continue;       /* drawn as text */
            int d0, d1;
            col_t col = kind_colour(c, pl);
            /* a street lamp's lamp: the diamond lies between 85 and 92 % of
               the lamp's height (the arm reaches 100 %, the post starts at 0) */
            if (c->k == K_SCEN && c->shape == S_LAMP && c->flower && ww3d_wheel == WHEEL_NARROW) {
                int lo = obj_low[c->obj & 511], h = obj_high[c->obj & 511] - lo;
                int a = (c->y0 < c->y1 ? c->y0 : c->y1) - lo, b = (c->y0 < c->y1 ? c->y1 : c->y0) - lo;
                if (h > 0 && a * 100 >= h * 80 && b * 100 <= h * 94) col = c->flower == 2 ? C_WHITE : C_YELLOW;
            }
            switch (c->k) {
            case K_ROAD:                                /* on the ground: point by point */
                d0 = disparity_h(vp_y - c->y0); d1 = disparity_h(vp_y - c->y1);
                break;
            case K_HORIZON:
                d0 = d1 = ww_depth_far;
                break;
            case K_TEXT: case K_GAUGE: case K_OTHER:
                d0 = d1 = 0;
                break;
            default:                                     /* standing on the ground */
                d0 = d1 = disparity_h(vp_y - obj_low[c->obj & 511]);
                break;
            }
            if (ww3d_flat) { col = C_GREEN; d0 = d1 = 0; }       /* no wheel: one colour, no relief */
            else {
                /* convergence (menu): the whole game, not what lies on the
                   screen (the bar, the texts), moved back or forward by the
                   same amount, so the order of the depths stays */
                int cv = (c->k == K_GAUGE || c->k == K_TEXT || c->k == K_OTHER) ? 0 : ww3d_conv * CONV_STEP;
                d0 = (d0 + cv) * ww3d_relief / 8; d1 = (d1 + cv) * ww3d_relief / 8;
            }
            /* an autumn tree: its trunk (first stroke) yellow, its foliage
               yellow with red strokes here and there, about one in three,
               chosen at random for each tree but kept while it passes */
            if (c->k == K_SCEN && c->shape == S_TREE && c->flower == 8 && ww3d_wheel == WHEEL_NARROW && !ww3d_flat) {
                if (c->obj != au_obj) { au_obj = c->obj; au_i = 0; }
                unsigned hsh = (c->seed * 2654435761u) ^ (au_i * 40503u); hsh ^= hsh >> 13; hsh *= 0x5bd1e995u; hsh ^= hsh >> 15;
                if (au_i > 0 && hsh % 3u == 0) col = C_RED;
                au_i++;
            }
#ifdef PITREX_SIM
            if (getenv("DBGTREE") && c->k == K_SCEN && c->shape == S_TREE) fprintf(stderr, "TREE obj %u flower %u col %02X\n", c->obj, c->flower, col);
#endif
            if ((c->k == K_PLAYER || c->k == K_PEXPL) && pz > 1.0f) {
                int ax = pcx + (int)lrintf((c->x0 - pcx) * pz), ay = pby + (int)lrintf((c->y0 - pby) * pz);
                int bx = pcx + (int)lrintf((c->x1 - pcx) * pz), by = pby + (int)lrintf((c->y1 - pby) * pz);
                emit(t, col, ax, ay, bx, by, d0, d1, c->z);
                continue;
            }
            /* the other cars likewise, once they come out of the screen */
            if (CAR_ZOOM && c->k == K_CAR && !ww3d_flat && d0 < 0) {
                unsigned o = c->obj & 511;
                float z = 1.0f + (float)(-d0) / 8700.0f;
                int cx = (obj_xl[o] + obj_xr[o]) / 2, by0 = obj_low[o];
                emit(t, col, cx + (int)lrintf((c->x0 - cx) * z), by0 + (int)lrintf((c->y0 - by0) * z),
                     cx + (int)lrintf((c->x1 - cx) * z), by0 + (int)lrintf((c->y1 - by0) * z), d0, d1, c->z);
                continue;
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
int ww3d_title_ready(void) { return title_go; }         /* the console's title page is up */
int ww3d_in_game(void) { return stage == 2 && in_cart_boot; }
int ww3d_in_intro(void) { return stage < 2; }
void ww3d_skip_intro(void) { stage = 2; }
void ww3d_allow_frame(void) { frames_allowed = frames_done + 1u; }   /* never more than one picture ahead */
int ww3d_waiting(void) { return ww3d_frame_lock && stage == 2 && in_cart_boot && (int32_t)(frames_done - frames_allowed) >= 0; }

void ww3d_wheel_levels(int w, uint8_t lev[3][3])
{
    const palette_t *pl = &PAL[w < 0 ? 0 : w >= WHEEL_N ? WHEEL_N - 1 : w];
    const col_t c3[3] = { pl->road, pl->car, pl->player };
    for (int i = 0; i < 3; i++) { lev[i][0] = (uint8_t)(COL_B(c3[i]) * 16 / 3); lev[i][1] = (uint8_t)(COL_G(c3[i]) * 16 / 3); lev[i][2] = (uint8_t)(COL_R(c3[i]) * 16 / 3); }
}

#define HC_CRC 0x4BB13472u                 /* Hyperchase (1982)(GCE), 4096 bytes */
int ww3d_init(const uint8_t *game, unsigned romlen, const uint8_t *bios, psg_out_fn psg)
{
    if (romlen < 4096 || ww3d_rom_crc32(game, 4096) != HC_CRC) return 0;
    if (!bios || (((unsigned)bios[0x1FFE] << 8) | bios[0x1FFF]) < 0xE000u) return 2;
    g_rom = game; g_psg = psg;
    memset(cart, 0, sizeof cart);
    memcpy(cart, game, 4096);                  /* the image is used as is */
    memcpy(rom, bios, 8192);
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
    if (stage == 0) { if (title_go) intro_title(t, 99); goto out; }
    if (stage == 1) { intro_compose(t); goto out; }
    if (restart_req) goto out;      /* game over: the presentation comes again when the cartridge starts */
    if (fr_show < 0) goto out;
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
static int dl_prune_range(dlist_t *d, int lo, int hi)
{
    line_t *l = d->l;
    int o = lo;
    for (int i = lo; i < hi; i++) {
        const line_t *a = &l[i];
        int dot = abs(a->x1 - a->x0) <= 8 && abs(a->y1 - a->y0) <= 8;
        int drop = 0;
        for (int j = 0; j < d->n && !drop; j++) {
            if (j == i) continue;
            const line_t *b = &l[j];
            int bdot = abs(b->x1 - b->x0) <= 8 && abs(b->y1 - b->y0) <= 8;
            if (dot) {
                if (bdot) { if (j < i && abs(b->x0 - a->x0) <= 8 && abs(b->y0 - a->y0) <= 8) drop = 1; continue; }
                if ((abs(b->x0 - a->x0) <= 60 && abs(b->y0 - a->y0) <= 60) ||
                    (abs(b->x1 - a->x0) <= 60 && abs(b->y1 - a->y0) <= 60)) drop = 1;
            } else if (!bdot && j < i && b->z >= a->z) {
                if ((abs(b->x0 - a->x0) <= 8 && abs(b->y0 - a->y0) <= 8 && abs(b->x1 - a->x1) <= 8 && abs(b->y1 - a->y1) <= 8) ||
                    (abs(b->x0 - a->x1) <= 8 && abs(b->y0 - a->y1) <= 8 && abs(b->x1 - a->x0) <= 8 && abs(b->y1 - a->y0) <= 8)) drop = 1;
            }
        }
        if (!drop) { if (o != i) l[o] = l[i]; o++; }
        else l[i].x0 = l[i].x1 = l[i].y0 = l[i].y1 = (int16_t)0x7FFF;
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

static void ww3d_optimize(turn_t *t)
{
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
