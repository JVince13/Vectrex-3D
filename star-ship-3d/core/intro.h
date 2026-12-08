/* STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
#ifndef INTRO_H
#define INTRO_H
#include "ww3d.h"
void intro_init(psg_out_fn psg);
/* advance the intro; returns 0 when it is over */
int intro_run(uint32_t cycles, const input_t *in);
void intro_compose(turn_t *t);
void intro_start(void);
void intro_title(turn_t *t, int nchars);   /* the title, typed, over the console's start */
#endif
