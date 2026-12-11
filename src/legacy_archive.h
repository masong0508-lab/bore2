/* A world's original imported founder, retained as historical data.
 * A source resident UID is not a destination resident UID. Keep this
 * record in the world's history, not attached to a reusable sim slot.
 * This module neither changes live stats nor grants rewards. */
#ifndef BORE2_LEGACY_ARCHIVE_H
#define BORE2_LEGACY_ARCHIVE_H
#include "legacy_transfer.h"
enum { LT_ARCHIVE_MAX=8 };
typedef struct {
    LtRecord record; uint8_t present,extra_count;
    LtRecord extra[LT_ARCHIVE_MAX-1];
} LtArchive;

static inline void legacy_archive_clear(LtArchive*a){
    memset(a,0,sizeof *a);
}
static inline int legacy_archive_keep(LtArchive*a,const LtRecord*r){
    if(!lt_valid(r))return 0;
    a->record=*r;a->present=1;a->extra_count=0;
    memset(a->extra,0,sizeof a->extra);
    return 1;
}
static inline int legacy_archive_count(const LtArchive*a){
    return a->present&&a->extra_count<LT_ARCHIVE_MAX?1+a->extra_count:0;
}
static inline const LtRecord* legacy_archive_at(const LtArchive*a,int i){
    if(i<0||i>=legacy_archive_count(a))return 0;
    return i?&a->extra[i-1]:&a->record;
}
/* The first wire version has no stable original resident ID. Treat an
   identical name, age stage, look and persona as a possible duplicate,
   even when statistics differ. Never claim this is unique provenance. */
static inline int legacy_same_identity(const LtRecord*a,const LtRecord*b){
    return a->stage==b->stage&&a->asp==b->asp&&a->ltw==b->ltw&&
           !memcmp(a->first,b->first,LT_NAME)&&!memcmp(a->last,b->last,LT_NAME)&&
           !memcmp(a->traits,b->traits,5)&&!memcmp(a->look,b->look,LT_LOOK_N);
}
static inline int legacy_archive_can_add(const LtArchive*a,const LtRecord*r){
    if(!lt_valid(r)||legacy_archive_count(a)>=LT_ARCHIVE_MAX)return 0;
    for(int i=0;i<legacy_archive_count(a);i++)
        if(legacy_same_identity(legacy_archive_at(a,i),r))return 0;
    return 1;
}
static inline int legacy_archive_add(LtArchive*a,const LtRecord*r){
    if(!legacy_archive_can_add(a,r))return 0;
    if(!a->present)return legacy_archive_keep(a,r);
    a->extra[a->extra_count++]=*r;return 1;
}
static inline int legacy_archive_encode(const LtArchive*a,uint8_t*out,size_t cap){
    if(!a->present)return 0;
    return lt_encode(&a->record,out,cap);
}
/* Failure leaves the previous archive unchanged. No partial replacement. */
static inline int legacy_archive_decode(LtArchive*a,const uint8_t*b,size_t n){
    LtRecord candidate;
    if(!n){legacy_archive_clear(a);return 1;}
    if(!lt_decode(b,n,&candidate))return 0;
    return legacy_archive_keep(a,&candidate);
}
#endif
