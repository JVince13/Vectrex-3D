/* POLAR RESCUE 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * POLAR RESCUE 3D - core: emulation glue, capture, classification, depth,
 * colours and the 6-sector stereo renderer. See ww3d.h and docs/ROM-MAP.md.
 * Its common parts are POLAR RESCUE 3D 0.9's, STAR TREK 3D/STAR SHIP 3D 0.9's and POLE POSITION 3D
 * 0.9's (github.com/JVince13/vectrex-3D), grown out of HYPERCHASE 3D and
 * WEB WARP 3D.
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
#define C_CYAN   RGB(0, 3, 3)      /* green and blue, both full */
#define C_SKY    RGB(0, 2, 3)      /* sky blue: blue with some green */
#define C_MAGENTA RGB(3, 0, 3)     /* strong violet: blue and red at full */

int ww3d_relief = 8;        /* 0..10, from the menu */
int ww3d_conv = 0;          /* -5..+5, from the menu: the whole game moved back (+) or forward (-), CONV_STEP a step */
#define CONV_STEP 300
int ww3d_flat = 0;          /* no wheel: plain 2D game, green */
int ww3d_last_counts[PH_N];
uint32_t ww3d_frames;
/* Polar Rescue runs at its own pace, and each wheel turn shows its latest
   picture */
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

/* depth (beam units of disparity: + behind the screen, - in front).
   The dashboard of the submarine (its hull, the green line of its window,
   the dial, the needles, the gauges, the counters, the lives and the score)
   is the nearest plane; the world is seen through the window, behind it:
   what is small (far) goes back, what grows as it comes nearer comes
   forward. The relief level of the menu scales it all */
int ww_depth_far    = 3600;   /* the farthest: the end of the tunnel, a speck in the sea */
int ww_depth_near   = 3000;   /* (kept for the hosts) */
int ww_depth_conv_h = 4500;   /* the size (beam units) at which a world object is as near as it comes (9000 at first: most stayed at the back, the relief looked weak) */
int ww_depth_max    = 3800;   /* clamp, both ways */
#define D_DASH     (-3800)    /* the dashboard (its texts, the score, the messages with it): as far out as it goes */
#define D_WINDOW   (-2700)    /* what lands on the window (the ice that bursts on it) */
#define D_OBJ_NEAR (-2400)    /* the nearest a world object comes: just behind the window */
#define D_TUNNEL_NEAR (-2000) /* the mouth of the tunnel */
#define D_SEA      3000
#define OBJ_DIST_FAR 160       /* a sea object this far from the submarine (the game's units: measured 5 to 270) or more is at the back */
#define D_EXPLO_FAR   3600     /* an explosion: its centre, at the back of the relief */
#define D_EXPLO_SHORT (-1200)  /* the shorter rays' far ends */
#define D_EXPLO_NEAR (-3800)   /* its lines' far ends: out of the screen, as near as the dashboard (the whole relief) */
#define D_MAEL     2200       /* the maelstrom's swirl */
#define D_BUBBLE_NEAR (-2400) /* the biggest bubble */
#define BUBBLE_DOT 300        /* a bubble smaller than this is drawn as one dot */
#define BUBBLE_HALF 480       /* a bubble smaller than this is drawn with half its sides */
#define BUBBLE_BIG 600        /* the size (beam units) of the biggest bubbles (measured: 200 to 600) */

/* ===================================================================== */
/*  object categories                                                    */
/* ===================================================================== */
enum { K_OTHER, K_TUNNEL, K_HULL, K_NEEDLE, K_GAUGE, K_TRI_L, K_TRI_R, K_DIG_L, K_DIG_R,
       K_ARROW, K_LIVES, K_SCORE, K_MSG, K_SEA, K_BUBBLE, K_EXPLO, K_MAEL, K_SHARDS,
       K_SONAR, K_OBJ, K_BASE, K_TEXT, K_SCORE2, K_N };   /* K_SCORE2: the other player's score, not shown */
#define MK_WEAK 0x80                 /* a marker that only counts when no other is active */

/* where the cartridge draws: the address of the instruction (JSR) that
   leads to the drawing, the drawing done deeper (until it returns) is that
   object's (see docs/ROM-MAP.md) */
typedef struct { uint16_t pc; uint8_t k; } mark_t;
#define N_MARK 32

typedef struct {
    const char *name;
    uint32_t crc;
    uint16_t cart_start;           /* the first instruction after the header */
    uint16_t frame_pc;             /* the end of a picture: $F192 (Wait_Recal) or the cartridge's own wait */
    uint16_t obj_upd, obj_drw, obj_end;   /* the object loop: its two calls, the next object */
    uint8_t  obj_expl;             /* the object's explosion counter (offset in its slot) */
    uint16_t base_a, base_b;       /* the rescue base: its drawing call, after it */
    uint16_t printer;              /* the cartridge's own text printer (U = the string) */
    uint16_t ram_dmg, ram_oxy, ram_sonar;   /* the left counter (torpedoes left), the right one (damage), BCD; the sonar on */
    uint16_t ram_speed;            /* the submarine's speed (signed, 16 bits): + forward, - reverse */
    uint16_t shape_lo, shape_hi;   /* the cartridge's own list drawing routine (X = the list at shape_lo + 2) */
    uint16_t veh_list;             /* the vehicle leaving the rescue base (drawn twice, mirrored) */
    uint16_t ice_lo, ice_hi;       /* the ice blocks' lists (their frames) */
    uint16_t page_site;            /* the PLAYER / GAME page (Select_Game) */
    mark_t   mk[N_MARK];
} romver_t;

static const romver_t VERSIONS[] = {
    /* BATTLE MODE / DOCKING MODE / SUBMARINE READY FOR LAUNCH */
    { "POLAR RESCUE", 0xA7471784u, 0x001F, 0x097B,
      0x0773, 0x077B, 0x077D, 14, 0x07F8, 0x07FA, 0x1055, 0xC8D7, 0xC8B0, 0xC8C2, 0xC8DF, 0x16AA, 0x1700, 0x1B8E, 0x1C51, 0x1C75, 0x002B,
      { { 0x01E9, K_TUNNEL }, { 0x09A3, K_HULL }, { 0x09D7, K_NEEDLE }, { 0x09E2, K_NEEDLE },
        { 0x0AB9, K_GAUGE }, { 0x0AD6, K_GAUGE }, { 0x0B17, K_GAUGE }, { 0x0AC7, K_TRI_L }, { 0x0AF9, K_TRI_R },
        { 0x0A8F, K_DIG_L }, { 0x0AA2, K_DIG_R }, { 0x0A79, K_ARROW }, { 0x0B7A, K_SONAR }, { 0x0C9D, K_BUBBLE },
        { 0x0509, K_EXPLO }, { 0x0510, K_EXPLO }, { 0x072A, K_MAEL }, { 0x0BC2, K_LIVES }, { 0x0BDD, K_SCORE2 }, { 0x0BF1, K_SCORE },
        { 0x0BFF, K_MSG }, { 0x0C0D, K_MSG }, { 0x0C3E, K_MSG }, { 0x059D, K_SEA }, { 0x1453, K_SHARDS },
        { 0x1041, K_MSG | MK_WEAK }, { 0x1048, K_MSG }, { 0, 0 } } },   /* (1048: BATTLE MODE, DOCKING MODE, called alone) */
    /* RED ALERT / DOCKING / SUBMARINE READY CAPTAIN (the [a1] image) */
    { "POLAR RESCUE RED ALERT", 0xAD844645u, 0x001F, 0xF192,
      0x070C, 0x0710, 0x0712, 13, 0x0787, 0x0789, 0x1033, 0xC8C1, 0xC8C0, 0xC8D2, 0xC8ED, 0x16BC, 0x1712, 0x1B93, 0x1C56, 0x1C7A, 0x002B,
      { { 0x01ED, K_TUNNEL }, { 0x08BC, K_HULL }, { 0x08EF, K_NEEDLE }, { 0x08FA, K_NEEDLE },
        { 0x09CC, K_GAUGE }, { 0x09E9, K_GAUGE }, { 0x09DA, K_TRI_L }, { 0x0A0C, K_TRI_R },
        { 0x09A7, K_DIG_L }, { 0x09BA, K_DIG_R }, { 0x0991, K_ARROW }, { 0x11F5, K_BUBBLE | MK_WEAK },
        { 0x04E4, K_EXPLO }, { 0x04EB, K_EXPLO }, { 0x06C1, K_MAEL }, { 0x0A49, K_LIVES }, { 0x0A64, K_SCORE2 },
        { 0x0A78, K_SCORE }, { 0x0A86, K_MSG }, { 0x0AC0, K_MSG }, { 0x0584, K_SEA }, { 0x1447, K_SHARDS },
        { 0x101F, K_MSG | MK_WEAK }, { 0x1026, K_MSG }, { 0, 0 } } },   /* (1026: RED ALERT, DOCKING, called alone) */
};
#define N_VERSIONS (int)(sizeof VERSIONS / sizeof VERSIONS[0])
static const romver_t *M = &VERSIONS[0];
static uint8_t mark_of[0x2000];
static unsigned cur_list;          /* the list the cartridge's list routine draws */    /* cartridge address -> marker kind (0 none) */

int ww3d_rom_version(const uint8_t *d, unsigned n)
{
    if (n < PP_ROM_LEN) return -1;
    uint32_t c = ww3d_rom_crc32(d, PP_ROM_LEN);
    for (int i = 0; i < N_VERSIONS; i++) if (VERSIONS[i].crc == c) return i;
    return -1;
}
const char *ww3d_version_name(int v) { return v >= 0 && v < N_VERSIONS ? VERSIONS[v].name : "?"; }

/* colours, Narrow Escape wheel */
#define C_BROWN    RGB(2, 1, 0)    /* red with a little green */
#define C_DKORANGE RGB(3, 1, 0)    /* dark orange: red with less green than orange */
#define COL_TUNNEL  C_CYAN
#define COL_HULL    C_GREEN        /* the submarine, its window's line, the gauges, the lives */
#define TUN_FLOOR_MIN 8000       /* a tunnel frame smaller than this: no floor */
#define D_OBJ_CLOSE (-3000)      /* the nearest objects, this far out of the screen */
#define D_BASE_NEAR 0            /* the base docked (its rings 24000 wide): on the screen's plane */
#define RAMP_DOT_Z 70            /* the ramp's dotted middle: brightness out of 127 */
#define RAMP_DOT_CLEAR 300       /* ... and none this close to the vehicle */
#define RAMP_FOOT_Y (-7620)      /* the ramp's foot (the dashboard's top), when no ramp is drawn */
#define GAUGE_R_SHIFT 260        /* the right gauge moved right by this (about 1.5 mm) */
#define DIAL_BACK   0              /* the dial and needles on the dashboard's plane, as all of it */
#define COL_DIAL    C_RED          /* the central dial */
#define COL_NEEDLE  C_RED
#define COL_ARROW   C_CYAN         /* the arrow pointing to the rescue base */
#define COL_LIVES   C_RED          /* the submarines left */
#define COL_SCORE   C_BLUE
#define COL_MSG     C_BLUE         /* the messages, GAME OVER: blue alone (in sky blue, their green took most of the green sector) */
#define COL_ALERT   C_RED          /* RED ALERT / BATTLE MODE */
#define COL_DOCK    C_CYAN         /* DOCKING / DOCKING MODE */
#define COL_SEA     C_BLUE         /* the surface of the sea */
#define COL_BUBBLE  C_BLUE
#define COL_EXPLO   C_BLUE         /* the explosions' lines */
#define COL_MAEL    C_BLUE         /* the maelstrom */
#define COL_ICE     C_WHITE        /* the ice blocks, the ice bursting on the window */
#define COL_SONAR   C_YELLOW       /* the sonar's dots */
#define COL_BASE    C_CYAN         /* the rescue base */
#define COL_SIGHT   C_YELLOW       /* the small central aiming cross */
#define COL_SEL_NUM C_GREEN        /* the game select page's numbers */
#define COL_RAMP    C_YELLOW       /* the docking ramp */
#define COL_RAMP_MID C_YELLOW      /* its dotted middle line */
#define COL_HUB     C_YELLOW       /* the piece in the middle of the base */
#define COL_VEHICLE C_MAGENTA      /* the vehicle leaving the base */
#define COL_CABLE   C_BLUE         /* a mine's cable */
/* the objects of the cartridge's object table, by type */
static const col_t OBJ_COL[8] = {
    C_MAGENTA,   /* 0: the submarine's torpedoes */
    C_BROWN,     /* 1: the enemy boats' torpedoes */
    C_DKORANGE,  /* 2: the mines (stars held by a long cable, the cable blue) */
    C_GREEN,     /* 3: the enemy boats (green: in brown, with RED ALERT, the narrow red sector did not hold them) */
    C_WHITE,     /* 4: the drifting ice */
    C_DKORANGE, C_DKORANGE, C_DKORANGE };   /* (none known: the mines' colour) */

/* the counters: oxygen (99 at the start, going down) and damage (0 at the
   start, going up), and the triangles of their gauges with them */
static col_t oxy_colour(int v)
{
    if (v >= 50) return C_YELLOW;
    if (v >= 20) return C_ORANGE;
    return C_RED;                      /* below 20 % */
}
static col_t dmg_colour(int v)
{
    if (v <= 50) return C_YELLOW;
    if (v <= 80) return C_ORANGE;
    return C_RED;                      /* above 80 */
}
/* the torpedoes left (the left counter) */
static col_t torp_colour(int v)
{
    if (v >= 6) return C_YELLOW;
    if (v >= 4) return C_ORANGE;
    if (v >= 2) return C_ORANGE;           /* (dark violet showed only its blue on the console) */
    return C_RED;
}
/* the speed (the right gauge's arrow): forward orange, stopped yellow,
   reverse magenta */
static col_t speed_colour(int v)
{
    if (v > 0x20) return C_ORANGE;
    if (v < -0x20) return C_MAGENTA;
    return C_YELLOW;
}
static int bcd(unsigned b) { return (int)((b >> 4) & 15) * 10 + (int)(b & 15); }

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* drawing call number in the frame: one object */
    uint16_t site;
    uint8_t type;          /* object: its type */
    uint8_t sc;
    uint8_t idx;           /* object: exploding; message: its colour */
    uint8_t pad;
    int16_t key;
    uint8_t from;
    uint8_t pad2;
} cseg_t;

#define MAXSEG 1400
typedef struct {
    cseg_t s[MAXSEG];
    int n;
    uint8_t ok;
    uint8_t title;         /* the console's title page */
    uint8_t msg;           /* a message screen and nothing of the game */
    uint8_t sonar;         /* the sonar is on */
    uint8_t dmg, oxy;      /* the counters (BCD): left (torpedoes), right (damage) */
    int16_t spd;           /* the submarine's speed */
    unsigned long long cyc; /* the console's time when it was complete */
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
static uint8_t  in_cart_boot = 0;
static unsigned long long last_own_cyc = 0;   /* when the cartridge's own wait last came */
static uint32_t frames_allowed = 0, frames_done = 0;
/* the markers in force: a small stack (an object's drawing calls the
   cartridge's own routines, which reach other markers' code only through
   weak markers) */
#define MSTK 6
static uint8_t  mk_k[MSTK], mk_type[MSTK], mk_x[MSTK], mk_col[MSTK];
static int16_t  mk_dist[MSTK];      /* an object: how far in front of the submarine it is (the game's units) */
static uint16_t mk_s[MSTK], mk_pc[MSTK], mk_obj[MSTK];
static int      mk_n = 0;

static const uint8_t *g_rom;
static psg_out_fn g_psg;

#define CART_END   0x2000          /* 8 KB cartridge */

static int capturing(void) { return in_cart_boot || (stage == 0 && title_go); }

static void frame_done(void)
{
    cframe_t *f = &fr[fr_build];
    f->ok = 1; f->title = (uint8_t)!in_cart_boot; f->cyc = cyc_total;
    /* a message screen (the launch, NEXT PLAYER READY, GAME OVER, PAUSE,
       REPLAY): the wheel slows down to 20 turns a second there (main.c),
       so that the message and all the rest fit. RED ALERT and DOCKING come
       in the middle of a game: the wheel keeps its speed for them */
    f->msg = 0;
    for (int i = 0; i < f->ntx; i++) {
        const char *x = f->tx[i].s; char b[24]; int n = f->tx[i].n < 23 ? f->tx[i].n : 23;
        memcpy(b, x, (size_t)n); b[n] = 0;
        if (strstr(b, "SUBMARINE") || strstr(b, "READY") || strstr(b, "LAUNCH") || strstr(b, "CAPTAIN") ||
            strstr(b, "GAME OVER") || strstr(b, "PAUSE") || strstr(b, "REPLAY")) f->msg = 1;
    }
    f->sonar = (uint8_t)(read8_bus(M->ram_sonar) != 0);
    f->dmg = (uint8_t)read8_bus(M->ram_dmg); f->oxy = (uint8_t)read8_bus(M->ram_oxy);
    f->spd = (int16_t)((read8_bus(M->ram_speed) << 8) | read8_bus(M->ram_speed + 1));
    if (ww_dump) { fprintf(ww_dump, "F %ld %d %llu\n", fr_no, f->n, cyc_total); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %04X %d %d %d %d %d\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].site, f->s[i].k, f->s[i].type, f->s[i].obj, f->s[i].key, f->s[i].idx * 16 + f->s[i].pad); }
    fr_no++;
    if (in_cart_boot) { ww3d_frames++; frames_done++; }
    fr_show = fr_build;
    fr_build ^= 1;
    fr[fr_build].n = 0;
    fr[fr_build].ntx = 0;
    fr[fr_build].ok = 0;
    cur_obj = 0;
}

/* a message's colour, from its text */
static uint8_t msg_colour(unsigned u)
{
    char s[24]; int n = 0;
    while (n < 23) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; s[n++] = (char)ch; }
    s[n] = 0;
    if (strstr(s, "ALERT") || strstr(s, "BATTLE")) return COL_ALERT;
    if (strstr(s, "DOCK")) return COL_DOCK;
    /* the launch message on three lines: its middle one (READY, READY FOR)
       in green, the two others in blue: three printed lines did not fit in
       the blue sector with the tunnel */
    return COL_MSG;
}
/* the launch message: SUBMARINE / READY / CAPTAIN (READY FOR / LAUNCH) */
static int is_launch(unsigned u)
{
    char s[24]; int n = 0;
    while (n < 23) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; s[n++] = (char)ch; }
    s[n] = 0;
    return strstr(s, "SUBMARINE") || strstr(s, "LAUNCH") || strstr(s, "CAPTAIN") || (strstr(s, "READY") && !strstr(s, "PLAYER"));
}

static uint8_t son_type[32];
/* the docking ramp's lines (its two sides, its top, its dotted middle): the
   JSRs that draw them, per version */
static int is_ramp(unsigned site, int a1, int *dotted)
{
    static const uint16_t v0[4] = { 0x15E4, 0x15F8, 0x1608, 0x1623 }, va[4] = { 0x15DB, 0x15EF, 0x15FF, 0x161A };
    const uint16_t *v = a1 ? va : v0;
    for (int i = 0; i < 4; i++) if (site == v[i]) { *dotted = i == 3; return 1; }
    return 0;
}   /* the sonar's dots: the type of the object each stands for */
static int since_tunnel = 1000;   /* pictures since the last one with the tunnel */
static void on_pc(unsigned pc, unsigned s)
{
    pc &= 0xffff; s &= 0xffff;
    unsigned from = prev_pc; prev_pc = pc;
    if (pc < CART_END) {
        cur_site = pc;
        /* a marker is over once its call has returned */
        /* (a message's: only once returned, S above where it was called;
           BATTLE MODE's routine prints at the level it was called at, after
           a call of its own had returned) */
        while (mk_n && s >= mk_s[mk_n - 1] + (mk_k[mk_n - 1] == K_MSG ? 1u : 0u) && pc != mk_pc[mk_n - 1]) mk_n--;
        if (pc == M->cart_start) {
            if (!in_cart_boot) {
                in_cart_boot = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0; mk_n = 0;
                /* the cartridge starts: the presentation, while it waits there */
                if (stage < 2 || restart_req) { restart_req = 0; stage = ww3d_flat ? 2 : 1; if (stage == 1) intro_start(); }
            }
            return;
        }
        if (pc == M->frame_pc && capturing()) {    /* the cartridge's own wait: the picture is complete */
            last_own_cyc = cyc_total;
            frame_done(); mk_n = 0;
            if (ww3d_frame_lock && stage == 2 && in_cart_boot) vecx_t2_expire();
            return;
        }
        if (pc == M->shape_lo + 2u) cur_list = e6809_get_x() & 0xffff;
        /* (READY FOR LAUNCH's version) what each sonar dot stands for: the
           game puts an object's dot in its list at $1414 (the object at 4,S);
           it keeps only "enemy" in the dot, the rest is noted here */
        if (M->frame_pc == 0x097B && pc == 0x1414) {
            unsigned sl = read8_bus(0xCB3D), ob = (read8_bus((s + 4) & 0xffff) << 8) | read8_bus((s + 5) & 0xffff);
            if (sl < 32) son_type[sl] = (uint8_t)(read8_bus(ob + 7) & 7);
        }
        uint8_t k = mark_of[pc]; uint8_t ty = 0, ex = 0; int16_t dist = 0;
        if (k == K_SONAR && M->frame_pc == 0x097B) {
            unsigned sl = ((e6809_get_x() & 0xffff) - 0xCB3Eu) / 3u;
            ty = sl < 32 ? (uint8_t)(son_type[sl] | 8) : 0;   /* (8: known) */
        }
        if (pc == M->obj_upd || pc == M->obj_drw) {
            unsigned u = e6809_get_u() & 0xffff;
            k = K_OBJ; ty = (uint8_t)read8_bus(u + 7); ex = (uint8_t)(read8_bus(u + M->obj_expl) != 0);
            {   /* how far it is from the submarine, across the sea (its x and z: y is the depth in the water) */
                int dx = (int16_t)((read8_bus(u + 0) << 8) | read8_bus(u + 1)) - (int16_t)((read8_bus(0xC880) << 8) | read8_bus(0xC881));
                int dz = (int16_t)((read8_bus(u + 4) << 8) | read8_bus(u + 5)) - (int16_t)((read8_bus(0xC884) << 8) | read8_bus(0xC885));
                float r = sqrtf((float)dx * dx + (float)dz * dz); dist = (int16_t)(r > 32000.f ? 32000.f : r);
            }
        } else if (pc == M->base_a) k = K_BASE;
        else if (pc == M->printer && mk_n && (mk_k[mk_n - 1] == K_MSG || mk_k[mk_n - 1] == K_SCORE)) {
            /* the cartridge prints a string with the console's letters, dot by
               dot (a message: 150 to 200 dashes): each string its own object,
               turned back into one raster text item (render_game) */
            unsigned u = e6809_get_u() & 0xffff;
            int t = mk_n - 1;
            if (mk_k[t] == K_MSG) mk_col[t] = msg_colour(u);          /* each string its colour */
            mk_obj[t] = ++cur_obj;
            cframe_t *f = &fr[fr_build];
            if (capturing() && f->ntx < 16) {
                int n = 0;
                while (n < 23) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; f->tx[f->ntx].s[n++] = (char)ch; }
                f->tx[f->ntx].obj = cur_obj; f->tx[f->ntx].n = (uint8_t)n; f->tx[f->ntx].site = mk_pc[t]; f->tx[f->ntx].u = (uint16_t)u;
                if (n) f->ntx++;
            }
            return;
        }
        if (!k) return;
        if ((k & MK_WEAK) && mk_n) return;
        if (mk_n && mk_pc[mk_n - 1] == pc && mk_s[mk_n - 1] == s) return;   /* the same call again */
        if ((k & ~MK_WEAK) == K_BUBBLE) dist = (int16_t)(e6809_get_u() & 0x7fff);   /* which bubble: its slot in the game's list */
        if (mk_n == MSTK) mk_n--;
        mk_k[mk_n] = (uint8_t)(k & ~MK_WEAK); mk_type[mk_n] = ty; mk_x[mk_n] = ex;
        mk_col[mk_n] = COL_MSG; mk_dist[mk_n] = dist; mk_s[mk_n] = (uint16_t)s; mk_pc[mk_n] = (uint16_t)pc; mk_obj[mk_n] = ++cur_obj;
        mk_n++;
        return;
    }
    if (pc >= 0xF000 && pc < 0xF100 && in_cart_boot && from < CART_END) {  /* the program restarts the console: as the first start */
        in_cart_boot = 0; restart_req = 1;
        stage = 0; title_go = 0;
        return;
    }
    if (pc == 0xF495) {                      /* Print_Str */
        unsigned u = e6809_get_u() & 0xffff;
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
    if (pc == 0xF192) {                      /* Wait_Recal: frame complete */
        /* the console's own title page (its Wait_Recal is called by the
           console itself): its pictures too, or the title never showed */
        if (!in_cart_boot && capturing()) { frame_done(); mk_n = 0; }
        else if (in_cart_boot && M->frame_pc == 0xF192 && from < CART_END && capturing()) {
            frame_done(); mk_n = 0;
            if (ww3d_frame_lock && stage == 2) vecx_t2_expire();
        }
        /* (READY FOR LAUNCH's version, which waits on its own) the console's
           game select page (PLAYER / GAME), its loop in the console's code:
           when the cartridge's own wait has not come for a while, these are
           the pictures, or that page never showed */
        else if (in_cart_boot && M->frame_pc != 0xF192 && capturing() && cyc_total - last_own_cyc > 300000ull) { frame_done(); mk_n = 0; }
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
    c->type = 0; c->idx = 0; c->pad = 0; c->key = 0; c->from = 0; c->pad2 = 0;
    c->sc = (uint8_t)vecx_scale();
    if (!in_cart_boot) { c->k = K_TEXT; c->obj = cur_obj; return; }
    if (mk_n) {
        int t = mk_n - 1;
        c->k = mk_k[t]; c->obj = mk_obj[t]; c->type = mk_type[t]; c->idx = mk_k[t] == K_MSG ? mk_col[t] : mk_x[t]; c->key = mk_dist[t];
    } else { c->k = K_OTHER; c->obj = cur_obj; }
    /* drawn by the cartridge's list routine: which list (the vehicle, the
       ice), whatever object drew it */
    if (cur_site >= M->shape_lo && cur_site < M->shape_hi) {
        unsigned l = cur_list - 1u;           /* (X has moved past the count) */
        /* the vehicle (its two halves, one list after the other), whoever
           draws it: after the ramp is down, the base's own routine draws it
           outside any object (it stayed cyan) */
        if (cur_list >= M->veh_list && l < M->veh_list + 0x1Cu && (c->k == K_OBJ || c->k == K_BASE || c->k == K_OTHER)) c->pad = 1;   /* (not the dashboard's digits: a list left over from before)*/
        else if (c->k != K_OBJ && c->k != K_BASE) ;
        else if (cur_list >= M->ice_lo && cur_list < M->ice_hi + 2u) c->pad = 2;
    }
}

static void on_psg(unsigned r, unsigned v)
{
    static int live = 0;
    if (!g_psg || r >= 14) return;
    if (stage != 2 && !(stage == 0 && title_go)) { live = 0; return; }   /* its title tune is heard, nothing before */
    if (!live) {
        live = 1;
        for (unsigned i = 0; i < 14; i++) if (i != r) g_psg(i, snd_regs[i] & 0xff);
    }
    g_psg(r, v);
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
/* the texts' colours: no sector of the Narrow Escape wheel has room for
   more than two or three printed strings besides its lines, so they are
   shared out: blue holds only the road, green the mountains, red the
   player's car (the heaviest) */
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



/* the texts printed by the console (the PLAYER / GAME page): words blue,
   numbers green */
static col_t text_colour(unsigned site) { (void)site; return C_BLUE; }

/* a world object at the size it is drawn: small = far, as big as
   ww_depth_conv_h (or bigger) = as near as it comes (just behind the
   window). The square root gives the near objects more room, as the
   perspective does */
static int depth_by_size(int size, int far, int near, int big)
{
    if (size < 0) size = 0;
    float k = (float)size / (float)big; if (k > 1.0f) k = 1.0f;
    k = sqrtf(k);
    return (int)((float)far + (float)(near - far) * k);
}

/* the central dial: the game draws it as dots (a dotted list). Its points
   give the corners of a hexagon (their convex hull, corners where the side
   turns); each side the game dotted is drawn as one line, a little dimmer
   than a dot; a side with no dot along it (the top, which is the hull's own
   line) is left out */
static int dial_isdot(const cseg_t *c)
{
    return c->k == K_HULL && abs(c->x1 - c->x0) + abs(c->y1 - c->y0) < 300 && abs(c->x0) < 7000 && c->y0 < -4000;
}
static long dial_cross(const int *o, const int *a, const int *b) { return (long)(a[0] - o[0]) * (b[1] - o[1]) - (long)(a[1] - o[1]) * (b[0] - o[0]); }
static int dial_cmp(const void *pa, const void *pb) { const int *a = pa, *b = pb; return a[0] != b[0] ? a[0] - b[0] : a[1] - b[1]; }
static void draw_dial(const cframe_t *f, turn_t *t, int z)
{
    static int pt[256][2], hu[520][2];
    int n = 0;
    for (int i = 0; i < f->n && n < 256; i++) if (dial_isdot(&f->s[i])) { pt[n][0] = f->s[i].x0; pt[n][1] = f->s[i].y0; n++; }
    if (n < 6) return;
    qsort(pt, (size_t)n, sizeof pt[0], dial_cmp);
    int k = 0;                                         /* convex hull (monotone chain) */
    for (int i = 0; i < n; i++) { while (k >= 2 && dial_cross(hu[k - 2], hu[k - 1], pt[i]) <= 0) k--; hu[k][0] = pt[i][0]; hu[k][1] = pt[i][1]; k++; }
    for (int i = n - 2, lo = k + 1; i >= 0; i--) { while (k >= lo && dial_cross(hu[k - 2], hu[k - 1], pt[i]) <= 0) k--; hu[k][0] = pt[i][0]; hu[k][1] = pt[i][1]; k++; }
    k--;                                               /* the last is the first */
    /* corners: where the side turns by more than about 10 degrees */
    static int cv[260][2]; int m = 0;
    for (int i = 0; i < k; i++) {
        const int *p0 = hu[(i + k - 1) % k], *p1 = hu[i], *p2 = hu[(i + 1) % k];
        double ax = p1[0] - p0[0], ay = p1[1] - p0[1], bx = p2[0] - p1[0], by = p2[1] - p1[1];
        double cr = ax * by - ay * bx, dt = ax * bx + ay * by;
        if (fabs(cr) > 0.18 * fabs(dt) || dt < 0) { cv[m][0] = p1[0]; cv[m][1] = p1[1]; m++; }
    }
    int dd = (D_DASH + DIAL_BACK + ww3d_conv * CONV_STEP) * ww3d_relief / 8;
    if (dd < -ww_depth_max) dd = -ww_depth_max;
    int top = -1, topy = -(1 << 30);                   /* the top side: the game leaves it to the hull's green line */
    for (int i = 0; i < m; i++) { int y = cv[i][1] + cv[(i + 1) % m][1]; if (y > topy) { topy = y; top = i; } }
    for (int i = 0; i < m; i++) {
        const int *a = cv[i], *b = cv[(i + 1) % m];
        if (i == top) {                                /* drawn yellow just under that green line */
            if (ww3d_flat) continue;
            emit(t, COL_DIAL, a[0], a[1] - 160, b[0], b[1] - 160, dd, dd, z * 3 / 4);
            continue;
        }
        /* a side the game dotted: a dot near its middle */
        int mx = (a[0] + b[0]) / 2, my = (a[1] + b[1]) / 2, near = 0;
        long L = labs(b[0] - a[0]) + labs(b[1] - a[1]);
        for (int q = 0; q < n && !near; q++) if (labs(pt[q][0] - mx) + labs(pt[q][1] - my) < L / 4 + 200) near = 1;
        if (!near) continue;
        if (ww3d_flat) emit(t, C_GREEN, a[0], a[1], b[0], b[1], 0, 0, z * 3 / 4);
        else emit(t, COL_DIAL, a[0], a[1], b[0], b[1], dd, dd, z * 3 / 4);
    }
}

typedef struct { char s[24]; int n, ch, x, y, adv, cw, hh, d; } pend_t;
static pend_t pend[8]; static int pend_n;   /* the messages in strokes, drawn after the rest */

/* 1 NEXT PLAYER READY, 2 GAME OVER, 0 another message */
static int death_msg(const char *x, int n)
{
    char b[24]; if (n > 23) n = 23; memcpy(b, x, (size_t)n); b[n] = 0;
    if (strstr(b, "GAME OVER")) return 2;
    if (strstr(b, "NEXT PLAYER")) return 1;
    return 0;
}
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
/* a string of the cartridge whose dots did not match the console's font
   (a message at the top, the score: on the console their scattered dashes
   came out as loose bright dots): printed in raster all the same, in the
   frame its dots fill, one cell per character */
static int text_from_box(const cframe_t *f, int ti, text_t *tt)
{
    uint16_t obj = f->tx[ti].obj;
    int n = f->tx[ti].n, minx = 1 << 30, maxx = -(1 << 30), ytop = -(1 << 30), ybot = 1 << 30, dot = 1 << 30, z = 0, cnt = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->obj != obj || c->y0 != c->y1) continue;
        int a = imin(c->x0, c->x1), b = imax(c->x0, c->x1);
        minx = imin(minx, a); maxx = imax(maxx, b); ytop = imax(ytop, c->y0); ybot = imin(ybot, c->y0);
        if (b - a > 0) dot = imin(dot, b - a);
        z = imax(z, c->z); cnt++;
    }
    int a = 0, b = n;
    while (a < b && f->tx[ti].s[a] == ' ') a++;
    while (b > a && f->tx[ti].s[b - 1] == ' ') b--;
    if (cnt < 2 || b <= a || ytop <= ybot) return 0;
    int m = b - a, pitch = (ytop - ybot) / 6; if (pitch <= 0) return 0;
    if (dot >= (1 << 30)) dot = pitch / 2;
    int cw = (maxx - minx + 2 * dot) / m; if (cw <= 0) return 0;
    memset(tt, 0, sizeof *tt);
    tt->x = (int16_t)minx; tt->y = (int16_t)(ytop + pitch); tt->cw = (int16_t)cw; tt->ch = (int16_t)(7 * pitch);
    tt->z = (uint8_t)z; tt->rows = 7; tt->fill = 1; tt->n = (uint8_t)m;
    memcpy(tt->s, f->tx[ti].s + a, (size_t)m);
    return 1;
}

int ww3d_scene(void);
/* the docking ramp drawn in this picture */
static int ramp_out(const cframe_t *f)
{
    int dotted, a1 = M->frame_pc == 0xF192;
    for (int i = 0; i < f->n; i++) if (f->s[i].k == K_BASE && is_ramp(f->s[i].site, a1, &dotted)) return 1;
    return 0;
}
/* a line of the piece at rest in the middle of the base */
static int in_hub(const cseg_t *c, int xc, int yc)
{
    return abs(c->x0 - xc) < 1400 && abs(c->x1 - xc) < 1400 && abs(c->y0 - yc) < 600 && abs(c->y1 - yc) < 600;
}
/* on the ramp: the base's depth at the base, the dashboard's at its foot */
static int ramp_depth(int y, int yc, int yf, int db)
{
    if (y >= yc || yc <= yf) return db;
    if (y <= yf) return D_DASH;
    return db + (int)((long)(D_DASH - db) * (yc - y) / (yc - yf));
}
static int is_dash(int k)
{
    return k == K_HULL || k == K_NEEDLE || k == K_GAUGE || k == K_TRI_L || k == K_TRI_R || k == K_DIG_L || k == K_DIG_R || k == K_ARROW || k == K_SCORE;   /* (not the lives: in the narrow red sector, on the NEXT PLAYER READY screen, they pushed out the dashboard and the message) */
}
#define MAXOBJ 512
static void render_game(const cframe_t *f, turn_t *t)
{
    /* printed strings of the console: one raster item each instead of their
       dots, on the screen plane */
    static uint16_t txt_stamp[512]; static uint16_t tstamp = 0; tstamp++;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt;
        if (!text_from_dots(f, ti, &tt) && !text_from_box(f, ti, &tt)) continue;   /* not read back at all: its dots are drawn as lines */
        txt_stamp[f->tx[ti].obj & 511] = tstamp;
        unsigned st = f->tx[ti].site;
        uint8_t mk = st < CART_END ? (uint8_t)(mark_of[st] & ~MK_WEAK) : 0;
        if (mk == K_MSG || mk == K_SCORE) {
            /* the cartridge's own strings: a message on the screen plane, the
               score on the dashboard's */
            col_t c = mk == K_SCORE ? COL_SCORE : msg_colour(f->tx[ti].u);
            {   /* the game select page: PLAYER and GAME blue, their numbers
                   green */
                int sel = 0;
                for (int q = 0; q < f->ntx; q++) if (f->tx[q].n == 6 && !memcmp(f->tx[q].s, "PLAYER", 6)) sel = 1;
                if (sel && f->tx[ti].n == 1 && f->tx[ti].s[0] >= '0' && f->tx[ti].s[0] <= '9') c = COL_SEL_NUM;
                else if (sel && mk == K_SCORE) c = COL_MSG;
            }
            /* the score on the dashboard's plane; the messages on the screen's:
               both eyes' copies the same, centred even when one is put off
               (on the dashboard's plane a copy put off left the other one
               alone, far off centre) */
            int d = D_DASH;   /* the messages too, on the dashboard's plane (on the screen's, behind the dashboard, the launch message was seen 8 mm to the right in the 3D Imager); every copy now fits its sector */
            if (ww3d_flat) { c = C_GREEN; d = 0; }
            else d = imax(-ww_depth_max, imin(ww_depth_max, (d + ww3d_conv * CONV_STEP) * ww3d_relief / 8));   /* clamped as the lines are (unclamped, the score stood in front of the dashboard) */
            const uint8_t lev[3] = { (uint8_t)(COL_B(c) * 16 / 3), (uint8_t)(COL_G(c) * 16 / 3), (uint8_t)(COL_R(c) * 16 / 3) };
            ww3d_text_prio = 1;
            if (mk == K_MSG && !ww3d_flat && is_launch(f->tx[ti].u)) {
                /* the launch message: SUBMARINE and CAPTAIN (LAUNCH) blue,
                   READY (READY FOR) green (whole in one colour, two of the
                   three lines were put off every turn; the red sector, the
                   narrowest, had no room for one) */
                const uint8_t lb[3] = { 16, 0, 0 }, lgr[3] = { 0, 16, 0 }, lrd[3] = { 0, 0, 16 };
                /* all blue, one row of dots in two (the blue sector holds
                   about one and a half whole lines: three at half cost) */
                (void)lrd;
                ww3d_text_rowsel = 1;
                (void)lgr;
                /* in blue strokes, whole letters (in dots, the three lines
                   did not fit in the blue sector: one row in three was
                   unreadable), centred on the dial */
                {
                    /* centred on the far end of the tunnel: its smallest frame
                       */
                    int dx0 = 1 << 30, dx1 = -(1 << 30), bsz = 1 << 30, best = 0;
                    for (int q = 0; q < f->n; ) {        /* each frame: tunnel lines joined end to start */
                        if (f->s[q].k != K_TUNNEL) { q++; continue; }
                        int g0 = 1 << 30, g1 = -(1 << 30), j = q;
                        do {
                            if (abs(f->s[j].x1 - f->s[j].x0) + abs(f->s[j].y1 - f->s[j].y0) >= 16) { g0 = imin(g0, imin(f->s[j].x0, f->s[j].x1)); g1 = imax(g1, imax(f->s[j].x0, f->s[j].x1)); }
                            j++;
                        } while (j < f->n && f->s[j].k == K_TUNNEL && f->s[j].x0 == f->s[j - 1].x1 && f->s[j].y0 == f->s[j - 1].y1);
                        if (g1 - g0 > 400 && g1 - g0 < bsz) { bsz = g1 - g0; dx0 = g0; dx1 = g1; best = 1; }
                        q = j;
                    }
                    if (!best) for (int q = 0; q < f->n; q++) if (dial_isdot(&f->s[q])) { dx0 = imin(dx0, f->s[q].x0); dx1 = imax(dx1, f->s[q].x0); }
                    int len = (int)strlen(tt.s); if (len > tt.n) len = tt.n;
                    while (len > 0 && tt.s[len - 1] == ' ') len--;
                    const int lcw = 560;   /* the letters of READY CAPTAIN's version, for both */
                    int adv = lcw * 15 / 14;   /* room between the letters, the whole a little narrower */
                    int w = len * adv - adv / 5;
                    int x0 = dx0 < dx1 ? (dx0 + dx1) / 2 - w / 2 : tt.x;
                    int li = strstr(tt.s, "SUBMARINE") ? 0 : (strstr(tt.s, "READY") ? 1 : 2);   /* the lines closer together (LAUNCH was crossed by the tunnel's floor) */
                    /* behind, at the far end of the tunnel */
                    int dl = ww_depth_far;   /* (by the far frame's size, it moved back and forth with the tunnel's zoom) */
                    dl = imax(-ww_depth_max, imin(ww_depth_max, (dl + ww3d_conv * CONV_STEP) * ww3d_relief / 8));
                    d = dl;
                    /* not too bright, and gone quickly as the submarine dives
                       (the tunnel's far frame opening past its usual zoom) */
                    int lz = 80;
                    if (best && bsz > 8600) lz = imax(0, 80 - (bsz - 8600) * 80 / 6000);
                    if (!best) lz = 0;   /* no tunnel frame left (the dive's last pictures): the message came back for a picture, full and off to one side */
                    if (!ww3d_flat && lz) font_letters(t, 0, tt.s, len, x0, tt.y - tt.ch / 10 + li * ((M->frame_pc == 0xF192 ? 1778 : 2032) - 1800),   /* 1800 from line to line in both versions */ adv, lcw, tt.ch * 4 / 5, d, lz);   /* a fifth less tall */
                }
                (void)lb;
            } else if (mk == K_MSG && !ww3d_flat && c == COL_MSG && death_msg(f->tx[ti].s, f->tx[ti].n)) {
                /* the messages shown over the explosion, the bubbles and the
                   sea, all blue: GAME OVER red, NEXT PLAYER READY green and red
                   by rows, after the dashboard */
                const uint8_t lg[3] = { 0, 16, 0 }, lr[3] = { 0, 0, 16 };
                if (death_msg(f->tx[ti].s, f->tx[ti].n) == 2) dl_text(t, lr, tt.s, tt.n, tt.x, tt.y, tt.cw, tt.ch, tt.fill, tt.rows, d, 127);
                else {                                  /* NEXT PLAYER READY: one row of dots in two green, the others red (the cheapest: red alone, green alone or red with green were reported more often) */
                    /* green, one row of dots in two only: with the red rows the
                       left eye's narrow red sector put them off nearly every
                       turn (the eyes saw different words); all of it green, or
                       blue, pushed out the dashboard or the explosion */
                    (void)lr;
                    ww3d_text_rowsel = 1; dl_text(t, lg, tt.s, tt.n, tt.x, tt.y, tt.cw, tt.ch, tt.fill, tt.rows, d, 127);
                    ww3d_text_rowsel = 0;
                }
            } else {
                /* RED ALERT, BATTLE MODE in red: one row of dots in two (whole,
                   they missed the narrow red sector by a few dozen us) */
                if (mk == K_MSG && !ww3d_flat && (c == COL_ALERT || c == COL_DOCK)) {
                    /* RED ALERT, BATTLE MODE, DOCKING (MODE): in strokes, as the
                       launch message (in dots they were put off in the narrow
                       red sector), a little smaller, centred on the sonar
                       (they stood out of it) */
                    int dx0 = 1 << 30, dx1 = -(1 << 30);
                    for (int q = 0; q < f->n; q++) if (dial_isdot(&f->s[q])) { dx0 = imin(dx0, f->s[q].x0); dx1 = imax(dx1, f->s[q].x0); }
                    int len = (int)strlen(tt.s); if (len > tt.n) len = tt.n;
                    while (len > 0 && tt.s[len - 1] == ' ') len--;
                    int st = 0; while (st < len && tt.s[st] == ' ') st++;
                    if (c == COL_DOCK && ramp_out(f)) {        /* once the ramp is out: DOCKING alone */
                        for (int q = st; q < len; q++) if (tt.s[q] == ' ') { len = q; break; }
                    }
                    int lcw = tt.cw * 3 / 4, adv = lcw * 11 / 12, lch = tt.ch * 3 / 4;
                    int w = (len - st) * adv - adv / 5;
                    int x0 = dx0 < dx1 ? (dx0 + dx1) / 2 - w / 2 : tt.x + st * tt.cw;
                    for (int ch = 0; ch < 3 && pend_n < 8; ch++) {
                        if (c == COL_ALERT ? ch != 2 : ch == 2) continue;
                        pend_t *pp = &pend[pend_n++];
                        int nn = imin(23, len - st); memcpy(pp->s, tt.s + st, (size_t)nn); pp->s[nn] = 0; pp->n = nn;
                        pp->ch = ch; pp->x = x0; pp->y = tt.y - tt.ch / 8; pp->adv = adv; pp->cw = lcw * 5 / 6; pp->hh = lch; pp->d = d;
                    }
                    ww3d_text_prio = 0;
                    continue;
                }
                dl_text(t, lev, tt.s, tt.n, tt.x, tt.y, tt.cw, tt.ch, tt.fill, tt.rows, d, 127);   /* full brightness (the cartridge prints some dim) */
                ww3d_text_rowsel = 0;
            }
            ww3d_text_prio = 0;
            continue;
        }
        tt.prio = 1;
        col_t tc = text_colour(st);
        if (st == M->page_site && tt.n && tt.s[0] >= '0' && tt.s[0] <= '9') tc = C_GREEN;
        emit_text(t, ww3d_flat ? C_GREEN : tc, &tt);
    }
    /* the frame of each object (one drawing call) on the screen, and of each
       chain (lines that follow on), for the depth by size */
    static int16_t ox0[MAXOBJ], ox1[MAXOBJ], oy0[MAXOBJ], oy1[MAXOBJ]; static uint16_t ostamp[MAXOBJ];
    static uint16_t chain[MAXSEG]; static int16_t csz[MAXSEG];
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i]; int o = c->obj & (MAXOBJ - 1);
        int xa = c->x0 < c->x1 ? c->x0 : c->x1, xb = c->x0 ^ c->x1 ^ xa;
        int ya = c->y0 < c->y1 ? c->y0 : c->y1, yb = c->y0 ^ c->y1 ^ ya;
        if (ostamp[o] != tstamp) { ostamp[o] = tstamp; ox0[o] = (int16_t)xa; ox1[o] = (int16_t)xb; oy0[o] = (int16_t)ya; oy1[o] = (int16_t)yb; }
        else { if (xa < ox0[o]) ox0[o] = (int16_t)xa; if (xb > ox1[o]) ox1[o] = (int16_t)xb; if (ya < oy0[o]) oy0[o] = (int16_t)ya; if (yb > oy1[o]) oy1[o] = (int16_t)yb; }
    }
    /* the targets (not exploding): an explosion takes the depth of the one
       it is on (a hit drew at the torpedo's own distance, a little off the
       boat it hit) */
    static int16_t tg_x[64], tg_y[64], tg_k[64]; int tg_n = 0; static uint16_t tg_seen[MAXOBJ];
    for (int i = 0; i < f->n && tg_n < 64; i++) {
        const cseg_t *c = &f->s[i]; int o = c->obj & (MAXOBJ - 1);
        if (c->k != K_OBJ || (c->type & 7) == 0 || tg_seen[o] == tstamp) continue;   /* (a boat exploding too: the torpedo's burst goes with it) */
        tg_seen[o] = tstamp;
        tg_x[tg_n] = (int16_t)((ox0[o] + ox1[o]) / 2); tg_y[tg_n] = (int16_t)((oy0[o] + oy1[o]) / 2); tg_k[tg_n] = c->key; tg_n++;
    }
    /* chains: a line starting where the one before ended, same object */
    {
        int start = 0;
        for (int i = 0; i <= f->n; i++) {
            int brk = i == f->n || (i > 0 && (f->s[i].obj != f->s[i - 1].obj || abs(f->s[i].x0 - f->s[i - 1].x1) > 60 || abs(f->s[i].y0 - f->s[i - 1].y1) > 60));
            if (i > 0 && brk) {
                int xa = 1 << 30, xb = -(1 << 30), ya = 1 << 30, yb = -(1 << 30);
                for (int j = start; j < i; j++) {
                    const cseg_t *c = &f->s[j];
                    xa = imin(xa, imin(c->x0, c->x1)); xb = imax(xb, imax(c->x0, c->x1));
                    ya = imin(ya, imin(c->y0, c->y1)); yb = imax(yb, imax(c->y0, c->y1));
                }
                int sz = (xb - xa) > (yb - ya) ? xb - xa : yb - ya; if (sz > 32000) sz = 32000;
                for (int j = start; j < i; j++) { chain[j] = (uint16_t)start; csz[j] = (int16_t)sz; }
                start = i;
            }
        }
    }
    int dial_done = 0;
    /* the vehicle leaving the base: its size on the screen (both halves) */
    /* the rescue base: its platform (rings, spokes) on one plane, placed by
       its size; the ramp runs from the dashboard's plane down to it; the
       vehicle takes the depth of its front along the ramp */
    int is_a1 = M->frame_pc == 0xF192, bx0 = 1 << 30, bx1 = -(1 << 30), by0 = 1 << 30, by1 = -(1 << 30), ry0 = 1 << 30;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i]; int dt;
        if (c->k != K_BASE && !(c->k == K_OTHER && c->pad)) continue;
        if (is_ramp(c->site, is_a1, &dt)) { ry0 = imin(ry0, imin(c->y0, c->y1)); continue; }
        if (c->k != K_BASE || c->pad) continue;
        bx0 = imin(bx0, imin(c->x0, c->x1)); bx1 = imax(bx1, imax(c->x0, c->x1));
        by0 = imin(by0, imin(c->y0, c->y1)); by1 = imax(by1, imax(c->y0, c->y1));
    }
    int base_on = bx1 > bx0, base_yc = base_on ? (by0 + by1) / 2 : 0;
    int base_d = base_on ? depth_by_size(bx1 - bx0, ww_depth_far, D_BASE_NEAR, 24000) : 0;
    int ramp_y = ry0 < (1 << 30) ? ry0 : RAMP_FOOT_Y;
    int veh_y0 = 1 << 30, vbx0 = 1 << 30, vbx1 = -(1 << 30), vby1 = -(1 << 30);   /* the leaving vehicle (the piece at rest left out): its box, its front its lowest point */
    for (int i = 0; i < f->n; i++)
        if (f->s[i].pad == 1 && !in_hub(&f->s[i], (bx0 + bx1) / 2, base_yc)) {
            const cseg_t *v = &f->s[i];
            veh_y0 = imin(veh_y0, imin(v->y0, v->y1)); vby1 = imax(vby1, imax(v->y0, v->y1));
            vbx0 = imin(vbx0, imin(v->x0, v->x1)); vbx1 = imax(vbx1, imax(v->x0, v->x1));
        }
    if (veh_y0 == (1 << 30)) veh_y0 = base_yc;
    int vx0 = 1 << 30, vx1 = -(1 << 30), vy0 = 1 << 30, vy1 = -(1 << 30), veh_sz = 0;
    for (int i = 0; i < f->n; i++)
        if (f->s[i].pad == 1) {
            vx0 = imin(vx0, imin(f->s[i].x0, f->s[i].x1)); vx1 = imax(vx1, imax(f->s[i].x0, f->s[i].x1));
            vy0 = imin(vy0, imin(f->s[i].y0, f->s[i].y1)); vy1 = imax(vy1, imax(f->s[i].y0, f->s[i].y1));
        }
    if (vx1 >= vx0) veh_sz = imax(vx1 - vx0, vy1 - vy0);
    /* the left gauge's frame (its box, left of the centre) */
    int gl_x0 = 1 << 30, gl_x1 = -(1 << 30);
    for (int i = 0; i < f->n; i++)
        if (f->s[i].k == K_GAUGE && f->s[i].x0 < 0 && f->s[i].x1 < 0) { gl_x0 = imin(gl_x0, imin(f->s[i].x0, f->s[i].x1)); gl_x1 = imax(gl_x1, imax(f->s[i].x0, f->s[i].x1)); }
    /* the tunnel: with six frames on the screen, the biggest (the one about
       to leave by the edges) is left out, for the wheel's time */
    int tun_n = 0, tun_big = -1, tun_bsz = -1, tun_big2 = -1, tun_bsz2 = -1;
    for (int i = 0; i < f->n; i++)
        if (f->s[i].k == K_TUNNEL && chain[i] == i) {
            int nz = 0;                                 /* a frame, not one of its corner dots */
            for (int j = i; j < f->n && chain[j] == i; j++) if (abs(f->s[j].x1 - f->s[j].x0) + abs(f->s[j].y1 - f->s[j].y0) >= 16) { nz = 1; break; }
            if (!nz) continue;
            tun_n++;
            if (csz[i] > tun_bsz) { tun_bsz2 = tun_bsz; tun_big2 = tun_big; tun_bsz = csz[i]; tun_big = i; }
            else if (csz[i] > tun_bsz2) { tun_bsz2 = csz[i]; tun_big2 = i; }
        }
    /* and with seven (the six of the tunnel and the frame around the
       message), the second biggest too */
    if (tun_n < 7) tun_big2 = -1;
    if (tun_n < 6) tun_big = -1;
    /* during the launch message (all blue), the tunnel's frames by turns
       cyan and green alone: the blue sector's time goes to the message's
       lines */
    int launch_on = 0;
    if (!ww3d_flat) for (int i = 0; i < f->ntx; i++) if (is_launch(f->tx[i].u)) { launch_on = 1; break; }
    {   static long last_fr = -1; int has_t = 0;
        if (fr_no != last_fr) { for (int q = 0; q < f->n; q++) if (f->s[q].k == K_TUNNEL) { has_t = 1; break; } since_tunnel = has_t ? 0 : (since_tunnel < 1000 ? since_tunnel + 1 : 1000); last_fr = fr_no; }
    }
    int tun_rank = 0, tun_last = -1, tun_top = 0, xchain = 0, schain = 0, kchain = 0, mrank = 0, ramp_dot = 0, dim_dot = 0;
    /* two passes: the dashboard first (drawn first in its sector, every
       turn, whatever the rest needs: on a screen too heavy for the wheel's
       time, only the tunnel or the sea lose lines), then the rest */
    for (int pass = 0; pass < 2; pass++) {
    if (pass == 1) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (is_dash(c->k) != (pass == 0)) continue;
        if (txt_stamp[c->obj & 511] == tstamp && (c->k == K_OTHER || c->k == K_MSG || c->k == K_SCORE)) continue;   /* drawn as text */
        if (c->k == K_TEXT || c->k == K_SCORE2) continue;   /* (two players: the other one's score is never drawn with the current one's) */
        /* the dot the console's shape routine puts on each corner (a line of
           no length where a line ends or starts): two thirds of the
           dashboard's digits (36 lines a counter, 12 of them strokes) and
           many of the objects' lines, all in the busy red sector. Dropped
           (the strokes meet there anyway); real dots (sonar, small bubbles,
           texts) stand alone and stay */
        if (c->x0 == c->x1 && c->y0 == c->y1 && c->k != K_SONAR && c->k != K_BUBBLE && c->k != K_MSG && c->k != K_SCORE && c->k != K_HULL &&
            ((i > 0 && f->s[i - 1].x1 == c->x0 && f->s[i - 1].y1 == c->y0) || (i + 1 < f->n && f->s[i + 1].x0 == c->x0 && f->s[i + 1].y0 == c->y0))) continue;
        int o = c->obj & (MAXOBJ - 1);
        int osz = ox1[o] - ox0[o] > oy1[o] - oy0[o] ? ox1[o] - ox0[o] : oy1[o] - oy0[o];
        int len = abs(c->x1 - c->x0) + abs(c->y1 - c->y0);
        int d0, d1; col_t col;
        switch (c->k) {
        case K_TUNNEL:                                 /* each frame of the tunnel at the depth of its size */
            if (len < 16) continue;                    /* the dots it draws on its corners (about 80 of its 126 lines, twice each): lost under the lines' ends */
            if ((tun_big >= 0 && chain[i] == (uint16_t)tun_big) || (tun_big2 >= 0 && chain[i] == (uint16_t)tun_big2)) continue;   /* the biggest frames */
            if (chain[i] != tun_last) {
                tun_last = chain[i]; tun_rank++;
                tun_top = -(1 << 30);                    /* the top of this frame */
                for (int j = chain[i]; j < f->n && chain[j] == chain[i]; j++) tun_top = imax(tun_top, imax(f->s[j].y0, f->s[j].y1));
            }
            /* the side walls and the ceiling, one frame green, the next blue;
               the floor (the lower lines) dark orange */
            if (abs(c->x1 - c->x0) * 2 < abs(c->y1 - c->y0) || (abs(c->y1 - c->y0) * 4 < abs(c->x1 - c->x0) && imin(c->y0, c->y1) > tun_top - 300))
                col = (tun_rank & 1) ? C_GREEN : C_BLUE;
            else {
                col = C_DKORANGE;
                /* the far frames' floors left out (tiny; with the lives, the
                   dial and the digits the left eye's narrow red sector could
                   not hold them all: some went missing every turn) */
                if (csz[i] < TUN_FLOOR_MIN) continue;
            }
            (void)launch_on;
            d0 = d1 = depth_by_size(csz[i], ww_depth_far, D_TUNNEL_NEAR, 30000); break;
        case K_HULL:                                   /* the dotted hexagon is the dial */
            if (len < 300 && abs(c->x0) < 7000 && c->y0 < -4000) {
                /* the dial's dots (about 90, each a whole positioning, in green
                   and in red): drawn as the sides of their hexagon, once */
                if (!dial_done) { dial_done = 1; draw_dial(f, t, c->z); }
                continue;
            } else col = COL_HULL;
            d0 = d1 = D_DASH; break;
        case K_NEEDLE: col = COL_NEEDLE; d0 = d1 = D_DASH + DIAL_BACK; break;   /* (DIAL_BACK: 0, on the dashboard's plane) */
        case K_GAUGE:  col = COL_HULL;   d0 = d1 = D_DASH; break;
        /* the dashboard: the left counter is the
           torpedoes left, the right one the damage; the left gauge's arrow
           the oxygen (its place in the bar: 100 % at the right end, 0 at
           the left), the right gauge's arrow the speed */
        case K_DIG_L: col = torp_colour(bcd(f->dmg)); d0 = d1 = D_DASH; break;
        case K_DIG_R: col = dmg_colour(bcd(f->oxy)); d0 = d1 = D_DASH; break;
        case K_TRI_L: {
            int pct = 50;
            if (gl_x1 > gl_x0) { pct = ((ox0[o] + ox1[o]) / 2 - gl_x0) * 100 / (gl_x1 - gl_x0); pct = imax(0, imin(100, pct)); }
            col = oxy_colour(pct); d0 = d1 = D_DASH; break; }
        case K_TRI_R: col = speed_colour(f->spd); d0 = d1 = D_DASH; break;
        case K_ARROW:  col = COL_ARROW;  d0 = d1 = D_DASH; break;
        case K_LIVES:  col = COL_LIVES;  d0 = d1 = D_DASH; break;
        case K_SCORE:  col = COL_SCORE;  d0 = d1 = D_DASH; break;
        case K_MSG:    col = c->idx; d0 = d1 = 0;
            /* a message's dots not read as text, about the dive (the launch
               message half printed as the tunnel opens): a flash of dots at
               the far end of the tunnel, an artefact. Left out then */
            if (since_tunnel < 40) continue;
            break;
        case K_SEA:
            col = COL_SEA; d0 = d1 = D_SEA;
            if (ww3d_scene() & 4) {                    /* the water rising as the submarine goes down */
                if (chain[i] == i) schain++;
                if (schain & 1) continue;              /* one chain in two (the burst's time) ... */
                d0 = d1 = D_DASH;                      /* ... and up to the dashboard's plane */
            }
            break;
        case K_BUBBLE:
            col = COL_BUBBLE; d0 = d1 = depth_by_size(csz[i], ww_depth_far, D_BUBBLE_NEAR, BUBBLE_BIG);
            {   /* bubbles of one size at several depths (each its own, by its
                   slot in the game's list), all coming to the window as they
                   grow */
                int h = ((c->key / 3) * 5 + 3) % 7 - 3;                 /* -3..3 */
                int span = ww_depth_far - D_BUBBLE_NEAR;
                int off = h * 550 * (d0 - D_BUBBLE_NEAR) / (span > 0 ? span : 1);
                d0 = d1 = imax(D_BUBBLE_NEAR, imin(ww_depth_far, d0 + off));
            }
            if (csz[i] < BUBBLE_HALF && csz[i] >= BUBBLE_DOT) {
                /* a middle-sized bubble: its circle with half the sides (one
                   vertex in two), the same ring at that size */
                if (chain[i] != i) continue;
                int j = i, k = 0, px = c->x0, py = c->y0;
                int dd = d0;
                if (ww3d_flat) { col = C_GREEN; dd = 0; } else dd = (dd + ww3d_conv * CONV_STEP) * ww3d_relief / 8;
                for (j = i; j < f->n && chain[j] == chain[i]; j++, k++) {
                    if (k & 1) { emit(t, col, px, py, f->s[j].x1, f->s[j].y1, dd, dd, c->z); px = f->s[j].x1; py = f->s[j].y1; }
                }
                if (k & 1) emit(t, col, px, py, f->s[j - 1].x1, f->s[j - 1].y1, dd, dd, c->z);
                continue;
            }
            if (csz[i] < BUBBLE_DOT) {
                /* a small bubble: one dot where its circle is (the same thing
                   at that size, one line instead of six to eight) */
                if (chain[i] != i) continue;
                int cx = c->x0, cy = c->y0;
                for (int j = i; j < f->n && chain[j] == chain[i]; j++) { if (f->s[j].x0 < cx) cx = f->s[j].x0; if (f->s[j].y0 < cy) cy = f->s[j].y0; }
                cx += csz[i] / 2; cy += csz[i] / 2;
                if (ww3d_flat) { col = C_GREEN; d0 = 0; } else d0 = (d0 + ww3d_conv * CONV_STEP) * ww3d_relief / 8;
                emit(t, col, cx, cy, cx, cy, d0, d0, c->z);
                continue;
            }
            break;
        case K_EXPLO: {
            /* its lines thrown at the player: each from the back at the
               centre of the explosion to out of the screen at its far end */
            col = COL_EXPLO;
            if (chain[i] == i) xchain++;
            /* one chain of lines in two (48 long lines out of the screen, with
               the sea's 50, did not fit in the blue sector: 16 lines cut every
               turn of the burst). Whole chains: a line left out of a chain
               broke it, each line then starting from the centre, worse */
            if (xchain & 1) continue;
            int cx = (ox0[o] + ox1[o]) / 2, cy = (oy0[o] + oy1[o]) / 2, R = osz / 2 > 1 ? osz / 2 : 1;
            float r0 = sqrtf((float)(c->x0 - cx) * (c->x0 - cx) + (float)(c->y0 - cy) * (c->y0 - cy)) / (float)R;
            float r1 = sqrtf((float)(c->x1 - cx) * (c->x1 - cx) + (float)(c->y1 - cy) * (c->y1 - cy)) / (float)R;
            r0 = r0 > 1 ? 1 : r0; r1 = r1 > 1 ? 1 : r1;
            /* (the lines come out sooner: most of each burst near the player) */
            {   /* every other ray stops short, halfway out: shorter, cheaper to
                   draw, and the burst gains a second layer */
                float nearz = (float)(((xchain >> 1) & 1) ? D_EXPLO_SHORT : D_EXPLO_NEAR);
                d0 = (int)((float)D_EXPLO_FAR + (nearz - (float)D_EXPLO_FAR) * powf(r0, 0.6f));
                d1 = (int)((float)D_EXPLO_FAR + (nearz - (float)D_EXPLO_FAR) * powf(r1, 0.6f));
            }
            break; }
        case K_MAEL: {
            /* the maelstrom: rings of 4 dots turning (Dot_List at $072A, one
               ring per pass). Each dot its own depth, spread evenly over the
               whole relief (by its rank, the golden ratio: no two alike, none
               bunched), the same from picture to picture: turning, they fill
               a volume */
            col = COL_MAEL;
            float fq = (float)(mrank++) * 0.6180339f; fq -= (float)(int)fq;
            d0 = d1 = ww_depth_far + (int)((float)(D_OBJ_CLOSE - ww_depth_far) * fq);
            break; }
        case K_SHARDS: col = COL_ICE; d0 = d1 = D_WINDOW;
            /* (the ice burst on the window, white: in all three colours, with
               the explosion, the sea, the lives and NEXT PLAYER READY, it
               overflowed every sector: one chain of cracks in two) */
            if (chain[i] == i) kchain++;
            if ((ww3d_scene() & 6) && (kchain & 1)) continue;
            break;
        case K_SONAR:  col = COL_SONAR; d0 = d1 = D_DASH;                      /* on the sonar's plane: the dashboard's */
            /* by what it stands for: your torpedoes
               magenta, the enemies' brown, mines red, enemies green, ice white,
               the rest yellow */
            if (c->type & 8) { static const col_t SC[8] = { C_MAGENTA, C_BROWN, C_RED, C_GREEN, COL_ICE, COL_SONAR, COL_SONAR, COL_SONAR }; col = SC[c->type & 7]; }
            break;
        case K_BASE: {                                 /* the rescue base */
            int dt = 0;
            col = COL_BASE; d0 = d1 = base_on ? base_d : D_DASH;
            if (is_ramp(c->site, is_a1, &dt)) {        /* the ramp, yellow, from the base's plane down to the dashboard's */
                if (dt && (++ramp_dot & 1)) continue;  /* its dotted middle: one dot in two ... */
                if (dt && vbx1 >= vbx0 && c->x0 >= vbx0 - RAMP_DOT_CLEAR && c->x0 <= vbx1 + RAMP_DOT_CLEAR &&
                    c->y0 >= veh_y0 - RAMP_DOT_CLEAR && c->y0 <= vby1 + RAMP_DOT_CLEAR) continue;   /* ... none under the vehicle going over them */
                if (dt) dim_dot = 1;
                col = dt ? COL_RAMP_MID : COL_RAMP;
                d0 = ramp_depth(c->y0, base_yc, ramp_y, base_d); d1 = ramp_depth(c->y1, base_yc, ramp_y, base_d);
            } else if (c->pad == 1) {                  /* the vehicle: on the base, then down the ramp to the dashboard (by its front, its lowest point: it reaches the dashboard) */
                col = COL_VEHICLE;
                /* the piece in the middle of the base (the same drawing, at rest
                   there, small): yellow; the one leaving
                   it, magenta */
                if (base_on && in_hub(c, (bx0 + bx1) / 2, base_yc)) { col = COL_HUB; d0 = d1 = base_d; break; }
                if (base_on) { d0 = d1 = ramp_depth(veh_y0, base_yc, ramp_y, base_d); break; }
                d0 = d1 = depth_by_size(veh_sz, ww_depth_far, D_DASH, ww_depth_conv_h);
            }
            break; }
        case K_OBJ:
            if (f->sonar && len < 64) { col = COL_SONAR; d0 = d1 = D_DASH; break; } /* the sonar's dots */
            col = OBJ_COL[c->type & 7];
            if ((c->type & 7) == 2 && abs(c->y1 - c->y0) > 2 * abs(c->x1 - c->x0) && len > 1200) col = COL_CABLE;   /* a mine's cable */
            /* exploding: in its own colour */
            /* at its real distance from the submarine (the game's x and z):
               a torpedo reaching its target is at the target's depth (by
               their sizes on the screen, a small torpedo stood behind the
               bigger boat it hit, and seemed to go through it) */
            {   /* straight with the distance (by its square root, the mines and
                   the boats, mostly 20 to 100 away, all stood near the window,
                   on one plane) */
                int key = c->key;
                if (c->idx) {                          /* exploding: at the nearest target's depth, if one is close on the screen */
                    int cx = (ox0[o] + ox1[o]) / 2, cy = (oy0[o] + oy1[o]) / 2, bd = 6000;
                    for (int q = 0; q < tg_n; q++) { int dd = abs(tg_x[q] - cx) + abs(tg_y[q] - cy); if (dd < bd) { bd = dd; key = tg_k[q]; } }
                }
                int dk = imin(OBJ_DIST_FAR, imax(0, key));
                /* (between the two: by the square root all stood at the window,
                   straight the water felt flatter; and the nearest come
                   further out) */
                float kq = powf((float)(OBJ_DIST_FAR - dk) / (float)OBJ_DIST_FAR, 0.7f);
                d0 = d1 = ww_depth_far + (int)((float)(D_OBJ_CLOSE - ww_depth_far) * kq);
            }
            break;
        default: {
            /* a drawing of the game not identified, on the dashboard's plane:
               a small one in the middle of the screen is the central aiming
               cross (yellow), the others the approach cross of the rescue
               base (cyan) */
            int cx = (ox0[o] + ox1[o]) / 2, cy = (oy0[o] + oy1[o]) / 2;
            /* the approach square cyan, the cross in its middle yellow, and
               the aiming cross yellow, whatever their zoom: a line through
               the middle of its drawing is a cross's, one along its edge the
               square's */
            {
                float ax = (float)(c->x0 - cx), ay = (float)(c->y0 - cy), bx = (float)(c->x1 - cx), by = (float)(c->y1 - cy);
                float vx = bx - ax, vy = by - ay, L2 = vx * vx + vy * vy, tq = L2 > 0 ? -(ax * vx + ay * vy) / L2 : 0;
                tq = tq < 0 ? 0 : (tq > 1 ? 1 : tq);
                float px = ax + vx * tq, py = ay + vy * tq;   /* the line's point nearest the middle */
                int R = osz / 2 > 1 ? osz / 2 : 1;
                col = (px * px + py * py < (float)R * R / 9.0f) ? COL_SIGHT : COL_BASE;
            }
            d0 = d1 = D_DASH;
            if (c->pad == 1) {                         /* the vehicle, drawn by the base after the ramp (and the piece at rest, yellow) */
                col = COL_VEHICLE; d0 = d1 = base_on ? ramp_depth(veh_y0, base_yc, ramp_y, base_d) : depth_by_size(veh_sz, ww_depth_far, D_DASH, ww_depth_conv_h);
                if (base_on && in_hub(c, (bx0 + bx1) / 2, base_yc)) { col = COL_HUB; d0 = d1 = base_d; }
            }
            break; }
        }
        if (c->pad == 2 && !(c->k == K_OBJ && c->idx && (c->type & 7) != 4)) col = COL_ICE;   /* every ice block white (not the pieces of another exploding object) */
        if (c->pad == 1 && col != COL_HUB) col = COL_VEHICLE;     /* the vehicle leaving the base (not the piece at rest: yellow) */
        int zz = c->z;
        if (dim_dot) { zz = zz * RAMP_DOT_Z / 127; dim_dot = 0; }   /* the ramp's dotted middle, dimmer */
        if (c->k == K_OBJ && (c->type & 7) == 3) zz = imin(127, (zz * 3 / 2 + 20) * 7 / 10);   /* the enemy boats: brighter than drawn, less than full */
        if (c->k == K_OBJ && ((c->type & 7) == 4 || c->pad == 2)) {                         /* ice: up to 40 % brighter as it nears the submarine */
            int dk = imin(OBJ_DIST_FAR, imax(0, c->key));
            zz = imin(127, zz * (100 + 40 * (OBJ_DIST_FAR - dk) / OBJ_DIST_FAR) / 100);
        }
        if (c->k == K_TUNNEL) zz = imin(127, zz * 3 / 2 + 20);                     /* the launch tunnel, brighter */
        if (c->k == K_LIVES) zz = 127;                                             /* the lives' small submarines: dim, only their ends showed */
        if (c->k == K_GAUGE) zz = zz * 2 / 3;                                      /* the gauges dimmer ... */
        if (c->k == K_TRI_L || c->k == K_TRI_R) zz = 127;                          /* ... their arrows at full brightness */
        if (ww3d_flat) { col = C_GREEN; d0 = d1 = 0; }       /* no wheel: one colour, no relief */
        else {
            int cv = ww3d_conv * CONV_STEP;
            d0 = (d0 + cv) * ww3d_relief / 8; d1 = (d1 + cv) * ww3d_relief / 8;
            d0 = imax(-ww_depth_max, imin(ww_depth_max, d0));
            d1 = imax(-ww_depth_max, imin(ww_depth_max, d1));
        }
        /* the right gauge and its arrow a little to the right, clear of the
           sonar's side */
        int sx = ((c->k == K_GAUGE && c->x0 > 0 && c->x1 > 0) || c->k == K_TRI_R) ? GAUGE_R_SHIFT : 0;
        emit(t, col, c->x0 + sx, c->y0, c->x1 + sx, c->y1, d0, d1, zz);
    }
    }
    /* RED ALERT, BATTLE MODE, DOCKING: after everything else in their
       sectors (first thing in the narrow red sector, its filter still partly
       before the other eye: the red letters were seen white by turns) */
    for (int q = 0; q < pend_n; q++)
        font_letters(t, pend[q].ch, pend[q].s, pend[q].n, pend[q].x, pend[q].y, pend[q].adv, pend[q].cw, pend[q].hh, pend[q].d, 127);
    pend_n = 0;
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
    const col_t c3[3] = { COL_TUNNEL, COL_HULL, COL_NEEDLE };  /* the tunnel, the submarine, the needles */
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
    /* and seen again every 8 KB, as on the console: an 8 KB cartridge does
       not decode the upper address lines, $2000-$7FFF read the same bytes
       as $0000-$1FFF. Polar Rescue reads one of its object lists past its
       end ($2047, the bytes of $0047): with zeros there instead, an object
       stood at (0, 0, 0), on the submarine as it left the tunnel, and its
       damage went to 99 at once */
    for (unsigned k = PP_ROM_LEN; k + PP_ROM_LEN <= sizeof cart; k += PP_ROM_LEN) memcpy(cart + k, game, PP_ROM_LEN);
    memcpy(rom, bios, 8192);
    /* the title, from the cartridge's header (its first title line) */
    { int n = 0; while (n < (int)sizeof ww3d_title - 1 && !(game[0x11 + n] & 0x80)) { ww3d_title[n] = (char)game[0x11 + n]; n++; } ww3d_title[n] = 0; }
    ww3d_title_w = game[0x0E];      /* the width of its letters */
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
    memset(mark_of, 0, sizeof mark_of);
    for (int i = 0; i < N_MARK && M->mk[i].pc; i++) mark_of[M->mk[i].pc] = M->mk[i].k;
    mk_n = 0;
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

/* hosts: what the last picture holds (1 tunnel, 2 message, 4 explosion,
   8 sonar on, 16 bubbles, 32 objects of the sea, 64 the base) */
int ww3d_scene(void)
{
    if (fr_show < 0) return 0;
    const cframe_t *f = &fr[fr_show]; int m = f->sonar ? 8 : 0;
    for (int i = 0; i < f->n; i++) switch (f->s[i].k) {
        case K_TUNNEL: m |= 1; break; case K_MSG: m |= 2; break; case K_EXPLO: m |= 4; break;
        case K_BUBBLE: m |= 16; break; case K_OBJ: m |= 32; break; case K_BASE: m |= 64; break; }
    return m;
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
    /* (no size limit any more: the look-up tables make it cheap; at the
       launch the green and blue lists passed 400 and kept every double
       dot of the tunnel) */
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
