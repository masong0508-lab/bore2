/* Versioned append-only save section. Old worlds have no archive bytes.
 * Never change the ordinary game fields to add legacy history. */
#ifndef BORE2_LEGACY_SAVE_IO_H
#define BORE2_LEGACY_SAVE_IO_H
#include "legacy_archive.h"
#include "save.h"
#include "mcard.h"
static inline int legacy_archive_version(const LtArchive*a){
    int n=legacy_archive_count(a);
    return n>1?SAVE_LEGACY_ROSTER_VERSION:n?SAVE_LEGACY_VERSION:SAVE_WORLD_VERSION;
}
static inline void legacy_archive_write(const LtArchive*a){
    int count=legacy_archive_count(a);
    if(!count)return;
    uint8_t packet[LT_MAX];
    for(int i=0;i<count;i++){
        if(i==1)sv_u8(count-1);
        int n=lt_encode(legacy_archive_at(a,i),packet,sizeof packet);
        sv_u16(n);
        if(n)sv_n(packet,n);
    }
}
/* Stage the entire archive. A positive prefix is the already-read
   length of the older pre-PE candidate. The raw archive format is
   unchanged; only the enclosing save version advances. */
static inline int legacy_archive_read_tail(LtArchive*a,int version,int prefix){
    if(prefix<0||(prefix&&(version<57||version>58))){ld_fail();return 0;}
    if(!prefix&&version<SAVE_LEGACY_VERSION){legacy_archive_clear(a);return 1;}
    int roster=prefix?version==58:version>=SAVE_LEGACY_ROSTER_VERSION;
    LtArchive pending={0};int count=1;
    for(int i=0;i<count;i++){
        uint8_t packet[LT_MAX]={0};
        int n=!i&&prefix?prefix:ld_u16();LtRecord r;
        if(!mcard_rok()||n<10||n>LT_MAX){ld_fail();return 0;}
        ld_n(packet,n);
        if(!mcard_rok()||!lt_decode(packet,(size_t)n,&r)||!legacy_archive_add(&pending,&r)){ld_fail();return 0;}
        if(!i&&roster){
            int extra=ld_u8();
            if(!mcard_rok()||extra<1||extra>=LT_ARCHIVE_MAX){ld_fail();return 0;}
            count+=extra;
        }
    }
    *a=pending;return 1;
}
static inline int legacy_archive_read(LtArchive*a,int version){return legacy_archive_read_tail(a,version,0);}
#endif
