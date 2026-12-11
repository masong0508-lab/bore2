#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../src/world_stream_models.h"

// Independent selection by lexicographic priority: collision class, gap
// (or weighted camera score), and finally the original block index.
static int reference(const unsigned char *dirty,int n,int span,int sx,int sy,int ex,int ey){
    int best=-1,rank_best=2,score_best=0x7fffffff;
    for(int i=0;i<n*n;i++)if(dirty[i]){
        int x=i%n,y=i/n;
        int d=stream_block_gap(sx,sy,x,y,span);
        int rank=d<3?0:1;
        int score=rank?d*2+stream_block_gap(ex,ey,x,y,span)*3:d;
        if(rank<rank_best||(rank==rank_best&&score<score_best)){
            best=i;rank_best=rank;score_best=score;
        }
    }
    return best;
}
static uint32_t state=0x8cb03ae1u;
static unsigned rnd(void){state=state*1664525u+1013904223u;return state>>8;}
int main(void){
    unsigned char dirty[25];unsigned checks=0;
    for(int n=1;n<=5;n++)for(int span=16;span<=18;span+=2){
        for(int trial=0;trial<8192;trial++){
            unsigned mask=trial<512?(unsigned)trial:rnd()|(rnd()<<16);
            for(int i=0;i<n*n;i++)dirty[i]=(unsigned char)((mask>>i)&1u);
            int range=n*span+32;
            int sx=(int)(rnd()%(unsigned)range)-16,sy=(int)(rnd()%(unsigned)range)-16;
            int ex=(int)(rnd()%(unsigned)range)-16,ey=(int)(rnd()%(unsigned)range)-16;
            assert(stream_pick_generation(dirty,n,span,sx,sy,ex,ey)==reference(dirty,n,span,sx,sy,ex,ey));
            checks++;
        }
    }
    for(int i=0;i<25;i++)dirty[i]=1;
    for(int y=0;y<90;y++)for(int x=0;x<90;x++){
        assert(stream_pick_generation(dirty,5,18,x,y,89-x,89-y)==(y/18)*5+x/18);
        checks++;
    }
    assert(stream_pick_generation(0,5,18,0,0,0,0)==-1);
    assert(stream_pick_generation(dirty,0,18,0,0,0,0)==-1);
    assert(stream_pick_generation(dirty,5,0,0,0,0,0)==-1);
    printf("Streaming generation: %u exact priority comparisons PASS\n",checks);
    return 0;
}
