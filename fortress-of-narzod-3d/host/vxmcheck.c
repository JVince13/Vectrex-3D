/* FORTRESS OF NARZOD (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/* checks that the batched cycles of vxm.c (steps_fast) give exactly what
   the cycle by cycle emulation gives: the same game played twice, once each
   way, every turn's display lists and the console's RAM compared. Also the
   time each way.  usage: vxmcheck ROM BIOS [turns] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include "../core/nz3d.h"
unsigned char *vxm_ram(void);
extern int vxm_slow;
double sim_t;
static uint8_t rom[32768], bios[8192];
static void psg(unsigned r, unsigned v) { (void)r; (void)v; }
static turn_t T;
static uint32_t fnv(const void *p, size_t n, uint32_t h) { const uint8_t *b = p; while (n--) { h ^= *b++; h *= 16777619u; } return h; }
static uint32_t run(int slow, int turns, uint32_t *hist, double *ms)
{
    vxm_slow = slow;
    FILE *f = fopen(getenv("ROM"), "rb"); int n = (int)fread(rom, 1, sizeof rom, f); fclose(f);
    f = fopen(getenv("BIOS"), "rb"); if (fread(bios, 1, 8192, f) != 8192) exit(2); fclose(f);
    nz3d_init(rom, n, bios, psg);
    input_t in = { 0, 0, 0 };
    uint32_t h = 2166136261u;
    struct timespec a, b; double t = 0;
    for (int i = 0; i < turns; i++) {
        /* the presentation, then a game: start, fire, turn */
        in.buttons = (i > 900 && i < 905) ? 8 : (i > 1000 && (i % 7) < 2) ? 1 : 0;
        in.jx = i > 1000 ? ((i / 40) % 2 ? 127 : -127) : 0;
        clock_gettime(CLOCK_MONOTONIC, &a);
        nz3d_run(68000, &in);
        clock_gettime(CLOCK_MONOTONIC, &b);
        t += (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;
        nz3d_compose(&T);
        uint32_t g = fnv(vxm_ram(), 1024, 2166136261u);
        for (int k = 0; k < PH_N; k++) { g = fnv(T.ph[k].l, (size_t)T.ph[k].n * sizeof(line_t), g); g = fnv(&T.ph[k].n, sizeof(int), g); g = fnv(T.ph[k].t, (size_t)T.ph[k].nt * sizeof(text_t), g); }
        hist[i] = g; h = fnv(&g, 4, h);
    }
    *ms = t;
    return h;
}
int main(int argc, char **argv)
{
    /* one way per process (the core keeps state between games): run it
       twice, SLOW=1 and not, and compare the files */
    int turns = argc > 1 ? atoi(argv[1]) : 3000;
    uint32_t *a = calloc((size_t)turns, 4);
    double t;
    int slow = getenv("SLOW") != 0;
    uint32_t h = run(slow, turns, a, &t);
    FILE *f = fopen(slow ? "/tmp/vxm_slow.txt" : "/tmp/vxm_fast.txt", "w");
    for (int i = 0; i < turns; i++) fprintf(f, "%d %08x\n", i, a[i]);
    fclose(f);
    printf("%s: %d turns, %08x, %.0f ms; stage %d, in game %d\n", slow ? "cycle by cycle" : "batched", turns, h, t, nz3d_stage(), nz3d_in_game());
#ifdef VXM_STATS
    { extern long st_try, st_ok, st_why[8]; printf("fast %ld of %ld; why not:", st_ok, st_try); for (int i = 0; i < 8; i++) printf(" %ld", st_why[i]); printf("\n"); }
#endif
    return 0;
}
