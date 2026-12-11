/* A world's original imported founder, retained as historical data.
 * A source resident UID is not a destination resident UID. Keep this
 * record in the world's history, not attached to a reusable sim slot.
 * This module neither changes live stats nor grants rewards. */
#ifndef BORE2_LEGACY_ARCHIVE_H
#define BORE2_LEGACY_ARCHIVE_H
#include "legacy_transfer.h"
typedef struct { LtRecord record; uint8_t present; } LtArchive;

static inline void legacy_archive_clear(LtArchive*a){
    memset(a,0,sizeof *a);
}
static inline int legacy_archive_keep(LtArchive*a,const LtRecord*r){
    if(!lt_valid(r))return 0;
    a->record=*r;a->present=1;
    return 1;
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
