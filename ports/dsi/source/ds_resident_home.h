#pragma once
#include <stdint.h>
/* Resident IDs are immutable ordinal ranges assigned at world creation.
 * A streaming actor slot is only a temporary visual representation. */
typedef struct {uint16_t bx,by,first;uint8_t fam,per;} DsHomeRoster;
static inline const DsHomeRoster *ds_home_of(const DsHomeRoster *homes,int n,unsigned id){
    int lo=0,hi=n-1;
    if(!id)return 0;
    while(lo<=hi){
        int mid=(lo+hi)/2;const DsHomeRoster *h=&homes[mid];
        if(id<h->first)hi=mid-1;
        else if(id>=(unsigned)h->first+h->per)lo=mid+1;
        else return h;
    }
    return 0;
}
static inline unsigned ds_home_hash(unsigned v){
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
/* Choose only an actual roster member from this or a nearby home.
 * Prefer nearer homes, then a deterministic identity rank. No global
 * per-frame simulation, no fabricated residents in unoccupied blocks. */
static inline unsigned ds_home_select(const DsHomeRoster *homes,int n,int bx,int by,unsigned seed,unsigned visit,
                                       int (*available)(unsigned,void *),void *ctx){
    unsigned best=0,rank=0;int nearest=3;
    for(int i=0;i<n;i++){
        const DsHomeRoster *h=&homes[i];
        int x=(int)h->bx-bx,y=(int)h->by-by;
        int dist=(x<0?-x:x)+(y<0?-y:y);
        if(dist>2||dist>nearest)continue;
        for(unsigned p=0;p<h->per;p++){
            unsigned id=h->first+p;
            if(!available(id,ctx))continue;
            unsigned r=ds_home_hash(seed^id*0x9e3779b9u^visit*0x85ebca6bu);
            if(!best||dist<nearest||(dist==nearest&&r>rank)){
                nearest=dist;rank=r;best=id;
            }
        }
    }
    return best;
}
