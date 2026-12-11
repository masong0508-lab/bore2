#pragma once
// All plan endpoints are inclusive wall tiles. Mesh corners use exclusive edges.
typedef struct { int x0,z0,x1,z1,wx0,wz0,wx1,wz1; } BoreFoot;
static inline int bore_foot_has(const BoreFoot *f,int x,int z){
    return (x>=f->x0&&x<=f->x1&&z>=f->z0&&z<=f->z1)||
           (f->wx1>0&&x>=f->wx0&&x<=f->wx1&&z>=f->wz0&&z<=f->wz1);
}
static inline int bore_foot_edge(const BoreFoot *f,int x,int z,int dx,int dz){
    return bore_foot_has(f,x,z)&&!bore_foot_has(f,x+dx,z+dz);
}
