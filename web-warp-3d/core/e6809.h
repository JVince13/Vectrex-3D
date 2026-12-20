/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - derived from vecx (Valavan Manohararajah, GPLv3).
 * Modifications Copyright (C) 2026 Jerome V. (J.Vince); GNU GPL version 3 or later. */
#ifndef __E6809_H
#define __E6809_H

/* user defined read and write functions */

extern unsigned char (*e6809_read8) (unsigned address);
extern void (*e6809_write8) (unsigned address, unsigned char data);

void e6809_reset (void);
unsigned e6809_sstep (unsigned irq_i, unsigned irq_f);

typedef struct { unsigned a, b, x, y, u, s, pc, dp, cc; } e6809_regs_t;
extern int (*e6809_trap)(unsigned pc);
e6809_regs_t *e6809_regs_get(e6809_regs_t *r);
void e6809_regs_set(const e6809_regs_t *r);
#endif