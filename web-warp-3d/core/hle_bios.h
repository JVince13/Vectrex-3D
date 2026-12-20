/* WEB WARS (IN 3D)/WEB WARP (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
#ifndef HLE_BIOS_H
#define HLE_BIOS_H
void hle_install(void);       /* replace the system routines from now on */
void hle_report(void);        /* host: calls and differences per routine */
extern int hle_verify;        /* host: run the ROM routine too and compare */
extern const char *hle_skip;  /* host: comma-separated names left to the ROM */
#include <stdio.h>
extern const char *hle_observe;  /* host: entry points to log (black box) */
extern FILE *hle_obs_file;
#endif
