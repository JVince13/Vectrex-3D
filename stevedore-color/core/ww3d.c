/* STEVEDORE (COLOR) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * STEVEDORE (COLOR) - core: emulation glue, capture, classification, colours
 * and the 6-sector renderer for the 3D Imager wheel (colour only, no relief:
 * both eyes see the same picture).
 *
 * Any Stevedore build (Graham Toal's game, its Makefile and its variants:
 * one bank of 32K, or two banks switched by PB6 such as STEVEDORE MX) runs
 * untouched in an emulated Vectrex. The program does not depend on
 * addresses inside the build: it finds the game's four shapes (the player's
 * cross, the box, the target cross, the wall square) by their bytes in the
 * image, and the game's own drawing loop tells which shape each vector
 * belongs to:
 *   - every object starts with the integrators zeroed (VIA PCR, CA2 low);
 *   - then the loop reads the first byte (the line count) of the object's
 *     shape: if that byte is the start of one of the four shapes, the object
 *     is that shape; otherwise it is the level's wall outline;
 *   - text is printed by the system's Print_Str ($F495).
 * Colours: the player red, the boxes blue, the target crosses green, a box
 * standing on a target green, the walls yellow (red + green).
 * The emulator core is derived from vecx (GPLv3).
 */
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include "ww3d.h"
#include "vxm_vecx.h"
#include "e6809.h"

int ww_optimize = 1;   /* rewrite the sector lists for speed (picture unchanged) */

/* colours inside this file: 2 bits per wheel colour (0..3) */
typedef uint8_t col_t;
#define RGB(r, g, b) ((col_t)((r) | ((g) << 2) | ((b) << 4)))
#define COL_R(c) ((c) & 3)
#define COL_G(c) (((c) >> 2) & 3)
#define COL_B(c) (((c) >> 4) & 3)
#define C_RED     RGB(3, 0, 0)
#define C_GREEN   RGB(0, 3, 0)
#define C_BLUE    RGB(0, 0, 3)
#define C_MAGENTA RGB(3, 0, 3)
#define C_YELLOW  RGB(3, 3, 0)
#define C_WHITE   RGB(3, 3, 3)
#define C_CYAN    RGB(0, 3, 3)

/* the author's colours */
#define COL_PLAYER   C_RED
#define COL_BOX      C_BLUE
#define COL_TARGET   C_GREEN
#define COL_BOX_HOME C_GREEN      /* a box on a target */
#define COL_WALL     C_YELLOW

int ww3d_relief = 0;        /* no relief in this program (kept for the driver) */
int ww3d_conv = 0;
int ww3d_flat = 0;          /* no wheel: plain 2D game, one colour */
int ww3d_last_counts[PH_N];
uint32_t ww3d_frames;
int ww3d_frame_lock = 0;    /* the game runs at its own speed (50 pictures a second) */
int ww_depth_far = 0, ww_depth_conv_h = 1, ww_depth_max = 0;

extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
extern unsigned e6809_get_u(void);

/* brightness: the coloured filters take much of the light; the game's 0x4F
   lines are raised (x 3/2), the player's 0x7F stays the brightest */
#define Z_SCALE(z) ((z) * 3 / 2 > 127 ? 127 : (z) * 3 / 2)

/* ===================================================================== */
/*  object kinds                                                         */
/* ===================================================================== */
enum { K_WALL, K_PLAYER, K_BOX, K_TARGET, K_TEXT, K_N };

/* the game's shapes (stevedore.c: sq_player, sq_target, sq_box, sq_wall),
   H = 96, W = 106: count, then (mode, dy, dx) triplets */
static const uint8_t SH_PLAYER[] = { 3, 0xFF, 0x5E, 0x6A, 0x00, 0x03, 0x96, 0xFF, 0xA2, 0x69 };
static const uint8_t SH_TARGET[] = { 4, 0x00, 0x30, 0x00, 0xFF, 0x00, 0x6A, 0x00, 0xD0, 0xCF, 0xFF, 0x60, 0x00 };
static const uint8_t SH_BOX[]    = { 7, 0xFF, 0x60, 0x6A, 0xFF, 0x00, 0x96, 0xFF, 0xA0, 0x6A, 0xFF, 0x00, 0x96,
                                     0xFF, 0x60, 0x00, 0x00, 0x00, 0x6A, 0xFF, 0xA0, 0x00 };
static const uint8_t SH_WALL[]   = { 4, 0xFF, 0x60, 0x00, 0xFF, 0x00, 0x6A, 0xFF, 0xA0, 0x00, 0xFF, 0x00, 0x96 };

/* kind of each image byte that starts a shape (0 = none, else kind + 1) */
static uint8_t *shape_tag = 0;
static unsigned long shape_tag_len = 0;
int ww3d_shapes_found[K_N];

/* ===================================================================== */
/*  capture                                                              */
/* ===================================================================== */
typedef struct {
    int16_t x0, y0, x1, y1;
    uint8_t z, k;
    uint16_t obj;          /* object number in the frame */
    uint16_t site;         /* unused (kept for the text code) */
} cseg_t;

#define MAXSEG 1400
typedef struct {
    cseg_t s[MAXSEG];
    int n;
    uint8_t ok;
    struct { uint16_t obj; uint8_t n; char s[24]; } tx[16];
    int ntx;
} cframe_t;

static int fr_build = 0;
static int fr_show = -1;
FILE *ww_dump = 0;
static long fr_no = 0;
static uint8_t cur_k = K_WALL;
static uint16_t cur_obj = 0;
static uint8_t txt_mode = 0;
static psg_out_fn g_psg;

static uint8_t cur_shape = 0;        /* 1: drawn from a shape table (a block), 0: a line of the outer walls */
static void on_zero(void)
{
    if (txt_mode) return;
    cur_obj++; cur_k = K_WALL; cur_shape = 0;
}

static void on_cart_read(unsigned long off)
{
    if (off < shape_tag_len && shape_tag[off]) {
        uint8_t k = (uint8_t)(shape_tag[off] - 1);
        if (k != cur_k) { cur_k = k; cur_obj++; }
        cur_shape = 1;
    }
}

/* 1 once the cartridge's own code runs: its title page (printed by the
   system ROM) is over */
int ww3d_cart_started = 0;
int ww3d_flat_nohold = 0;
/* a solved level: the game shows the finished board for one picture only,
   then goes on to WELL DONE. Here the console stops on that picture and the
   driver keeps it on the screen (4 s), the walls flashing in bright pastel
   colours, then lets the game go on */
extern volatile int vecx_stop;
int ww3d_solved = 0;                 /* 1: held on a solved board (the driver releases it) */
/* the driver stops the console for a page of its own (the "in COLOR" page)
   just as the cartridge starts: nothing of the console is shown after it
   until the cartridge has made two whole pictures of its own (the last
   picture before the stop was the system ROM's title page, and the first
   one after it may be half drawn) */
static int hide_frames = 0;
static cframe_t fr[2];
static int solved_latch = 0;         /* this board was already held */
static int frame_solved(const cframe_t *f);
static void on_pc(unsigned pc, unsigned s)
{
    (void)s;
    pc &= 0xffff;
    if (pc < 0x8000) { txt_mode = 0; ww3d_cart_started = 1; return; }
    if (pc == 0xF495) {                      /* Print_Str (also from Print_Str_d, _yx, _hwyx, Print_List) */
        cframe_t *f = &fr[fr_build];
        txt_mode = 1;
        cur_obj++;
        if (f->ntx < 16) {
            unsigned u = e6809_get_u() & 0xffff; int n = 0;
            while (n < 24) { uint8_t ch = (uint8_t)read8_bus((u + (unsigned)n) & 0xffff); if (ch & 0x80) break; f->tx[f->ntx].s[n++] = (char)ch; }
            f->tx[f->ntx].obj = cur_obj; f->tx[f->ntx].n = (uint8_t)n;
            if (n) f->ntx++;
        }
        return;
    }
    if (pc == 0xF192) {                      /* Wait_Recal: the picture is complete */
        cframe_t *f = &fr[fr_build];
        f->ok = 1;
        if (ww_dump) { fprintf(ww_dump, "F %ld %d\n", fr_no, f->n); for (int i = 0; i < f->n; i++) fprintf(ww_dump, "%d %d %d %d %d %d %d %d\n", f->s[i].x0, f->s[i].y0, f->s[i].x1, f->s[i].y1, f->s[i].z, f->s[i].k, f->s[i].obj, f->s[i].site); }
        fr_no++; ww3d_frames++;
        if (hide_frames > 0) hide_frames--;          /* not shown: see ww3d_hide */
        else fr_show = fr_build;
        fr_build ^= 1;
        if (frame_solved(f)) { if (!solved_latch && !ww3d_flat_nohold) { solved_latch = 1; ww3d_solved = 1; vecx_stop = 1; } }
        else solved_latch = 0;
        fr[fr_build].n = 0; fr[fr_build].ntx = 0; fr[fr_build].ok = 0;
        cur_obj = 0; cur_k = K_WALL; txt_mode = 0;
    }
}

static void add_seg(long x0, long y0, long x1, long y1, unsigned char z)
{
    cframe_t *f = &fr[fr_build];
    if (f->n >= MAXSEG || z == 0) return;
    cseg_t *c = &f->s[f->n++];
    c->x0 = (int16_t)(x0 - ALG_MAX_X / 2);  c->y0 = (int16_t)(ALG_MAX_Y / 2 - y0);
    c->x1 = (int16_t)(x1 - ALG_MAX_X / 2);  c->y1 = (int16_t)(ALG_MAX_Y / 2 - y1);
    c->z = z; c->site = cur_shape;
    c->k = txt_mode ? K_TEXT : cur_k;
    c->obj = cur_obj;
}
/* texts: their dots, as lit; everything else: the whole ramp of a lit vector */
static void on_vec(long x0, long y0, long x1, long y1, unsigned char z) { if (txt_mode) add_seg(x0, y0, x1, y1, z); }
static void on_ramp(long x0, long y0, long x1, long y1, unsigned char z) { if (!txt_mode) add_seg(x0, y0, x1, y1, z); }

static void on_psg(unsigned r, unsigned v)
{
    if (!g_psg || r >= 14) return;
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



/* the cost of a string in the console's raster print, as the driver counts
   it (us), and of a line (about) */
static unsigned text_cost(int n) { return 7u * (unsigned)(n * 22 + 160) * 2u / 3u + 150u; }
#define LINE_COST 45u

typedef struct { int16_t x0, y0, x1, y1; uint8_t k, seen; } objbox_t;

/* every box of the picture on a target (and at least one box) */
static int frame_solved(const cframe_t *f)
{
    static objbox_t ob[1024];
    static uint16_t used[1024]; int nu = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k != K_BOX && c->k != K_TARGET) continue;
        unsigned o = c->obj & 1023;
        int xl = c->x0 < c->x1 ? c->x0 : c->x1, xr = c->x0 < c->x1 ? c->x1 : c->x0;
        int yl = c->y0 < c->y1 ? c->y0 : c->y1, yh = c->y0 < c->y1 ? c->y1 : c->y0;
        objbox_t *b = &ob[o];
        if (!b->seen) { b->seen = 1; b->k = c->k; b->x0 = (int16_t)xl; b->x1 = (int16_t)xr; b->y0 = (int16_t)yl; b->y1 = (int16_t)yh; if (nu < 1024) used[nu++] = (uint16_t)o; }
        else {
            if (xl < b->x0) b->x0 = (int16_t)xl; if (xr > b->x1) b->x1 = (int16_t)xr;
            if (yl < b->y0) b->y0 = (int16_t)yl; if (yh > b->y1) b->y1 = (int16_t)yh;
        }
    }
    int boxes = 0, ok = 1;
    for (int a = 0; a < nu && ok; a++) {
        const objbox_t *b = &ob[used[a]];
        if (b->k != K_BOX) continue;
        boxes++;
        int mx = (b->x1 - b->x0) / 6, my = (b->y1 - b->y0) / 6, home = 0;
        for (int j = 0; j < nu; j++) {
            const objbox_t *tg = &ob[used[j]];
            if (tg->k != K_TARGET) continue;
            int cx = (tg->x0 + tg->x1) / 2, cy = (tg->y0 + tg->y1) / 2;
            if (cx > b->x0 + mx && cx < b->x1 - mx && cy > b->y0 + my && cy < b->y1 - my) { home = 1; break; }
        }
        if (!home) ok = 0;
    }
    for (int a = 0; a < nu; a++) ob[used[a]].seen = 0;
    return ok && boxes > 0;
}

/* a held solved board: SOLVED_FX 0, shown as it is (3 s); 1, a white
   sparkler spark runs along the outer walls in 3 s, from the top right
   corner, clockwise; 2, the outer walls blink three times (4.5 s).
   ww3d_solved_frac (0..1000) is set by the driver */
#ifndef SOLVED_FX
#define SOLVED_FX 2
#endif
int ww3d_solved_frac = 0;
/* how long the board is held: 4.5 s for the blinking walls (2), else 3 s */
int ww3d_solved_ms = SOLVED_FX == 2 ? 4500 : 3000;
#if SOLVED_FX == 2
/* the outer walls: on for 1 s, then off 0.5 s and on 0.5 s three times,
   and on from 3.5 s to the end (4.5 s) */
static int outer_off(void)
{
    int ms = ww3d_solved_frac * ww3d_solved_ms / 1000;
    return (ms >= 1000 && ms < 1500) || (ms >= 2000 && ms < 2500) || (ms >= 3000 && ms < 3500);
}
#endif
static unsigned star_i = 0;
#if SOLVED_FX == 1
static void sparkler(const cframe_t *f, turn_t *t)
{
    /* the outer walls: the lines not drawn from a shape table, in the
       order drawn (one closed line, drawn twice): up to its first return */
    static int16_t px[256], py[256]; int n = 0;
    for (int i = 0; i < f->n && n < 255; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k != K_WALL || c->site) continue;
        if (n == 0) { px[0] = c->x0; py[0] = c->y0; n = 1; }
        else if (abs(c->x0 - px[n - 1]) > 300 || abs(c->y0 - py[n - 1]) > 300) continue;   /* not chained */
        px[n] = c->x1; py[n] = c->y1; n++;
        if (n > 3 && abs(px[n - 1] - px[0]) < 300 && abs(py[n - 1] - py[0]) < 300) break;  /* closed */
    }
    if (n < 3) return;
    int m = n - 1;                                       /* vertices 0..m-1 (closed) */
    /* clockwise (y up: negative area) */
    long area = 0;
    for (int i = 0; i < m; i++) { int j = (i + 1) % m; area += (long)px[i] * py[j] - (long)px[j] * py[i]; }
    int dir = area > 0 ? -1 : 1;
    /* the top right corner: highest, then rightmost */
    int s0 = 0;
    for (int i = 1; i < m; i++) if (py[i] > py[s0] || (py[i] == py[s0] && px[i] > px[s0])) s0 = i;
    float L = 0;
    for (int i = 0; i < m; i++) { int j = (i + 1) % m; L += hypotf((float)(px[j] - px[i]), (float)(py[j] - py[i])); }
    float want = L * (float)ww3d_solved_frac / 1000.0f;
    int a = s0; float x = px[a], y = py[a];
    for (int step = 0; step < m; step++) {
        int b = (a + dir + m) % m;
        float l = hypotf((float)(px[b] - px[a]), (float)(py[b] - py[a]));
        if (want <= l) { float u = l > 0 ? want / l : 0; x = px[a] + (px[b] - px[a]) * u; y = py[a] + (py[b] - py[a]) * u; break; }
        want -= l; a = b; x = px[a]; y = py[a];
    }
    /* the spark: a white-hot core, rays of random length changing every
       picture, and a few sparks flying off */
    static uint32_t seed = 12345u;
    seed ^= star_i * 2654435761u;
    const col_t W = RGB(3, 3, 3);
    for (int r = 0; r < 8; r++) {
        seed = seed * 1103515245u + 12345u;
        float ang = (float)r * 0.7853982f + (float)((seed >> 8) & 255) / 255.0f * 0.6f;
        float len = 250.0f + (float)((seed >> 16) & 1023) * 0.7f;
        emit(t, W, (int)x, (int)y, (int)(x + cosf(ang) * len), (int)(y + sinf(ang) * len), 0, 0, 127);
    }
    for (int r = 0; r < 4; r++) {
        seed = seed * 1103515245u + 12345u;
        float ang = (float)((seed >> 8) & 1023) / 1023.0f * 6.2831853f;
        float d = 700.0f + (float)((seed >> 18) & 511) * 1.6f;
        float sx = x + cosf(ang) * d, sy = y + sinf(ang) * d;
        emit(t, W, (int)sx, (int)sy, (int)(sx + cosf(ang) * 90), (int)(sy + sinf(ang) * 90), 0, 0, 127);
    }
}
#endif

static void render_game(const cframe_t *f, turn_t *t)
{
    /* per object: its kind and bounding box */
    static objbox_t ob[1024];
    static uint16_t used[1024]; int nu = 0;
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        unsigned o = c->obj & 1023;
        int xl = c->x0 < c->x1 ? c->x0 : c->x1, xr = c->x0 < c->x1 ? c->x1 : c->x0;
        int yl = c->y0 < c->y1 ? c->y0 : c->y1, yh = c->y0 < c->y1 ? c->y1 : c->y0;
        objbox_t *b = &ob[o];
        if (!b->seen) { b->seen = 1; b->k = c->k; b->x0 = (int16_t)xl; b->x1 = (int16_t)xr; b->y0 = (int16_t)yl; b->y1 = (int16_t)yh; if (nu < 1024) used[nu++] = (uint16_t)o; }
        else {
            if (xl < b->x0) b->x0 = (int16_t)xl; if (xr > b->x1) b->x1 = (int16_t)xr;
            if (yl < b->y0) b->y0 = (int16_t)yl; if (yh > b->y1) b->y1 = (int16_t)yh;
        }
    }
    /* a box is home when the centre of a target cross lies inside it */
    static uint8_t home[1024];
    for (int a = 0; a < nu; a++) {
        objbox_t *b = &ob[used[a]];
        home[used[a]] = 0;
        if (b->k != K_BOX) continue;
        int mx = (b->x1 - b->x0) / 6, my = (b->y1 - b->y0) / 6;
        for (int j = 0; j < nu; j++) {
            const objbox_t *tg = &ob[used[j]];
            if (tg->k != K_TARGET) continue;
            int cx = (tg->x0 + tg->x1) / 2, cy = (tg->y0 + tg->y1) / 2;
            if (cx > b->x0 + mx && cx < b->x1 - mx && cy > b->y0 + my && cy < b->y1 - my) { home[used[a]] = 1; break; }
        }
    }

    /* load of each wheel colour (blue, green, red), for placing the texts */
    unsigned load[3] = { 0, 0, 0 };
    for (int i = 0; i < f->n; i++) {
        const cseg_t *c = &f->s[i];
        if (c->k == K_TEXT) continue;
        col_t col = c->k == K_PLAYER ? COL_PLAYER : c->k == K_TARGET ? COL_TARGET
                  : c->k == K_BOX ? (home[c->obj & 1023] ? COL_BOX_HOME : COL_BOX) : COL_WALL;
        if (COL_B(col)) load[0] += LINE_COST;
        if (COL_G(col)) load[1] += LINE_COST;
        if (COL_R(col)) load[2] += LINE_COST;
    }

    /* printed strings: one raster item each, both eyes, on the screen. Each
       one in a single colour, the least busy one (red first, then green,
       then blue on a tie): the texts of a page spread over the colours */
    static uint16_t txt_obj[16]; int ntxt = 0;
    for (int ti = 0; ti < f->ntx; ti++) {
        text_t tt; int kind = K_TEXT, site = 0;
        if (!text_from_dots(f, ti, &tt, &kind, &site)) continue;
        if (ntxt < 16) txt_obj[ntxt++] = f->tx[ti].obj;
        tt.prio = 1;
        tt.z = (uint8_t)Z_SCALE(tt.z);
        col_t tc;
        if (ww3d_flat) tc = C_GREEN;
        else {
            int ch = 2;
            if (load[1] < load[ch]) ch = 1;
            if (load[0] < load[ch]) ch = 0;
            load[ch] += text_cost(tt.n);
            tc = ch == 0 ? C_BLUE : ch == 1 ? C_GREEN : C_RED;
        }
        emit_text(t, tc, &tt);
    }

    /* two passes: the player's cross first (drawn first in its sector, every
       turn), then everything else */
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1) for (int p = 0; p < PH_N; p++) t->ph[p].np = t->ph[p].ns = t->ph[p].n;
        for (int i = 0; i < f->n; i++) {
            const cseg_t *c = &f->s[i];
            if ((c->k == K_PLAYER) != (pass == 0)) continue;
            int skip = 0;
            for (int q = 0; q < ntxt; q++) if (txt_obj[q] == c->obj) { skip = 1; break; }
            if (skip) continue;                          /* drawn as text */
#if SOLVED_FX == 2
            if (ww3d_solved && c->k == K_WALL && !c->site && outer_off()) continue;
#endif
            col_t col;
            switch (c->k) {
            case K_PLAYER: col = COL_PLAYER; break;
            case K_TARGET: col = COL_TARGET; break;
            case K_BOX:    col = home[c->obj & 1023] ? COL_BOX_HOME : COL_BOX; break;
            case K_TEXT:   col = C_GREEN; break;         /* dots of a string not recognised */
            default:       col = COL_WALL; break;
            }
            if (ww3d_flat) col = C_GREEN;
            emit(t, col, c->x0, c->y0, c->x1, c->y1, 0, 0, Z_SCALE(c->z));
        }
    }
    for (int a = 0; a < nu; a++) ob[used[a]].seen = 0;
#if SOLVED_FX == 1
    if (ww3d_solved && !ww3d_flat) sparkler(f, t);
#endif
    if (ww3d_solved) star_i++;
}

void ww3d_hide(void) { fr_show = -1; hide_frames = 2; }

/* the driver: the solved board has been shown long enough */
void ww3d_release(void) { ww3d_solved = 0; vecx_stop = 0; }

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

int ww3d_stage(void) { return 2; }
int ww3d_title_ready(void) { return 1; }
int ww3d_in_game(void) { return 1; }
int ww3d_in_intro(void) { return 0; }
void ww3d_skip_intro(void) { }
void ww3d_allow_frame(void) { }
int ww3d_waiting(void) { return 0; }

void ww3d_wheel_levels(int w, uint8_t lev[3][3])
{
    (void)w;
    const col_t c3[3] = { COL_WALL, COL_BOX, COL_PLAYER };
    for (int i = 0; i < 3; i++) { lev[i][0] = (uint8_t)(COL_B(c3[i]) * 16 / 3); lev[i][1] = (uint8_t)(COL_G(c3[i]) * 16 / 3); lev[i][2] = (uint8_t)(COL_R(c3[i]) * 16 / 3); }
}

static int find_shapes(const uint8_t *img, unsigned long len)
{
    static const struct { const uint8_t *p; unsigned n; uint8_t k; } SH[] = {
        { SH_PLAYER, sizeof SH_PLAYER, K_PLAYER }, { SH_TARGET, sizeof SH_TARGET, K_TARGET },
        { SH_BOX, sizeof SH_BOX, K_BOX }, { SH_WALL, sizeof SH_WALL, K_WALL },
    };
    free(shape_tag);
    shape_tag = calloc(len, 1); shape_tag_len = shape_tag ? len : 0;
    memset(ww3d_shapes_found, 0, sizeof ww3d_shapes_found);
    if (!shape_tag) return 0;
    for (unsigned s = 0; s < sizeof SH / sizeof SH[0]; s++)
        for (unsigned long a = 0; a + SH[s].n <= len; a++)
            if (img[a] == SH[s].p[0] && !memcmp(img + a, SH[s].p, SH[s].n)) { shape_tag[a] = (uint8_t)(SH[s].k + 1); ww3d_shapes_found[SH[s].k]++; }
    return ww3d_shapes_found[K_PLAYER] && ww3d_shapes_found[K_BOX] && ww3d_shapes_found[K_TARGET];
}

/* game = any Stevedore build: 32K or less (one bank), or two banks of 32K
   (64K) switched by PB6; a 128K image holds bank 0 then bank 1 (its last
   two quarters are copies of bank 1, as STEVEDORE MX's) */
int ww3d_init(const uint8_t *game, unsigned romlen, const uint8_t *bios, psg_out_fn psg)
{
    ww3d_cart_started = 0; ww3d_solved = 0; solved_latch = 0; vecx_stop = 0;
    if (romlen < 64 || romlen > 131072u) return 0;
    if (!find_shapes(game, romlen)) return 0;
    if (!bios || (((unsigned)bios[0x1FFE] << 8) | bios[0x1FFF]) < 0xE000u) return 2;
    g_psg = psg;
    memset(cart, 0, sizeof cart);
    memcpy(cart, game, romlen < 32768u ? romlen : 32768u);
    cart_big = game; cart_big_len = romlen;
    memcpy(rom, bios, 8192);
    font_init(rom);
    e6809_pc_hook = on_pc;
    vec_hook = on_vec;
    ramp_hook = on_ramp;
    psg_hook = on_psg;
    cart_read_hook = on_cart_read;
    zero_hook = on_zero;
    vecx_reset();
    /* a warm start (the console's own flag, $CBFE = $7321, as after the reset
       button): its VECTREX screen is skipped, the cartridge's title page
       comes at once */
    vecx_ram()[0x3FE] = 0x73; vecx_ram()[0x3FF] = 0x21;
    fr_show = -1; fr[0].n = fr[1].n = fr[0].ntx = fr[1].ntx = 0;
    cur_obj = 0; cur_k = K_WALL; txt_mode = 0;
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
    if (ww3d_solved) return;          /* held on a solved board */
    feed_input(in);
    vecx_emu((long)cycles);
}

static void ww3d_optimize(turn_t *t);
void ww3d_compose(turn_t *t)
{
    for (int p = 0; p < PH_N; p++) t->ph[p].n = t->ph[p].nt = t->ph[p].np = t->ph[p].ns = 0;
    if (fr_show >= 0) render_game(&fr[fr_show], t);
    if (ww_optimize) ww3d_optimize(t);
    for (int p = 0; p < PH_N; p++) ww3d_last_counts[p] = t->ph[p].n;
}

int ww3d_dbg_state(void) { return (int)(ww3d_frames & 0xffff) | 2 << 16; }

/* ===================================================================== */
/*  drawing order (FORTRESS OF NARZOD (IN 3D)'s)                              */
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
