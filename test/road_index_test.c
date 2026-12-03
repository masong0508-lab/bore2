#include <assert.h>
#include <stdio.h>
#include "road_index.h"
#define N 140
static unsigned state=104729u;
static unsigned rng(void){state=state*1664525u+1013904223u;return state>>8;}
static int linear(const BoreRoadSegment *s,int n,int x,int y,int v,unsigned *checks){
    for(int i=0;i<n;i++){
        (*checks)++;
        if(s[i].vert==v&&s[i].c==(v?x:y)&&(v?y:x)>=s[i].a&&(v?y:x)<=s[i].b)return 1;
    }
    return 0;
}
int main(void){
    BoreRoadSegment s[N];uint8_t order[N];unsigned indexed=0,baseline=0,queries=0;
    for(int world=0;world<20;world++){
        int n=world==0?0:world==1?1:N;
        for(int i=0;i<n;i++){
            int a=rng()%1024,b=rng()%1024,c=world==2?512:rng()%1024;
            s[i]=(BoreRoadSegment){(uint16_t)c,(uint16_t)(a<b?a:b),(uint16_t)(a>b?a:b),(uint8_t)(rng()&1u)};
            bore_road_insert(s,order,i);
            for(int k=1;k<=i;k++)assert(bore_road_key(&s[order[k-1]])<=bore_road_key(&s[order[k]]));
        }
        for(int i=0;i<12000;i++){
            int x=(int)(rng()%1026)-1,y=(int)(rng()%1026)-1,v=rng()&1u;
            assert(bore_road_has(s,order,n,x,y,v,&indexed)==linear(s,n,x,y,v,&baseline));queries++;
        }
        for(int i=0;i<n;i++)for(int j=-1;j<=1;j++)for(int end=0;end<2;end++){
            int z=(end?s[i].b:s[i].a)+j,v=s[i].vert,x=v?s[i].c:z,y=v?z:s[i].c;
            assert(bore_road_has(s,order,n,x,y,v,&indexed)==linear(s,n,x,y,v,&baseline));queries++;
        }
    }
    assert(indexed<baseline/3);
    printf("Road index: %u equivalent queries, %u indexed comparisons vs %u linear comparisons\n",queries,indexed,baseline);
    return 0;
}
