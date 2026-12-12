#pragma once
/* A coarse traveler stays on a straight lane between junctions. Its
 * position remains a gate and fractional tile progress, never a guessed
 * destination coordinate. Reject world edges before taking remainders. */
static inline int bore_traffic_midgate(int gx,int gy,int d,int blocks,int span,int width){
    if((unsigned)d>=4u||gx<0||gy<0||gx>=blocks*span||gy>=blocks*span)return 0;
    int along=(d&1)?gx%span:gy%span;
    int cross=(d&1)?gy%span:gx%span;
    int lane=(d==1||d==2)?width-1:width/2-1;
    return cross==lane&&along>=width+2&&along<=span-3;
}
/* Coarse time slices are only allowed to cross one validated gate. */
static inline int bore_traffic_coarse_progress(int p,int speed,int ticks,int length,int *next){
    int q=p+speed*ticks;
    if(q>=length){*next=q-length;return 1;}
    *next=q;return 0;
}
