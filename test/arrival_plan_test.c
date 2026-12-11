#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "arrival_plan.h"
static unsigned char field[65536];
static int w,h,calls;
static int clear(int x,int y){assert(x>=0&&x<w&&y>=0&&y<h);calls++;return field[y*w+x]!=0;}
static int oracle(int x,int y,const uint16_t *used,int n){
    if(x<0)x=0;
    if(x>=w)x=w-1;
    if(y<0)y=0;
    if(y>=h)y=h-1;
    int best=-1,dist=65536;
    for(int cy=0;cy<h;cy++)for(int cx=w-1;cx>=0;cx--){
        int id=cy*w+cx,k=0,d=abs(cx-x)+abs(cy-y);
        while(k<n&&used[k]!=id)k++;
        if(k==n&&field[id]&&d<dist){best=id;dist=d;}
    }
    return best;
}
static uint32_t rng=0x125a943bu;
static unsigned next(void){rng=rng*1664525u+1013904223u;return rng;}
int main(void){
    uint16_t used[16];w=h=18;
    field[8*w+9]=field[9*w+8]=field[10*w+9]=field[9*w+10]=1;
    for(int n=0;n<4;n++){
        int id=bore_arrival_cell(9,9,w,h,used,n,clear);
        assert(id==oracle(9,9,used,n));used[n]=(uint16_t)id;
    }
    assert(bore_arrival_cell(9,9,w,h,used,4,clear)<0);
    field[0]=1;assert(bore_arrival_cell(-100,-100,w,h,used,4,clear)==0);
    for(w=1;w<=18;w++)for(h=1;h<=18;h++)for(int trial=0;trial<32;trial++){
        for(int i=0;i<w*h;i++)field[i]=(next()>>28)==0;
        for(int i=0;i<16;i++)used[i]=(uint16_t)(next()%(unsigned)(w*h));
        int x=(int)(next()%(unsigned)(w+4))-2,y=(int)(next()%(unsigned)(h+4))-2,n=trial%17;
        calls=0;assert(bore_arrival_cell(x,y,w,h,used,n,clear)==oracle(x,y,used,n));
        assert(calls<=w*h);
    }
    for(int vertical=0;vertical<2;vertical++){
        w=vertical?1:65536;h=vertical?65536:1;
        for(int i=0;i<65536;i++)field[i]=0;
        calls=0;assert(bore_arrival_cell(0,0,w,h,0,0,clear)==-1&&calls==65536);
        field[65535]=1;assert(bore_arrival_cell(0,0,w,h,0,0,clear)==65535);
        used[0]=65535;assert(bore_arrival_cell(0,0,w,h,used,1,clear)==-1);
    }
    calls=0;
    assert(bore_arrival_cell(0,0,0,18,0,0,clear)==-1);
    assert(bore_arrival_cell(0,0,256,257,0,0,clear)==-1);
    assert(bore_arrival_cell(0,0,18,18,0,1,clear)==-1);
    assert(bore_arrival_cell(0,0,18,18,0,0,0)==-1&&calls==0);
    puts("Arrival planner: 10,368 oracle cases, exact tie order, exhaustion and packed bounds PASS");
    return 0;
}
