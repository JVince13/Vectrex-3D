/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/*
 * WEB WARS (IN 3D)/WEB WARP (IN 3D) - the Vectrex system routines Web Warp calls, rewritten in C
 *
 * The emulated program calls the console's system ROM ($F000-$FFFF). With
 * these replacements the cartridge needs no copy of that ROM: when the
 * emulated 6809 reaches one of the entry points below, the routine runs here
 * (same entry/exit contract: registers, RAM variables, VIA/PSG state) and the
 * CPU continues after the caller's JSR.
 *
 * Each routine is written from its documented contract. A self-check mode
 * (host only, needs a system ROM image) runs the original routine and this
 * one from the same machine state at every call and reports any difference
 * in registers, RAM or VIA state.
 * GPLv3.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "e6809.h"
#include "vxm_vecx.h"
#include "hle_bios.h"
#include "font5x7.h"

/* ---- memory and CPU helpers ------------------------------------------ */
static uint8_t  rd(unsigned a) { return read8_bus(a & 0xffff); }
static void     wr(unsigned a, unsigned v) { write8_bus(a & 0xffff, (unsigned char)v); }
static unsigned rd16(unsigned a) { return (unsigned)rd(a) << 8 | rd(a + 1); }

/* condition code bits */
#define CC_C 0x01
#define CC_V 0x02
#define CC_Z 0x04
#define CC_N 0x08

static void nz8(e6809_regs_t *r, unsigned v)
{
    r->cc &= ~(CC_N | CC_Z);
    if (v & 0x80) r->cc |= CC_N;
    if (!(v & 0xff)) r->cc |= CC_Z;
}

static void rts(e6809_regs_t *r) { r->pc = rd16(r->s); r->s = (r->s + 2) & 0xffff; }

/* ---- the system's RAM variables used here ------------------------------ */
#define V_BTN_STATE   0xC80F    /* buttons now, 1 = pressed */
#define V_PREV_BTNS   0xC810    /* last time, masked */
#define V_BUTTONS     0xC811    /* new presses */
#define V_BUTTON_1_1  0xC812    /* one byte per button */
#define V_SEED_PTR    0xC87B    /* pointer to the 3 seed bytes */

/* ===================================================================== */
/*  family 1: utilities                                                 */
/* ===================================================================== */
static int f_dp_d0(e6809_regs_t *r) { r->a = 0xD0; r->dp = 0xD0; nz8(r, r->a); rts(r); return 13; }
static int f_dp_c8(e6809_regs_t *r) { r->a = 0xC8; r->dp = 0xC8; nz8(r, r->a); rts(r); return 13; }

/* Dec_Counters: X = counters, B = index of the last one; every counter
   that is not zero is decremented. */
static int f_dec_counters(e6809_regs_t *r)
{
    int n = 0;
    for (int i = (int8_t)r->b; i >= 0; i--, n++) {
        unsigned a = r->x + (unsigned)i;
        uint8_t v = rd(a);
        if (v) wr(a, v - 1);
    }
    r->b = 0xFF; nz8(r, r->b);
    rts(r);
    return 15 + n * 17;
}

/* Abs_a_b / Abs_b: absolute values, -128 gives 127 */
static unsigned absb(unsigned v) { int8_t s = (int8_t)v; if (s >= 0) return v; if (s == -128) return 0x7F; return (unsigned)(uint8_t)(-s); }
static int f_abs_a_b(e6809_regs_t *r) { r->a = absb(r->a); r->b = absb(r->b); nz8(r, r->b); rts(r); return 25; }

/* Clear_x_b: bytes X .. X+B set to 0 (B+1 bytes); D = -1 on exit */
static int f_clear_x_b(e6809_regs_t *r)
{
    for (int i = 0; i <= (int)r->b; i++) wr(r->x + (unsigned)i, 0);
    int n = (int)r->b + 1;
    r->a = 0xFF; r->b = 0xFF; r->cc = (r->cc & ~(CC_Z | CC_V | CC_C)) | CC_N;
    rts(r);
    return 15 + n * 17;
}

/* Clear_x_b_80: bytes X .. X+B set to $80 */
static int f_clear_x_b_80(e6809_regs_t *r)
{
    for (int i = 0; i <= (int)r->b; i++) wr(r->x + (unsigned)i, 0x80);
    int n = (int)r->b + 1;
    r->a = 0x80; r->b = 0; nz8(r, r->a);
    rts(r);
    return 15 + n * 10;
}

/* Move_Mem_a: A bytes copied from U to X */
static int f_move_mem_a(e6809_regs_t *r)
{
    int n = (int)r->a;
    unsigned last = r->b;
    for (int i = n - 1; i >= 0; i--) { last = rd(r->u + (unsigned)i); wr(r->x + (unsigned)i, last); }
    r->a = 0xFF; r->b = last;
    r->cc = (r->cc & ~(CC_Z | CC_V)) | CC_N;
    rts(r);
    return 10 + n * 17;
}

/* Random: a new pseudo-random byte in A from the 3-byte seed at
   (Vec_Seed_Ptr). The sequence is this program's own (a 24-bit Galois
   LFSR), not the console's: the game only needs unpredictable values. */
static int f_random(e6809_regs_t *r)
{
    unsigned p = rd16(V_SEED_PTR);
    uint32_t s = (uint32_t)rd(p) << 16 | (uint32_t)rd(p + 1) << 8 | rd(p + 2);
    if (!s) s = 1;
    for (int i = 0; i < 8; i++) s = (s >> 1) ^ ((0u - (s & 1u)) & 0xD80000u);
    wr(p, s >> 16); wr(p + 1, s >> 8); wr(p + 2, s);
    r->a = (s >> 16) & 0xff;
    nz8(r, r->a);
    rts(r);
    return 130;
}

/* ===================================================================== */
/*  family 2: controllers                                               */
/* ===================================================================== */
/* PSG register 14 read through the VIA, with the usual handshake: register
   number on port A, latch (BDIR+BC1), then port A as input and a read
   (BC1). Leaves the VIA as such an access does: port A = 14, output. */
#define VIA_PB   0xD000
#define VIA_PA   0xD001
#define VIA_DDRA 0xD003
static unsigned psg_buttons(void)
{
    wr(VIA_PA, 0x0E);
    wr(VIA_PB, 0x19); wr(VIA_PB, 0x01);
    wr(VIA_DDRA, 0x00);
    wr(VIA_PB, 0x09);
    unsigned v = rd(VIA_PA);
    wr(VIA_PB, 0x01);
    wr(VIA_DDRA, 0xFF);
    return v & 0xff;
}

/* Read_Btns_Mask (A = mask) / Read_Btns (mask $FF):
   $C80F = buttons pressed now; $C810 = previous state AND mask;
   $C811 = buttons that are pressed now and were not (with a mask bit 0,
   simply the current state); $C812-$C819 = the same, one byte each.
   A = $C811 on exit. */
static int read_btns(e6809_regs_t *r, unsigned mask)
{
    unsigned prev = rd(V_BTN_STATE) & mask;
    unsigned now = (~psg_buttons()) & 0xff;
    unsigned edge = now & ~prev & 0xff;
    wr(V_PREV_BTNS, prev);
    wr(V_BTN_STATE, now);
    wr(V_BUTTONS, edge);
    for (int i = 0; i < 8; i++) wr(V_BUTTON_1_1 + (unsigned)i, edge & (1u << i));
    r->a = edge;
    r->b = 0;
    r->x = V_BUTTON_1_1 + 8;
    nz8(r, r->a);
    rts(r);
    return 160;
}
static int f_read_btns_mask(e6809_regs_t *r) { unsigned m = r->a; wr(V_BTN_STATE, rd(V_BTN_STATE) & m); return read_btns(r, 0xff); }
static int f_read_btns(e6809_regs_t *r) { return read_btns(r, 0xff); }

/* ===================================================================== */
/*  family 3: angles                                                    */
/* ===================================================================== */
/* An angle is 0..63 for a full turn. An "index" is the pair magnitude
   (0..255, A) and flags (B): bit 7 = negative, bit 0 = magnitude 256
   (then A = $FF). The magnitudes are this program's own: round(256 sin). */
static uint8_t SINQ[17];
static void sin_init(void)
{
    if (SINQ[16]) return;
    for (int k = 0; k <= 16; k++) {
        /* integer-free of libm: sin by a small series is plenty for 17 values */
        double x = k * 3.14159265358979 / 32, t = x, sum = x;
        for (int n = 1; n < 10; n++) { t *= -x * x / ((2 * n) * (2 * n + 1)); sum += t; }
        int v = (int)(sum * 256 + 0.5);
        SINQ[k] = (uint8_t)(v > 255 ? 255 : v);
    }
}
/* sine of angle a (0..63) as an index pair */
static void sin_index(unsigned a, unsigned *mag, unsigned *flags)
{
    sin_init();
    a &= 63;
    unsigned q = a & 15, neg = a >= 32;
    unsigned k = (a & 16) ? 16 - q : q;          /* 0..16 */
    if (k == 16) { *mag = 0xFF; *flags = (neg ? 0x80 : 0) | 1; }
    else { *mag = SINQ[k]; *flags = neg ? 0x80 : 0; }
}
/* Get_Run_Idx: A = angle -> the run (sine) index in A, B;
   Get_Rise_Idx: the rise (sine of angle + a quarter turn) */
static int f_get_run_idx(e6809_regs_t *r)  { unsigned m, f; sin_index(r->a, &m, &f); r->a = m; r->b = f; r->x = 0xFC6D; nz8(r, r->a); rts(r); return 27; }
static int f_get_rise_idx(e6809_regs_t *r) { unsigned m, f; sin_index(r->a + 16, &m, &f); r->a = m; r->b = f; r->x = 0xFC6D; nz8(r, r->a); rts(r); return 31; }

/* Xform_Run_a / Xform_Rise_a: A = signed length, times the index kept in
   $C837/$C838 (run) or $C839/$C83A (rise); A = rounded product. $C83B =
   the length, $C83C = B = the flags (with the length's sign folded in,
   unless the magnitude is 256). */
static unsigned xf(unsigned len, unsigned mag, unsigned fl, unsigned *bout)
{
    len &= 0xff;
    unsigned sgn = (len & 0x80) ? 0xFF : 0x00;
    unsigned b = (fl & 1) ? fl : (sgn ^ fl) & 0xff;
    unsigned alen = (len & 0x80) ? (0x100 - len) & 0xff : len;
    if (len == 0x80) alen = 0x80;
    unsigned res;
    if (fl & 1) res = (fl & 0x80) ? (0x100 - len) & 0xff : len;
    else { res = ((alen * mag + 0x80) >> 8) & 0xff; if (b & 0x80) res = (0x100 - res) & 0xff; }
    *bout = b;
    return res;
}

static int xform(e6809_regs_t *r, unsigned mag_addr)
{
    unsigned len = r->a & 0xff, mag = rd(mag_addr), fl = rd(mag_addr + 1);
    unsigned sgn = (len & 0x80) ? 0xFF : 0x00;
    /* a full index (magnitude 256) keeps its flags; otherwise the length's
       sign is folded into them */
    unsigned b = (fl & 1) ? fl : (sgn ^ fl) & 0xff;
    unsigned alen = (len & 0x80) ? (0x100 - len) & 0xff : len;
    if (len == 0x80) alen = 0x80;
    unsigned res;
    if (fl & 1) res = (fl & 0x80) ? (0x100 - len) & 0xff : len;     /* times +-1 */
    else {
        res = ((alen * mag + 0x80) >> 8) & 0xff;
        if (b & 0x80) res = (0x100 - res) & 0xff;
    }
    wr(0xC83B, len); wr(0xC83C, b);
    r->a = res; r->b = b;
    nz8(r, r->a);
    rts(r);
    return 40;
}
static int f_xform_run_a(e6809_regs_t *r)  { return xform(r, 0xC837); }
static int f_xform_rise_a(e6809_regs_t *r) { return xform(r, 0xC839); }

/* Rot_VL_Mode: A = angle; the list at X (mode byte, y, x per point; mode 1
   ends it) is copied to U with every point rotated:
       y' = y cos + x sin,   x' = x cos - y sin
   each product rounded as Xform does. The two indexes are left in
   $C837-$C83A. X and U end past the terminator; A = 1, B = flags of the
   last product. */
static int f_rot_vl_mode(e6809_regs_t *r)
{
    unsigned rm, rf, cm, cf;
    sin_index(r->a, &rm, &rf);              /* run = sin */
    sin_index(r->a + 16, &cm, &cf);         /* rise = cos */
    wr(0xC837, rm); wr(0xC838, rf); wr(0xC839, cm); wr(0xC83A, cf);
    unsigned x = r->x, u = r->u, b = 0, n = 0, lastlen = 0;
    for (;;) {
        unsigned mode = rd(x);
        wr(u, mode);
        x++; u++;
        if (mode == 1) break;
        unsigned y0 = rd(x), x0 = rd(x + 1), b1;
        unsigned yy = (xf(y0, cm, cf, &b1) + xf(x0, rm, rf, &b1)) & 0xff;
        unsigned t2 = xf(y0, rm, rf, &b1), t1 = xf(x0, cm, cf, &b);
        unsigned xx = (t1 - t2) & 0xff;
        lastlen = x0;                       /* the last product is x cos */
        wr(u, yy); wr(u + 1, xx);
        x += 2; u += 2; n++;
        if (n > 255) break;
    }
    wr(0xC83B, lastlen); wr(0xC83C, b);
    r->a = 1; r->b = b; r->x = x & 0xffff; r->u = u & 0xffff;
    nz8(r, r->a);
    rts(r);
    return 40 + (int)n * 290;
}

/* Rise_Run_Angle: A = rise (dy), B = run (dx), signed -> the angle
   (0..63, 0 = along +x, 16 = along +y) in A, B and $C836 */
static int f_rise_run_angle(e6809_regs_t *r)
{
    int dy = (int8_t)r->a, dx = (int8_t)r->b;
    unsigned ang = 0;
    if (dx || dy) {
        /* atan2 by bisection over the 64 directions, with the same sine
           table: the direction whose (cos, sin) has the largest dot product */
        long best = -0x7fffffff;
        for (unsigned a = 0; a < 64; a++) {
            unsigned sm, sf, cm, cf;
            sin_index(a, &sm, &sf); sin_index(a + 16, &cm, &cf);
            long sv = (sf & 1) ? 256 : (long)sm, cv = (cf & 1) ? 256 : (long)cm;
            if (sf & 0x80) sv = -sv;
            if (cf & 0x80) cv = -cv;
            long dot = cv * dx + sv * dy;
            if (dot > best) { best = dot; ang = a; }
        }
    }
    wr(0xC836, ang);
    r->a = ang; r->b = ang;
    nz8(r, r->a);
    rts(r);
    return 300;
}

/* Rise_Run_X: A = length, B = angle -> A = length sin(angle) (rise),
   B = length cos(angle) (run). Leaves angle - 16 in $C836 and the indexes
   of that angle in $C837-$C83A, the length and the flags in $C83B/$C83C. */
static int f_rise_run_x(e6809_regs_t *r)
{
    unsigned len = r->a & 0xff, a2 = (r->b - 16) & 0xff;
    unsigned rm, rf, cm, cf, bb, b2;
    sin_index(a2, &rm, &rf); sin_index(a2 + 16, &cm, &cf);
    wr(0xC836, a2); wr(0xC837, rm); wr(0xC838, rf); wr(0xC839, cm); wr(0xC83A, cf);
    unsigned run = (0x100 - xf(len, rm, rf, &bb)) & 0xff;      /* -len cos(a2+16)... = len cos(angle) */
    unsigned rise = xf(len, cm, cf, &b2);
    wr(0xC83B, len); wr(0xC83C, b2);
    r->a = rise; r->b = run;
    nz8(r, r->a);
    rts(r);
    return 120;
}

/* ===================================================================== */
/*  scores: 6 characters, right-aligned digits, leading spaces, then $80 */
/* ===================================================================== */
static int f_clear_score(e6809_regs_t *r)
{
    for (int i = 0; i < 5; i++) wr(r->x + (unsigned)i, ' ');
    wr(r->x + 5, '0'); wr(r->x + 6, 0x80);
    r->a = '0'; r->b = 0x80;
    nz8(r, r->a);                       /* the last store is the "0" */
    rts(r);
    return 33;
}

/* adds the 4 BCD digits of 'bcd' to the score at x */
static void score_add(unsigned x, unsigned bcd)
{
    int carry = 0;
    for (int i = 5; i >= 0; i--) {
        int add = i >= 2 ? (int)((bcd >> (4 * (5 - i))) & 15) : 0;
        int c = rd(x + (unsigned)i);
        int d = (c >= '0' && c <= '9') ? c - '0' : 0;
        int v = d + add + carry;
        carry = v >= 10; if (carry) v -= 10;
        wr(x + (unsigned)i, (unsigned)('0' + v));
    }
    /* leading zeros become spaces, the last digit stays */
    for (int i = 0; i < 5 && rd(x + (unsigned)i) == '0'; i++) wr(x + (unsigned)i, ' ');
}
static int f_add_score_d(e6809_regs_t *r)
{
    score_add(r->x, ((r->a & 0xff) << 8) | (r->b & 0xff));
    r->a = rd(r->x + 4); r->b = 4;
    nz8(r, r->a);
    rts(r);
    return 470;
}
/* Add_Score_a: A = binary 0..255; U = it in BCD on exit */
static int f_add_score_a(e6809_regs_t *r)
{
    unsigned v = r->a & 0xff, bcd = (v / 100) << 8 | ((v / 10) % 10) << 4 | (v % 10);
    score_add(r->x, bcd);
    r->u = bcd;
    r->a = rd(r->x + 3); r->b = 3;
    nz8(r, r->a);
    rts(r);
    return 500;
}
/* Compare_Score: A = 0 same, 1 X's score higher, 2 U's higher */
static int score_cmp(unsigned x, unsigned u)
{
    for (int i = 0; i < 6; i++) {
        unsigned a = rd(x + (unsigned)i), b = rd(u + (unsigned)i);
        if (a != b) return a > b ? 1 : 2;
    }
    return 0;
}
static int f_compare_score(e6809_regs_t *r)
{
    r->a = (unsigned)score_cmp(r->x, r->u);
    nz8(r, r->a);
    rts(r);
    return 65;
}
/* New_Hi_Score: the score at X replaces the high score at U if higher */
static int f_new_hi_score(e6809_regs_t *r)
{
    if (score_cmp(r->x, r->u) == 1)
        for (int i = 0; i < 7; i++) wr(r->u + (unsigned)i, rd(r->x + (unsigned)i));
    rts(r);
    return 156;
}

/* Obj_Hit: Y = (y, x) of one object, X = (y, x) of the other, A = half
   height, B = half width: carry set if |dy| <= A and |dx| <= B */
static int f_obj_hit(e6809_regs_t *r)
{
    int dy = (int8_t)(r->y >> 8) - (int8_t)(r->x >> 8);
    int dx = (int8_t)(r->y & 0xff) - (int8_t)(r->x & 0xff);
    int hit = abs(dy) <= (int)(r->a & 0xff) && abs(dx) <= (int)(r->b & 0xff);
    r->cc = hit ? (r->cc | CC_C) : (r->cc & ~CC_C);
    rts(r);
    return 50;
}

/* ===================================================================== */
/*  family 4: the beam. These drive the (emulated) VIA exactly as a       */
/*  Vectrex program does, with the analog part running between accesses: */
/*  the picture comes out of the same hardware model as the game's own    */
/*  drawing code, and the VIA is left in the state that code expects.     */
/* ===================================================================== */
#define V_MISC_COUNT  0xC823
#define V_LOOP_COUNT  0xC825
#define V_BRIGHTNESS  0xC827
#define V_DOT_DWELL   0xC828
#define V_TEXT_HW     0xC82A    /* height (signed), width */
#define V_RFRSH       0xC83D    /* frame period for timer 2, low then high */

/* time model: cycles per VIA access and per list element, so that the
   game runs at its own speed (measured against the original routines) */
static int t_acc = 4, t_elem = 36, t_call = 12;
static void via(unsigned reg, unsigned v) { wr(0xD000 + reg, v); vecx_tick(t_acc); }
static void pad(long n) { if (n > 0) vecx_tick(n); }
static void wait_t1(void) { long g = 0; while (!(rd(0xD00D) & 0x40) && g++ < 70000) vecx_tick(1); }

/* one ramp from the current position by (y, x) DAC units for the time in
   T1's latch; 'pat' = beam pattern for the shift register (0 = blank) */
static void ramp(unsigned y, unsigned x, unsigned pat)
{
    if ((rd(0xD00C) & 0x0E) != 0x0E) via(12, 0xCE);   /* release /ZERO */
    via(1, y & 0xff);           /* DAC = y */
    via(0, 0x00);               /* mux on, to the Y sample-and-hold */
    vecx_tick(4);
    via(0, 0x01);               /* mux off: Y held */
    via(1, x & 0xff);           /* DAC = x: the X integrator's rate */
    via(10, pat & 0xff);        /* beam pattern */
    via(5, 0);                  /* T1 high byte: the ramp starts */
    wait_t1();
    via(10, 0);                 /* blank */
    via(0, 0x81);               /* mux off, ramp bit up */
}

static void intensity(unsigned a)
{
    pad(18);
    wr(V_BRIGHTNESS, a);
    via(1, a & 0xff);           /* DAC = brightness */
    via(0, 0x04);               /* mux on, to the Z sample-and-hold */
    vecx_tick(4);
    via(0, 0x05);               /* mux off */
    via(0, 0x01);               /* and back to the Y channel: a later
                                   "mux on" must not reach Z */
}
static int f_intensity_a(e6809_regs_t *r)  { intensity(r->a); r->a = 0x05; r->b = 0x01; nz8(r, r->a); rts(r); return 1; }
static int f_intensity_3f(e6809_regs_t *r) { pad(5); r->a = 0x3F; return f_intensity_a(r); }
static int f_intensity_5f(e6809_regs_t *r) { pad(5); r->a = 0x5F; return f_intensity_a(r); }
static int f_intensity_7f(e6809_regs_t *r) { pad(5); r->a = 0x7F; return f_intensity_a(r); }

/* beam back to the centre: zero reference to 0, integrators zeroed and
   released */
static void reset0ref(void)
{
    pad(6);
    via(10, 0);                 /* beam pattern cleared */
    via(1, 0);                  /* DAC = 0 */
    via(0, 0x02);               /* mux on, to the zero reference */
    vecx_tick(4);
    via(0, 0x03);
    via(0, 0x01);
    via(12, 0xCC);              /* /ZERO on: it stays on until the next
                                   move or line releases it */
    vecx_tick(8);
}
static int f_reset0ref(e6809_regs_t *r) { reset0ref(); r->a = 0x03; r->b = 0x01; nz8(r, r->a); rts(r); return 1; }

/* Draw_VLp: X = list of (pattern, y, x); pattern 0 = move, negative =
   line with that beam pattern, positive = end (X left on it) */
static int f_draw_vlp(e6809_regs_t *r)
{
    unsigned x = r->x;
    for (int n = 0; n < 255; n++) {
        unsigned p = rd(x);
        if (p && !(p & 0x80)) break;
        ramp(rd(x + 1), rd(x + 2), p);
        pad(t_elem);
        x += 3;
    }
    r->x = x; r->a = 0; r->b = 0x40;
    nz8(r, r->a); rts(r); return 1;
}

/* Mov_Draw_VL: X = (y, x) move, then $C823 lines (y, x); $C823 = 0 after.
   Mov_Draw_VL_ab: A = number of lines, B = scale (T1 latch). */
static int mov_draw(e6809_regs_t *r, unsigned count)
{
    unsigned x = r->x;
    pad(t_call + 8);
    ramp(rd(x), rd(x + 1), 0); x += 2; pad(t_elem);
    for (unsigned i = 0; i < count; i++) { ramp(rd(x), rd(x + 1), 0xFF); x += 2; pad(t_elem); }
    wr(V_MISC_COUNT, 0);
    r->x = x; r->a = 0; r->b = 0x40;
    nz8(r, r->a); rts(r); return 1;
}
static int f_mov_draw_vl(e6809_regs_t *r) { return mov_draw(r, rd(V_MISC_COUNT)); }
static int f_mov_draw_vl_ab(e6809_regs_t *r) { via(4, r->b); wr(V_MISC_COUNT, r->a); return mov_draw(r, r->a & 0xff); }

/* Dot_List: X = ($C823 + 1) relative (y, x) steps, a dot after each,
   lit for $C828 cycles */
static int f_dot_list(e6809_regs_t *r)
{
    unsigned x = r->x, n = rd(V_MISC_COUNT) + 1u;
    for (unsigned i = 0; i < n; i++) {
        ramp(rd(x), rd(x + 1), 0); x += 2;
        via(10, 0xFF);                           /* beam on, not moving */
        vecx_tick((long)rd(V_DOT_DWELL) + 4);
        via(10, 0);
        pad(132);
    }
    wr(V_MISC_COUNT, 0);
    r->x = x; r->a = 0x03; r->b = 0x01;
    nz8(r, r->a); rts(r); return 1;
}

/* Recalibrate: the beam to the far corners and back, then centre */
static void recalibrate(void)
{
    unsigned keep = rd(0xD004);
    via(4, 0x7F);
    reset0ref();
    ramp(0x7F, 0x7F, 0);
    ramp(0x80, 0x80, 0);
    ramp(0x80, 0x80, 0);
    reset0ref();
    via(4, 0xFF);
    (void)keep;
    pad(239);
}
static int f_recalibrate(e6809_regs_t *r) { recalibrate(); r->a = 0x03; r->b = 0x01; r->x = 0xF9F4; nz8(r, r->a); rts(r); return 1; }

/* Wait_Recal: waits for the end of the frame (timer 2), starts the next
   one ($C83D/E cycles), counts it ($C825/6), recalibrates; DP = $D0 */
static int f_wait_recal(e6809_regs_t *r)
{
    long g = 0;
    while (!(rd(0xD00D) & 0x20) && g++ < 200000) vecx_tick(1);
    via(8, rd(V_RFRSH));
    via(9, rd(V_RFRSH + 1));            /* timer 2 restarted */
    unsigned lc = (rd(V_LOOP_COUNT) << 8 | rd(V_LOOP_COUNT + 1)) + 1u;
    wr(V_LOOP_COUNT, lc >> 8); wr(V_LOOP_COUNT + 1, lc);
    recalibrate();
    pad(53);
    r->dp = 0xD0; r->a = 0x03; r->b = 0x01; r->x = 0xF9F4;
    nz8(r, r->a); rts(r); return 1;
}

/* ---- text ------------------------------------------------------------ */
/* Raster text in this program's own 5x7 font. Each of the 7 dot rows is a
   sweep to the right at the speed $C82B (width), the shift register
   lighting the dots, 18 cycles per character cell; the beam then flies
   back at full speed and steps down $C82A (height). The routine finally
   waits out the time the console's own routine would have taken (about
   1390 + 233 cycles per character), so the game keeps its speed. */
#define TXT_LEAD 16
#define TXT_TAIL 12
#define TXT_CELL 18
static void text_row_sweep(unsigned u, unsigned n, int r, unsigned w)
{
    via(1, 0);                  /* Y rate 0 */
    via(0, 0x00); vecx_tick(4); via(0, 0x01);
    via(1, w & 0xff);           /* X rate = width */
    via(11, 0x18);              /* ACR: ramp by hand (PB7), shift register on */
    unsigned long long t0 = cyc_total;
    via(0, 0x01);               /* /RAMP low: sweep */
    vecx_tick(TXT_LEAD);
    for (unsigned k = 0; k < n; k++) {
        via(10, font_row((int)rd(u + k), r));
        vecx_tick(TXT_CELL - 4);
    }
    vecx_tick(TXT_TAIL);
    via(10, 0);
    via(0, 0x81);               /* /RAMP high: stop */
    unsigned long long t1 = cyc_total;
    via(11, 0x98);              /* ACR back: ramp by timer 1 */
    /* back to the start of the row, one row lower */
    long travel = (long)w * (long)(t1 - t0 - 1);  /* distance swept, DAC units x cycles */
    long tc = travel / 127, rem = travel - tc * 127;
    if (tc > 0) {
        long yd = 0;
        if (r < 6) { yd = ((int8_t)rd(V_TEXT_HW) * 30L + tc / 2) / tc; if (yd < -128) yd = -128; if (yd > 127) yd = 127; }
        via(4, (unsigned)(tc > 255 ? 255 : tc));
        ramp((unsigned)yd & 0xff, 0x81, 0);       /* -127 */
    }
    if (rem) { via(4, 1); ramp(0, (unsigned)(-rem) & 0xff, 0); }
}
/* prints the string at U from (y, x); returns U past its $80 */
static unsigned print_str(unsigned y, unsigned x, unsigned u, int extra)
{
    unsigned long long t0 = cyc_total;
    unsigned w = rd(V_TEXT_HW + 1), n = 0;
    while (n < 64 && !(rd(u + n) & 0x80)) n++;
    reset0ref();
    via(4, 0x7F);
    ramp(y, x, 0);                          /* to the text's corner */
    for (int r = 0; r < 7; r++) text_row_sweep(u, n, r, w);
    long want = 1390 + 233 * (long)n + extra, used = (long)(cyc_total - t0);
    pad(want - used);
    return u + n + 1;
}
static int f_print_str_d(e6809_regs_t *r)
{
    r->u = print_str(r->a, r->b, r->u, 0);
    r->a = 0x03; r->b = 0x01; nz8(r, r->a); rts(r); return 1;
}
/* U -> height, width, y, x, string */
static int f_print_str_hwyx(e6809_regs_t *r)
{
    unsigned u = r->u;
    wr(V_TEXT_HW, rd(u)); wr(V_TEXT_HW + 1, rd(u + 1));
    r->u = print_str(rd(u + 2), rd(u + 3), u + 4, 25);
    r->a = 0x03; r->b = 0x01; nz8(r, r->a); rts(r); return 1;
}
/* U -> (y, x, string) ... ended by a 0 */
static int f_print_list(e6809_regs_t *r)
{
    unsigned u = r->u;
    for (int n = 0; n < 32 && rd(u); n++) u = print_str(rd(u), rd(u + 1), u + 2, 0);
    r->u = u; r->a = 0x03; r->b = 0x01; nz8(r, r->a); rts(r); return 1;
}

/* ===================================================================== */
/*  family 5: sound                                                     */
/* ===================================================================== */
/* The game's sound is a 14-byte image of the PSG registers at $C83F-$C84C
   (register 13 first, register 0 last); $C800-$C80D is the copy of what
   the PSG holds. */
#define V_MUSIC_WORK  0xC83F
#define V_SND_SHADOW  0xC800

static void psg_write(unsigned reg, unsigned val)
{
    wr(0xD001, reg & 0x0F);             /* register number on port A */
    wr(0xD000, 0x19); wr(0xD000, 0x01); /* latch it (BDIR + BC1), idle */
    wr(0xD001, val & 0xFF);
    wr(0xD000, 0x11); wr(0xD000, 0x01); /* write (BDIR), idle */
}

/* Init_Music_Buf: the image cleared, every channel off in the mixer */
static int f_init_music_buf(e6809_regs_t *r)
{
    for (unsigned k = 0; k < 14; k++) wr(V_MUSIC_WORK + k, 0);
    wr(V_MUSIC_WORK + 13 - 7, 0x3F);
    r->a = 0x3F; r->b = 0xFF; r->x = V_MUSIC_WORK;
    r->cc = (r->cc & ~(CC_Z | CC_V | CC_N)) | CC_C;
    rts(r);
    return 272;
}

/* Do_Sound: every register whose image differs from what the PSG holds is
   written to the PSG */
static int f_do_sound(e6809_regs_t *r)
{
    long t = 40;
    for (int reg = 13; reg >= 0; reg--) {               /* register 13 first */
        unsigned v = rd(V_MUSIC_WORK + 13 - (unsigned)reg);
        if (v != rd(V_SND_SHADOW + (unsigned)reg)) { psg_write((unsigned)reg, v); wr(V_SND_SHADOW + (unsigned)reg, v); t += 52; }
        t += 17;
    }
    pad(t);
    r->a = 0xFF; r->b = 0x00; r->x = V_SND_SHADOW; r->u = V_MUSIC_WORK + 14;
    r->cc = (r->cc & ~CC_Z) | CC_N;
    rts(r);
    return 1;
}

/* ===================================================================== */
/*  table                                                               */
/* ===================================================================== */
typedef int (*hle_fn)(e6809_regs_t *r);
typedef struct { uint16_t addr; const char *name; hle_fn fn; } entry_t;
static const entry_t TABLE[] = {
    { 0xF1AA, "DP_to_D0",       f_dp_d0 },
    { 0xF1AF, "DP_to_C8",       f_dp_c8 },
    { 0xF1B4, "Read_Btns_Mask", f_read_btns_mask },
    { 0xF1BA, "Read_Btns",      f_read_btns },
    { 0xF517, "Random",         f_random },
    { 0xF53F, "Clear_x_b",      f_clear_x_b },
    { 0xF550, "Clear_x_b_80",   f_clear_x_b_80 },
    { 0xF563, "Dec_Counters",   f_dec_counters },
    { 0xF584, "Abs_a_b",        f_abs_a_b },
    { 0xF683, "Move_Mem_a",     f_move_mem_a },
    { 0xF5D9, "Get_Rise_Idx",   f_get_rise_idx },
    { 0xF5DB, "Get_Run_Idx",    f_get_run_idx },
    { 0xF65B, "Xform_Run_a",    f_xform_run_a },
    { 0xF661, "Xform_Rise_a",   f_xform_rise_a },
    { 0xF61F, "Rot_VL_Mode",    f_rot_vl_mode },
    { 0xF593, "Rise_Run_Angle", f_rise_run_angle },
    { 0xF5FF, "Rise_Run_X",     f_rise_run_x },
    { 0xF84F, "Clear_Score",    f_clear_score },
    { 0xF85E, "Add_Score_a",    f_add_score_a },
    { 0xF87C, "Add_Score_d",    f_add_score_d },
    { 0xF8C7, "Compare_Score",  f_compare_score },
    { 0xF8D8, "New_Hi_Score",   f_new_hi_score },
    { 0xF8FF, "Obj_Hit",        f_obj_hit },
    { 0xF2AB, "Intensity_a",    f_intensity_a },
    { 0xF2A1, "Intensity_3F",   f_intensity_3f },
    { 0xF2A5, "Intensity_5F",   f_intensity_5f },
    { 0xF2A9, "Intensity_7F",   f_intensity_7f },
    { 0xF354, "Reset0Ref",      f_reset0ref },
    { 0xF410, "Draw_VLp",       f_draw_vlp },
    { 0xF3BC, "Mov_Draw_VL",    f_mov_draw_vl },
    { 0xF3B7, "Mov_Draw_VL_ab", f_mov_draw_vl_ab },
    { 0xF2D5, "Dot_List",       f_dot_list },
    { 0xF2E6, "Recalibrate",    f_recalibrate },
    { 0xF192, "Wait_Recal",     f_wait_recal },
    { 0xF37A, "Print_Str_d",    f_print_str_d },
    { 0xF373, "Print_Str_hwyx", f_print_str_hwyx },
    { 0xF38A, "Print_List",     f_print_list },
    { 0xF533, "Init_Music_Buf", f_init_music_buf },
    { 0xF289, "Do_Sound",       f_do_sound },
};
#define NT (int)(sizeof TABLE / sizeof TABLE[0])

static const entry_t *lookup(unsigned pc)
{
    if (pc < 0xF000) return 0;
    for (int i = 0; i < NT; i++) if (TABLE[i].addr == pc) return &TABLE[i];
    return 0;
}

/* only calls made from the cartridge are replaced: the system ROM's own
   internal calls belong to routines that are themselves replaced, or that
   still run from the ROM image (self-check builds) */
static unsigned caller_of(const e6809_regs_t *r) { return rd16(r->s) - 3; }

/* ---- self-check -------------------------------------------------------- */
int hle_verify = 0;
unsigned long long hle_trace_from = 0, hle_trace_to = 0;
const char *hle_skip = 0;                /* names not to replace (comma list) */
static unsigned long n_calls[64], n_bad[64];
static double cyc_rom[64], cyc_c[64];
static unsigned char *snap_a, *snap_b;
static size_t snap_n;

static int skipped(const char *name)
{
    if (!hle_skip) return 0;
    const char *p = strstr(hle_skip, name);
    if (!p) return 0;
    size_t l = strlen(name);
    return (p == hle_skip || p[-1] == ',') && (p[l] == 0 || p[l] == ',');
}

static void diff_report(const entry_t *e, const e6809_regs_t *ra, const e6809_regs_t *rb,
                        const unsigned char *sa, const unsigned char *sb)
{
    int i = (int)(e - TABLE);
    if (n_bad[i]++ >= 3) return;
    fprintf(stderr, "HLE %s differs (call %lu):", e->name, n_calls[i]);
#define CMP(f, m) if ((ra->f ^ rb->f) & m) fprintf(stderr, " " #f " rom=%X c=%X", ra->f & m, rb->f & m)
    CMP(a, 0xff); CMP(b, 0xff); CMP(x, 0xffff); CMP(y, 0xffff); CMP(u, 0xffff); CMP(s, 0xffff); CMP(pc, 0xffff); CMP(dp, 0xff);
    if ((ra->cc ^ rb->cc) & (CC_N | CC_Z)) fprintf(stderr, " cc rom=%02X c=%02X", ra->cc, rb->cc);
#undef CMP
    /* the snapshot starts with the 1 KB of RAM */
    int shown = 0;
    for (size_t k = 0; k < snap_n && shown < 8; k++)
        if (sa[k] != sb[k]) {
            if (k < 1024) fprintf(stderr, " [%04zX] rom=%02X c=%02X", 0xC800 + k, sa[k], sb[k]);
            else fprintf(stderr, " %s rom=%02X c=%02X", vecx_state_name(k), sa[k], sb[k]);
            shown++;
        }
    fprintf(stderr, "\n");
}

/* host: log what a ROM routine does, without replacing it (black box) */
const char *hle_observe = 0;            /* comma list of hex entry points */
FILE *hle_obs_file = 0;
static int observe(unsigned pc)
{
    if (!hle_observe || pc < 0xF000) return 0;
    char key[8]; snprintf(key, sizeof key, "%04X", pc);
    if (!strstr(hle_observe, key)) return 0;
    e6809_regs_t r, o;
    e6809_regs_get(&r);
    if (caller_of(&r) >= 0x8000) return 0;
    if (!hle_obs_file) hle_obs_file = stderr;
    unsigned char before[1024]; memcpy(before, vecx_ram(), 1024);
    int (*keep)(unsigned) = e6809_trap; e6809_trap = 0;
    unsigned ret = rd16(r.s), s_ret = (r.s + 2) & 0xffff; long cyc = 0;
    for (long g = 0; g < 2000000; g++) {
        e6809_regs_get(&o);
        if ((o.pc & 0xffff) == ret && (o.s & 0xffff) == s_ret) break;
        { unsigned ic = e6809_sstep(vecx_ifr() & 0x80, 0); vecx_tick((long)ic); cyc += ic; }
    }
    e6809_trap = keep;
    e6809_regs_get(&o);
    fprintf(hle_obs_file, "%04X in A=%02X B=%02X X=%04X Y=%04X U=%04X DP=%02X | out A=%02X B=%02X X=%04X Y=%04X U=%04X cc=%02X cyc=%ld |",
            pc, r.a & 0xff, r.b & 0xff, r.x & 0xffff, r.y & 0xffff, r.u & 0xffff, r.dp & 0xff,
            o.a & 0xff, o.b & 0xff, o.x & 0xffff, o.y & 0xffff, o.u & 0xffff, o.cc & 0xff, cyc);
    const unsigned char *after = vecx_ram();
    for (int k = 0; k < 1024; k++) if (before[k] != after[k] && (unsigned)(0xC800 + k) < (o.s & 0xffff) - 32) fprintf(hle_obs_file, " %04X:%02X>%02X", 0xC800 + k, before[k], after[k]);
    /* input memory: what X/U/Y point to */
    fprintf(hle_obs_file, " | X->");
    for (int k = 0; k < 8; k++) fprintf(hle_obs_file, "%02X", rd(r.x + (unsigned)k));
    fprintf(hle_obs_file, " U->");
    for (int k = 0; k < 8; k++) fprintf(hle_obs_file, "%02X", rd(r.u + (unsigned)k));
    fprintf(hle_obs_file, "\n");
    return (int)(cyc > 0 ? cyc : 1);
}

static int trap(unsigned pc)
{
    { int oc = observe(pc); if (oc) return oc; }
    const entry_t *e = lookup(pc);
    if (!e || skipped(e->name)) return 0;
    e6809_regs_t r;
    e6809_regs_get(&r);
    if (caller_of(&r) >= 0x8000) return 0;           /* internal call of the ROM */
    int idx = (int)(e - TABLE);
    n_calls[idx]++;
    if (hle_trace_from && cyc_total >= hle_trace_from && cyc_total < hle_trace_to)
        fprintf(stderr, "T %llu %s from %04X A=%02X B=%02X X=%04X D004=%02X\n", cyc_total, e->name, caller_of(&r), r.a & 0xff, r.b & 0xff, r.x & 0xffff, rd(0xD004));
    if (!hle_verify) {
        int c = e->fn(&r);
        e6809_regs_set(&r);
        return c;
    }
    /* self-check: the ROM routine first, from a copy of the state */
    if (!snap_a) { snap_n = vecx_state_size(); snap_a = malloc(snap_n); snap_b = malloc(snap_n); }
    unsigned char *s0 = malloc(snap_n);
    vecx_state_save(s0);
    e6809_regs_t r0 = r, ra, rb;
    int (*keep)(unsigned) = e6809_trap;
    e6809_trap = 0;
    unsigned ret = rd16(r.s), s_ret = (r.s + 2) & 0xffff;
    for (long guard = 0; guard < 2000000; guard++) {
        e6809_regs_get(&ra);
        if ((ra.pc & 0xffff) == ret && (ra.s & 0xffff) == s_ret) break;
        { unsigned ic = e6809_sstep(vecx_ifr() & 0x80, 0); vecx_tick((long)ic); }
    }
    e6809_trap = keep;
    e6809_regs_get(&ra);
    unsigned long long c_rom = cyc_total;
    vecx_state_save(snap_a);
    /* then this one, from the same state */
    vecx_state_load(s0);
    unsigned long long c_start = cyc_total;
    rb = r0;
    int c = e->fn(&rb);
    cyc_rom[idx] += (double)(c_rom - c_start);
    cyc_c[idx] += (double)(cyc_total - c_start) + c;
    vecx_state_save(snap_b);
    /* what the ROM routine left on the stack below its return is not state */
    unsigned s_exit = ra.s & 0xffff;
    if (s_exit >= 0xC800 && s_exit < 0xCC00) {
        size_t lo = s_exit > 0xC800 + 64 ? s_exit - 0xC800 - 64 : 0;
        for (size_t k = lo; k < s_exit - 0xC800; k++) snap_b[k] = snap_a[k];
    }
    /* the time the routine took is compared separately (cycles per call) */
    for (size_t k = 1024; k < snap_n; k++) {
        const char *nm = vecx_state_name(k);
        if (!strcmp(nm, "cyc_total") || !strcmp(nm, "fcycles") || !strncmp(nm, "via_t1c", 7) || !strncmp(nm, "via_t2c", 7) ||
            !strcmp(nm, "via_src") || !strcmp(nm, "via_srclk") || !strcmp(nm, "via_srb")) snap_b[k] = snap_a[k];
    }
    if (memcmp(snap_a, snap_b, snap_n) || ((ra.a ^ rb.a) & 0xff) || ((ra.b ^ rb.b) & 0xff) || ((ra.x ^ rb.x) & 0xffff) ||
        ((ra.y ^ rb.y) & 0xffff) || ((ra.u ^ rb.u) & 0xffff) || ((ra.s ^ rb.s) & 0xffff) || ((ra.pc ^ rb.pc) & 0xffff) ||
        ((ra.dp ^ rb.dp) & 0xff) || ((ra.cc ^ rb.cc) & (CC_N | CC_Z)))
        diff_report(e, &ra, &rb, snap_a, snap_b);
    e6809_regs_set(&rb);
    free(s0);
    return c;
}

void hle_install(void) { e6809_trap = trap; }

void hle_report(void)
{
    for (int i = 0; i < NT; i++)
        if (n_calls[i]) fprintf(stderr, "  %-16s calls %8lu  differences %lu   cycles/call rom %.0f c %.0f\n", TABLE[i].name, n_calls[i], n_bad[i],
                                cyc_rom[i] / n_calls[i], cyc_c[i] / n_calls[i]);
}
