/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * sim.c - host test bench for the WEB WARS (IN 3D)/WEB WARP (IN 3D) core: runs the ROM with a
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
    char fn[256]; snprintf(fn, sizeof fn, "%s/snap_%06.2f.ppm", dir, t);
    FILE *f = fopen(fn, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", 2 * W + 10, H);
    fwrite(img, 1, sizeof img, f); fclose(f);
}

static int npsg[3]; static double sim_t; static void psg(unsigned r, unsigned v) { npsg[ww3d_stage()]++; if (getenv("PSGLOG")) fprintf(stderr, "P %.3f %d %u %u\n", sim_t, ww3d_stage(), r, v); }

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: sim rom bios seconds outdir t1,t2,.. [script]\n"); return 1; }
    FILE *f = fopen(argv[1], "rb"); if (!f) return 1;
    unsigned rl = (unsigned)fread(rom, 1, sizeof rom, f); fclose(f);
    f = fopen(argv[2], "rb"); if (!f) return 1;
    if (fread(bios, 1, 8192, f) != 8192) { fclose(f); return 1; } fclose(f);
    if (getenv("FLAT")) ww3d_flat = 1;
    if (getenv("CONV")) ww3d_conv = atoi(getenv("CONV"));
    if (getenv("COLOURS")) { ww3d_colours = atoi(getenv("COLOURS")); ww3d_unlocked = 1; }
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
    for (double t = 0; t < secs; t += turn) { sim_t = t;
        while (si < nsc && st[si] <= t) { in.buttons = (uint8_t)sb[si]; in.jx = (int8_t)sx[si]; in.jy = (int8_t)sy[si]; si++; }
        if (getenv("POKE")) { unsigned a, v; double t0, t1; const char *pk = getenv("POKE");
            while (pk && *pk) {
                if (sscanf(pk, "%x=%x@%lf-%lf", &a, &v, &t0, &t1) == 4 && t >= t0 && t <= t1) { extern unsigned char *vecx_ram(void); vecx_ram()[a & 0x3FF] = (unsigned char)v; }
                pk = strchr(pk, ';'); if (pk) pk++; } }
        ww3d_run((uint32_t)(turn * 1500000), &in);
        ww3d_compose(&T);
        nturn++;
        if (getenv("LINEDUMP") && fabs(t - atof(getenv("LINEDUMP"))) < turn / 2)
            for (int p = 0; p < 3; p++) for (int i = 0; i < T.ph[p].n; i++) { const line_t *l = &T.ph[p].l[i]; printf("L ph %d (%d,%d)-(%d,%d) z %d\n", p, l->x0, l->y0, l->x1, l->y1, l->z); }
        if (getenv("DUPCHK")) {
            static int tot; int dup = 0;
            for (int i = 0; i < T.ph[2].n; i++) { const line_t *a = &T.ph[2].l[i];
                for (int j = 0; j < T.ph[1].n; j++) { const line_t *b = &T.ph[1].l[j];
                    if (abs(a->x0 - b->x0) + abs(a->y0 - b->y0) + abs(a->x1 - b->x1) + abs(a->y1 - b->y1) < 200) { dup++; break; } } }
            if (dup) { tot++; if (tot < 400) printf("DUP t=%.2f frame %lu red %d green %d dup %d\n", t, (unsigned long)ww3d_frames, T.ph[2].n, T.ph[1].n, dup); }
        }
        if (getenv("TXTDUMP")) for (int p = 0; p < PH_N; p++) for (int i = 0; i < T.ph[p].nt; i++) { const text_t *x = &T.ph[p].t[i]; printf("T %.2f st %d ph %d [%.*s] x %d y %d cw %d ch %d z %d fill %d fast %d prio %d\n", t, ww3d_stage(), p, x->n, x->s, x->x, x->y, x->cw, x->ch, x->z, x->fill, x->fast, x->prio); }
        if (getenv("ROOMSTAT") && (ww3d_dbg_state() & 1)) { printf("R %.2f fr %lu st %x n", t, (unsigned long)ww3d_frames, ww3d_dbg_state()); for (int p = 0; p < PH_N; p++) printf(" %d/%d", T.ph[p].n, T.ph[p].nt); printf("\n"); }
        for (int p = 0; p < PH_N; p++) { sumc[p] += T.ph[p].n; if (T.ph[p].n > maxc[p]) maxc[p] = T.ph[p].n; }
        if (getenv("DUMPT") && fabs(t - atof(getenv("DUMPT"))) < turn / 2) {
            FILE *df = fopen("/tmp/dump.txt", "w");
            for (int p = 0; p < PH_N; p++) for (int i = 0; i < T.ph[p].n; i++) { line_t *l = &T.ph[p].l[i]; fprintf(df, "%d %d %d %d %d %d %d\n", p, l->x0, l->y0, l->x1, l->y1, l->z, l->b); }
            fclose(df);
        }
        while (k < ns && snaps[k] <= t + turn / 2) { snap(argv[4], snaps[k]); k++; }
    }
    printf("unlocked %d\n", ww3d_unlocked);
    printf("psg writes by stage %d %d %d\n", npsg[0], npsg[1], npsg[2]);
    printf("turns %d stage %d  lines/phase avg:", nturn, ww3d_stage());
    for (int p = 0; p < PH_N; p++) printf(" %ld", sumc[p] / (nturn ? nturn : 1));
    printf("  max:");
    for (int p = 0; p < PH_N; p++) printf(" %d", maxc[p]);
    printf("\n");
    return 0;
}
