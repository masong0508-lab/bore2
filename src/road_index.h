/* Shared regional highway lookup. Preserve the original segment order for maps. */
#pragma once
#include <stdint.h>
typedef struct { uint16_t c,a,b; uint8_t vert; } BoreRoadSegment;
static inline int bore_road_key(const BoreRoadSegment *s){return s->c+(s->vert?1024:0);}
/* Insert one newly appended segment. The caller caps the table at 140. */
static inline void bore_road_insert(const BoreRoadSegment *segs,uint8_t *order,int index){
    int key=bore_road_key(&segs[index]),p=index;
    while(p>0&&bore_road_key(&segs[order[p-1]])>key){order[p]=order[p-1];p--;}
    order[p]=(uint8_t)index;
}
static inline int bore_road_has(const BoreRoadSegment *segs,const uint8_t *order,int n,
                                int bx,int by,int vert,unsigned *probes){
    if((unsigned)bx>=1024u||(unsigned)by>=1024u||(unsigned)vert>1u)return 0;
    int c=vert?bx:by,z=vert?by:bx,key=c+(vert?1024:0),lo=0,hi=n;
    while(lo<hi){
        int mid=lo+(hi-lo)/2;if(probes)(*probes)++;
        if(bore_road_key(&segs[order[mid]])<key)lo=mid+1;else hi=mid;
    }
    for(int i=lo;i<n;i++){
        const BoreRoadSegment *s=&segs[order[i]];if(probes)(*probes)++;
        if(bore_road_key(s)!=key)break;
        if(z>=s->a&&z<=s->b)return 1;
    }
    return 0;
}
