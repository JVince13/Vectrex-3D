/* POLAR RESCUE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * font.c - the Vectrex's own 5x7 character set, read from the console's
 * system ROM and turned into strokes once at start-up.
 *
 * The console draws its texts as raster lines with the shift register,
 * which cannot be redrawn reliably through the wheel's colour sectors. Here
 * every glyph becomes a few straight strokes that follow its pixels exactly
 * (horizontal and vertical runs first, then diagonals, then single dots),
 * so texts keep the console's look but are drawn as ordinary vectors.
 * GPLv3.
 */
#include <string.h>
#include <stdlib.h>
#include "ww3d.h"

#define FONT_ADDR 0xF9F4          /* character table in the system ROM */
#define NCH 0x50                  /* characters $20..$6F */
#define MAXS 24

typedef struct { int8_t c0, r0, c1, r1; } stroke_t;
static stroke_t strokes[NCH][MAXS];
static uint8_t nstrokes[NCH];

static int px(const uint8_t *g, int c, int r)
{
    if (c < 0 || c > 7 || r < 0 || r > 6) return 0;
    return (g[r] >> (7 - c)) & 1;
}

const uint8_t *ww3d_bios;
void font_init(const uint8_t *bios)
{
    ww3d_bios = bios;
    memset(nstrokes, 0, sizeof nstrokes);
    for (int ch = 0; ch < NCH; ch++) {
        uint8_t g[7], cov[7] = { 0 };
        for (int r = 0; r < 7; r++) g[r] = bios[FONT_ADDR - 0xE000 + r * NCH + ch];
        int n = 0;
        /* runs in four directions: horizontal, vertical, two diagonals */
        static const int DIR[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { -1, 1 } };
        for (int d = 0; d < 4; d++) {
            int dc = DIR[d][0], dr = DIR[d][1];
            for (int r = 0; r < 7; r++)
                for (int c = 0; c < 8; c++) {
                    if (!px(g, c, r) || px(g, c - dc, r - dr)) continue;   /* run start */
                    int len = 1;
                    while (px(g, c + dc * len, r + dr * len)) len++;
                    if (len < 2) continue;
                    /* diagonals only when they bring an uncovered pixel */
                    int news = 0;
                    for (int k = 0; k < len; k++)
                        if (!((cov[r + dr * k] >> (7 - (c + dc * k))) & 1)) news++;
                    /* a length-2 diagonal (a single corner, both its pixels
                       already lit by two straight strokes that only touch
                       corner-to-corner) is kept even with no new pixel: on
                       the real screen two such pixels show joined, but two
                       thin strokes stopping short of each other leave a gap
                       (seen in "C" and "R"). A longer, fully redundant
                       diagonal is still dropped. */
                    if (d >= 2 && news == 0 && len > 2) continue;
                    if (n < MAXS) {
                        strokes[ch][n].c0 = (int8_t)c; strokes[ch][n].r0 = (int8_t)r;
                        strokes[ch][n].c1 = (int8_t)(c + dc * (len - 1));
                        strokes[ch][n].r1 = (int8_t)(r + dr * (len - 1));
                        n++;
                    }
                    for (int k = 0; k < len; k++) cov[r + dr * k] |= (uint8_t)(0x80 >> (c + dc * k));
                }
        }
        for (int r = 0; r < 7; r++)                 /* single dots */
            for (int c = 0; c < 8; c++)
                if (px(g, c, r) && !((cov[r] >> (7 - c)) & 1) && n < MAXS) {
                    strokes[ch][n].c0 = strokes[ch][n].c1 = (int8_t)c;
                    strokes[ch][n].r0 = strokes[ch][n].r1 = (int8_t)r;
                    n++;
                }
        nstrokes[ch] = (uint8_t)n;
    }
}

int font_glyph_count(int c)
{
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c < 0x20 || c >= 0x20 + NCH) return 0;
    return nstrokes[c - 0x20];
}

void font_text(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z)
{
    for (; *s; s++, x += cw) {
        int c = (unsigned char)*s;          /* $60-$6F: the console's special glyphs */
        if (c < 0x20 || c >= 0x20 + NCH) continue;
        const stroke_t *st = strokes[c - 0x20];
        for (int k = 0; k < nstrokes[c - 0x20]; k++) {
            int x0 = x + st[k].c0 * pw, y0 = y - st[k].r0 * ph;
            int x1 = x + st[k].c1 * pw, y1 = y - st[k].r1 * ph;
            dl_add(&t->ph[PH_OF(0, chan)], x0 + disp / 2, y0, x1 + disp / 2, y1, z);
            dl_add(&t->ph[PH_OF(1, chan)], x0 - disp / 2, y0, x1 - disp / 2, y1, z);
        }
    }
}

/* ---- the panel's digits ------------------------------------------------ */
/* Drawn as vector digits, each a path or two on a grid 4 wide and 6 high
   (the console's dot glyphs, one stroke per run of dots, made thin bars on
   the console and cost a move almost every stroke: the panel took most of
   the green and the red). Other characters: the console's glyphs.
   Each path: points (column, row from the top), ended by -1 */
static const int8_t DIG[11][18] = {                       /* -1 ends a path, -2 the digit */
    { 0,0, 4,0, 4,6, 0,6, 0,0, -1, -2 },                     /* 0 */
    { 2,0, 2,6, -1, -2 },                                    /* 1 */
    { 0,0, 4,0, 4,3, 0,3, 0,6, 4,6, -1, -2 },                /* 2 */
    { 0,0, 4,0, 4,6, 0,6, -1, 0,3, 4,3, -1, -2 },            /* 3 */
    { 0,0, 0,3, 4,3, -1, 4,0, 4,6, -1, -2 },                 /* 4 */
    { 4,0, 0,0, 0,3, 4,3, 4,6, 0,6, -1, -2 },                /* 5 */
    { 4,0, 0,0, 0,6, 4,6, 4,3, 0,3, -1, -2 },                /* 6 */
    { 0,0, 4,0, 4,6, -1, -2 },                               /* 7 */
    { 0,3, 0,0, 4,0, 4,6, 0,6, 0,3, 4,3, -1, -2 },           /* 8 */
    { 4,3, 0,3, 0,0, 4,0, 4,6, 0,6, -1, -2 },                /* 9 */
    { 2,6, -1, -2 },                                         /* . (a dot) */
};
void font_digits(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z)
{
    for (; *s; s++, x += cw) {
        int c = (unsigned char)*s, g = c >= '0' && c <= '9' ? c - '0' : c == '.' ? 10 : -1;
        if (g < 0) { char one[2] = { (char)c, 0 }; font_text(t, chan, one, x, y, cw, pw * 4 / 5, ph, disp, z); continue; }
        const int8_t *d = DIG[g];
        int i = 0;
        while (d[i] != -2) {
            int px = d[i], py = d[i + 1]; i += 2;
            if (d[i] == -1) {                        /* a single point: a dot */
                int X = x + px * pw, Y = y - py * ph;
                dl_add(&t->ph[PH_OF(0, chan)], X + disp / 2, Y, X + disp / 2, Y, z);
                dl_add(&t->ph[PH_OF(1, chan)], X - disp / 2, Y, X - disp / 2, Y, z);
            }
            while (d[i] >= 0) {
                int qx = d[i], qy = d[i + 1]; i += 2;
                int X0 = x + px * pw, Y0 = y - py * ph, X1 = x + qx * pw, Y1 = y - qy * ph;
                dl_add(&t->ph[PH_OF(0, chan)], X0 + disp / 2, Y0, X1 + disp / 2, Y1, z);
                dl_add(&t->ph[PH_OF(1, chan)], X0 - disp / 2, Y0, X1 - disp / 2, Y1, z);
                px = qx; py = qy;
            }
            i++;                                     /* the path's -1 */
        }
    }
}

/* ---- raster text (Web Warp (in 3D)'s way) ------------------------------------ */

uint8_t ww3d_font_row(const uint8_t *bios, char c, int r)
{
    int code = (unsigned char)c;
    if (!bios || r < 0 || r > 6) return 0;
    if (code >= 'a' && code <= 'z') code -= 32;
    if (code < 0x20 || code > 0x6f) return 0;
    return bios[FONT_ADDR - 0xE000 + r * NCH + (code - 0x20)];
}

int ww3d_text_fast;
int ww3d_text_prio;
int ww3d_text_rowsel;
/* 1: texts as raster items, drawn on the PiTrex by Malban's own raster print
   (the PiTrex menu's: works on the console); 0: as strokes (they wobble) */
int ww3d_raster_text = 1;
void dl_text(turn_t *t, const uint8_t lev[3], const char *s, int nchars, int x, int y,
             int cw, int ch, int fill, int rows, int d, int z)
{
    int n = (int)strlen(s); if (nchars < n) n = nchars;
    if (n <= 0) return;
    if (n > 23) n = 23;
    if (!ww3d_raster_text) {
        if (rows <= 0) return;
        char buf[24]; memcpy(buf, s, (size_t)n); buf[n] = 0;
        int pw = cw / 9, ph = ch / 7;
        for (int c = 0; c < 3; c++) {
            if (!lev[c]) continue;
            int zz = z * lev[c] / 16; if (zz > 127) zz = 127;
            for (int b = 0; b < (fill > 1 ? 3 : 1); b++)          /* solid letters: 3 strokes side by side */
                font_text(t, c, buf, x + b * pw / 3, y - ph / 2, cw, pw, ph, d, zz);
        }
        return;
    }
    for (int p = 0; p < PH_N; p++) {
        int l = lev[PH_CHAN(p)];
        if (!l) continue;
        dlist_t *L = &t->ph[p];
        if (L->nt >= MAXTEXT) continue;
        int sh = PH_EYE(p) ? -d / 2 : d / 2;
        text_t *o = &L->t[L->nt++];
        o->x = (int16_t)(x + sh); o->y = (int16_t)y; o->d = (int16_t)sh;
        o->cw = (int16_t)cw; o->ch = (int16_t)ch;
        int zz = z * l / 16; if (zz > 127) zz = 127;
        o->z = (uint8_t)zz; o->rows = (uint8_t)rows; o->fill = (uint8_t)(fill < 1 ? 1 : fill);
        o->n = (uint8_t)n; o->fast = (uint8_t)(ww3d_text_fast != 0); o->prio = (uint8_t)(ww3d_text_prio != 0); o->again = 0; o->rowsel = (uint8_t)ww3d_text_rowsel; memcpy(o->s, s, (size_t)n); o->s[n] = 0;
    }
}

/* hosts (pictures, simulations): the same dots as short lines */
void ww3d_text_to_lines(dlist_t *d, const uint8_t *bios)
{
    for (int i = 0; i < d->nt; i++) {
        const text_t *t = &d->t[i];
        float ph = t->ch / 7.0f, pw = t->cw / 18.0f;
        for (int k = 0; k < t->n; k++)
            for (int r = 0; r < 7; r++) {
                if (k == t->n - 1 && r >= t->rows) break;
                if ((t->rowsel == 1 && (r & 1)) || (t->rowsel == 2 && !(r & 1)) || (t->rowsel == 3 && r % 3)) continue;   /* the rows of the other colour */
                uint8_t bits = ww3d_font_row(bios, t->s[k], r);
                for (int b = 0; b < 8; ) {
                    if (!(bits & (0x80 >> b))) { b++; continue; }
                    int e = b; while (e < 8 && (bits & (0x80 >> e))) e++;
                    for (int f = 0; f < t->fill && d->n < MAXLINES; f++) {
                        float y = t->y - (r + (t->fill > 1 ? (f + 0.5f) / t->fill : 0.5f)) * ph;
                        line_t *l = &d->l[d->n++];
                        l->x0 = (int16_t)(t->x + k * t->cw + b * pw); l->x1 = (int16_t)(t->x + k * t->cw + e * pw - pw * 0.35f);
                        l->y0 = l->y1 = (int16_t)y; l->z = t->z;
                    }
                    b = e;
                }
            }
    }
    d->nt = 0;
}

/* the same console letters as font_text, for a whole message (STAR SHIP
   3D's READY CAPTAIN, SECTOR...), its strokes in the order that moves the
   beam least */
void font_text_rows(turn_t *t, int chan, const char *s, int x, int y, int cw, int pw, int ph, int disp, int z)
{
    typedef struct { int16_t x0, y0, x1, y1; int16_t key, kx; } ms_t;
    static ms_t m[400];
    int n = 0;
    for (int xi = x; *s; s++, xi += cw) {
        int c = (unsigned char)*s;
        if (c < 0x20 || c >= 0x20 + NCH) continue;
        const stroke_t *st = strokes[c - 0x20];
        for (int k = 0; k < nstrokes[c - 0x20] && n < 400; k++) {
            int r = st[k].r0 < st[k].r1 ? st[k].r0 : st[k].r1;
            m[n].x0 = (int16_t)(xi + st[k].c0 * pw); m[n].y0 = (int16_t)(y - st[k].r0 * ph);
            m[n].x1 = (int16_t)(xi + st[k].c1 * pw); m[n].y1 = (int16_t)(y - st[k].r1 * ph);
            m[n].key = (int16_t)r;
            m[n].kx = (int16_t)(m[n].x0 < m[n].x1 ? m[n].x0 : m[n].x1);
            n++;
        }
    }
    /* order: each stroke from the end of the last one, the nearest first
       (reversed when its other end is nearer): within a letter the strokes
       mostly follow on without a move; READY CAPTAIN's 97 strokes, row by
       row, took 5.6 ms, too long for the blue sector */
    static uint8_t used[400];
    memset(used, 0, (size_t)n);
    int cx = -32768, cy = 32767;                 /* start: top left */
    for (int done = 0; done < n; done++) {
        int best = -1, rev = 0; long bd = 0x7fffffffL;
        for (int i = 0; i < n; i++) {
            if (used[i]) continue;
            long d0 = labs((long)m[i].x0 - cx) + labs((long)m[i].y0 - cy);
            long d1 = labs((long)m[i].x1 - cx) + labs((long)m[i].y1 - cy);
            if (d0 < bd) { bd = d0; best = i; rev = 0; }
            if (d1 < bd) { bd = d1; best = i; rev = 1; }
        }
        used[best] = 1;
        int x0 = m[best].x0, y0 = m[best].y0, x1 = m[best].x1, y1 = m[best].y1;
        if (rev) { int tx = x0, ty = y0; x0 = x1; y0 = y1; x1 = tx; y1 = ty; }
        dl_add(&t->ph[PH_OF(0, chan)], x0 + disp / 2, y0, x1 + disp / 2, y1, z);
        dl_add(&t->ph[PH_OF(1, chan)], x0 - disp / 2, y0, x1 - disp / 2, y1, z);
        cx = x1; cy = y1;
    }
}

/* ---- stroke letters (launch message, alerts) ------------------------------
   Its three lines of dots did not fit in the blue sector at 22 turns a
   second: these letters, 2 to 5 strokes each on a grid 4 wide and 6 high,
   do. Paths of points (column, row from the top), -1 ends a path, -2 the
   letter */
static const int8_t *letter_path(int c)
{
    static const int8_t A[] = { 0,6, 0,0, 4,0, 4,6, -1, 0,3, 4,3, -1, -2 };
    static const int8_t B[] = { 3,3, 3,0, 0,0, 0,6, 4,6, 4,3, 0,3, -1, -2 };
    static const int8_t G[] = { 4,0, 0,0, 0,6, 4,6, 4,3, 2,3, -1, -2 };
    static const int8_t K[] = { 0,0, 0,6, -1, 4,0, 0,3, 4,6, -1, -2 };
    static const int8_t C[] = { 4,0, 0,0, 0,6, 4,6, -1, -2 };
    static const int8_t D[] = { 0,0, 0,6, 3,6, 4,3, 3,0, 0,0, -1, -2 };
    static const int8_t E[] = { 4,0, 0,0, 0,6, 4,6, -1, 0,3, 3,3, -1, -2 };
    static const int8_t F[] = { 4,0, 0,0, 0,6, -1, 0,3, 3,3, -1, -2 };
    static const int8_t H[] = { 0,0, 0,6, -1, 4,0, 4,6, -1, 0,3, 4,3, -1, -2 };
    static const int8_t I[] = { 2,0, 2,6, -1, -2 };
    static const int8_t L[] = { 0,0, 0,6, 4,6, -1, -2 };
    static const int8_t M[] = { 0,6, 0,0, 2,3, 4,0, 4,6, -1, -2 };
    static const int8_t N[] = { 0,6, 0,0, 4,6, 4,0, -1, -2 };
    static const int8_t O[] = { 0,0, 4,0, 4,6, 0,6, 0,0, -1, -2 };
    static const int8_t P[] = { 0,6, 0,0, 4,0, 4,3, 0,3, -1, -2 };
    static const int8_t R[] = { 0,6, 0,0, 4,0, 4,3, 0,3, 4,6, -1, -2 };
    static const int8_t S[] = { 4,0, 0,0, 0,3, 4,3, 4,6, 0,6, -1, -2 };
    static const int8_t T[] = { 0,0, 4,0, -1, 2,0, 2,6, -1, -2 };
    static const int8_t U[] = { 0,0, 0,6, 4,6, 4,0, -1, -2 };
    static const int8_t Y[] = { 0,0, 2,3, 4,0, -1, 2,3, 2,6, -1, -2 };
    switch (c) {
    case 'A': return A; case 'B': return B; case 'C': return C; case 'D': return D; case 'E': return E;
    case 'F': return F; case 'G': return G; case 'H': return H; case 'K': return K; case 'I': return I; case 'L': return L; case 'M': return M;
    case 'N': return N; case 'O': return O; case 'P': return P; case 'R': return R; case 'S': return S;
    case 'T': return T; case 'U': return U; case 'Y': return Y; default: return 0;
    }
}
void font_letters(turn_t *t, int chan, const char *s, int n, int x, int y, int adv, int cw, int ch, int disp, int z)
{
    int pw = cw / 5, ph = ch / 7;               /* 4 columns; 6 rows in the 7 of the dots; 'adv' from one letter to the next */
    for (int i = 0; i < n && s[i]; i++, x += adv) {
        const int8_t *p = letter_path((unsigned char)s[i]);
        if (!p) continue;
        while (*p != -2) {
            int px = p[0], py = p[1]; p += 2;
            while (*p >= 0) {
                int x0 = x + px * pw, y0 = y - py * ph, x1 = x + p[0] * pw, y1 = y - p[1] * ph;
                dl_add(&t->ph[PH_OF(0, chan)], x0 + disp / 2, y0, x1 + disp / 2, y1, z);
                dl_add(&t->ph[PH_OF(1, chan)], x0 - disp / 2, y0, x1 - disp / 2, y1, z);
                px = p[0]; py = p[1]; p += 2;
            }
            p++;                                  /* the -1 */
        }
    }
}
