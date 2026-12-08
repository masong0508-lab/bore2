/* Cached sprites must resize with a lens change even before their next render. */
#include <assert.h>
#include "../src/crowd.c"

static int cache_failures;
static void cache_check(int yes,const char *why) {
    if(!yes){fprintf(stderr,"crowd cache FAIL: %s\n",why);cache_failures++;}
}
static int cache_overlap(int a,int b) {
    const Spr *x=&spr[a],*y=&spr[b];
    return x->shelf>=0&&y->shelf>=0&&x->cx<y->cx+y->cw&&y->cx<x->cx+x->cw&&
           x->cy<y->cy+y->ch&&y->cy<x->cy+x->ch;
}
/* The existing callers rebuild a household member's appearance or compact
 * household slots, then forget CROWD_MAX+index. A citizen or another
 * household member must never reuse pixels still owned by that slot. */
static void test_crowd_cache(void) {
    crowd_flush();
    cache_check(cell_alloc(CROWD_MAX+1,32,64),"allocate household cell");
    cache_check(cell_alloc(0,32,64),"allocate citizen cell");
    cache_check(!cache_overlap(CROWD_MAX+1,0),"citizen overwrites a household cell");
    cache_check(cell_alloc(CROWD_MAX+2,32,64),"allocate second household cell");
    cache_check(!cache_overlap(CROWD_MAX+1,CROWD_MAX+2),"household cells overwrite one another");
    cache_check(!cache_overlap(0,CROWD_MAX+2),"household cell overwrites a citizen");
    spr[CROWD_MAX+2].ok=1;spr[CROWD_MAX+2].meas=1;
    crowd_forget(CROWD_MAX+2);
    cache_check(!spr[CROWD_MAX+2].ok&&!spr[CROWD_MAX+2].meas&&spr[CROWD_MAX+2].shelf<0,
                "changed household member retains the previous appearance");

    /* More than 64 small cached citizens fit on one shelf. The 65th and
     * later entries must still reserve their pixels even when offscreen. */
    crowd_flush();
    for(int i=0;i<80;i++){
        cache_check(cell_alloc(i,4,8),"allocate narrow citizen cell");
        spr[i].ok=1;spr[i].drawn=fr;
    }
    int overlaps=0;
    for(int i=0;i<80;i++)for(int j=0;j<i;j++)overlaps+=cache_overlap(i,j);
    cache_check(!overlaps,"narrow cells overlap after the 64th allocation");
    cache_check(shelf_gap(0,4)==320,"first unoccupied narrow-cell position");

    /* Once a character is submitted in a scene it remains pinned while
     * the following crowd requests cells. Eight 160x128 cells fill VRAM. */
    crowd_flush();crowd_frame();
    const int ids[8]={CROWD_MAX+1,0,1,2,3,4,5,6};
    for(int k=0;k<8;k++){
        cache_check(cell_alloc(ids[k],160,128),"fill sprite VRAM");
        spr[ids[k]].ok=1;spr[ids[k]].drawn=fr;
    }
    cache_check(!cell_alloc(7,160,128),"full pinned VRAM must reject a replacement");
    for(int k=0;k<8;k++)cache_check(spr[ids[k]].ok&&spr[ids[k]].shelf>=0,"submitted sprite was evicted");
    crowd_frame();
    for(int k=1;k<8;k++)spr[ids[k]].drawn=fr;
    cache_check(cell_alloc(7,160,128),"unused prior-frame cell is reclaimable");
    cache_check(!spr[CROWD_MAX+1].ok,"reclaimed household cell remains marked valid");
    cache_check(spr[7].cx==0&&spr[7].cy==256,"reclaimed cell has the expected free rectangle");

    /* Independently search a pixel occupancy map for each expected gap.
     * Slot order differs from position order, with gaps and all owner ids. */
    unsigned rng=0xC001CAFEu;int gap_cases=0;
    for(int layout=0;layout<256;layout++){
        unsigned char occupied[VX1]={0};crowd_flush();
        nsh=1;sh[0].y=VY0;sh[0].h=8;
        int x=0;
        for(int n=0;n<SPR_MAX;n++){
            rng=rng*1664525u+1013904223u;x+=(int)((rng>>24)%3u)*4;
            rng=rng*1664525u+1013904223u;int w=4+(int)((rng>>24)%4u)*4;
            if(x+w>VX1)break;
            int id=(n*73+layout)%SPR_MAX;
            spr[id].shelf=0;spr[id].cx=(s16)x;spr[id].cw=(u8)w;
            for(int p=x;p<x+w;p++)occupied[p]=1;
            x+=w;
        }
        for(int w=4;w<=CELL_WMAX+4;w+=4){
            int expected=-1;
            for(int p=0;p+w<=VX1;p++){
                int free=1;for(int q=p;q<p+w;q++)if(occupied[q]){free=0;break;}
                if(free){expected=p;break;}
            }
            cache_check(shelf_gap(0,w)==expected,"first gap differs from pixel occupancy oracle");gap_cases++;
        }
    }
    crowd_flush();
    assert(!cache_failures);
    printf("crowd cache: household ownership, invalidation, narrow cells, frame pins and %d exact gap cases passed\n",gap_cases);
}

void test_crowd_projection(void) {
    assert(sizeof(Spr) == 44);  /* new lens metadata fits the former padding */
    Spr s = {.z = 4600, .focal = 230, .meas = 1,
             .mx0 = -20, .my0 = -100, .mx1 = 20, .my1 = 0};
    gfx_set_focal(230); assert(sprite_depth(&s) == 4600);
    gfx_set_focal(260); assert(sprite_depth(&s) == 5200);
    VECTOR pos = {0, 0, 4600}; Gait gait = {0}; int b[4];
    assert(want_box(&s, &pos, &gait, 4600, 160, 120, b));
    assert(b[1] <= -113 && b[2] >= 22);  /* original 100px/20px bounds grow */
    s.z = 5200; s.focal = 260;
    gfx_set_focal(230); assert(sprite_depth(&s) == 4600);
    /* Maximum GTE depth and supported focal ratio still fit the later 20.12 scale. */
    s.z = 65535; s.focal = 200; gfx_set_focal(320);
    assert(sprite_depth(&s) == 104856);
    assert((sprite_depth(&s) << 12) > 0);
    gfx_set_focal(230);
    puts("crowd projection: cached lens changes and unchanged sprite storage passed");
    test_crowd_cache();
}
