/* FORTRESS OF NARZOD 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/*
 * nz3d.c - FORTRESS OF NARZOD 3D core: runs the untouched ROM, captures and
 * classifies its vectors, and composes the six wheel phases of a turn.
 * GPLv3.
 */
#include <string.h>
#include <stdlib.h>
#include "nz3d.h"
#include "vxm.h"
#include "e6809.h"
#include "intro.h"

/* ---- the ROM --------------------------------------------------------- */
#define ROM_LEN   8135u              /* significant bytes of the cartridge */
#define ROM_CRC   0xB661B07Au        /* CRC-32 of those bytes             */

/* routines of the cartridge: addresses in the ROM built from GCE's sources
   (Malban's Narzod project); for another dump they are found again by
   their first bytes, see relocate() */
static unsigned A_GBLAST = 0x0440, A_GBULET = 0x053B, A_GGUARD = 0x0616, A_GSPIKE = 0x07F0,
                A_GBIRD = 0x0910, A_TAIL = 0x0A62, A_CITDEL = 0x0B7B, A_MOVEXP = 0x1363,
                A_EXPDSP = 0x1378;
/* system ROM entry points */
#define A_WAITREC 0xF192             /* Wait_Recal: start of a frame  */
#define A_PRSTR   0xF495             /* Print_Str: raster text        */
#define A_DSHIP   0xF393             /* Print_Ships                   */
#define A_SCORE   0xEAB4             /* prints the score (system ROM, Mine Storm) */
#define A_SMESS   0xEA9D             /* a message overlay ("YOU MAY PASS", "END OF GAME"...) */
#define A_SCRBTH  0xEACF             /* both players' score, at the end of the game */
#define A_TXTSIZ  0xF385             /* a sized message ("ABANDON ALL HOPE") */
/* RAM */
#define R_TEXTH   0xC82A             /* raster text height, width     */
#define R_TEMP1   0xC88F             /* bullet loop counter in GBULET */
#define R_KILFLG  0xC8D8             /* killer sequence               */
#define BULETS    5                  /* war-bird bullets = last 5     */
static unsigned A_ENTRY = 0x002D, A_GAME1 = 0x0036, A_FIELD = 0x0140, A_KILL10 = 0x01C5;

/* routine signatures, to find the routines in another dump of the game.
   m: bytes that are addresses inside the cartridge (they move with the
   code), ignored on a second pass if the exact search fails */
static const struct { unsigned *a; uint8_t n; uint8_t sig[12]; uint16_t m; } SIGS[] = {
    { &A_GBLAST, 8, { 0x96,0xca,0x10,0x26,0x00,0xf3,0x96,0xec }, 0 },
    { &A_GBULET, 8, { 0x8e,0x17,0xd6,0x9f,0xc4,0x86,0x09,0x97 }, 0x006 },
    { &A_GGUARD, 8, { 0x86,0x06,0x97,0x8f,0xce,0xc9,0xc9,0x10 }, 0 },
    { &A_GSPIKE, 8, { 0x96,0x26,0x48,0x48,0x84,0x3f,0x8e,0x1e }, 0x080 },
    { &A_GBIRD, 10, { 0x86,0x03,0x97,0x8f,0xce,0xca,0xaf,0xa6,0xc4,0x10 }, 0 },
    { &A_TAIL,   8, { 0x96,0xca,0x26,0x42,0xb6,0xc9,0x1c,0xba }, 0 },
    { &A_CITDEL, 8, { 0xb6,0xc9,0x22,0x27,0x30,0x7a,0xc9,0x22 }, 0 },
    { &A_MOVEXP, 8, { 0x34,0x70,0xab,0x2a,0xa7,0x2a,0xe6,0x80 }, 0 },
    { &A_EXPDSP, 8, { 0x34,0x30,0xbd,0x14,0x28,0xbd,0xe7,0xd2 }, 0x018 },
    { &A_ENTRY,  8, { 0xbd,0xf1,0xaf,0x0c,0x24,0x86,0xff,0x97 }, 0 },
    { &A_GAME1,  8, { 0x86,0xbb,0x97,0x80,0x8e,0x01,0x03,0x9f }, 0x060 },
    { &A_FIELD, 12, { 0x34,0x08,0xbd,0xea,0xf0,0xbd,0x0b,0x7b,0x35,0x08,0xbd,0x12 }, 0x8C0 },
    { &A_KILL10,12, { 0x34,0x08,0xbd,0xea,0xf0,0xbd,0x0b,0x7b,0x35,0x08,0xdc,0xda }, 0x0C0 },
};

/* another dump of the game: find every routine again by its first bytes
   (the RAM layout must then be the same, which these bytes also check) */
static int sig_at(const uint8_t *r, unsigned k, int masked)
{
    for (unsigned j = 0; j < SIGS[k].n; j++)
        if (r[j] != SIGS[k].sig[j] && !(masked && (SIGS[k].m >> j & 1))) return 0;
    return 1;
}

int nz3d_sig_found[16];               /* per signature: matches (diagnosis) */
unsigned nz3d_rom_crc;

static int relocate(const uint8_t *rom, unsigned len)
{
    int ok = 1;
    for (unsigned k = 0; k < sizeof SIGS / sizeof SIGS[0]; k++) {
        int found = -1, count = 0;
        for (int masked = 0; masked < 2 && count != 1; masked++) {
            if (masked && !SIGS[k].m) break;
            found = -1; count = 0;
            for (unsigned i = 0; i + SIGS[k].n <= len && i < 0x8000; i++)
                if (sig_at(rom + i, k, masked)) { found = (int)i; count++; }
        }
        nz3d_sig_found[k] = count;
        if (count != 1) { ok = 0; continue; }
        *SIGS[k].a = (unsigned)found;
    }
    return ok;
}

long nz3d_class_lines[10];
uint32_t nz3d_frames;
enum { C_DECOR, C_ENEMY, C_PLAYER, C_BOSS, C_TEXT, C_OTHER, C_BIRD, C_GHOUL, C_CITY, C_N };
#define R_GRDTYP  0xC8CD             /* guardian kind: $01 crab, $09 spider, $11 stomper */

static const uint8_t *cart;
static psg_out_fn psg_out;

static uint32_t nz_crc32(const uint8_t *p, unsigned n)
{
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
    }
    return ~c;
}

/* ---- shadow call stack ------------------------------------------------ */
typedef struct { uint16_t target, s; } frame_t;
static frame_t cs[64];
static int csn;
static int call_pending;

int nz3d_debug_raster;
static int class_now;
static long tb_x0, tb_x1, tb_y0, tb_y1; static int tb_n;
#ifdef NZ_HOST
#include <stdio.h>
#include <stdlib.h>
#endif                /* class for the lines being drawn */
static int in_text;                  /* inside Print_Str                */
static int text_depth;

static int in_game;                  /* the game loop has been reached */
static int in_select;                /* inside the BIOS PLAYER / GAME selection (SELOPT) */
static unsigned A_SPRCNT = 0x14A0, A_XCITY = 0x16D1, A_XBCKSC = 0x16C1;
static int mtn_depth;                 /* >0: drawing the mountains (XBCKSC, "fortress landscape") */
static unsigned A_IDUFFY = 0x10000, A_GATE33 = 0x10000;   /* the little spire on the last gate */
static int spire_depth;               /* >0: drawing it (IDUFFY with X = GATE33) */
static int stage;                    /* see nz3d_in_intro */
static uint32_t title_cyc;
static int title_go;                 /* the cartridge's title screen is on */
static psg_out_fn psg_fwd;
static void psg_gate(unsigned r, unsigned v) { if (stage != 0 || title_go) psg_fwd(r, v); }   /* the console's own jingle is not heard */
static int city_depth;               /* >0: drawing the killer's city   */
static int city_g0 = -1;             /* group of the city's first object */
/* the city behind the killer: 4 skyline strings (CITY1..4), 10 buildings.
   Each building gets its own mixed colour, neighbours always different;
   the building is told by the x of the line's middle (dashes included) */
enum { C_VIOLET = 16, C_YELLOW, C_SKY, C_ORANGE, C_PINK, C_BROWN, C_GOLD, C_ROSE, C_SPIRE, C_CITYK, C_ALL };
static int city_building(int k, long x)
{
    switch (k) {
    case 0: return x < 2159 ? C_YELLOW : x < 4191 ? C_ORANGE : C_SKY;   /* spire, great tower, block */
    case 1: return x < 5969 ? C_VIOLET : C_PINK;                         /* low buildings, right */
    case 2: return x > -2100 ? C_PINK : x > -4572 ? C_SKY : C_YELLOW;    /* left: block, spike, low */
    default: return x > -5334 ? C_ORANGE : C_VIOLET;                     /* left: spire, block */
    }
}
static int classify(void)
{
    int kil = in_game && vxm_peek(R_KILFLG) != 0;
    /* a message overlay (YOU MAY PASS, ABANDON ALL HOPE, END OF GAME) is
       often called from inside the fortress/decor drawing (CITDEL): it must
       win over that outer frame, or it inherits the decor's own depth and
       doubles badly without the headset */
    for (int i = 0; i < csn; i++)
        if (cs[i].target == A_SMESS || cs[i].target == A_SCRBTH || cs[i].target == A_TXTSIZ) return C_TEXT;
    for (int i = 0; i < csn; i++) {  /* outermost game routine wins */
        unsigned t = cs[i].target;
        if (t == A_GBLAST || t == A_TAIL || t == A_MOVEXP || t == A_EXPDSP) return C_PLAYER;
        if (t == A_GBULET) {
            if (vxm_peek(R_TEMP1) > BULETS) return C_PLAYER;
            return kil ? C_BOSS : C_BIRD;               /* the war-birds' shots */
        }
        if (t == A_GBIRD) return kil ? C_BOSS : C_BIRD;
        if (t == A_GGUARD) return kil ? C_BOSS : vxm_peek(R_GRDTYP) == 0x11 ? C_GHOUL : C_ENEMY;
        if (t == A_GSPIKE) return kil ? C_BOSS : vxm_peek(R_GRDTYP) == 0x11 ? C_GHOUL : C_ENEMY;
        if (t == A_CITDEL) return city_depth ? C_CITY : mtn_depth ? C_BROWN : spire_depth ? C_SPIRE : C_DECOR;
        if (t == A_DSHIP) return C_TEXT;
    }
    return kil ? C_BOSS : C_OTHER;
}

/* ---- frames ------------------------------------------------------------ */
typedef struct { int16_t x0, y0, x1, y1; uint8_t z, cls; uint16_t grp; } item_t;
typedef struct {
    int16_t x, y; int8_t h; uint8_t w, z, score, msg, sel; char s[34];
    /* the dots Print_Str drew for it (Web Warp 3D's text_from_dots) */
    int32_t minx, ytop, ybot, dot; int ndots; uint8_t zmax;
} ctext_t;
#define MAXIT 1400
#define MAXTX 12
#define MAXGRP 512
typedef struct {
    item_t it[MAXIT]; int n;
    ctext_t tx[MAXTX]; int ntx;
    int16_t gy[MAXGRP];              /* anchor 'y' of each group */
    int ngrp;
} pic_t;
static pic_t pics[2];
static pic_t *cur = &pics[0], *done = &pics[1];
static int have_done;
static int grp;                      /* current group = since last zeroing */
static int grp_open;                 /* group has no anchor yet */
static int zbright = 127;

static void on_zero(void)
{
    if (cur->ngrp < MAXGRP - 1) cur->ngrp++;
    grp = cur->ngrp;
    grp_open = 1;
}

static void on_line(long x0, long y0, long x1, long y1, unsigned char z)
{
    if (in_text) {
        if (!tb_n || x0 < tb_x0) tb_x0 = x0 < x1 ? x0 : x1;
        if (!tb_n || x1 > tb_x1) tb_x1 = x1 > x0 ? x1 : x0;
        if (!tb_n || y0 < tb_y0) tb_y0 = y0;
        if (!tb_n || y0 > tb_y1) tb_y1 = y0;
        tb_n++;
        if (cur->ntx && y0 == y1) {
            ctext_t *t = &cur->tx[cur->ntx - 1];
            long xa = x0 < x1 ? x0 : x1, len = x1 > x0 ? x1 - x0 : x0 - x1;
            if (xa < t->minx) t->minx = (int32_t)xa;
            if (y0 > t->ytop) t->ytop = (int32_t)y0;
            if (y0 < t->ybot) t->ybot = (int32_t)y0;
            if (len > 0 && len < t->dot) t->dot = (int32_t)len;
            if (z > t->zmax) t->zmax = z;
            t->ndots++;
        }
        if (!nz3d_debug_raster) return;  /* raster texts are redrawn as strokes */
    }
    if (cur->n >= MAXIT) return;
    if (x0 == x1 && y0 == y1 && cur->n && !grp_open) {
        /* a dot where the previous line ended: the beam resting on a
           vertex between two vectors. Already lit by that line; drawing it
           again only costs time in the sector */
        const item_t *p = &cur->it[cur->n - 1];
        if (p->grp == grp && p->x1 == x0 && p->y1 == y0) { nz3d_class_lines[9]++; return; }
    }
    if (grp_open) { cur->gy[grp] = (int16_t)y0; grp_open = 0; }
    item_t *it = &cur->it[cur->n++];
    it->x0 = (int16_t)x0; it->y0 = (int16_t)y0; it->x1 = (int16_t)x1; it->y1 = (int16_t)y1;
    it->z = z; it->cls = (uint8_t)(in_text ? C_OTHER : class_now); it->grp = (uint16_t)grp;
    if (it->cls == C_CITY) {
        if (city_g0 < 0) city_g0 = grp;
        it->cls = (uint8_t)city_building(grp - city_g0, (x0 + x1) / 2);
    }
    if (it->cls < 10) nz3d_class_lines[it->cls]++;
#ifdef NZ_HOST
    if (it->cls == C_CITY && getenv("CITYDUMP") && nz3d_frames == (unsigned)atoi(getenv("CITYDUMP")))
        printf("CITY g%d %ld,%ld -> %ld,%ld\n", grp, x0, y0, x1, y1);
#endif
}

static void end_frame(void)
{
    nz3d_frames++;
    pic_t *t = done; done = cur; cur = t;
    cur->n = 0; cur->ntx = 0; cur->ngrp = 0;
    grp = 0; grp_open = 1;
    have_done = 1;
}

static void on_pc(unsigned pc, unsigned s)
{
    while (csn && s > cs[csn - 1].s) {          /* returned */
        if (in_text && csn <= text_depth) {
            in_text = 0;
#ifdef NZ_HOST
            if (nz3d_debug_raster == 2 && tb_n && cur->ntx) {
                ctext_t *t = &cur->tx[cur->ntx - 1];
                printf("TEXT%s '%s' at %d,%d h=%d w=%d  bbox x %ld..%ld y %ld..%ld\n", t->score ? "(score)" : "", t->s, t->x, t->y, t->h, t->w, tb_x0, tb_x1, tb_y0, tb_y1);
            }
#endif
            tb_n = 0;
        }
        if (city_depth && csn <= city_depth) city_depth = 0;
        if (mtn_depth && csn <= mtn_depth) mtn_depth = 0;
        if (spire_depth && csn <= spire_depth) spire_depth = 0;
        csn--;
    }
    if (call_pending) {
        call_pending = 0;
        if (csn < 64) { cs[csn].target = (uint16_t)pc; cs[csn].s = (uint16_t)s; csn++; }
        if (pc == A_WAITREC) end_frame();
        if (pc == A_SPRCNT && e6809_reg_u() == A_XCITY && !city_depth) { city_depth = csn; city_g0 = -1; }
        if (pc == A_SPRCNT && e6809_reg_u() == A_XBCKSC && !mtn_depth) mtn_depth = csn;
        if (pc == A_IDUFFY && e6809_reg_x() == A_GATE33 && !spire_depth) spire_depth = csn;
        class_now = classify();
    }
    if (pc == A_PRSTR && !in_text) {
            /* a raster text: keep its string, position and size */
            if (cur->ntx < MAXTX) {
                ctext_t *t = &cur->tx[cur->ntx++];
                t->ndots = 0; t->minx = 1 << 30; t->ytop = -(1 << 30); t->ybot = 1 << 30; t->dot = 1 << 30; t->zmax = 0;
                long bx, by; vxm_beam(&bx, &by);
                t->x = (int16_t)bx; t->y = (int16_t)by;
                t->h = (int8_t)vxm_peek(R_TEXTH); t->w = vxm_peek(R_TEXTH + 1);
                t->z = (uint8_t)zbright;
                t->score = 0; t->msg = in_select; t->sel = in_select;
                for (int i = 0; i < csn; i++) {
                    if (cs[i].target == A_SCORE) t->score = 1;
                    if (cs[i].target == A_SMESS || cs[i].target == A_SCRBTH) t->msg = 1;
                }
#ifdef NZ_HOST
                if (getenv("TXSTACK") && in_game) { static int nn; if (nn++ < 40) { printf("STK"); for (int i = 0; i < csn; i++) printf(" %04X", cs[i].target); printf("\n"); } }
#endif
                unsigned u = e6809_reg_u(); int k = 0;
                for (; k < 33; k++) {
                    unsigned char c = vxm_peek(u + k);
                    if (c & 0x80) break;
                    t->s[k] = (char)c;
                }
                t->s[k] = 0;
                if (stage == 0 && !title_go && !memcmp(t->s, "FORTRESS", 8)) { title_go = 1; title_cyc = 0; }
                if (!memcmp(t->s, "LEVEL", 5)) t->msg = 0;   /* printed as a message, but part of the play field: yellow */
            }
            in_text = 1; text_depth = csn;
    }
    if (stage == 0 && pc == A_ENTRY) { if (nz3d_flat) stage = 2; else { stage = 1; intro_start(); vxm_halt = 1; } }
    if (pc == A_FIELD || pc == A_KILL10) in_game = 1;
    else if (pc == A_ENTRY || pc == A_GAME1) in_game = 0;
    /* GAME1 + $0C: JSR SELOPT ($F7A9), the console's PLAYER / GAME page;
       it returns to GAME1 + $0F */
    if (pc == A_GAME1 + 0x0C && vxm_peek(pc) == 0xBD && vxm_peek(pc + 1) == 0xF7 && vxm_peek(pc + 2) == 0xA9) in_select = 1;
    else if (pc == A_GAME1 + 0x0F) in_select = 0;
    unsigned op = vxm_peek(pc);
    if (op == 0xBD || op == 0xAD || op == 0x9D || op == 0x8D || op == 0x17) call_pending = 1;
    else if (csn && (op == 0x39 || op == 0x35 || op == 0x3B)) { /* returns: class may change */ }
}

/* after each instruction batch the class is re-evaluated when the stack
   shrinks: cheap enough to do it on every line instead */
static void on_line_cls(long x0, long y0, long x1, long y1, unsigned char z)
{
    class_now = classify();
    on_line(x0, y0, x1, y1, z);
}

/* ---- public ------------------------------------------------------------- */
int nz3d_disp_near = -3100, nz3d_disp_far = 3200;   /* "sort de l'ecran" asked for: only the
                                                        near (pop-out) side was pushed further;
                                                        the far side (sinking into the screen)
                                                        is back to where it was */
int nz3d_last_counts[PH_N];

/* 0: the console starts the cartridge (its title tune plays; its VECTREX
      screen is replaced by the title, typed); 1: "in 3D" and "and in
      COLOR" (the game waits at its entry); 2: the game */

int nz3d_in_intro(void) { return stage < 2; }
void nz3d_skip_intro(void) { stage = 2; }
int nz3d_stage(void) { return stage; }
int nz3d_title_ready(void) { return title_go; }   /* the cartridge's title page is up */
int nz3d_in_game(void) { return in_game && !in_select; }   /* a game is being played */

/* the killer's city: KILCIT does LDU #XCITY / JSR SPRCNT / JSR INT3Q($F2A5)
   / LDU #KBACK / JSR SPRCNT; found by that pattern in any dump.
   The mountains of the normal play field: CITDEL ends with JSR INT2Q($F2A1)
   / LDU #XBCKSC / JSR SPRCNT / RTS ("draw fortress landscape": LMTN, RMTN,
   LPEAK, RSLOPE, RPEAK...), found the same way */
static void find_city(const uint8_t *r, unsigned len)
{
    A_XCITY = A_XBCKSC = 0x10000;               /* not found: stays green */
    for (unsigned i = 0; i + 15 <= len && i < 0x8000; i++)
        if (r[i] == 0xCE && r[i + 3] == 0xBD && r[i + 6] == 0xBD && r[i + 7] == 0xF2 && r[i + 8] == 0xA5 &&
            r[i + 9] == 0xCE && r[i + 12] == 0xBD && r[i + 4] == r[i + 13] && r[i + 5] == r[i + 14]) {
            A_XCITY = (unsigned)(r[i + 1] << 8 | r[i + 2]);
            A_SPRCNT = (unsigned)(r[i + 4] << 8 | r[i + 5]);
            break;
        }
    for (unsigned i = 0; i + 10 <= len && i < 0x8000; i++)
        if (r[i] == 0xBD && r[i + 1] == 0xF2 && r[i + 2] == 0xA1 && r[i + 3] == 0xCE && r[i + 6] == 0xBD &&
            (unsigned)(r[i + 7] << 8 | r[i + 8]) == A_SPRCNT && r[i + 9] == 0x39) {
            A_XBCKSC = (unsigned)(r[i + 4] << 8 | r[i + 5]);
            break;
        }
    /* the upper roadway's gate (the last one before the killer) gets a
       spire: LDA #$48 / JSR INTENS / LDX #GATE33 / JSR IDUFFY */
    A_IDUFFY = A_GATE33 = 0x10000;
    for (unsigned i = 0; i + 11 <= len && i < 0x8000; i++)
        if (r[i] == 0x86 && r[i + 1] == 0x48 && r[i + 2] == 0xBD && r[i + 3] == 0xF2 && r[i + 4] == 0xAB &&
            r[i + 5] == 0x8E && r[i + 8] == 0xBD) {
            A_GATE33 = (unsigned)(r[i + 6] << 8 | r[i + 7]);
            A_IDUFFY = (unsigned)(r[i + 9] << 8 | r[i + 10]);
            break;
        }
}

int nz3d_init(const uint8_t *rom, unsigned romlen, const uint8_t *bios, psg_out_fn psg)
{
    nz3d_rom_crc = romlen >= ROM_LEN ? nz_crc32(rom, ROM_LEN) : 0;
    int v82 = romlen >= 8192 && nz_crc32(rom, 8192) == 0x13A35C8Au;
    int known = romlen >= ROM_LEN && nz3d_rom_crc == ROM_CRC;
#ifdef NZ_HOST
    if (getenv("V82")) v82 = 1;                 /* test ROMs made from the 1982 dump */
    if (getenv("CLASSIC")) nz3d_classic = 1;
    if (getenv("NOCRC")) known = 1;             /* test ROMs made from the 1983 build */
#endif
    if (v82) {
        /* the cartridge as sold ("GCE 1982", the usual 8 KB dump): same
           game and same RAM, code assembled a little differently */
        A_GBLAST = 0x0467; A_GBULET = 0x0563; A_GGUARD = 0x063E; A_GSPIKE = 0x081C;
        A_GBIRD = 0x093E;  A_TAIL = 0x0A94;   A_CITDEL = 0x0BBF; A_MOVEXP = 0x13A5;
        A_EXPDSP = 0x13BA; A_ENTRY = 0x002D;  A_GAME1 = 0x0036;  A_FIELD = 0x0142;
        A_KILL10 = 0x01CE;
    } else if (!known) {
        if (romlen < 4096 || memcmp(rom + 0x11, "FORTRESS", 8) || !relocate(rom, romlen)) return 0;
    }
    if (bios[0xF9F4 - 0xE000 + 0x21] != 0x20) { /* 'A' top row "..#....." */ }
    find_city(rom, romlen);
#ifdef NZ_HOST
    if (getenv("NOCITY")) A_XCITY = 0x10000;
#endif
    cart = rom; psg_out = psg;
    font_init(bios);
    intro_init(psg);
    vxm_on_line = on_line_cls;
    vxm_on_zero = on_zero;
    psg_fwd = psg; vxm_on_psg = psg_gate;
    e6809_pc_hook = on_pc;
    vxm_init(bios, rom, romlen);
    /* a warm start (the console's own flag, $CBFE = $7321, as after the reset
       button): its VECTREX screen and jingle are skipped, the cartridge's
       title comes at once */
    vxm_ram()[0x3FE] = 0x73; vxm_ram()[0x3FF] = 0x21;
    csn = 0; call_pending = 0; in_text = 0; in_game = 0; in_select = 0; city_depth = 0; mtn_depth = 0; spire_depth = 0;
    cur->n = done->n = 0; have_done = 0;
    stage = 0; title_cyc = 0; title_go = 0;
    return 1;
}

void nz3d_run(uint32_t cycles, const input_t *in)
{
    static int hold_buttons;
    if (stage == 1) {
        if (!intro_run(cycles, in)) { stage = 2; hold_buttons = 1; }
        return;                       /* the game waits at its entry */
    }
    if (stage == 0) {
        vxm_set_input(0, 0, 0);
        /* the console's VECTREX screen: not shown, not heard, run fast;
           the cartridge's title screen (its tune): at its own pace */
        if (!title_go) { vxm_run((long)cycles * 6); return; }
        title_cyc += cycles;
        vxm_run((long)cycles);
        return;
    }
    /* the button that skipped the intro must not also answer the game's
       PLAYER / GAME screen (it vanished at once): nothing until released */
    if (hold_buttons && !(in->buttons & 0x0f)) hold_buttons = 0;
    vxm_set_input(hold_buttons ? 0 : in->buttons, in->jx, in->jy);
    /* the PLAYER / GAME page stays until the player starts (button 4): the
       console's own time-out ($C82F, counted down each frame, about 5 s)
       is kept from running out */
    if (in_select) { unsigned char *r = vxm_ram(); if (r[0x2F] < 100) r[0x2F] = 100; }
    vxm_run((long)cycles);
}

void dl_add(dlist_t *d, int x0, int y0, int x1, int y1, int z)
{
    if (d->n >= MAXLINES) return;
    line_t *l = &d->l[d->n++];
    l->x0 = (int16_t)x0; l->y0 = (int16_t)y0; l->x1 = (int16_t)x1; l->y1 = (int16_t)y1;
    l->z = (uint8_t)(z > 127 ? 127 : z);
}

/* play field: bottom (near) and top (far) in beam units */
#define Y_NEAR (-15000)
#define Y_FAR  (12000)
int nz3d_relief = 8;                 /* 0..10, set from the in-game menu */
int nz3d_conv = 0;                   /* -5..+5, the menu's convergence (as in STAR SHIP 3D): the whole
                                        game moved back (+) or forward (-), CONV_STEP a step, times
                                        the relief; the texts (score, messages) stay on the screen */
#define CONV_STEP 300
int nz3d_flat = 0;                    /* 1: no wheel: the plain game, in 2D, one colour (green), no intro */
int nz3d_classic = 0;                /* 1: the original overlay's colours (all green), sky line, score violet */
static int disp_of_y(int y)
{
    if (y < Y_NEAR) y = Y_NEAR;
    if (y > Y_FAR) y = Y_FAR;
    int d = nz3d_disp_near + (int)((long)(y - Y_NEAR) * (nz3d_disp_far - nz3d_disp_near) / (Y_FAR - Y_NEAR));
    return d * nz3d_relief / 8;
}

/* colour of each class: brightness given to the blue, green and red
   sectors (16 = full). A mixed colour is the same line drawn in several
   sectors of the same eye, with the same disparity: the relief is the same.
     violet   = full blue + some red   (war-birds and their shots)
     sky blue = full blue + a little green (the stompers, bell-shaped) */
static const uint8_t COLOUR[C_ALL][3] = {
    [C_DECOR]  = { 0, 16, 0 },
    [C_ENEMY]  = { 16, 0, 0 },
    [C_PLAYER] = { 0, 0, 16 },
    [C_BOSS]   = { 0, 0, 16 },
    [C_TEXT]   = { 0, 0, 16 },
    [C_OTHER]  = { 0, 16, 0 },
    [C_BIRD]   = { 16, 3, 15 },          /* violet, a touch darker */
    [C_GHOUL]  = { 16, 9, 0 },           /* sky blue, a touch darker */
    [C_VIOLET] = { 16, 3, 15 },
    [C_YELLOW] = { 0, 12, 16 },
    [C_SKY]    = { 16, 9, 0 },
    [C_ORANGE] = { 0, 5, 16 },
    [C_PINK]   = { 8, 3, 16 },
    [C_ROSE]   = { 10, 2, 16 },           /* pink: war-birds that fire */
    [C_SPIRE]  = { 0, 0, 16 },            /* the spire on the last gate (as on the box): red */
    [C_GOLD]   = { 0, 14, 16 },           /* orange-yellow: ghouls on the levels where the war-birds shoot */
    [C_BROWN]  = { 0, 10, 16 },          /* the mountains: red with some green, brighter */
    [C_CITYK]  = { 0, 16, 0 },           /* the city in the last fight: green (was sky blue, 16,11,0: blue had no time left for its texts) */
};

/* the dots of one Print_Str, back to a raster text item (Web Warp 3D's
   text_from_dots): the rows are the distinct y of its dots, a dot is the
   shortest dash, a character cell is 18 dots (the system's print loop), the
   left edge is found from the leftmost lit pixel of the string in the font */
static int text_from_dots(const ctext_t *c, int *x, int *y, int *cw, int *ch, int *n0, int *n1)
{
    int n = (int)strlen(c->s);
    if (c->ndots < 2 || c->dot >= (1 << 30) || n <= 0) return 0;
    int first = -1, last = -1, lmin = 1 << 30;
    for (int r = 0; r < 7; r++) {
        int any = 0;
        for (int k = 0; k < n; k++) {
            uint8_t b = nz3d_font_row(nz3d_bios, c->s[k], r);
            for (int j = 0; j < 8; j++) if (b & (0x80 >> j)) { any = 1; if (k * 18 + j < lmin) lmin = k * 18 + j; }
        }
        if (any) { if (first < 0) first = r; last = r; }
    }
    if (lmin >= (1 << 30) || last <= first) return 0;
    int pitch = (c->ytop - c->ybot) / (last - first);
    if (pitch <= 0) return 0;
    int a = 0, b = n;                         /* spaces at either end print nothing */
    while (a < b && c->s[a] == ' ') a++;
    while (b > a && c->s[b - 1] == ' ') b--;
    if (a >= b) return 0;
    *x = c->minx - lmin * c->dot + a * 18 * c->dot;
    *y = c->ytop + (first + 1) * pitch;
    *cw = 18 * c->dot; *ch = 7 * pitch; *n0 = a; *n1 = b;
    return 1;
}

/* the console's texts, drawn as the console draws them (raster), flat:
   the score yellow, the other texts red; the cartridge's title page green */
static void emit_texts(turn_t *T, int title)
{
    for (int k = 0; k < done->ntx; k++) {
        const ctext_t *t = &done->tx[k];
        int x, y, cw, ch, a, b;
        if (!text_from_dots(t, &x, &y, &cw, &ch, &a, &b)) continue;
        /* the final score is printed twice by the cartridge at game over, at
           the same place (as the score and as a message): once is enough
           (twice overloaded the red sector and showed as two overlapping
           prints); the score's own print is kept */
        if (!t->score) {
            int dup = 0;
            for (int k2 = 0; k2 < done->ntx && !dup; k2++) {
                const ctext_t *u = &done->tx[k2];
                if (k2 != k && u->score && !strcmp(u->s, t->s) && u->x == t->x && u->y == t->y) dup = 1;
            }
            if (dup) continue;
        }
#ifdef NZ_HOST
        extern double sim_t; if (getenv("TXTDBG")) printf("%.2f TXT '%s' msg %d score %d -> x %d y %d cw %d ch %d\n", sim_t, t->s, t->msg, t->score, x, y, cw, ch);
#endif
        static const uint8_t RED[3] = { 0, 0, 16 }, YELLOW[3] = { 0, 12, 16 }, GREEN[3] = { 0, 16, 0 };
        /* the play field's own texts: the score yellow (printed first in
           green and red), LEVEL and its number and the ships left blue (the
           red sector had no time left for them: they flickered); YOU MAY
           PASS blue, the other messages (GAME OVER) red */
        static const uint8_t BLUE[3] = { 16, 0, 0 };
        /* the PLAYER / GAME page: PLAYER and its number blue, GAME and
           its number green (four strings in one colour did not fit its sector) */
        static const uint8_t VIOLET[3] = { 16, 0, 13 };
        /* title page: FORTRESS, OF, NARZOD blue; the copyright line green
           (four lines do not fit in one colour's time: blue takes three) */
        if (title) x = -(((b - a) - 1) * cw + cw / 2) / 2;       /* each line centred on the screen */
        const uint8_t *col = nz3d_flat ? GREEN : title ? (strstr(t->s, "GCE") ? GREEN : BLUE)
                           : t->sel ? (y > 2000 ? GREEN : BLUE)         /* PLAYER and its number green, GAME and its number blue */
                           : nz3d_classic ? (t->score ? VIOLET : GREEN)     /* classic (not offered for now) */
                           : (t->msg && !t->score) ? BLUE   /* the messages (YOU MAY PASS, GAME OVER) blue: the red has no time left */
                           : t->score ? YELLOW      /* the score */
                           : BLUE;                  /* LEVEL and its number, ships left: the blue sector has room */
        /* the score: printed first in both its sectors (green and red), so
           that it is yellow every turn, however full they are */
        /* the warning before the last fight (ABANDON ALL HOPE / YE WHO ENTER
           HERE): the cartridge puts its two lines 1016 apart, less than the
           height its raster letters take here (1225): they overlapped. They
           are moved apart (1.4 letter heights between them), a little wider,
           and printed every turn (blue, with the score's priority) */
        int warn = !title && (!strncmp(t->s + a, "ABANDON", 7) || !strncmp(t->s + a, "YE WHO", 6));
        if (warn) {
            int up = t->s[a] == 'A';
            y += up ? 350 : -350;
            x -= ((b - a) * cw) / 14;       /* wider by 1/7, still centred */
            cw += cw / 7;
            col = nz3d_flat ? GREEN : BLUE;
        }
        nz3d_text_prio = !title && (t->score || warn);
        dl_text(T, col, t->s + a, b - a, x, y, cw, ch, 1, 7, 0, col == RED ? 120 : 127);
        nz3d_text_prio = 0;
    }
}

/* classic mode: the edge of the sky, as on the box (blue sky over black
   peaks), a row of peaks above the game's own mountains, in blue vectors,
   at the far end of the relief */
static void sky_line(turn_t *T)
{
    /* the profile of the box's sky line (photo of the box, scaled so that
       the highest summit stays under the score) */
    static const int16_t P[][2] = {
        { -16000, 11300 }, { -11740, 12370 }, { -8630, 11370 }, { -3980, 14730 }, { -2425, 14020 },
        { -485, 15300 }, { 4365, 11870 }, { 6890, 13300 }, { 9990, 11440 }, { 11930, 12440 }, { 16000, 11300 } };
    int d = (nz3d_disp_far + nz3d_conv * CONV_STEP) * nz3d_relief / 8;
    for (unsigned i = 1; i < sizeof P / sizeof P[0]; i++) {
        dl_add(&T->ph[PH_RB], P[i - 1][0] + d / 2, P[i - 1][1], P[i][0] + d / 2, P[i][1], 110);
        dl_add(&T->ph[PH_LB], P[i - 1][0] - d / 2, P[i - 1][1], P[i][0] - d / 2, P[i][1], 110);
    }
}

void nz3d_optimize(turn_t *t);
void nz3d_compose(turn_t *T)
{
    for (int p = 0; p < PH_N; p++) T->ph[p].n = T->ph[p].nt = T->ph[p].np = T->ph[p].ns = 0;
    /* the cartridge's own title page (FORTRESS / OF / NARZOD), as it prints it */
    if (stage == 0) { if (title_go && have_done) emit_texts(T, 1); goto count; }
    if (stage == 1) { intro_compose(T); goto count; }
    if (!have_done) goto count;
    int cannon = (vxm_peek(0xC8CE) & 0x80) != 0;
    /* the fight with the guardian (KILFLG): the field blue, the city behind
       one sky blue. Red already carries the guardian, the ship and the score
       (about 100 lines a turn, 169 at worst, where blue had 26 and green
       48): the field and the city go to blue and green, the sectors that
       had time to spare, and the city no longer takes three colours */
    int kil = in_game && vxm_peek(R_KILFLG) != 0;
    for (int pass = 0; pass < 3; pass++) {
    if (pass == 2) for (int p = 0; p < PH_N; p++) T->ph[p].np = T->ph[p].ns = T->ph[p].n;   /* the mountains, then the ship: always drawn */
#ifdef NZ_HOST
    if (getenv("CLSDBG") && in_game) { static int pc[3]; static long tot[3], nn; pc[pass] = T->ph[2].n; if (pass == 2) { tot[0] += pc[1]; tot[1] += pc[2]-pc[1]; nn++; if (nn % 200 == 0) printf("red: mountains %.1f ship %.1f\n", tot[0]/(double)nn, tot[1]/(double)nn); } }
#endif
    for (int i = 0; i < done->n; i++) {
        const item_t *it = &done->it[i];
        /* the mountains (deep) before the ship: in red, the deep lines must
           stay away from the end of the sector (see the driver) */
        if ((it->cls == C_BROWN ? 0 : it->cls == C_PLAYER ? 1 : 2) != pass) continue;
        int d0, d1;
        if (it->cls == C_DECOR || it->cls >= C_VIOLET) { d0 = disp_of_y(it->y0); d1 = disp_of_y(it->y1); }
        else if (it->cls == C_TEXT || it->cls == C_OTHER) { d0 = d1 = 0; }
        else { d0 = d1 = disp_of_y(done->gy[it->grp]); }
        if (it->cls != C_TEXT && it->cls != C_OTHER) { int cv = nz3d_conv * CONV_STEP * nz3d_relief / 8; d0 += cv; d1 += cv; }
        /* levels where the war-birds fire (GAMCMD bit 7): birds and their
           shots pink, the ghouls of that level orange-yellow */
        int cc = it->cls;
        if (nz3d_classic || nz3d_flat) cc = C_DECOR;   /* the overlay of 1982 / no wheel: all green */
        else if (cannon && cc == C_BIRD) cc = C_ROSE;
        else if (kil && cc == C_DECOR) cc = C_ENEMY;
        else if (kil && cc >= C_VIOLET && cc <= C_PINK) cc = C_CITYK;   /* the city green (violet buildings: red had no time for them, see LISEZMOI) */
        for (int ch = 0; ch < 3; ch++) {
            int w = COLOUR[cc][ch];
            if (!w) continue;
            int z = it->z * w / 16;
            dl_add(&T->ph[ch], it->x0 + d0 / 2, it->y0, it->x1 + d1 / 2, it->y1, z);
            dl_add(&T->ph[3 + ch], it->x0 - d0 / 2, it->y0, it->x1 - d1 / 2, it->y1, z);
        }
    }
    }
    emit_texts(T, 0);
    if (nz3d_classic && in_game && !vxm_peek(R_KILFLG)) sky_line(T);
count:
    nz3d_optimize(T);
    for (int p = 0; p < PH_N; p++) nz3d_last_counts[p] = T->ph[p].n;
}

/* ---- drawing order -------------------------------------------------------
   The lines of a phase are grouped in chains (each line starting where the
   previous one ended); the chains are then drawn nearest first, reversed
   when their far end is nearer, so the beam travels as little as possible
   between them and the library seldom has to re-zero. */
#define MAXCH 600
/* how far a line sits from the screen plane (its disparity, whatever the
   relief), in 4 bands: 0 flat ... 3 deepest or nearest */
static int depth_band(const line_t *l)
{
    int y = (l->y0 + l->y1) / 2;
    if (y < Y_NEAR) y = Y_NEAR;
    if (y > Y_FAR) y = Y_FAR;
    long d = nz3d_disp_near + (long)(y - Y_NEAR) * (nz3d_disp_far - nz3d_disp_near) / (Y_FAR - Y_NEAR) + nz3d_conv * CONV_STEP;
    if (d < 0) d = -d;
    int b = (int)(d * 4 / 3300); return b > 3 ? 3 : b;
}
/* Lines that cost a whole positioning and show nothing: the cartridge's
   dots at the start of its polylines (a zero-length line on a corner some
   other line already reaches), and the same segment drawn twice (the ship
   has several). In the red of a game turn, 14 of 56 lines were such dots
   and a few more were doubles: red had no time for them (ship cut on its
   right, its shots dropped, the score put off). Isolated dots (shots,
   stars) are kept. Done over [lo, hi), the order kept. */
static int dl_prune_range(dlist_t *d, int lo, int hi)
{
    line_t *l = d->l;
    int o = lo;
    for (int i = lo; i < hi; i++) {
        const line_t *a = &l[i];
        int dot = abs(a->x1 - a->x0) <= 8 && abs(a->y1 - a->y0) <= 8;
        int drop = 0;
        for (int j = 0; j < d->n && !drop; j++) {
            if (j == i) continue;
            const line_t *b = &l[j];
            int bdot = abs(b->x1 - b->x0) <= 8 && abs(b->y1 - b->y0) <= 8;
            if (dot) {
                if (bdot) { if (j < i && abs(b->x0 - a->x0) <= 8 && abs(b->y0 - a->y0) <= 8) drop = 1; continue; }   /* the same dot twice */
                if ((abs(b->x0 - a->x0) <= 60 && abs(b->y0 - a->y0) <= 60) ||
                    (abs(b->x1 - a->x0) <= 60 && abs(b->y1 - a->y0) <= 60)) drop = 1;                                 /* on a line's end */
            } else if (!bdot && j < i && b->z >= a->z) {
                if ((abs(b->x0 - a->x0) <= 8 && abs(b->y0 - a->y0) <= 8 && abs(b->x1 - a->x1) <= 8 && abs(b->y1 - a->y1) <= 8) ||
                    (abs(b->x0 - a->x1) <= 8 && abs(b->y0 - a->y1) <= 8 && abs(b->x1 - a->x0) <= 8 && abs(b->y1 - a->y0) <= 8)) drop = 1;   /* a double */
            }
        }
        if (!drop) { if (o != i) l[o] = l[i]; o++; }
        else l[i].x0 = l[i].x1 = l[i].y0 = l[i].y1 = (int16_t)0x7FFF;   /* gone: matches nothing any more */
    }
    return o;
}
static void dl_prune(dlist_t *d)
{
    if (d->n > 400) return;
    int np = d->np < d->n ? d->np : d->n;
    int n0 = d->n;
    int a = dl_prune_range(d, 0, np);
    /* the ordinary lines move down to follow the priority ones */
    int o = a;
    int b = dl_prune_range(d, np, n0);
    for (int i = np; i < b; i++) d->l[o++] = d->l[i];
    d->np = d->ns = a; d->n = o;
}

/* order: 0 shortest beam path only; +1 the flat lines first, the deep
   last; -1 the other way round. The chains are taken nearest first within
   a band */
static void dl_optimize(dlist_t *d, int order)
{
    static line_t src[MAXLINES];
    static int16_t cs_[MAXCH + 1];
    static uint8_t used[MAXCH];
    line_t *L = d->l + d->np;                /* the priority lines keep their place */
    int n = d->n - d->np; if (n < 3) return;
    memcpy(src, L, (size_t)n * sizeof(line_t));
    int nc = 0;
    for (int i = 0; i < n && nc < MAXCH; i++) {
        if (i == 0 || abs(src[i].x0 - src[i - 1].x1) > 40 || abs(src[i].y0 - src[i - 1].y1) > 40) cs_[nc++] = (int16_t)i;
    }
    if (nc >= MAXCH) return;                 /* too fragmented: keep the order */
    cs_[nc] = (int16_t)n;
    memset(used, 0, (size_t)nc);
    int cx = 0, cy = 0, o = 0;
    static uint8_t band[MAXCH];
    for (int c = 0; c < nc; c++) {
        int b = 0;
        for (int i = cs_[c]; i < cs_[c + 1]; i++) { int q = depth_band(&src[i]); if (q > b) b = q; }
        band[c] = (uint8_t)(order > 0 ? b : order < 0 ? 3 - b : 0);
    }
    int cur_band = 0;
    for (int k = 0; k < nc; k++) {
        int best = -1, rev = 0; long bd = 0x7FFFFFFF;
        for (;;) {                               /* the lowest band with chains left */
            int any = 0;
            for (int c = 0; c < nc; c++) if (!used[c] && band[c] == cur_band) { any = 1; break; }
            if (any || cur_band >= 3) break;
            cur_band++;
        }
        for (int c = 0; c < nc; c++) {
            if (used[c] || band[c] != cur_band) continue;
            const line_t *a = &src[cs_[c]], *b = &src[cs_[c + 1] - 1];
            long da = labs(a->x0 - cx) > labs(a->y0 - cy) ? labs(a->x0 - cx) : labs(a->y0 - cy);
            long db = labs(b->x1 - cx) > labs(b->y1 - cy) ? labs(b->x1 - cx) : labs(b->y1 - cy);
            if (da < bd) { bd = da; best = c; rev = 0; }
            if (db < bd) { bd = db; best = c; rev = 1; }
        }
        used[best] = 1;
        if (!rev) for (int i = cs_[best]; i < cs_[best + 1]; i++) L[o++] = src[i];
        else for (int i = cs_[best + 1] - 1; i >= cs_[best]; i--) {
            line_t l = src[i];
            L[o].x0 = l.x1; L[o].y0 = l.y1; L[o].x1 = l.x0; L[o].y1 = l.y0; L[o].z = l.z; o++;
        }
        cx = L[o - 1].x1; cy = L[o - 1].y1;
    }
}

void nz3d_optimize(turn_t *t)
{
    /* blue (0, 3): the edge with the other eye at its start; red (2, 5): at its end */
#ifdef NZ_ORDER_TEST
    if (getenv("ORDER0")) { for (int p = 0; p < PH_N; p++) dl_optimize(&t->ph[p], 0); return; }
#endif
    for (int p = 0; p < PH_N; p++) dl_prune(&t->ph[p]);
    for (int p = 0; p < PH_N; p++) dl_optimize(&t->ph[p], p % 3 == 0 ? 1 : p % 3 == 2 ? -1 : 0);
}
