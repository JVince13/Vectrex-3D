/* FORTRESS OF NARZOD (IN 3D) - derive de vecx (Valavan Manohararajah, GPLv3).
 * Modifications Copyright (C) 2026 Jerome V. (J.Vince) ; GNU GPL version 3 ou ulterieure. */
/*
 * vxm.c - Vectrex machine model for NARZOD (IN 3D): 6809 + VIA 6522 + PSG
 * register file + analog vector generator. Derived from vecx by Valavan
 * Manohararajah (GPLv3). Instead of keeping a picture, it hands every
 * beam segment to the caller, and lets the caller follow the program
 * counter. The PSG is only a register file here: writes are forwarded to
 * the real sound chip by the platform.
 */
#include <stdint.h>
#include <string.h>
#include "e6809.h"
#include "vxm.h"

#define einline static inline

static const unsigned char *rom;
static const unsigned char *cart;
static unsigned cart_len;
static unsigned char ram[1024];

unsigned snd_regs[16];
static unsigned snd_select;

static unsigned via_ora, via_orb, via_ddra, via_ddrb;
static unsigned via_t1on, via_t1int, via_t1c, via_t1ll, via_t1lh, via_t1pb7;
static unsigned via_t2on, via_t2int, via_t2c, via_t2ll;
static unsigned via_sr, via_srb, via_src, via_srclk, via_acr, via_pcr;
static unsigned via_ifr, via_ier, via_ca2, via_cb2h, via_cb2s;

static unsigned alg_rsh, alg_xsh, alg_ysh, alg_zsh;
unsigned alg_jch0, alg_jch1, alg_jch2, alg_jch3;
static unsigned alg_jsh, alg_compare;
static long alg_dx, alg_dy, alg_curr_x, alg_curr_y;
static unsigned alg_vectoring;
static long alg_vector_x0, alg_vector_y0, alg_vector_x1, alg_vector_y1;
static long alg_vector_dx, alg_vector_dy;
static unsigned char alg_vector_color;
static unsigned last_ca2 = 1;

vxm_line_fn vxm_on_line;
vxm_psg_fn vxm_on_psg;
vxm_zero_fn vxm_on_zero;
uint64_t vxm_cycles;

static unsigned char read8(unsigned address);
static void write8(unsigned address, unsigned char data);

einline void e8910_write(unsigned r, unsigned v)
{
	if (vxm_on_psg && r < 14) vxm_on_psg(r, v);
}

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

static unsigned char read8 (unsigned address)
{
	unsigned char data;

	/* the cartridge first: most reads are its code */
	if (address < 0x8000) return address < cart_len ? cart[address] : 0x01;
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

		data = address < cart_len ? cart[address] : 0x01;
	} else {
		data = 0xff;
	}

	return data;
}

static void write8 (unsigned address, unsigned char data)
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
	if (vxm_on_line) vxm_on_line(x0 - ALG_MAX_X / 2, ALG_MAX_Y / 2 - y0, x1 - ALG_MAX_X / 2, ALG_MAX_Y / 2 - y1, color);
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


void vxm_reset (void)
{
	unsigned r;
	for (r = 0; r < 1024; r++) ram[r] = r & 0xff;
	for (r = 0; r < 16; r++) snd_regs[r] = 0;
	snd_regs[14] = 0xff;
	snd_select = 0;
	via_ora = via_orb = via_ddra = via_ddrb = 0;
	via_t1on = via_t1int = via_t1c = via_t1ll = via_t1lh = 0; via_t1pb7 = 0x80;
	via_t2on = via_t2int = via_t2c = via_t2ll = 0;
	via_sr = 0; via_srb = 8; via_src = 0; via_srclk = 0;
	via_acr = via_pcr = via_ifr = via_ier = 0;
	via_ca2 = 1; via_cb2h = 1; via_cb2s = 0; last_ca2 = 1;
	alg_rsh = alg_xsh = alg_ysh = 128; alg_zsh = 0;
	alg_jch0 = alg_jch1 = alg_jch2 = alg_jch3 = 128; alg_jsh = 128;
	alg_compare = 0; alg_dx = alg_dy = 0;
	alg_curr_x = ALG_MAX_X / 2; alg_curr_y = ALG_MAX_Y / 2;
	alg_vectoring = 0;
	vxm_cycles = 0;
	e6809_read8 = read8;
	e6809_write8 = write8;
	e6809_reset ();
}

void vxm_init (const unsigned char *bios, const unsigned char *cartridge, unsigned len)
{
	rom = bios; cart = cartridge; cart_len = len > 32768 ? 32768 : len;
	vxm_reset();
}

void vxm_set_input (unsigned buttons, int jx, int jy)
{
	/* buttons: bit0..3 = buttons 1..4 of joystick 1, 1 = pressed */
	snd_regs[14] = 0xff & ~(buttons & 0x0f);
	alg_jch0 = (unsigned)(128 + jx);
	alg_jch1 = (unsigned)(128 + jy);
}

unsigned char vxm_peek (unsigned a) { return read8(a); }
void vxm_beam (long *x, long *y) { *x = alg_curr_x - ALG_MAX_X / 2; *y = ALG_MAX_Y / 2 - alg_curr_y; }
unsigned char *vxm_ram (void) { return ram; }

/* the cycles of an instruction after its first, in one go, when nothing
   can happen during them that the cycle by cycle emulation would see: no
   timer or shift counter running out, the shift register idle, and the
   beam either off and not starting a vector, or drawing one that goes on
   unchanged and stays on the tube. Two thirds of the emulation's time went
   into the cycle by cycle VIA and integrator steps (profiled on the host).
   Returns 0 (nothing done) when the cycles must
   be stepped one by one; the result is the same either way (checked:
   host/vxmcheck.c compares every captured line and the console's RAM). */
#ifdef VXM_STATS
long st_try, st_ok, st_why[8], st_cyc_slow;
#define STW(i) st_why[i]++
#else
#define STW(i)
#endif
static int steps_fast (unsigned m)
{
	if (via_srb < 8) { STW(0); return 0; }
	if (via_t1on && (via_t1c & 0xffff) < m) { STW(1); return 0; }
	int t2run = via_t2on && (via_acr & 0x20) == 0x00;
	if (t2run && (via_t2c & 0xffff) < m) { STW(2); return 0; }
	if ((via_src & 0xff) < m) { STW(3); return 0; }

	unsigned sig_blank = (via_acr & 0x10) == 0x10 ? via_cb2s : via_cb2h;
	long sig_dx, sig_dy;
	if (via_ca2 == 0) {
		sig_dx = ALG_MAX_X / 2 - alg_curr_x;
		sig_dy = ALG_MAX_Y / 2 - alg_curr_y;
		if (sig_dx || sig_dy) { STW(4); return 0; }
	} else {
		unsigned sig_ramp = (via_acr & 0x80) ? via_t1pb7 : (via_orb & 0x80);
		if (sig_ramp == 0) { sig_dx = alg_dx; sig_dy = alg_dy; } else { sig_dx = 0; sig_dy = 0; }
	}
	long nx = alg_curr_x + sig_dx * (long)m, ny = alg_curr_y + sig_dy * (long)m;
	if (alg_vectoring == 0) {
		if (sig_blank != 0) { STW(5); return 0; }
	} else {
		if (sig_blank == 0 || sig_dx != alg_vector_dx || sig_dy != alg_vector_dy ||
		    (unsigned char) alg_zsh != alg_vector_color) { STW(6); return 0; }
		if (alg_curr_x < 0 || alg_curr_x >= ALG_MAX_X || alg_curr_y < 0 || alg_curr_y >= ALG_MAX_Y ||
		    nx < 0 || nx >= ALG_MAX_X || ny < 0 || ny >= ALG_MAX_Y) { STW(7); return 0; }
		alg_vector_x1 = nx;
		alg_vector_y1 = ny;
	}
	alg_curr_x = nx;
	alg_curr_y = ny;
	if (via_t1on) via_t1c -= m;
	if (t2run) via_t2c -= m;
	via_src -= m;
	return 1;
}

/* run at least 'cycles' cycles; returns the number actually run */
int vxm_halt;                       /* set by a hook: stop before the next instruction */
int vxm_slow;                       /* 1: always cycle by cycle (for the check) */
long vxm_run (long cycles)
{
	long done = 0;
	unsigned c, icycles;
	while (done < cycles) {
		if (vxm_halt) { vxm_halt = 0; break; }
		icycles = e6809_sstep (via_ifr & 0x80, 0);
		/* the whole instruction at once if nothing it wrote changes the
		   picture's state either (no pulse to restore, no /ZERO edge) */
		if (!vxm_slow && (via_pcr & 0x0e) != 0x0a && (via_pcr & 0xe0) != 0xa0 && via_ca2 == last_ca2 &&
		    steps_fast (icycles)) {
			done += icycles;
			vxm_cycles += icycles;
			continue;
		}
		for (c = 0; c < icycles; c++) {
#ifdef VXM_STATS
			if (c == 1) { extern long st_try, st_ok, st_why[8]; st_try++; }
#endif
			if (c == 1 && !vxm_slow && steps_fast (icycles - 1)) {
#ifdef VXM_STATS
				{ extern long st_ok; st_ok++; }
#endif
				break; }
			via_sstep0 ();
			alg_sstep ();
			via_sstep1 ();
			if (via_ca2 != last_ca2) {
				last_ca2 = via_ca2;
				if (via_ca2 == 0 && vxm_on_zero) vxm_on_zero();
			}
		}
		done += icycles;
		vxm_cycles += icycles;
#ifdef VXM_TRACE
		{ static FILE *tf; static long nt; if (!tf) tf = fopen(vxm_slow ? "/tmp/tr_slow.txt" : "/tmp/tr_fast.txt", "w");
		  if (nt++ < 3000000) fprintf(tf, "%ld %ld %ld %u %u %u %u %d %ld %ld\n", vxm_cycles, alg_curr_x, alg_curr_y, via_t1c & 0xffff, via_t2c & 0xffff, via_src & 0xff, via_ifr, alg_vectoring, alg_vector_x1, alg_vector_y1); }
#endif
	}
	return done;
}
