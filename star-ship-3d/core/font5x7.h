/* STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
#ifndef FONT5X7_H
#define FONT5X7_H
#include <stdint.h>
/* row r (0..6) of character ch, bit 7 = leftmost dot; 0 for unknown */
uint8_t font_row(int ch, int r);
#endif
