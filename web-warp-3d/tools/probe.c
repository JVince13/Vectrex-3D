/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/* black-box probe: calls one system-ROM routine with chosen registers
   from a clean machine and prints what it returns (host only) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/vxm_vecx.h"
#include "../core/e6809.h"
void bad_op(unsigned a, unsigned b) { (void)a; (void)b; }
static void call(unsigned pc, unsigned a, unsigned b, unsigned x, unsigned y, unsigned u, unsigned dp, e6809_regs_t *o)
{
    e6809_regs_t r = { a, b, x, y, u, 0xCBE0, pc, dp, 0x50 };
    write8_bus(0xCBE0, 0xCB); write8_bus(0xCBE1, 0x00);       /* return to $CB00 */
    e6809_regs_set(&r);
    for (int i = 0; i < 200000; i++) { e6809_regs_get(o); if ((o->pc & 0xffff) == 0xCB00) break; { unsigned ic = e6809_sstep(vecx_ifr() & 0x80, 0); vecx_tick((long)ic); } }
}
int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); fread(rom, 1, 8192, f); fclose(f);
    memset(cart, 0, sizeof cart);
    vecx_reset();
    unsigned pc = strtoul(argv[2], 0, 16);
    const char *mode = argv[3];
    e6809_regs_t o;
    if (!strcmp(mode, "ab")) {               /* grid over A and B */
        int as = argc > 4 ? atoi(argv[4]) : 1, bs = argc > 5 ? atoi(argv[5]) : 1;
        for (int a = 0; a < 256; a += as) for (int b = 0; b < 256; b += bs) {
            call(pc, a, b, 0xC900, 0xC920, 0xC940, 0xC8, &o);
            printf("%02X %02X -> A=%02X B=%02X X=%04X cc=%02X C83B=%02X C83C=%02X C836=%02X C837=%02X\n", a, b, o.a & 0xff, o.b & 0xff, o.x & 0xffff, o.cc & 0xff,
                   read8_bus(0xC83B), read8_bus(0xC83C), read8_bus(0xC836), read8_bus(0xC837));
        }
    }
    if (!strcmp(mode, "sens")) {          /* which RAM bytes change the result? A fixed */
        unsigned a = strtoul(argv[4], 0, 16);
        for (unsigned addr = 0xC800; addr < 0xC880; addr++) {
            e6809_regs_t o1, o2;
            vecx_reset(); write8_bus(addr, 0x11); call(pc, a, 0, 0xC900, 0xC920, 0xC940, 0xC8, &o1);
            unsigned m1 = read8_bus(0xC83B) | read8_bus(0xC83C) << 8;
            vecx_reset(); write8_bus(addr, 0xA7); call(pc, a, 0, 0xC900, 0xC920, 0xC940, 0xC8, &o2);
            unsigned m2 = read8_bus(0xC83B) | read8_bus(0xC83C) << 8;
            if (((o1.a ^ o2.a) & 0xff) || ((o1.b ^ o2.b) & 0xff)) printf("%04X matters: A %02X/%02X B %02X/%02X\n", addr, o1.a & 0xff, o2.a & 0xff, o1.b & 0xff, o2.b & 0xff);
            (void)m1; (void)m2;
        }
    }
    if (!strcmp(mode, "set")) {           /* argv: A then addr=val ... */
        vecx_reset();
        unsigned a = strtoul(argv[4], 0, 16);
        for (int i = 5; i < argc; i++) { unsigned ad, v; sscanf(argv[i], "%x=%x", &ad, &v); write8_bus(ad, v); }
        call(pc, a, 0, 0xC900, 0xC920, 0xC940, 0xC8, &o);
        printf("A=%02X -> A=%02X B=%02X cc=%02X C83B=%02X C83C=%02X\n", a, o.a & 0xff, o.b & 0xff, o.cc & 0xff, read8_bus(0xC83B), read8_bus(0xC83C));
    }
    if (!strcmp(mode, "rot")) {          /* argv: cart.bin A B : rotate the list at $1A22 into $CB44 */
        FILE *c = fopen(argv[4], "rb"); fread(cart, 1, 8192, c); fclose(c);
        vecx_reset();
        unsigned a = strtoul(argv[5], 0, 16), b = strtoul(argv[6], 0, 16);
        call(pc, a, b, 0x1A22, 0xC920, 0xCB44, 0xD0, &o);
        printf("A=%02X B=%02X -> A=%02X B=%02X X=%04X U=%04X:", a, b, o.a & 0xff, o.b & 0xff, o.x & 0xffff, o.u & 0xffff);
        for (int i = 0; i < 24; i++) printf(" %02X", read8_bus(0xCB44 + i));
        printf("\n");
    }
    if (!strcmp(mode, "call")) {         /* A B X Y U DP [addr=hexbytes ...] [dump=ADDR:N] */
        vecx_reset();
        unsigned a = strtoul(argv[4], 0, 16), b = strtoul(argv[5], 0, 16), x = strtoul(argv[6], 0, 16);
        unsigned y = strtoul(argv[7], 0, 16), u = strtoul(argv[8], 0, 16), dp = strtoul(argv[9], 0, 16);
        unsigned dad = 0, dn = 0;
        for (int i = 10; i < argc; i++) {
            if (!strncmp(argv[i], "dump=", 5)) { sscanf(argv[i] + 5, "%x:%u", &dad, &dn); continue; }
            unsigned ad; char hex[256]; sscanf(argv[i], "%x=%255s", &ad, hex);
            for (int k = 0; hex[2 * k] && hex[2 * k + 1]; k++) { unsigned v; sscanf(hex + 2 * k, "%2x", &v); write8_bus(ad + k, v); }
        }
        call(pc, a, b, x, y, u, dp, &o);
        printf("-> A=%02X B=%02X X=%04X Y=%04X U=%04X cc=%02X |", o.a & 0xff, o.b & 0xff, o.x & 0xffff, o.y & 0xffff, o.u & 0xffff, o.cc & 0xff);
        for (unsigned k = 0; k < dn; k++) printf(" %02X", read8_bus(dad + k));
        printf("\n");
    }
    return 0;
}
