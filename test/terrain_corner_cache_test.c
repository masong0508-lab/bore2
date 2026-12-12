#include <assert.h>
#include <stdio.h>
#include "terrain_corner_cache.h"
static int exact(unsigned x,unsigned y,unsigned epoch){
    return (int)((x*1277u+y*733u+epoch*3511u)&65535u)-32768;
}
int main(void){
    BoreTerrainCornerCache c;int v;
    assert(sizeof c==4096);
    unsigned checks=0;
    for(unsigned epoch=0;epoch<8;epoch++){
        bore_corner_clear(&c);
        for(unsigned y=0;y<81;y++)for(unsigned x=0;x<81;x++){
            assert(!bore_corner_get(&c,x,y,&v));checks++;
        }
        for(unsigned oy=0;oy<50;oy+=7)for(unsigned ox=0;ox<50;ox+=7){
            for(unsigned y=oy;y<oy+32;y++)for(unsigned x=ox;x<ox+32;x++)
                bore_corner_put(&c,x,y,exact(x,y,epoch));
            for(unsigned y=oy;y<oy+32;y++)for(unsigned x=ox;x<ox+32;x++){
                assert(bore_corner_get(&c,x,y,&v)&&v==exact(x,y,epoch));checks++;
            }
            for(unsigned y=0;y<81;y++)for(unsigned x=0;x<81;x++){
                if(bore_corner_get(&c,x,y,&v))assert(v==exact(x,y,epoch));
                checks++;
            }
        }
    }
    bore_corner_clear(&c);
    bore_corner_put(&c,0,0,0x7f7f);assert(bore_corner_get(&c,0,0,&v)&&v==0x7f7f);
    bore_corner_put(&c,32,32,-32768);assert(!bore_corner_get(&c,0,0,&v));
    assert(bore_corner_get(&c,32,32,&v)&&v==-32768);
    assert(!bore_corner_get(&c,128,0,&v)&&!bore_corner_get(&c,0,128,&v));
    bore_corner_clear(&c);assert(!bore_corner_get(&c,32,32,&v));
    printf("Exact compact terrain corner cache: %u checks; 4096 bytes, full signed heights, collision and invalidation passed\n",checks);
    return 0;
}
