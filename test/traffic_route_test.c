#include <assert.h>
#include <stdio.h>
#include "traffic_route.h"
static unsigned char edges(void *ctx,int node){return ((unsigned char *)ctx)[node];}
static void link(unsigned char *g,int n,int d){
    int m=bore_route_neighbor(n,d);assert(m>=0);
    g[n]|=1u<<d;g[m]|=1u<<((d+2)&3);
}
/* Independent relaxation from all goal headings, then check the chosen
 * first turn against the shortest possible continuation. */
static int reference(unsigned char *g,int start,int dir,int goal){
    if(start==goal)return -1;
    int cost[64];for(int i=0;i<64;i++)cost[i]=i/4==goal?0:1000;
    for(int pass=0;pass<64;pass++){
        int changed=0;
        for(int n=0;n<16;n++)for(int d=0;d<4;d++)for(int k=0;k<3;k++){
            int e=(d+(k==1?3:k==2?1:0))&3,m=bore_route_neighbor(n,e);
            if(m<0||!(g[n]&(1<<e)))continue;
            if(cost[n*4+d]>cost[m*4+e]+1){cost[n*4+d]=cost[m*4+e]+1;changed=1;}
        }
        if(!changed)break;
    }
    int best=1000,pick=-1;
    for(int k=0;k<3;k++){
        int d=(dir+(k==1?3:k==2?1:0))&3,n=bore_route_neighbor(start,d);
        if(n>=0&&(g[start]&(1<<d))&&cost[n*4+d]+1<best){best=cost[n*4+d]+1;pick=k;}
    }
    return pick;
}
int main(void){
    unsigned char g[16]={0};
    /* Goal east of start, but the direct road is severed. Detour south. */
    link(g,5,0);link(g,9,1);link(g,10,2);
    assert(bore_route_turn(5,1,6,edges,g)==1);
    assert(bore_route_turn(5,2,6,edges,g)==-1); /* would require U-turn */
    assert(bore_route_turn(5,1,7,edges,g)==-1);
    assert(bore_route_turn(5,1,5,edges,g)==-1);
    assert(bore_route_turn(-1,1,5,edges,g)==-1);
    assert(bore_route_turn(5,4,6,edges,g)==-1);
    unsigned seed=19373,cases=0;
    for(int trial=0;trial<128;trial++){
        for(int n=0;n<16;n++)g[n]=0;
        for(int n=0;n<16;n++)for(int d=0;d<2;d++){
            seed=seed*1664525u+1013904223u;
            if(bore_route_neighbor(n,d)>=0&&(seed>>29)<5)link(g,n,d);
        }
        for(int s=0;s<16;s++)for(int d=0;d<4;d++)for(int goal=0;goal<16;goal++){
            int actual=bore_route_turn(s,d,goal,edges,g);
            assert(actual==reference(g,s,d,goal));cases++;
        }
    }
    printf("Traffic graph: %u directed route decisions PASS\n",cases);
    return 0;
}
