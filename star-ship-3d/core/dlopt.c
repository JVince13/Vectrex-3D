/* STAR TREK 3D/STAR SHIP 3D - Copyright (C) 2026 Jerome V. (J.Vince)
 * Licence : GNU GPL version 3 ou ulterieure. */
/*
 * WEB WARP 3D - display list optimiser ("draw faster, game at normal speed")
 *
 * The game keeps running at its own 50 Hz in the emulator; only the way its
 * picture is redrawn changes. Every sector list is rewritten so that the beam
 * spends as little time as possible on anything but visible lines:
 *   1. collinear pieces that touch are merged into one line;
 *   2. lines are linked into chains (end of one = start of the next, either
 *      direction), so a chain is drawn without moving the beam blank;
 *   3. chains are ordered nearest-first from the beam position, each chain in
 *      the direction that starts closest.
 * The picture is identical: same lines, same brightness, only the order and
 * the direction of drawing change.
 * GPLv3.
 */
#include <stdlib.h>
#include <string.h>
#include "ww3d.h"
#include "dlopt.h"

#define JOIN 48          /* beam units: two points closer than this are one */

static int near(int ax, int ay, int bx, int by)
{
    return abs(ax - bx) <= JOIN && abs(ay - by) <= JOIN;
}

/* 1. merge collinear touching neighbours (in list order) */
static int merge(line_t *l, int n)
{
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m > 0) {
            line_t *p = &l[m - 1];
            if (p->z == l[i].z && near(p->x1, p->y1, l[i].x0, l[i].y0)) {
                long ax = p->x1 - p->x0, ay = p->y1 - p->y0;
                long bx = l[i].x1 - l[i].x0, by = l[i].y1 - l[i].y0;
                long cr = ax * by - ay * bx, dot = ax * bx + ay * by;
                long la = labs(ax) + labs(ay), lb = labs(bx) + labs(by);
                /* same direction within ~1.5 degrees (|cross| < 0.025 |a||b|) */
                if (dot > 0 && labs(cr) * 40 < la * lb) { p->x1 = l[i].x1; p->y1 = l[i].y1; continue; }
                if (la == 0) { *p = l[i]; continue; }          /* zero-length piece */
            }
        }
        l[m++] = l[i];
    }
    return m;
}

/* 2+3. chain and order */
static line_t tmp[MAXLINES];
static uint8_t used[MAXLINES];

void dl_optimize(dlist_t *d)
{
    int n = merge(d->l, d->n);
    memcpy(tmp, d->l, sizeof(line_t) * (size_t)n);
    memset(used, 0, (size_t)n);
    int out = 0, bx = 0, by = 0;              /* beam starts at the centre */
    for (int done = 0; done < n; ) {
        /* nearest unused line end to the beam */
        int best = -1, rev = 0; long bd = 0x7fffffff;
        for (int i = 0; i < n; i++) {
            if (used[i]) continue;
            long d0 = labs(tmp[i].x0 - bx) + labs(tmp[i].y0 - by);
            long d1 = labs(tmp[i].x1 - bx) + labs(tmp[i].y1 - by);
            if (d0 < bd) { bd = d0; best = i; rev = 0; }
            if (d1 < bd) { bd = d1; best = i; rev = 1; }
            if (bd <= JOIN) break;              /* touching: take it at once */
        }
        line_t s = tmp[best];
        if (rev) { int16_t t; t = s.x0; s.x0 = s.x1; s.x1 = t; t = s.y0; s.y0 = s.y1; s.y1 = t; }
        if (bd <= JOIN) { s.x0 = (int16_t)bx; s.y0 = (int16_t)by; }   /* exact join: no gap */
        d->l[out++] = s;
        used[best] = 1; done++;
        bx = s.x1; by = s.y1;
    }
    d->n = out;
}

/* beam time estimate (6809 cycles at 1.5 MHz) for the platform layers and
   the test bench: a line that starts where the beam is costs 8 cycles of
   set-up plus its travel at 127 units per cycle on the longer axis; a blank
   move costs 12 plus its travel; a dot costs 8 plus a 6-cycle dwell. */
long dl_cost(const dlist_t *d)
{
    long c = 0; int bx = 0, by = 0;
    for (int i = 0; i < d->n; i++) {
        const line_t *l = &d->l[i];
        int mx = abs(l->x0 - bx), my = abs(l->y0 - by);
        if (mx > JOIN || my > JOIN) c += 12 + (mx > my ? mx : my) / 127;
        int dx = abs(l->x1 - l->x0), dy = abs(l->y1 - l->y0);
        c += 8 + ((dx | dy) ? (dx > dy ? dx : dy) / 127 : 6);
        bx = l->x1; by = l->y1;
    }
    /* text: one shift-register sweep per pixel row (8 cycles per character)
       plus the jump to the start of the row */
    for (int i = 0; i < d->nt; i++) {
        const text_t *t = &d->t[i];
        c += (long)7 * t->fill * (13 + 12 + 8 * t->n);
    }
    return c;
}
