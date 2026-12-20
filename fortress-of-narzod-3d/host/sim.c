/* FORTRESS OF NARZOD (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/*
 * sim.c - host test bench for the NARZOD (IN 3D) core: runs the ROM with a
 * scripted joystick, composes a wheel turn every 1/26.16 s and writes
 * pictures of both eyes in the wheel's colours.
 *
 *   sim rom.bin bios.bin seconds outdir t1,t2,... [script]
 *   script lines: time_s buttons_hex jx jy
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../core/nz3d.h"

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
    for (int y = 0; y < H; y++) { img[y][W + 4][0] = img[y][W + 4][1] = img[y][W + 4][2] = 60; }
    for (int p = 0; p < PH_N; p++) nz3d_text_to_lines(&T.ph[p], nz3d_bios);   /* raster texts, as dots */
    for (int p = 0; p < PH_N; p++) {
        int off = PH_EYE(p) ? 0 : W + 10;             /* left eye on the left */
        for (int i = 0; i < T.ph[p].n; i++) line(off, &T.ph[p].l[i], PH_CHAN(p));
    }
    char fn[256]; snprintf(fn, sizeof fn, "%s/snap_%06.2f.ppm", dir, t);
    FILE *f = fopen(fn, "wb"); fprintf(f, "P6\n%d %d\n255\n", 2 * W + 10, H);
    fwrite(img, 1, sizeof img, f); fclose(f);
}

double sim_t; static void psg(unsigned r, unsigned v) { if (getenv("PSGLOG") && r >= 8 && r <= 10) printf("PSG %.2f r%u=%u\n", sim_t, r, v); }

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage: sim rom bios seconds outdir t1,t2,.. [script]\n"); return 1; }
    FILE *f = fopen(argv[1], "rb"); unsigned rl = (unsigned)fread(rom, 1, sizeof rom, f); fclose(f);
    f = fopen(argv[2], "rb"); fread(bios, 1, 8192, f); fclose(f);
    int r = nz3d_init(rom, rl, bios, psg);
    if (r != 1) { fprintf(stderr, "init failed %d\n", r); return 1; }
    if (getenv("NOINTRO")) nz3d_skip_intro();
    if (getenv("RASTER")) nz3d_debug_raster = atoi(getenv("RASTER"));
    double secs = atof(argv[3]);
    double snaps[64]; int ns = 0;
    for (char *p = strtok(argv[5], ","); p && ns < 64; p = strtok(0, ",")) snaps[ns++] = atof(p);
    double st[512]; unsigned sb[512]; int sx[512], sy[512], nsc = 0;
    if (argc > 6) {
        FILE *sf = fopen(argv[6], "r");
        while (sf && nsc < 512 && fscanf(sf, "%lf %x %d %d", &st[nsc], &sb[nsc], &sx[nsc], &sy[nsc]) == 4) nsc++;
        if (sf) fclose(sf);
    }
    input_t in = { 0, 0, 0 };
    const double turn = 1.0 / 26.16;
    int si = 0, k = 0, maxc[PH_N] = { 0 };
    long sumc[PH_N] = { 0 }; int nturn = 0;
    for (double t = 0; t < secs; t += turn) {
        while (si < nsc && st[si] <= t) { in.buttons = (uint8_t)sb[si]; in.jx = (int8_t)sx[si]; in.jy = (int8_t)sy[si]; si++; }
        if (t > 16 && getenv("CLR")) { extern long nz3d_class_lines[10]; static int c=0; if(!c){c=1; for(int q=0;q<8;q++) nz3d_class_lines[q]=0;} }
        if (getenv("POKE")) { unsigned a, v; double t0, t1; const char *pk = getenv("POKE");
            while (pk && *pk) {
                if (sscanf(pk, "%x=%x@%lf-%lf", &a, &v, &t0, &t1) == 4 && t >= t0 && t <= t1) { extern unsigned char *vxm_ram(void); vxm_ram()[a & 0x3FF] = (unsigned char)v; }
                pk = strchr(pk, ';'); if (pk) pk++; } }
        sim_t = t; nz3d_run((uint32_t)(turn * 1500000), &in);
        nz3d_compose(&T);
        if (getenv("DUMPTXT") && t > atof(getenv("DUMPTXT")) && t < atof(getenv("DUMPTXT")) + 0.04) { extern void dump_texts(turn_t *); dump_texts(&T); }
        if (getenv("RAMLOG")) { extern unsigned char *vxm_ram(void); static FILE *rf; if (!rf) rf = fopen(getenv("RAMLOG"), "w");
            fprintf(rf, "%.3f", t); for (int q = 0; q < 1024; q++) fprintf(rf, " %02x", vxm_ram()[q]); fprintf(rf, "\n"); }
        if (getenv("STATT") && t < atof(getenv("STATT"))) goto nostat;
        nturn++;
        for (int p = 0; p < PH_N; p++) { sumc[p] += T.ph[p].n; if (T.ph[p].n > maxc[p]) maxc[p] = T.ph[p].n; }
        nostat:
        while (k < ns && snaps[k] <= t + turn / 2) { snap(argv[4], snaps[k]); k++; }
    }
    { extern long nz3d_class_lines[10]; printf("class lines: decor %ld enemy %ld player %ld boss %ld text %ld other %ld bird %ld ghoul %ld dots %ld\n", nz3d_class_lines[0], nz3d_class_lines[1], nz3d_class_lines[2], nz3d_class_lines[3], nz3d_class_lines[4], nz3d_class_lines[5], nz3d_class_lines[6], nz3d_class_lines[7], nz3d_class_lines[9]); }
    printf("turns %d  lines/phase avg:", nturn);
    for (int p = 0; p < PH_N; p++) printf(" %ld", sumc[p] / (nturn ? nturn : 1));
    printf("  max:");
    for (int p = 0; p < PH_N; p++) printf(" %d", maxc[p]);
    printf("\n");
    return 0;
}
