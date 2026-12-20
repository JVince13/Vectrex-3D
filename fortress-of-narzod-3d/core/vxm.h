/* FORTRESS OF NARZOD (IN 3D) - derive de vecx (Valavan Manohararajah, GPLv3).
 * Modifications Copyright (C) 2026 Jerome V. (J.Vince) ; GNU GPL version 3 ou ulterieure. */
#ifndef VXM_H
#define VXM_H
#include <stdint.h>
enum { VECTREX_MHZ = 1500000, ALG_MAX_X = 33000, ALG_MAX_Y = 41000 };
/* beam segment, coordinates centred on the screen (x right, y up),
   about +-16500 by +-20500; z = brightness 0..127 */
typedef void (*vxm_line_fn)(long x0, long y0, long x1, long y1, unsigned char z);
typedef void (*vxm_psg_fn)(unsigned reg, unsigned val);
typedef void (*vxm_zero_fn)(void);
extern vxm_line_fn vxm_on_line;
extern vxm_psg_fn vxm_on_psg;
extern vxm_zero_fn vxm_on_zero;
extern uint64_t vxm_cycles;
extern unsigned snd_regs[16];
void vxm_init(const unsigned char *bios, const unsigned char *cart, unsigned len);
void vxm_reset(void);
void vxm_set_input(unsigned buttons, int jx, int jy);
long vxm_run(long cycles);
unsigned char vxm_peek(unsigned a);
unsigned char *vxm_ram(void);
void vxm_beam(long *x, long *y);
extern int vxm_halt;
#endif
