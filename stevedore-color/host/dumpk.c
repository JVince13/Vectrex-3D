/* STEVEDORE (COLOR) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/ww3d.h"
extern FILE *ww_dump; extern int ww3d_shapes_found[];
static uint8_t rom[131072], bios[8192];
static void psg(unsigned r, unsigned v){(void)r;(void)v;}
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb"); unsigned rl=fread(rom,1,sizeof rom,f); fclose(f);
  f=fopen(argv[2],"rb"); fread(bios,1,8192,f); fclose(f);
  int r=ww3d_init(rom,rl,bios,psg); printf("init %d shapes %d %d %d %d\n",r,ww3d_shapes_found[0],ww3d_shapes_found[1],ww3d_shapes_found[2],ww3d_shapes_found[3]);
  input_t in; memset(&in,0,sizeof in);
  double secs=atof(argv[3]);
  for(double t=0;t<secs;t+=0.02){ if(t>=secs-0.03) ww_dump=stdout; ww3d_run(30000,&in);}  
  return 0;}
