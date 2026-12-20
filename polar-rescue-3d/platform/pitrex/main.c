/* POLAR RESCUE (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * POLAR RESCUE (IN 3D) - PiTrex (Pi Zero 2, Malban's bare-metal environment) layer.
 * POLE POSITION (IN 3D) 0.9's driver (github.com/JVince13/vectrex-3D; itself
 * HYPERCHASE (IN 3D)'s, WEB WARP (IN 3D)'s release 16 and FORTRESS OF NARZOD (IN 3D)'s
 * release 33): the Narrow Escape wheel, the game at its own pace (about 33
 * pictures a second, as on the console), each turn showing the latest.
 *
 * One core does everything, in step with the 3D Imager wheel:
 *   for each of the 6 sectors of a turn (right eye blue, green, red, then
 *   left eye blue, green, red):
 *     - run the emulated game for the time that has passed;
 *     - wait for the moment the sector is centred in front of the eye;
 *     - draw that sector's list through the VIA (Malban's direct calls).
 *
 * THE WHEEL
 *   - index: the Imager's sensor is joystick 2 button 4, wired to VIA CA1.
 *     The VIA latches the edge in IFR bit 1, read between two lines (every
 *     ~120 us at most) and cleared at once; the time stamp is the middle of
 *     the last two reads.
 *   - motor: joystick 2 button 3 = PSG port A bit 6, low = drive. On: PSG
 *     register 7 bit 6 = 1 (port A output) and register 14 = $80, as Narrow
 *     Escape does. Off: register 14 = $FF and port A back to input. The
 *     drive is on during the first part of every sector (duty from a PI
 *     loop on the measured turn period) and off for the rest, so the
 *     controllers are read with port A as an input.
 *   - speed: 27 turns per second when every sector's drawing fits in its
 *     sector; if a picture is too heavy for that (the PiTrex reaches the
 *     VIA through the 6809, slower than a native list), the target speed is
 *     lowered just enough, smoothly, instead of letting a picture spill into
 *     the next colour.
 *   - phase: the expected time of the next index is predicted from the
 *     last ones; calibration (buttons 1+2+3 + joystick left/right) moves
 *     every sector by the same offset, saved to pr3d.ini.
 *
 * FILES (on the SD card, as for Malban's Vectrex emulators):
 *   vectrex/polar.bin     your own untouched Polar Rescue image (8192 bytes,
 *                     CRC32 4DE1F06B), found by its content under any name
 *   the console's system ROM is taken from Malban's Vectrex emulator image
 *   already on the card (piZero2/vectrexexact.img, ...), found by its
 *   vectors; nothing of it is in this program. Failing that, a copy at
 *   vectrex/bios.bin (other names: ROM_NAMES).
 * GPLv3.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vectrex/vectrexInterface.h>
#include <vectrex/osWrapper.h>
#include <stdarg.h>
#include "../../core/ww3d.h"
unsigned char *vecx_ram(void);
#define vxm_ram vecx_ram
extern uint32_t ww3d_frames;

extern uint8_t ioDone;
extern int irqJoyAnalog;

/* ------------------------------------------------------------------ */
/*  tuning                                                            */
/* ------------------------------------------------------------------ */
#define WHEEL_HZ        22          /* a steady 22 everywhere: the launch, lighter at first, sped the wheel up just before its heavy message */
#define WHEEL_HZ_MIN    22          /* never slower: a steady wheel keeps the colours in place */
#define EDGE_US         900         /* kept free at each colour edge between the two eyes (start of blue, end of red) */
#define EDGE_SAME_US    500         /* ... and between two colours of the same eye: a line there late or early
                                       shows only a little in the wrong colour, not in the wrong eye. The red
                                       had no time left (ship cut, score green half of the turns, journal 6) */
#define EMU_US          900         /* time kept for the emulation per sector */
#define NARROW_DEG      30          /* a sector under this (Mine Storm's red, 14 deg): */
#define NARROW_START_US 700         /* ... but its start: past the green filter's edge */
#define NARROW_EDGE_US  80          /* ... narrow edges (the next colour is the same eye's) and no emulation in it */
#define POLL_US         120         /* index polling period */

static int test_mode = 0;           /* colour test pattern instead of the game */
/* the EDGE test (menu, button 3): where on the screen a colour of the wheel
   comes and goes first. Five marks (top, bottom, left, right, centre) drawn
   in green only, at a time moved by edge_off_us: END, after the end of the
   green (a mark seen through the red filter turns red); START, before its
   start (seen through the blue filter, it turns blue). The mark that
   changes first shows the side the filter's edge crosses first */
static int lines_since_z;               /* lines since the intensity was last written for sure */
static int edge_test = 0;           /* 0 the mire, 1 EDGE END, 2 EDGE START */
static int edge_off_us = 0;         /* 0 .. 3000, by 100 */
static int edge_step = 0;
static uint32_t edge_dur_us = 800;  /* how long the five marks take to draw (measured every turn) */
#define EDGE_SAFE_US 1000u          /* at offset 0 the marks are this far inside the green */
static inline void draw_one(const line_t *l, uint32_t motor_off_at);
/* the mire's bars, at the edges of their sector (as BERZERK IN COLOR 0.9.4):
   a group of three at the very start of the sector (left of its box), one
   at its very end (right of its box), at the margins the game itself keeps.
   Drawn in the middle (as before) they stayed clean even with the phase
   well off; at the edges any error shows: a trace of the colour before on
   the left group, of the colour after on the right group */
static uint32_t bar_dur_us = 300;
/* for the journal (written in the mire too since 0.9.5): per sector, when
   its test marks were drawn: start - sector start, sector end - end (us,
   negative = outside the sector), and how many times this turn */
static int16_t eb_a[PH_N], eb_b[PH_N]; static uint8_t eb_n[PH_N];
static void eb_note(int k, uint32_t t0, uint32_t t1, uint32_t s0, uint32_t s1)
{
    int32_t a = (int32_t)(t0 - s0), b = (int32_t)(s1 - t1);
    a = a > 32767 ? 32767 : (a < -32767 ? -32767 : a);
    b = b > 32767 ? 32767 : (b < -32767 ? -32767 : b);
    if (eb_n[k] == 0 || a < eb_a[k]) eb_a[k] = (int16_t)a;
    if (eb_n[k] == 0 || b < eb_b[k]) eb_b[k] = (int16_t)b;
    if (eb_n[k] < 255) eb_n[k]++;
}
static void edge_bars(int k, int right, uint32_t motor_off_at, uint32_t s0, uint32_t s1)
{
    uint32_t t0 = v_micros();
    /* a fresh intensity, as every sector gets (draw_sector): the left eye's
       first group (k = 3) comes right after the controllers are read and the
       sound written, which share the beam's intensity converter; the library
       thought the intensity unchanged and drew it at none (0.9.4: missing) */
    currentZSH = 0x100; lines_since_z = 0;
    /* each sector's two groups side by side (its start, then its end), the
       sectors well apart: three groups of 2 x 3 bars for each eye */
    int x0 = -14000 + k * 4800 + (right ? 1300 : 0);
    for (int j = 0; j < 3; j++) {
        line_t l;
        l.x0 = l.x1 = (int16_t)(x0 + j * 300);
        l.y0 = (int16_t)(j & 1 ? 5000 : -5000); l.y1 = (int16_t)-l.y0; l.z = 110; l.b = 0;
        draw_one(&l, motor_off_at);
    }
    v_zeroWait();
    uint32_t t1 = v_micros(), d = t1 - t0; if (d < 3000u) bar_dur_us = (bar_dur_us * 3u + d) / 4u;
    eb_note(k, t0, t1, s0, s1);
}
static void edge_marks(uint32_t motor_off_at, int k, uint32_t s0, uint32_t s1)
{
    uint32_t t0 = v_micros();
    currentZSH = 0x100; lines_since_z = 0;   /* a fresh intensity (see edge_bars) */
    static const int16_t P[5][2] = { { 0, 12500 }, { 0, -12500 }, { -12500, 0 }, { 12500, 0 }, { 0, 0 } };
    static unsigned rot = 0; rot++;
    for (int j = 0; j < 5; j++) {               /* a different one first every turn: none favoured */
        int m = (int)((rot + (unsigned)j) % 5u);
        line_t a, b;
        a.x0 = (int16_t)(P[m][0] - 1500); a.x1 = (int16_t)(P[m][0] + 1500); a.y0 = a.y1 = P[m][1]; a.z = 127; a.b = 0;
        b.x0 = b.x1 = P[m][0]; b.y0 = (int16_t)(P[m][1] - 900); b.y1 = (int16_t)(P[m][1] + 900); b.z = 127; b.b = 0;
        draw_one(&a, motor_off_at); draw_one(&b, motor_off_at);
    }
    v_zeroWait();
    uint32_t t1 = v_micros(), d = t1 - t0; if (d < 5000u) edge_dur_us = (edge_dur_us * 3u + d) / 4u;
    eb_note(k, t0, t1, s0, s1);
}


/* ------------------------------------------------------------------ */
/*  index                                                             */
/* ------------------------------------------------------------------ */
static uint32_t idx_t[8], idx_gap[8], idx_n;
static uint32_t pidx_t[2], pidx_n[2];  /* the last two index times known to within POLL_GOOD, and their numbers */
#define POLL_GOOD 250
static uint32_t last_poll, prev_poll;
static uint32_t period_us = 1000000u / WHEEL_HZ;
static uint32_t period_prev_us = 1000000u / WHEEL_HZ;
static int period_seen = 0;          /* one real turn measured: the title can be shown */
/* the last turns (us), for the prediction of the next one */
static uint32_t phist[8]; static unsigned phn = 0;

static void index_poll_now(void)
{
    uint32_t now = v_micros();
    if (GET(VIA_int_flags) & 0x02) {
        SET(VIA_int_flags, 0x02);                     /* clear the CA1 flag */
        uint32_t t = prev_poll + (now - prev_poll) / 2u;
        /* the sensor can bounce on the edge of the hole */
        if (!idx_n || (t - idx_t[idx_n & 7]) > period_us / 4u) {
            idx_n++; idx_t[idx_n & 7] = t; idx_gap[idx_n & 7] = now - prev_poll;
            /* only an edge seen between two close reads is a good time base */
            if (now - prev_poll <= POLL_GOOD) { pidx_t[0] = pidx_t[1]; pidx_n[0] = pidx_n[1]; pidx_t[1] = t; pidx_n[1] = idx_n; }
        }
#ifdef PITREX_SIM
        if (getenv("IDXDBG") && t > 10200000u && t < 10450000u) printf("seen index at %u (polls %u..%u)\n", (unsigned)t, (unsigned)prev_poll, (unsigned)now);
#endif
    }
    prev_poll = now;
    last_poll = now;
}
static inline void index_poll(void)
{
    if (v_micros() - last_poll >= POLL_US) index_poll_now();
}

/* ------------------------------------------------------------------ */
/*  PSG: game sound and motor                                          */
/* ------------------------------------------------------------------ */
static uint8_t game_r7 = 0x3f;     /* the game's mixer bits (0-5) */
static int motor_on = 0;

static void motor(int on)
{
    if (on == motor_on) return;
    if (on) { v_writePSG(7, (game_r7 & 0x3f) | 0x40); v_writePSG(14, 0x80); }
    else    { v_writePSG(14, 0xFF); v_writePSG(7, game_r7 & 0x3f); }
    motor_on = on;
}

/* nothing reaches the sound chip before the title's tune is due (the wheel
   settled and the title held): the cartridge starts its tune as soon as its
   title page is up, in the same slice of emulation, and that bit of tune
   was heard as a strange noise before the title showed. psg_restore() sets
   the chip back from the console's copy when the sound is allowed */
static int sound_ok = 0;
static void psg_out(unsigned reg, unsigned val)
{
    if (reg == 7) { game_r7 = (uint8_t)(val & 0x3f); val = game_r7 | (motor_on ? 0x40 : 0); if (!sound_ok) val |= 0x3f; }
    else if (!sound_ok && reg <= 13) return;
    v_writePSG((uint8_t)reg, (uint8_t)val);
}

/* the three voices off */
static void mute(void)
{
    v_writePSG(8, 0); v_writePSG(9, 0); v_writePSG(10, 0);
}
/* ... and back when the game runs again: the console's sound routine keeps
   a copy of the sound chip in RAM ($C800-$C80D) and writes a register only
   when it differs from that copy. After mute() the copy still held the old
   volumes, so they were never written again: the title's tune (and any
   sound after a pause) stayed silent. The chip is set back from the copy */
extern unsigned snd_regs[16];         /* the emulated sound chip (vxm_vecx.c) */
static void psg_restore(void)
{
    /* from the emulated chip itself, not from the console's copy in RAM:
       Hyperchase's engine noise is written to the chip without going through
       that copy, and after the menu it stayed silent until the next crash
       rewrote it (the copy held other values). The emulated chip holds what
       the game last wrote, whatever the way */
    for (unsigned r = 0; r <= 13; r++) psg_out(r, snd_regs[r] & 0xff);
}

/* ------------------------------------------------------------------ */
/*  speed                                                             */
/* ------------------------------------------------------------------ */
static int32_t duty_q12 = 4096;    /* drive fraction, 0..4096 */
static int32_t integ = 0;
static int spun_up = 0, good_turns = 0;
static uint32_t locked_at = 0;
static uint32_t target_us = 1000000u / WHEEL_HZ;

static int resync_turns = 0;           /* after a pause (file written): turns left to find the speed again */
static uint32_t pause_end = 0;         /* when the last file write ended */
static int blank_pause = 0;            /* after a pause: nothing drawn until the speed is measured again */
/* A file written (menu closed, journal) stops everything for a while: no
   index is read, the drive is off, the wheel coasts. During it the index
   latch keeps one edge however many went by, and that one is seen late:
   the turns measured across the pause are wrong (a 67 ms turn for 45 was
   taken as the speed once, every right turn after it then looked wrong,
   the drive froze at full power and the wheel ran away). So after a pause
   the speed is taken again only from a turn between two indexes both seen
   after it, and nothing is drawn until then (about two turns). */
static uint32_t pause_start = 0;
static void before_pause(void) { pause_start = v_micros(); }
static void after_pause(void)
{
    pause_end = v_micros(); resync_turns = 8; blank_pause = 1;
    /* a long pause (a slow SD card: the journal took seconds) lets the
       wheel run down a long way, to half speed or less. Turn lengths then
       look like two turns of the right speed, and the speed check took one
       for two: the drive held the wheel at half speed for good (picture
       gone, wheel crawling - seen on the console). After such a pause the
       wheel is spun up again from scratch, as at power-on (the game waits
       meanwhile) - but only if no turn of the right speed is found after
       the pause: re-spinning after every pause looked like a crash. */
    (void)pause_start;
}
static void speed_update(void)
{
    static uint32_t seen = 0;
    uint32_t n = pidx_n[1];
    if (n == seen || !pidx_n[0]) { seen = n; return; }
    seen = n;
    uint32_t turns = pidx_n[1] - pidx_n[0];
    if (turns == 0 || turns > 4) return;
    uint32_t p = (pidx_t[1] - pidx_t[0]) / turns;
    if (p < 1000000u / (WHEEL_HZ * 3) || p > 1000000u) return;      /* not a real turn */
    int resync = 0;
    if (spun_up && resync_turns > 0) {
        resync_turns--;
        int fresh = (int32_t)(pidx_t[0] - pause_end) >= 0 && turns == 1 &&
                    p > target_us * 3u / 4u && p < target_us * 5u / 4u;
        if (!fresh) {
            if (!resync_turns) {   /* never found: the wheel ran down too far, spin it up again */
                blank_pause = 0; spun_up = 0; good_turns = 0; duty_q12 = 4096;
            }
            return;
        }
        resync_turns = 0; blank_pause = 0; resync = 1;
    }
    else if (spun_up) {
        /* a wheel cannot change speed by 10 % in one turn: a lost index
           (two turns counted as one) or a misread. Two turns: halve it;
           anything else: ignore it, never kick the motor for it */
        uint32_t k = (p + period_us / 2) / period_us;
        if (k >= 2 && k <= 4) p /= k;
        int32_t dv = (int32_t)p - (int32_t)period_us; if (dv < 0) dv = -dv;
        /* ... but not for ever: once the wheel really is more than 10 % off
           (after a hitch), refusing every turn would freeze the drive where
           it was and let the wheel run away. Four turns in a row that agree
           with each other are believed */
        static uint32_t rej_p = 0; static int rej_n = 0;
        if ((uint32_t)dv * 10u > period_us) {
            int32_t dr = (int32_t)p - (int32_t)rej_p; if (dr < 0) dr = -dr;
            rej_n = (rej_p && (uint32_t)dr * 20u < rej_p) ? rej_n + 1 : 1;
            rej_p = p;
            if (rej_n < 4) {
                if (p * 10u < target_us * 9u) { duty_q12 = 0; integ = 0; }   /* clearly too fast: no drive meanwhile */
                return;
            }
            period_us = p; integ = (p < target_us ? 0 : integ); rej_n = 0;   /* believed: the speed is taken again from here */
        }
        else rej_n = 0;
    }
#ifdef PITREX_SIM
    if (getenv("SPDDBG")) printf("spd t=%.3f p=%u period=%u turns=%u resync=%d duty=%d\n", v_micros()/1e6, p, period_us, turns, resync, duty_q12);
#endif
    period_seen = 1;
    if (resync) phn = 0;
    phist[phn & 7] = p; phn++;
    period_prev_us = resync ? p : period_us;   /* just after a pause: no trend (the coasting is not one) */
    period_us = p;
    int32_t err = (int32_t)p - (int32_t)target_us;                 /* > 0: too slow */
    if (!spun_up) {
        /* full power only while far from the speed; near it the power falls
           with the error. The wheel is heavy: full power up to the target
           overshot to 24 Hz and then took 20 s to slow down again */
        { int32_t d = 480 + err / 2; duty_q12 = d < 0 ? 0 : d > 4096 ? 4096 : d; }
        int32_t tol = (int32_t)target_us / 8;
        good_turns = (err < tol && err > -tol) ? good_turns + 1 : 0;
        if (good_turns >= 3) { spun_up = 1; integ = 480 << 4; locked_at = v_micros(); }
        return;
    }
    integ += err / 8;                     /* gentle: a light wheel must not be kicked */
    if (integ < 0) integ = 0;
    if (integ > (4096 << 4)) integ = 4096 << 4;
    int32_t d = (integ >> 4) + err / 2;
    duty_q12 = d < 0 ? 0 : d > 4096 ? 4096 : d;
}

/* the slowest sector decides the speed: its drawing + the emulation + the
   two edges must fit in a sixth of a turn */
static uint32_t sect_us[PH_N];      /* measured drawing time, last turn */
/* what each sector's lists needed, last turn (lines at their measured cost,
   texts at theirs): more than it drew when the sector was full (kept for
   the car colours; the wheel's speed is still set by what was drawn, as in
   the version tried on the console) */
static uint32_t need_est[PH_N];
static void target_update(void)
{
    /* the turn each sector would need, its share of the turn being fixed by
       the wheel; the heaviest one decides. The wheel is heavy (it takes
       seconds to change speed), so the demand is held for a few seconds
       and only then allowed to fall: the speed changes rarely */
    static uint32_t held = 0, held_at = 0;
    uint32_t need = 0;
    for (int k = 0; k < PH_N; k++) {
        uint32_t deg = WW_SECTOR_DEG[k + 1] - WW_SECTOR_DEG[k];
        /* a narrow sector (Mine Storm's red) holds the player's car, which
           fits it up to 35 turns a second; its explosion does not, and is
           shown a piece at a time rather than slowing the wheel at every
           crash: the narrow sector does not decide the speed */
        if (deg < NARROW_DEG) continue;
        uint32_t t = (sect_us[k] + EMU_US + (k % 3 == 1 ? 2u * EDGE_SAME_US : EDGE_US + EDGE_SAME_US)) * 360u / deg;
        if (t > need) need = t;
    }
    uint32_t now = v_micros();
    if (need >= held || now - held_at > 4000000u) { held = need; held_at = now; }
    need = held;
    /* the title at a steady 22 turns a second, as in
       WEB WARP (IN 3D) and FORTRESS OF NARZOD (IN 3D): its pictures change a lot from
       one second to the next (the "3D" logo is heavy, all in blue), and a
       wheel that kept changing speed for them was seen with stray red
       lines on the logo (blue lines drawn while the other eye was in its
       red). Faster only in the game, where one picture per turn needs it */
    /* (STAR SHIP (IN 3D)) and on the game's message screens, READY CAPTAIN,
       SECTOR...: the wheel sped up on them (an almost empty picture) and
       slowed down again as the game came back; the message faded and
       wavered on the console */
    /* and in the mire: the game runs at 22 turns a second
       (its yellow landscape fills the wheel), the mire, almost empty, went
       up to 27: the phase is in degrees of
       the wheel and the delays it makes up for are in time, so a phase set
       at 27 was off at 22. The mire now turns at the game's speed */
    uint32_t lo = 1000000u / (ww3d_in_game() && !ww3d_msg_screen() && !test_mode ? WHEEL_HZ : WHEEL_HZ_MIN), hi = 1000000u / WHEEL_HZ_MIN;
    if (need < lo) need = lo;
    if (need > hi) need = hi;
    /* faster when lighter, slowly; slower when heavier, at once */
    if (need > target_us) target_us = need;
    else target_us -= (target_us - need) / 16u;
}

/* ------------------------------------------------------------------ */
/*  phase calibration                                                 */
/* ------------------------------------------------------------------ */
/* where the right-blue sector starts after the index edge, in tenths of a
   degree of wheel turn: an angle, so it stays right at any speed */
static int32_t phase_dd = -77;   /* the value found with the mire on Narzod (in 3D): R -7.7 deg */
/* the left eye's colours, in tenths of a degree, relative to half a turn
   after the right eye's: on a headset whose disc is not exactly centred
   between the eyes they do not come exactly 180 degrees later, and no
   single phase suits both eyes. Set in the mire, joystick left / right */
static int32_t eye_dd = 48;      /* and L +4.8 deg */

static void calib_load(void)
{
    FILE *f = fopen("pr3d.ini", "r");
    if (!f) {
        /* no settings of its own yet: the wheel calibration set for
           Star Ship (in 3D), else Pole Position (in 3D), else Hyperchase (in 3D), else
           Web Warp (in 3D), else Fortress of Narzod (in 3D) (same headset, disc, driver,
           file layout: phase, relief, left eye) */
        FILE *g = fopen("ss3d.ini", "r");
        if (!g) g = fopen("pp3d.ini", "r");
        if (!g) g = fopen("hc3d.ini", "r");
        if (!g) g = fopen("ww3d.ini", "r");
        if (!g) g = fopen("nz3d.ini", "r");
        if (!g) return;
        char b[32] = { 0 };
        if (fgets(b, sizeof b, g)) { phase_dd = atoi(b) % 3600; if (phase_dd < 0) phase_dd += 3600; }
        if (fgets(b, sizeof b, g) && fgets(b, sizeof b, g)) { int e = atoi(b); if (e >= -150 && e <= 150) eye_dd = e; }
        fclose(g);
        return;
    }
    char buf[32] = { 0 };
    if (fgets(buf, sizeof buf, f)) phase_dd = atoi(buf);
    phase_dd %= 3600; if (phase_dd < 0) phase_dd += 3600;
    if (fgets(buf, sizeof buf, f)) { int r = atoi(buf); if (r >= 0 && r <= 10) ww3d_relief = r; }
    if (fgets(buf, sizeof buf, f)) { int e = atoi(buf); if (e >= -150 && e <= 150) eye_dd = e; }
    /* 4th line: the wheel (always 0, Narrow Escape: same layout as hc3d.ini) */
    if (fgets(buf, sizeof buf, f)) { /* the wheel */ }
    /* 5th line (as STAR SHIP (IN 3D)): the convergence */
    if (fgets(buf, sizeof buf, f)) { int c = atoi(buf); if (c >= -5 && c <= 5) ww3d_conv = c; }
    fclose(f);
}
static void calib_save(void)
{
#ifdef PITREX_SIM
    { extern void sim_file_pause(void); sim_file_pause(); }   /* simulation only: an SD write stalls the loop */
#endif
    FILE *f = fopen("pr3d.ini", "w");
    if (!f) return;
    fprintf(f, "%ld\n%d\n%ld\n%d\n%d\n", (long)phase_dd, ww3d_relief, (long)eye_dd, 0, ww3d_conv);
    fclose(f);
}

static uint8_t rom[32768], bios[8192];
static unsigned rom_len;

/* ------------------------------------------------------------------ */
/*  one sector                                                        */
/* ------------------------------------------------------------------ */
/* a picture that does not fit in its sector (while the heavy wheel slows
   down) is not cut always at the same place: the next turn starts where
   this one stopped, so every line still shows, less often */
/* ------------------------------------------------------------------ */
/*  text: one shift-register sweep per pixel row (Web Warp (in 3D), as is) */
/* ------------------------------------------------------------------ */
/* a character cell lasts 36 cycles and a pixel 2 (the shift register),
   as in the system's own print loop: same letters as the original */
#define CELL_CYC 36

/* ------------------------------------------------------------------ */
/*  one sector                                                        */
/* ------------------------------------------------------------------ */
/* a picture that does not fit in its sector (while the heavy wheel slows
   down) is not cut always at the same place: the next turn starts where
   this one stopped, so every line still shows, less often */
static int resume_at[PH_N];
/* Text through Malban's own raster print (v_printStringRaster): the one
   the PiTrex menu uses, so it is known to work on this console. Every row
   starts again from the centre; the ramp is switched by port B (shift
   register in its raster mode only while a row is swept). Positions are
   8-bit at scale $7F: one unit = 127 beam units; xSize is the X rate of
   the sweep (a cell is ~18 cycles), ySize the row step (x 1.375 x 19). */
/* The index edge must be read closely (to within POLL_GOOD): it is the only
   speed and position reference. Nothing is polled while a text is printed
   (1.2-2.7 ms) or a long line drawn; when the edge fell during one, every
   turn (where it falls depends on the phase), the speed was no longer
   measured, the drive stayed frozen and the wheel ran away. So before
   anything that takes 'need' us, if the edge is due meanwhile, it is waited
   for, reading the sensor all the time (at most 0.4 ms after it was due) */
static void index_guard(uint32_t need, uint32_t motor_off_at)
{
    if (!idx_n) return;
    uint32_t due = idx_t[idx_n & 7] + period_us;
    int32_t until = (int32_t)(due - v_micros());
    if (until < -300 || until > (int32_t)need + 150) return;
    uint32_t n0 = idx_n, lim = due + 400u, w0 = v_micros();
    while (idx_n == n0 && (int32_t)(v_micros() - lim) < 0) {
        if (motor_on && (int32_t)(v_micros() - motor_off_at) >= 0) motor(0);
        index_poll_now();
    }
    /* the beam stood still in mid-picture while waiting: it drifts. The next
       line starts from the centre (an object drawn across the wait was seen
       split, its second half a few cm away) */
    if (v_micros() - w0 > 50u) consecutiveDraws = 255;
}

/* Malban's raster print (v_printStringBiRasterFont, not
   pipelined), for some of the rows only: 'sel' 1 the rows 1, 3, 5, 7, 2 the
   rows 2, 4, 6. Each row is placed as in the whole print (its own offset
   from the start), so the two halves printed in two colours fall exactly
   on each other's gaps; the time is that of the rows printed */
#ifdef PITREX_SIM
int v_printStringRasterRows(int8_t x, int8_t y, char *s, int8_t xs, int8_t ys, int sel);
#else
extern unsigned char *rasterlines[];
static int v_printStringRasterRows(int8_t x, int8_t y, char *_string, int8_t xSize, int8_t ySize, int sel)
{
    unsigned char delimiter = 0;
    I_SET(VIA_port_b, 0x80);
    ySize = ySize + (ySize >> 2) + (ySize >> 3);
    int8_t movementScale = 0x7f;
    int halfOffset = 0;
    if ((ABS(x) < 64) && (ABS(y) < 64)) { movementScale = 0x7f >> 1; x = x << 1; y = y << 1; }
    if (ABS(ySize * 7) < 64) halfOffset = 1;
    for (int r = sel == 2 ? 1 : 0; r < 7; r += sel == 3 ? 3 : 2) {   /* (3: the rows 1, 4, 7) */
        unsigned char *currentRasterline = rasterlines[r];
        if (!currentRasterline) break;
        int8_t yoffset = (int8_t)(ySize * r);
        unsigned char *string = (unsigned char *)_string;
        ZERO_AND_WAIT();
        UNZERO();
        v_setScale(movementScale);
        v_moveToImmediate8(x, y);
        if (betterRasterPositioning == 1) { ZERO_AND_WAIT(); UNZERO(); v_setScale(movementScale); v_moveToImmediate8(x, y); }
        if (yoffset != 0) {
            if (halfOffset) { v_setScale(10); SET_YSH_IMMEDIATE_8(yoffset << 1); SET_XSH_IMMEDIATE_8(0); }
            else { v_setScale(19); SET_YSH_IMMEDIATE_8(yoffset); SET_XSH_IMMEDIATE_8(0); }
            START_T1_TIMER();
            WAIT_T1_END();
        } else { I_SET(VIA_port_a, 0x00); DELAY_XSH(); }
        I_SET(VIA_port_b, 0x80);
        DELAY_YSH();
        I_SET(VIA_port_b, 0x81);
        DELAY_PORT_B_BEFORE_PORT_A();
        I_SET(VIA_port_a, xSize);
        DELAY_XSH();
        I_SET(VIA_aux_cntl, 0x18);
        I_SET(VIA_port_b, 0x01);
        do {
            ADD_DELAY_CYCLES(17);
            unsigned char charBitmap = currentRasterline[*string - 0x20];
            string++;
            I_SET(VIA_shift_reg, charBitmap);
        } while (*string != delimiter);
        ADD_DELAY_CYCLES(6);
        I_SET(VIA_port_b, 0x81);
        ADD_DELAY_CYCLES(4 + 4 + 1);
#ifdef BEAM_LIGHT_BY_SHIFT
        I_SET(VIA_aux_cntl, 0x98);
#endif
#ifdef BEAM_LIGHT_BY_CNTL
        I_SET(VIA_aux_cntl, 0x80);
#endif
        ADD_DELAY_CYCLES(2);
    }
    I_SET(VIA_shift_reg, 0);
    ZERO_AND_CONTINUE();
    return 0;
}
#endif

static void draw_text_malban(const text_t *t)
{
    char buf[26];
    int n = t->n; if (n <= 0) return; if (n > 24) n = 24;
    memcpy(buf, t->s, (size_t)n); buf[n] = 0;
    int x = t->x / 127, y = t->y / 127;
    x = x < -127 ? -127 : (x > 127 ? 127 : x);
    y = y < -127 ? -127 : (y > 127 ? 127 : y);
    /* the library's raster loop takes about 23 cycles a letter, the
       console's own print about 18: at the same width the letters came out
       wider, the text off to the right (8 mm for the launch message) */
    int xs = (t->cw * 18 / 23 + 9) / 18; if (xs < 1) xs = 1; if (xs > 127) xs = 127;
    int ys = (t->ch / 7 + 13) / 26; if (ys < 1) ys = 1; if (ys > 90) ys = 90;
    /* the library writes the intensity only when it changes, and the
       console's intensity hold leaks away meanwhile (its own warning: "drift
       to zero on completely same intensities"): the title page, texts only,
       all at 127, was printed every turn and never seen. Written every time */
    currentZSH = 0x100;
    v_setBrightness(t->z);
    if (t->rowsel) v_printStringRasterRows((int8_t)x, (int8_t)y, buf, (int8_t)xs, (int8_t)-ys, t->rowsel);
    else v_printStringRaster((int8_t)x, (int8_t)y, buf, (int8_t)xs, (int8_t)-ys, 0);
    if (t->again) {
        /* (STAR SHIP (IN 3D)'s messages) printed a second time at the same place:
           the same dots, twice the light. The library leaves the beam at the
           end of the text: back to a known state first, as after any text */
        consecutiveDraws = 255; currentCursorX = currentCursorY = 0x40000000;
        currentZSH = 0x100;
        v_setBrightness(t->z);
        v_printStringRaster((int8_t)x, (int8_t)y, buf, (int8_t)xs, (int8_t)-ys, 0);
    }
    /* the beam dark again at once: the next thing after a text is often the
       zeroing at the end of the colour, and the beam swept lit from the end
       of the text back to the centre (a fleeting stray line under PLAYER 1) */
    currentZSH = 0x100; v_setBrightness(0);
    consecutiveDraws = 255;
    currentCursorX = currentCursorY = 0x40000000;   /* the beam position is the library's own again */
}

static int text_resume[PH_N];
static uint8_t txt_put_off[PH_N];       /* texts put off this turn, per sector (journal) */
static uint32_t tm_emu, tm_comp; static int16_t tm_late[PH_N];   /* this turn: emulation, composition, late starts (journal) */
static uint32_t prio_us[PH_N];          /* time the priority lines took, last turn */

/* what a text takes: the estimate of turn 214, times what the texts really
   took against it on the last turns (x256) */
static uint32_t txt_q8[PH_N] = { 256, 256, 256, 256, 256, 256 };   /* per sector: the score in a corner costs more than LEVEL */
static inline uint32_t text_base_us(const text_t *t)
{
    uint32_t rows = t->rowsel == 1 ? 4u : (t->rowsel == 2 || t->rowsel == 3) ? 3u : 7u;   /* (a launch message's half: its rows only) */
    return (rows * (uint32_t)(t->n * 22 + 160) * 2u / 3u + 150u) * (1u + t->again);   /* 7 rows, each from the centre (printed twice: twice the time) */
}
static inline uint32_t text_need_us(const text_t *t, int k)
{
    return text_base_us(t) * txt_q8[k] / 256u;
}

#ifndef LONG_LINE
#define LONG_LINE 9000
#endif
#ifndef ERR_BUDGET
#define ERR_BUDGET 300
#endif
static inline void draw_one(const line_t *l, uint32_t motor_off_at)
{
    if (motor_on && (int32_t)(v_micros() - motor_off_at) >= 0) motor(0);
    index_poll();
    index_guard(150, motor_off_at);
    /* the intensity hold leaks: written again every 16 lines even when the
       same (the library skips an unchanged value) */
    if (++lines_since_z >= 16) { lines_since_z = 0; currentZSH = 0x100; }
    /* the library takes a start within 100 units of where the beam stands
       as that same point (no move) but then draws the line's own length
       from the beam: the gap is carried into every following line. Lines
       reordered by depth often start a few dozen units from the last end:
       up on the edges the hawk was seen to jump by 400. Such a start is
       taken exactly at the beam, so the line ends where it should. */
    int32_t sx = l->x0, sy = l->y0;
    if (sx - currentCursorX <= 100 && currentCursorX - sx <= 100 && sy - currentCursorY <= 100 && currentCursorY - sy <= 100) { sx = currentCursorX; sy = currentCursorY; }
    v_directDraw32(sx, sy, l->x1, l->y1, l->z);
    /* a long line ends slightly off (the ramp is cut into whole steps, up to
       1 % of its length): chained, the next lines would carry that error -
       seen with the web's long outer lines in relief. The next line starts
       from the centre again. */
    int ax = l->x1 - l->x0, ay = l->y1 - l->y0; if (ax < 0) ax = -ax; if (ay < 0) ay = -ay;
    /* more generally each line may end up to 1 % of its length (+2) off,
       and chained lines add up: once the possible error passes ERR_BUDGET
       (about 2 % of the screen) the next line starts from the centre again.
       Short lines (most of them) chain as before; long ones near the edges
       (the web's rim, the hawk up on the left) no longer drift */
    static int err_acc;
    if (consecutiveDraws == 255) err_acc = 0;
    err_acc += (ax > ay ? ax : ay) / 100 + 2;
    if (ax > LONG_LINE || ay > LONG_LINE || err_acc > ERR_BUDGET) { consecutiveDraws = 255; err_acc = 0; }
}

/* the texts of a sector: the priority ones (the score) or the others (round
   robin; one that does not fit comes first next turn). 'until': the time
   they must end by */
static void draw_texts(int k, const dlist_t *d, int prio, uint32_t until, uint32_t motor_off_at)
{
    int skipped = -1;
    for (int jj = 0; jj < d->nt; jj++) {
        int i = prio ? jj : text_resume[k] + jj;
        if (i >= d->nt) i -= d->nt;
        if (i < 0 || i >= d->nt) i = jj;
        if ((d->t[i].prio != 0) != (prio != 0)) continue;
        if ((int32_t)(v_micros() + text_need_us(&d->t[i], k) - until) >= 0) {
            if (skipped < 0) skipped = i;
            txt_put_off[k]++;
#ifdef PITREX_SIM
            { extern long sim_tcut[6]; sim_tcut[k]++; if (getenv("CUTDBG")) printf("TCUT t=%.2f k=%d [%.10s] prio %d st=%d need %u left %d\n", v_micros()/1e6, k, d->t[i].s, prio, ww3d_stage(), text_need_us(&d->t[i], k), (int)(until - v_micros())); }
#endif
            continue; }
        if (motor_on && (int32_t)(v_micros() - motor_off_at) >= 0) motor(0);
        index_poll();
        index_guard(text_need_us(&d->t[i], k), motor_off_at);
        uint32_t t0 = v_micros();
#ifdef PITREX_SIM
        if (getenv("TXTDRAW") && strstr(d->t[i].s, getenv("TXTDRAW"))) printf("TDRAW t=%.2f k=%d [%s] x=%d y=%d cw=%d n=%d\n", v_micros()/1e6, k, d->t[i].s, d->t[i].x, d->t[i].y, d->t[i].cw, d->t[i].n);
#endif
        draw_text_malban(&d->t[i]);
        uint32_t q = (v_micros() - t0) * 256u / text_base_us(&d->t[i]);
        q = q < 128u ? 128u : (q > 1024u ? 1024u : q);
        txt_q8[k] = (txt_q8[k] * 7u + q) / 8u;
        index_poll();
    }
    if (!prio) text_resume[k] = skipped < 0 ? 0 : skipped;
}

/* what a line takes, per sector (us x 16), measured as they are drawn */
static uint32_t line_q4[PH_N] = { 50 * 16, 50 * 16, 50 * 16, 50 * 16, 50 * 16, 50 * 16 };
static uint32_t acc_us, acc_n;

/* the priority lines (the mountains, then the ship): every turn */
static void draw_prio(int k, const dlist_t *d, int np, uint32_t t_end, uint32_t motor_off_at)
{
    uint32_t b0 = v_micros();
    for (int i = 0; i < np; i++) {
        if ((int32_t)(v_micros() - t_end) >= 0) {
#ifdef PITREX_SIM
            { extern long sim_bcut[6], sim_bcutl[6]; sim_bcut[k]++; sim_bcutl[k] += np - i; if (getenv("CUTDBG")) printf("BCUT t=%.2f k=%d left=%d of %d n=%d nt=%d st=%d took=%u\n", v_micros()/1e6, k, np - i, np, d->n, d->nt, ww3d_stage(), v_micros() - b0); }
#endif
            break;
        }
        draw_one(&d->l[i], motor_off_at); acc_n++;
    }
    prio_us[k] = v_micros() - b0; acc_us += prio_us[k];
}

/* ordinary lines j.. (round robin from 'first'), until 'until'; returns
   where it stopped */
static int draw_rest(int k, const dlist_t *d, int np, int first, int j, uint32_t until, uint32_t motor_off_at, int last)
{
    const int rest = d->n - np;
    uint32_t r0 = v_micros();
    for (; j < rest; j++) {
        int i = first + j; if (i >= rest) i -= rest;
        if ((int32_t)(v_micros() - until) >= 0) {
            if (last) {                           /* never into the next colour */
                resume_at[k] = i;
#ifdef PITREX_SIM
                { extern long sim_dcut[6], sim_dcutl[6]; sim_dcut[k]++; sim_dcutl[k] += rest - j; { extern int ww3d_scene(void); extern long sim_scut[128][6]; sim_scut[ww3d_scene() & 127][k] += rest - j; } if (getenv("CUTDBG")) printf("DCUT t=%.2f k=%d left=%d of %d st=%d nt=%d [%.12s] [%.12s]\n", v_micros()/1e6, k, rest - j, rest, ww3d_stage(), d->nt, d->nt ? d->t[0].s : "", d->nt > 1 ? d->t[1].s : ""); }
#endif
            }
            break;
        }
        draw_one(&d->l[np + i], motor_off_at); acc_n++;
    }
    acc_us += v_micros() - r0;
    return j;
}

/* One sector. The edges between the two eyes are the start of each blue
   sector and the end of each red one: there, for a moment, the other eye
   still (or already) sees through its own filter, and sees this eye's
   picture - shifted by the whole disparity. A blue enemy entering at the
   top of the screen (disparity at its largest) was drawn first thing in
   the blue sector and seen by the other eye through its red filter: a red
   copy beside it, gone as the enemy came down (disparity going to zero).
   So what has no disparity (the texts) or little goes near those edges,
   and the lines come in order of disparity (the core sorts them):
     blue   texts, then the lines from flat to deep
     red    priority lines (mountains, then the ship), the lines from deep
            to flat, the texts last
     green  (both its edges are with the same eye) as before: some lines,
            the score, the priority lines, the texts, the rest */
static void wait_until(uint32_t when, uint32_t motor_off_at);
static uint32_t blue_wait_us;      /* the late start of a blue sector: not drawing time */
static void draw_sector(int k, const dlist_t *d, uint32_t t_end, uint32_t motor_off_at)
{
    const int np = d->np < d->n ? d->np : d->n, rest = d->n - np;
    const int first = (resume_at[k] > 0 && resume_at[k] < rest) ? resume_at[k] : 0;
    currentZSH = 0x100; lines_since_z = 0;                  /* a fresh intensity for this colour */
    consecutiveDraws = 255;    /* and a fresh zero: the beam waited through the emulation (ms) */
    resume_at[k] = 0;

    uint32_t text_us = 0, ptext_us = 0;
#ifdef PITREX_SIM
    if (getenv("SECDBG") && d->nt) printf("SEC k=%d avail %d nt %d\n", k, (int)(t_end - v_micros()), d->nt);
#endif
    for (int i = 0; i < d->nt; i++) { text_us += text_need_us(&d->t[i], k); if (d->t[i].prio) ptext_us += text_need_us(&d->t[i], k); }

    acc_us = acc_n = 0;
    if (WW_SECTOR_DEG[k + 1] - WW_SECTOR_DEG[k] < NARROW_DEG) {   /* Mine Storm's red: the car first, at once */
        /* its texts' time kept, as in the other red: the
           rest of the lines filled the sector and NEXT PLAYER READY's red
           rows were put off nearly every turn in the left eye (the right one
           had them: the two eyes saw different words). And the priority
           texts were never drawn here at all */
        draw_prio(k, d, np, t_end - ptext_us, motor_off_at);
        int j = draw_rest(k, d, np, first, 0, t_end - text_us, motor_off_at, 0);
        draw_texts(k, d, 1, t_end, motor_off_at);
        draw_texts(k, d, 0, t_end, motor_off_at);
        draw_rest(k, d, np, first, j, t_end, motor_off_at, 1);
    } else if (k % 3 == 0) {                                /* blue */
        /* the texts first, but never at the cost of the lines: only in the
           time the lines leave (as measured on the last turns) */
        /* (the priority lines only: a message comes before the blue of the
           other cars, which take their turn round the following turns; in
           red, PREPARE TO QUALIFY was put off every turn on the console) */
        uint32_t lines_us = (uint32_t)np * line_q4[k] / 16u;
        /* blue begins as the other eye's red ends: a blue line drawn while
           that red filter is still partly in front of the other eye is seen
           there in red. Blue starts late, as in HYPERCHASE (IN 3D) 0.9: two
           thirds of what the sector leaves free come first, the rest is kept
           at the end (the "3D" logo, all in blue) */
        {
            uint32_t all_us = (uint32_t)d->n * line_q4[k] / 16u;
            int32_t slack = (int32_t)(t_end - v_micros()) - (int32_t)(all_us + text_us) - 200;
            /* (STAR SHIP (IN 3D)) not on a message screen: READY CAPTAIN, SECTOR...
               begin at once, with the whole sector before them, never cut */
            if (ww3d_msg_screen()) slack = 0;
            if (slack > 90) { uint32_t w0 = v_micros(); wait_until(w0 + (uint32_t)(slack * 2 / 3), motor_off_at); blue_wait_us = v_micros() - w0; }
        }
        uint32_t tx_end = (int32_t)(t_end - v_micros()) > (int32_t)lines_us ? t_end - lines_us : v_micros();
        draw_texts(k, d, 1, t_end, motor_off_at);   /* the priority ones (the warning, the trophy room's) always: put off only if the sector cannot hold them at all */
        draw_texts(k, d, 0, tx_end, motor_off_at);
        draw_prio(k, d, np, t_end, motor_off_at);
        draw_rest(k, d, np, first, 0, t_end, motor_off_at, 1);
    } else if (k % 3 == 2) {                                /* red */
        draw_prio(k, d, np, t_end - ptext_us, motor_off_at);
        int j = draw_rest(k, d, np, first, 0, t_end - text_us, motor_off_at, 0);
        draw_texts(k, d, 1, t_end, motor_off_at);
        draw_texts(k, d, 0, t_end, motor_off_at);
        draw_rest(k, d, np, first, j, t_end, motor_off_at, 1);
    } else {                                                /* green */
        int32_t avail = (int32_t)(t_end - v_micros());
        int32_t lead = (avail - (int32_t)prio_us[k] - (int32_t)text_us) / 2;
        /* a text never right at the start of green: just after the blue of
           the same eye, part of it was seen through the blue filter (the
           messages looked blue and green when green was full, with the
           COLOR+ mountain). Lines first, or a short wait */
        if (text_us && lead < 700 && avail > (int32_t)text_us + 1400) lead = 700;
        uint32_t lead_end = v_micros() + (uint32_t)(lead > 0 ? lead : 0);
        int j = draw_rest(k, d, np, first, 0, lead_end, motor_off_at, 0);
        if (text_us && (int32_t)(lead_end - v_micros()) > 0) wait_until(lead_end, motor_off_at);
        draw_texts(k, d, 1, t_end, motor_off_at);
        draw_prio(k, d, np, t_end, motor_off_at);
        draw_texts(k, d, 0, t_end, motor_off_at);
        draw_rest(k, d, np, first, j, t_end, motor_off_at, 1);
    }
    if (acc_n >= 8) line_q4[k] = (line_q4[k] * 3u + acc_us * 16u / acc_n) / 4u;
    v_zeroWait();
}

/* The console's emulation (8.5 ms a turn, measured on the console) runs in
   the waits: the edges of the sectors and whatever a sector leaves free.
   It used to run at the start of every sector, and the drawing then started
   0.2-0.4 ms late, every sector. It is owed time (what has passed since it
   last ran), run in slices that are started only if they end in time */
static int emu_enabled = 0;
static uint32_t emu_owed_us = 0;          /* console time not yet run (microseconds) */
static uint32_t emu_slice_us = 300;       /* longest time a slice took (us) */
static input_t *emu_in;
static uint32_t emu_t;
/* time owed is counted in microseconds and turned into cycles (x 1.5) only
   when a slice runs: counted in cycles at every call of the wait loop (about
   every microsecond), the rounding lost a third of the console's time */
static void emu_owe(void)
{
    uint32_t now = v_micros();
    emu_owed_us += now - emu_t; emu_t = now;
    if (emu_owed_us > 40000u) emu_owed_us = 40000u;      /* at most 40 ms behind (as before) */
}
static uint32_t emu_motor_off_at;          /* the drive's end in the current sector (for index_guard) */
static void emu_slice(uint32_t us)                        /* runs 'us' of console time (even) */
{
    /* the sensor is not read while the console runs: never across the
       index edge (a slice that did read it 0.3 ms late, turn after turn:
       the wheel's position was lost, a false speed was taken, it ran away) */
    index_guard(emu_slice_us + 60, emu_motor_off_at);
    uint32_t e0 = v_micros();
    ww3d_run(us * 3u / 2u, emu_in);
    uint32_t e = v_micros() - e0;
    tm_emu += e;
    if (e > emu_slice_us) emu_slice_us = e;              /* the slowest slice seen ... */
    else emu_slice_us -= (emu_slice_us - e) / 64u;       /* ... slowly forgotten */
    emu_owed_us -= us;
    index_poll_now();
}
static void emu_catch_up(uint32_t until)
{
    if (!emu_enabled) { emu_t = v_micros(); emu_owed_us = 0; return; }
    emu_owe();
    while (emu_owed_us >= 200u && (int32_t)(until - v_micros()) > (int32_t)emu_slice_us + 30) {
        if (ww3d_waiting()) { emu_owed_us = 0; break; }     /* this turn's picture is done */
        uint32_t us = emu_owed_us > 666u ? 666u : emu_owed_us & ~1u;   /* at most 1000 cycles (short: the sensor is read between) */
        emu_slice(us);
        emu_owe();
    }
}
/* runs what is owed beyond 'keep_us', now, whatever the time */
static void emu_force(uint32_t keep_us)
{
    emu_owe();
    while (emu_owed_us > keep_us + 1u) {
        if (ww3d_waiting()) { emu_owed_us = 0; break; }
        uint32_t us = emu_owed_us - keep_us > 666u ? 666u : (emu_owed_us - keep_us) & ~1u;
        if (!us) break;
        emu_slice(us);
    }
}

/* waits until 'when', keeping the index and the motor up to date, and
   running the console meanwhile */
static void wait_until(uint32_t when, uint32_t motor_off_at)
{
    while ((int32_t)(v_micros() - when) < 0) {
        if (motor_on && (int32_t)(v_micros() - motor_off_at) >= 0) motor(0);
        index_poll();
        /* a slice must also end before the drive pulse does */
        emu_motor_off_at = motor_off_at;
        emu_catch_up(motor_on && (int32_t)(motor_off_at - when) < 0 ? motor_off_at : when);
        if (motor_on && (int32_t)(v_micros() - motor_off_at) >= 0) motor(0);
    }
}

/* ------------------------------------------------------------------ */
/*  files, messages                                                   */
static void message(const char *a, const char *b)
{
    usePipeline = 1;
    for (;;) {
        v_WaitRecal();
        v_setBrightness(80);
        v_printStringRaster(-110, 40, (char *)a, 40, -5, 0);
        v_printStringRaster(-120, -10, (char *)b, 40, -5, 0);
        v_printStringRaster(-110, -60, "SEE PR3DROM.TXT", 40, -5, 0);
        if ((v_directReadButtons() & 0x0f) == 0x0f) returnToPiTrex();
    }
}

/* The console's system ROM is already on the card, inside Malban's Vectrex
   emulators (they carry it in their image). It is found there by its
   structure only: an 8192-byte block whose last 16 bytes are the 6809
   vectors of the console (interrupts into RAM $CBxx, reset to $F000). */
static int rom_from_emulator(uint8_t *dst)
{
    static const char *const IMG[] = { "piZero2/vectrexexact.img", "piZero2/vectrexspeedy.img", "piZero2/vectrexlineart.img",
                                       "piZero1/vectrexexact.img", "piZero1/vectrexspeedy.img", "vectrexexact.img", 0 };
    for (int i = 0; IMG[i]; i++) {
        FILE *f = fopen(IMG[i], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
        uint8_t *d = (n > 8192 && n < (16L << 20)) ? malloc((size_t)n) : 0;
        if (d && fread(d, 1, (size_t)n, f) == (size_t)n) {
            for (long a = 0; a + 8192 <= n; a++) {
                const uint8_t *v = d + a + 0x1FF2;
                if (v[12] != 0xF0 || v[13] != 0x00) continue;          /* reset -> $F000 */
                int ok = 1;
                for (int k = 0; k < 12; k += 2) if (v[k] != 0xCB) { ok = 0; break; }
                if (!ok) continue;
                memcpy(dst, d + a, 8192);
                free(d); fclose(f);
                return 1;
            }
        }
        free(d); fclose(f);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* controllers: the drive is off (end of a sector), port A is an input.
   The gestures below go by how many buttons are held, not which ones: the
   headset's wiring does not promise that button 1 is really bit 0, and a
   combination picked by position (buttons 1+4, say) can silently fail on a
   console where the bits land in another order, while "all four" still
   works because it does not depend on the order at all - exactly what was
   seen: the mire and the calibration never responded, only the four-button
   hold did. Any two together: the test pattern (the mire). Any three,
   with the joystick: the phase. All four, briefly: reset the game, as on a
   real Vectrex; held longer: back to the PiTrex menu. */
static int want_reset = 0;

/* in-game options menu: buttons 1 and 2 together open it (Polar Rescue
   uses 1 for the sonar, 2 and 3 for its speed, 4 to fire; as in POLE POSITION (IN 3D), where they are the
   two gears; buttons 1..4 = bits 0..3,
   as documented in input_t). Page 1: relief, joystick left/right, slow
   steps (0 none - colour only - to 10, 8 is the tuned default). Button 3
   from there: page 2, the mire (BERZERK IN COLOR's: its bars at the very
   edges of their sector), joystick left/right now adjusts the phase (the
   same calibration as the combined-button gesture, kept as well); button 3
   again: back to page 1.
   Button 1 or 4 from either page: save and back to the game. */
static int menu_page = 0;
static int32_t menu_was_phase, menu_was_eye; static int menu_was_relief, menu_was_wheel, menu_was_conv;   /* the settings when the menu was opened */
static int colour_step = 0, conv_step = 0;
static uint8_t prev_buttons = 0;
static int relief_step = 0, phase_step = 0;
static int gest23 = 0;                    /* buttons 2 + 3 held together: the menu, once let go */
static uint8_t held_back = 0;             /* 2 or 3 just pressed alone, not yet given to the game */
static uint32_t held_since = 0;
static uint8_t pulse_mask = 0; static uint32_t pulse_until = 0;   /* a short press given to the game late */
#define GESTURE_US 120000u                /* the other one of 2 + 3 may come this long after the first */
static int want_save = 0;                 /* settings to write (done between two turns) */
static uint8_t menu_held = 0;              /* buttons held from the game when the menu opened */
static int want_log = 0;                  /* the journal to write (button 2 in the menu) */
static int menu_both = 0;                 /* buttons 1 and 2 pressed together in the menu: ignored until both are let go */
static int logn = 0, log_done = 0;       /* turns recorded in the journal (it keeps the last LOGN) */

/* what the console really reads on the buttons: every change, written at
   the end of ww3dlog.txt (so a gesture that does not work can be seen) */
#define BTNLOGN 96
static struct { uint32_t t; uint8_t b; } btnlog[BTNLOGN]; static int btnlog_n = 0;

static void read_input(input_t *in, int *calibrating, int *quit_hold)
{
    motor(0);
    ioDone = 0;
    uint8_t btn = v_directReadButtons();
    irqJoyAnalog = 1 + 2;                 /* joystick 1, both axes */
    v_readJoystick1Analog();
    in->buttons = (uint8_t)(btn & 0x0f);
    in->jx = currentJoy1X; in->jy = currentJoy1Y;
    if (btn != prev_buttons) { btnlog[btnlog_n % BTNLOGN].t = v_micros(); btnlog[btnlog_n % BTNLOGN].b = btn; btnlog_n++; }   /* the last 96 changes */
    uint8_t now = in->buttons, was = (uint8_t)(prev_buttons & 0x0f);
    uint8_t released = (uint8_t)(was & ~now);
    prev_buttons = btn;

    /* ---- the four buttons together: back to the PiTrex menu at once (the
       PiTrex's own rule), from anywhere, the menu included ---- */
    if (now == 0x0f) { motor(0); mute(); returnToPiTrex(); }

    /* ---- the menu owns the controller; the game is paused ---- */
    if (menu_page) {
        /* the buttons still held from the game when the menu opened (the
           accelerator, 3 or 4, under 1 + 2) are not the menu's: letting go
           of the accelerator closed the menu at once (button 4 = keep and
           leave), and nothing answered while it was held */
        released = (uint8_t)(released & ~menu_held);
        menu_held = (uint8_t)(menu_held & now);
        now = (uint8_t)(now & ~menu_held);
        if (menu_page == 1) {
            /* one axis at a time, the stronger one: a push a little off
               the line changed the phase without anyone seeing it */
            int ax = in->jx < 0 ? -in->jx : in->jx, ay = in->jy < 0 ? -in->jy : in->jy;
            if (ax >= ay) in->jy = 0; else in->jx = 0;
            if (test_mode && edge_test) {
                /* the EDGE test: left / right, the marks' time, 0.1 ms a push
                   (held: repeats after half a second) */
                int de = in->jx > 60 ? 1 : in->jx < -60 ? -1 : 0;
                if (de) {
                    if (edge_step == 0 || (edge_step >= 11 && (edge_step - 11) % 2 == 0)) edge_off_us += de * 100;
                    edge_step++;
                    if (edge_off_us > 3000) edge_off_us = 3000;
                    if (edge_off_us < 0) edge_off_us = 0;
                } else edge_step = 0;
                in->jy = 0;                          /* the phase does not move during the test */
            }
            else if (test_mode) {
                /* in the mire, left / right: the left eye's offset, a tenth
                   of a degree per push (held: repeats after half a second) */
                int de = in->jx > 60 ? 1 : in->jx < -60 ? -1 : 0;
                if (de) {
                    if (relief_step == 0 || (relief_step >= 11 && (relief_step - 11) % 2 == 0)) eye_dd += de;
                    relief_step++;
                    if (eye_dd > 150) eye_dd = 150;
                    if (eye_dd < -150) eye_dd = -150;
                } else relief_step = 0;
            }
            else if (in->jx > 60) { if (++relief_step >= 6) { relief_step = 0; if (ww3d_relief < 10) ww3d_relief++; } }
            else if (in->jx < -60) { if (++relief_step >= 6) { relief_step = 0; if (ww3d_relief > 0) ww3d_relief--; } }
            else relief_step = 0;
            /* joystick up / down: the wheel's phase, step by step: each push
               moves it a tenth of a degree, once; held, it repeats after
               half a second (one step every 2 turns, about 1 degree a
               second). The paused picture behind shows the effect at once */
            /* joystick up / down outside the mire: the convergence (as STAR
               SHIP (IN 3D)), the whole game further back (up) or nearer (down),
               one step a push; held, it repeats after half a second */
            colour_step = 0;
            if (!test_mode) {
                int cd = in->jy > 60 ? 1 : in->jy < -60 ? -1 : 0;
                if (cd) {
                    if (conv_step == 0 || (conv_step >= 11 && (conv_step - 11) % 6 == 0)) ww3d_conv += cd;
                    conv_step++;
                    if (ww3d_conv > 5) ww3d_conv = 5;
                    if (ww3d_conv < -5) ww3d_conv = -5;
                } else conv_step = 0;
            }
            int dir = !test_mode ? 0 : in->jy > 60 ? 1 : in->jy < -60 ? -1 : 0;   /* in the mire only */
            if (dir) {
                if (phase_step == 0 || (phase_step >= 11 && (phase_step - 11) % 2 == 0)) phase_dd += dir;
                phase_step++;
            } else phase_step = 0;
            /* button 3: the mire (bars at the sector edges, as BERZERK IN
               COLOR), on / off. (The EDGE tests are left out: on the console
               they showed nothing that the bars do not) */
            if ((released & 0x04) && !now) { test_mode ^= 1; edge_test = 0; edge_off_us = 0; }
            if (phase_dd < 0) phase_dd += 3600;
            if (phase_dd >= 3600) phase_dd -= 3600;
        } else {
            if (in->jx > 60) phase_dd += 5;           /* half a degree per turn */
            if (in->jx < -60) phase_dd -= 5;
            if (phase_dd < 0) phase_dd += 3600;
            if (phase_dd >= 3600) phase_dd -= 3600;
        }
        /* button 4: keep the new settings (saved); button 1: give them up,
           back to those of when the menu was opened (nothing written) */
        /* buttons 1 and 2 pressed together in the menu (the gesture that
           opens it, again): nothing at all. They used to do both at once,
           close the menu (1) and write the journal (2): the game ran again
           while the journal was written, and the cartridge restarted */
        if ((now & 0x03) == 0x03) menu_both = 1;
        if (menu_both) { if (!(now & 0x03)) menu_both = 0; released &= (uint8_t)~0x03; }
        if ((released & 0x02) && !now && logn) want_log = 1;     /* button 2: the journal of the last turns, to pr3dlog.txt */
        if ((released & 0x08) && !now) { menu_page = 0; test_mode = 0; edge_test = 0; want_save = 1; }
        else if ((released & 0x01) && !now) {
            menu_page = 0; test_mode = 0; edge_test = 0;
            phase_dd = menu_was_phase; eye_dd = menu_was_eye; ww3d_relief = menu_was_relief; ww3d_conv = menu_was_conv; (void)menu_was_wheel;
        }
        in->buttons = 0; in->jx = 0; in->jy = 0;
        *calibrating = 0; *quit_hold = 0;
        index_poll_now();
        return;
    }

    /* ---- buttons 1, 2 and 3 together open the menu, once all are let go.
       Polar Rescue uses button 1 (pause), 2 and 3 (reverse and forward
       thrust) and 4 (fire): with 1 + 2 (POLE POSITION (IN 3D)'s gesture) the
       menu opened in a game, and its button 2 wrote the journal (black
       screen, wheel stopped). A 1, 2 or 3 alone reaches the game 0.12 s
       late; the menu opens even while button 4 is held.
       Fingers never land together: a 1 or a 2 pressed alone is held back
       from the game for 0.12 s; if the other one comes meanwhile it is the
       menu and the game sees neither, otherwise the game gets it then. The
       shield and the lasers are never held back ---- */
    {
        uint32_t tn = v_micros();
        uint8_t new12 = (uint8_t)(now & ~was & 0x07);
        if ((now & 0x07) == 0x07 && !ww3d_flat) { gest23 = 1; held_back = 0; }   /* buttons 1 + 2 + 3: 1 and 2 are the pause and the reverse thrust, often pressed together in a game */
        if (gest23) {
            in->buttons &= (uint8_t)~0x07;
            if (!(now & 0x07)) {               /* all three let go: the menu */
                gest23 = 0; menu_page = 1; relief_step = 0; menu_held = now;
                menu_was_phase = phase_dd; menu_was_eye = eye_dd; menu_was_relief = ww3d_relief; menu_was_conv = ww3d_conv; menu_was_wheel = ww3d_wheel; colour_step = 0; conv_step = 0;
                mute();
            }
        } else {
            if (new12 && !ww3d_flat && !held_back) { held_back = new12; held_since = tn; }
            if (held_back && !(now & held_back)) {
                /* let go before the time was up: a short press (a quick
                   change of gear) - the game still gets it, for 0.1 s */
                pulse_mask = held_back; pulse_until = tn + 100000u; held_back = 0;
            }
            if (held_back && tn - held_since >= GESTURE_US) held_back = 0;   /* long enough: the game's */
            in->buttons &= (uint8_t)~held_back;
            if (pulse_mask) { if ((int32_t)(pulse_until - tn) > 0) in->buttons |= pulse_mask; else pulse_mask = 0; }
        }
    }

    /* ---- combinations: by how many buttons are held ----
       two together, one second: the mire on/off
       three, with the joystick left/right: the phase
       (four: back to the PiTrex menu, above) */
    int nb = 0; for (int b = 0; b < 4; b++) if (now & (1 << b)) nb++;
    *quit_hold = 0;
    /* no three-button gesture (as POLE POSITION (IN 3D) 0.9): buttons 1 + 2 (the
       menu) may be pressed while the shield or the lasers are held: three
       buttons. The phase is set in the menu's mire */
    (void)calibrating;
    index_poll_now();
}

/* the menu: the paused picture, the relief level written in the blue
   sectors (raster text, as the console prints) and a gauge of 10 marks */
static void menu_overlay(turn_t *T, int relief, int mire)
{
    /* one colour only (in violet, blue + red, the two never fell exactly on
       each other: the menu was seen doubled), and the blue one: the paused
       game's texts are left out meanwhile, so blue has the room and the
       picture behind (green, red) is drawn exactly as before. The texts are
       printed as the console prints them, first in their sector */
    static const uint8_t BLUE[3] = { 16, 0, 0 };
    extern int ww3d_text_prio;
    ww3d_text_prio = 1;
    if (mire && edge_test) {
        char b1[32], b2[32];
        snprintf(b1, sizeof b1, "EDGE %s", edge_test == 1 ? "END" : "START");
        snprintf(b2, sizeof b2, "%s%d.%d MS", edge_test == 1 ? "+" : "-", edge_off_us / 1000, (edge_off_us / 100) % 10);
        dl_text(T, BLUE, b1, 99, -6000, 9500, 900, 1400, 1, 7, 0, 127);
        dl_text(T, BLUE, b2, 99, -6000, 6500, 900, 1400, 1, 7, 0, 127);
        snprintf(b2, sizeof b2, "MARKS %d.%d MS", (int)(edge_dur_us / 1000u), (int)(edge_dur_us / 100u % 10u));
        dl_text(T, BLUE, b2, 99, -6000, 3500, 900, 1400, 1, 7, 0, 127);
        ww3d_text_prio = 0;
        return;
    }
    if (mire) {
        /* each eye reads only its own setting: the right one with the left
           eye closed, the left one with the right eye closed */
        int v = phase_dd > 1800 ? phase_dd - 3600 : phase_dd, a = v < 0 ? -v : v;
        int ev = (int)eye_dd, ea = ev < 0 ? -ev : ev;
        char rb[32], lb[32];
        snprintf(rb, sizeof rb, "R %s%d.%d (CLOSE L)", v < 0 ? "-" : "", a / 10, a % 10);
        snprintf(lb, sizeof lb, "L %s%d.%d (CLOSE R)", ev < 0 ? "-" : "", ea / 10, ea % 10);
        dl_text(T, BLUE, rb, 99, -6000, 9500, 900, 1400, 1, 7, 0, 127);
        T->ph[PH_LB].nt--;                                  /* right eye only */
        dl_text(T, BLUE, lb, 99, -6000, 9500, 900, 1400, 1, 7, 0, 127);
        T->ph[PH_RB].nt--;                                  /* left eye only */
        ww3d_text_prio = 0;
        return;
    }
    int n0[PH_N]; for (int p = 0; p < PH_N; p++) n0[p] = T->ph[p].n;
    const int D = relief > 0 ? -5200 : 0;      /* well in front of the game, but flat at relief 0 */
    /* over the gauge, - and + at its ends */
    char buf[24]; snprintf(buf, sizeof buf, "-  3D %d  +", relief);
    dl_text(T, BLUE, buf, 99, -5200, -12900, 900, 1400, 1, 7, D, 127);
    /* under the gauge, the convergence (joystick up / down), as STAR SHIP
       3D (POLE POSITION (IN 3D) knows only the Narrow Escape wheel: no wheel
       line, no colour icons) */
    snprintf(buf, sizeof buf, "CONV %s%d", ww3d_conv > 0 ? "+" : "", ww3d_conv);
    dl_text(T, BLUE, buf, 99, -3600, -10300, 900, 1400, 1, 7, D, 127);
    ww3d_text_prio = 0;
    for (int i = 0; i < 10; i++) {
        int x = -5000 + i * 1000, h = i < relief ? 900 : 250;
        for (int e = 0; e < 2; e++) {
            int sh = e ? -D / 2 : D / 2;       /* right eye x + D/2, left eye x - D/2 */
            dlist_t *d = &T->ph[e ? PH_LB : PH_RB];   /* blue, as the text */
            dl_add(d, x + sh + 150, -15200, x + sh + 150, -15200 + h, 127);   /* one line a mark */
        }
    }
    /* the menu's lines go to the front of their lists and join the priority
       lines: drawn every turn, whatever the paused picture behind needs */
    static line_t tmp[MAXLINES];
    for (int p = 0; p < PH_N; p++) {
        dlist_t *dd = &T->ph[p];
        int k = dd->n - n0[p]; if (k <= 0) continue;
        memcpy(tmp, &dd->l[n0[p]], (size_t)k * sizeof(line_t));
        memmove(&dd->l[k], &dd->l[0], (size_t)n0[p] * sizeof(line_t));
        memcpy(&dd->l[0], tmp, (size_t)k * sizeof(line_t));
        dd->np += k;
    }
}

/* colour test: each sector draws a box of its own place, left to right:
   the right eye must see blue, green, red boxes in places 1-3, the left eye
   in places 4-6, and nothing else, steady */
static void test_lists(turn_t *T)
{
    /* each bar once, in the middle of its colour (traced again and again to
       fill the sector edge to edge, the green one, which also carries the
       PH / G line, no longer fitted: it flickered and was never clean). Up
       and down in turn: no blank return of the beam. Added after what the
       lists already hold (the menu) */
    for (int k = 0; k < PH_N; k++) {
        dlist_t *d = &T->ph[k];
        int x0 = -14000 + k * 4800;
        for (int j = 0; j <= 12 && d->n < MAXLINES; j++) {
            line_t *l = &d->l[d->n++];
            l->x0 = l->x1 = (int16_t)(x0 + j * 300);
            l->y0 = (int16_t)(j & 1 ? 5000 : -5000); l->y1 = (int16_t)-l->y0; l->z = 110;
        }
    }
}

/* timing log: one line per turn, the last 1200 turns of the game kept in
   memory all the time; written to pp3dlog.txt only on request, with
   button 2 in the menu (the game is paused then). It used to be written by
   itself some 50 s into the game, which stopped the game for a moment */
typedef struct { uint32_t t, p, gap; int32_t base_off; uint16_t duty, hz10; uint16_t us[PH_N]; uint16_t n[PH_N]; uint8_t st; uint8_t nt[PH_N], off[PH_N]; uint16_t emu, comp; int16_t late[PH_N]; int16_t ph, eye; uint16_t txq, txq2; int16_t eba[PH_N], ebb[PH_N]; uint8_t ebn[PH_N]; uint8_t mode; } logrec_t;
static uint8_t log_st;              /* this turn: stage, title ready, title held, game running, picture on, wheel locked */
#define LOGN 1200
static logrec_t logbuf[LOGN];
static void log_write(void)
{
#ifdef PITREX_SIM
    { extern void sim_file_pause(void); sim_file_pause(); }   /* simulation only: an SD write stalls the loop */
#endif
    /* put together in a 1 KB buffer, written each time it fills: some 250
       writes instead of 15000 tiny ones (which took the card seconds while
       the wheel ran down). One single write of the whole 250 KB hung the
       PiTrex (empty file, everything stopped): about 1 KB at a time, the
       size the line-by-line writes reached the card in, which worked */
    FILE *f = fopen("pr3dlog.txt", "w");
    if (!f) { log_done = 1; return; }
    static char jb[1024 + 512];
    size_t jn = 0;
#define JP(...) do { int w_ = snprintf(jb + jn, sizeof jb - jn, __VA_ARGS__); if (w_ > 0) jn += (size_t)w_; if (jn > sizeof jb - 1) jn = sizeof jb - 1; if (jn >= 1024) { fwrite(jb, 1, jn, f); jn = 0; } } while (0)
    {
        JP("t_us period_us idx_gap_us base-idx_us duty/4096 target_hz*10 | us per sector 0..5 | lines per sector 0..5 | stage title_ready title_held game_running picture_on wheel_locked | texts per sector 0..5 | texts put off per sector 0..5 | emulation_us composition_us | drawing started late by (us) per sector 0..5 | phase eye_offset (0.1 deg) | text time measured / estimated x256, blue and red | mode (0 game, 1 mire, 2 EDGE END, 3 EDGE START) | marks: start - sector start (us) per sector 0..5 | sector end - marks end (us) per sector 0..5 | marks drawn per sector 0..5\n");
        for (int i = logn > LOGN ? logn - LOGN : 0; i < logn; i++) {
            const logrec_t *r = &logbuf[i % LOGN];
            JP("%lu %lu %lu %ld %u %u |", (unsigned long)r->t, (unsigned long)r->p, (unsigned long)r->gap, (long)r->base_off, r->duty, r->hz10);
            for (int k = 0; k < PH_N; k++) JP(" %u", r->us[k]);
            JP(" |");
            for (int k = 0; k < PH_N; k++) JP(" %u", r->n[k]);
            JP(" | %u %u %u %u %u %u", r->st & 3u, (r->st >> 2) & 1u, (r->st >> 3) & 1u, (r->st >> 4) & 1u, (r->st >> 5) & 1u, (r->st >> 6) & 1u);
            JP(" |"); for (int k = 0; k < PH_N; k++) JP(" %u", r->nt[k]);
            JP(" |"); for (int k = 0; k < PH_N; k++) JP(" %u", r->off[k]);
            JP(" | %u %u |", r->emu, r->comp); for (int k = 0; k < PH_N; k++) JP(" %d", r->late[k]);
            JP(" | %d %d | %u %u", r->ph, r->eye, r->txq, r->txq2);
            JP(" | %u |", r->mode); for (int k = 0; k < PH_N; k++) JP(" %d", r->eba[k]);
            JP(" |"); for (int k = 0; k < PH_N; k++) JP(" %d", r->ebb[k]);
            JP(" |"); for (int k = 0; k < PH_N; k++) JP(" %u", r->ebn[k]);
            JP("\n");
        }
        JP("buttons read (time_us value, bits 0-3 = buttons 1-4 of joystick 1, 1 = pressed):\n");
        for (int i = btnlog_n > BTNLOGN ? btnlog_n - BTNLOGN : 0; i < btnlog_n; i++) JP("%lu %02X\n", (unsigned long)btnlog[i % BTNLOGN].t, btnlog[i % BTNLOGN].b);
    }
#undef JP
    if (jn) fwrite(jb, 1, jn, f);
    fclose(f);
    log_done = 1;
}

static int hal_load(const char *name, void *buf, int max)
{
    FILE *f = fopen(name, "rb");
    if (!f) return -1;
    int n = (int)fread(buf, 1, (size_t)max, f);
    fclose(f);
    return n;
}
static int hal_save(const char *name, const void *buf, int len)
{
    FILE *f = fopen(name, "wb");
    if (!f) return -1;
    int n = (int)fwrite(buf, 1, (size_t)len, f);
    fclose(f);
    return n;
}
static void note_file(const char *path, int n);
static void dprint(const char *fmt, ...);
static const char *const ROMS[] = {
    "vectrex/polar.bin", "vectrex/POLAR.BIN", "vectrex/polarrescue.bin", "vectrex/PolarRescue.bin", "vectrex/polar_rescue.bin",
    "vectrex/Polar_Rescue.bin", "vectrex/Polar Rescue.bin", "vectrex/Polar Rescue.vec", "vectrex/Polar Rescue (1983).bin",
    "vectrex/Polar Rescue (1983).vec", "vectrex/Polar Rescue (1983) [a1].vec", "vectrex/Polar Rescue (1983) [a1].bin",
    "vectrex/Polar Rescue (1983)(GCE).bin", "vectrex/rescue.bin", "polar.bin", 0 };
/* the game is recognised by its content: two versions of the cartridge are
   known (POLAR RESCUE, whose messages read BATTLE MODE / DOCKING MODE, and
   POLAR RESCUE RED ALERT, the [a1] image, whose messages read RED ALERT /
   DOCKING); when both are found, RED ALERT is used */
static const int VERSION_RANK[2] = { 1, 2 };
static uint8_t best_rom[8192];
static int best_v = -1;
static char best_path[300];
static int is_game(int n) { return ww3d_rom_version(rom, n < 0 ? 0u : (unsigned)n); }
static void consider(const char *path, int n)
{
    int v = is_game(n);
    if (v < 0) return;
    dprint("  %s: %s\r\n", path, ww3d_version_name(v));
    if (best_v < 0 || VERSION_RANK[v] > VERSION_RANK[best_v]) {
        best_v = v; memcpy(best_rom, rom, sizeof best_rom);
        snprintf(best_path, sizeof best_path, "%s", path);
    }
}
static const char *const BIOSES[] = {
    "vectrex/BIOS.BIN", "vectrex/bios.bin", "vectrex/system.img", "vectrex/vectrex.rom",
    "vectrex/rom.dat", "vectrex/SYSTEM.IMG", 0 };
/* Malban's emulators carry the system ROM inside their image */
static const char *const IMAGES[] = {
    "piZero2/vectrexexact.img", "piZero2/vectrexspeedy.img", "piZero2/vectrexlineart.img",
    "piZero1/vectrexexact.img", "piZero1/vectrexspeedy.img", "vectrexexact.img", 0 };

static uint32_t nz_crc32(const uint8_t *p, unsigned n)
{
    uint32_t c = 0xFFFFFFFFu;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1))); }
    return ~c;
}
#define BIOS_CRC 0xBA13FB57u

static int scan_dir(const char *dir, int depth)
{
    DIR *dp = opendir((char *)dir);
    if (!dp) return 0;
    char path[300];
    dirent *e;
    int ok = 0;
    while ((e = readdir(dp)) != 0) {         /* the whole folder: the best version is kept */
        if (e->d_name[0] == '.') continue;
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        if (e->d_type == DT_DIR) { if (depth > 0 && scan_dir(path, depth - 1)) ok = 1; continue; }
        int n = hal_load(path, rom, sizeof rom);
        if (is_game(n) >= 0) { note_file(path, n); consider(path, n); ok = 1; }
    }
    closedir(dp);
    return ok;
}

static int find_bios(void)
{
    for (int i = 0; BIOSES[i]; i++)
        if (hal_load(BIOSES[i], bios, 8192) == 8192 && nz_crc32(bios, 8192) == BIOS_CRC) return 1;
    static uint8_t img[2 * 1024 * 1024];
    for (int i = 0; IMAGES[i]; i++) {
        int n = hal_load(IMAGES[i], img, sizeof img);
        for (int k = 0; k + 8192 <= n; k++)
            if (img[k] == 0xED && img[k + 1] == 0x77 && img[k + 2] == 0xF8 && img[k + 3] == 0x50 &&
                nz_crc32(img + k, 8192) == BIOS_CRC) { memcpy(bios, img + k, 8192); return 1; }
    }
    return 0;
}

/* a message on the screen, until the four buttons are held (back to the
   menu). Drawn as Web Warp (in 3D) does it (raster text, pipeline). The wheel is
   stopped: the text is seen without the headset. */
/* ---- diagnosis: what was found on the card, in ww3drom.txt -------------- */
static char diag[4096];
static int diag_n;
static void dprint(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    if (diag_n < (int)sizeof diag - 1) diag_n += vsnprintf(diag + diag_n, sizeof diag - (size_t)diag_n, fmt, ap);
    if (diag_n > (int)sizeof diag - 1) diag_n = (int)sizeof diag - 1;
    va_end(ap);
}
static void diag_save(void) { hal_save("pr3drom.txt", diag, diag_n); }

static void note_file(const char *path, int n)
{
    char title[24] = "";
    if (n > 0x11 + 20) {
        int k = 0;
        for (; k < 20 && rom[0x11 + k] >= 0x20 && rom[0x11 + k] < 0x7F; k++) title[k] = (char)rom[0x11 + k];
        title[k] = 0;
    }
    dprint("  %s: %d bytes, title \"%s\"\r\n", path, n, title);
}

static turn_t TT[2];      /* drawn this turn / being composed for the next */

/* No wheel (no index at all after 4 s of drive): the plain game, as on a
   Vectrex without the headset: 50 frames a second, everything in one colour
   and one eye (no relief), no menu. The four buttons still go
   back to the PiTrex menu */
static void flat_game(turn_t *T)
{
    motor(0);
    ww3d_flat = 1; ww3d_relief = 0;
    sound_ok = 1; psg_restore();
    input_t in = { 0, 0, 0 };
    int cal = 0, qh = 0;
    uint32_t next = v_micros();
    for (;;) {
        next += 20000u;
        read_input(&in, &cal, &qh);
        ww3d_run(30000u, &in);               /* 20 ms of the console (1.5 MHz) */
        ww3d_compose(T);
        const dlist_t *d = &T->ph[PH_OF(0, 1)];   /* right eye, green: the whole picture */
        currentZSH = 0x100; lines_since_z = 0;
        for (int i = 0; i < d->n; i++) {
            if (++lines_since_z >= 16) { lines_since_z = 0; currentZSH = 0x100; }
            v_directDraw32(d->l[i].x0, d->l[i].y0, d->l[i].x1, d->l[i].y1, d->l[i].z);
        }
        for (int i = 0; i < d->nt; i++) draw_text_malban(&d->t[i]);
        v_zeroWait();
        while ((int32_t)(v_micros() - next) < 0) { }
        if ((int32_t)(v_micros() - next) > 40000) next = v_micros();   /* never run after a long frame */
    }
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    vectrexinit(1);
    v_init();
    v_removeIRQHandling();
    usePipeline = 0;
    /* the beam back to zero after at most 16 moves (the library's default,
       65, let the drift build up over Narzod's long lists: a violet enemy at
       the top of the screen was seen as a red and a blue copy side by side) */
    MAX_CONSECUTIVE_DRAWS = 16;
    int ok = 0;
    dprint("POLAR RESCUE (IN 3D) - files read\r\n");
    for (int i = 0; ROMS[i]; i++) {
        int n = hal_load(ROMS[i], rom, sizeof rom);
        if (n >= 0) note_file(ROMS[i], n);
        consider(ROMS[i], n);
    }
    if (best_v < 0) { dprint("searching vectrex/:\r\n"); scan_dir("vectrex", 1); }   /* under another name */
    ok = best_v >= 0;
    if (!ok) { dprint("no Polar Rescue ROM found (8192 bytes, CRC A7471784 or AD844645)\r\n"); diag_save(); message("POLAR RESCUE (IN 3D)", "NO ROM"); }
    memcpy(rom, best_rom, sizeof best_rom); rom_len = sizeof best_rom;
    dprint("game used: %s (%s)\r\n", ww3d_version_name(best_v), best_path);
    if (!find_bios() && !rom_from_emulator(bios)) { dprint("system ROM not found\r\n"); diag_save(); message("POLAR RESCUE (IN 3D)", "NO SYSTEM ROM"); }
    int r = ww3d_init(rom, rom_len, bios, psg_out);
    dprint("ROM used: %u bytes, CRC %08X\r\n", rom_len, nz_crc32(rom, rom_len < PP_ROM_LEN ? rom_len : PP_ROM_LEN));
    dprint(r == 1 ? "ROM acceptee\r\n" : "ROM refusee\r\n");
    diag_save();
    if (r == 0) message("POLAR RESCUE (IN 3D)", "UNKNOWN ROM VERSION");
    if (r == 2) message("POLAR RESCUE (IN 3D)", "UNKNOWN SYSTEM ROM");
    calib_load();
    /* the timing journal is written only on request (a file ww3dlog.on on
       the card): writing it, some 50 s into the game, is the moment the
       game was seen to stop dead (black screen, wheel stopped) */
    (void)log_done;      /* the journal: on request in the menu (button 2), pp3dlog.on is no longer needed */
    mute();                                  /* nothing left sounding from the PiTrex menu */

    SET(VIA_int_enable, 0x7F);               /* no VIA interrupt: CA1 is polled */
    SET(VIA_int_flags, 0x7F);
    SET(VIA_cntl, 0xCC);                      /* CA1 on the falling edge (bit 0 = 0) */
    index_poll_now();

    int calibrating = 0, quit_hold = 0, cur_t = 0;
    input_t in = { 0, 0, 0 };
    emu_t = v_micros();
    uint32_t base = v_micros() + 20000;       /* start of the current turn (right blue) */
    uint32_t started = v_micros();
    for (;;) {
        /* no index at all after 4 s of drive: no wheel, the plain 2D game */
        if (!idx_n && v_micros() - started > 4000000u) flat_game(&TT[0]);
        /* ---- once per turn ---- */
        memset(txt_put_off, 0, sizeof txt_put_off); tm_emu = 0;
        ww3d_allow_frame();                   /* one game picture per wheel turn */
        speed_update();
        target_update();
        if (pidx_n[1]) {
            /* this turn starts at an index + phase: the one nearest to the
               expected start, counted from the last well-timed index */
            uint32_t p = period_us, ti = pidx_t[1];
            /* the latest index, if it was seen well enough: a fresh edge
               beats one extrapolated over several turns */
            if (idx_n != pidx_n[1] && idx_gap[idx_n & 7] <= 2u * POLL_GOOD) ti = idx_t[idx_n & 7];
            uint32_t want = base;
            /* phase_dd is kept in 0..3599 (a negative value, as the default
               -77 or one read from an older .ini, was taken as unsigned here:
               a wrong offset of tens of degrees, the colours all mixed) */
            uint32_t pdd = (uint32_t)(((phase_dd % 3600) + 3600) % 3600);
            uint32_t b = ti + (uint32_t)((uint64_t)p * pdd / 3600u);
            while ((int32_t)(b - (want - p / 2u)) < 0) b += p;
            while ((int32_t)(b - (want + p / 2u)) > 0) b -= p;
            base = b;
        }
        /* the coming turn. The wheel's turns are not alike: driven in
           pulses, it goes a little faster and slower from turn to turn
           (+-200 to 350 us, one turn faster, the next slower, in the
           journal). The last turn plus its trend was then the worst guess:
           wrong by 554 us (game) and 604 us (mire) in the journal, 4.8
           degrees at the end of the turn - the mire never steady, a black
           line wandering through the blue. The last 8 turns, the newest
           weighing most (x0.85 each turn back), are wrong by 381 and 216 us.
           The last turn plus its trend stays for when the speed really
           changes (start, after a pause): last turn more than 2 % off */
        int32_t trend = (int32_t)period_us - (int32_t)period_prev_us;
        int32_t lim = (int32_t)period_us / 16;
        if (trend > lim) trend = lim;
        if (trend < -lim) trend = -lim;
        uint32_t p = (uint32_t)((int32_t)period_us + trend);
        if (phn >= 4) {
            static const uint32_t W[8] = { 256, 218, 185, 157, 134, 114, 97, 82 };
            uint64_t s = 0; uint32_t ws = 0;
            unsigned nn = phn < 8 ? phn : 8;
            for (unsigned i = 0; i < nn; i++) { s += (uint64_t)phist[(phn - 1 - i) & 7] * W[i]; ws += W[i]; }
            uint32_t mean = (uint32_t)(s / ws);
            int32_t dv = (int32_t)period_us - (int32_t)mean; if (dv < 0) dv = -dv;
            if ((uint32_t)dv * 50u <= mean) { p = mean; trend = 0; }   /* steady: the mean, and no extra edge */
        }
        uint32_t sp = p / 6u;
#ifdef PITREX_SIM
        { extern uint32_t sim_base, sim_p; sim_base = base; sim_p = p; }
#endif

        /* the lists composed in the middle of the last turn */
        int full = spun_up && (v_micros() - locked_at) > 1000000u;
        /* the title (WEB WARP) is shown while the wheel settles: the
           sectors are angles, so its colours hold at any speed once the index
           is read; only the title runs, the game itself waits */
        int early = !full && ww3d_stage() == 0 && period_seen;   /* from the first measured turn: the title as soon as the wheel turns */
        int run = full || early;
#ifdef PITREX_SIM
        { static int pe = -1, pf = -1; if (early != pe || full != pf) { pe = early; pf = full; fprintf(stderr, "[early %d full %d stage %d]\n", early, full, ww3d_stage()); } }
#endif
        turn_t *T = &TT[cur_t];
        if (!run || blank_pause) for (int k = 0; k < PH_N; k++) T->ph[k].n = T->ph[k].nt = 0;

        for (int k = 0; k < PH_N; k++) {
            uint32_t s0 = base + (uint32_t)((uint64_t)p * WW_SECTOR_DEG[k] / 360u);
            uint32_t s1 = base + (uint32_t)((uint64_t)p * WW_SECTOR_DEG[k + 1] / 360u);
            if (k >= 3 && eye_dd) {
                /* the left eye's colours: offset as set in the mire, never
                   before the right eye's red has ended nor into the next turn */
                int32_t sh = (int32_t)((int64_t)p * eye_dd / 3600);
                s0 += (uint32_t)sh; s1 += (uint32_t)sh;
                uint32_t r_end = base + (uint32_t)((uint64_t)p * WW_SECTOR_DEG[3] / 360u);
                if (k == 3 && (int32_t)(s0 - r_end) < 0) s0 = r_end;
                if (k == 5 && (int32_t)(s1 - (base + p)) > 0) s1 = base + p;
            }
            sp = s1 - s0;
            uint32_t on_us = (uint32_t)(((uint64_t)sp * (uint32_t)duty_q12) >> 12);
            uint32_t off_at = s0 + on_us;
            /* the game, for the time that has passed */
            /* the console's start (not shown, not heard) runs from the first
               turn, so the title page is ready as soon as it can be shown; the
               cartridge then waits on it (still, silent) while the wheel
               settles and 5 s more: only then its tune and what follows */
            int title_hold = ww3d_stage() == 0 && ww3d_title_ready() && (!spun_up || v_micros() - locked_at < 5000000u);
            int emu_on = !menu_page && !title_hold && (full || (ww3d_stage() == 0 && !ww3d_title_ready()));
            if (k == 0) log_st = (uint8_t)((ww3d_stage() & 3) | (ww3d_title_ready() ? 4 : 0) | (title_hold ? 8 : 0) | (emu_on ? 16 : 0) | (run ? 32 : 0) | (spun_up ? 64 : 0));
            static int emu_was_on = 0;
            sound_ok = !(ww3d_stage() == 0 && (!ww3d_title_ready() || title_hold));
            if (!emu_on && emu_was_on) mute();       /* a paused game must not hold its last note */
            if (emu_on && !emu_was_on) psg_restore(); /* ... and gets its sound back when it runs again */
            emu_was_on = emu_on;
            emu_in = &in;
            if (emu_on != emu_enabled) { emu_enabled = emu_on; emu_t = v_micros(); emu_owed_us = 0; }
            /* the waits did not leave enough time: whatever is owed beyond a
               sector's worth is run now, so the game never falls behind */
            emu_motor_off_at = off_at;
            /* the game owes one picture this turn: enough console time for
               it in every sector's waits until it is done (never forced) */
            if (ww3d_frame_lock && emu_enabled && ww3d_in_game() && !ww3d_waiting() && emu_owed_us < 8000u) { emu_owe(); if (emu_owed_us < 8000u) emu_owed_us = 8000u; }
            if (emu_enabled) emu_force(8000u);       /* 8 ms: a sector's worth */
            /* centre the drawing in the sector */
            uint32_t est = sect_us[k];
            /* ... or what this turn's list needs, if more: when the mountains
               came in, the drawing was centred for the empty sector of the
               turn before and started too late to finish */
            {
                const dlist_t *dd = &T->ph[k];
                uint32_t need = (uint32_t)dd->n * line_q4[k] / 16u;
                for (int i = 0; i < dd->nt; i++) need += text_need_us(&dd->t[i], k);
                if (need > est) est = need;
            }
            /* the edges are wider late in the turn when the speed is changing:
               the prediction can only be as good as the trend */
            uint32_t unc = (uint32_t)(trend < 0 ? -trend : trend) * WW_SECTOR_DEG[k + 1] / 360u;
            /* red starts 0.3 ms further from the green: the busiest sector,
               it was often drawn from its very first moment, its deepest
               lines first (the enemies coming out at the rim), and those
               were seen orange (a trace of green) */
            /* green too (STAR SHIP (IN 3D)): with a light blue before it, it was
               started at the very first moment the prediction allowed, and
               while the wheel changed speed some of its lines fell at the end
               of the blue */
            uint32_t e0 = (k % 3 == 0 ? EDGE_US : k % 3 == 1 ? EDGE_SAME_US + 600u : EDGE_SAME_US + 300u) + unc;    /* blue starts at the other eye's red */
            uint32_t e1 = (k % 3 == 2 ? EDGE_US : EDGE_SAME_US) + unc;    /* red ends at the other eye's blue */
            if (WW_SECTOR_DEG[k + 1] - WW_SECTOR_DEG[k] < NARROW_DEG) { e0 = NARROW_START_US + unc; e1 = NARROW_EDGE_US + unc; }
            /* (a narrow sector starts right after the same eye's green: its
               start waits for the green filter's edge to pass) */
            if (e0 + e1 > sp / 2u) e0 = e1 = sp / 4u;
            /* the mire: its bars at the sector's very edges, the texts (R x.x,
               L x.x) between them, never over them: the bars' time is kept
               out of the room the texts are given (the reading above the
               right eye's mire was put off at random) */
            uint32_t eb0 = e0, eb1 = e1;
            if (run && test_mode && !edge_test) { e0 += bar_dur_us + 100u; e1 += bar_dur_us + 100u; if (e0 + e1 > sp / 2u) { e0 = eb0; e1 = eb1; } }
            uint32_t start = s0 + e0;
            if (sp > est + e0 + e1) start = s0 + e0 + (sp - est - e0 - e1) / 2u;
            uint32_t end = s1 - e1;
            wait_until(s0, off_at);
            if (duty_q12 > 200) motor(1);
            if (run && test_mode && !edge_test) { wait_until(s0 + eb0, off_at); edge_bars(k, 0, off_at, s0, s1); }
            wait_until(start, off_at);
            uint32_t t0 = v_micros();
            tm_late[k] = (int16_t)((int32_t)(t0 - start) > 32767 ? 32767 : (int32_t)(t0 - start));   /* drawing started late by */
#ifdef PITREX_SIM
            { extern int sim_k; sim_k = k; if (k == 0) { extern int ww3d_scene(void); extern long sim_sturn[128]; sim_sturn[ww3d_scene() & 127]++; } }
#endif
            draw_sector(k, &T->ph[k], end, off_at);
#ifdef PITREX_SIM
            { extern int sim_k; sim_k = -1; }
#endif
            sect_us[k] = v_micros() - t0 - blue_wait_us; blue_wait_us = 0;
            if (run && test_mode && !edge_test) { wait_until(s1 - eb1 - bar_dur_us, off_at); edge_bars(k, 1, off_at, s0, s1); }
            /* the EDGE test: the marks, in green only, 1 ms before the green
               ends (+ the offset: END) or 1 ms after it starts (- the
               offset: START); at 0 they are well inside the green, the offset
               moves them into the red (END) or the blue (START) */
            if (run && test_mode && edge_test == 1 && k % 3 == 1) { wait_until(s1 - EDGE_SAFE_US - edge_dur_us + (uint32_t)edge_off_us, off_at); edge_marks(off_at, k, s0, s1); }
            if (run && test_mode && edge_test == 2 && k % 3 == 0) {
                uint32_t mk = s1 + EDGE_SAFE_US - (uint32_t)edge_off_us;   /* s1 of the blue = the green's start */
                wait_until(mk, off_at); edge_marks(off_at, k, s0, s1);
            }
            wait_until(s1 - 60u, off_at);
            motor(0);
            /* half way through the turn, away from the index edge (whose time
               must be read closely): controllers, then the next turn's lists */
            if (k == 2) {
                read_input(&in, &calibrating, &quit_hold);
                if (want_reset) {             /* all four buttons, briefly: a fresh cartridge */
                    want_reset = 0;
                    ww3d_init(rom, rom_len, bios, psg_out);
                    memset(resume_at, 0, sizeof resume_at);
                }
                turn_t *N = &TT[cur_t ^ 1];
                if (run && test_mode) {
                    /* the mire (menu, button 3): the menu's lines first, drawn
                       every turn, then the boxes filling the rest */
                    for (int q = 0; q < PH_N; q++) N->ph[q].n = N->ph[q].nt = N->ph[q].np = 0;
                    if (menu_page == 1) menu_overlay(N, ww3d_relief, 1);
                    for (int q = 0; q < PH_N; q++) N->ph[q].np = N->ph[q].n;
                    (void)test_lists;          /* the bars are drawn at the sector edges (edge_bars) */
                } else {
                    if (run) { uint32_t c0 = v_micros(); ww3d_compose(N); tm_comp = v_micros() - c0; }
                    else for (int q = 0; q < PH_N; q++) N->ph[q].n = N->ph[q].nt = 0;
                    if (run && menu_page == 1) {
                        /* the paused game's texts (score, LEVEL) are left out
                           while the menu is open: the menu's own need the time */
                        for (int q = 0; q < PH_N; q++) N->ph[q].nt = 0;
                        menu_overlay(N, ww3d_relief, 0);
                    }
                }
            }
        }
        /* how full each colour was this turn (what its lists needed against
           the time it has, the fuller eye): the colours of the cars that
           come next are chosen to fit (core: pick_car_colour) */
        if (!(run && !menu_page && !test_mode)) memset(need_est, 0, sizeof need_est);
        if (run && !menu_page && !test_mode) {
            int lq[3] = { 0, 0, 0 };
            for (int k = 0; k < PH_N; k++) {
                uint32_t deg = WW_SECTOR_DEG[k + 1] - WW_SECTOR_DEG[k];
                uint32_t len = (uint32_t)((uint64_t)p * deg / 360u);
                uint32_t e = (k % 3 == 0 ? EDGE_US + EDGE_SAME_US : k % 3 == 2 ? EDGE_SAME_US + 300u + EDGE_US : 2u * EDGE_SAME_US);
                if (deg < NARROW_DEG || len <= e + 500u) continue;
                const dlist_t *dd = &T->ph[k];
                uint32_t need = (uint32_t)dd->n * line_q4[k] / 16u;
                for (int i = 0; i < dd->nt; i++) need += text_need_us(&dd->t[i], k);
                need_est[k] = need;
                int q = (int)((uint64_t)need * 256u / (len - e));
                if (q > lq[k % 3]) lq[k % 3] = q;
            }
            for (int c = 0; c < 3; c++) ww3d_load_q8[c] = (ww3d_load_q8[c] * 3 + lq[c]) / 4;
        }
        if ((ww3d_in_game() && !menu_page) || (run && test_mode)) {   /* the journal covers the game itself, and the mire, the last LOGN turns */
            {
                logrec_t *r = &logbuf[logn % LOGN]; logn++;
                r->t = base; r->p = p; r->gap = idx_gap[idx_n & 7]; r->base_off = (int32_t)(base - idx_t[idx_n & 7]);
                r->st = log_st; r->duty = (uint16_t)duty_q12; r->hz10 = (uint16_t)(10000000u / target_us);
                for (int k = 0; k < PH_N; k++) { r->us[k] = (uint16_t)(sect_us[k] > 65535 ? 65535 : sect_us[k]); r->n[k] = (uint16_t)T->ph[k].n; r->nt[k] = (uint8_t)T->ph[k].nt; r->off[k] = txt_put_off[k]; r->late[k] = tm_late[k]; }
                r->ph = (int16_t)phase_dd; r->eye = (int16_t)eye_dd;
                for (int k = 0; k < PH_N; k++) { r->eba[k] = eb_a[k]; r->ebb[k] = eb_b[k]; r->ebn[k] = eb_n[k]; }
                r->mode = (uint8_t)(test_mode ? 1 + edge_test : 0);
                r->txq = (uint16_t)txt_q8[0]; r->txq2 = (uint16_t)txt_q8[2]; r->emu = (uint16_t)(tm_emu > 65535 ? 65535 : tm_emu); r->comp = (uint16_t)(tm_comp > 65535 ? 65535 : tm_comp);
            }
        }
        memset(eb_n, 0, sizeof eb_n);
        if (want_log) { want_log = 0; before_pause(); motor(0); mute(); log_write(); after_pause(); }   /* in the menu: the sound comes back when the game runs again */
        if (want_save) { want_save = 0; before_pause(); motor(0); mute(); calib_save(); after_pause(); psg_restore(); }   /* the save cut the sound again (HYPERCHASE (IN 3D)'s fix) */   /* ww3d.ini only (a few bytes), not the journal */
        cur_t ^= 1;
        base += p;
    }
    return 0;
}
