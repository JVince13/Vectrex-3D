/* FORTRESS OF NARZOD (IN 3D) - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/* dump.c - host only: writes each sector's lines of one turn to a text file. */
#include <stdio.h>
#include <stdlib.h>
#include "nz3d.h"
void dump_texts(turn_t *T){
    static int n; char fn[64]; snprintf(fn, sizeof fn, "/tmp/go_%d.txt", n++);
    FILE *f = fopen(fn, "w");
    for(int p=0;p<PH_N;p++){ fprintf(f,"ph%d n%d nt%d\n",p,T->ph[p].n,T->ph[p].nt); for(int i=0;i<T->ph[p].n;i++) fprintf(f,"%d %d %d %d %d\n",T->ph[p].l[i].x0,T->ph[p].l[i].y0,T->ph[p].l[i].x1,T->ph[p].l[i].y1,T->ph[p].l[i].z); }
    fclose(f);
}
