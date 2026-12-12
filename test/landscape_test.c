#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "landscape.h"
static unsigned mix(unsigned x){x^=x>>16;x*=0x7feb352du;x^=x>>15;return x;}
static uint16_t heights[5][5];
static BoreLandPatch patch(int x,int y){
    uint16_t h[9];for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)h[(j+1)*3+i+1]=heights[y+j][x+i];
    BoreLandPatch p;bore_land_build(&p,h);return p;
}
/* Previous triangular interpolation, deliberately independent of the fast path. */
static int reference_sample(const BoreLandPatch *p,int x,int y){
    x=x<0?0:x>36?36:x;y=y<0?0:y>36?36:y;
    int i=x<10?0:x<18?1:2,j=y<10?0:y<18?1:2;
    int w=2*(bore_land_knots[i+1]-bore_land_knots[i]),d=2*(bore_land_knots[j+1]-bore_land_knots[j]);
    int u=x-2*bore_land_knots[i],v=y-2*bore_land_knots[j],n=w*d;
    int a=p->h[j][i],b=p->h[j][i+1],c=p->h[j+1][i],e=p->h[j+1][i+1];
    int U=u*d,V=v*w;
    return U>=V?(a*(n-U)+b*(U-V)+e*V+n/2)/n:(a*(n-V)+c*(V-U)+e*U+n/2)/n;
}
int main(void){
    int seams=0,pads=0,points=0;
    // Walk a plane in both axes at full animation precision. Every step
    // should rise by the same amount across both diagonals and all knots.
    BoreLandPatch slope;
    for(int y=0;y<4;y++)for(int x=0;x<4;x++)
        slope.h[y][x]=16*(2*bore_land_knots[x]+3*bore_land_knots[y]);
    for(int y=0;y<=288;y++)for(int x=0;x<=288;x++)
        assert(bore_land_sample16(&slope,x,y)==2*x+3*y);
    BoreLandPatch flat;
    for(int h=0;h<=BORE_LAND_MAX;h+=128){
        for(int y=0;y<4;y++)for(int x=0;x<4;x++)flat.h[y][x]=(uint16_t)h;
        for(int v=-1;v<=37;v++)for(int u=-1;u<=37;u++)
            assert(bore_land_sample2(&flat,u,v)==h&&reference_sample(&flat,u,v)==h);
    }
    for(unsigned seed=1;seed<=300;seed++){
        for(int y=0;y<5;y++)for(int x=0;x<5;x++){unsigned h=mix(seed*9817u+x*97u+y*3011u);heights[y][x]=(uint16_t)((h%6000u)|((h&32u)?BORE_LAND_PAD:0));}
        for(int y=1;y<=3;y++)for(int x=1;x<=3;x++){
            BoreLandPatch p=patch(x,y);int h=heights[y][x]&32767;
            assert(bore_land_sample(&p,9,9)==h);
            for(int v=0;v<=36;v++)for(int u=0;u<=36;u++){
                int h2=bore_land_sample2(&p,u,v);assert(h2>=0&&h2<6000&&h2==reference_sample(&p,u,v));points++;
                assert(bore_land_sample16(&p,8*u,8*v)==h2);
                if((heights[y][x]&BORE_LAND_PAD)&&u>=10&&v>=10){assert(h2==h);pads++;}
            }
            if(x<3){BoreLandPatch q=patch(x+1,y);for(int v=0;v<=288;v++){assert(bore_land_sample16(&p,288,v)==bore_land_sample16(&q,0,v));seams++;}}
            if(y<3){BoreLandPatch q=patch(x,y+1);for(int u=0;u<=288;u++){assert(bore_land_sample16(&p,u,288)==bore_land_sample16(&q,u,0));seams++;}}
        }
    }
    for(int mode=0;mode<=4;mode++){int prev=0;for(int e=-100;e<=230;e++){
        int h=bore_land_relief(e,mode);assert(h>=prev&&h<=BORE_LAND_MAX);assert(h-prev<=190);if(mode==0)assert(!h);prev=h;
    }}
    assert(bore_land_relief(120,4)>bore_land_relief(120,2));
    assert(bore_land_relief(150,4)>4800);
    assert(bore_land_brush_delta(0,0,2)==2&&bore_land_brush_delta(1,1,2)==1&&bore_land_brush_delta(2,2,2)==0);
    assert(bore_land_brush_delta(2,0,2)==1&&bore_land_brush_delta(0,0,0)==2);
    assert(bore_land_walk_pace(0,256)==4);
    assert(bore_land_walk_pace(25,256)==4);
    assert(bore_land_walk_pace(26,256)==3);
    assert(bore_land_walk_pace(65,256)==2);
    assert(bore_land_walk_pace(103,256)==1);
    assert(bore_land_walk_pace(-103,256)==1);
    assert(bore_land_walk_pace(6000,256)==1);
    assert(bore_land_walk_pace(1,0)==4);
    for(int p=1;p<=4;p++){
        int ticks=0;for(int f=0;f<400;f++)ticks+=bore_land_walk_tick(p,(unsigned)f);
        assert(ticks==p*100);
        for(int d=1;d<=32;d++){
            int step=bore_land_walk_step(d,p);assert(step>=1&&step<=d);
            assert(bore_land_walk_step(-d,p)==-step);
            if(p==4)assert(step==d);
        }
    }
    printf("landscape: %d shared edge samples, %d foundation samples, %d bounded surface points; relief and brush PASS\n",seams,pads,points);
}
