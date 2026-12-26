/* STEVEDORE (COLOR) - derived from vecx (Valavan Manohararajah, GPLv3).
 * Modifications Copyright (C) 2026 Jerome V. (J.Vince); GNU GPL version 3 or later. */
#include <string.h>
#include <stdio.h>
#include "e6809.h"
#include "vxm_vecx.h"
/* Derived from vecx by Valavan Manohararajah (GPLv3). Modified 2026: imager port
   (PSG reg 14 output, CA1 index), per-vector hook, no SDL. */
void (*psg_hook)(unsigned reg, unsigned val) = 0;
void (*frame_hook)(void) = 0;
static void e8910_write(int r,int v){ if (psg_hook) psg_hook((unsigned)r,(unsigned)v); }
static void osint_render(void){ if (frame_hook) frame_hook(); }

#define einline static inline

unsigned char rom[8192];
unsigned char cart[32768];
/* bank-switched cartridges (STEVEDORE (COLOR)): the whole image, the bank
   chosen by VIA port B bit 6 (PB6 out low = bank 0, PB6 input or high =
   bank 1 at +32K), as the standard two-bank cartridges do */
const unsigned char *cart_big = 0;
unsigned long cart_big_len = 0;
void (*cart_read_hook)(unsigned long off) = 0;
void (*zero_hook)(void) = 0;
static unsigned via_orb, via_ddrb;
unsigned long cart_bank_off(void)
{
	int pb6 = (via_ddrb & 0x40) ? ((via_orb & 0x40) ? 1 : 0) : 1;
	return (cart_big_len > 0x8000UL && pb6) ? 0x8000UL : 0UL;
}
static unsigned char ram[1024];

/* the sound chip registers */

unsigned snd_regs[16];
static unsigned snd_select;

/* the via 6522 registers */

static unsigned via_ora;
static unsigned via_ddra;
static unsigned via_t1on;  /* is timer 1 on? */
static unsigned via_t1int; /* are timer 1 interrupts allowed? */
static unsigned via_t1c;
static unsigned via_t1ll;
static unsigned via_t1lh;
static unsigned via_t1pb7; /* timer 1 controlled version of pb7 */
static unsigned via_t2on;  /* is timer 2 on? */
static unsigned via_t2int; /* are timer 2 interrupts allowed? */
static unsigned via_t2c;
static unsigned via_t2ll;
static unsigned via_sr;
static unsigned via_srb;   /* number of bits shifted so far */
static unsigned via_src;   /* shift counter */
static unsigned via_srclk;
static unsigned via_acr;
static unsigned via_pcr;
static unsigned via_ifr;
static unsigned via_ier;
static unsigned via_ca2;
static unsigned via_cb2h;  /* basic handshake version of cb2 */
static unsigned via_cb2s;  /* version of cb2 controlled by the shift register */

/* analog devices */

static unsigned alg_rsh;  /* zero ref sample and hold */
static unsigned alg_xsh;  /* x sample and hold */
static unsigned alg_ysh;  /* y sample and hold */
static unsigned alg_zsh;  /* z sample and hold */
unsigned alg_jch0;		  /* joystick direction channel 0 */
unsigned alg_jch1;		  /* joystick direction channel 1 */
unsigned alg_jch2;		  /* joystick direction channel 2 */
unsigned alg_jch3;		  /* joystick direction channel 3 */
static unsigned alg_jsh;  /* joystick sample and hold */

static unsigned alg_compare;

static long alg_dx;     /* delta x */
static long alg_dy;     /* delta y */
static long alg_curr_x; /* current x position */
static long alg_curr_y; /* current y position */

enum {
	VECTREX_PDECAY	= 30,      /* phosphor decay rate */

	/* number of 6809 cycles before a frame redraw */

	FCYCLES_INIT    = VECTREX_MHZ / VECTREX_PDECAY,

	/* max number of possible vectors that maybe on the screen at one time.
	 * one only needs VECTREX_MHZ / VECTREX_PDECAY but we need to also store
	 * deleted vectors in a single table
	 */

	VECTOR_CNT		= VECTREX_MHZ / VECTREX_PDECAY,

	VECTOR_HASH     = 65521
};

static unsigned alg_vectoring; /* are we drawing a vector right now? */
static long alg_vector_x0;
static long alg_vector_y0;
static long alg_vector_x1;
static long alg_vector_y1;
static long alg_vector_dx;
static long alg_vector_dy;
static unsigned char alg_vector_color;

long vector_draw_cnt;
long vector_erse_cnt;
static vector_t vectors_set[2 * VECTOR_CNT];
vector_t *vectors_draw;
vector_t *vectors_erse;

static long vector_hash[VECTOR_HASH];

static long fcycles;
unsigned imager_out = 0xff;     /* last value written to PSG reg 14 */
unsigned imager_idx = 0;        /* index sensor active (button4 port2 pressed) */
int imager_present = 0;
unsigned long long cyc_total = 0;
static int ca1_pending=0;
void (*vec_hook)(long,long,long,long,unsigned char) = 0;
/* STEVEDORE (COLOR): the whole ramp of every vector that was lit at some
   point of it. The game lights the beam right after starting the ramp; on
   the console the line is whole, but here the shift register's first bits
   come a few cycles late and only the end of a short line was lit */
void (*ramp_hook)(long,long,long,long,unsigned char) = 0;
static long ramp_x0, ramp_y0, ramp_dx, ramp_dy; static int ramp_on, ramp_lit; static unsigned char ramp_z;
void (*cycle_hook)(void) = 0;
unsigned vecx_psg7(void){ return snd_regs[7]; }
void vecx_ca1(int level){
	static int last=1;
	/* PCR bit0: 0 = negative edge, 1 = positive edge */
	if (level != last) {
		if (((via_pcr & 1) && level) || (!(via_pcr & 1) && !level)) { via_ifr |= 0x02; ca1_pending=1; }
		last = level;
	}
}
unsigned vecx_ifr(void){return via_ifr;}
unsigned char vecx_ram_read(unsigned a){ return ram[a & 0x3ff]; }
void vecx_ram_write(unsigned a, unsigned char v){ ram[a & 0x3ff] = v; }
unsigned vecx_ier(void){return via_ier;}


/* update the snd chips internal registers when via_ora/via_orb changes */

einline void snd_update (void)
{
	switch (via_orb & 0x18) {
	case 0x00:
		/* the sound chip is disabled */
		break;
	case 0x08:
		/* the sound chip is sending data */
		break;
	case 0x10:
		/* the sound chip is recieving data */

		if (snd_select != 14) {
			snd_regs[snd_select] = via_ora;
			e8910_write(snd_select, via_ora);
		} else {
			imager_out = via_ora;
		}

		break;
	case 0x18:
		/* the sound chip is latching an address */

		if ((via_ora & 0xf0) == 0x00) {
			snd_select = via_ora & 0x0f;
		}

		break;
	}
}

/* update the various analog values when orb is written. */

einline void alg_update (void)
{
	switch (via_orb & 0x06) {
	case 0x00:
		alg_jsh = alg_jch0;

		if ((via_orb & 0x01) == 0x00) {
			/* demultiplexor is on */
			alg_ysh = alg_xsh;
		}

		break;
	case 0x02:
		alg_jsh = alg_jch1;

		if ((via_orb & 0x01) == 0x00) {
			/* demultiplexor is on */
			alg_rsh = alg_xsh;
		}

		break;
	case 0x04:
		alg_jsh = alg_jch2;

		if ((via_orb & 0x01) == 0x00) {
			/* demultiplexor is on */

			if (alg_xsh > 0x80) {
				alg_zsh = alg_xsh - 0x80;
			} else {
				alg_zsh = 0;
			}
		}

		break;
	case 0x06:
		/* sound output line */
		alg_jsh = alg_jch3;
		break;
	}

	/* compare the current joystick direction with a reference */

	if (alg_jsh > alg_xsh) {
		alg_compare = 0x20;
	} else {
		alg_compare = 0;
	}

	/* compute the new "deltas" */

	alg_dx = (long) alg_xsh - (long) alg_rsh;
	alg_dy = (long) alg_rsh - (long) alg_ysh;
}

/* update IRQ and bit-7 of the ifr register after making an adjustment to
 * ifr.
 */

einline void int_update (void)
{
	if ((via_ifr & 0x7f) & (via_ier & 0x7f)) {
		via_ifr |= 0x80;
	} else {
		via_ifr &= 0x7f;
	}
}

unsigned char read8 (unsigned address)
{
	unsigned char data;

	if ((address & 0xe000) == 0xe000) {
		/* rom */

		data = rom[address & 0x1fff];
	} else if ((address & 0xe000) == 0xc000) {
		if (address & 0x800) {
			/* ram */

			data = ram[address & 0x3ff];
		} else if (address & 0x1000) {
			/* io */

			switch (address & 0xf) {
			case 0x0:
				/* compare signal is an input so the value does not come from
				 * via_orb.
				 */

				if (via_acr & 0x80) {
					/* timer 1 has control of bit 7 */

					data = (unsigned char) ((via_orb & 0x5f) | via_t1pb7 | alg_compare);
				} else {
					/* bit 7 is being driven by via_orb */

					data = (unsigned char) ((via_orb & 0xdf) | alg_compare);
				}

				break;
			case 0x1:
				/* register 1 also performs handshakes if necessary */

				if ((via_pcr & 0x0e) == 0x08) {
					/* if ca2 is in pulse mode or handshake mode, then it
					 * goes low whenever ira is read.
					 */

					via_ca2 = 0;
				}

				/* fall through */

			case 0xf:
				if ((via_orb & 0x18) == 0x08) {
					/* the snd chip is driving port a */

					data = (unsigned char) snd_regs[snd_select];
					if (snd_select == 14) data = (unsigned char)((snd_regs[14] & 0x7f) | ((imager_present && imager_idx) ? 0 : (snd_regs[14] & 0x80)));
				} else {
					data = (unsigned char) via_ora;
				}

				break;
			case 0x2:
				data = (unsigned char) via_ddrb;
				break;
			case 0x3:
				data = (unsigned char) via_ddra;
				break;
			case 0x4:
				/* T1 low order counter */

				data = (unsigned char) via_t1c;
				via_ifr &= 0xbf; /* remove timer 1 interrupt flag */

				via_t1on = 0; /* timer 1 is stopped */
				via_t1int = 0;
				via_t1pb7 = 0x80;

				int_update ();

				break;
			case 0x5:
				/* T1 high order counter */

				data = (unsigned char) (via_t1c >> 8);

				break;
			case 0x6:
				/* T1 low order latch */

				data = (unsigned char) via_t1ll;
				break;
			case 0x7:
				/* T1 high order latch */

				data = (unsigned char) via_t1lh;
				break;
			case 0x8:
				/* T2 low order counter */

				data = (unsigned char) via_t2c;
				via_ifr &= 0xdf; /* remove timer 2 interrupt flag */

				via_t2on = 0; /* timer 2 is stopped */
				via_t2int = 0;

				int_update ();

				break;
			case 0x9:
				/* T2 high order counter */

				data = (unsigned char) (via_t2c >> 8);
				break;
			case 0xa:
				data = (unsigned char) via_sr;
				via_ifr &= 0xfb; /* remove shift register interrupt flag */
				via_srb = 0;
				via_srclk = 1;

				int_update ();

				break;
			case 0xb:
				data = (unsigned char) via_acr;
				break;
			case 0xc:
				data = (unsigned char) via_pcr;
				break;
			case 0xd:
				/* interrupt flag register */

				data = (unsigned char) via_ifr;
				break;
			case 0xe:
				/* interrupt enable register */

				data = (unsigned char) (via_ier | 0x80);
				break;
			}
		}
	} else if (address < 0x8000) {
		/* cartridge */

		if (cart_big) {
			unsigned long off = cart_bank_off() + address;
			data = off < cart_big_len ? cart_big[off] : 0xff;
			if (cart_read_hook) cart_read_hook(off);
		} else
		data = cart[address];
	} else {
		data = 0xff;
	}

	return data;
}

void write8 (unsigned address, unsigned char data)
{
	if ((address & 0xe000) == 0xe000) {
		/* rom */
	} else if ((address & 0xe000) == 0xc000) {
		/* it is possible for both ram and io to be written at the same! */

		if (address & 0x800) {
			ram[address & 0x3ff] = data;
		}

		if (address & 0x1000) {
			switch (address & 0xf) {
			case 0x0:
				via_orb = data;

				snd_update ();

				alg_update ();

				if ((via_pcr & 0xe0) == 0x80) {
					/* if cb2 is in pulse mode or handshake mode, then it
					 * goes low whenever orb is written.
					 */

					via_cb2h = 0;
				}

				break;
			case 0x1:
				/* register 1 also performs handshakes if necessary */

				if ((via_pcr & 0x0e) == 0x08) {
					/* if ca2 is in pulse mode or handshake mode, then it
					 * goes low whenever ora is written.
					 */

					via_ca2 = 0;
				}

				/* fall through */

			case 0xf:
				via_ora = data;

				snd_update ();

				/* output of port a feeds directly into the dac which then
				 * feeds the x axis sample and hold.
				 */

				alg_xsh = data ^ 0x80;

				alg_update ();

				break;
			case 0x2:
				via_ddrb = data;
				break;
			case 0x3:
				via_ddra = data;
				break;
			case 0x4:
				/* T1 low order counter */

				via_t1ll = data;

				break;
			case 0x5:
				/* T1 high order counter */

				via_t1lh = data;
				via_t1c = (via_t1lh << 8) | via_t1ll;
				via_ifr &= 0xbf; /* remove timer 1 interrupt flag */

				via_t1on = 1; /* timer 1 starts running */
				via_t1int = 1;
				via_t1pb7 = 0;

				int_update ();

				break;
			case 0x6:
				/* T1 low order latch */

				via_t1ll = data;
				break;
			case 0x7:
				/* T1 high order latch */

				via_t1lh = data;
				break;
			case 0x8:
				/* T2 low order latch */

				via_t2ll = data;
				break;
			case 0x9:
				/* T2 high order latch/counter */

				via_t2c = (data << 8) | via_t2ll;
				via_ifr &= 0xdf;

				via_t2on = 1; /* timer 2 starts running */
				via_t2int = 1;

				int_update ();

				break;
			case 0xa:
				via_sr = data;
				via_ifr &= 0xfb; /* remove shift register interrupt flag */
				via_srb = 0;
				via_srclk = 1;

				int_update ();

				break;
			case 0xb:
				via_acr = data;
				break;
			case 0xc:
				via_pcr = data;
				if ((data & 0x0e) == 0x0c && zero_hook) zero_hook();   /* CA2 low: the integrators zeroed */


				if ((via_pcr & 0x0e) == 0x0c) {
					/* ca2 is outputting low */

					via_ca2 = 0;
				} else {
					/* ca2 is disabled or in pulse mode or is
					 * outputting high.
					 */

					via_ca2 = 1;
				}

				if ((via_pcr & 0xe0) == 0xc0) {
					/* cb2 is outputting low */

					via_cb2h = 0;
				} else {
					/* cb2 is disabled or is in pulse mode or is
					 * outputting high.
					 */

					via_cb2h = 1;
				}

				break;
			case 0xd:
				/* interrupt flag register */

				via_ifr &= ~(data & 0x7f);
				int_update ();

				break;
			case 0xe:
				/* interrupt enable register */

				if (data & 0x80) {
					via_ier |= data & 0x7f;
				} else {
					via_ier &= ~(data & 0x7f);
				}

				int_update ();

				break;
			}
		}
	} else if (address < 0x8000) {
		/* cartridge */
	}
}

void vecx_reset (void)
{
	unsigned r;

	/* ram */

	for (r = 0; r < 1024; r++) {
		ram[r] = r & 0xff;
	}

	for (r = 0; r < 16; r++) {
		snd_regs[r] = 0;
		e8910_write(r, 0);
	}

	/* input buttons */

	snd_regs[14] = 0xff;
	e8910_write(14, 0xff);

	snd_select = 0;

	via_ora = 0;
	via_orb = 0;
	via_ddra = 0;
	via_ddrb = 0;
	via_t1on = 0;
	via_t1int = 0;
	via_t1c = 0;
	via_t1ll = 0;
	via_t1lh = 0;
	via_t1pb7 = 0x80;
	via_t2on = 0;
	via_t2int = 0;
	via_t2c = 0;
	via_t2ll = 0;
	via_sr = 0;
	via_srb = 8;
	via_src = 0;
	via_srclk = 0;
	via_acr = 0;
	via_pcr = 0;
	via_ifr = 0;
	via_ier = 0;
	via_ca2 = 1;
	via_cb2h = 1;
	via_cb2s = 0;

	alg_rsh = 128;
	alg_xsh = 128;
	alg_ysh = 128;
	alg_zsh = 0;
	alg_jch0 = 128;
	alg_jch1 = 128;
	alg_jch2 = 128;
	alg_jch3 = 128;
	alg_jsh = 128;

	alg_compare = 0; /* check this */

	alg_dx = 0;
	alg_dy = 0;
	alg_curr_x = ALG_MAX_X / 2;
	alg_curr_y = ALG_MAX_Y / 2;

	alg_vectoring = 0;

	vector_draw_cnt = 0;
	vector_erse_cnt = 0;
	vectors_draw = vectors_set;
	vectors_erse = vectors_set + VECTOR_CNT;

	fcycles = FCYCLES_INIT;

	e6809_read8 = read8;
	e6809_write8 = write8;

	e6809_reset ();
}

/* perform a single cycle worth of via emulation.
 * via_sstep0 is the first postion of the emulation.
 */

einline void via_sstep0 (void)
{
	unsigned t2shift;

	if (via_t1on) {
		via_t1c--;

		if ((via_t1c & 0xffff) == 0xffff) {
			/* counter just rolled over */

			if (via_acr & 0x40) {
				/* continuous interrupt mode */

				via_ifr |= 0x40;
				int_update ();
				via_t1pb7 = 0x80 - via_t1pb7;

				/* reload counter */

				via_t1c = (via_t1lh << 8) | via_t1ll;
			} else {
				/* one shot mode */

				if (via_t1int) {
					via_ifr |= 0x40;
					int_update ();
					via_t1pb7 = 0x80;
					via_t1int = 0;
				}
			}
		}
	}

	if (via_t2on && (via_acr & 0x20) == 0x00) {
		via_t2c--;

		if ((via_t2c & 0xffff) == 0xffff) {
			/* one shot mode */

			if (via_t2int) {
				via_ifr |= 0x20;
				int_update ();
				via_t2int = 0;
			}
		}
	}

	/* shift counter */

	via_src--;

	if ((via_src & 0xff) == 0xff) {
		via_src = via_t2ll;

		if (via_srclk) {
			t2shift = 1;
			via_srclk = 0;
		} else {
			t2shift = 0;
			via_srclk = 1;
		}
	} else {
		t2shift = 0;
	}

	if (via_srb < 8) {
		switch (via_acr & 0x1c) {
		case 0x00:
			/* disabled */
			break;
		case 0x04:
			/* shift in under control of t2 */

			if (t2shift) {
				/* shifting in 0s since cb2 is always an output */

				via_sr <<= 1;
				via_srb++;
			}

			break;
		case 0x08:
			/* shift in under system clk control */

			via_sr <<= 1;
			via_srb++;

			break;
		case 0x0c:
			/* shift in under cb1 control */
			break;
		case 0x10:
			/* shift out under t2 control (free run) */

			if (t2shift) {
				via_cb2s = (via_sr >> 7) & 1;

				via_sr <<= 1;
				via_sr |= via_cb2s;
			}

			break;
		case 0x14:
			/* shift out under t2 control */

			if (t2shift) {
				via_cb2s = (via_sr >> 7) & 1;

				via_sr <<= 1;
				via_sr |= via_cb2s;
				via_srb++;
			}

			break;
		case 0x18:
			/* shift out under system clock control */

			via_cb2s = (via_sr >> 7) & 1;

			via_sr <<= 1;
			via_sr |= via_cb2s;
			via_srb++;

			break;
		case 0x1c:
			/* shift out under cb1 control */
			break;
		}

		if (via_srb == 8) {
			via_ifr |= 0x04;
			int_update ();
		}
	}
}

/* perform the second part of the via emulation */

einline void via_sstep1 (void)
{
	if ((via_pcr & 0x0e) == 0x0a) {
		/* if ca2 is in pulse mode, then make sure
		 * it gets restored to '1' after the pulse.
		 */

		via_ca2 = 1;
	}

	if ((via_pcr & 0xe0) == 0xa0) {
		/* if cb2 is in pulse mode, then make sure
		 * it gets restored to '1' after the pulse.
		 */

		via_cb2h = 1;
	}
}

einline void alg_addline (long x0, long y0, long x1, long y1, unsigned char color)
{
	if (vec_hook) vec_hook(x0,y0,x1,y1,color);
	unsigned long key;
	long index;

	key = (unsigned long) x0;
	key = key * 31 + (unsigned long) y0;
	key = key * 31 + (unsigned long) x1;
	key = key * 31 + (unsigned long) y1;
	key %= VECTOR_HASH;

	/* first check if the line to be drawn is in the current draw list.
	 * if it is, then it is not added again.
	 */

	index = vector_hash[key];

	if (index >= 0 && index < vector_draw_cnt &&
		x0 == vectors_draw[index].x0 &&
		y0 == vectors_draw[index].y0 &&
		x1 == vectors_draw[index].x1 &&
		y1 == vectors_draw[index].y1) {
		vectors_draw[index].color = color;
	} else {
		/* missed on the draw list, now check if the line to be drawn is in
		 * the erase list ... if it is, "invalidate" it on the erase list.
		 */

		if (index >= 0 && index < vector_erse_cnt &&
			x0 == vectors_erse[index].x0 &&
			y0 == vectors_erse[index].y0 &&
			x1 == vectors_erse[index].x1 &&
			y1 == vectors_erse[index].y1) {
			vectors_erse[index].color = VECTREX_COLORS;
		}

		vectors_draw[vector_draw_cnt].x0 = x0;
		vectors_draw[vector_draw_cnt].y0 = y0;
		vectors_draw[vector_draw_cnt].x1 = x1;
		vectors_draw[vector_draw_cnt].y1 = y1;
		vectors_draw[vector_draw_cnt].color = color;
		vector_hash[key] = vector_draw_cnt;
		vector_draw_cnt++;
	}
}

/* perform a single cycle worth of analog emulation */

einline void alg_sstep (void)
{
	long sig_dx, sig_dy;
	unsigned sig_ramp;
	unsigned sig_blank;

	if ((via_acr & 0x10) == 0x10) {
		sig_blank = via_cb2s;
	} else {
		sig_blank = via_cb2h;
	}

	if (via_ca2 == 0) {
		/* need to force the current point to the 'orgin' so just
		 * calculate distance to origin and use that as dx,dy.
		 */

		sig_dx = ALG_MAX_X / 2 - alg_curr_x;
		sig_dy = ALG_MAX_Y / 2 - alg_curr_y;
	} else {
		if (via_acr & 0x80) {
			sig_ramp = via_t1pb7;
		} else {
			sig_ramp = via_orb & 0x80;
		}

		if (sig_ramp == 0) {
			sig_dx = alg_dx;
			sig_dy = alg_dy;
		} else {
			sig_dx = 0;
			sig_dy = 0;
		}
	}

	if (alg_vectoring == 0) {
		if (sig_blank == 1 &&
			alg_curr_x >= 0 && alg_curr_x < ALG_MAX_X &&
			alg_curr_y >= 0 && alg_curr_y < ALG_MAX_Y) {

			/* start a new vector */

			alg_vectoring = 1;
			alg_vector_x0 = alg_curr_x;
			alg_vector_y0 = alg_curr_y;
			alg_vector_x1 = alg_curr_x;
			alg_vector_y1 = alg_curr_y;
			alg_vector_dx = sig_dx;
			alg_vector_dy = sig_dy;
			alg_vector_color = (unsigned char) alg_zsh;
		}
	} else {
		/* already drawing a vector ... check if we need to turn it off */

		if (sig_blank == 0) {
			/* blank just went on, vectoring turns off, and we've got a
			 * new line.
			 */

			alg_vectoring = 0;

			alg_addline (alg_vector_x0, alg_vector_y0,
						 alg_vector_x1, alg_vector_y1,
						 alg_vector_color);
		} else if (sig_dx != alg_vector_dx ||
				   sig_dy != alg_vector_dy ||
				   (unsigned char) alg_zsh != alg_vector_color) {

			/* the parameters of the vectoring processing has changed.
			 * so end the current line.
			 */

			alg_addline (alg_vector_x0, alg_vector_y0,
						 alg_vector_x1, alg_vector_y1,
						 alg_vector_color);

			/* we continue vectoring with a new set of parameters if the
			 * current point is not out of limits.
			 */

			if (alg_curr_x >= 0 && alg_curr_x < ALG_MAX_X &&
				alg_curr_y >= 0 && alg_curr_y < ALG_MAX_Y) {
				alg_vector_x0 = alg_curr_x;
				alg_vector_y0 = alg_curr_y;
				alg_vector_x1 = alg_curr_x;
				alg_vector_y1 = alg_curr_y;
				alg_vector_dx = sig_dx;
				alg_vector_dy = sig_dy;
				alg_vector_color = (unsigned char) alg_zsh;
			} else {
				alg_vectoring = 0;
			}
		}
	}

	if (ramp_hook) {
		int on = via_ca2 != 0 && (sig_dx != 0 || sig_dy != 0);
		if (ramp_on && (!on || sig_dx != ramp_dx || sig_dy != ramp_dy)) {
			if (ramp_lit) ramp_hook(ramp_x0, ramp_y0, alg_curr_x, alg_curr_y, ramp_z);
			ramp_on = 0;
		}
		if (on && !ramp_on) { ramp_on = 1; ramp_lit = 0; ramp_z = 0; ramp_x0 = alg_curr_x; ramp_y0 = alg_curr_y; ramp_dx = sig_dx; ramp_dy = sig_dy; }
		if (ramp_on && sig_blank == 1 && alg_zsh) { ramp_lit = 1; if ((unsigned char) alg_zsh > ramp_z) ramp_z = (unsigned char) alg_zsh; }
	}

	alg_curr_x += sig_dx;
	alg_curr_y += sig_dy;

	if (alg_vectoring == 1 &&
		alg_curr_x >= 0 && alg_curr_x < ALG_MAX_X &&
		alg_curr_y >= 0 && alg_curr_y < ALG_MAX_Y) {

		/* we're vectoring ... current point is still within limits so
		 * extend the current vector.
		 */

		alg_vector_x1 = alg_curr_x;
		alg_vector_y1 = alg_curr_y;
	}
}

/* advances the VIA and the analog part by n cycles, the CPU standing
   still (used by routines replaced in C, which drive the VIA themselves) */
void vecx_tick (long n)
{
	while (n-- > 0) {
		cyc_total++;
		if (cycle_hook) cycle_hook();
		if (ca1_pending) { ca1_pending=0; int_update(); }
		via_sstep0 ();
		alg_sstep ();
		via_sstep1 ();
		if (--fcycles < 0) {
			vector_t *tmp;
			fcycles += FCYCLES_INIT;
			osint_render ();
			vector_erse_cnt = vector_draw_cnt;
			vector_draw_cnt = 0;
			tmp = vectors_erse;
			vectors_erse = vectors_draw;
			vectors_draw = tmp;
		}
	}
}

volatile int vecx_stop = 0;     /* set from a hook: the console stops at once (a solved level is held) */
void vecx_emu (long cycles)
{
	while (cycles > 0 && !vecx_stop) {
		unsigned icycles = e6809_sstep (via_ifr & 0x80, 0);
		vecx_tick ((long) icycles);
		cycles -= (long) icycles;
	}
}

/* whole-machine snapshot (CPU registers excepted): used by the BIOS
   replacement's self-check, which runs a routine both ways from the same state */
size_t vecx_state_size(void) { return 0 + sizeof ram + sizeof snd_regs + sizeof snd_select + sizeof via_ora + sizeof via_orb + sizeof via_ddra + sizeof via_ddrb + sizeof via_t1on + sizeof via_t1int + sizeof via_t1c + sizeof via_t1ll + sizeof via_t1lh + sizeof via_t1pb7 + sizeof via_t2on + sizeof via_t2int + sizeof via_t2c + sizeof via_t2ll + sizeof via_sr + sizeof via_srb + sizeof via_src + sizeof via_srclk + sizeof via_acr + sizeof via_pcr + sizeof via_ifr + sizeof via_ier + sizeof via_ca2 + sizeof via_cb2h + sizeof via_cb2s + sizeof alg_rsh + sizeof alg_xsh + sizeof alg_ysh + sizeof alg_zsh + sizeof alg_jsh + sizeof alg_compare + sizeof alg_dx + sizeof alg_dy + sizeof alg_curr_x + sizeof alg_curr_y + sizeof alg_vectoring + sizeof alg_vector_x0 + sizeof alg_vector_y0 + sizeof alg_vector_x1 + sizeof alg_vector_y1 + sizeof alg_vector_dx + sizeof alg_vector_dy + sizeof alg_vector_color + sizeof fcycles + sizeof cyc_total; }
void vecx_state_save(unsigned char *b)
{
    memcpy(b, &ram, sizeof ram); b += sizeof ram;
    memcpy(b, &snd_regs, sizeof snd_regs); b += sizeof snd_regs;
    memcpy(b, &snd_select, sizeof snd_select); b += sizeof snd_select;
    memcpy(b, &via_ora, sizeof via_ora); b += sizeof via_ora;
    memcpy(b, &via_orb, sizeof via_orb); b += sizeof via_orb;
    memcpy(b, &via_ddra, sizeof via_ddra); b += sizeof via_ddra;
    memcpy(b, &via_ddrb, sizeof via_ddrb); b += sizeof via_ddrb;
    memcpy(b, &via_t1on, sizeof via_t1on); b += sizeof via_t1on;
    memcpy(b, &via_t1int, sizeof via_t1int); b += sizeof via_t1int;
    memcpy(b, &via_t1c, sizeof via_t1c); b += sizeof via_t1c;
    memcpy(b, &via_t1ll, sizeof via_t1ll); b += sizeof via_t1ll;
    memcpy(b, &via_t1lh, sizeof via_t1lh); b += sizeof via_t1lh;
    memcpy(b, &via_t1pb7, sizeof via_t1pb7); b += sizeof via_t1pb7;
    memcpy(b, &via_t2on, sizeof via_t2on); b += sizeof via_t2on;
    memcpy(b, &via_t2int, sizeof via_t2int); b += sizeof via_t2int;
    memcpy(b, &via_t2c, sizeof via_t2c); b += sizeof via_t2c;
    memcpy(b, &via_t2ll, sizeof via_t2ll); b += sizeof via_t2ll;
    memcpy(b, &via_sr, sizeof via_sr); b += sizeof via_sr;
    memcpy(b, &via_srb, sizeof via_srb); b += sizeof via_srb;
    memcpy(b, &via_src, sizeof via_src); b += sizeof via_src;
    memcpy(b, &via_srclk, sizeof via_srclk); b += sizeof via_srclk;
    memcpy(b, &via_acr, sizeof via_acr); b += sizeof via_acr;
    memcpy(b, &via_pcr, sizeof via_pcr); b += sizeof via_pcr;
    memcpy(b, &via_ifr, sizeof via_ifr); b += sizeof via_ifr;
    memcpy(b, &via_ier, sizeof via_ier); b += sizeof via_ier;
    memcpy(b, &via_ca2, sizeof via_ca2); b += sizeof via_ca2;
    memcpy(b, &via_cb2h, sizeof via_cb2h); b += sizeof via_cb2h;
    memcpy(b, &via_cb2s, sizeof via_cb2s); b += sizeof via_cb2s;
    memcpy(b, &alg_rsh, sizeof alg_rsh); b += sizeof alg_rsh;
    memcpy(b, &alg_xsh, sizeof alg_xsh); b += sizeof alg_xsh;
    memcpy(b, &alg_ysh, sizeof alg_ysh); b += sizeof alg_ysh;
    memcpy(b, &alg_zsh, sizeof alg_zsh); b += sizeof alg_zsh;
    memcpy(b, &alg_jsh, sizeof alg_jsh); b += sizeof alg_jsh;
    memcpy(b, &alg_compare, sizeof alg_compare); b += sizeof alg_compare;
    memcpy(b, &alg_dx, sizeof alg_dx); b += sizeof alg_dx;
    memcpy(b, &alg_dy, sizeof alg_dy); b += sizeof alg_dy;
    memcpy(b, &alg_curr_x, sizeof alg_curr_x); b += sizeof alg_curr_x;
    memcpy(b, &alg_curr_y, sizeof alg_curr_y); b += sizeof alg_curr_y;
    memcpy(b, &alg_vectoring, sizeof alg_vectoring); b += sizeof alg_vectoring;
    memcpy(b, &alg_vector_x0, sizeof alg_vector_x0); b += sizeof alg_vector_x0;
    memcpy(b, &alg_vector_y0, sizeof alg_vector_y0); b += sizeof alg_vector_y0;
    memcpy(b, &alg_vector_x1, sizeof alg_vector_x1); b += sizeof alg_vector_x1;
    memcpy(b, &alg_vector_y1, sizeof alg_vector_y1); b += sizeof alg_vector_y1;
    memcpy(b, &alg_vector_dx, sizeof alg_vector_dx); b += sizeof alg_vector_dx;
    memcpy(b, &alg_vector_dy, sizeof alg_vector_dy); b += sizeof alg_vector_dy;
    memcpy(b, &alg_vector_color, sizeof alg_vector_color); b += sizeof alg_vector_color;
    memcpy(b, &fcycles, sizeof fcycles); b += sizeof fcycles;
    memcpy(b, &cyc_total, sizeof cyc_total); b += sizeof cyc_total;
}
void vecx_state_load(const unsigned char *b)
{
    memcpy(&ram, b, sizeof ram); b += sizeof ram;
    memcpy(&snd_regs, b, sizeof snd_regs); b += sizeof snd_regs;
    memcpy(&snd_select, b, sizeof snd_select); b += sizeof snd_select;
    memcpy(&via_ora, b, sizeof via_ora); b += sizeof via_ora;
    memcpy(&via_orb, b, sizeof via_orb); b += sizeof via_orb;
    memcpy(&via_ddra, b, sizeof via_ddra); b += sizeof via_ddra;
    memcpy(&via_ddrb, b, sizeof via_ddrb); b += sizeof via_ddrb;
    memcpy(&via_t1on, b, sizeof via_t1on); b += sizeof via_t1on;
    memcpy(&via_t1int, b, sizeof via_t1int); b += sizeof via_t1int;
    memcpy(&via_t1c, b, sizeof via_t1c); b += sizeof via_t1c;
    memcpy(&via_t1ll, b, sizeof via_t1ll); b += sizeof via_t1ll;
    memcpy(&via_t1lh, b, sizeof via_t1lh); b += sizeof via_t1lh;
    memcpy(&via_t1pb7, b, sizeof via_t1pb7); b += sizeof via_t1pb7;
    memcpy(&via_t2on, b, sizeof via_t2on); b += sizeof via_t2on;
    memcpy(&via_t2int, b, sizeof via_t2int); b += sizeof via_t2int;
    memcpy(&via_t2c, b, sizeof via_t2c); b += sizeof via_t2c;
    memcpy(&via_t2ll, b, sizeof via_t2ll); b += sizeof via_t2ll;
    memcpy(&via_sr, b, sizeof via_sr); b += sizeof via_sr;
    memcpy(&via_srb, b, sizeof via_srb); b += sizeof via_srb;
    memcpy(&via_src, b, sizeof via_src); b += sizeof via_src;
    memcpy(&via_srclk, b, sizeof via_srclk); b += sizeof via_srclk;
    memcpy(&via_acr, b, sizeof via_acr); b += sizeof via_acr;
    memcpy(&via_pcr, b, sizeof via_pcr); b += sizeof via_pcr;
    memcpy(&via_ifr, b, sizeof via_ifr); b += sizeof via_ifr;
    memcpy(&via_ier, b, sizeof via_ier); b += sizeof via_ier;
    memcpy(&via_ca2, b, sizeof via_ca2); b += sizeof via_ca2;
    memcpy(&via_cb2h, b, sizeof via_cb2h); b += sizeof via_cb2h;
    memcpy(&via_cb2s, b, sizeof via_cb2s); b += sizeof via_cb2s;
    memcpy(&alg_rsh, b, sizeof alg_rsh); b += sizeof alg_rsh;
    memcpy(&alg_xsh, b, sizeof alg_xsh); b += sizeof alg_xsh;
    memcpy(&alg_ysh, b, sizeof alg_ysh); b += sizeof alg_ysh;
    memcpy(&alg_zsh, b, sizeof alg_zsh); b += sizeof alg_zsh;
    memcpy(&alg_jsh, b, sizeof alg_jsh); b += sizeof alg_jsh;
    memcpy(&alg_compare, b, sizeof alg_compare); b += sizeof alg_compare;
    memcpy(&alg_dx, b, sizeof alg_dx); b += sizeof alg_dx;
    memcpy(&alg_dy, b, sizeof alg_dy); b += sizeof alg_dy;
    memcpy(&alg_curr_x, b, sizeof alg_curr_x); b += sizeof alg_curr_x;
    memcpy(&alg_curr_y, b, sizeof alg_curr_y); b += sizeof alg_curr_y;
    memcpy(&alg_vectoring, b, sizeof alg_vectoring); b += sizeof alg_vectoring;
    memcpy(&alg_vector_x0, b, sizeof alg_vector_x0); b += sizeof alg_vector_x0;
    memcpy(&alg_vector_y0, b, sizeof alg_vector_y0); b += sizeof alg_vector_y0;
    memcpy(&alg_vector_x1, b, sizeof alg_vector_x1); b += sizeof alg_vector_x1;
    memcpy(&alg_vector_y1, b, sizeof alg_vector_y1); b += sizeof alg_vector_y1;
    memcpy(&alg_vector_dx, b, sizeof alg_vector_dx); b += sizeof alg_vector_dx;
    memcpy(&alg_vector_dy, b, sizeof alg_vector_dy); b += sizeof alg_vector_dy;
    memcpy(&alg_vector_color, b, sizeof alg_vector_color); b += sizeof alg_vector_color;
    memcpy(&fcycles, b, sizeof fcycles); b += sizeof fcycles;
    memcpy(&cyc_total, b, sizeof cyc_total); b += sizeof cyc_total;
}
unsigned char *vecx_ram(void) { return ram; }
unsigned char read8_bus(unsigned a) { return read8(a); }
void write8_bus(unsigned a, unsigned char d) { write8(a, d); }

const char *vecx_state_name(size_t off)
{
    size_t o = 0;
    if (off < o + sizeof ram) return "ram"; o += sizeof ram;
    if (off < o + sizeof snd_regs) return "snd_regs"; o += sizeof snd_regs;
    if (off < o + sizeof snd_select) return "snd_select"; o += sizeof snd_select;
    if (off < o + sizeof via_ora) return "via_ora"; o += sizeof via_ora;
    if (off < o + sizeof via_orb) return "via_orb"; o += sizeof via_orb;
    if (off < o + sizeof via_ddra) return "via_ddra"; o += sizeof via_ddra;
    if (off < o + sizeof via_ddrb) return "via_ddrb"; o += sizeof via_ddrb;
    if (off < o + sizeof via_t1on) return "via_t1on"; o += sizeof via_t1on;
    if (off < o + sizeof via_t1int) return "via_t1int"; o += sizeof via_t1int;
    if (off < o + sizeof via_t1c) return "via_t1c"; o += sizeof via_t1c;
    if (off < o + sizeof via_t1ll) return "via_t1ll"; o += sizeof via_t1ll;
    if (off < o + sizeof via_t1lh) return "via_t1lh"; o += sizeof via_t1lh;
    if (off < o + sizeof via_t1pb7) return "via_t1pb7"; o += sizeof via_t1pb7;
    if (off < o + sizeof via_t2on) return "via_t2on"; o += sizeof via_t2on;
    if (off < o + sizeof via_t2int) return "via_t2int"; o += sizeof via_t2int;
    if (off < o + sizeof via_t2c) return "via_t2c"; o += sizeof via_t2c;
    if (off < o + sizeof via_t2ll) return "via_t2ll"; o += sizeof via_t2ll;
    if (off < o + sizeof via_sr) return "via_sr"; o += sizeof via_sr;
    if (off < o + sizeof via_srb) return "via_srb"; o += sizeof via_srb;
    if (off < o + sizeof via_src) return "via_src"; o += sizeof via_src;
    if (off < o + sizeof via_srclk) return "via_srclk"; o += sizeof via_srclk;
    if (off < o + sizeof via_acr) return "via_acr"; o += sizeof via_acr;
    if (off < o + sizeof via_pcr) return "via_pcr"; o += sizeof via_pcr;
    if (off < o + sizeof via_ifr) return "via_ifr"; o += sizeof via_ifr;
    if (off < o + sizeof via_ier) return "via_ier"; o += sizeof via_ier;
    if (off < o + sizeof via_ca2) return "via_ca2"; o += sizeof via_ca2;
    if (off < o + sizeof via_cb2h) return "via_cb2h"; o += sizeof via_cb2h;
    if (off < o + sizeof via_cb2s) return "via_cb2s"; o += sizeof via_cb2s;
    if (off < o + sizeof alg_rsh) return "alg_rsh"; o += sizeof alg_rsh;
    if (off < o + sizeof alg_xsh) return "alg_xsh"; o += sizeof alg_xsh;
    if (off < o + sizeof alg_ysh) return "alg_ysh"; o += sizeof alg_ysh;
    if (off < o + sizeof alg_zsh) return "alg_zsh"; o += sizeof alg_zsh;
    if (off < o + sizeof alg_jsh) return "alg_jsh"; o += sizeof alg_jsh;
    if (off < o + sizeof alg_compare) return "alg_compare"; o += sizeof alg_compare;
    if (off < o + sizeof alg_dx) return "alg_dx"; o += sizeof alg_dx;
    if (off < o + sizeof alg_dy) return "alg_dy"; o += sizeof alg_dy;
    if (off < o + sizeof alg_curr_x) return "alg_curr_x"; o += sizeof alg_curr_x;
    if (off < o + sizeof alg_curr_y) return "alg_curr_y"; o += sizeof alg_curr_y;
    if (off < o + sizeof alg_vectoring) return "alg_vectoring"; o += sizeof alg_vectoring;
    if (off < o + sizeof alg_vector_x0) return "alg_vector_x0"; o += sizeof alg_vector_x0;
    if (off < o + sizeof alg_vector_y0) return "alg_vector_y0"; o += sizeof alg_vector_y0;
    if (off < o + sizeof alg_vector_x1) return "alg_vector_x1"; o += sizeof alg_vector_x1;
    if (off < o + sizeof alg_vector_y1) return "alg_vector_y1"; o += sizeof alg_vector_y1;
    if (off < o + sizeof alg_vector_dx) return "alg_vector_dx"; o += sizeof alg_vector_dx;
    if (off < o + sizeof alg_vector_dy) return "alg_vector_dy"; o += sizeof alg_vector_dy;
    if (off < o + sizeof alg_vector_color) return "alg_vector_color"; o += sizeof alg_vector_color;
    if (off < o + sizeof fcycles) return "fcycles"; o += sizeof fcycles;
    if (off < o + sizeof cyc_total) return "cyc_total"; o += sizeof cyc_total;
    return "?";
}

/* STEVEDORE (COLOR): the game's refresh timer runs out now (one picture per
   wheel turn: the wheel is the clock, not the timer) */
void vecx_t2_expire(void)
{
    if (via_t2on && via_t2int) via_t2c = 1;
}
