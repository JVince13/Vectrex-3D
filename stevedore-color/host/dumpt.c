/* STEVEDORE (COLOR) - Copyright (C) 2026 Jerome V. (J.Vince)
 * License: GNU GPL version 3 or later. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/ww3d.h"
static uint8_t rom[131072], bios[8192]; static turn_t T;
static void psg(unsigned r, unsigned v){(void)r;(void)v;}
int main(int argc,char**argv){
  FILE*f=fopen(argv[1],"rb"); unsigned rl=fread(rom,1,sizeof rom,f); fclose(f);
  f=fopen(argv[2],"rb"); fread(bios,1,8192,f); fclose(f);
  ww3d_init(rom,rl,bios,psg);
  input_t in; memset(&in,0,sizeof in);
  double dm=getenv("BTN_AT")?atof(getenv("BTN_AT")):-1; unsigned bm=getenv("BTN")?strtoul(getenv("BTN"),0,16):0x0c;
  extern void vecx_ram_write(unsigned,unsigned char);
  for(double t=0;t<atof(argv[3]);t+=0.02){ if(t<0.5&&getenv("PCOLL")){vecx_ram_write(0x79,atoi(getenv("PCOLL")));vecx_ram_write(0x7a,atoi(getenv("PSTART")));} in.buttons=(dm>=0&&t>=dm&&t<dm+0.15)?bm:0;
    in.jx=in.jy=0;
    { const char*mv=getenv("MOVES"); double a=getenv("MV_AT")?atof(getenv("MV_AT")):0, per=getenv("MV_P")?atof(getenv("MV_P")):0.3;
      int n=mv?(getenv("MV_N")?atoi(getenv("MV_N")):(int)strlen(mv)):0;
      if(mv&&t>=a){ int i=(int)((t-a)/per); double ph=(t-a)-i*per;
        if(i<n&&ph<per/2){ char c=mv[i]|32; if(c=='l')in.jx=-127; if(c=='r')in.jx=127; if(c=='u')in.jy=127; if(c=='d')in.jy=-127; } } }
    ww3d_run(30000,&in);}
  ww3d_compose(&T);
  for(int p=0;p<PH_N;p++){ printf("PH %d chan %d n=%d nt=%d np=%d\n",p,PH_CHAN(p),T.ph[p].n,T.ph[p].nt,T.ph[p].np);
    for(int i=0;i<T.ph[p].n;i++) printf("  %d %d %d %d z%d\n",T.ph[p].l[i].x0,T.ph[p].l[i].y0,T.ph[p].l[i].x1,T.ph[p].l[i].y1,T.ph[p].l[i].z);
    for(int i=0;i<T.ph[p].nt;i++) printf("  T[%s] %d %d\n",T.ph[p].t[i].s,T.ph[p].t[i].x,T.ph[p].t[i].y);}
  return 0;}
