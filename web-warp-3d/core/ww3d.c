/* WEB WARS 3D/WEB WARP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * WEB WARS 3D/WEB WARP 3D - core: emulation glue, capture, classification, depth,
 * colour schemes and the 6-sector stereo renderer. See ww3d.h.
 * GPLv3.
 */
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "ww3d.h"
#include "vxm_vecx.h"
#ifdef WW_DEALDBG
#include <time.h>
#endif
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
#define C_WHITE  RGB(3, 3, 3)

int ww3d_relief = 8;        /* 0..10, from the menu; 8 by default */
int ww3d_conv = 0;          /* -5..+5, from the menu (as STAR SHIP 3D): the whole game moved back (+) or forward (-), CONV_STEP a step */
#define CONV_STEP 300
int ww3d_flat = 0;          /* no wheel: plain 2D game, green */
int ww3d_colours = 1;       /* the colour combination 1..6, chosen in the menu */
int ww3d_unlocked = 0;
int ww3d_save_req = 0;      /* the platform writes the settings now (set once, the platform clears it) */      /* the choice is open: 20 creatures delivered in one game (kept in ww3d.ini) */
int ww3d_last_counts[PH_N];
uint32_t ww3d_frames;
static int stage = 0;       /* 0 console start + title, 1 presentation, 2 game */
static int title_go = 0;    /* the console's title page (WEB WARP / (c) GCE 1983) is up */
static int finale = 0;      /* the presentation again, as the end screen */

extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
extern unsigned e6809_get_x(void);
extern unsigned e6809_get_u(void);

/* the depths 1.5 times those of the first versions (+700 / -1800), whose
   web came out far less than the menu (-5200), with relief 8 by default
   (the author's choice) */
int ww_depth_far    = 1050;   /* behind the screen at the vanishing point */
int ww_depth_conv_r = 5200;   /* this radius lies on the screen plane */
int ww_depth_max    = 3300;   /* nearest objects: crossed disparity limit (as Hyperchase, Pole Position) */
int ww_depth_conv_s = 350;    /* web scale (per mille of the rim) on the screen plane */
int ww_depth_hawk_s = 1080;   /* the hawk stands just in front of the rim */
int ww_depth_relief = 600;    /* per mille: relief inside an object lying on the web */

/* ===================================================================== */
/*  object categories                                                    */
/* ===================================================================== */
enum { K_WEB, K_HAWK, K_HSHOT, K_HEXPL, K_ENEMY, K_ESHOT, K_TROPHY, K_DOOR,
       K_TEXT, K_ROOMOBJ, K_RAINBOW, K_OTHER, K_N };

/* drawing call sites of the original program (cartridge addresses of the
   instruction that drew, or of the JSR into the BIOS that drew), found by
   tracing the untouched ROM in the emulator (see docs/ROM-MAP.md) */
typedef struct { uint16_t lo, hi; uint8_t k; } site_t;
static const site_t SITES[] = {
    { 0x0670, 0x0690, K_WEB     },   /* web rings      (Draw_VLp @0681, lists $CABC..)  */
    { 0x0900, 0x0960, K_WEB     },   /* web spokes     (the game's own VIA code)        */
    { 0x0480, 0x0490, K_HAWK    },   /* the Hawk King, object $C9DE (@0489/048C)       */
    { 0x0490, 0x04B0, K_HAWK    },   /* the hawk blown up by the dragon's fireball ($C830,
                                        set at $1065; Draw_VL_mode @04AD, $1CAE): an
                                        explosion has the colour of what explodes       */
    { 0x04B0, 0x04C6, K_HAWK    },   /* the hawk's body (Draw_VLp @04C2, list $CB44)    */
    { 0x04C6, 0x051C, K_HAWK    },   /* its capture rod, $C833 = button 3 (Draw_Line_d @0516) */
    { 0x0620, 0x0628, K_HSHOT   },   /* the hawk's drone blaster shots (@0624)          */
    { 0x07A0, 0x07B0, K_ENEMY   },   /* web objects: position trail (@07A6/07A9)        */
    { 0x07D0, 0x07E2, K_HEXPL   },   /* explosions of web objects (Dot_List @07DF)      */
    { 0x07E2, 0x07E8, K_ENEMY   },   /* drones / creatures (Draw_VLp @07E4), by list    */
    { 0x0870, 0x088A, K_DOOR    },   /* the portal to the trophy room, $CB22 (@087E-0887) */
    { 0x0550, 0x0566, K_ESHOT   },   /* cosmic dragon's fireball, $C8CD (@0557-0563)    */
    { 0x0580, 0x0590, K_ENEMY   },   /* cosmic dragon's wings, $C9CD (@058A)            */
    { 0x05A0, 0x05B0, K_ENEMY   },   /* cosmic dragon's body  (@05AA)                   */
    { 0x09C0, 0x09D3, K_RAINBOW },   /* arrival animation before the room (@09D0)       */
    { 0x09F0, 0x09FE, K_ROOMOBJ },   /* exhibits of the trophy room (@09FB)             */
    { 0x088A, 0x08D0, K_TEXT    },   /* score, speed, ships (Print_Str @0893/08C6/08CC) */
    { 0x0A00, 0x0A36, K_TEXT    },   /* "TROPHY ROOM" title                             */
    { 0x0393, 0x03B7, K_TEXT    },   /* "PLAYER 1/2", "END" (Print_Str_hwyx @03A7/03B4) */
    { 0x0180, 0x0190, K_TEXT    },   /* game select screen (Select_Game @0189)          */
    { 0x0020, 0x0040, K_TEXT    },   /* credits (Print_List @002F)                      */
};

/* ===================================================================== */
/*  colour schemes: (web, hawk, enemies) over the three wheel colours     */
/* ===================================================================== */
typedef struct { col_t web, hawk, enemy; } scheme_t;
/* round 1: web blue, hawk green, enemies red;
   round 2: blue->green, red->blue, green->red;
   round 3: web red, enemies green, hawk blue;
   then the missing combinations, web blue first. */
static const scheme_t SCHEMES[6] = {
    { C_BLUE,  C_GREEN, C_RED   },
    { C_GREEN, C_RED,   C_BLUE  },
    { C_RED,   C_BLUE,  C_GREEN },
    { C_BLUE,  C_RED,   C_GREEN },
    { C_GREEN, C_BLUE,  C_RED   },
    { C_RED,   C_GREEN, C_BLUE  },
};

/* 20 trophy colours: high contrast neighbours, built from the three wheel
   colours at levels 0..3 (a mixed colour is drawn in two or three sectors) */
/* the 20 trophy colours: the 3 base colours and 17 saturated mixtures of
   two of them, in the order of the colour wheel (no white, no pastel: a
   third channel only greys a colour); brown and burgundy are the dark
   ones. Each mixture is shown as bright as a base colour (see emit). */
static const col_t TROPHY_COLS[20] = {
    RGB(3,0,0), RGB(3,1,0), RGB(2,1,0), RGB(3,2,0), RGB(3,3,0),   /* red, red-orange, brown, orange, yellow */
    RGB(2,3,0), RGB(1,3,0), RGB(0,3,0), RGB(0,3,1), RGB(0,3,2),   /* lime, chartreuse, green, emerald, aquamarine */
    RGB(0,3,3), RGB(0,2,3), RGB(0,1,3), RGB(0,0,3), RGB(1,0,3),   /* cyan, azure, cobalt, blue, violet */
    RGB(2,0,3), RGB(3,0,3), RGB(3,0,2), RGB(3,0,1), RGB(2,0,1),   /* purple, magenta, fuchsia, rose, burgundy */
};

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* drawing call number in the frame */
    uint16_t site;
    uint8_t ra;            /* the game's own distance along the web + 1, 0 = unknown */
} cseg_t;

#define MAXSEG 1400
typedef struct {
    cseg_t s[MAXSEG];
    int n;
    uint8_t trophy_room;   /* "TROPHY ROOM" printed this frame */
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
static uint8_t room_capture = 0;   /* room reached by delivering a creature */
static uint8_t restart_req = 0;    /* the program has jumped to the console's cold start */
static unsigned prev_pc = 0;
static uint16_t cur_obj = 0;
static uint16_t cur_list = 0;      /* vector list of the object being drawn */
static uint8_t cur_ra = 0;         /* distance along the web of the object being drawn, + 1 */
static uint8_t  in_cart_boot = 0;

static const uint8_t *g_rom;
static psg_out_fn g_psg;

static uint8_t site_kind(unsigned site)
{
    for (unsigned i = 0; i < sizeof SITES / sizeof SITES[0]; i++)
        if (site >= SITES[i].lo && site < SITES[i].hi) return SITES[i].k;
    return K_OTHER;
}

static void game_reset(void);
static void on_pc(unsigned pc, unsigned s)
{
    (void)s;
    pc &= 0xffff;
#ifdef WW_DEBUG
    { static unsigned ring[64]; static int rp, done; ring[rp++ & 63] = pc; if (!done && pc >= 0xF900 && pc < 0xFA00) { done = 1; fprintf(stderr, "crash at %llu:", cyc_total); for (int i = 0; i < 64; i++) fprintf(stderr, " %04X", ring[(rp + i) & 63]); fprintf(stderr, "\n"); } }
#endif
    unsigned from = prev_pc; prev_pc = pc;
    if (pc < 0x2000) {
        cur_site = pc;
        if (pc == 0x001D && !in_cart_boot) {
            in_cart_boot = 1; fr[fr_build].n = 0; fr[fr_build].ntx = 0; cur_obj = 0;
            /* the cartridge starts: the presentation, while it waits there */
            /* after a game (the console restarted by the program), with the
               choice open: the COLORS page at once, the presentation left out */
            if (stage < 2 || restart_req) { int after = restart_req; restart_req = 0; stage = ww3d_flat ? 2 : 1; finale = 0;
                if (stage == 1) { intro_colors_page = ww3d_unlocked; intro_start(); if (after && ww3d_unlocked) intro_choose(); } }
        }
#ifdef WW_FORCECAP
        { static double nxt = -1; double ts = cyc_total / 1.5e6; if (nxt < 0) nxt = atof(getenv("FORCECAP") ? getenv("FORCECAP") : "20");
          if (pc == 0x0DD8 && ts > nxt) { if (getenv("CAP20")) { write8_bus(0xC8BE, 19); extern void ww_dbg_rounds19(void); ww_dbg_rounds19(); } e6809_regs_t r; e6809_regs_get(&r); r.pc = 0x0E1B; e6809_regs_set(&r); nxt = ts + 6; fprintf(stderr, "CAP %.1f\n", ts); return; } }
#endif
#ifdef WW_TEST2
        /* TEST BUILD ONLY: the 2nd creature delivered counts as the 20th
           (the room shows 20 trophies, the colour choice opens) */
        if (pc == 0x0E1D) { extern void ww_test2(void); ww_test2(); }   /* just after INC $C8BE */
#endif
        if (pc == 0x099F) fr[fr_build].trophy_room = 1;   /* trophy room frame (arrival included) */
        /* the game computes the distance of a web object from the centre
           (0..$E0) with $0976 just before drawing it: A after the call */
        if (pc == 0x074B || pc == 0x0757 || pc == 0x0849) {
            e6809_regs_t r; e6809_regs_get(&r);
            unsigned a = r.a & 0xff; cur_ra = (uint8_t)(a > 0xF0 ? 0xF1 : a + 1);
        }
        if (pc == 0x0715 || pc == 0x0841 || pc == 0x07EA) cur_ra = 0;   /* next object */
        if (pc == 0x0E55) room_capture = 1;                /* a creature has been delivered */
        if (pc == 0x0137) room_capture = 0;                /* end of the game: the room is shown */
        return;
    }
    if (pc == 0xF000 && in_cart_boot && from < 0x2000) {  /* game over: the program restarts the console */
        in_cart_boot = 0; restart_req = 1;
        /* and the console's title page again (WEB WARP / GCE 1983): its
           tune was heard, the page not shown (the stage stayed "game") */
        stage = 0; title_go = 0; game_reset();
        return;
    }
    /* a frame ends at every Wait_Recal, also those of system routines that
       run their own loop (game select); a drawing routine called from inside
       the system ROM is part of the object being drawn */
#ifdef WW_TITLEDBG
    if (pc == 0xF495 && !in_cart_boot) { static int k; if (k++ < 6) { unsigned u = e6809_get_u() & 0xffff; char b[25]; int n = 0; while (n < 24) { uint8_t ch = (uint8_t)read8_bus((u + n) & 0xffff); if (ch & 0x80) break; b[n++] = ch; } b[n] = 0; fprintf(stderr, "BOOTSTR %llu '%s'\n", cyc_total, b); } }
    if (pc == 0x001D) { static int k; if (!k++) fprintf(stderr, "ENTRY %llu\n", cyc_total); }
#endif
    if (pc == 0xF495 && !in_cart_boot && stage == 0 && !title_go) {
        /* the console prints the cartridge's title page: from here its tune
           plays and the page is shown */
        unsigned u = e6809_get_u() & 0xffff;
        if (read8_bus(u) == 'W' && read8_bus(u + 1) == 'E' && read8_bus(u + 2) == 'B') title_go = 1;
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
    if (from >= 0x2000 && pc != 0xF192) return;
    switch (pc) {
    case 0xF192:                             /* Wait_Recal: frame complete */
        if (in_cart_boot) {
            fr[fr_build].ok = 1;
            if (ww_dump) { const cframe_t *f = &fr[fr_build]; fprintf(ww_dump, "F %ld %d %llu\n", fr_no, f->n, cyc_total); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %04X\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].site); }
#ifdef WW_ROOMDBG
            { const cframe_t *f = &fr[fr_build]; if (f->trophy_room) { unsigned st[8] = {0}; for (int i = 0; i < f->n; i++) st[(f->s[i].site >> 8) & 7]++; fprintf(stderr, "RF %ld n %d cap %d sites", fr_no, f->n, room_capture); for (int q = 0; q < 8; q++) fprintf(stderr, " %u", st[q]); fprintf(stderr, "\n");
              if (getenv("ROOMOBJ")) { int lo = -1, cnt = 0; long sx = 0, sy = 0; for (int i = 0; i <= f->n; i++) { if (i == f->n || (f->s[i].k == K_ROOMOBJ && f->s[i].obj != lo) || (f->s[i].k != K_ROOMOBJ && lo >= 0)) { if (lo >= 0 && cnt) fprintf(stderr, "  obj %d n %d c %ld %ld\n", lo, cnt, sx / cnt, sy / cnt); lo = -1; cnt = 0; sx = sy = 0; if (i < f->n && f->s[i].k == K_ROOMOBJ) lo = f->s[i].obj; } if (i < f->n && f->s[i].k == K_ROOMOBJ && (f->s[i].x0 != f->s[i].x1 || f->s[i].y0 != f->s[i].y1)) { cnt++; sx += f->s[i].x0; sy += f->s[i].y0; } } } } }
#endif
            fr_no++; ww3d_frames++;
            fr_show = fr_build;
            fr_build ^= 1;
            fr[fr_build].n = 0;
            fr[fr_build].ntx = 0;
            fr[fr_build].trophy_room = 0;
            fr[fr_build].ok = 0;
            cur_obj = 0;
        }
        break;
    case 0xF410: case 0xF3BC: case 0xF2D5: case 0xF46E:   /* vector list draws */
    case 0xF40E: case 0xF3B7: case 0xF3B1: case 0xF3AD: case 0xF3DF:
    case 0xF373: case 0xF378: case 0xF37A: case 0xF38A:   /* text */
        cur_obj++;
        cur_list = (uint16_t)e6809_get_x();
        break;
    }
}

static void on_vec(long x0, long y0, long x1, long y1, unsigned char z)
{
#ifdef WW_VECDBG
    if (cyc_total > 26806000ull && cyc_total < 26808300ull) fprintf(stderr, "V %llu site %04X z %u (%ld,%ld)-(%ld,%ld)\n", cyc_total, cur_site, z, x0, y0, x1, y1);
#endif
    cframe_t *f = &fr[fr_build];
#ifdef WW_SITE0
    if (cur_site == 0 && in_cart_boot && z) { static int k; if (k++ < 3) fprintf(stderr, "site0 vec at %llu prev_pc %04X\n", cyc_total, prev_pc); }
#endif
    if (f->n >= MAXSEG || z == 0 || !in_cart_boot) return;   /* the console's own boot screen is not shown */
    cseg_t *c = &f->s[f->n++];
    c->x0 = (int16_t)(x0 - ALG_MAX_X / 2);  c->y0 = (int16_t)(ALG_MAX_Y / 2 - y0);
    c->x1 = (int16_t)(x1 - ALG_MAX_X / 2);  c->y1 = (int16_t)(ALG_MAX_Y / 2 - y1);
    c->z = z; c->site = (uint16_t)cur_site;
    c->k = site_kind(cur_site);
    c->ra = cur_ra;
    /* @07E4 draws the guardian drones (list $11BC) and the 20 creatures to
       capture (their pictures are at $1270-$18A0): a creature is a trophy */
    /* in the loop over the web objects ($0715), $C82F is 0 for the drones
       and 1 for the creature. A drone shot down explodes in dots (@07DF):
       enemy colour, the colour of what explodes. The creature is never
       destroyed: once captured ($C9F0 -> $C82E) its "explosion" state is
       the capture animation, drawn with list $112C at @07E4: trophy colour,
       like the creature itself */
    if (c->k == K_HEXPL) c->k = vecx_ram_read(0xC82F) ? K_TROPHY : K_ENEMY;
    if (c->k == K_ENEMY && cur_site >= 0x07E2 && cur_site < 0x07E8 &&
        (vecx_ram_read(0xC82F) || (cur_list >= 0x1270 && cur_list < 0x18A0))) c->k = K_TROPHY;
    /* the arrival animation: 6 shapes per frame, numbered 1..6 in $C882 */
    if (c->k == K_RAINBOW) c->obj = (uint16_t)(0x1F0u + (vecx_ram_read(0xC882) & 7));
    else c->obj = cur_obj;
}

static void on_psg(unsigned r, unsigned v)
{
    static int live = 0;
    if (!g_psg || r >= 14) return;
    if (stage != 2 && !(stage == 0 && title_go)) { live = 0; return; }   /* its title tune is heard, nothing before */
    if (!live) {
        /* heard again: the sound chip first gets every register the console
           set meanwhile (mixer, volumes, envelope). After a game, the chip
           still held the game's last settings, and the title tune, then the
           game's music, came out wrong */
        live = 1;
        for (unsigned i = 0; i < 14; i++) if (i != r) g_psg(i, snd_regs[i] & 0xff);
    }
    g_psg(r, v);
}

/* ===================================================================== */
/*  game-level state (rounds, trophy room)                               */
/* ===================================================================== */
static int round_no = 0;            /* 0.. : index into SCHEMES */
static int was_in_room = 0;
static uint32_t room_time = 0;      /* cycles spent in the trophy room */
static int room_shown = 0;          /* trophies in the last room picture composed */
static int room_visits = 0;
static uint8_t room_perm[20];       /* trophy colour permutation for this visit */

/* The 20 places of the trophy room come from the cartridge's own table at
   $1BF7 (7 bytes per exhibit: y, x of its place at bytes 1 and 2): 4
   columns x 5 rows. A mixed colour is drawn once in each sector it uses
   (white three times), and its copies only make one colour if they fall
   exactly on one another: the beam is most exact near the centre, where
   its moves are also the shortest. So the 17 mixtures go to the 17 places
   nearest the centre and the 3 base colours to the 3 outer corners;
   inside each group the colours are dealt at random, once per game. */
static uint32_t rng = 0x1234567;
static uint32_t rnd(void);
static void deal_trophy_colours(void);
static int dealt;                    /* this game's trophy colours are dealt */
/* dealt when the player presses a button to start the game (on the PLAYER /
   GAME page): that moment is the player's, so even the first game after
   power-on differs; the search for well separated neighbours takes a few
   ms, spent there rather than when the trophy room comes up */
#include "trophy_deals.h"   /* ROOMS[][20]: rooms dealt in advance (tools/dealgen) */
static void deal_now(void)
{
    rng ^= (uint32_t)cyc_total * 2654435761u ^ (uint32_t)(cyc_total >> 32) ^ ww3d_frames;
    if (!rng) rng = 0x1234567;
    for (int k = 0; k < 8; k++) rnd();
    /* one of the rooms dealt in advance, at random: the search for well
       separated neighbours AND a load fitted to each colour's time takes
       some 20 ms here (60 or more on the PiTrex, a whole turn of the disc
       lost); it was run once, on a PC, for many rooms (tools/dealgen.c) */
#ifdef WW_DEALGEN
    deal_trophy_colours();
#else
    memcpy(room_perm, ROOMS[rnd() % (sizeof ROOMS / sizeof ROOMS[0])], 20);
    (void)deal_trophy_colours;
#endif
    dealt = 1;
}
static uint8_t slot_rank[20];        /* places, nearest the centre first */
#ifdef WW_DEALGEN
static int room_penalty(void); static float room_load(void);
float ww3d_dealgen_one(uint32_t seed, uint8_t out[20], int *pen)
{
    rng = seed ? seed : 1; for (int k = 0; k < 8; k++) rnd();
    deal_trophy_colours(); memcpy(out, room_perm, 20); *pen = room_penalty(); return room_load();
}
#endif
static void rank_slots(const uint8_t *game)
{
    int r2[20];
    for (int i = 0; i < 20; i++) {
        int y = (int8_t)game[0x1BF7 + 7 * i + 1], x = (int8_t)game[0x1BF7 + 7 * i + 2];
        r2[i] = x * x + y * y; slot_rank[i] = (uint8_t)i;
    }
    for (int i = 1; i < 20; i++)                       /* insertion sort, stable */
        for (int j = i; j > 0 && r2[slot_rank[j]] < r2[slot_rank[j - 1]]; j--) {
            uint8_t t = slot_rank[j]; slot_rank[j] = slot_rank[j - 1]; slot_rank[j - 1] = t;
        }
}
/* how close the hues of touching trophies are: the colours are listed in
   the order of the colour wheel, so the distance of two hues is the
   distance of their places in the list, all round. Side by side (same row
   or column) they should be at least 4 apart (72 degrees), corner to corner 3. */
static int hue_gap(int a, int b) { int d = a - b; if (d < 0) d = -d; return d > 10 ? 20 - d : d; }
static int pen_pair(int i, int j)
{
    int dr = j / 4 - i / 4, dc = j % 4 - i % 4;
    if (dr < -1 || dr > 1 || dc < -1 || dc > 1 || (!dr && !dc)) return 0;
    int need = (dr && dc) ? 3 : 4, g = hue_gap(room_perm[i], room_perm[j]);
    return g < need ? (need - g) * (need - g) : 0;
}
static int pen_at(int i)
{
    int p = 0, r = i / 4, c = i % 4;
    for (int r2 = r - 1; r2 <= r + 1; r2++) for (int c2 = c - 1; c2 <= c + 1; c2++)
        if (r2 >= 0 && r2 <= 4 && c2 >= 0 && c2 <= 3 && (r2 != r || c2 != c)) p += pen_pair(i, r2 * 4 + c2);
    return p;
}
static int room_penalty(void)
{
    int pen = 0;
    for (int i = 0; i < 20; i++) {
        int r = i / 4, c = i % 4;
        for (int dr = 0; dr <= 1; dr++) for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc <= 0) continue;                  /* each pair once */
            int r2 = r + dr, c2 = c + dc;
            if (r2 > 4 || c2 < 0 || c2 > 3) continue;
            int need = (dr && dc) ? 3 : 4, g = hue_gap(room_perm[i], room_perm[r2 * 4 + c2]);
            if (g < need) pen += (need - g) * (need - g);
        }
    }
    return pen;
}
static int channels(col_t c) { return (COL_R(c) > 0) + (COL_G(c) > 0) + (COL_B(c) > 0); }
/* the room's load on each colour of the disc: the lines of every exhibit
   (counted on this cartridge's 20 pictures, the corner dots left out) in
   each colour it uses, against the time that colour has in a turn (blue
   60, green 64, red 56 degrees of the disc). The deal keeps the most loaded
   colour as light as it can: red, with the least time, gets the smaller
   pictures, green the larger ones */
static const float SLOT_LINES[20] = { 9, 14, 6.5f, 13, 13, 8, 12, 9, 5, 12, 10.5f, 14.7f, 11, 14, 8, 12.2f, 11, 10, 7, 14.5f };
static float load_of(const float l[3])
{
    float b = l[0] / 60.0f, g = l[1] / 64.0f, r = l[2] / 56.0f;
    return b > g ? (b > r ? b : r) : (g > r ? g : r);
}
static void load_add(float l[3], int slot, float sign)
{
    col_t k = TROPHY_COLS[room_perm[slot]];
    if (COL_B(k)) l[0] += sign * SLOT_LINES[slot];
    if (COL_G(k)) l[1] += sign * SLOT_LINES[slot];
    if (COL_R(k)) l[2] += sign * SLOT_LINES[slot];
}
static float room_load(void)
{
    float l[3] = { 0, 0, 0 };
    for (int i = 0; i < 20; i++) load_add(l, i, 1);
    return load_of(l);
}
static void deal_trophy_colours(void)
{
    uint8_t grp[3][20]; int ng[3] = { 0, 0, 0 };
    for (int c = 0; c < 20; c++) { int g = 3 - channels(TROPHY_COLS[c]); grp[g][ng[g]++] = (uint8_t)c; }
    int at = 0;
    for (int g = 0; g < 3; g++) {
        for (int i = ng[g] - 1; i > 0; i--) { int j = (int)(rnd() % (unsigned)(i + 1)); uint8_t t = grp[g][i]; grp[g][i] = grp[g][j]; grp[g][j] = t; }
        for (int i = 0; i < ng[g]; i++) room_perm[slot_rank[at++]] = grp[g][i];
    }
    /* then neighbours are kept apart on the colour wheel: random swaps of
       two mixtures, kept when they do not make things worse, until no two
       touching trophies have close hues (from up to 30 fresh deals, once a game) */
    int fixed[20] = { 0 };
    for (int i = 17; i < 20; i++) fixed[slot_rank[i]] = 1;     /* the base colours stay in their corners */
    uint8_t best[20]; int bestpen = 1 << 30; float bestload = 1e9f;
    for (int run = 0; run < 40; run++) {
        if (run) for (int i = 16; i > 0; i--) {                /* a fresh deal of the mixtures */
            int j = (int)(rnd() % (unsigned)(i + 1));
            uint8_t t = room_perm[slot_rank[i]]; room_perm[slot_rank[i]] = room_perm[slot_rank[j]]; room_perm[slot_rank[j]] = t;
        }
        int pen = room_penalty();
        float L[3] = { 0, 0, 0 }; for (int i = 0; i < 20; i++) load_add(L, i, 1);
        float load = load_of(L);
        for (int it = 0; it < 6000; it++) {
            /* two mixtures, or two of the three base colours (they change
               corners between them) */
            int a = (int)(rnd() % 20u), b = (int)(rnd() % 20u);
            if (a == b || fixed[a] != fixed[b]) continue;
            float N[3] = { L[0], L[1], L[2] }; load_add(N, a, -1); load_add(N, b, -1);
            int before = pen_at(a) + pen_at(b);
            uint8_t t = room_perm[a]; room_perm[a] = room_perm[b]; room_perm[b] = t;
            int after = pen_at(a) + pen_at(b);
            load_add(N, a, 1); load_add(N, b, 1);
            float nl = load_of(N);
            /* well separated neighbours first; then the lighter load */
            if (after < before || (after == before && nl <= load)) { pen += after - before; load = nl; L[0] = N[0]; L[1] = N[1]; L[2] = N[2]; }   /* the a-b pair itself is unchanged by the swap */
            else { t = room_perm[a]; room_perm[a] = room_perm[b]; room_perm[b] = t; }
        }
        if (pen < bestpen || (pen == bestpen && load < bestload)) { bestpen = pen; bestload = load; memcpy(best, room_perm, 20); }
    }
    memcpy(room_perm, best, 20);
#ifdef WW_DEALDBG
    { float l[3] = { 0, 0, 0 }; for (int i = 0; i < 20; i++) { col_t k = TROPHY_COLS[room_perm[i]]; if (COL_B(k)) l[0] += SLOT_LINES[i]; if (COL_G(k)) l[1] += SLOT_LINES[i]; if (COL_R(k)) l[2] += SLOT_LINES[i]; }
      fprintf(stderr, "penalty %d load %.3f  B %.0f G %.0f R %.0f\n", room_penalty(), room_load(), l[0], l[1], l[2]); }
    for (int r = 0; r < 5; r++) { for (int c = 0; c < 4; c++) { col_t k = TROPHY_COLS[room_perm[r * 4 + c]]; fprintf(stderr, " %d%d%d", COL_R(k), COL_G(k), COL_B(k)); } fprintf(stderr, "\n"); }
#endif
}
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

static void room_enter(void)
{
    room_time = 0;
    /* every trophy keeps its own colour for the whole game; from one game
       to the next the 20 colours are dealt again, at random (see deal_now).
       All 20 colours are always used, so the three base colours are there. */
    if (!dealt) deal_now();                   /* normally done at the start of the game */
    room_visits++;
}

static int rounds_done = 0;         /* creatures delivered in this game */
static int colors_now = 0;          /* the choice has just opened: the COLORS page as the room is left */
static int end_pending = 0;         /* show the end screen */
static int end_shown = 0;           /* once per game */
#ifdef WW_FORCECAP
void ww_dbg_rounds19(void) { rounds_done = 19; }
#endif
#ifdef WW_TEST2
void ww_test2(void) { if (rounds_done == 1) { rounds_done = 19; write8_bus(0xC8BE, 20); } }
#endif
static void game_reset(void) { colors_now = 0; round_no = rounds_done = 0; room_visits = 0; dealt = 0; was_in_room = 0; end_pending = 0; end_shown = 0; }
static unsigned trophies(void) { return vecx_ram_read(0xC8BE) & 0x7F; }

static void room_leave(void)
{
    if (!room_capture) return;                /* the room shown at the end of a game */
#ifdef WW_FORCECAP
    fprintf(stderr, "LEAVE room after %.2f s\n", room_time / 1.5e6);
#endif
    rounds_done++;
    /* the colours no longer change by themselves: 20 creatures delivered in
       one and the same game open the choice of the colour combinations in
       the menu, for good. After 120 creatures, the end screen */
    /* left before the 3 s (a button): the choice opens now, written at once
       too, as the room gives way to the web */
    /* counted on the player's own creatures ($C8BE, swapped with the
       other player's at each change of player): in a game for two, each
       must deliver his 20; the two players' together do not count */
    if (trophies() >= 20 && !ww3d_unlocked) { ww3d_unlocked = 1; ww3d_save_req = 1; colors_now = 1; }
    if (rounds_done >= 120) end_pending = 1;
}

/* ===================================================================== */
/*  depth                                                                 */
/* ===================================================================== */
static float vp_x = 0, vp_y = 0;    /* vanishing point of the web */

static void find_vanishing_point(const cframe_t *f)
{
    /* least squares intersection of the spoke lines (sites 0900-095F) */
    double a11 = 0, a12 = 0, a22 = 0, b1 = 0, b2 = 0; int n = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->site < 0x0900 || c->site >= 0x0960) continue;
        double dx = c->x1 - c->x0, dy = c->y1 - c->y0, L = sqrt(dx * dx + dy * dy);
        if (L < 400) continue;
        double nx = -dy / L, ny = dx / L, d = nx * c->x0 + ny * c->y0;
        a11 += nx * nx; a12 += nx * ny; a22 += ny * ny; b1 += nx * d; b2 += ny * d; n++;
    }
    double det = a11 * a22 - a12 * a12;
    if (n >= 2 && fabs(det) > 1e-6) {
        float x = (float)((b1 * a22 - b2 * a12) / det), y = (float)((a11 * b2 - a12 * b1) / det);
        vp_x += (x - vp_x) * 0.5f; vp_y += (y - vp_y) * 0.5f;   /* smooth */
    }
}

/* disparity (beam units) for a point at screen distance r from the
   vanishing point: perspective depth ~ 1/r, so the disparity is linear in r:
   +far behind at the vanishing point, 0 at conv_r, crossed (popping out)
   beyond it. */
static int disparity_r(float r)
{
    float d = ww_depth_far * (1.0f - r / (float)ww_depth_conv_r);
    if (d < -ww_depth_max) d = (float)-ww_depth_max;
    if (d > ww_depth_far) d = (float)ww_depth_far;
    return (int)d;
}
static int disparity_at(float x, float y)
{
    float dx = x - vp_x, dy = y - vp_y;
    return disparity_r(sqrtf(dx * dx + dy * dy));
}

/* ---- depth by the web's own perspective ----------------------------------
   The web is not round: its spokes have different lengths, so the distance
   to the vanishing point on screen is not the depth. Every spoke runs from
   the vanishing point to the rim, the nearest ring, so the depth of a point
   on the web is its scale s = r / R(angle), R being the length of the spoke
   in that direction: 0 at the vanishing point, 1 on the rim, the same on a
   whole ring. A web object's scale is the distance the game itself computes
   for it ($0976: 0..$E0 = rim). Disparity is linear in 1/z, i.e. in s. */
#define RIM_BINS 64
static float rim_r[RIM_BINS];
static int rim_ok = 0;

static int bin_of(float dx, float dy)
{
    float a = atan2f(dy, dx);                       /* -pi..pi */
    int b = (int)floorf((a + 3.14159265f) * (RIM_BINS / 6.2831853f));
    return b < 0 ? 0 : b >= RIM_BINS ? RIM_BINS - 1 : b;
}

static void find_rim(const cframe_t *f)
{
    float r[RIM_BINS]; int got = 0;
    for (int b = 0; b < RIM_BINS; b++) r[b] = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->site < 0x0900 || c->site >= 0x0960) continue;      /* spokes */
        for (int e = 0; e < 2; e++) {
            float dx = (e ? c->x1 : c->x0) - vp_x, dy = (e ? c->y1 : c->y0) - vp_y;
            float rr = sqrtf(dx * dx + dy * dy);
            if (rr < 1500) continue;                               /* near the centre the angle is noise */
            int b = bin_of(dx, dy);
            if (rr > r[b]) { if (r[b] == 0) got++; r[b] = rr; }
        }
    }
    if (got < 3) return;                                           /* keep last frame's rim */
    /* fill the bins between spokes by interpolating along the angle */
    for (int b = 0; b < RIM_BINS; b++) {
        if (r[b] > 0) { rim_r[b] = r[b]; continue; }
        int lo = b, hi = b, dl = 0, dh = 0;
        do { lo = (lo + RIM_BINS - 1) % RIM_BINS; dl++; } while (r[lo] == 0 && dl < RIM_BINS);
        do { hi = (hi + 1) % RIM_BINS; dh++; } while (r[hi] == 0 && dh < RIM_BINS);
        rim_r[b] = (r[lo] * dh + r[hi] * dl) / (float)(dl + dh);
    }
    rim_ok = 1;
}

static float scale_at(float x, float y)
{
    float dx = x - vp_x, dy = y - vp_y, rr = sqrtf(dx * dx + dy * dy);
    if (!rim_ok) return rr / 13000.0f;
    float sc = rr / rim_r[bin_of(dx, dy)];
    return sc > 1.3f ? 1.3f : sc;
}

static int disparity_s(float sc)
{
    float d = ww_depth_far * (1.0f - sc * 1000.0f / (float)ww_depth_conv_s);
    if (d < -ww_depth_max) d = (float)-ww_depth_max;
    if (d > ww_depth_far) d = (float)ww_depth_far;
    return (int)d;
}

/* ===================================================================== */
/*  renderer                                                             */
/* ===================================================================== */
/* an eye's shift may not push a point out past the screen's edge (about
   16000): the hawk up on the left of the web is already at -16200, and its
   right eye's copy went off the tube (the beam's integrators leave their
   range there): its picture jumped. Inwards, the shift is free. */
static int edge(int x, int sh)
{
    const int LIM = 16000;
    int xe = x + sh;
    if (sh < 0 && xe < -LIM) xe = x < -LIM ? x : -LIM;
    if (sh > 0 && xe >  LIM) xe = x >  LIM ? x :  LIM;
    return xe;
}
static int mix_z(int z, int lev, int sum)
{
    static const float k[10] = { 1, 1, 1, 1, 0.866f, 0.775f, 0.707f, 0.655f, 0.612f, 0.577f };   /* sqrt(3/sum) */
    int zz = (int)(z * lev / 3.0f * k[sum > 9 ? 9 : sum] + 0.5f);
    if (zz < 64 && z >= 64) zz = 64;
    return zz > 127 ? 127 : zz;
}
static void emit(turn_t *t, col_t c, int x0, int y0, int x1, int y1, int d0, int d1, int z)
{
    for (int p = 0; p < PH_N; p++) {
        int lev = PH_CHAN(p) == 0 ? COL_B(c) : PH_CHAN(p) == 1 ? COL_G(c) : COL_R(c);
        if (!lev) continue;
        /* a mixed colour is drawn in several sectors and the eye adds them,
           but a dim line looks dimmer than its share (the screen barely
           lights under ~40): shared out by the square root only (yellow
           0.71 of full in each), and no part of a colour under 64 */
        int sum = COL_B(c) + COL_G(c) + COL_R(c);
        dlist_t *L = &t->ph[p];
        if (L->n >= MAXLINES) continue;
        int s = PH_EYE(p) ? -1 : 1;            /* right eye +d/2, left eye -d/2 */
        line_t *l = &L->l[L->n++];
        l->x0 = (int16_t)edge(x0, s * d0 / 2); l->y0 = (int16_t)y0;
        l->x1 = (int16_t)edge(x1, s * d1 / 2); l->y1 = (int16_t)y1;
        l->z = (uint8_t)mix_z(z, lev, sum);
        int dm = abs(d0) > abs(d1) ? abs(d0) : abs(d1);
        l->b = (uint8_t)(dm * 4 / 1900 > 3 ? 3 : dm * 4 / 1900);
    }
}

static void emit_text(turn_t *t, col_t c, const text_t *tt)
{
    for (int p = 0; p < PH_N; p++) {
        int lev = PH_CHAN(p) == 0 ? COL_B(c) : PH_CHAN(p) == 1 ? COL_G(c) : COL_R(c);
        if (!lev) continue;
        /* a mixed colour is drawn in several sectors and the eye adds them,
           but a dim line looks dimmer than its share (the screen barely
           lights under ~40): shared out by the square root only (yellow
           0.71 of full in each), and no part of a colour under 64 */
        int sum = COL_B(c) + COL_G(c) + COL_R(c);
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

static col_t kind_colour(int k, const scheme_t *sc)
{
    switch (k) {
    case K_WEB: return sc->web;
    case K_HAWK: case K_HSHOT: case K_HEXPL: case K_TROPHY: case K_DOOR: return sc->hawk;
    case K_ENEMY: case K_ESHOT: return sc->enemy;
    case K_TEXT: return sc->hawk;     /* one sector only (white would cost three) */
    case K_RAINBOW: return C_WHITE;
    default: return sc->web;
    }
}

static void render_game(const cframe_t *f, turn_t *t)
{
#ifdef WW_FRDUMP
    if (getenv("FRDUMP") && labs((long)ww3d_frames - atol(getenv("FRDUMP"))) <= 1) {
        fprintf(stderr, "FRAME %lu\n", (unsigned long)ww3d_frames);
        for (int i = 0; i < f->n; i++) fprintf(stderr, "  k %d site %04x obj %d (%d,%d)-(%d,%d)\n", f->s[i].k, f->s[i].site, f->s[i].obj, f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1);
    }
#endif
    const scheme_t *sc = &SCHEMES[ww3d_scheme_now()];
    find_vanishing_point(f);
#ifdef WW_RALOG
    { float m = 0; for (int i = 0; i < f->n; i++) if (f->s[i].k == K_WEB && f->s[i].site < 0x0690) { float dx = f->s[i].x0 - vp_x, dy = f->s[i].y0 - vp_y, r = sqrtf(dx*dx+dy*dy); if (r > m) m = r; } fprintf(stderr, "RIM %.0f\n", m); }
#endif
    find_rim(f);
    /* the hawk on the cone: its depth follows where it is on the rim, but
       the rim is much further from the centre at the top than at the
       bottom, so a step of the hawk up the left side was a jump in depth
       too. Its depth glides instead (a third of the way each turn, about
       0.15 s), keeping its shape's own relief */
    static float hawk_d = 0; static int hawk_seen = 0;
    float hawk_t = 0; int hawk_on = 0;
    {
        float hx = 0, hy = 0; int hn = 0;
        for (int i = 0; i < f->n; i++) if (f->s[i].k == K_HAWK) { hx += f->s[i].x0 + f->s[i].x1; hy += f->s[i].y0 + f->s[i].y1; hn += 2; }
        if (hn && !f->trophy_room) {
            hawk_t = (float)disparity_at((int)(hx / hn), (int)(hy / hn));
            if (!hawk_seen) hawk_d = hawk_t; else hawk_d += (hawk_t - hawk_d) / 3.0f;
            hawk_on = 1;
        }
        hawk_seen = hawk_on;
#ifdef WW_HAWKDBG
        if (hawk_on) {
            int cx = (int)(hx / hn), cy = (int)(hy / hn), far = 0;
            for (int i = 0; i < f->n; i++) if (f->s[i].k == K_HAWK) {
                int mx = (f->s[i].x0 + f->s[i].x1) / 2 - cx, my = (f->s[i].y0 + f->s[i].y1) / 2 - cy;
                int d = (int)sqrtf((float)mx * mx + (float)my * my); if (d > far) far = d; }
            fprintf(stderr, "HAWK %lu n %d c %d %d spread %d\n", (unsigned long)ww3d_frames, hn / 2, cx, cy, far);
        }
#endif
    }
    /* per object: its scale on the web, from the game's own distance when it
       gives one, else from where its centre lies on the web */
    static float obj_s[512]; static float obj_cx[512], obj_cy[512], obj_r[512]; static uint16_t obj_seen[512]; static uint16_t stamp = 0;
    stamp++;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k == K_WEB || c->k == K_TEXT) continue;
        unsigned o = c->obj & 511;
        if (obj_seen[o] != stamp) {
            long sx = 0, sy = 0; int n = 0;
            for (int j = i; j < f->n && f->s[j].obj == c->obj; j++) { sx += f->s[j].x0 + f->s[j].x1; sy += f->s[j].y0 + f->s[j].y1; n += 2; }
            obj_cx[o] = (float)sx / n; obj_cy[o] = (float)sy / n;
            if (c->k == K_RAINBOW) {             /* its mean size: the depth of the whole shape */
                double sr = 0;
                for (int j = i; j < f->n && f->s[j].obj == c->obj; j++)
                    sr += hypot(f->s[j].x0 - obj_cx[o], f->s[j].y0 - obj_cy[o]) + hypot(f->s[j].x1 - obj_cx[o], f->s[j].y1 - obj_cy[o]);
                obj_r[o] = (float)(sr / n);
#ifdef WW_RBDBG
                fprintf(stderr, "RB fr %lu obj %u r %.0f\n", (unsigned long)ww3d_frames, o, obj_r[o]);
#endif
            }
            if (c->ra) obj_s[o] = (float)(c->ra - 1) / 224.0f;
#ifdef WW_RALOG
            if (c->ra) fprintf(stderr, "SC %.3f %.3f %d\n", obj_s[o], scale_at(obj_cx[o], obj_cy[o]), c->k);
#endif
            else if (c->k == K_HAWK) obj_s[o] = ww_depth_hawk_s / 1000.0f;
            else obj_s[o] = scale_at(obj_cx[o], obj_cy[o]);
            obj_seen[o] = stamp;
        }
    }
    /* printed strings: one raster item each instead of their dots */
    static uint16_t txt_stamp[512]; static uint16_t tstamp = 0; tstamp++;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt; int kind = K_TEXT, site = 0;
        if (!text_from_dots(f, ti, &tt, &kind, &site)) continue;
        txt_stamp[f->tx[ti].obj & 511] = tstamp;
        tt.prio = site >= 0x0890 && site < 0x0897;        /* the score: printed first, every turn */
        /* the trophy room: its exhibits take all of a turn (some 50 us a
           line, a mixed colour in two sectors), and a text 2 to 2.5 ms of a
           sector: as ordinary texts, drawn in what the exhibits left, with
           14 trophies they had nothing (TROPHY ROOM gone, the score
           blinking). So "TROPHY ROOM" is drawn every turn, first, for its
           first 3 seconds, then left out for the exhibits; the score the
           cartridge adds there at the end of a game is left out (it is on
           the END page) */
        if (f->trophy_room) {
            int title = tt.n >= 6 && !memcmp(tt.s, "TROPHY", 6);
            if (!title || room_time > 4500000u) continue;     /* (its dots are not drawn either) */
            tt.prio = 1;
        }
        /* the texts split between two sectors: the strings at the top in
           the enemies' colour, SPEED in the hawk's (the hawk's sector also
           carries the hawk and the creatures, and three strings there did
           not fit: they flickered) */
        /* every text of the trophy room in blue ("TROPHY ROOM", and the
           score the cartridge adds there at the end of a game): the blue
           sectors have almost nothing to draw there, while each text in
           yellow cost the green and red sectors some 2.5 ms of 7.5 ms,
           taken from the exhibits (the room flickered, more at the end of
           a game, with two texts there) */
        #ifdef WW_ROOMYELLOW
        col_t col = ww3d_flat ? C_GREEN : f->trophy_room ? RGB(3,3,0)
#elif defined(WW_ROOMCOL)
        col_t col = ww3d_flat ? C_GREEN : f->trophy_room ? WW_ROOMCOL
#else
        col_t col = ww3d_flat ? C_GREEN : f->trophy_room ? C_BLUE
#endif
                  : site == 0x0189 ? C_BLUE                     /* PLAYER 1 / 2 (start page): blue */
                  : (site == 0x03A7 || site == 0x03B4) ? C_BLUE /* END, PLAYER n, GAME OVER (end of game): blue */
                  : (kind == K_TEXT && !tt.prio && site >= 0x0880 && site < 0x08D0) ? sc->enemy
                  : kind_colour(kind, sc);
#ifdef WW_TXTDBG
        fprintf(stderr, "TXT %lu site %04x [%.*s] kind %d col %02x x %d y %d cw %d ch %d z %d\n", (unsigned long)ww3d_frames, site, tt.n, tt.s, kind, col, tt.x, tt.y, tt.cw, tt.ch, tt.z);
#endif
        emit_text(t, col, &tt);
    }
    /* the rainbow: the 6 shapes of the arrival animation, red to violet */
    static const col_t RAINBOW[6] = { RGB(3,0,0), RGB(3,1,0), RGB(3,3,0), RGB(0,3,0), RGB(0,0,3), RGB(2,0,3) };
    int room = f->trophy_room, room_idx = 0, last_obj = -1;
    /* two passes: the hawk first (drawn first in its sector, every turn,
       whatever the rest needs), then everything else */
    for (int pass = 0; pass < 2; pass++) {
    if (pass == 1) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        int d0, d1, z = c->z; col_t col;
        if ((c->k == K_HAWK && !room) != (pass == 0)) continue;
        if (txt_stamp[c->obj & 511] == tstamp) continue;       /* drawn as text */
        if (c->k == K_RAINBOW) {
            int n = (c->obj & 7) - 1; if (n < 0) n = 0; if (n > 5) n = 5;
            /* a tunnel of six shapes growing towards the player: the depth
               of a shape follows its size, small far away, large out of the
               screen, as in the web */
            /* each shape is a ring of the tunnel: one depth for all of it,
               from its mean size (point by point, the corners of a shape
               lay deeper than the middles of its sides and the tunnel was
               bent); and a deeper tunnel than the web: small at the centre
               far behind the screen, the largest out in front */
            unsigned o = c->obj & 511;
            /* the rings run from the centre (r 1000) out past the edges (r
               20000), evenly spaced: the depth spread over the whole run, far
               behind at the centre, on the screen half way (r 8000), in
               front at the edges (with the web's 5200, the outer four rings
               all stopped at the nearest depth together: no cone) */
            float d = 1500.0f * (1.0f - obj_r[o] / 8000.0f);
            if (d < -ww_depth_max) d = (float)-ww_depth_max;
            d0 = d1 = (int)d;
            col = RAINBOW[n];
        } else if (room) {
            /* trophy room: 2D, every exhibit in its own colour */
            d0 = d1 = 0;
            if (c->k != K_ROOMOBJ) col = C_BLUE;         /* "TROPHY ROOM", if drawn as lines */
            else {
                /* the game draws its exhibits dim; seen through the disc,
                   split into two colours, they were seen as off: full
                   brightness here */
                z = 127;
                if (c->obj != last_obj) { last_obj = c->obj; room_idx++; }
                /* at the end of a game the cartridge adds a bright dot at
                   every corner of the exhibits, for a few frames every 2 s:
                   three times the lines (400 a sector instead of 130), more
                   than a turn of the disc can draw, so the room flickered.
                   The exhibits are drawn with their lines alone */
                if (c->x0 == c->x1 && c->y0 == c->y1) continue;
                int slot = (room_idx - 1) % 20;
                /* each trophy keeps its colour, the 20 as well (their colours
                   no longer turn round once all 20 are there) */
                col = TROPHY_COLS[room_perm[slot]];
            }
        } else if (c->k == K_WEB) {
            /* web pieces under 80 beam units (well under a millimetre: the
               innermost rings round the vanishing point) cost beam time
               and show nothing more than the neighbouring lines */
            if (abs(c->x1 - c->x0) + abs(c->y1 - c->y0) < 80) continue;
            /* one cone for the whole picture: the depth of a point depends
               only on its distance to the vanishing point on the screen
               (deepest at the centre, coming out towards the edges), as in
               the arrival tunnel of the trophy room */
            d0 = disparity_at(c->x0, c->y0); d1 = disparity_at(c->x1, c->y1);
            col = kind_colour(c->k, sc);
        } else if (c->k == K_TEXT) {
            d0 = d1 = 0; col = sc->hawk;
        } else {
            /* the object lies on the web: its points keep part of the web's
               slope around its centre, so it has relief instead of being a
               flat card (the hawk and the dragon most of all) */
            /* on the same cone as the web, point by point: an object is as
               deep as the part of the web it covers */
            d0 = disparity_at(c->x0, c->y0); d1 = disparity_at(c->x1, c->y1);
            if (c->k == K_HAWK && hawk_on) { int o = (int)(hawk_d - hawk_t); d0 += o; d1 += o; }
            col = kind_colour(c->k, sc);
        }
#ifdef WW_DEPTHLOG
        { static FILE *df; static int fn; if (!df) df = fopen("/tmp/depth.txt", "w"); if (i == 0) fn++; if (fn == WW_DEPTHLOG) fprintf(df, "%d %d %d %d %d %d %d\n", c->x0, c->y0, c->x1, c->y1, d0, d1, c->k); }
#endif
        if (ww3d_flat) { col = C_GREEN; d0 = d1 = 0; }       /* no wheel: one colour, no relief */
        else {
            /* convergence (menu): the web, everything on it and the tunnel
               moved back or forward by the same amount, so the order of the
               depths stays; the texts and the trophy room (flat, 2D) stay
               on the screen */
            int cv = (c->k == K_TEXT || (room && c->k != K_RAINBOW)) ? 0 : ww3d_conv * CONV_STEP;
            d0 = (d0 + cv) * ww3d_relief / 8; d1 = (d1 + cv) * ww3d_relief / 8;
        }
        emit(t, col, c->x0, c->y0, c->x1, c->y1, d0, d1, z);
    }
    }
    room_shown = room ? room_idx : 0;
}

/* ===================================================================== */
/*  sequencing                                                           */
/* ===================================================================== */
static uint8_t last_buttons = 0;

uint32_t ww3d_rom_crc32(const uint8_t *d)
{
    uint32_t c = 0xffffffffu;
    for (int i = 0; i < 8192; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1)));
    }
    return ~c;
}

int ww3d_stage(void) { return stage; }
int ww3d_title_ready(void) { return title_go; }         /* the console's title page is up */
int ww3d_in_game(void) { return stage == 2 && in_cart_boot; }
int ww3d_in_intro(void) { return stage < 2; }
void ww3d_skip_intro(void) { stage = 2; finale = 0; }
int ww3d_scheme_now(void) { return ww3d_unlocked && ww3d_colours >= 1 && ww3d_colours <= 6 ? ww3d_colours - 1 : 0; }
void ww3d_scheme_levels(int k, uint8_t lev[3][3])
{
    const scheme_t *sc = &SCHEMES[k < 0 ? 0 : k > 5 ? 5 : k];
    const col_t c3[3] = { sc->web, sc->hawk, sc->enemy };
    for (int i = 0; i < 3; i++) { lev[i][0] = (uint8_t)(COL_B(c3[i]) * 16 / 3); lev[i][1] = (uint8_t)(COL_G(c3[i]) * 16 / 3); lev[i][2] = (uint8_t)(COL_R(c3[i]) * 16 / 3); }
}

const uint8_t *ww3d_rom(void);
char ww3d_title[24];        /* the cartridge's title, read from its header ("WEB WARP") */
char ww3d_copy[24];         /* its header's first string, the console's copyright line ('g GCE 1983') */
const uint8_t *ww3d_rom(void) { return g_rom; }
int ww3d_init(const uint8_t *game, unsigned romlen, const uint8_t *bios, psg_out_fn psg)
{
    if (romlen < 8192) return 0;
    { uint32_t c = ww3d_rom_crc32(game);
      if (c != 0x2ee20103u && c != 0x521107c3u) return 0; }   /* Web Wars / Web Warp (1983)(GCE): the same program, one title letter apart */
    if (!bios || (((unsigned)bios[0x1FFE] << 8) | bios[0x1FFF]) < 0xE000u) return 2;
    g_rom = game; g_psg = psg;
    /* the title page's texts, from the cartridge's header (as POLE POSITION
       3D 0.9): nothing of the game written in this program */
    { int n = 0; while (n < (int)sizeof ww3d_title - 1 && !(game[0x11 + n] & 0x80)) { ww3d_title[n] = (char)game[0x11 + n]; n++; } while (n && ww3d_title[n - 1] == ' ') n--; ww3d_title[n] = 0; }   /* "WEB WARP ": the trailing space put the title off centre */
    { int n = 0; while (n < (int)sizeof ww3d_copy - 1 && !(game[n] & 0x80)) { ww3d_copy[n] = (char)game[n]; n++; } while (n && ww3d_copy[n - 1] == ' ') n--; ww3d_copy[n] = 0; }
    memcpy(cart, game, 8192);                  /* the image is used as is */
    rank_slots(game);
    memset(cart + 8192, 0, sizeof cart - 8192);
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
    round_no = rounds_done = 0; room_visits = 0; dealt = 0; was_in_room = 0; end_pending = 0; end_shown = 0;
    stage = 0; finale = 0; title_go = 0;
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
        if (!intro_run(cycles, in)) { stage = 2; hold_buttons = 1; finale = 0;
#ifdef WW_FORCECAP
            fprintf(stderr, "INTRO END at %.1f s\n", cyc_total / 1.5e6);
#endif
        }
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
    if (!dealt && !hold_buttons && (in->buttons & 0x0f)) deal_now();   /* the player starts the game */
    feed_input(hold_buttons ? &none : in);
    last_buttons = in->buttons;
    vecx_emu((long)cycles);
    if (fr_show >= 0 && fr[fr_show].trophy_room) room_time += cycles;
    /* the 20th creature of the game, in the trophy room: once the room
       shows its 20 trophies (the 20th up), 3 s later the colour choice
       opens and is written to the card at once, while the game is paused
       anyway (a tenth of a second of black): kept even if the console is
       switched off before the end of the game */
    {
        static uint32_t full_time = 0;
        if (room_capture && trophies() >= 20 && !ww3d_unlocked && fr_show >= 0 && fr[fr_show].trophy_room && room_shown >= 20) {
            full_time += cycles;
            if (full_time > 4500000u) { ww3d_unlocked = 1; ww3d_save_req = 1; colors_now = 1; full_time = 0;
#ifdef WW_FORCECAP
                fprintf(stderr, "UNLOCK at %.1f s (room %.2f s)\n", cyc_total / 1.5e6, room_time / 1.5e6);
#endif
            }
        } else full_time = 0;
        /* the choice has just opened (the 20th trophy shown in the room):
           as the room gives way to the web, the game is paused on the
           COLORS page, button 4 takes it up again where it was, in the
           colours chosen */
        if (colors_now && fr_show >= 0 && !fr[fr_show].trophy_room && !ww3d_flat) {
            colors_now = 0; stage = 1; finale = 0; intro_colors_page = 1; intro_start(); intro_choose();
#ifdef WW_FORCECAP
            fprintf(stderr, "COLORS PAGE at %.1f s\n", cyc_total / 1.5e6);
#endif
        }
#ifdef WW_FORCECAP
        { static int mx = -1, lastrd = -1; if (room_capture && fr_show >= 0 && fr[fr_show].trophy_room && room_shown > mx) mx = room_shown;
          if (rounds_done != lastrd) { fprintf(stderr, "RD %d maxshown %d trophies %u\n", lastrd, mx, trophies()); lastrd = rounds_done; mx = -1; } }
#endif
    }
}

static void ww3d_optimize(turn_t *t);
void ww3d_compose(turn_t *t)
{
    for (int p = 0; p < PH_N; p++) t->ph[p].n = t->ph[p].nt = t->ph[p].np = t->ph[p].ns = 0;
    if (stage == 0) { if (title_go) intro_title(t, 99); goto out; }
    if (stage == 1) { intro_compose(t); goto out; }
    if (restart_req) {
        /* game over: the program restarts the console; the presentation
           comes again when the cartridge starts */
        round_no = rounds_done = 0; room_visits = 0; dealt = 0; was_in_room = 0; end_pending = 0; end_shown = 0;
        goto out;
    }
    if (fr_show < 0) goto out;
    {
        const cframe_t *f = &fr[fr_show];
        if (f->trophy_room && !was_in_room) room_enter();
        if (!f->trophy_room && was_in_room) room_leave();
        was_in_room = f->trophy_room;
        if (end_pending && !end_shown && !ww3d_flat) {
            /* every combination played (120 creatures): the presentation
               again as the end screen, then the game goes on */
            end_pending = 0; end_shown = 1; finale = 1; stage = 1; intro_colors_page = 0; intro_start();
            intro_compose(t);
            goto out;
        }
        render_game(f, t);
    }
out:
    if (ww_optimize) ww3d_optimize(t);
    for (int p = 0; p < PH_N; p++) ww3d_last_counts[p] = t->ph[p].n;
}

int ww3d_dbg_state(void) { return was_in_room | round_no << 4 | (int)trophies() << 8 | end_pending << 16; }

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
