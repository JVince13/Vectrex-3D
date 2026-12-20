/* FORTRESS OF NARZOD (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/* host only: stand-in for the PiTrex SDK header, for the simulator. */
/* Host stub of Malban's vectrexInterface for the PiTrex layer simulation.
   Only what platform/pitrex/main.c uses; timing modelled in wwsim.c. */
#pragma once
#include <stdint.h>
#define VIA_port_b    0xD000
#define VIA_port_a    0xD001
#define VIA_DDR_a     0xD003
#define VIA_shift_reg 0xD00A
#define VIA_aux_cntl  0xD00B
#define VIA_cntl      0xD00C
#define VIA_int_flags 0xD00D
#define VIA_int_enable 0xD00E
void sim_via_write(unsigned a, unsigned v);
unsigned sim_via_read(unsigned a);
void sim_delay(int c);
#define SET(a, v) sim_via_write((a), (v))
#define I_SET(a, v) sim_via_write((a), (v))
#define GET(a) sim_via_read(a)
#define ADD_DELAY_CYCLES(c) sim_delay(c)
#define DELAY_XSH() sim_delay(4)
#define DELAY_YSH() sim_delay(6)
#define DELAY_PORT_B_BEFORE_PORT_A() sim_delay(2)
#define VIA_t1 0xD004
void sim_t1_start(unsigned cycles);
void sim_t1_wait(unsigned cycles);
#define SETW_inverse(a, v) sim_t1_start(v)
#define setCounter1Mark() do {} while (0)
#define waitCounter1Mark(w) sim_t1_wait(w)
extern uint8_t DELAY_AFTER_T1_END_VALUE;
extern uint16_t currentScale, lastScale;
void v_setScaleForced(uint16_t s);
extern int16_t currentPortA, currentYSH;
extern uint8_t consecutiveDraws, usePipeline;
extern int32_t currentCursorX, currentCursorY;
extern int16_t currentZSH;
extern uint8_t MAX_CONSECUTIVE_DRAWS;
extern int8_t currentJoy1X, currentJoy1Y;
int vectrexinit(char c);
void v_init(void);
void v_removeIRQHandling(void);
uint32_t v_micros(void);
void v_writePSG(uint8_t reg, uint8_t data);
void v_setBrightness(uint8_t b);
void v_directMove32(int32_t x, int32_t y);
void v_directDeltaMove32start(int32_t x, int32_t y);
void v_directDeltaMoveEnd(void);
void v_directDraw32(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t b);
void v_zeroWait(void);
uint8_t v_directReadButtons(void);
void v_readJoystick1Analog(void);
void returnToPiTrex(void);
void v_WaitRecal(void);
int v_printStringRaster(int8_t x, int8_t y, char *s, int8_t xs, int8_t ys, unsigned char d);
