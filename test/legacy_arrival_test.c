/* Test the production arrival planner against an independent exhaustive
 * tile search and occupied-UID bitmap. No renderer or save hardware. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "legacy_arrival.h"
#define W 16
#define H 16
static unsigned seed=0x424f5245;
static unsigned rnd(void){seed=seed*1664525u+1013904223u;return seed>>8;}
static uint8_t grid[3][H][W];
static int clear(int l,int x,int y){assert(l>=0&&l<3&&x>=1&&x<W-1&&y>=1&&y<H-1);return grid[l][y][x];}
static int reference(const LegacyResident*r,int n,int player,int birth,int uid_start,const uint8_t*parents,LegacyArrival*out){
    if(n+birth>=8)return 0;
    unsigned char ids[256]={0};
    for(int i=0;i<n;i++){ids[r[i].uid]=ids[r[i].par[0]]=ids[r[i].par[1]]=ids[r[i].partner]=1;}
    if(birth)ids[parents[0]]=ids[parents[1]]=1;
    int uid=uid_start?uid_start:1;
    while(ids[uid]){if(++uid==256)uid=1;}
    int best=100000,l=r[player].lvl;
    for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
        int d=abs(y-r[player].y)+abs(x-r[player].x);
        if(d<1||d>4||!grid[l][y][x])continue;
        int busy=0;for(int i=0;i<n;i++)if(r[i].lvl==l&&r[i].x==x&&r[i].y==y)busy=1;
        int key=d*1024+y*32+(x<r[player].x);
        if(!busy&&key<best){best=key;*out=(LegacyArrival){x,y,(uint8_t)uid};}
    }
    return best!=100000;
}
int main(void){
    int success=0,refused=0;
    for(int trial=0;trial<4096;trial++){
        LegacyResident r[8]={0},before[8];
        int n=1+(int)(rnd()%8),p=(int)(rnd()%n),birth=(int)(rnd()&1),uid=(int)(rnd()%256);
        uint8_t parents[2]={(uint8_t)rnd(),(uint8_t)rnd()};
        for(int i=0;i<n;i++)r[i]=(LegacyResident){(int)(rnd()%W),(int)(rnd()%H),(int)(rnd()%3),(uint8_t)rnd(),{(uint8_t)rnd(),(uint8_t)rnd()},(uint8_t)rnd()};
        memcpy(before,r,sizeof r);
        for(int l=0;l<3;l++)for(int y=0;y<H;y++)for(int x=0;x<W;x++)grid[l][y][x]=(uint8_t)(trial%7!=0&&(rnd()%5)<2);
        LegacyArrival a={-1,-1,0},b=a;
        int got=legacy_arrival(r,n,p,8,birth,W,H,uid,parents,clear,&a),want=reference(r,n,p,birth,uid,parents,&b);
        assert(got==want&&!memcmp(r,before,sizeof r));
        if(got){assert(a.x==b.x&&a.y==b.y&&a.uid==b.uid);success++;}
        else{assert(a.x==-1&&a.y==-1&&!a.uid);refused++;}
    }
    memset(grid,1,sizeof grid);
    LegacyResident r[2]={{8,8,0,255,{1,2},3},{8,7,0,4,{5,6},7}};
    uint8_t parents[2]={8,9};LegacyArrival a;
    assert(legacy_arrival(r,2,0,8,1,W,H,255,parents,clear,&a));
    assert(a.uid==10&&a.x==9&&a.y==8);
    assert(!legacy_arrival(r,2,0,3,1,W,H,255,parents,clear,&a));
    assert(!legacy_arrival(r,2,2,8,0,W,H,255,parents,clear,&a));
    printf("4096 independent arrival comparisons (%d placed, %d refused); UID wrap and reserved birth passed\n",success,refused);
}
