/* POLAR RESCUE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/* trace_pr.c - host probe for POLAR RESCUE (IN 3D): runs the untouched cartridge
   in the emulated Vectrex, records for every beam segment the cartridge
   address that asked for it (the last PC in cartridge space before the
   system ROM), and writes per frame:
     - a text log  : frame, segment, coordinates, intensity, site
     - PPM pictures: one colour per site (legend in the log)
   usage: trace_pr cart.bin bios.bin seconds outdir t1,t2,... [script]
   script lines: time_s buttons_hex jx jy                                  */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/vxm_vecx.h"
#include "../core/e6809.h"
static unsigned FRAMEPC = 0x097B;

void bad_op(unsigned a, unsigned b) { (void)a; (void)b; }
extern void (*e6809_pc_hook)(unsigned pc, unsigned s);
extern unsigned e6809_get_u(void);
extern unsigned e6809_get_x(void);
extern unsigned e6809_get_y(void);
extern unsigned e6809_get_s(void);
#include "../core/vxm_vecx.h"
static unsigned sig_of(void){ /* first two cart return addresses on the stack */
 unsigned sp=e6809_get_s(), r[2]={0,0}; int n=0;
 for(unsigned a=sp;a<sp+40&&n<2;a++){ unsigned w=(read8_bus(a)<<8)|read8_bus(a+1); if(w>=0x20&&w<0x2000&&((cart[w-3]==0xBD)||(cart[w-2]==0x8D)||(cart[w-3]==0x17)||(cart[w-2]==0xAD)||(cart[w-3]==0xAD))){ if(!n||r[0]!=w) r[n++]=w; a++; } }
 return r[0]|r[1]<<16; }

static unsigned cur_site, prev_pc, last_jsr_from;
static long frame_no;
typedef struct { long x0, y0, x1, y1; unsigned char z; unsigned site, tag; } seg_t;
static unsigned cur_tag;
static seg_t segs[4000]; static int nseg;
static seg_t last[4000]; static int nlast;
static FILE *logf;
static unsigned long site_count[0x2000];
static unsigned long pc_hits[0x2000]; static unsigned long bios_ent[0x1000];

static unsigned watch[32]; static int nwatch; static long watch_last[32];
static int curtype=-1; static unsigned A_UPD=0x0773,A_DRW=0x077B,A_END=0x077D,A_BASE=0x07F8,A_BASE2=0x07FA;
static void endframe(void){ memcpy(last, segs, sizeof(seg_t) * (size_t)nseg); nlast = nseg;
  static int every=-1; if(every<0) every=getenv("LOGEVERY")?atoi(getenv("LOGEVERY")):1;
  if (logf && getenv("LOGALL") && frame_no%every==0) { fprintf(logf, "F %ld %d\n", frame_no, nseg); for (int i = 0; i < nseg; i++) fprintf(logf, "%ld %ld %ld %ld %d %04X:%04X:%04X\n", segs[i].x0, segs[i].y0, segs[i].x1, segs[i].y1, segs[i].z, segs[i].site, segs[i].tag&0xffff, segs[i].tag>>16); }
  if (getenv("RAMLOG") && frame_no%50==0) { printf("t%5.1f", frame_no/50.0); for(char*q=getenv("RAMLOG");*q;){unsigned a=strtoul(q,&q,16); printf(" %04X=%02X",a,read8_bus(a)); if(*q==',')q++;} printf(" type0=%02X\n", read8_bus(0xC8F8)); }
  if (getenv("GOD")) { extern unsigned char *vecx_ram(void); }
  if (getenv("GOD") && frame_no>1500) { write8_bus(0xC8D7,0); write8_bus(0xC8B0,0x99); write8_bus(0xC8D5,5); }
  frame_no++; nseg = 0; }
static void on_pc(unsigned pc, unsigned s)
{
    for (int i = 0; i < nwatch; i++) if ((pc & 0xffff) == watch[i] && frame_no - watch_last[i] > 25) { watch_last[i] = frame_no; printf("hit %04X frame %ld t=%.2f\n", watch[i], frame_no, cyc_total / 1.5e6); }
    (void)s; pc &= 0xffff;
    unsigned from = prev_pc; prev_pc = pc;
    if (pc == FRAMEPC) endframe();
    if (pc==A_UPD||pc==A_DRW) curtype=read8_bus((e6809_get_u()+7)&0xffff);
    if (pc==A_END) curtype=-1;
    if (pc==A_BASE) curtype=0x20;
    if (pc==A_BASE2) curtype=-1;
    if (pc < 0x2000) { cur_site = pc; pc_hits[pc]++;
        return; }
    if (from < 0x2000 && pc >= 0xF000) { last_jsr_from = from; bios_ent[pc&0xfff]++; }
    if (0) {
        memcpy(last, segs, sizeof(seg_t) * (size_t)nseg); nlast = nseg;
        if (logf && getenv("LOGALL")) {
            fprintf(logf, "F %ld %d\n", frame_no, nseg);
            for (int i = 0; i < nseg; i++) fprintf(logf, "%ld %ld %ld %ld %d %04X %05X\n", segs[i].x0, segs[i].y0, segs[i].x1, segs[i].y1, segs[i].z, segs[i].site, segs[i].tag);
        }
        frame_no++; nseg = 0;
    }
}

static int auto_jx(void)
{
    /* road edges of the last picture: x where they cross y = -9000 */
    double lo = 1e9, hi = -1e9; int n = 0; const double Y = -9000;
    for (int i = 0; i < nlast; i++) {
        const seg_t *g = &last[i];
        if (!(g->site == 0x0427 || g->site == 0x0436 || g->site == 0x0438 || g->site == 0x052D)) continue;
        double ya = g->y0, yb = g->y1; if ((ya - Y) * (yb - Y) > 0 || ya == yb) continue;
        double x = g->x0 + (g->x1 - g->x0) * (Y - ya) / (yb - ya);
        if (x < lo) lo = x; if (x > hi) hi = x; n++;
    }
    if (!n) return 0;
    double mid = n >= 2 && hi - lo > 4000 ? (lo + hi) / 2 : (lo < 0 ? lo + 7000 : lo - 7000);
    int j = (int)(mid / 60); if (j > 120) j = 120; if (j < -120) j = -120;
    return j;
}
static void on_vec(long x0, long y0, long x1, long y1, unsigned char z)
{
    if (nseg >= 4000 || !z) return;
    seg_t *g = &segs[nseg++];
    g->x0 = x0 - ALG_MAX_X / 2; g->y0 = ALG_MAX_Y / 2 - y0;
    g->x1 = x1 - ALG_MAX_X / 2; g->y1 = ALG_MAX_Y / 2 - y1;
    g->z = z; g->site = cur_site; g->tag = (sig_of()&0xffff) | ((unsigned)(curtype&0xff)<<16);
    site_count[cur_site & 0x1fff]++;
}

#define W 330
#define H 410
static unsigned char img[H][W][3];
static void pix(int x, int y, const unsigned char *c)
{
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    for (int k = 0; k < 3; k++) { int v = img[y][x][k] + c[k]; img[y][x][k] = (unsigned char)(v > 255 ? 255 : v); }
}
static const unsigned char PALC[12][3] = {
    {255,60,60},{60,255,60},{80,120,255},{255,255,60},{255,60,255},{60,255,255},
    {255,150,40},{170,170,170},{150,80,255},{120,255,150},{255,120,160},{200,200,90} };
static unsigned sites_seen[64]; static int nsites;
static int site_index(unsigned s)
{
    for (int i = 0; i < nsites; i++) if (sites_seen[i] == s) return i;
    if (nsites < 64) sites_seen[nsites] = s;
    return nsites++;
}
static void snap(const char *dir, double t)
{
    memset(img, 0, sizeof img);
    char fn[256];
    snprintf(fn, sizeof fn, "%s/sites_%06.2f.txt", dir, t);
    FILE *lf = fopen(fn, "w");
    nsites = 0;
    unsigned long cnt[64] = {0};
    for (int i = 0; i < nlast; i++) {
        const seg_t *g = &last[i];
        int si = site_index(g->site); if (si >= 64) si = 63;
        cnt[si]++;
        const unsigned char *c = PALC[si % 12];
        double ax = g->x0 / 100.0 + W / 2, ay = H / 2 - g->y0 / 100.0, bx = g->x1 / 100.0 + W / 2, by = H / 2 - g->y1 / 100.0;
        double dx = bx - ax, dy = by - ay; double L = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
        int n = (int)L + 1;
        for (int k = 0; k <= n; k++) pix((int)(ax + dx * k / n), (int)(ay + dy * k / n), c);
    }
    if (lf) {
        fprintf(lf, "frame %ld segs %d\n", frame_no, nlast);
        { unsigned tg[64]; int nt=0; for (int i=0;i<nlast;i++){int f=0; for(int j=0;j<nt;j++) if(tg[j]==(last[i].tag|last[i].site<<16)) f=1; if(!f&&nt<64) tg[nt++]=last[i].tag|last[i].site<<16;} for(int j=0;j<nt;j++) fprintf(lf,"tag site %04X tag %04X\n", tg[j]>>16, tg[j]&0xffff); }
        for (int i = 0; i < nsites && i < 64; i++) fprintf(lf, "site %04X colour %d segs %lu\n", sites_seen[i], i % 12, cnt[i]);
        fclose(lf);
    }
    snprintf(fn, sizeof fn, "%s/snap_%06.2f.ppm", dir, t);
    FILE *f = fopen(fn, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", W, H); fwrite(img, 1, sizeof img, f); fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 6) { fprintf(stderr, "usage\n"); return 1; }
    FILE *f = fopen(argv[1], "rb"); memset(cart, 0, sizeof cart); size_t n = fread(cart, 1, sizeof cart, f); fclose(f); (void)n;
    f = fopen(argv[2], "rb"); if (fread(rom, 1, 8192, f) != 8192) return 1; fclose(f);
    char fn[256]; snprintf(fn, sizeof fn, "%s/log.txt", argv[4]); logf = fopen(fn, "w");
    if (getenv("WATCH")) { char *w = strdup(getenv("WATCH")); for (char *q = strtok(w, ","); q && nwatch < 32; q = strtok(0, ",")) { watch[nwatch] = strtoul(q, 0, 16); watch_last[nwatch] = -100; nwatch++; } }
    if(getenv("A1")){A_UPD=0x070C;A_DRW=0x0710;A_END=0x0712;A_BASE=0x0787;A_BASE2=0x0789;FRAMEPC=0xF192;}
    if (getenv("FRAMEPC")) FRAMEPC = strtoul(getenv("FRAMEPC"),0,16); e6809_pc_hook = on_pc; vec_hook = on_vec;
    vecx_reset();
    if (getenv("WARM")) { vecx_ram()[0x3FE] = 0x73; vecx_ram()[0x3FF] = 0x21; }
    double secs = atof(argv[3]);
    double snaps[256]; int ns = 0;
    for (char *p = strtok(argv[5], ","); p && ns < 256; p = strtok(0, ",")) snaps[ns++] = atof(p);
    double st[512]; unsigned sb[512]; int sx[512], sy[512], nsc = 0;
    if (argc > 6) { FILE *sf = fopen(argv[6], "r");
        while (sf && nsc < 512 && fscanf(sf, "%lf %x %d %d", &st[nsc], &sb[nsc], &sx[nsc], &sy[nsc]) == 4) nsc++;
        if (sf) fclose(sf); }
    unsigned buttons = 0; int jx = 0, jy = 0; int si = 0, k = 0;
    const double step = 1.0 / 50.0;
    for (double t = 0; t < secs; t += step) {
        while (si < nsc && st[si] <= t) { buttons = sb[si]; jx = sx[si]; jy = sy[si]; si++; }
        snd_regs[14] = (snd_regs[14] & 0xf0) | (~buttons & 0x0f);
        if (getenv("AUTO") && t > atof(getenv("AUTO"))) { jx = auto_jx(); buttons = 8; }
        alg_jch0 = (unsigned)(128 + jx); alg_jch1 = (unsigned)(128 + jy);
        vecx_emu((long)(step * 1500000));
        while (k < ns && snaps[k] <= t + step / 2) { snap(argv[4], snaps[k]); k++; }
    }
    if (logf) {
        fprintf(logf, "frames %ld\nsites:\n", frame_no); for(unsigned a=0;a<0x1000;a++) if(bios_ent[a]) fprintf(logf,"bios F%03X %lu\n",a,bios_ent[a]);
        for (unsigned a = 0; a < 0x2000; a++) if (site_count[a]) fprintf(logf, "  %04X %lu\n", a, site_count[a]);
        fclose(logf);
    }
    printf("frames %ld\n", frame_no);
    return 0;
}
