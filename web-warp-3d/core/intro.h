/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
#ifndef INTRO_H
#define INTRO_H
#include "ww3d.h"
void intro_init(psg_out_fn psg);
/* advance the COLORS page; returns 0 when the game starts */
int intro_run(uint32_t cycles, const input_t *in);
void intro_compose(turn_t *t);
void intro_start(void);
void intro_choose(void);        /* the COLORS page (colour choice open) */
extern int intro_colors_page;   /* the COLORS page is shown (colour choice open) */
void intro_title(turn_t *t, int nchars);   /* the title, typed, over the console's start */
#endif
