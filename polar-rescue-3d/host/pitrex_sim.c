/* POLAR RESCUE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/* Host simulation of the PiTrex layer: the real platform/pitrex/main.c and
   the real core; Malban's library replaced by a timing model of the VIA
   accessed through the 6809 (ACC cycles per access, env PITREX_ACC, default
   4), the Imager wheel by the MAME/Vide motor model.
   Checks: spin-up, speed, every drawn line inside the right colour sector,
   controller reads with port A as an input, time per sector. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <time.h>
#define main pitrex_main
#define ww3d_run sim_step
#define ww3d_compose sim_compose
#include "../platform/pitrex/main.c"
#undef main
#undef ww3d_run
#undef ww3d_compose
void ww3d_run(uint32_t cycles, const input_t *in);
void ww3d_compose(turn_t *out);
static void sim_report(void);

int sim_k = -1; uint32_t sim_base, sim_p;
double fs_s, fs_ss, fs_mn = 1e9, fs_mx; long fs_n;
static double now_us = 0, end_us = 0, true_phase_us = 0;
static double theta = 0, freq = 0;
static int r7_out = 0, r14 = 0xff, ifr = 0;
static double acc_cyc = 4;
int16_t currentPortA, currentYSH;
uint8_t consecutiveDraws, usePipeline, ioDone;
int irqJoyAnalog;
int8_t currentJoy1X, currentJoy1Y;
int32_t currentCursorX, currentCursorY;
int16_t currentZSH;
uint8_t MAX_CONSECUTIVE_DRAWS = 65;
#define cur_x currentCursorX
#define cur_y currentCursorY
static int cons = 0;

static int drive(void) { return r7_out && !(r14 & 0x40); }
static void advance_to(double to)
{
    while (now_us < to) {
        double dt = to - now_us; if (dt > 10) dt = 10;
        double s = dt / 1e6;
        double acc = drive() ? (50.0 - 1.55 * freq) / 5.0 : 0.0;
        freq += acc * s - 0.2 * freq / 5.0 * s;
        if (getenv("KICK")) { static int kd; if (!kd && now_us > atof(getenv("KICK")) * 1e6) { kd = 1; freq *= 1.25; } }   /* a hitch: the wheel 25 % fast at once */
        double th0 = theta; theta += freq * s; now_us += dt;
        static int nw = -1; if (nw < 0) nw = getenv("NOWHEEL") != 0;
        if (floor(theta) != floor(th0) && !nw) { ifr |= 0x02; if (getenv("IDXDBG") && now_us > 10.2e6 && now_us < 10.45e6) printf("true index at %.0f\n", now_us); }
    }
}

static double cyc_now = 0;                    /* Vectrex cycles, for the shift register */
static void cyc(double c) { cyc_now += c; advance_to(now_us + c / 1.5); }
void sim_file_pause(void) { double ms = getenv("FILEMS") ? atof(getenv("FILEMS")) : 0; cyc(ms * 1500.0); }   /* an SD write: the loop stops, the wheel coasts */

/* the line being drawn: in which sector is the wheel? */
static long all_l = 0;
long sim_scut[128][6]; long sim_sturn[128]; long sim_tcut[6], sim_bcut[6], sim_bcutl[6], sim_dcut[6], sim_dcutl[6], sim_turns;
static long ok_l = 0, bad_l = 0, reads = 0, bad_reads = 0, glitches = 0;
/* Vide's Imager3dDevice: Narrow Escape wheel (black 0-180, colour 1 = blue
   180-240, 2 = green 240-304, 3 = red 304-360), right eye at 270 degrees,
   left eye at 90, the wheel turning so that the angle decreases; index
   edge when the wheel angle reaches 90 (index hole at 254, sensor at 339).
   Returns the sector (PH_*) that the eyes see, -1 if neither eye sees a
   colour. */
static int vide_colour(double wheel_coord)
{
    /* the coloured half, sector by sector as the wheel in use has them
       (Vide's Narrow Escape: 180-240, 240-304, 304-360) */
    double a = fmod(wheel_coord + 720.0, 360.0);
    if (a < 180) return 0;
    if (a < 180 + WW_SECTOR_DEG[1]) return 1; if (a < 180 + WW_SECTOR_DEG[2]) return 2; return 3;
}
static int sector_now(void)
{
    double off = true_phase_us * 1e-6 * freq;
    double turned = fmod(theta - off + 10.0, 1.0) * 360.0;   /* degrees since the index edge */
    double ang = 90.0 - turned;                              /* Vide's imagerAngle */
    int r = vide_colour(270.0 - ang), l = vide_colour(90.0 - ang);
    static const int CH[4] = { -1, 0, 1, 2 };               /* first, second, third sector of an eye */
    if (r && !l) return CH[r];
    if (l && !r) return 3 + CH[l];
    return -1;
}
/* how far (degrees of wheel) the beam is from the nearest edge of the
   colour filter it is seen through: near an edge, a slightly wrong phase or
   a head a little off centre shows the line through the next colour */
static long mh[8];                       /* <1 <2 <3 <4 <6 <8 <12 >=12 degrees */
static double st_s[6], st_ss[6], st_d[6], st_prev[6] = { -1, -1, -1, -1, -1, -1 }; static long st_n[6], st_big[6];
static double margin_now(void)
{
    double off = true_phase_us * 1e-6 * freq;
    double turned = fmod(theta - off + 10.0, 1.0) * 360.0, ang = 90.0 - turned;
    double best = 999;
    for (int e = 0; e < 2; e++) {
        double a = fmod((e ? 90.0 : 270.0) - ang + 720.0, 360.0);
        if (a < 180) continue;
        const double B[4] = { 180, 180 + WW_SECTOR_DEG[1], 180 + WW_SECTOR_DEG[2], 360 };
        for (int i = 0; i < 3; i++) if (a >= B[i] && a < B[i + 1]) { double m = a - B[i] < B[i + 1] - a ? a - B[i] : B[i + 1] - a; if (m < best) best = m; }
    }
    return best;
}
static void check(void)
{
    if (sim_k < 0 || !spun_up || now_us < 8e6) return;
    if (getenv("MARGIN") && now_us > atof(getenv("MARGIN")) * 1e6) {
        double m = margin_now(); static const double L[7] = { 1, 2, 3, 4, 6, 8, 12 };
        int i = 0; while (i < 7 && m >= L[i]) i++; mh[i]++;
        /* where each sector's drawing starts, turn after turn (first line) */
        static int lastk = -2; static double lastt = 0;
        if (sim_k != lastk || now_us - lastt > 3000) {
            if (sim_k >= 0) { st_s[sim_k] += m; st_ss[sim_k] += m * m; st_n[sim_k]++;
                if (st_prev[sim_k] >= 0) { double d = fabs(m - st_prev[sim_k]); st_d[sim_k] += d; if (d > 2) st_big[sim_k]++; }
                st_prev[sim_k] = m; }
            lastk = sim_k;
        }
        lastt = now_us;
    }
    if (sector_now() == sim_k) ok_l++; else {
        bad_l++;
        static int shown; double off = true_phase_us * 1e-6 * freq; double ph = fmod(theta - off + 10.0, 1.0) * 360.0;
        if (getenv("BADDBG") && shown++ < 100000) printf("bad: t=%.4f k=%d at %.1f deg (freq %.2f, p %u true %.0f) base %u now-base %.0f last idx %u (now-idx %.0f)\n", now_us / 1e6, sim_k, ph, freq, (unsigned)sim_p, 1e6/freq, (unsigned)sim_base, now_us - sim_base, (unsigned)idx_t[idx_n & 7], now_us - idx_t[idx_n & 7]);
    }
}

/* ---- what the beam does (for pictures of the PiTrex output) ---- */
static double bx = 0, by = 0;                 /* beam position, beam units */
static int pa = 0, pb = 0x81, ysh = 0;        /* port A (signed), port B, Y sample and hold */
static double ramp_c0 = -1, ramp_c1 = -1, ramp_x0, ramp_y0;
static int rec = 0; static FILE *recf;        /* recording one turn */
static void rec_line(double x0, double y0, double x1, double y1, int k) { if (rec && recf && k >= 0) fprintf(recf, "%.0f %.0f %.0f %.0f %d\n", x0, y0, x1, y1, k); }
uint8_t DELAY_AFTER_T1_END_VALUE = 8; uint16_t currentScale, lastScale;
void v_setScaleForced(uint16_t s) { lastScale = (uint16_t)(s + 1); currentScale = s; }
void sim_t1_start(unsigned c)
{
    cyc(2 * acc_cyc);
    ramp_c0 = cyc_now; ramp_c1 = cyc_now + c; ramp_x0 = bx; ramp_y0 = by;
}
void sim_t1_wait(unsigned c)
{
    double end = ramp_c0 + c;
    if (cyc_now < end) cyc(end - cyc_now);
    if (ramp_c1 >= 0) { double d = ramp_c1 - ramp_c0 + 2; bx = ramp_x0 + pa * d; by = ramp_y0 + ysh * d; ramp_c1 = -1; }
}
void sim_via_write(unsigned a, unsigned v)
{
    cyc(acc_cyc);
    if (a == VIA_int_flags) ifr &= ~v;
    if (a == VIA_port_a) { pa = (int8_t)v; if (!(pb & 1) && ((pb >> 1) & 3) == 0) ysh = pa; }
    if (a == VIA_port_b) { pb = (int)v; if (!(pb & 1) && ((pb >> 1) & 3) == 0) ysh = pa; }
    if (a == VIA_shift_reg && ramp_c1 >= 0 && v) {
        /* 8 bits, one per 2 cycles, MSB first, from now on */
        for (int b = 0; b < 8; b++) if (v & (0x80 >> b)) {
            double t0 = cyc_now + 2 * b - ramp_c0, t1 = t0 + 2;
            if (t0 > ramp_c1 - ramp_c0) break;
            rec_line(ramp_x0 + pa * t0, ramp_y0 + ysh * t0, ramp_x0 + pa * t1, ramp_y0 + ysh * t1, sim_k);
        }
    }
}
unsigned sim_via_read(unsigned a) { cyc(acc_cyc); return a == VIA_int_flags ? (unsigned)ifr : 0xff; }
void sim_delay(int c) { cyc(c * 0.5); }
int vectrexinit(char c) { (void)c; return 1; }
void v_init(void) {}
void v_removeIRQHandling(void) {}
uint32_t v_micros(void) { advance_to(now_us + 0.2); sim_report(); return (uint32_t)now_us; }
void v_writePSG(uint8_t reg, uint8_t data) { if (getenv("PSGW") && reg >= 8 && reg <= 10 && (data & 0x1f)) printf("PSGW %.3f r%u=%u\n", now_us / 1e6, reg, data); cyc(6 * acc_cyc); if (reg == 7) r7_out = (data & 0x40) != 0; if (reg == 14) r14 = data; }
void v_setBrightness(uint8_t b) { (void)b; cyc(3 * acc_cyc + 6); }
/* the library: scale = max/100 (rounded up), DAC = delta/(scale+2)
   truncated, the beam moves DAC * scale */
static char opring[8][120]; static int opn;
static void lib_ramp(int dx, int dy, int lit)
{
    snprintf(opring[opn++ & 7], 120, "%s d(%d,%d) from beam(%.0f,%.0f) cur(%d,%d) cons %d", lit ? "LINE" : "MOVE", dx, dy, bx, by, cur_x, cur_y, cons);
    int m = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    int sc = (m + 99) / 100; if (sc < 5) sc = 5;
    int ddx = dx / (sc + 2), ddy = dy / (sc + 2);
    double x1 = bx + (double)ddx * (sc + 2), y1 = by + (double)ddy * (sc + 2);   /* the ramp lasts ~2 cycles longer than T1 */
    if (lit) rec_line(bx, by, x1, y1, sim_k);
    bx = x1; by = y1;
    cyc(7 * acc_cyc + 8 + sc);
}
static void move_to(int x, int y, int zero)
{
    if (zero) { cyc(acc_cyc + 40); cur_x = cur_y = 0; cons = 0; bx = by = 0; }
    lib_ramp(x - cur_x, y - cur_y, 0);
    cur_x = x; cur_y = y; cons++;
}
void v_directMove32(int32_t x, int32_t y) { move_to(x, y, 1); }
void v_directDeltaMove32start(int32_t x, int32_t y) { move_to(cur_x + x, cur_y + y, 0); }
void v_directDeltaMoveEnd(void) {}
void v_zeroWait(void) { cyc(acc_cyc + 40); cur_x = cur_y = 0; cons = 0; bx = by = 0; }
void v_directDraw32(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t b)
{
    if (!b) return;
    all_l++;
    if (consecutiveDraws == 255) { cons = 99; consecutiveDraws = 0; }
    if (abs(x0 - cur_x) > 100 || abs(y0 - cur_y) > 100) {
        int far = cons > MAX_CONSECUTIVE_DRAWS || abs(x0 - cur_x) > 7000 || abs(y0 - cur_y) > 7000;
        move_to(x0, y0, far);
    }
    check();
    if (fabs(bx - x0) > 400 || fabs(by - y0) > 400) { static long g; if (g++ < 5 || getenv("GLITCHDBG")) printf("GLITCH t=%.3f line asked from (%d,%d), beam at (%.0f,%.0f)\n", now_us / 1e6, x0, y0, bx, by); if (getenv("OPRING")) for (int q = 0; q < 8; q++) printf("   %s\n", opring[(opn + q) & 7]); glitches++; }
    lib_ramp(x1 - x0, y1 - y0, 1);
    check();
    cur_x = x1; cur_y = y1; cons++;
}
static double test_from = -1;
/* PLAY=file: lines "seconds buttons(hex) jx jy", held until the next line */
static double pl_t[4000]; static unsigned pl_b[4000]; static int pl_x[4000], pl_y[4000], pl_n = -1;
static int play_at(unsigned *b, int *x, int *y)
{
    if (pl_n < 0) { pl_n = 0; FILE *f = getenv("PLAY") ? fopen(getenv("PLAY"), "r") : 0;
        while (f && pl_n < 4000 && fscanf(f, "%lf %x %d %d", &pl_t[pl_n], &pl_b[pl_n], &pl_x[pl_n], &pl_y[pl_n]) == 4) pl_n++; if (f) fclose(f); }
    int i = -1; for (int k = 0; k < pl_n && pl_t[k] * 1e6 <= now_us; k++) i = k;
    if (i < 0) return 0;
    *b = pl_b[i]; *x = pl_x[i]; *y = pl_y[i]; return 1;
}
uint8_t v_directReadButtons(void)
{
    cyc(8 * acc_cyc + 30); reads++; if (r7_out) bad_reads++;
    { unsigned b; int x, y; if (play_at(&b, &x, &y) && b) return (uint8_t)b; }
    if (test_from >= 0 && now_us > test_from * 1e6 && fmod(now_us / 1e6, 2.0) < 0.1) return 0x01;   /* button 1: leave the room */
    if (getenv("MENUBTN")) {             /* button 2 tap, joystick right, 3 tap, 4 tap */
        double t2 = atof(getenv("MENUBTN")), t = now_us / 1e6 - t2;
        if (t > 0 && t < 0.3) return 0x02;
        if (t > 1.9 && t < 2.2) return 0x04;
        if (t > 3.0 && t < 3.3) return getenv("MENUCANCEL") ? 0x01 : 0x08;
    }
    if (getenv("COLMENU")) {             /* menu (2), joystick up twice (colours), then 4 */
        double t = now_us / 1e6 - atof(getenv("COLMENU"));
        if (t > 0 && t < 0.3) return 0x02;
        if (t > 2.5 && t < 2.8) return 0x08;
    }
    if (getenv("MIRELONG")) {            /* menu (2), the mire (3), 25 s in it, then 4 */
        double t = now_us / 1e6 - atof(getenv("MIRELONG"));
        if (t > 0 && t < 0.3) return 0x02;
        if (t > 1.0 && t < 1.3) return 0x04;
        if (t > 26.0 && t < 26.3) return 0x08;
    }
    if (getenv("START4")) {              /* button 4 (start the game on the PLAYER / GAME page), then fire now and then */
        double t = now_us / 1e6 - atof(getenv("START4"));
        if (t > 0 && t < 0.2) return 0x08;
        if (t > 3 && t < 8 && fmod(t, 1.5) < 0.2) return 0x08;
    }
    if (getenv("DOCK0")) {               /* (v0) the submarine put before the base, as in sim.c */
        double t = now_us / 1e6, a = atof(getenv("DOCK0"));
        if (t >= a && t < a + 0.1) {
            extern unsigned char *vecx_ram(void); unsigned char *r = vecx_ram();
            for (int i = 0; i < 6; i++) r[0x80 + i] = r[0x91 + i];
            int z = (r[0x84] << 8 | r[0x85]) - 4; r[0x84] = (unsigned char)(z >> 8); r[0x85] = (unsigned char)z; r[0x86] = 0x10; r[0xD7] = 0;
        }
    }
    if (getenv("PRESS4")) {              /* button 4 at each of these times (t1,t2,...) */
        const char *q = getenv("PRESS4"); double t = now_us / 1e6;
        while (q && *q) { double a = atof(q); if (t > a && t < a + 0.2) return 0x08; q = strchr(q, ','); if (q) q++; }
    }
    if (getenv("FOURBTN")) {             /* staggered 2 then 1+2+3+4 for 0.8 s; later 4 s */
        double t2 = atof(getenv("FOURBTN")), t = now_us / 1e6 - t2;
        if (t > 0 && t < 0.06) return 0x02;
        if (t > 0.06 && t < 0.9) return 0x0f;
        if (t > 10 && t < 10.08) return 0x08;
        if (t > 10.08 && t < 14.5) return 0x0f;
    }
    return 0;
}
void v_readJoystick1Analog(void)
{
    cyc(40 * acc_cyc + 200); currentJoy1X = currentJoy1Y = 0;
    { unsigned b; int x, y; if (play_at(&b, &x, &y)) { currentJoy1X = (int8_t)x; currentJoy1Y = (int8_t)y; } }
    if (getenv("MENUBTN")) {
        double t2 = atof(getenv("MENUBTN"));
        if (now_us > (t2 + 0.3) * 1e6 && now_us < (t2 + 1.8) * 1e6) currentJoy1X = 127;   /* push right while the menu is open */
        if (now_us > (t2 + 2.4) * 1e6 && now_us < (t2 + 2.9) * 1e6) currentJoy1Y = 127;   /* then up (the phase), in the mire */
    }
    if (getenv("JOY")) {                 /* t0-t1:x:y;... the joystick, scripted */
        const char *p = getenv("JOY"); double t = now_us / 1e6;
        while (p && *p) { double a0, a1; int jx, jy;
            if (sscanf(p, "%lf-%lf:%d:%d", &a0, &a1, &jx, &jy) == 4 && t >= a0 && t < a1) { currentJoy1X = jx; currentJoy1Y = jy; }
            p = strchr(p, ';'); if (p) p++; }
    }
    if (getenv("COLMENU")) {
        double t = now_us / 1e6 - atof(getenv("COLMENU"));
        if ((t > 0.5 && t < 0.6) || (t > 1.2 && t < 1.3)) currentJoy1Y = 127;
    }
    if (getenv("PHASEUP")) {             /* joystick up for one second (the phase, in the menu) */
        double t3 = atof(getenv("PHASEUP"));
        if (now_us > t3 * 1e6 && now_us < (t3 + 1.0) * 1e6) currentJoy1Y = 127;
    }
}
void returnToPiTrex(void) { exit(0); }
void v_WaitRecal(void) { cyc(30000); }
int v_printStringRaster(int8_t x, int8_t y, char *s, int8_t xs, int8_t ys, unsigned char d)
{
    (void)x; (void)y; (void)xs; (void)ys; (void)d;
    if (usePipeline) { printf("MSG %s\n", s); exit(1); }     /* message(): the program stops there */
    /* Malban's raster print: per row, zero + move + the sweep (~18 cycles a letter) */
    int n = (int)strlen(s);
    static double tsc = -1; if (tsc < 0) tsc = getenv("TXTSCALE") ? atof(getenv("TXTSCALE")) : 1.0;   /* 0.78 with PITREX_ACC=6: the console's log (text x256 about 299) */
    for (int r = 0; r < 7; r++) { extern int sim_k; cyc(tsc * (60 * acc_cyc + 150 + n * (18 + 2 * acc_cyc))); }
    return 0;
}

int v_printStringRasterRows(int8_t x, int8_t y, char *s, int8_t xs, int8_t ys, int sel)
{
    (void)x; (void)y; (void)xs; (void)ys;
    int n = (int)strlen(s), rows = sel == 1 ? 4 : 3;
    static double tsc = -1; if (tsc < 0) tsc = getenv("TXTSCALE") ? atof(getenv("TXTSCALE")) : 1.0;
    for (int r = 0; r < rows; r++) cyc(tsc * (60 * acc_cyc + 150 + n * (18 + 2 * acc_cyc)));
    return 0;
}

/* the Pi's own computing time: host time x PI_SLOWER */
static double pi_slower = 6;
static void sim_report(void);
static double host_us(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3; }
double sim_cycles_total;
void sim_step(uint32_t c, const input_t *in)
{
    sim_cycles_total += c;
    double h = host_us(); ww3d_run(c, in); advance_to(now_us + (host_us() - h) * pi_slower);
    sim_report();
}
void sim_compose(turn_t *t)
{
    double h = host_us(); ww3d_compose(t); advance_to(now_us + (host_us() - h) * pi_slower);
}
static void sim_report(void)
{
    { static int state = 0, idx = 0, nt = -1; static double ts[16], at = 0;
      if (nt < 0) { nt = 0; char *e = getenv("SNAPT"); while (e && *e && nt < 16) { ts[nt++] = atof(e); e = strchr(e, ','); if (e) e++; } }
      if (state == 0 && idx < nt && now_us >= ts[idx] * 1e6) { char fn[64]; snprintf(fn, sizeof fn, "/tmp/pitrex_turn%d.txt", idx); recf = fopen(fn, "w"); rec = 1; state = 1; at = now_us + 1e6 / 20.0; }
      else if (state == 1 && now_us >= at) { rec = 0; fclose(recf); recf = 0; state = 0; idx++; } }
    if (getenv("FREQSTAT") && now_us > atof(getenv("FREQSTAT")) * 1e6) { extern double fs_s, fs_ss, fs_mn, fs_mx; extern long fs_n;
        static double nx = 0; if (now_us >= nx) { nx = now_us + 1000; fs_s += freq; fs_ss += freq * freq; fs_n++; if (freq < fs_mn) fs_mn = freq; if (freq > fs_mx) fs_mx = freq; } }
    static double next = 1e6;
    if (now_us < next) return;
    next += 1e6;
    extern int ww3d_relief;
    { static int lm = -1, lt = -1; if (menu_page != lm || test_mode != lt) { printf("   [menu %d mire %d at %.2f s]\n", menu_page, test_mode, now_us / 1e6); lm = menu_page; lt = test_mode; } }
    { static uint32_t lf; extern uint32_t ww3d_frames; printf("   game pictures this second: %u\n", ww3d_frames - lf); lf = ww3d_frames; }
    printf("t=%5.1fs wheel %5.2f Hz (target %4.1f) duty %.2f %s  lines in their sector %ld/%ld  worst sector %u us  relief %d st %d tr %d\n",
           now_us / 1e6, freq, 1e6 / target_us, duty_q12 / 4096.0, spun_up ? "locked " : "spin-up", ok_l, ok_l + bad_l,
           (unsigned)(sect_us[0] > sect_us[1] ? (sect_us[0] > sect_us[2] ? sect_us[0] : sect_us[2]) : (sect_us[1] > sect_us[2] ? sect_us[1] : sect_us[2])), ww3d_relief, ww3d_stage(), ww3d_title_ready());
    if (getenv("DETAIL")) for (int k = 0; k < PH_N; k++) printf("   sector %d: %4d lines %2d texts  %5u us\n", k, TT[0].ph[k].n, 0, (unsigned)sect_us[k]);
    if (now_us > end_us) {
        if (getenv("MARGIN")) { long t = 0; for (int i = 0; i < 8; i++) t += mh[i];
            printf("MARGIN to the filter edge (%% of beam time): <1deg %.1f  1-2 %.1f  2-3 %.1f  3-4 %.1f  4-6 %.1f  6-8 %.1f  8-12 %.1f  >12 %.1f\n",
                   100.0*mh[0]/t, 100.0*mh[1]/t, 100.0*mh[2]/t, 100.0*mh[3]/t, 100.0*mh[4]/t, 100.0*mh[5]/t, 100.0*mh[6]/t, 100.0*mh[7]/t); }
        if (getenv("MARGIN")) for (int k = 0; k < 6; k++) if (st_n[k] > 1) { double mu = st_s[k] / st_n[k];
            printf("START sector %d: first line %.1f deg from the filter edge (sd %.2f), turn to turn %.2f deg, jumps > 2 deg %ld of %ld\n", k, mu, sqrt(st_ss[k] / st_n[k] - mu * mu), st_d[k] / (st_n[k] - 1), st_big[k], st_n[k]); }
        if (getenv("FREQSTAT")) { extern double fs_s, fs_ss, fs_mn, fs_mx; extern long fs_n; double mu = fs_s / fs_n;
            printf("WHEEL after %s s: mean %.3f Hz  sd %.3f  min %.3f  max %.3f\n", getenv("FREQSTAT"), mu, sqrt(fs_ss / fs_n - mu * mu), fs_mn, fs_mx); }
        printf("CYCLES emulated %.0f (%.2f s of console time) in %.2f s\n", sim_cycles_total, sim_cycles_total / 1.5e6, now_us / 1e6); for (int k = 0; k < 6; k++) printf("sector %d: prio cut %ld turns (%ld lines), rest cut %ld turns (%ld lines), texts put off %ld\n", k, sim_bcut[k], sim_bcutl[k], sim_dcut[k], sim_dcutl[k], sim_tcut[k]);
        for (int m = 0; m < 128; m++) { long a = 0; for (int k = 0; k < 6; k++) a += sim_scut[m][k]; if (a) printf("scene %c%c%c%c%c%c%c: lines cut B %ld G %ld R %ld (eye 0) B %ld G %ld R %ld (eye 1) turns %ld\n", m&1?'T':'-', m&2?'M':'-', m&4?'E':'-', m&8?'S':'-', m&16?'b':'-', m&32?'O':'-', m&64?'P':'-', sim_scut[m][PH_OF(0,0)], sim_scut[m][PH_OF(0,1)], sim_scut[m][PH_OF(0,2)], sim_scut[m][PH_OF(1,0)], sim_scut[m][PH_OF(1,1)], sim_scut[m][PH_OF(1,2)], sim_sturn[m]); }
    printf("log %d done %d  lines drawn in all %ld  flat %d stage %d\n", logn, log_done, all_l, ww3d_flat, ww3d_stage()); printf("END: lines %ld in their sector, %ld outside; controller reads with port A as output: %ld of %ld; lines drawn from the wrong place: %ld\n", ok_l, bad_l, bad_reads, reads, glitches);
        exit(0);
    }
}

int main(int argc, char **argv)
{
    end_us = (argc > 1 ? atof(argv[1]) : 20) * 1e6;
    true_phase_us = argc > 2 ? atof(argv[2]) : 0;
    if (getenv("PITREX_ACC")) acc_cyc = atof(getenv("PITREX_ACC"));
    if (getenv("TESTMODE")) test_mode = 1;
    if (getenv("PI_SLOWER")) pi_slower = atof(getenv("PI_SLOWER"));
    return pitrex_main(0, 0);
}
