/* The first two bytes after the native moved-townies mask distinguish
 * main's version-57 peer history from the older transfer candidate.
 * A historical candidate's BL packet length cannot equal 'P'|'E'<<8.
 * Only v57/v58 can contain the historical candidate representation. */
#ifndef BORE2_LEGACY_PEER_TAIL_H
#define BORE2_LEGACY_PEER_TAIL_H
#include "native_life.h"
#include "save.h"
#include "mcard.h"
static inline int legacy_peer_read(BorePeerMeeting *meetings,unsigned clock,int version){
    memset(meetings,0,sizeof(BorePeerMeeting)*BORE_PEER_SLOTS);
    if(version<57)return 0;
    unsigned char data[BORE_PEER_SAVE_BYTES]={0};
    ld_n(data,2);
    if(!mcard_rok()){ld_fail();return -1;}
    if(data[0]=='P'&&data[1]=='E'){
        ld_n(data+2,sizeof data-2);
        if(!mcard_rok()||!bore_peer_unpack(meetings,clock,data,sizeof data)){ld_fail();return -1;}
        return 0;
    }
    unsigned n=(unsigned)data[0]|((unsigned)data[1]<<8);
    if(version<=58&&n>=10&&n<=256)return (int)n;
    ld_fail();return -1;
}
#endif
