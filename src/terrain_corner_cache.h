/* Exact bounded terrain corner memoization for stock-memory PS1.
 * Local coordinates are 0..127. Invalidate on city/window changes.
 * A miss is not a geometry approximation: the caller computes the same
 * original height, including negative heights and the old sentinel. */
#ifndef BORE_TERRAIN_CORNER_CACHE_H
#define BORE_TERRAIN_CORNER_CACHE_H
#include <stdint.h>
#include <string.h>
enum { BORE_CORNER_SIDE=32, BORE_CORNER_SLOTS=1024 };
typedef struct { uint16_t tag[BORE_CORNER_SLOTS]; int16_t height[BORE_CORNER_SLOTS]; } BoreTerrainCornerCache;
static inline unsigned bore_corner_slot(unsigned x,unsigned y){return ((y&31u)<<5)|(x&31u);}
static inline unsigned bore_corner_tag(unsigned x,unsigned y){return (y<<7)|x;}
static inline void bore_corner_clear(BoreTerrainCornerCache*c){memset(c->tag,0xff,sizeof c->tag);}
static inline int bore_corner_get(const BoreTerrainCornerCache*c,unsigned x,unsigned y,int*out){
    if(x>=128u||y>=128u)return 0;
    unsigned i=bore_corner_slot(x,y);
    if(c->tag[i]!=bore_corner_tag(x,y))return 0;
    *out=c->height[i];return 1;
}
static inline void bore_corner_put(BoreTerrainCornerCache*c,unsigned x,unsigned y,int h){
    if(x>=128u||y>=128u)return;
    unsigned i=bore_corner_slot(x,y);
    c->height[i]=(int16_t)h;c->tag[i]=(uint16_t)bore_corner_tag(x,y);
}
#endif
