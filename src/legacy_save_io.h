/* Versioned append-only save section. Old worlds have no archive bytes.
 * Never change the ordinary game fields to add legacy history. */
#ifndef BORE2_LEGACY_SAVE_IO_H
#define BORE2_LEGACY_SAVE_IO_H
#include "legacy_archive.h"
#include "save.h"
static inline void legacy_archive_write(const LtArchive*a){
    if(!a->present)return;
    uint8_t packet[LT_MAX];
    int n=legacy_archive_encode(a,packet,sizeof packet);
    sv_u16(n);
    if(n)sv_n(packet,n);
}
static inline int legacy_archive_read(LtArchive*a,int version){
    if(version<SAVE_LEGACY_VERSION){legacy_archive_clear(a);return 1;}
    uint8_t packet[LT_MAX]={0};
    int n=ld_u16();
    if(n<10||n>LT_MAX){ld_fail();return 0;}
    ld_n(packet,n);
    if(!legacy_archive_decode(a,packet,(size_t)n)){ld_fail();return 0;}
    return 1;
}
#endif
