/* POLAR RESCUE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * sim.c - host test bench for the WEB WARP (IN 3D) core: runs the ROM with a
 * scripted joystick, composes a wheel turn every 1/22 s and writes
 * pictures of both eyes in the wheel's colours (PPM).
 *
 *   sim rom.bin bios.bin seconds outdir t1,t2,... [script]
 *   script lines: time_s buttons_hex jx jy
 *   env: NOINTRO (straight to the game), COLOURS=n (0 auto, 1..6),
 *        RELIEF=n (0..10), FLAT (2D, no wheel),
 *        POKE=addr=val@t0-t1;... (console RAM, for tests)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../core/ww3d.h"

static uint8_t rom[32768], bios[8192];
static turn_t T;
#define W 340
#define H 420
static uint8_t img[H][2 * W + 10][3];

static void plot(int x, int y, int c, int v)
{
    if (x < 0 || y < 0 || x >= 2 * W + 10 || y >= H) return;
    int a = img[y][x][c] + v; img[y][x][c] = (uint8_t)(a > 255 ? 255 : a);
}

static void line(int off, const line_t *l, int chan)
{
    static const int CH[3] = { 2, 1, 0 };            /* blue, green, red -> rgb index */
    double x0 = l->x0 / 100.0 + W / 2, y0 = H / 2 - l->y0 / 100.0;
    double x1 = l->x1 / 100.0 + W / 2, y1 = H / 2 - l->y1 / 100.0;
    double len = fabs(x1 - x0) > fabs(y1 - y0) ? fabs(x1 - x0) : fabs(y1 - y0);
    int n = (int)len + 1, v = 60 + l->z * 3 / 2;
    for (int k = 0; k <= n; k++) {
        double t = (double)k / n;
        plot(off + (int)(x0 + (x1 - x0) * t), (int)(y0 + (y1 - y0) * t), CH[chan], v);
    }
}

static void snap(const char *dir, double t)
{
    memset(img, 0, sizeof img);
    for (int y = 0; y < H; y++) img[y][W + 4][0] = img[y][W + 4][1] = img[y][W + 4][2] = 60;
    for (int p = 0; p < PH_N; p++) ww3d_text_to_lines(&T.ph[p], ww3d_bios);   /* raster texts, as dots */
    for (int p = 0; p < PH_N; p++) {
        int off = PH_EYE(p) ? 0 : W + 10;             /* left eye on the left */
        for (int i = 0; i < T.ph[p].n; i++) line(off, &T.ph[p].l[i], PH_CHAN(p));
    }
    if (getenv("VEC")) {                              /* the frame as vectors: phase eye chan x0 y0 x1 y1 z */
        char vn[256]; snprintf(vn, sizeof vn, "%s/vec_%06.2f.txt", dir, t);
        FILE *v = fopen(vn, "w");
        if (v) { for (int p = 0; p < PH_N; p++) for (int i = 0; i < T.ph[p].n; i++) { const line_t *l = &T.ph[p].l[i];
                     fprintf(v, "%d %d %d %d %d %d %d\n", PH_EYE(p), PH_CHAN(p), l->x0, l->y0, l->x1, l->y1, l->z); }
                 fclose(v); }
    }
    { extern int ww_txtdbg; fprintf(stderr, "snap %.2f stage %d title %d\n", t, ww3d_stage(), ww3d_title_ready()); ww_txtdbg = 1; ww3d_compose(&T); ww_txtdbg = 0; }
    char fn[256]; snprintf(fn, sizeof fn, "%s/snap_%06.2f.ppm", dir, t);
    FILE *f = fopen(fn, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", 2 * W + 10, H);
    fwrite(img, 1, sizeof img, f); fclose(f);
}

static void psg(unsigned r, unsigned v) { (void)r; (void)v; }

/* AUTO=t: from t seconds, accelerate and steer along the road (the road
   edges of the right eye's blue list, where they cross y = -9000) */
static int auto_jx(void)
{
    double lo = 1e9, hi = -1e9; int n = 0; const double Y = -9000;
    const dlist_t *d = &T.ph[PH_OF(0, 0)];
    for (int i = 0; i < d->n; i++) {
        const line_t *l = &d->l[i];
        double ya = l->y0, yb = l->y1; if ((ya - Y) * (yb - Y) > 0 || ya == yb) continue;
        if (abs(l->y1 - l->y0) < 1500) continue;            /* not a dash */
        double x = l->x0 + (l->x1 - l->x0) * (Y - ya) / (yb - ya);
        if (x < lo) lo = x; if (x > hi) hi = x; n++;
    }
    if (!n) return 0;
    double mid = n >= 2 && hi - lo > 4000 ? (lo + hi) / 2 : (lo < 0 ? lo + 7000 : lo - 7000);
    int j = (int)(mid / 60); if (j > 120) j = 120; if (j < -120) j = -120;
    return j;
}

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: sim rom bios seconds outdir t1,t2,.. [script]\n"); return 1; }
    FILE *f = fopen(argv[1], "rb"); if (!f) return 1;
    unsigned rl = (unsigned)fread(rom, 1, sizeof rom, f); fclose(f);
    f = fopen(argv[2], "rb"); if (!f) return 1;
    if (fread(bios, 1, 8192, f) != 8192) { fclose(f); return 1; } fclose(f);
    { extern FILE *ww_dump; if (getenv("DUMP")) ww_dump = fopen(getenv("DUMP"), "w"); }
    if (getenv("FLAT")) ww3d_flat = 1;
    if (getenv("LOCK")) ww3d_frame_lock = 1;
    if (getenv("RELIEF")) ww3d_relief = atoi(getenv("RELIEF"));
    int r = ww3d_init(rom, rl, bios, psg);
    if (r != 1) { fprintf(stderr, "init failed %d\n", r); return 1; }
    if (getenv("NOINTRO")) ww3d_skip_intro();
    double secs = atof(argv[3]);
    double snaps[64]; int ns = 0;
    for (char *p = strtok(argv[5], ","); p && ns < 64; p = strtok(0, ",")) snaps[ns++] = atof(p);
    double st[512]; unsigned sb[512]; int sx[512], sy[512], nsc = 0;
    if (argc > 6) {
        FILE *sf = fopen(argv[6], "r");
        while (sf && nsc < 512 && fscanf(sf, "%lf %x %d %d", &st[nsc], &sb[nsc], &sx[nsc], &sy[nsc]) == 4) nsc++;
        if (sf) fclose(sf);
    }
    input_t in; memset(&in, 0, sizeof in);
    const double turn = 1.0 / 22.0;
    int si = 0, k = 0, maxc[PH_N] = { 0 };
    long sumc[PH_N] = { 0 }; int nturn = 0;
    for (double t = 0; t < secs; t += turn) {
        while (si < nsc && st[si] <= t) { in.buttons = (uint8_t)sb[si]; in.jx = (int8_t)sx[si]; in.jy = (int8_t)sy[si]; si++; }
        if (getenv("POKE")) { unsigned a, v; double t0, t1; const char *pk = getenv("POKE");
            while (pk && *pk) {
                if (sscanf(pk, "%x=%x@%lf-%lf", &a, &v, &t0, &t1) == 4 && t >= t0 && t <= t1) { extern unsigned char *vecx_ram(void); vecx_ram()[a & 0x3FF] = (unsigned char)v; }
                pk = strchr(pk, ';'); if (pk) pk++; } }
        if (getenv("AUTO") && t > atof(getenv("AUTO"))) { in.jx = (int8_t)auto_jx(); in.buttons = 8; }
        if (getenv("DOCK0") && t >= atof(getenv("DOCK0")) && t < atof(getenv("DOCK0")) + 0.1) {   /* (v0) the submarine put DOFF before the base, heading DHEAD */
            extern unsigned char *vecx_ram(void); unsigned char *r = vecx_ram();
            for (int i = 0; i < 6; i++) r[0x80 + i] = r[0x91 + i];
            int z = (r[0x84] << 8 | r[0x85]) - atoi(getenv("DOFF") ? getenv("DOFF") : "144");
            r[0x84] = (unsigned char)(z >> 8); r[0x85] = (unsigned char)z;
            if (getenv("DHEAD")) r[0x86] = (unsigned char)strtol(getenv("DHEAD"), 0, 16);
            r[0xD7] = 0; }
        if (getenv("RAMP")) { static double lt; if (t - lt > 0.5) { extern unsigned char *vecx_ram(void); unsigned char *r = vecx_ram(); lt = t; fprintf(stderr, "RAM t=%.1f sub", t); for (int i = 0x80; i < 0x87; i++) fprintf(stderr, " %02X", r[i]); fprintf(stderr, " base"); for (int i = 0x91; i < 0x97; i++) fprintf(stderr, " %02X", r[i]); fprintf(stderr, " AD %02X BC %02X A7 %02X %02X %02X AB %02X %02X B0 %02X DF %02X%02X\n", r[0xAD], r[0xBC], r[0xA7], r[0xA8], r[0xA9], r[0xAB], r[0xAC], r[0xB0], r[0xDF], r[0xE0]); } }
        if (getenv("DOCKT") && t >= atof(getenv("DOCKT")) && t < atof(getenv("DOCKT")) + 0.2) {   /* (a1) the submarine put in front of the base */
            extern unsigned char *vecx_ram(void); unsigned char *r = vecx_ram();
            for (int i = 0; i < 6; i++) r[0x80 + i] = r[0x91 + i];
            r[0x85] = (unsigned char)(r[0x96] - 6); r[0xED] = 0; r[0xEE] = 0x60; r[0xC0] = 0; }
        ww3d_run((uint32_t)(turn * 1500000), &in);
        ww3d_compose(&T);
        nturn++;
        for (int p = 0; p < PH_N; p++) { sumc[p] += T.ph[p].n; if (T.ph[p].n > maxc[p]) maxc[p] = T.ph[p].n; }
        while (k < ns && snaps[k] <= t + turn / 2) { snap(argv[4], snaps[k]); k++; }
    }
    printf("turns %d stage %d  lines/phase avg:", nturn, ww3d_stage());
    for (int p = 0; p < PH_N; p++) printf(" %ld", sumc[p] / (nturn ? nturn : 1));
    printf("  max:");
    for (int p = 0; p < PH_N; p++) printf(" %d", maxc[p]);
    printf("\n");
    return 0;
}
