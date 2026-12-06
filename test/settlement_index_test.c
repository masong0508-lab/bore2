#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "settlement_index.h"
static unsigned state=923471u;
static unsigned rng(void){state=state*1664525u+1013904223u;return state>>8;}
static int scan(const Settle *s,int n,int x,int y,unsigned *probes){
    for(int i=0;i<n;i++){
        (*probes)++;
        int dx=x-s[i].x,dy=y-s[i].y,r=s[i].r;
        if(dx*dx+dy*dy<=r*r)return i;
    }
    return 255;
}
int main(void){
    Settle s[BM_NSET_MAX];u8 order[BM_NSET_MAX];
    unsigned fast=0,slow=0,checks=0;
    for(int world=0;world<24;world++){
        int n=world==0?0:world==1?1:BM_NSET_MAX;
        memset(s,0,sizeof s);
        for(int i=0;i<n;i++){
            s[i].x=(u16)(rng()%BM_N);s[i].y=(u16)(rng()%BM_N);s[i].r=(u8)(1+rng()%26);
        }
        if(world==2){s[0].x=512;s[0].y=512;s[0].r=5;s[1]=s[0];s[2].x=511;s[2].y=512;s[2].r=12;}
        int max=bore_settle_index(s,order,n);
        for(int i=1;i<n;i++)assert(s[order[i-1]].x<=s[order[i]].x);
        for(int q=0;q<10000;q++){
            int x=(int)(rng()%(BM_N+2))-1,y=(int)(rng()%(BM_N+2))-1;
            assert(bore_settle_at(s,order,n,max,x,y,&fast)==scan(s,n,x,y,&slow));checks++;
        }
        for(int i=0;i<n;i++)for(int d=-1;d<=1;d++){
            int x=s[i].x+s[i].r+d,y=s[i].y;
            assert(bore_settle_at(s,order,n,max,x,y,&fast)==scan(s,n,x,y,&slow));checks++;
            x=s[i].x;y=s[i].y+s[i].r+d;
            assert(bore_settle_at(s,order,n,max,x,y,&fast)==scan(s,n,x,y,&slow));checks++;
        }
        if(world==2)assert(bore_settle_at(s,order,n,max,512,512,0)==0);
    }
    assert(fast<slow/2);
    printf("Settlement index: %u exact queries, %u indexed comparisons vs %u linear comparisons\n",checks,fast,slow);
    return 0;
}
