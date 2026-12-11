/* WEB WARS 3D/WEB WARP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * intro.c - the presentation of WEB WARS 3D/WEB WARP 3D, as FORTRESS OF NARZOD 3D's
 * (the two share it; this copy only changes the title).
 *
 *  0. (ww3d.c) while the wheel comes up to speed: WEB WARP in blue on the
 *     upper quarter line, the console's own letters (intro_title); it
 *     stays above the "in 3D" animation;
 *  1. "in" then "3D", Web Warp 3D's animation: traced small and behind the
 *     screen, it grows and comes out towards the player, grows its depth
 *     and turns once, its front face red while it turns, the rest blue.
 *     The relief follows the zoom;
 *  2. "AND" / "IN" / COLOR, each letter of COLOR in its own colour of the
 *     wheel: C red, O yellow, L green, O blue, R pink, coming out of the
 *     screen.
 * The sound of 1 is the original "in 3D" jingle (square arpeggio while
 * "in" is written, bass line and high answer while "3D" is traced, a
 * rising sweep while it zooms, then three voices that wander and come
 * together on a D major chord, held, then fading), on the 3 voices of
 * the console's sound chip.
 * Timing: ticks of 1/24.4 s of game time, whatever the wheel speed.
 * Any button goes straight to the game. GPLv3.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef WW_TEST2
#define WW_SIGN "TEST - 2 = 20"
#else
#define WW_SIGN "3D BY J.VINCE"
#endif
#include <string.h>
#include "intro.h"

static psg_out_fn psg;
void intro_init(psg_out_fn p) { psg = p; }

#define TICK_CYC  61475u
static uint32_t acc;
static int tick;
static int last_sound_tick;
static float ft;                     /* tick + its fraction, at composition */
static uint8_t last_buttons;
/* the COLORS page, after the presentation, once the colour choice is open
   (20 creatures delivered in one game): as POLE POSITION 3D's DISPLAY page */
int intro_colors_page = 0;            /* set by ww3d.c before intro_start: the page may be shown */
static int choosing, csel, last_jy;

/* timeline (ticks of 1/24.4 s): the reference animation ("in 3D",
   in3d.html), second for second */
#define T_IN      7                  /* 0.3 s  "in" is written ...      */
#define T_IN1     34                 /* 1.4 s  ... done                 */
#define T_3D      41                 /* 1.7 s  "3D" is traced ...       */
#define T_3D1     88                 /* 3.6 s  ... done                 */
#define T_SWEEP   93                 /* 3.8 s  rising sweep starts      */
#define T_ZOOM    112                /* 4.6 s  "3D" comes to the player */
#define T_ZOOM1   168                /* 6.9 s                           */
#define T_DEPTH   176                /* 7.2 s  the back face is born at the centre and comes to its place */
#define T_DEPTH1  229                /* 9.4 s                           */
#define T_ROT     234                /* 9.6 s  the logo sways ...       */
#define T_ROT1    354                /* 14.5 s ... and stops            */
#define T_END1    390                /* 16 s                            */
#define T_AND     (T_END1 + 4)
#define T_IN2     (T_END1 + 21)
#define T_COLOR   (T_END1 + 34)
#define T_END2    (T_END1 + 250)
/* what COLOR's letters do once written:
     0  flat, they stay to the end (the presentation as it first was)
     3  in relief (front, back and edges): each one, as soon as it is
        written, spins about a vertical axis; all stop together, facing,
        when the last one (R) has made its 3 turns; then a shine sweeps the
        word (Konami style) and a spark flashes at the R's top right corner
   (the "blown away" and "bowling ball" versions are kept aside in
   ww3d_versions/intro_envol_1600.c and intro_bowling_1630.c) */
#define COLOR_FX  3
#define T_SPIN0(i)  (T_COLOR + (i) * 12 + 10)        /* letter i written: it starts spinning */
#define T_SPIN1     (T_SPIN0(4) + 54)                /* all stop: R has made 2 turns in 2.2 s */
#define T_SHINE0    (T_SPIN1 + 8)                    /* the shine sweeps the word ... */
#define T_SHINE1    (T_SHINE0 + 20)                  /* ... in 0.8 s */
#define T_SPARK0    (T_SHINE1 - 2)                   /* then the spark ... */
#define T_SPARK1    (T_SPARK0 + 14)                  /* ... 0.6 s */

/* logo (Web Warp 3D's own values are for its own, smaller "3D"; Narzod's
   logo is meant to come further out of the screen) */
#define SCAL1     74.0f
#define SCAL_FAR  26.0f
#define D_FAR     700.0f
#define HMAX      12.0f
#define ZOFF      (-10.0f)
#define PARX      (1.0f / 8.0f)
#define U7F       127.0f

/* colours: levels 0..16 in blue, green, red */
typedef struct { uint8_t b, g, r; } col_t;
static const col_t C_BLUE = { 16, 0, 0 }, C_RED = { 0, 0, 16 }, C_GREEN = { 0, 16, 0 },
                   C_YELLOW = { 0, 12, 16 }, C_PINK = { 8, 3, 16 }, C_WHITE = { 16, 16, 16 };

typedef struct { float y, x; } pt_t;
static pt_t logo[24], inpt[11];
static int built;
static const uint8_t PFRONT[] = {
    0,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8A,0x8B,0x80,
    12,0x8D,0x8E,0x8F,0x90,0x91,0x8C,
    18,0x93,0x94,0x95,0x96,0x97,0x92, 0x40 };
static uint8_t PBACK[sizeof PFRONT], PEDGE[24 * 2 + 1];
static const uint8_t PIN[] = { 0,0x81, 2,0x83, 4,0x85, 6,0x87,0x88,0x89,0x8A, 0x40 };

static void build(void)
{
    static const float C3[12][2] = {{0,0},{6,0},{6,10},{0,10},{0,8},{4,8},{4,6},{1,6},{1,4},{4,4},{4,2},{0,2}};
    static const float DO[6][2]  = {{0,0},{4.5f,0},{6,1.5f},{6,8.5f},{4.5f,10},{0,10}};
    static const float DI[6][2]  = {{2,2},{3.6f,2},{4,2.4f},{4,7.6f},{3.6f,8},{2,8}};
    static const float IN[11][2] = {{0.5f,0},{0.5f,0.7f},{0.5f,2},{0.5f,6},{2.2f,6},{2.2f,2},{2.2f,3.2f},{3.2f,2},{4.3f,2},{5.2f,3},{5.2f,6}};
    const float K = 11, KI = 9;
    int n = 0;
    for (int i = 0; i < 12; i++, n++) { logo[n].y = roundf((5 - C3[i][1]) * K); logo[n].x = roundf((C3[i][0] - 6.75f) * K); }
    for (int i = 0; i < 6; i++, n++)  { logo[n].y = roundf((5 - DO[i][1]) * K); logo[n].x = roundf((DO[i][0] + 7.5f - 6.75f) * K); }
    for (int i = 0; i < 6; i++, n++)  { logo[n].y = roundf((5 - DI[i][1]) * K); logo[n].x = roundf((DI[i][0] + 7.5f - 6.75f) * K); }
    for (int i = 0; i < 11; i++) { inpt[i].y = roundf((3 - IN[i][1]) * KI); inpt[i].x = roundf((IN[i][0] - 2.85f) * KI); }
    for (unsigned i = 0; i < sizeof PFRONT; i++) {
        uint8_t v = PFRONT[i];
        PBACK[i] = (v == 0x40) ? 0x40 : (uint8_t)((v & 0x80) | ((v & 0x3f) + 32));
    }
    for (int i = 0; i < 24; i++) { PEDGE[2 * i] = (uint8_t)i; PEDGE[2 * i + 1] = (uint8_t)(0x80 | (i + 32)); }
    PEDGE[48] = 0x40;
    built = 1;
}

/* ---- output -------------------------------------------------------------- */
static turn_t *T;
static void line(col_t c, float x0, float y0, float x1, float y1, float d0, float d1, int z)
{
    const uint8_t lev[3] = { c.b, c.g, c.r };
    for (int ch = 0; ch < 3; ch++) {
        if (!lev[ch]) continue;
        int zz = z * lev[ch] / 16;
        dl_add(&T->ph[ch], (int)lrintf(x0 + d0 / 2), (int)lrintf(y0), (int)lrintf(x1 + d1 / 2), (int)lrintf(y1), zz);
        dl_add(&T->ph[3 + ch], (int)lrintf(x0 - d0 / 2), (int)lrintf(y0), (int)lrintf(x1 - d1 / 2), (int)lrintf(y1), zz);
    }
}

/* text in the console's own letters (strokes taken from its font), centred
   on cx; cw = cell width, ph = pixel height; bold = extra offset strokes,
   on top of the stroke traced twice at its own place (steadier, no shape
   change: C and R of COLOR want that without the offset "stylised" look) */
static void text(col_t c, const char *s, int n, float cx, float cy, float cw, float ph, float d, int z, int bold)
{
    const uint8_t lev[3] = { c.b, c.g, c.r };
    int len = (int)strlen(s); if (n > len) n = len;
    if (n <= 0) return;
    char buf[32]; memcpy(buf, s, (size_t)n); buf[n] = 0;
    float pw = cw / 9;
    float x0 = cx - (len * cw - 4 * pw) / 2;
    for (int ch = 0; ch < 3; ch++) {
        if (!lev[ch]) continue;
        int zz = z * lev[ch] / 16;
        font_text(T, ch, buf, (int)x0, (int)(cy + ph * 3.5f), (int)cw, (int)pw, (int)ph, (int)d, zz);
        for (int b = 1; b <= bold; b++)
            font_text(T, ch, buf, (int)(x0 + b * pw / 3), (int)(cy + ph * 3.5f), (int)cw, (int)pw, (int)ph, (int)d, zz);
    }
}

/* path ($00+i move, $80+i draw, $40 end), at most 'lim' segments (<0: all)
   then frac/16 of the next one */
static void path(col_t c, const uint8_t *p, const float *px, const float *py, const float *pd,
                 int lim, int frac, int z)
{
    float cx = 0, cy = 0, cd = 0; int have = 0;
    for (; *p != 0x40; p++) {
        int i = *p & 0x3f;
        if (*p & 0x80) {
            if (lim == 0) {
                if (frac && have) {
                    float f = frac / 16.0f;
                    line(c, cx, cy, cx + (px[i] - cx) * f, cy + (py[i] - cy) * f, cd, cd + (pd[i] - cd) * f, z);
                }
                return;
            }
            if (have) line(c, cx, cy, px[i], py[i], cd, pd[i], z);
            if (lim > 0) lim--;
        }
        cx = px[i]; cy = py[i]; cd = pd[i]; have = 1;
    }
}

/* ---- the original "in 3D" jingle on the AY-3-8912 ------------------------ */
static void snd(unsigned r, unsigned v) { if (psg) psg(r, v); }
static void period(int ch, double hz)
{
    int p = (int)(93750.0 / hz + 0.5); if (p < 1) p = 1; if (p > 4095) p = 4095;
    snd((unsigned)(2 * ch), (unsigned)(p & 0xFF)); snd((unsigned)(2 * ch + 1), (unsigned)(p >> 8));
}
static double hz(double m) { return 440.0 * pow(2.0, (m - 69) / 12.0); }
static void vol(int ch, int v) { snd((unsigned)(8 + ch), (unsigned)(v < 0 ? 0 : v > 15 ? 15 : v)); }

/* the reference's sound, on its own timeline */
#define S_ARP0   T_IN                 /* 16 notes, 0.075 s apart, while "in" is written */
#define S_BASS0  T_3D                 /* 8 bass notes 0.25 s apart + 4 high notes, while "3D" is traced */
#define S_SW0    T_SWEEP              /* rising sweep 110 -> 880 Hz ... */
#define S_SW1    (T_ZOOM1 + 2)        /* ... until the zoom ends */
#define S_FIN0   T_ZOOM               /* wandering voices ... */
#define S_FIN1   (T_DEPTH1 - 7)       /* ... together on the D chord 0.3 s before the back face is in place */
#define S_HOLD   (T_DEPTH1 + 39)      /* held 1.6 s, then fading 2.6 s */
#define S_END    (T_DEPTH1 + 102)

/* the end of AND IN COLOR (the "in 3D" jingle itself is not touched): a
   light rising glide while the shine sweeps the word, then a crystal "ting"
   (E7 and B7) as the spark flashes, dying away */
static void sfx_color(int k)
{
#if COLOR_FX == 3
    if (k == T_SHINE0) snd(7, 0x38);                              /* 3 tones, no noise */
    if (k >= T_SHINE0 && k < T_SHINE1) {
        float u = (float)(k - T_SHINE0) / (T_SHINE1 - T_SHINE0);
        period(0, 1200.0 + 1800.0 * u); vol(0, (int)(9 - 6 * u));
    } else if (k == T_SHINE1) vol(0, 0);
    if (k >= T_SPARK0 && k < T_SPARK0 + 30) {
        int t = k - T_SPARK0;
        if (t == 0) { period(1, hz(100)); period(2, hz(107)); }       /* E7, B7 */
        vol(1, 13 - t * 13 / 30); vol(2, 9 - t * 9 / 12);
    } else if (k == T_SPARK0 + 30) { vol(1, 0); vol(2, 0); }
#else
    (void)k;
#endif
}

static void jingle(int k)
{
    static const int ARP[16] = { 60,64,67,72,62,65,69,74,64,67,71,76,67,72,76,79 };
    static const int BASS[8] = { 36,36,43,41,38,38,45,43 };
    static const int HIGH[4] = { 79,81,84,86 };
    static const float START[3] = { 233.0f, 377.0f, 301.0f };   /* where the voices wander from */
    static const int CHORD[3] = { 38, 57, 66 };                  /* D2, A3, F#4: D major */
    if (k == 0) { snd(7, 0x38); vol(0, 0); vol(1, 0); vol(2, 0); }   /* 3 tones, no noise */
    /* 1. arpeggio while "in" is written (voice A) */
    if (k >= S_ARP0 && k < S_ARP0 + 30) {
        int i = (k - S_ARP0) * 10 / 18;                 /* 1.83 ticks per note */
        if (i < 16) { period(0, hz(ARP[i])); vol(0, ((k - S_ARP0) * 10 % 18) < 9 ? 12 : 7); }
        else vol(0, 0);
    }
    /* 2. bass (voice B) and high answer (voice C) while "3D" is traced */
    if (k >= S_BASS0 && k < S_BASS0 + 52) {
        int b = k - S_BASS0, i = b * 10 / 61, pos = b * 10 % 61;   /* 6.1 ticks per note */
        if (i < 8) { if (pos < 10) period(1, hz(BASS[i])); vol(1, pos < 33 ? 13 : 0); }
        else vol(1, 0);
        int h = (b * 10 - 29) / 122, hp = (b * 10 - 29) % 122;     /* every 0.5 s from 0.12 s */
        if (b * 10 >= 29 && h < 4) { if (hp < 10) period(2, hz(HIGH[h])); vol(2, hp < 73 ? 9 - hp / 10 : 0); }
        else vol(2, 0);
    }
    /* 3. rising sweep (voice A) while the logo zooms */
    if (k >= S_SW0 && k < S_SW1) {
        float u = (float)(k - S_SW0) / (S_SW1 - S_SW0);
        period(0, 110.0 * pow(8.0, u));
        float up = (float)(T_ZOOM - S_SW0) / (S_SW1 - S_SW0);
        vol(0, (int)(3 + 7 * (u < up ? u / up : (1 - u) / (1 - up))));
    } else if (k == S_SW1) vol(0, 0);
    /* 4. final: voices B, C (and A after the sweep) wander, then glide
          together onto the D major chord, held, then fading */
    if (k >= S_FIN0 && k < S_END) {
        for (int v = 0; v < 3; v++) {
            if (v == 0 && k < S_SW1) continue;          /* voice A still sweeping */
            double f;
            if (k < S_FIN1) {
                float u = (float)(k - S_FIN0) / (S_FIN1 - S_FIN0);
                double w = START[v] * (1.0 + 0.12 * sin(k * (0.21 + 0.07 * v) + v));   /* wandering */
                double target = hz(CHORD[v]);
                double e = u * u * (3 - 2 * u);
                f = exp(log(w) * (1 - e) + log(target) * e);
            } else f = hz(CHORD[v]);
            period(v, f);
            int lv;
            if (k < T_DEPTH) lv = 2 + (int)(5.0f * (k - S_FIN0) / (T_DEPTH - S_FIN0));
            else if (k < S_FIN1) lv = 7 + (int)(7.0f * (k - T_DEPTH) / (S_FIN1 - T_DEPTH));
            else if (k < S_HOLD) lv = 14;
            else lv = 14 - (k - S_HOLD) * 14 / (S_END - S_HOLD);
            vol(v, v == 0 ? lv + 1 : lv);                /* the low D a little stronger */
        }
    }
    if (k == S_END) { vol(0, 0); vol(1, 0); vol(2, 0); }
}
static void silence(void) { vol(0, 0); vol(1, 0); vol(2, 0); snd(7, 0x3F); }

/* ---- screens -------------------------------------------------------------- */
#define Q_Y 10250.0f                   /* upper quarter line */
#define TITLE_CW 1116.0f
#define TITLE_PH 175.0f

/* the title, as the console prints (raster), in blue, a little brighter
   than the animation under it */
static void rtext(col_t c, const char *str, float cx, float cy, float cw, float ch, int fill,
                  int nchars, int rows, float d, int z);
static void title(int nchars)
{
    ww3d_text_fast = 1;
    rtext(C_BLUE, ww3d_title, 0, Q_Y, 1150, 1225, 1, nchars, 7, 0, 127);
    ww3d_text_fast = 0;
}

/* the cartridge's title page, as the console shows it (and as for
   FORTRESS OF NARZOD 3D): WEB WARP in blue, the copyright line under it in
   green ('g' is the console's (c) sign), each centred, flat, while the
   cartridge's own tune plays */
void intro_title(turn_t *t, int nchars)
{
    T = t;
    /* printed exactly like the cartridge's PLAYER page, which shows on the
       console: same size, full brightness, no "fast" mark */
    ww3d_text_fast = 0;
    rtext(C_BLUE, ww3d_title, 0, 2600, 1440, 1400, 1, nchars, 7, 0, 127);
    rtext(C_GREEN, ww3d_copy, 0, -2600, 1152, 1050, 1, nchars, 7, 0, 127);   /* both read in the cartridge's header */
}

/* ---- screen 1: "in 3D", the reference animation ------------------------
   "in" is written; "3D" is traced on the screen's plane, then comes towards
   the player (perspective: it grows as it comes); then its back face is
   born at the centre (at infinity) and comes forward to its place behind
   the front, while the edges grow from the back's corners to the front's;
   then the whole logo sways a little and settles. Perspective towards the
   centre of the screen, and the stereo depth of every point follows its
   distance: the front pops out of the screen, the back joins it. */
#define RK     (0.6f / 13.5f)          /* grid unit */
#define RZ0    1.0f                    /* the screen's plane */
#define RZ1    0.45f                   /* where the front ends, nearer */
#define RDEPTH 0.2f                    /* front to back */
#define RU     15000.0f                /* half the screen, beam units */
#define RDMAX  2500.0f                 /* stereo: disparity of a point at infinity */
static const float R3[12][2] = { {0,0},{6,0},{6,10},{0,10},{0,8},{4,8},{4,6},{1,6},{1,4},{4,4},{4,2},{0,2} };
static const float RDO[6][2] = { {0,0},{4.5f,0},{6,1.5f},{6,8.5f},{4.5f,10},{0,10} };
static const float RDI[6][2] = { {2,2},{3.6f,2},{4,2.4f},{4,7.6f},{3.6f,8},{2,8} };
static const float RIN[4][5][2] = {
    { {0.5f,0},{0.5f,0.7f} }, { {0.5f,2},{0.5f,6} }, { {2.2f,6},{2.2f,2} },
    { {2.2f,3.2f},{3.2f,2},{4.3f,2},{5.2f,3},{5.2f,6} } };
static const int RIN_N[4] = { 2, 2, 2, 5 };

static float rseg(int a, int b) { float u = (ft - (float)a) / (float)(b - a); return u < 0 ? 0 : u > 1 ? 1 : u; }   /* smooth time (see intro_compose) */
static float rease(float t) { return t <= 0 ? 0 : t >= 1 ? 1 : t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2; }

typedef struct { float x, y, d; } rp_t;          /* screen point and its disparity */
static float r_ca = 1, r_sa = 0, r_cp = 1, r_sp = 0, r_pz = 1; static int r_rot;
static rp_t rproj(float x, float y, float z)      /* grid point (x right, y DOWN) at depth z */
{
    float X = x, Y = y, Z = z;
    if (r_rot) {
        float dz = z - r_pz;
        X = x * r_ca + dz * r_sa; Z = -x * r_sa + dz * r_ca;
        Y = y * r_cp - Z * r_sp; Z = y * r_sp + Z * r_cp;
        Z += r_pz;
    }
    if (Z < 0.05f) Z = 0.05f;
    rp_t p = { X / Z * RU, -Y / Z * RU, RDMAX * (Z - RZ0) / Z };
    return p;
}
static void rline(col_t c, rp_t a, rp_t b, int z)
{
    /* a line with an end well off the screen is left out (COLOR's letters
       leave the screen side by side this way) */
    if (fabsf(a.x) > 18500 || fabsf(b.x) > 18500 || fabsf(a.y) > 18500 || fabsf(b.y) > 18500) return;
    line(c, a.x, a.y, b.x, b.y, a.d, b.d, z);
}
/* a polyline traced up to 'frac' of its length; a bright dot at the tip */
static void rpoly(col_t c, const rp_t *p, int n, int closed, float frac, int z)
{
    if (frac <= 0) return;
    int m = closed ? n + 1 : n;
    float L = 0;
    for (int i = 1; i < m; i++) L += hypotf(p[i % n].x - p[i - 1].x, p[i % n].y - p[i - 1].y);
    float rem = L * frac;
    for (int i = 1; i < m && rem > 0; i++) {
        rp_t a = p[i - 1], b = p[i % n];
        float l = hypotf(b.x - a.x, b.y - a.y), f = l > 0 ? rem / l : 1;
        if (f >= 1) { rline(c, a, b, z); rem -= l; continue; }
        rp_t t = { a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.d + (b.d - a.d) * f };
        rline(c, a, t, z);
        rp_t t2 = { t.x + 60, t.y, t.d }; rline(c, t, t2, 127);   /* the beam's tip (a short dash: a zero-length line confuses the beam tracking) */
        return;
    }
}

/* a closed contour drawn from f0 to f1 of its length (0..1) */
static void rarc(col_t c, const rp_t *p, int n, float f0, float f1, int z)
{
    if (f1 <= f0) return;
    float L = 0;
    for (int i = 1; i <= n; i++) L += hypotf(p[i % n].x - p[i - 1].x, p[i % n].y - p[i - 1].y);
    float a0 = L * f0, a1 = L * f1, pos = 0;
    for (int i = 1; i <= n; i++) {
        rp_t a = p[i - 1], b = p[i % n];
        float l = hypotf(b.x - a.x, b.y - a.y);
        float s0 = a0 - pos, s1 = a1 - pos;            /* the wanted part, along this side */
        pos += l;
        if (l <= 0 || s1 <= 0 || s0 >= l) continue;
        if (s0 < 0) s0 = 0; if (s1 > l) s1 = l;
        rp_t u = { a.x + (b.x - a.x) * s0 / l, a.y + (b.y - a.y) * s0 / l, a.d + (b.d - a.d) * s0 / l };
        rp_t v = { a.x + (b.x - a.x) * s1 / l, a.y + (b.y - a.y) * s1 / l, a.d + (b.d - a.d) * s1 / l };
        rline(c, u, v, z);
    }
}

/* the red edging (tried 29 Nov; the previous screen1 is kept in
   ww3d_versions_intro_before_liseret.c): once the two faces have come
   together and stopped, a red edging runs round the "3" (from its top left
   corner, to the right, down and back up), then round the "D" (both its
   contours at once), in 2 s, on the front face only (the back face and
   the edges stay blue) */
#define T_LIS0    T_DEPTH1
#define T_LIS1    (T_DEPTH1 + 49)
/* the contours are stored from their top left corner (y grows downwards
   there), going right first: the edging follows them as they are */
static const int LIS_START[3] = { 0, 0, 0 };
/* how much of contour c is red: the 3 in the first second, the D's two
   contours together in the next */
static float lis_red(int c)
{
    float u = rseg(T_LIS0, T_LIS1) * 2 - (c ? 1 : 0);
    return u < 0 ? 0 : u > 1 ? 1 : u;
}
static void face(const rp_t *P, int n, int start, float red, int z)
{
    rp_t Q[12];
    for (int i = 0; i < n; i++) Q[i] = P[(start + i) % n];
    rarc(C_RED, Q, n, 0, red, z);
    rarc(C_BLUE, Q, n, red, 1, z);
}

static void screen1(void)
{
    /* where the logo is */
    float zF = RZ0 + (RZ1 - RZ0) * rease(rseg(T_ZOOM, T_ZOOM1));
    float wB = rease(rseg(T_DEPTH, T_DEPTH1)) / (RZ1 + RDEPTH);     /* 0: the back face at infinity */
    float zB = wB > 1e-4f ? 1 / wB : 1e4f;
    float s = rseg(T_ROT, T_ROT1);
    float ang = sinf(s * 6.2831853f) * 0.38f * sinf(s * 3.1415927f);
    float pit = sinf(s * 6.2831853f) * 0.12f * sinf(s * 3.1415927f);
    r_rot = s > 0 && s < 1; r_pz = zF + RDEPTH / 2;
    r_ca = cosf(ang); r_sa = sinf(ang); r_cp = cosf(pit); r_sp = sinf(pit);

    /* "in": written, then kept above "3D" as it grows */
    float fh = 5 * RK / zF, inY = (fh + 0.26f > 0.36f ? fh + 0.26f : 0.36f) * RU, sc = 0.035f * RU;
    if (inY + 3 * sc > Q_Y - 800) inY = Q_Y - 800 - 3 * sc;   /* stays under WEB WARP */
    float fin = inY - 3 * sc < (fh + 0.03f) * RU ? 0 : rseg(T_IN, T_IN1);   /* no room left: "3D" took it */
    for (int i = 0; i < 4 && fin > 0; i++) {
        float f = fin * 4 - i; if (f <= 0) break; if (f > 1) f = 1;
        rp_t p[5];
        for (int j = 0; j < RIN_N[i]; j++) { p[j].x = (RIN[i][j][0] - 2.85f) * sc; p[j].y = inY - (RIN[i][j][1] - 3) * sc; p[j].d = 0; }
        rpoly(C_BLUE, p, RIN_N[i], 0, f, 115);
    }
    if (tick < T_3D) return;

    /* the three outlines of "3D", centred */
    const float (*cont[3])[2] = { R3, RDO, RDI };
    const int cn[3] = { 12, 6, 6 };
    const float cx[3] = { 0, 7.5f, 7.5f };
    rp_t F[3][12], B[3][12];
    for (int c = 0; c < 3; c++)
        for (int i = 0; i < cn[c]; i++) {
            float x = (cont[c][i][0] + cx[c] - 6.75f) * RK, y = (cont[c][i][1] - 5) * RK;
            F[c][i] = rproj(x, y, zF);
            B[c][i] = rproj(x, y, zB);
        }

    /* the back face and the edges (blue) */
    float fe = rseg(T_DEPTH, T_DEPTH1);
    if (fe > 0 && wB > 1e-4f) {
        float p = rease(fe);
        int zb = (int)(95 * (wB * (RZ1 + RDEPTH) * 1.4f > 1 ? 1 : wB * (RZ1 + RDEPTH) * 1.4f));
        for (int c = 0; c < 3; c++) rpoly(C_BLUE, B[c], cn[c], 1, 1, zb < 30 ? 30 : zb);   /* the back face stays blue */
        /* the edges join the two faces' corners at once, whole, and light
           up little by little as the back face comes forward: their glow
           takes the place of their run towards the back (the edges that
           grew from the front, versions/intro_avant_aretes_lumineuses.c;
           from the back, versions/intro_avant_aretes_inverses.c) */
        int ze = (int)(110 * p);
        if (ze >= 6)
            for (int c = 0; c < 3; c++)
                for (int i = 0; i < cn[c]; i++) rline(C_BLUE, F[c][i], B[c][i], ze);
    }
    /* the front face: traced contour after contour; red once it sways */
    float fd = rseg(T_3D, T_3D1);
    for (int c = 0; c < 3; c++) {
        float f = fd * 3 - c; if (f <= 0) break; if (f > 1) f = 1;
        if (f < 1) rpoly(C_BLUE, F[c], cn[c], 1, f, 115);
        else face(F[c], cn[c], LIS_START[c], lis_red(c), 115);
    }
}

/* raster text (Web Warp 3D's text()), centred on (cx, cy) */
static void rtext(col_t c, const char *str, float cx, float cy, float cw, float ch, int fill,
                  int nchars, int rows, float d, int z)
{
    const uint8_t lev[3] = { c.b, c.g, c.r };
    float x0 = cx - ((float)strlen(str) - 1 + 8.0f / 18) * cw / 2;
    dl_text(T, lev, str, nchars, (int)lrintf(x0), (int)lrintf(cy + ch / 2), (int)lrintf(cw), (int)lrintf(ch),
            fill, rows, (int)lrintf(d), z);
}

/* "AND" / "IN" / COLOR.
   Every text here is printed by the console's raster routine, and what
   decides whether a page shows steadily is how much each colour sector has
   to print: a sector that cannot print all of its texts in its own time
   drops some of them every other turn (the flicker that was seen).
   So the page is built for the time each sector has:
     - AND and IN in green only (the green sector is the widest);
     - COLOR as few strings as possible: one per colour level, the letters
       of other colours left as blanks (a blank costs almost nothing, a
       separate string costs a whole run of seven rows);
     - two passes per pixel row (solid letters), and no letter drawn row
       by row: each letter appears whole, one every quarter second. */
static void cstr(int chan, int lev, const char *w, float x0, float y, float cw, float ch, float d)
{
    char buf[8]; int a = -1, b = -1;
    for (int i = 0; w[i]; i++) { buf[i] = w[i]; if (w[i] != ' ') { if (a < 0) a = i; b = i; } }
    if (a < 0) return;
    buf[b + 1] = 0;
    uint8_t L[3] = { 0, 0, 0 }; L[chan] = (uint8_t)lev;
    dl_text(T, L, buf + a, 99, (int)lrintf(x0 + a * cw), (int)lrintf(y + ch / 2), (int)lrintf(cw), (int)lrintf(ch), 1, 7, (int)lrintf(d), 127);
}

static void screen2(void)
{
    const float D_COLOR = -900;
    static const col_t GRN = { 0, 16, 0 };
    /* "AND" on top, flat; "IN" half way down to COLOR (whose top is at
       y = 100) and half way in relief between them (COLOR is at -1500) */
    /* written one letter after the other: A, N, D, then I, N (0.2 s each) */
    if (tick >= T_AND) rtext(GRN, "AND", 0, 12500, 1200, 1050, 1, 1 + (tick - T_AND) / 5, 7, 0, 127);
    if (tick >= T_IN2) rtext(GRN, "IN", 0, 6300, 1200, 1050, 1, 1 + (tick - T_IN2) / 5, 7, -750, 127);
    if (tick < T_COLOR) return;
    /* COLOR: big block letters in vectors (the style of "3D"), each in its
       colour, traced one after the other (0.4 s each, 0.1 s apart), coming
       out of the screen. Vectors, not raster text: a few lines per letter,
       whatever their size */
    static const float LC_[][2] = { {0,0},{6,0},{6,2},{2,2},{2,8},{6,8},{6,10},{0,10} };
    static const float LO_[][2] = { {0,0},{6,0},{6,10},{0,10} };
    static const float LOi[][2] = { {2,2},{4,2},{4,8},{2,8} };
    static const float LL_[][2] = { {0,0},{2,0},{2,8},{6,8},{6,10},{0,10} };
    static const float LR_[][2] = { {0,0},{6,0},{6,6},{4.6f,6},{6,10},{4,10},{2.6f,6},{2,6},{2,10},{0,10} };
    static const float LRi[][2] = { {2,2},{4,2},{4,4},{2,4} };
    struct { const float (*o)[2]; int no; const float (*h)[2]; int nh; col_t c; } L[5] = {
        { LC_, 8, 0, 0,   { 0, 0, 16 } },          /* C red    */
        { LO_, 4, LOi, 4, { 0, 14, 16 } },         /* O yellow */
        { LL_, 6, 0, 0,   { 0, 16, 0 } },          /* L green  */
        { LO_, 4, LOi, 4, { 16, 0, 0 } },          /* O blue   */
        { LR_, 10, LRi, 4, { 9, 0, 16 } } };       /* R pink   */
    const float U = 520, step = 8 * U, xl = -(4 * step + 6 * U) / 2, yc = -2500, D = -1500;
#if COLOR_FX == 3
    static const col_t WHITE = { 16, 16, 16 };
    float shine = -1e9f;                                    /* x of the shine, if it is on */
    if (tick >= T_SHINE0 && tick < T_SHINE1) {
        float u = (ft - T_SHINE0) / (T_SHINE1 - T_SHINE0);
        shine = xl - 2500 + u * (4 * step + 6 * U + 5000);
    }
#endif
    for (int i = 0; i < 5; i++) {
        float f = (ft - T_COLOR - i * 12) / 10.0f;
        if (f <= 0) break;
        if (f > 1) f = 1;
        rp_t P[10], H[4];
        for (int j = 0; j < L[i].no; j++) { P[j].x = xl + i * step + L[i].o[j][0] * U; P[j].y = yc + (5 - L[i].o[j][1]) * U; P[j].d = D; }
        for (int j = 0; j < L[i].nh; j++) { H[j].x = xl + i * step + L[i].h[j][0] * U; H[j].y = yc + (5 - L[i].h[j][1]) * U; H[j].d = D; }
        float fo = L[i].nh ? f * 1.5f : f, fh = L[i].nh ? f * 3 - 2 : 0;   /* outline, then the hole */
#if COLOR_FX == 3
        if (f >= 1) {
            /* written: in relief, and spinning about its vertical axis.
               Letter i makes 3 + (4 - i) turns, all ending together facing
               the player (slow start, slow end) */
            /* fewer turns than at first (C 4 ... R 2, was 7 ... 3): the picture
               changes 22 times a second (once per turn of the disc), and at
               50 degrees per picture the eye no longer saw a rotation */
            static const uint8_t TURNS[5] = { 4, 3, 3, 2, 2 };
            float u = (ft - T_SPIN0(i)) / (float)(T_SPIN1 - T_SPIN0(i));
            if (u < 0) u = 0; if (u > 1) u = 1;
            float th = 6.2831853f * (float)TURNS[i] * (u * u * (3 - 2 * u));
            float c = cosf(th), sn = sinf(th);
            float cx = xl + i * step + 3 * U;
            /* the letters' thickness: thin, the two faces almost one on the
               other (was 2 U, 1040; now 0.4 U, about 210) */
            const float TH = 0.2f * U;
            rp_t F[2][10], B[2][10];
            const float (*src[2])[2] = { L[i].o, L[i].h }; int nn[2] = { L[i].no, L[i].nh };
            for (int g = 0; g < 2; g++)
                for (int j = 0; j < nn[g]; j++)
                    for (int side = 0; side < 2; side++) {
                        float x = src[g][j][0] * U - 3 * U, y = (5 - src[g][j][1]) * U, z = side ? TH : -TH;   /* front: -TH (nearer) */
                        float X = x * c + z * sn, Z = -x * sn + z * c;
                        float pz = 1.0f / (1.0f + Z / 14000.0f);                      /* a little perspective */
                        rp_t q = { cx + X * pz, yc + y * pz, D + 1.2f * Z };          /* the far side less out */
                        if (side) B[g][j] = q; else F[g][j] = q;
                    }
            for (int g = 0; g < 2; g++) {
                if (!nn[g]) continue;
                rpoly(L[i].c, F[g], nn[g], 1, 1, 127);                               /* front */
                /* back and edges only while the letter is turned: face on,
                   the back lies on the front (thin letters) and the edges
                   are dots - lines for nothing */
                if (sn > 0.12f || sn < -0.12f) {
                    rpoly(L[i].c, B[g], nn[g], 1, 1, 90);                            /* back, dimmer */
                    for (int j = 0; j < nn[g]; j++) rline(L[i].c, F[g][j], B[g][j], 100); /* edges */
                }
                /* the shine: the front lines it passes over light up white */
                for (int j = 0; j < nn[g]; j++) {
                    rp_t a = F[g][j], b2 = F[g][(j + 1) % nn[g]];
                    float mx = (a.x + b2.x) / 2;
                    if (mx > shine - 1300 && mx < shine + 1300) rline(WHITE, a, b2, 127);
                }
            }
            continue;
        }
#endif
        rpoly(L[i].c, P, L[i].no, 1, fo > 1 ? 1 : fo, 127);
        if (L[i].nh && fh > 0) rpoly(L[i].c, H, L[i].nh, 1, fh > 1 ? 1 : fh, 127);
    }
#if COLOR_FX == 3
    /* the spark: a star at the R's top right corner, growing, turning a
       little, then gone */
    if (tick >= T_SPARK0 && tick < T_SPARK1) {
        float u = (ft - T_SPARK0) / (T_SPARK1 - T_SPARK0);
        float r = 1100.0f * sinf(3.1415927f * u), a0 = 0.6f * u;
        float sx = xl + 4 * step + 6 * U + 250, sy = yc + 5 * U + 250, sd = D - 900;
        for (int k = 0; k < 8; k++) {
            float a = a0 + k * 0.78539816f, l = (k & 1) ? r * 0.45f : r;      /* long and short rays */
            rp_t c0 = { sx + cosf(a) * l * 0.15f, sy + sinf(a) * l * 0.15f, sd };
            rp_t c1 = { sx + cosf(a) * l, sy + sinf(a) * l, sd };
            rline(WHITE, c0, c1, 127);
        }
    }
#endif
}

void intro_start(void)
{
    if (!built) build();
    acc = 0; tick = 0; last_sound_tick = -1; last_buttons = 0xFF;
    choosing = 0; last_jy = 0; csel = ww3d_colours >= 1 && ww3d_colours <= 6 ? ww3d_colours : 1;
}

/* straight to the COLORS page, without the presentation (after a game, or
   in the game when the choice has just opened) */
void intro_choose(void) { silence(); choosing = 1; last_jy = 0; tick = 5; }

int intro_run(uint32_t cycles, const input_t *in)
{
    if (!built) build();
    uint8_t pressed = (uint8_t)(in->buttons & ~last_buttons & 0x0F);
    if (last_buttons == 0xFF) pressed = 0;
    last_buttons = in->buttons;
    if (choosing) {
        /* button 4 on the COLORS page: the game starts, with the
           combination shown */
        if ((pressed & 0x08) && tick > 4) { silence(); ww3d_colours = csel; return 0; }
        /* the combination: joystick up / down (or left / right), one step
           a push */
        int jy = in->jy > 60 || in->jx > 60 ? 1 : in->jy < -60 || in->jx < -60 ? -1 : 0;
        if (jy && jy != last_jy) csel = (csel - 1 + 6 + jy) % 6 + 1;
        last_jy = jy;
        return 1;
    }
    /* a button (4 too) during the presentation: straight to the COLORS
       page when the choice is open (with the last combination; button 4
       there starts the game), otherwise to the game */
    if (pressed && tick > 4) { silence(); if (intro_colors_page) { choosing = 1; last_jy = 0; return 1; } return 0; }
    acc += cycles;
    while (acc >= TICK_CYC) {
        acc -= TICK_CYC;
        for (int k = last_sound_tick + 1; k <= tick; k++) { if (k < T_END1) jingle(k); else sfx_color(k); }
        last_sound_tick = tick;
        if (tick == T_END1) silence();
        tick++;
        if (tick >= T_END2) { silence(); if (intro_colors_page) { choosing = 1; last_jy = 0; return 1; } return 0; }
    }
    return 1;
}

/* COLORS at the top, the combination's number under it, and
   its preview in the middle of the screen, flat: a bit of web, the hawk,
   an enemy star, each in its colours (the six are in the README). Joystick
   up / down to change, button 4 to start. One text a sector at most */
static void colors_page(void)
{
    char b[16];
    /* COLORS in green, its number in red: the blue keeps only the
       signature and its part of the icons (with three texts there, a blue
       line ran past the end of its sector every turn, in simulation) */
    rtext(C_GREEN, "COLORS", 0, 11000, 1150, 1225, 1, 99, 7, 0, 127);
    snprintf(b, sizeof b, "%d", csel);
    rtext(C_RED, b, 0, 7000, 1440, 1400, 1, 99, 7, 0, 127);
    uint8_t lev[3][3]; ww3d_scheme_levels(csel - 1, lev);
    /* the three, as in the game: the web in miniature, and the hawk and an enemy drone read from the
       cartridge itself (the hawk's first picture, from its table at $1986,
       and the drone's list at $11B9: Draw_VLp lists), so they are the
       game's own drawings, nothing of them copied in this program */
    static int16_t seg[3][64][4]; static int nseg[3] = { -1, -1, -1 };
    if (nseg[0] < 0) {
        const uint8_t *r = ww3d_rom();
        /* the web: the game's own, in miniature, seen from the front as
           it is when the hawk stands at the bottom of it: its rings are an
           open half-octagon (vertices at (5,3), (4.25,1), (3,-1), (1,-3) and
           their mirror images, as the game draws them), each ring 1.67 times
           the next one in, and its 8 spokes from the centre through the
           vertices. 4680 wide */
        static const float VX[8] = { 5.0f, 4.25f, 3.0f, 1.0f, -1.0f, -3.0f, -4.25f, -5.0f };
        static const float VY[8] = { 3.0f, 1.0f, -1.0f, -3.0f, -3.0f, -1.0f, 1.0f, 3.0f };
        int n = 0;
        float f = 468.0f;
        for (int g = 0; g < 6; g++, f /= 1.67f)
            for (int k = 0; k < 7; k++) {
                seg[0][n][0] = (int16_t)(VX[k] * f); seg[0][n][1] = (int16_t)(VY[k] * f);
                seg[0][n][2] = (int16_t)(VX[k + 1] * f); seg[0][n][3] = (int16_t)(VY[k + 1] * f); n++;
            }
        for (int k = 0; k < 8; k++) {
            seg[0][n][0] = (int16_t)(VX[k] * f); seg[0][n][1] = (int16_t)(VY[k] * f);
            seg[0][n][2] = (int16_t)(VX[k] * 468.0f); seg[0][n][3] = (int16_t)(VY[k] * 468.0f); n++;
        }
        nseg[0] = n;
        unsigned lists[2] = { r ? (unsigned)((r[0x1986] << 8) | r[0x1987]) : 0, 0x11B9 };
        for (int q = 0; q < 2; q++) {
            int16_t (*o)[4] = seg[q + 1]; int m = 0;
            if (r && lists[q] >= 0x1000 && lists[q] < 0x1F00) {
                int x = 0, y = 0, minx = 0, maxx = 0, miny = 0, maxy = 0;
                unsigned a = lists[q];
                for (int k = 0; k < 60 && r[a] != 1 && m < 64; k++, a += 3) {
                    int dy = (int8_t)r[a + 1], dx = (int8_t)r[a + 2];
                    if (r[a] == 0xFF) { o[m][0] = (int16_t)x; o[m][1] = (int16_t)y; o[m][2] = (int16_t)(x + dx); o[m][3] = (int16_t)(y + dy); m++; }
                    x += dx; y += dy;
                    if (x < minx) minx = x; if (x > maxx) maxx = x; if (y < miny) miny = y; if (y > maxy) maxy = y;
                }
                /* centred, the larger side 3900 for the hawk, 2535 for the drone */
                int side = q ? 2535 : 3900;
                int w = maxx - minx, h = maxy - miny, big = w > h ? w : h; if (big < 1) big = 1;
                int cx = (minx + maxx) / 2, cy = (miny + maxy) / 2;
                for (int k = 0; k < m; k++)
                    for (int e = 0; e < 4; e += 2) {
                        o[k][e] = (int16_t)((o[k][e] - cx) * side / big);
                        o[k][e + 1] = (int16_t)((o[k][e + 1] - cy) * side / big);
                    }
            }
            if (q == 1 && m) {
                /* the drone: its branches narrower, as it looks on the
                   web, small (drawn this large, its inner corners made it
                   a fat cross): the inner corners pulled in towards the
                   centre, by a quarter (half was too thin) */
                int rmax = 1;
                for (int k = 0; k < m; k++)
                    for (int e = 0; e < 4; e += 2) { int rr = abs(o[k][e]) + abs(o[k][e + 1]); if (rr > rmax) rmax = rr; }
                for (int k = 0; k < m; k++)
                    for (int e = 0; e < 4; e += 2)
                        if ((abs(o[k][e]) + abs(o[k][e + 1])) * 10 < rmax * 7) { o[k][e] = (int16_t)(o[k][e] * 3 / 4); o[k][e + 1] = (int16_t)(o[k][e + 1] * 3 / 4); }
            }
            nseg[q + 1] = m;
        }
    }
    static const int X[3] = { -7600, 0, 7600 };
    const int Y = 0;
    for (int i = 0; i < 3; i++)
        for (int c = 0; c < 3; c++) {
            if (!lev[i][c]) continue;
            int zz = 127 * lev[i][c] / 16;
            for (int j = 0; j < nseg[i]; j++)
                for (int e = 0; e < 2; e++)
                    dl_add(&T->ph[e ? 3 + c : c], X[i] + seg[i][j][0], Y + seg[i][j][1], X[i] + seg[i][j][2], Y + seg[i][j][3], zz);
        }
    ww3d_text_fast = 1;
    rtext(C_BLUE, WW_SIGN, 0, -14600, 820, 900, 1, 99, 7, 0, 100);
    ww3d_text_fast = 0;
}

void intro_compose(turn_t *t)
{
    if (!built) build();
    T = t;
    if (choosing) { colors_page(); return; }
    /* the animation's own time, to the cycle: the ticks (24.4 a second) do
       not fall evenly on the turns of the disc (22 a second); counted in
       whole ticks, a turn moved on by 1 tick, sometimes 2 (judder) */
    ft = (float)tick + (float)acc / (float)TICK_CYC;
    if (tick < T_END1) screen1(); else screen2();
    /* the signature, discreet: once AND IN COLOR is over, small, blue, flat,
       at the very bottom of the screen, until the game starts (the
       console's font has no lower case). Not under the "3D" logo: the logo,
       all blue, leaves no time in the blue sector for anything else */
    if (tick >= T_SPARK1 && tick < T_END2) {
        ww3d_text_fast = 1;
        rtext(C_BLUE, WW_SIGN, 0, -14600, 820, 900, 1, 99, 7, 0, 100);
        ww3d_text_fast = 0;
    }
}
