/* POLE POSITION (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * POLE POSITION (IN 3D) - core: emulation glue, capture, classification, depth,
 * colours and the 6-sector stereo renderer. See ww3d.h and doc/ROM-MAP.md.
 * Grown out of HYPERCHASE (IN 3D) (same structure, same renderer), itself grown
 * out of WEB WARP (IN 3D).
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
   (same disparity, same relief); levels as in HYPERCHASE (IN 3D) */
#define C_VIOLET RGB(2, 0, 3)      /* blue with some red */
#define C_ORANGE RGB(3, 2, 0)      /* red with green, less than yellow (HYPERCHASE (IN 3D)'s) */
#define C_CYAN   RGB(0, 3, 3)      /* green and blue, both full: the messages */
#define C_SKY    RGB(0, 2, 3)      /* sky blue: blue with some green */

int ww3d_relief = 8;        /* 0..10, from the menu */
int ww3d_conv = 0;          /* -5..+5, from the menu: the whole game moved back (+) or forward (-), CONV_STEP a step (as STAR SHIP (IN 3D)) */
#define CONV_STEP 300
int ww3d_flat = 0;          /* no wheel: plain 2D game, green */
int ww3d_last_counts[PH_N];
uint32_t ww3d_frames;
/* Pole Position makes about 39 pictures a second, more than the wheel's
   turns (22 to 27 a second): it runs at its own pace, and each turn shows
   its latest picture. (HYPERCHASE (IN 3D), about 28 a second, takes one picture
   per turn; here that would slow the game down to 60-70 %.) */
int ww3d_frame_lock = 0;
static int stage = 0;       /* 0 console start + title, 1 DISPLAY page, 2 game */
static int title_go = 0;    /* the console's title page (the cartridge's header) is up */
char ww3d_title[24];        /* the cartridge's title, read from its header */
char ww3d_copy[24];         /* the console's copyright line of the cartridge (its header's first string, 'g GCE 1983') */

extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
extern unsigned e6809_get_x(void);
extern unsigned e6809_get_u(void);
extern void vecx_t2_expire(void);

/* depth: HYPERCHASE (IN 3D)'s, as strong as FORTRESS OF NARZOD (IN 3D): the horizon
   +3200 (behind the screen), the bottom of the screen (the player's car)
   -3100 (in front of it). The screen plane lies this far below the horizon */
int ww_depth_far    = 3200;   /* at the horizon */
int ww_depth_conv_h = 10700;  /* this far below the horizon: on the screen plane */
int ww_depth_max    = 3300;   /* the nearest: crossed disparity limit */

/* ===================================================================== */
/*  object categories                                                    */
/* ===================================================================== */
enum { K_ROAD, K_HORIZON, K_MOUNT, K_SCEN, K_CAR, K_PLAYER, K_PEXPL, K_TEXT, K_OTHER, K_N };

/* drawing call sites of the original program: the cartridge address of the
   JSR into the system routine that drew (see doc/ROM-MAP.md) */
typedef struct { uint16_t lo, hi; uint8_t k; } site_t;
static const site_t SITES[] = {
    { 0x0420, 0x0535, K_ROAD    },   /* road edges (@0427 curves, @0436/@0438 straight, @052D), centre dashes (@048F..@051A) */
    { 0x0538, 0x0540, K_HORIZON },   /* horizon (@053B)                                  */
    { 0x0590, 0x0600, K_MOUNT   },   /* hills (@0599), the mountain (@05E5), its snow (@05FD) */
    { 0x0770, 0x0782, K_SCEN    },   /* roadside objects: list 5,U (@0776), list 7,U (@077E) */
    { 0x080C, 0x0816, K_CAR     },   /* the other cars (@0813)                            */
    { 0x09E0, 0x0A00, K_PEXPL   },   /* the player's car blown up (@09E9) and its debris (@09F9) */
    { 0x0A50, 0x0A95, K_PLAYER  },   /* the player's car: tyre marks @0A5D, body @0A6D, wheels @0A7E @0A8F */
    { 0x0D50, 0x0E00, K_TEXT    },   /* messages and the panel (@0D54 .. @0DF7)            */
};

/* roadside objects: descriptor (U at $0707), from the table at $14E6 */
enum { R_BOARD, R_FLAG, R_OIL, R_OTHER };
static uint8_t road_obj_kind(uint16_t d)
{
    switch (d) {
    case 0x14E6: case 0x14EF: return R_BOARD;      /* billboards: the board (list 5,U), its legs (list 7,U) */
    case 0x14F8: case 0x1501: return R_FLAG;       /* the start flags, right and left: pole and pennant in one list */
    case 0x150A:              return R_OIL;        /* the oil slick: a flat hexagon on the road ($1513); driven over, the car skids ($071D) */
    default:                  return R_OTHER;
    }
}

/* the other cars: each car takes one of these colours, at random, when it
   appears (a car keeps it while it is on the course) */
#define N_CAR_COLS 7
/* no plain red: that is the player's car alone; the others' red is rose
   (red with a little blue) */
#define C_ROSE   RGB(3, 0, 1)
static const col_t CAR_COLS[N_CAR_COLS] = { C_VIOLET, C_ORANGE, C_SKY, C_YELLOW, C_GREEN, C_BLUE, C_ROSE };
/* how full each colour of the wheel is (blue, green, red; 256 = the whole
   time it has), measured by the PiTrex turn after turn: the scenery coming
   up (the mountain, the billboards, the hills) shows there first */
int ww3d_load_q8[3] = { 128, 128, 128 };
/* a new car's colour: drawn at random among those whose colours have room
   now, else the one whose fullest colour is the least full. Each colour a
   car is made of costs a whole tracing of the car in that sector of the
   wheel, however faint */
static int pick_car_colour(uint32_t r)
{
    static int last = -1;
    int ok[N_CAR_COLS], nok = 0, best = 0, bestc = 1 << 30;
    for (int i = 0; i < N_CAR_COLS; i++) {
        if (i == last) continue;                    /* never twice in a row: a varied field */
        col_t c = CAR_COLS[i];
        int cost = 0;
        if (COL_B(c) && ww3d_load_q8[0] > cost) cost = ww3d_load_q8[0];
        if (COL_G(c) && ww3d_load_q8[1] > cost) cost = ww3d_load_q8[1];
        if (COL_R(c) && ww3d_load_q8[2] > cost) cost = ww3d_load_q8[2];
        if (cost < 205) ok[nok++] = i;              /* under 80 % */
        if (cost < bestc) { bestc = cost; best = i; }
    }
    last = nok ? ok[r % (unsigned)nok] : best;
    return last;
}

/* colours, Narrow Escape wheel (the author's choice) */
#define COL_ROAD    C_BLUE
#define COL_HORIZON C_GREEN     /* green, as on the box (the author's choice) */
#define COL_HILLS   C_GREEN     /* the hills (@0599) */
/* the mountain, chosen on the DISPLAY page before the game (intro.c) and
   in the menu (button 2): 0 3D IMAGER BOX, all green as on the box; 1
   COLOR+, flanks orange up to the snow and the snow white */
int ww3d_style = 1;
#define COL_FLANK   (ww3d_style ? C_ORANGE : C_GREEN)
#define COL_SNOW    (ww3d_style ? C_WHITE : C_GREEN)
#define COL_OIL     C_ORANGE
#define COL_PENNANT C_RED
#define COL_POLE    C_YELLOW
#define COL_BOARD1  C_GREEN     /* billboards: green, as in the first versions (the author's choice) */
#define COL_BOARD2  C_GREEN
#define COL_LEGS    C_YELLOW    /* every post is yellow, as the flag poles */
#define COL_PLAYER  C_RED

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* drawing call number in the frame */
    uint16_t site;
    uint16_t grp;          /* the object it belongs to (for its depth) */
    uint8_t rk;            /* roadside object: R_..., else 0 */
    uint16_t desc;         /* roadside object: its descriptor */
    uint8_t col;           /* car: its colour */
} cseg_t;

#define MAXSEG 1400
typedef struct {
    cseg_t s[MAXSEG];
    int n;
    uint8_t ok;
    uint8_t title;         /* the console's title page */
    /* strings printed by the system's Print_Str this frame: the dots it
       draws are turned back into one raster text item */
    struct { uint16_t obj; uint16_t site; uint16_t u; uint8_t n; char s[24]; } tx[16];
    int ntx;
    unsigned long long cyc;  /* the console's time when it was complete */
} cframe_t;

static cframe_t fr[2];
static int fr_build = 0;           /* frame being captured */
FILE *ww_dump = 0;
int ww_txtdbg = 0;                 /* host: print the captured strings */                 /* host: every captured frame, for comparisons */
static long fr_no = 0;
static int fr_show = -1;           /* last complete frame */
static unsigned cur_site = 0;
static uint8_t restart_req = 0;    /* the program has jumped to the console's cold start */
static unsigned prev_pc = 0;
static uint16_t cur_obj = 0;
/* the object being drawn: its slot in the course table ($C914.., 5 bytes),
   its descriptor for a roadside object, its colour for a car */
static uint16_t cur_slot = 0, cur_desc = 0;
static uint8_t  cur_rk = 0, cur_carcol = 0, in_car = 0, in_road = 0;
static long     slot_seen[16];      /* last frame a car was seen in this slot */
static uint8_t  slot_col[16];
static uint32_t car_rng = 0x2F6B;
static uint8_t  in_cart_boot = 0;
static uint32_t frames_allowed = 0, frames_done = 0;

static const uint8_t *g_rom;
static psg_out_fn g_psg;

#define CART_START 0x004F          /* the first instruction after the header */
#define CART_END   0x2000          /* 8 KB cartridge */

static uint8_t site_kind(unsigned site)
{
    for (unsigned i = 0; i < sizeof SITES / sizeof SITES[0]; i++)
        if (site >= SITES[i].lo && site < SITES[i].hi) return SITES[i].k;
    return K_OTHER;
}

static int capturing(void) { return in_cart_boot || (stage == 0 && title_go); }

static void frame_done(void)
{
    cframe_t *f = &fr[fr_build];
    f->ok = 1; f->title = (uint8_t)!in_cart_boot; f->cyc = cyc_total;
    if (ww_dump) { fprintf(ww_dump, "F %ld %d %llu\n", fr_no, f->n, cyc_total); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %04X\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].site); }
    fr_no++;
    if (in_cart_boot) { ww3d_frames++; frames_done++; }
    fr_show = fr_build;
    fr_build ^= 1;
    fr[fr_build].n = 0;
    fr[fr_build].ntx = 0;
    fr[fr_build].ok = 0;
    cur_obj = 0;
}

static void on_pc(unsigned pc, unsigned s)
{
    (void)s;
    pc &= 0xffff;
    unsigned from = prev_pc; prev_pc = pc;
    if (pc < CART_END) {
        cur_site = pc;
        switch (pc) {
        case CART_START:
            if (!in_cart_boot) {
                in_cart_boot = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0;
                /* the cartridge starts: the DISPLAY page, while it waits there.
                   A new game after GAME OVER also comes back here: the
                   cartridge goes straight to the course then, so does the port */
                if (stage < 2 || restart_req) { restart_req = 0; stage = ww3d_flat ? 2 : 1; if (stage == 1) intro_start(); }   /* stage 1: the DISPLAY page alone */
            }
            break;
        case 0x06EC:                                   /* a roadside object: X = its slot */
            cur_slot = (uint16_t)e6809_get_x(); in_road = 1; in_car = 0; cur_rk = R_OTHER;
            break;
        case 0x0707:                                   /* ... and its descriptor */
            cur_desc = (uint16_t)e6809_get_u(); cur_rk = road_obj_kind(cur_desc);
            break;
        case 0x0795: {                                 /* a car: X = its slot */
            cur_slot = (uint16_t)e6809_get_x(); in_car = 1; in_road = 0;
            unsigned sl = ((unsigned)(cur_slot - 0xC915u) / 5u) & 15u;
            /* a car that was not on the course the frame before is a new
               one: the next colour */
            if (slot_seen[sl] != fr_no && slot_seen[sl] != fr_no - 1) {
                /* a colour drawn at random among those the wheel has room
                   for (two cars in a row may share one) */
                car_rng = car_rng * 1103515245u + 12345u + (uint32_t)fr_no;
                slot_col[sl] = (uint8_t)pick_car_colour(car_rng >> 16);
            }
            slot_seen[sl] = fr_no;
            cur_carcol = slot_col[sl];
            break; }
        case 0x06E4:                                   /* back in the course loop */
            in_car = in_road = 0;
            break;
        }
        return;
    }
    if (pc == 0xF000 && in_cart_boot && from < CART_END) {  /* the program restarts the console */
        in_cart_boot = 0; restart_req = 1;
        stage = 0; title_go = 0;
        return;
    }
    if (pc == 0xF495) {                      /* Print_Str (also from Print_Str_d, _yx, _hwyx, Print_List) */
        unsigned u = e6809_get_u() & 0xffff;
        /* the console prints the cartridge's title page (its strings are
           in the cartridge): from here its tune plays and the page is shown */
        if (!in_cart_boot && stage == 0 && !title_go && u < CART_END) { title_go = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0; }
        if (!capturing()) return;
        cframe_t *f = &fr[fr_build];
        cur_obj++;
        if (f->ntx < 16) {
            int n = 0;
            while (n < 23) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; f->tx[f->ntx].s[n++] = (char)ch; }
            f->tx[f->ntx].obj = cur_obj; f->tx[f->ntx].n = (uint8_t)n; f->tx[f->ntx].site = (uint16_t)cur_site; f->tx[f->ntx].u = (uint16_t)u;
            if (n) f->ntx++;
        }
        return;
    }
    if (from >= CART_END && pc != 0xF192) return;
    switch (pc) {
    case 0xF192:                             /* Wait_Recal: frame complete */
        if (capturing()) {
            frame_done();
            /* one picture per turn: the game does not wait for its own
               refresh timer (the wheel is the clock) */
            if (ww3d_frame_lock && stage == 2 && in_cart_boot) vecx_t2_expire();
        }
        break;
    case 0xF410: case 0xF3BC: case 0xF2D5: case 0xF46E:   /* vector list draws */
    case 0xF40E: case 0xF3B7: case 0xF3B1: case 0xF3AD: case 0xF3DF:
    case 0xF3D6: case 0xF3DA: case 0xF3D8: case 0xF40C: case 0xF3B5:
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
    c->k = in_cart_boot ? site_kind(cur_site) : K_TEXT;
    c->rk = 0; c->col = 0;
    c->obj = cur_obj;
    c->grp = (uint16_t)(0x8000u | cur_obj);
    c->desc = 0;
    if (c->k == K_SCEN && in_road) { c->rk = cur_rk; c->grp = cur_slot; c->desc = cur_desc; }          /* the board and its legs: one object */
    if (c->k == K_CAR && in_car) { c->col = cur_carcol; c->grp = cur_slot; }
    if (c->k == K_PLAYER || c->k == K_PEXPL) c->grp = 0x7FFF;                         /* body, wheels, marks, explosion: one object */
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
/* The game projects the ground towards the horizon (the line @053B): a
   point of the ground at screen distance h below the horizon is at depth
   ~ 1/h, so its disparity is linear in h. The road is taken point by point;
   an object (car, flag, billboard) stands on the ground: all of it takes
   the depth of its lowest point. The mountains are on the horizon. */
static float vp_y = 1200;

static void find_horizon(const cframe_t *f)
{
    long sum = 0; int n = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k != K_HORIZON || abs(c->y1 - c->y0) > 200) continue;
        sum += c->y0 + c->y1; n += 2;
    }
    if (n) vp_y = (float)sum / (float)n;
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
static col_t text_colour(unsigned site)
{
    /* the panel is drawn in strokes (render_game): red, after the player's
       car, has the most time left, blue holds the road, green the hills,
       the horizon and the mountain */
    switch (site) {
    case 0x0DD2: return C_BLUE;     /* top centre: the time (in blue after the road, which comes first) */
    case 0x0DC6: return C_GREEN;    /* top right: the lap time */
    case 0x0DAE: return C_BLUE;     /* right, second line: the speed (in blue, the colour with time to spare: in red, with the player's car, it overflowed; the console's log) */
    case 0x0DE4: return C_GREEN;    /* left, second line: the score (large) */
    case 0x0DBA: return C_RED;      /* top left: the gear */
    case 0x0D99:                    /* the countdown */
    case 0x0DF7: return ww3d_style ? C_CYAN : C_RED;   /* GAME OVER: sky blue in COLOR+ (in red, with the snow and the orange flanks, it did not always show), red in 3D IMAGER BOX (seen well there) */
    default:     return ww3d_style ? C_CYAN : C_GREEN;   /* messages (PREPARE TO QUALIFY / RACE, countdown, GAME OVER, whatever is printed there), full brightness: sky blue (blue + green) in COLOR+, green in 3D IMAGER BOX */
    }
}

/* the console's title page, flat, where the console prints it: the
   cartridge's title in blue, the console's copyright line in green (as
   HYPERCHASE (IN 3D)), the next line (Pole Position's licence) in red. A fourth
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
#ifdef PITREX_SIM
        { static int sh; if (getenv("TITLEDBG") && sh++ < 12) fprintf(stderr, "TITLE str %d u=%04X [%.*s] x %d y %d\n", ti, f->tx[ti].u, tt.n, tt.s, tt.x, tt.y); }
#endif
        tt.x = (int16_t)(-tt.n * tt.cw / 2);   /* each line centred (the console's own places put the long lines too far right) */
        tt.z = 127;          /* full brightness (the console prints the title dim), as HYPERCHASE (IN 3D) */
        col_t c;
        if (f->tx[ti].u == 0x0011) {
            c = C_BLUE;
            /* centred on the screen (as BERZERK IN COLOR): the header places
               the title where the console's tune leaves it, off centre */
            tt.x = (int16_t)(-((tt.n - 1) * tt.cw + tt.cw * 8 / 18) / 2);
        }
        else { if (other >= 3) continue; c = other++ ? C_GREEN : C_RED; }   /* the console's copyright (short) in red; Namco's line and ALL RIGHTS RESERVED under it in green, the widest colour: in red the two did not fit together and blinked */
        emit_text(t, c, &tt);
    }
}

static col_t seg_colour(const cseg_t *c, int lo, int hi)
{
    switch (c->k) {
    case K_ROAD:    return COL_ROAD;
    case K_HORIZON: return COL_HORIZON;
    case K_MOUNT:   return c->site < 0x05E0 ? COL_HILLS : c->site >= 0x05F8 ? COL_SNOW : COL_FLANK;
    case K_SCEN:
        if (c->rk == R_OIL) return COL_OIL;
        if (c->rk == R_BOARD) return c->site >= 0x077A ? COL_LEGS : c->desc == 0x14EF ? COL_BOARD2 : COL_BOARD1;
        if (c->rk == R_FLAG) {
            /* the pole: the upright strokes that come down into the lower
               half of the flag; the pennant: the rest (its own upright edge
               stays at the top) */
            int dx = abs(c->x1 - c->x0), dy = abs(c->y1 - c->y0);
            int bot = c->y0 < c->y1 ? c->y0 : c->y1;
            if (dx * 6 <= dy && hi > lo && (bot - lo) * 2 < (hi - lo)) return COL_POLE;
            return COL_PENNANT;
        }
        return COL_HILLS;
    case K_CAR:     return CAR_COLS[c->col % N_CAR_COLS];
    case K_PLAYER: case K_PEXPL: return COL_PLAYER;   /* an explosion has the colour of what explodes */
    default:        return COL_ROAD;
    }
}

/* the snow line of the mountain (@05FD): its two ends lie on the flanks;
   the outline (@05E5) is orange below them, white above (the top) */
static int snow_ok, snow_yl, snow_yr, snow_xm;
static void find_snow(const cframe_t *f)
{
    int xmin = 1 << 30, xmax = -(1 << 30);
    snow_ok = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k != K_MOUNT || c->site < 0x05F8) continue;
        int px[2] = { c->x0, c->x1 }, py[2] = { c->y0, c->y1 };
        for (int e = 0; e < 2; e++) {
            if (px[e] < xmin) { xmin = px[e]; snow_yl = py[e]; }
            if (px[e] > xmax) { xmax = px[e]; snow_yr = py[e]; }
        }
        snow_ok = 1;
    }
    snow_xm = (xmin + xmax) / 2;
}

/* one stroke of the outline, cut where it crosses the snow line's height */
static void emit_flank(turn_t *t, const cseg_t *c, int d)
{
    if (!snow_ok) { emit(t, COL_FLANK, c->x0, c->y0, c->x1, c->y1, d, d, c->z); return; }
    int lim = (c->x0 + c->x1) / 2 < snow_xm ? snow_yl : snow_yr;
    int a = c->y0 >= lim, b = c->y1 >= lim;
    if (a == b || c->y0 == c->y1) { emit(t, a ? COL_SNOW : COL_FLANK, c->x0, c->y0, c->x1, c->y1, d, d, c->z); return; }
    int xm = c->x0 + (int)((long)(c->x1 - c->x0) * (lim - c->y0) / (c->y1 - c->y0));
    emit(t, a ? COL_SNOW : COL_FLANK, c->x0, c->y0, xm, lim, d, d, c->z);
    emit(t, b ? COL_SNOW : COL_FLANK, xm, lim, c->x1, c->y1, d, d, c->z);
}

static void render_game(const cframe_t *f, turn_t *t)
{
    find_horizon(f);
    find_snow(f);
    /* per object: its lowest and highest points (where it stands on the
       ground, and its height) */
    static int16_t obj_low[1024], obj_high[1024]; static uint16_t obj_seen[1024]; static uint16_t stamp = 0;
    stamp++;
#define GI(g) ((g) & 0x8000u ? ((g) & 511u) : 512u + ((g) & 511u))
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        unsigned o = GI(c->grp);
        int lo = c->y0 < c->y1 ? c->y0 : c->y1, hi = c->y0 < c->y1 ? c->y1 : c->y0;
        if (obj_seen[o] != stamp) { obj_seen[o] = stamp; obj_low[o] = (int16_t)lo; obj_high[o] = (int16_t)hi; }
        else { if (lo < obj_low[o]) obj_low[o] = (int16_t)lo; if (hi > obj_high[o]) obj_high[o] = (int16_t)hi; }
    }
    /* printed strings: one raster item each instead of their dots, on the
       screen plane, printed first in their sector */
    static uint16_t txt_stamp[512]; static uint16_t tstamp = 0; tstamp++;
    text_t hud[8]; col_t hud_col[8]; int nhud = 0;
    text_t msg[12]; unsigned msg_site[12]; int msg_tx[12], nmsg = 0;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt;
        if (ww_txtdbg) { fprintf(stderr, "tx site %04X u %04X:", f->tx[ti].site, f->tx[ti].u); for (int q = 0; q < 24; q++) fprintf(stderr, " %02X", read8_bus((unsigned)(f->tx[ti].u + q))); fprintf(stderr, "\n"); }
        txt_stamp[f->tx[ti].obj & 511] = tstamp;        /* its dots are never drawn as lines */
        if (!text_from_dots(f, ti, &tt)) continue;
        /* the panel: printed first in its sector, every turn. The messages
           (PREPARE TO QUALIFY, the countdown, GAME OVER) are not: in red they
           come after the player's car, which is never cut for them */
        unsigned st = f->tx[ti].site;
        tt.prio = (uint8_t)(st == 0x0DAE || st == 0x0DBA || st == 0x0DC6 || st == 0x0DD2 || st == 0x0DE4);
        if (tt.prio && !ww3d_flat && ww_hud_strokes) {
            /* the panel in strokes of the console's own glyphs, where it
               prints them: five strings printed every turn took about
               11 ms of the 16 an eye has; in strokes about 2. The road
               (blue) and the mountain (white) then always have their time */
            if (nhud < 8) { hud[nhud] = tt; hud_col[nhud] = text_colour(st); nhud++; }   /* drawn after the player's car */
            continue;
        }
        /* the messages (PREPARE TO QUALIFY / RACE, GAME OVER), now that
           the panel's digits leave blue some room: drawn every turn, first
           in their sector (put off when the lines were thought to need the
           time, they came and went) */
        if (!ww3d_flat) { tt.prio = 1; tt.z = 127; }   /* at full brightness: the console prints them dim, and through the wheel's filters they were hardly seen */
        if (nmsg < 12) { msg[nmsg] = tt; msg_site[nmsg] = st; msg_tx[nmsg] = ti; msg_x0[nmsg] = tfd_x0; nmsg++; }
    }
    /* texts printed side by side on one line in the same colour (the end of
       lap: BONUS, the seconds, X 50, three strings counted down every few
       frames) become one string, spaces between: one text costs a whole run
       of seven rows, and three of them a turn did not fit (the picture
       jumped while the bonus was counted) */
    for (int i = 0; i < nmsg; i++) {
        if (msg[i].n == 0) continue;
        for (int j = 0; j < nmsg; j++) {
            if (j == i || msg[j].n == 0) continue;
            text_t *a = &msg[i], *b = &msg[j];
            if (text_colour(msg_site[i]) != text_colour(msg_site[j])) continue;
            if (abs(a->y - b->y) > a->ch / 8 || a->cw != b->cw || a->ch != b->ch) continue;
            int gap = b->x - (a->x + a->n * a->cw);
            if (gap < -a->cw / 3 || gap > 6 * a->cw) continue;
            int sp = (gap + a->cw / 2) / a->cw; if (sp < 0) sp = 0;
            if (a->n + sp + b->n > 23) continue;
            for (int q = 0; q < sp; q++) a->s[a->n++] = ' ';
            memcpy(a->s + a->n, b->s, b->n); a->n = (uint8_t)(a->n + b->n); a->s[a->n] = 0;
            b->n = 0; j = -1;                            /* again: a third may follow */
        }
    }
    /* the message scrolling to the left (PREPARE TO QUALIFY / RACE) moves
       a few dots each of the game's frames, about 39 a second; the wheel
       shows 22 pictures a second, so it moved one frame's step, then two:
       it jumped. Shown where it is at this moment, from its speed */
    for (int i = 0; i < nmsg; i++) {
        if (msg[i].n == 0) continue;
        if (msg_site[i] == 0x0D54 && !ww3d_flat) { scroll_place(f, &msg[i], msg_tx[i], msg_x0[i]); if (msg[i].n == 0) continue; }
#ifdef PITREX_SIM
        if (getenv("MSGX")) fprintf(stderr, "MSGX %llu site %04X x %d n %d [%s]\n", cyc_total, msg_site[i], msg[i].x, msg[i].n, msg[i].s);
#endif
        emit_text(t, ww3d_flat ? C_GREEN : text_colour(msg_site[i]), &msg[i]);
    }
    /* two passes: the player's car first (drawn first in its sector, every
       turn, whatever the rest needs), then everything else */
    for (int pass = 0; pass < 4; pass++) {
        if (pass == 3) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
        if (pass == 1)                                  /* the panel, right after the player's car */
            for (int h = 0; h < nhud; h++) {
                /* vector digits 4 x 6 on this grid: half the cell
                   wide, as high as the console's letters (the console's
                   dot glyphs, at 1/18 of the cell, came out as thin bars) */
                int pitch = hud[h].ch / 7, pw = hud[h].cw / 8;
                char buf[24]; memcpy(buf, hud[h].s, hud[h].n); buf[hud[h].n] = 0;
                col_t c = hud_col[h];
                for (int ch = 0; ch < 3; ch++)
                    if (ch == 0 ? COL_B(c) : ch == 1 ? COL_G(c) : COL_R(c))
                        font_digits(t, ch, buf, hud[h].x, hud[h].y - pitch, hud[h].cw, pw, pitch, 0, hud[h].z);
            }
        for (int i = 0; i < f->n; i++) {
            const cseg_t *c = &f->s[i];
            /* first in their sector: the player's car (red) and the horizon
               (green: four strokes across the whole screen; drawn last, one
               started near the end of the green ran on into the red) */
            /* first in their sector, in this order: pass 0 the player's car
               (red); pass 1 the road (blue: among the rest it came last, its
               near end being the deepest, and a short turn cut it - on the
               console the left eye, whose blue follows the change of eye,
               lost the whole road); pass 2 the horizon and the mountain
               (white: drawn in all three colours, the snow must not turn
               yellow or cyan); pass 3 the rest */
            /* yesterday's order: pass 0 the player's car; pass 1 the panel,
               then the road; pass 2 the horizon and the mountain; pass 3 the
               rest */
            int cls = (c->k == K_PLAYER || c->k == K_PEXPL) ? 0 : c->k == K_ROAD ? 1
                    : (c->k == K_HORIZON || (c->k == K_MOUNT && c->site >= 0x05E0)) ? 2 : 3;
            if (cls != pass) continue;
            if (txt_stamp[c->obj & 511] == tstamp) continue;       /* drawn as text */
            if (c->k == K_TEXT) continue;                          /* a text the capture missed: never as dots */
            unsigned o = GI(c->grp);
            int d0, d1;
            col_t col = seg_colour(c, obj_low[o], obj_high[o]);
            switch (c->k) {
            case K_ROAD:                                /* on the ground: point by point */
                d0 = disparity_h(vp_y - c->y0); d1 = disparity_h(vp_y - c->y1);
                break;
            case K_HORIZON: case K_MOUNT:
                d0 = d1 = ww_depth_far;
                break;
            case K_OTHER:
                d0 = d1 = 0;
                break;
            default:                                     /* standing on the ground */
                d0 = d1 = disparity_h(vp_y - obj_low[o]);
                break;
            }
            if (ww3d_flat) { col = C_GREEN; d0 = d1 = 0; }       /* no wheel: one colour, no relief */
            else {
                /* convergence (menu): the whole game moved back or forward
                   by the same amount, so the order of the depths stays; the
                   panel and the messages stay on the screen (not here) */
                int cv = ww3d_conv * CONV_STEP;
                d0 = (d0 + cv) * ww3d_relief / 8; d1 = (d1 + cv) * ww3d_relief / 8;
            }
            if (!ww3d_flat && c->k == K_MOUNT && c->site >= 0x05E0 && c->site < 0x05F8) { emit_flank(t, c, d0); continue; }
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
int ww3d_in_intro(void) { return stage < 2; }
void ww3d_skip_intro(void) { stage = 2; }
void ww3d_allow_frame(void) { frames_allowed = frames_done + 1u; }   /* never more than one picture ahead */
int ww3d_waiting(void) { return ww3d_frame_lock && stage == 2 && in_cart_boot && (int32_t)(frames_done - frames_allowed) >= 0; }

void ww3d_wheel_levels(int w, uint8_t lev[3][3])
{
    (void)w;
    const col_t c3[3] = { COL_ROAD, CAR_COLS[0], COL_PLAYER };    /* road, another car, the player's car */
    for (int i = 0; i < 3; i++) { lev[i][0] = (uint8_t)(COL_B(c3[i]) * 16 / 3); lev[i][1] = (uint8_t)(COL_G(c3[i]) * 16 / 3); lev[i][2] = (uint8_t)(COL_R(c3[i]) * 16 / 3); }
}

int ww3d_init(const uint8_t *game, unsigned romlen, const uint8_t *bios, psg_out_fn psg)
{
    if (romlen < PP_ROM_LEN || ww3d_rom_crc32(game, PP_ROM_LEN) != PP_CRC) return 0;
    if (!bios || (((unsigned)bios[0x1FFE] << 8) | bios[0x1FFF]) < 0xE000u) return 2;
    g_rom = game; g_psg = psg;
    memset(cart, 0, sizeof cart);
    memcpy(cart, game, PP_ROM_LEN);           /* the image is used as is */
    memcpy(rom, bios, 8192);
    /* the title, from the cartridge's header (its first title line) */
    { int n = 0; while (n < (int)sizeof ww3d_title - 1 && !(game[0x11 + n] & 0x80)) { ww3d_title[n] = (char)game[0x11 + n]; n++; } ww3d_title[n] = 0; }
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
    memset(slot_seen, 0xff, sizeof slot_seen);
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
    if (stage == 1) {                          /* the DISPLAY page; the game waits */
        if (!intro_run(cycles, in)) { stage = 2; hold_buttons = 1; frames_allowed = frames_done; }
        return;
    }
    if (stage == 0) {
        /* before the title page: not shown, not heard, run fast; the
           title page and its tune: at their own pace */
        feed_input(&none); vecx_emu(title_go ? (long)cycles : (long)cycles * 6); return;
    }
    /* the button that left the DISPLAY page must not also answer the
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
    if (restart_req) goto out;      /* the console restarts: the title page comes again when the cartridge starts */
    if (fr_show < 0 || fr[fr_show].title) goto out;
    render_game(&fr[fr_show], t);
out:
    if (ww_optimize) ww3d_optimize(t);
    for (int p = 0; p < PH_N; p++) ww3d_last_counts[p] = t->ph[p].n;
}

int ww3d_dbg_state(void) { return (int)(frames_done & 0xffff) | stage << 16; }

/* ===================================================================== */
/*  drawing order (FORTRESS OF NARZOD (IN 3D)'s)                              */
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
    /* the game only (the pages before it are never merged) */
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
