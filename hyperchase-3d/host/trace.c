/* HYPERCHASE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/* host only: runs the untouched Hyperchase image in the emulator and reports,
   for every vector drawn, which cartridge instruction drew it (the last PC
   inside the cartridge before the BIOS call). Writes 2D snapshots where each
   drawing site has its own colour, with a legend on stdout.
   usage: trace cart.bin bios.bin seconds outdir snap_s,... [script]
   script lines: time buttons(hex) jx jy                                  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/vxm_vecx.h"
#include "../core/e6809.h"
extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
void bad_op(unsigned a, unsigned b) { (void)a; (void)b; }

static unsigned cur_site, prev_pc, bios_entry, cur_list;
extern unsigned e6809_get_x(void);
#define NL 65536
static long list_cnt[NL]; static unsigned list_site[NL];
#define NS 4096
static long site_cnt[NS];            /* vectors per cart address, whole run */
static long site_frame[NS];          /* frames where seen */
static unsigned site_bios[NS];
static long frames;
#define MAXV 4000
static struct { long x0, y0, x1, y1; unsigned z, site; } fv[2][MAXV];
static int fn[2], cur;

static void on_pc(unsigned pc, unsigned s)
{
    (void)s; pc &= 0xffff;
    unsigned from = prev_pc; prev_pc = pc;
    if (pc < 0x1000) { cur_site = pc; return; }
    if (from < 0x1000 && pc >= 0xF000) { bios_entry = pc; cur_list = e6809_get_x() & 0xffff; }
    if (pc == 0xF192 && from < 0x1000) {           /* Wait_Recal called by the game */
        frames++; cur ^= 1; fn[cur] = 0;
        static long seen[NS]; for (int i = 0; i < NS; i++) if (seen[i]) { site_frame[i]++; seen[i] = 0; }
        for (int i = 0; i < fn[cur ^ 1]; i++) seen[fv[cur ^ 1][i].site] = 1;
    }
}
static void on_vec(long x0, long y0, long x1, long y1, unsigned char z)
{
    if (!z) return;
    unsigned s = cur_site & (NS - 1);
    site_cnt[s]++; site_bios[s] = bios_entry; list_cnt[cur_list]++; list_site[cur_list] = s;
    if (getenv("BYLIST") && s == strtoul(getenv("BYLIST"), 0, 16)) s = 0x800 | (cur_list & 0x7ff);
    if (fn[cur] < MAXV) { int i = fn[cur]++; fv[cur][i].x0 = x0; fv[cur][i].y0 = y0; fv[cur][i].x1 = x1; fv[cur][i].y1 = y1; fv[cur][i].z = z; fv[cur][i].site = s; }
}

#define W 420
#define H 520
static unsigned char img[H][W][3];
static const unsigned char PAL[12][3] = { {255,60,60},{60,255,60},{80,120,255},{255,255,60},{255,60,255},{60,255,255},
    {255,160,40},{160,255,120},{170,120,255},{255,255,255},{200,90,40},{120,200,255} };
static void snap(const char *fn_, double t)
{
    memset(img, 0, sizeof img);
    int b = cur ^ 1; unsigned sites[64]; int nsites = 0;
    for (int i = 0; i < fn[b]; i++) {
        unsigned s = fv[b][i].site; int k; for (k = 0; k < nsites && sites[k] != s; k++); if (k == nsites && nsites < 64) sites[nsites++] = s;
        const unsigned char *c = PAL[k % 12];
        double x0 = fv[b][i].x0 / 80.0, y0 = fv[b][i].y0 / 80.0, x1 = fv[b][i].x1 / 80.0, y1 = fv[b][i].y1 / 80.0;
        int n = (int)(abs((int)(x1 - x0)) + abs((int)(y1 - y0))) + 1;
        for (int j = 0; j <= n; j++) { int x = (int)(x0 + (x1 - x0) * j / n), y = (int)(y0 + (y1 - y0) * j / n); if (x >= 0 && y >= 0 && x < W && y < H) memcpy(img[y][x], c, 3); }
    }
    FILE *f = fopen(fn_, "wb"); fprintf(f, "P6 %d %d 255\n", W, H); fwrite(img, 1, sizeof img, f); fclose(f);
    printf("snap %.2f %s:", t, fn_);
    for (int k = 0; k < nsites; k++) { int n = 0; for (int i = 0; i < fn[b]; i++) n += fv[b][i].site == sites[k]; printf(" [%d]%04X(%d)", k % 12, sites[k], n); }
    printf("\n");
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); memset(cart, 0, sizeof cart); size_t n = fread(cart, 1, sizeof cart, f); fclose(f);
    f = fopen(argv[2], "rb"); fread(rom, 1, 8192, f); fclose(f);
    (void)n;
    double secs = atof(argv[3]);
    double snaps[200]; int ns = 0;
    if (argc > 5) { char *s = strdup(argv[5]); for (char *t = strtok(s, ","); t && ns < 200; t = strtok(0, ",")) snaps[ns++] = atof(t); }
    static double st[20000]; static unsigned sb[20000]; static int sx[20000], sy[20000]; int nsc = 0;
    if (argc > 6) { FILE *sf = fopen(argv[6], "r"); while (sf && nsc < 20000 && fscanf(sf, "%lf %x %d %d", &st[nsc], &sb[nsc], &sx[nsc], &sy[nsc]) == 4) nsc++; if (sf) fclose(sf); }
    e6809_pc_hook = on_pc; vec_hook = on_vec;
    vecx_reset();
    double t = 0; int si = 0, sc = 0; unsigned btn = 0; int jx = 0, jy = 0;
    while (t < secs) {
        while (sc < nsc && st[sc] <= t) { btn = sb[sc]; jx = sx[sc]; jy = sy[sc]; sc++; }
        snd_regs[14] = (snd_regs[14] & 0xf0) | (~btn & 0x0f);
        alg_jch0 = (unsigned)(128 + jx); alg_jch1 = (unsigned)(128 + jy);
        vecx_emu(15000); t += 0.01;
        while (si < ns && snaps[si] <= t) { char fn_[256]; snprintf(fn_, sizeof fn_, "%s/t%06.2f.ppm", argv[4], snaps[si]); snap(fn_, snaps[si]); si++; }
    }
    printf("frames %ld\n", frames);
    if (getenv("LISTS")) for (int i = 0; i < NL; i++) if (list_cnt[i]) printf("list %04X site %04X vectors %ld\n", i, list_site[i], list_cnt[i]);
    for (int i = 0; i < NS; i++) if (site_cnt[i]) printf("site %04X via %04X vectors %ld frames %ld\n", i, site_bios[i], site_cnt[i], site_frame[i]);
    return 0;
}
