/* STEVEDORE (COLOR) - derived from vecx (Valavan Manohararajah, GPLv3).
 * Modifications Copyright (C) 2026 Jerome V. (J.Vince); GNU GPL version 3 or later. */
#ifndef __VECX_H
#define __VECX_H

enum {
	VECTREX_MHZ		= 1500000, /* speed of the vectrex being emulated */
	VECTREX_COLORS  = 128,     /* number of possible colors ... grayscale */

	ALG_MAX_X		= 33000,
	ALG_MAX_Y		= 41000
};

typedef struct vector_type {
	long x0, y0; /* start coordinate */
	long x1, y1; /* end coordinate */

	/* color [0, VECTREX_COLORS - 1], if color = VECTREX_COLORS, then this is
	 * an invalid entry and must be ignored.
	 */
	unsigned char color;
} vector_t;

extern unsigned char rom[8192];
extern unsigned char cart[32768];
extern const unsigned char *cart_big; extern unsigned long cart_big_len;
extern void (*cart_read_hook)(unsigned long off);
extern void (*zero_hook)(void);
extern void (*ramp_hook)(long,long,long,long,unsigned char);
unsigned long cart_bank_off(void);

extern unsigned snd_regs[16];
extern unsigned alg_jch0;
extern unsigned alg_jch1;
extern unsigned alg_jch2;
extern unsigned alg_jch3;

extern long vector_draw_cnt;
extern long vector_erse_cnt;
extern vector_t *vectors_draw;
extern vector_t *vectors_erse;

void vecx_reset (void);
extern unsigned imager_out, imager_idx; extern int imager_present;
extern unsigned long long cyc_total;
extern void (*vec_hook)(long,long,long,long,unsigned char);
extern void (*cycle_hook)(void);
extern void (*psg_hook)(unsigned reg, unsigned val);
extern void (*frame_hook)(void);
void vecx_ca1(int level);
unsigned vecx_psg7(void);
unsigned char vecx_ram_read(unsigned addr);
#include <stddef.h>
size_t vecx_state_size(void);
void vecx_state_save(unsigned char *b);
void vecx_state_load(const unsigned char *b);
unsigned char *vecx_ram(void);
const char *vecx_state_name(size_t off);
extern unsigned snd_regs[16];
unsigned char read8_bus(unsigned address);
void write8_bus(unsigned address, unsigned char data);
void vecx_emu (long cycles);
void vecx_tick (long n);
unsigned vecx_ifr(void);

#endif
