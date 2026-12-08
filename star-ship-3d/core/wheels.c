/* STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/*
 * The two 3D Imager wheels HYPERCHASE 3D knows.
 *
 * Narrow Escape / Crazy Coaster wheel, as Vide models it: per eye blue 60,
 * green 64, red 56 degrees, then 180 degrees black while the other eye sees.
 *
 * 3D Mine Storm wheel, from MAME (vectrex_m.cpp, minestorm_3d_angles, "values
 * taken from J. Nelson's drawings"): per eye blue 0-0.1692 turn (61 deg), red
 * 0.1692-0.2086 turn (14 deg), green to half a turn (105 deg). The red sector
 * is very narrow: only the player's car is drawn in it.
 * GPLv3.
 */
#include "ww3d.h"

const wheel_t WHEELS[WHEEL_N] = {
    { "NARROW ESCAPE", { 0, 60, 124, 180, 240, 304, 360 }, { 0, 1, 2, 0, 1, 2 } },
    { "MINE STORM",    { 0, 61,  75, 180, 241, 255, 360 }, { 0, 2, 1, 0, 2, 1 } },
};
const wheel_t *ww_wheel = &WHEELS[WHEEL_NARROW];      /* for now, the Narrow Escape wheel */
int ww3d_wheel = WHEEL_NARROW;
void ww3d_set_wheel(int w)
{
    if (w < 0 || w >= WHEEL_N) return;
    ww3d_wheel = w; ww_wheel = &WHEELS[w];
}
