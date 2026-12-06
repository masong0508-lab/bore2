/* Shared settlement lookup: preserve first matching town in original ID order. */
#pragma once
#include "bigmap.h"

/* Sort only the small index; the saved town list and random sequence stay intact. */
static inline int bore_settle_index(const Settle *sets,u8 *order,int n){
    int max_r=0;
    for(int i=0;i<n;i++){
        if(sets[i].r>max_r)max_r=sets[i].r;
        int p=i;
        while(p>0&&sets[order[p-1]].x>sets[i].x){order[p]=order[p-1];p--;}
        order[p]=(u8)i;
    }
    return max_r;
}

static inline int bore_settle_at(const Settle *sets,const u8 *order,int n,int max_r,
                                 int bx,int by,unsigned *probes){
    if(bx < -255||by < -255||bx > BM_N+255||by > BM_N+255)return 255;
    int lo=0,hi=n,best=255;
    while(lo<hi){
        int mid=lo+(hi-lo)/2;
        if(probes)(*probes)++;
        if((int)sets[order[mid]].x<bx-max_r)lo=mid+1;else hi=mid;
    }
    for(int p=lo;p<n;p++){
        int i=order[p];const Settle *s=&sets[i];
        if(probes)(*probes)++;
        if((int)s->x>bx+max_r)break;
        if(i>=best)continue;
        int dx=bx-s->x,dy=by-s->y,r=s->r;
        if(dx < -r||dx>r||dy < -r||dy>r)continue;
        if(dx*dx+dy*dy<=r*r){best=i;if(!i)break;}
    }
    return best;
}
