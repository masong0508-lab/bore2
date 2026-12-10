#ifndef BORE2_DS_DOG_LOOK_H
#define BORE2_DS_DOG_LOOK_H

#include "ds_dog_portrait.h"

/* Dog-local coordinates: forward, sideways, up. Walking always gives
 * a cardinal direction, so all the large shapes can use the inexpensive
 * axis-aligned block path. Scale is in eighths, about the ground point. */
typedef struct { int x, z, fx, fz, scale; } DsDogPose;

static void ds_dog_box(const DsDogPose *p, int a0, int a1, int b0, int b1,
                       int low, int high, u16 color) {
    int s = p->scale;
    block(p->x + (p->fx * a0 - p->fz * b0) * s / 8,
          p->z + (p->fz * a0 + p->fx * b0) * s / 8,
          p->x + (p->fx * a1 - p->fz * b1) * s / 8,
          p->z + (p->fz * a1 + p->fx * b1) * s / 8,
          -low * s / 8, -high * s / 8, color, shade(color, 10));
}

/* Flat details use one front-facing quad each. */
static void ds_dog_eye(const DsDogPose *p, int side, int high, u16 ink) {
    int s = p->scale;
    int x = p->x + p->fx * 166 * s / 8, z = p->z + p->fz * 166 * s / 8;
    int left = (side * 32 - 10) * s / 8, right = (side * 32 + 10) * s / 8;
    int x0 = x - p->fz * left, z0 = z + p->fx * left;
    int x1 = x - p->fz * right, z1 = z + p->fx * right;
    int y0 = -(high - 24) * s / 8, y1 = -high * s / 8;
    qd(x0,y0,z0, x1,y0,z1, x1,y1,z1, x0,y1,z0, ink);
}

#endif
