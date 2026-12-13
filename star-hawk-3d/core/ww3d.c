/* STAR HAWK 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * STAR HAWK 3D - core: emulation glue, capture, classification, depth,
 * colours and the 6-sector stereo renderer. See ww3d.h and docs/ROM-MAP.md.
 * Its common parts are STAR HAWK 3D 0.9's and POLE POSITION 3D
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
/* Star Hawk runs at its own pace, and each wheel turn shows its latest
   picture */
int ww3d_frame_lock = 0;
static int stage = 0;       /* 0 console start + title, 1 presentation, 2 game */
static int title_go = 0;    /* the console's title page (the cartridge's header) is up */
char ww3d_title[24];        /* the cartridge's title, read from its header */
char ww3d_copy[24];         /* the console's copyright line of the cartridge (its header's first string, 'g GCE 1982') */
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

/* depth (the author's rule): what is low on the screen is nearer than what
   is high, and the game's zoom (the scale it draws a ship at: the ship
   grows as it comes nearer) brings a ship further forward. Both are scaled
   by the relief level of the menu, so the zoom's effect grows with it.
   ww_depth_far: the top of the screen, behind it; the bottom as far in
   front. ww_depth_conv_h: the zoom of a ship that comes nearest */
int ww_depth_far    = 3600;   /* the disparity of the top of the screen, behind it */
int ww_depth_near   = 3000;   /* the bottom of the screen, as far in front */
int ww_depth_conv_h = 38;     /* the biggest zoom of a ship (its scale byte), the nearest */
int ww_depth_max    = 3800;   /* clamp, both ways */
#define D_ZOOM  1800          /* what the biggest zoom adds in front of where a ship stands */
#define D_ABOVE  600          /* a ship always this much in front of the landscape under it */
#define D_SIGHT_AHEAD 0       /* the sight: at the depth of what it aims at */
#define SIGHT_REACH 1800      /* how far (beam units) around a ship the sight still aims at it */

/* ===================================================================== */
/*  object categories                                                    */
/* ===================================================================== */
enum { K_LAND, K_CROSS, K_LASER, K_ENEMY, K_TEXT, K_OTHER, K_N };

/* drawing call sites of the original program: the cartridge address of the
   JSR into the system routine that drew (see doc/ROM-MAP.md) */
typedef struct { uint16_t lo, hi; uint8_t k; } site_t;
#define NO_SITE 0xFFFFu            /* a site this version of the game does not have */

/* the five enemy ships: each has its own routine, its own place in RAM
   (position y, x; its scale, the zoom), one drawing of the ship and one of
   its explosion (the debris list $C8F7, at a scale growing by 8 a frame) */
#define N_EN 5
typedef struct {
    uint16_t ship, boom;           /* the JSR that draws the ship, its explosion */
    uint16_t pos, scale;           /* RAM: y, x (signed bytes); the scale (zoom) */
} enemy_t;

typedef struct {
    const char *name;
    uint32_t crc;
    site_t   sites[8];
    uint16_t cart_start;           /* the first instruction after the header */
    enemy_t  en[N_EN];
    uint16_t page_site;            /* the PLAYER / GAME page (Select_Game) */
    uint16_t score_site, timer_site;
    uint16_t msg[5];               /* messages printed alone (none in STAR HAWK: GAME OVER comes over the game) */
    uint16_t over_site;            /* GAME OVER */
} romver_t;

static const romver_t VERSIONS[] = {
    { "STAR HAWK", 0x4DE1F06Bu,
      { { 0x05E7, 0x05FA, K_LAND },                                   /* the landscape, 5 lists ($05F4) */
        { 0x020B, 0x020E, K_CROSS }, { 0x0230, 0x0233, K_CROSS },     /* the sights, players 1 and 2 */
        { 0x026B, 0x026E, K_LASER }, { 0x0280, 0x0283, K_LASER },     /* player 1's two beams */
        { 0x031B, 0x031E, K_LASER }, { 0x0330, 0x0333, K_LASER },     /* player 2's */
        { NO_SITE, NO_SITE, K_OTHER } },
      0x001C,
      { { 0x0648, 0x066A, 0xC885, 0xC888 },
        { 0x06D9, 0x070D, 0xC88D, 0xC890 },
        { 0x0795, 0x07BD, 0xC894, 0xC899 },
        { 0x085B, 0x088B, 0xC89E, 0xC8A8 },
        { 0x098C, 0x09CA, 0xC8AA, 0xC8B1 } },
      0x0022, 0x04F5, 0x055A,
      { NO_SITE, NO_SITE, NO_SITE, NO_SITE, NO_SITE },
      0x00F3 },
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

/* colours, Narrow Escape wheel (the author's choices) */
#define COL_LAND     C_YELLOW     /* the landscape: yellow (the author's choice) */
#define COL_SIGHT    C_GREEN      /* the sight: green, to spare the red sector (the landscape fills it) */
#define COL_LASER    C_WHITE      /* the player's beams */

/* the enemy ships: each in a colour of its own, never two of the same on the
   screen. A colour is drawn at random when a ship appears, among those no
   other ship on the screen has; its explosion keeps it. No red in them: the
   yellow landscape fills the red sector, the narrowest (at most three ships
   are seen at once: the others are blue or cyan, sky blue only for a third
   one besides the red) */
#define N_POOL 3
/* one ship only is red, whatever happens: the one heard when it appears
   (slot 0: it starts at the top, in the middle, and its routine starts the
   sound $C873 at $06A1); the others never take red */
#define RED_SLOT 0
static const col_t ENEMY_POOL[N_POOL] = { C_BLUE, C_CYAN, C_SKY };
static uint8_t  en_col[N_EN];          /* index in ENEMY_POOL */
static uint32_t en_seen[N_EN];         /* the last frame the slot was drawn (0: never) */
static uint8_t  en_boom[N_EN];         /* it was exploding then */
static uint8_t  en_zoom[N_EN];         /* its zoom before it exploded */
static uint32_t en_birth[N_EN];        /* the frame it took its colour */
static uint32_t col_rng = 0x5EED1234u; /* mixed with the console's time: each game draws anew */
static uint32_t fr_count = 1;          /* frames captured (en_seen) */

static void enemy_new_colour(int e)
{
    uint8_t used = 0;
    for (int i = 0; i < N_EN; i++)
        if (i != e && i != RED_SLOT && en_seen[i] && fr_count - en_seen[i] <= 3u) used |= (uint8_t)(1u << en_col[i]);
    uint8_t cand[6]; int n = 0;
    for (uint8_t c = 0; c < N_POOL - 1; c++) if (!(used & (1u << c)) && c != en_col[e]) cand[n++] = c;
    if (!n) for (uint8_t c = 0; c < N_POOL; c++) if (!(used & (1u << c))) cand[n++] = c;
    if (!n) return;
    /* drawn at random, each free colour weighted by the room its sectors of
       the wheel have left (the landscape fills the red and the green):
       every colour still comes, those of full sectors less often */
    int w[6], sum = 0;
    for (int i = 0; i < n; i++) {
        col_t c = ENEMY_POOL[cand[i]];
        int cost = (COL_B(c) ? ww3d_load_q8[0] : 0) + (COL_G(c) ? ww3d_load_q8[1] : 0) + (COL_R(c) ? ww3d_load_q8[2] + 24 : 0);
        w[i] = 640 - cost; if (w[i] < 64) w[i] = 64;
        sum += w[i];
    }
    en_birth[e] = fr_count;
    col_rng ^= (uint32_t)cyc_total * 2654435761u;
    col_rng = col_rng * 1103515245u + 12345u;
    int r = (int)((col_rng >> 8) % (uint32_t)sum), i = 0;
    while (i < n - 1 && r >= w[i]) { r -= w[i]; i++; }
    en_col[e] = cand[i];
}

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* drawing call number in the frame */
    uint16_t site;
    uint8_t type;          /* enemy: its slot */
    uint8_t sc;            /* enemy: its zoom; else the scale of the list */
    uint8_t idx;           /* enemy: its colour (index in ENEMY_POOL) */
    uint8_t pad;
    int16_t key;           /* enemy: where it stands (y, beam units) */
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
static int     cur_en = -1;        /* the enemy being drawn (slot), -1 none */
static uint8_t cur_boom = 0, cur_zoom = 0, cur_col = 0;
static int16_t cur_ey = 0;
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
    if (ww_dump) { fprintf(ww_dump, "F %ld %d %llu\n", fr_no, f->n, cyc_total); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %04X %d %d %d %d %d\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].site, f->s[i].k, f->s[i].type, f->s[i].sc, f->s[i].key, f->s[i].idx); }
    fr_no++;
    if (in_cart_boot) { ww3d_frames++; frames_done++; fr_count++; }
    fr_show = fr_build;
    fr_build ^= 1;
    fr[fr_build].n = 0;
    fr[fr_build].ntx = 0;
    fr[fr_build].ok = 0;
    cur_obj = 0;
}

/* an enemy's routine is about to draw it (JSR at 'pc'): which slot, ship or
   explosion, its zoom and where it stands */
static int enemy_at(unsigned pc)
{
    for (int e = 0; e < N_EN; e++) {
        if (pc != M->en[e].ship && pc != M->en[e].boom) continue;
        uint8_t boom = pc == M->en[e].boom;
        if (!boom) {
            /* a ship that was not on the screen a moment ago, or that has
               exploded since: a new ship, a new colour */
            if (!en_seen[e] || fr_count - en_seen[e] > 3u || en_boom[e]) enemy_new_colour(e);
            en_zoom[e] = (uint8_t)read8_bus(M->en[e].scale);
        } else if (!en_seen[e] || fr_count - en_seen[e] > 3u) {
            enemy_new_colour(e);                     /* (an explosion seen first) */
        }
        /* a ship that came back on the screen with the colour another ship
           on it took meanwhile: the later of the two takes a new one */
        if (e != RED_SLOT) for (int i = 0; i < N_EN; i++)
            if (i != e && i != RED_SLOT && en_seen[i] && fr_count - en_seen[i] <= 2u && en_col[i] == en_col[e] && en_birth[i] <= en_birth[e]) { enemy_new_colour(e); break; }
        en_seen[e] = fr_count; en_boom[e] = boom;
        cur_boom = boom; cur_zoom = en_zoom[e]; cur_col = en_col[e];
        cur_ey = (int16_t)((int8_t)read8_bus(M->en[e].pos) * 128);
        return e;
    }
    return -1;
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
                /* the cartridge starts: the presentation, while it waits there */
                if (stage < 2 || restart_req) { restart_req = 0; stage = ww3d_flat ? 2 : 1; if (stage == 1) intro_start(); }
            }
        } else {
            int e = enemy_at(pc);
            if (e >= 0) cur_en = e;
            else if (site_kind(pc) != K_OTHER || pc == M->score_site || pc == M->timer_site) cur_en = -1;
        }
        return;
    }
    if (pc >= 0xF000 && pc < 0xF100 && in_cart_boot && from < CART_END) {  /* the program restarts the console ($F06C after GAME OVER): as the first start */
        in_cart_boot = 0; restart_req = 1;
        stage = 0; title_go = 0;
        return;
    }
    if (pc == 0xF495) {                      /* Print_Str */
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
    else if (cur_en >= 0 && (cur_site == M->en[cur_en].ship || cur_site == M->en[cur_en].boom)) {
        c->k = K_ENEMY; c->type = (uint8_t)cur_en; c->sc = cur_zoom; c->idx = cur_col; c->key = cur_ey; c->from = cur_boom;
    }
    else c->k = site_kind(cur_site);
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
/* the height on the screen: the top behind the screen, the bottom in front */
static int disparity_y(int y)
{
    float d = (float)(y > 0 ? ww_depth_far : ww_depth_near) * (float)y / 20000.0f;
    if (d > ww_depth_max) d = (float)ww_depth_max;
    if (d < -ww_depth_max) d = (float)-ww_depth_max;
    return (int)d;
}
/* an enemy ship: where it stands, then brought forward by its zoom */
static int disparity_enemy(int y, int zoom)
{
    if (zoom > ww_depth_conv_h) zoom = ww_depth_conv_h;
    float d = (float)disparity_y(y) - (float)D_ABOVE - (float)D_ZOOM * (float)zoom / (float)ww_depth_conv_h;
    if (d < -ww_depth_max) d = (float)-ww_depth_max;
    if (d > ww_depth_max) d = (float)ww_depth_max;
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




/* the texts' colours: the landscape fills the red and green sectors, so the
   score and the time left go to blue; GAME OVER sky blue (blue and some green), at
   full brightness */
static col_t text_colour(unsigned site)
{
    if (site == M->score_site) return C_BLUE;     /* the score */
    if (site == M->timer_site) return C_BLUE;     /* the time left */
    if (site == M->over_site)  return C_CYAN;     /* END: blue and green mixed, both full (one print in each sector: the light of two) */
    return C_BLUE;                                /* PLAYER / GAME page ... */
}

static col_t seg_colour(const cseg_t *c)
{
    switch (c->k) {
    case K_LAND:   return COL_LAND;
    case K_CROSS:  return COL_SIGHT;
    case K_LASER:  return COL_LASER;
    case K_ENEMY:  return c->type == RED_SLOT ? C_RED : ENEMY_POOL[c->idx % N_POOL];    /* an explosion keeps the colour of its ship */
    default:       return C_YELLOW;
    }
}

static void render_game(const cframe_t *f, turn_t *t)
{
    /* printed strings: one raster item each instead of their dots, on the
       screen plane */
    static uint16_t txt_stamp[512]; static uint16_t tstamp = 0; tstamp++;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt;
        if (ww_txtdbg) { fprintf(stderr, "tx site %04X u %04X:", f->tx[ti].site, f->tx[ti].u); for (int q = 0; q < 24; q++) fprintf(stderr, " %02X", read8_bus((unsigned)(f->tx[ti].u + q))); fprintf(stderr, "\n"); }
        txt_stamp[f->tx[ti].obj & 511] = tstamp;        /* its dots are never drawn as lines */
        if (!text_from_dots(f, ti, &tt)) continue;
        unsigned st = f->tx[ti].site;
        tt.prio = 1;
        if (st == M->over_site) tt.z = 127;          /* the end of the game, at full brightness (printed once: printed twice, the wheel ran away on the console) */
        col_t tc = text_colour(st);
        if (st == M->page_site && tt.n && tt.s[0] >= '0' && tt.s[0] <= '9') tc = C_GREEN;
        emit_text(t, ww3d_flat ? C_GREEN : tc, &tt);
    }
    /* the ships' frames on the screen and their depth, for the sight: a
       sight on a ship (or close to it) stands at that ship's depth, and the
       beams end there */
    int ex0[N_EN], ex1[N_EN], ey0[N_EN], ey1[N_EN], ed[N_EN]; uint8_t eon[N_EN] = { 0 };
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k != K_ENEMY || c->type >= N_EN) continue;
        int e = c->type;
        int xa = c->x0 < c->x1 ? c->x0 : c->x1, xb = c->x0 < c->x1 ? c->x1 : c->x0;
        int ya = c->y0 < c->y1 ? c->y0 : c->y1, yb = c->y0 < c->y1 ? c->y1 : c->y0;
        if (!eon[e]) { eon[e] = 1; ex0[e] = xa; ex1[e] = xb; ey0[e] = ya; ey1[e] = yb; ed[e] = disparity_enemy(c->key, c->sc); }
        else { if (xa < ex0[e]) ex0[e] = xa; if (xb > ex1[e]) ex1[e] = xb; if (ya < ey0[e]) ey0[e] = ya; if (yb > ey1[e]) ey1[e] = yb; }
    }
    /* a ship always above the landscape: in front of the landscape at the
       lowest point of the ship (the nearest landscape it covers) */
    for (int e = 0; e < N_EN; e++)
        if (eon[e]) { int lim = disparity_y(ey0[e]) - D_ABOVE; if (ed[e] > lim) ed[e] = lim; if (ed[e] < -ww_depth_max) ed[e] = -ww_depth_max; }
    /* each sight: its centre and its depth */
    int ncr = 0, crx[2] = { 0, 0 }, cry[2] = { 0, 0 }, crd[2] = { 0, 0 };
    for (int i = 0; i < f->n && ncr < 2; ) {
        if (f->s[i].k != K_CROSS) { i++; continue; }
        int ob = f->s[i].obj; long sx = 0, sy = 0; int n = 0;
        while (i < f->n && f->s[i].k == K_CROSS && f->s[i].obj == ob) { sx += (f->s[i].x0 + f->s[i].x1) / 2; sy += (f->s[i].y0 + f->s[i].y1) / 2; n++; i++; }
        int cx = (int)(sx / n), cy2 = (int)(sy / n), best = -1; long bd = 0;
        for (int e = 0; e < N_EN; e++) {
            if (!eon[e]) continue;
            int dx = cx < ex0[e] ? ex0[e] - cx : cx > ex1[e] ? cx - ex1[e] : 0;
            int dy = cy2 < ey0[e] ? ey0[e] - cy2 : cy2 > ey1[e] ? cy2 - ey1[e] : 0;
            if (dx > SIGHT_REACH || dy > SIGHT_REACH) continue;
            long dd = (long)dx * dx + (long)dy * dy;
            if (best < 0 || dd < bd) { best = e; bd = dd; }
        }
        crx[ncr] = cx; cry[ncr] = cy2;
        /* the depth of the space the enemy ships fly in at that height (not
           that of a ship near it): the ships come down and nearer together,
           their zoom growing as they go lower (measured over whole games:
           about 4 at the top third, 12 in the middle, 32 at the bottom).
           The sight and the beams stand where a ship at that height would
           usually be: always above the landscape, coherent with the ships'
           paths */
        (void)best; (void)bd;
        int zt = 14 - cy2 / 1000; if (zt < 0) zt = 0; if (zt > ww_depth_conv_h) zt = ww_depth_conv_h;
        int dfl = disparity_enemy(cy2, zt), lim = disparity_y(cy2) - D_ABOVE;
        if (dfl > lim) dfl = lim;
        crd[ncr] = dfl - D_SIGHT_AHEAD;
        ncr++;
    }
    /* two passes: the sights first (drawn first in their sector, every turn,
       whatever the rest needs), then everything else */
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
        int cn = 0, last_obj = -1;
        for (int i = 0; i < f->n; i++) {
            const cseg_t *c = &f->s[i];
            if ((c->k == K_CROSS) != (pass == 0)) continue;
            if (txt_stamp[c->obj & 511] == tstamp) continue;       /* drawn as text */
            if (c->k == K_TEXT) continue;                          /* a text the capture missed: never as dots */
            int d0, d1;
            col_t col = seg_colour(c);
            switch (c->k) {
            case K_LAND:                                 /* low = near, high = far, along each line */
                d0 = disparity_y(c->y0); d1 = disparity_y(c->y1);
                break;
            case K_LASER:                                /* from the guns, low on the screen, to the sight's depth */
                d0 = disparity_y(c->y0); d1 = disparity_y(c->y1);
                if (ncr) {
                    int k = 0;                           /* the nearer sight */
                    if (ncr > 1 && labs((long)c->x1 - crx[1]) + labs((long)c->y1 - cry[1]) < labs((long)c->x1 - crx[0]) + labs((long)c->y1 - cry[0])) k = 1;
                    long a0 = labs((long)c->x0 - crx[k]) + labs((long)c->y0 - cry[k]), a1 = labs((long)c->x1 - crx[k]) + labs((long)c->y1 - cry[k]);
                    if (a1 <= a0) d1 = crd[k]; else d0 = crd[k];
                }
                break;
            case K_CROSS:                                /* one plane: the depth of the ship it aims at, else of the landscape where it stands */
                if (c->obj != last_obj) { last_obj = c->obj; cn++; }
                d0 = d1 = crd[(cn - 1) & 1];
                break;
            case K_ENEMY:                                /* where it stands, brought forward by its zoom, above the landscape */
                d0 = d1 = c->type < N_EN ? ed[c->type] : disparity_enemy(c->key, c->sc);
                break;
            default:
                d0 = d1 = 0;
                break;
            }
            if (ww3d_flat) { col = C_GREEN; d0 = d1 = 0; }       /* no wheel: one colour, no relief */
            else {
                /* convergence (menu): the whole game moved back or forward
                   by the same amount; then the relief level scales it all,
                   the zoom's share with it */
                int cv = ww3d_conv * CONV_STEP;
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
    const col_t c3[3] = { COL_LASER, C_CYAN, COL_LAND };      /* the beams, an enemy, the landscape */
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
    memset(en_seen, 0, sizeof en_seen); memset(en_boom, 0, sizeof en_boom); cur_en = -1;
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
