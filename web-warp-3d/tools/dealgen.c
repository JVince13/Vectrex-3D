/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
/* Deals the trophy room's colours in advance (Web Warp (in 3D)): for many random
   seeds, the 20 colours are placed so that touching trophies have distant
   hues and each colour of the disc gets a load fitting its time; the best
   rooms are written as core/trophy_deals.h. Needs the cartridge (for the
   places of the 20 trophies): dealgen webwarp.bin bios.bin > trophy_deals.h */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../core/ww3d.h"
float ww3d_dealgen_one(uint32_t seed, uint8_t out[20], int *pen);
static uint8_t rom[32768], bios[8192];
static void psg(unsigned r, unsigned v) { (void)r; (void)v; }
int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"); unsigned rl = (unsigned)fread(rom, 1, sizeof rom, f); fclose(f);
    f = fopen(argv[2], "rb"); if (fread(bios, 1, 8192, f) != 8192) return 1; fclose(f);
    ww3d_init(rom, rl, bios, psg);
    int want = argc > 3 ? atoi(argv[3]) : 128, got = 0; float lim = argc > 4 ? (float)atof(argv[4]) : 2.26f;
    printf("/* %d trophy rooms dealt in advance by tools/dealgen.c: neighbours\n   with distant hues, load per colour of the disc at most %.2f lines\n   per degree. Indices into TROPHY_COLS, one per place of the room. */\n", want, lim);
    printf("static const uint8_t ROOMS[%d][20] = {\n", want);
    static uint8_t seen[1024][20];
    for (uint32_t seed = 1; got < want && seed < 100000; seed++) {
        uint8_t r[20]; int pen; float l = ww3d_dealgen_one(seed * 2654435761u, r, &pen);
        if (pen || l > lim) continue;
        int dup = 0; for (int k = 0; k < got && !dup; k++) dup = !memcmp(seen[k], r, 20);
        if (dup) continue;                       /* every room different */
        memcpy(seen[got], r, 20);
        printf("    {"); for (int i = 0; i < 20; i++) printf("%s%2d", i ? "," : " ", r[i]); printf(" },  /* %.3f */\n", l);
        got++;
    }
    printf("};\n"); fprintf(stderr, "\n");
    return got == want ? 0 : 1;
}
