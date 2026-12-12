#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "native_life.h"
int main(void) {
    assert(strstr(bore_context_line(BC_WORK,0,50,1,0),"WORK"));
    assert(strstr(bore_context_line(BC_SCHOOL,1,0,1,1),"SCHOOL"));
    assert(strstr(bore_context_line(BC_TRAVEL,0,0,1,2),"WAY"));
    assert(strstr(bore_context_line(BC_EAT,0,0,1,0),"MEAL"));
    assert(strstr(bore_context_line(BC_REST,0,0,1,0),"REST"));
    assert(strcmp(bore_context_line(BC_HOME,0,70,0,0),bore_context_line(BC_HOME,0,0,0,0)));
    assert(strcmp(bore_context_line(BC_OUT,0,10,0,0),bore_context_line(BC_OUT,1,10,0,0)));
    for(int a=BC_UNKNOWN;a<=BC_OUT;a++)if(a==BC_UNKNOWN||a==BC_HOME||a==BC_OUT){
        for(int tone=0;tone<4;tone++)for(unsigned v=0;v<8;v++){
            assert(!strcmp(bore_context_line(a,tone,-50,0,v),"I NEED A LITTLE SPACE"));
            assert(!strcmp(bore_context_line(a,tone,-1,0,v),"LET'S START OVER"));
            assert(strcmp(bore_context_line(a,tone,20,0,v),bore_context_line(a,tone,0,0,v)));
            assert(strcmp(bore_context_line(a,tone,20,0,v),bore_context_line(a,tone,70,0,v)));
        }
    }
    BorePeerMeeting peer[BORE_PEER_SLOTS]={{0}};
    assert(bore_peer_recent(peer,17,2,3)==0);
    bore_peer_met(peer,17,2,3);
    assert(bore_peer_recent(peer,2,17,3)==-1);
    assert(bore_peer_recent(peer,17,2,10)==-1);
    assert(bore_peer_recent(peer,2,17,11)==1);
    assert(bore_peer_recent(peer,17,3,3)==-1);
    assert(bore_peer_recent(peer,3,2,6)==-1);
    assert(bore_peer_recent(peer,17,3,7)==0);
    assert(bore_peer_recent(peer,17,3,11)==0);
    assert(bore_peer_recent(peer,99,100,3)==0);
    bore_peer_met(peer,17,3,11);
    assert(bore_peer_recent(peer,2,17,12)==-1);
    assert(bore_peer_recent(peer,2,17,15)==1);
    bore_peer_met(peer,17,2,12);
    assert(bore_peer_recent(peer,17,2,12)==-1);
    for(unsigned i=0;i<BORE_PEER_SLOTS;i++)bore_peer_met(peer,100+i,200+i,20+i);
    assert(bore_peer_recent(peer,17,2,30)==0);
    for(unsigned i=0;i<BORE_PEER_SLOTS;i++)assert(bore_peer_recent(peer,200+i,100+i,31)==1);
    memset(peer,0,sizeof peer);
    assert(bore_peer_recent(peer,100,200,32)==0);
    assert(sizeof peer==48);
    bore_peer_met(peer,12,34,100);
    bore_peer_met(peer,34,12,100); // duplicate cannot grow familiarity
    assert(bore_peer_recent(peer,12,34,108)==1);
    bore_peer_met(peer,34,12,108);
    assert(bore_peer_recent(peer,12,34,116)==2);
    bore_peer_met(peer,12,34,116);
    assert(bore_peer_recent(peer,34,12,124)==3);
    bore_peer_met(peer,12,34,124);
    assert(bore_peer_recent(peer,12,34,132)==3);
    assert(bore_peer_recent(peer,12,99,127)==-1);
    assert(bore_peer_recent(peer,12,99,128)==0);
    memset(peer,0,sizeof peer);
    bore_peer_met(peer,1,2,BORE_PEER_TIME_MASK-2u);
    assert(bore_peer_recent(peer,2,1,1u)==-1);
    assert(bore_peer_recent(peer,1,2,6u)==1);
    unsigned char record[BORE_PEER_SAVE_BYTES];
    BorePeerMeeting loaded[BORE_PEER_SLOTS];
    assert(BORE_PEER_SAVE_BYTES==40);
    memset(peer,0,sizeof peer);
    assert(bore_peer_outing(peer,17,17,0)==BORE_PEER_NONE);
    assert(bore_peer_outing(peer,17,2,0)==BORE_PEER_INTRODUCED);
    assert(bore_peer_outing(peer,17,3,1)==BORE_PEER_NONE);
    bore_peer_pack(peer,4,record);
    assert(bore_peer_unpack(loaded,0,record,sizeof record));
    assert(bore_peer_outing(loaded,2,17,3)==BORE_PEER_NONE);
    assert(bore_peer_outing(loaded,2,17,4)==BORE_PEER_REUNION);
    assert(bore_peer_recent(loaded,17,2,12)==2);
    // A few passing greetings should not immediately erase a reunion.
    for(unsigned i=0;i<4;i++)bore_peer_met(loaded,20+i,30+i,12+i*4);
    assert(bore_peer_recent(loaded,17,2,32)==2);
    assert(bore_peer_recent(loaded,20,30,32)==0);
    // A neglected relationship can still make room for new ones.
    for(unsigned i=0;i<4;i++)bore_peer_met(loaded,40+i,50+i,100+i*4);
    assert(bore_peer_recent(loaded,17,2,120)==0);
    memset(loaded,0,sizeof loaded);
    for(unsigned i=0;i<4;i++)assert(bore_peer_met(loaded,100+i,110+i,i));
    assert(bore_peer_outing(loaded,200,201,5)==BORE_PEER_NONE);
    assert(bore_peer_bond(loaded,110,100)==1&&!bore_peer_bond(loaded,200,201));
    assert(bore_peer_outing(loaded,200,201,8)==BORE_PEER_INTRODUCED);
    unsigned long save_checks=0;
    for(unsigned age=0;age<=80;age++)for(unsigned strength=1;strength<=3;strength++){
        memset(peer,0,sizeof peer);
        for(unsigned k=0;k<strength;k++)bore_peer_met(peer,0x12345678u,0xfedcba98u,100+8*k);
        unsigned slot=100+8*(strength-1)+age;
        bore_peer_pack(peer,slot,record);
        for(unsigned dest=0;dest<64;dest++){
            assert(bore_peer_unpack(loaded,dest,record,sizeof record));
            for(unsigned k=0;k<16;k++){
                assert(bore_peer_recent(peer,0xfedcba98u,0x12345678u,slot+k)==
                       bore_peer_recent(loaded,0x12345678u,0xfedcba98u,dest+k));
                assert(bore_peer_recent(peer,1,0x12345678u,slot+k)==
                       bore_peer_recent(loaded,1,0x12345678u,dest+k));
                save_checks+=2;
            }
        }
        for(int n=0;n<BORE_PEER_SAVE_BYTES;n++){
            assert(!bore_peer_unpack(loaded,0,record,n));
            assert(bore_peer_recent(loaded,0x12345678u,0xfedcba98u,10)==0);
        }
        unsigned char bad[BORE_PEER_SAVE_BYTES];memcpy(bad,record,sizeof bad);
        int occupied=0;while(occupied<BORE_PEER_SLOTS&&!(bad[4+9*occupied+8]>>6))occupied++;
        assert(occupied<BORE_PEER_SLOTS);
        memcpy(bad+4+9*((occupied+1)%BORE_PEER_SLOTS),bad+4+9*occupied,9); // duplicate the actual occupied pair
        assert(!bore_peer_unpack(loaded,0,bad,sizeof bad));
    }
    printf("Native peer save: %lu relative cooldown and familiarity checks PASS\n",save_checks);
    int sociable=0,quiet=0;
    for(unsigned a=1;a<=32;a++)for(unsigned b=1;b<=32;b++)for(unsigned slot=0;slot<32;slot++){
        int p=bore_encounter_pause(a,b,slot,0),q=bore_encounter_pause(a,b,slot,1);
        assert(p==bore_encounter_pause(b,a,slot,0));
        int ta=a&3u,tb=b&3u,rank=bore_encounter_rank(a,b,ta,tb,2);
        assert(rank==bore_encounter_rank(b,a,tb,ta,2));
        assert(rank-bore_encounter_rank(a,b,ta,tb,5)==12);
        assert(rank>=-8&&rank<=124);
        assert(!p||(p>=60&&p<=120));
        assert(!q||q==p);
        if(a==b)assert(!p&&!q);
        sociable+=p!=0;quiet+=q!=0;
    }
    assert(sociable>quiet&&quiet>0);
    printf("Townie pair decisions: %d sociable, %d quiet encounters PASS\n",sociable,quiet);
    int lines=0, poses=0;
    for(int a=-1;a<=BC_N;a++)for(int tone=0;tone<4;tone++)for(int rel=-100;rel<=100;rel+=25)for(int ask=0;ask<2;ask++)for(unsigned n=0;n<8;n++){
        const char *s=bore_context_line(a,tone,rel,ask,n);
        assert(s && *s && strlen(s)<=39);lines++;
    }
    assert(bore_task_active(BT_EAT,0,0,0,0));
    assert(!bore_task_active(BT_EAT,1,0,0,0));
    assert(!bore_task_active(BT_EAT,0,1,0,0));
    assert(!bore_task_active(BT_EAT,0,0,1,0));
    assert(!bore_task_active(BT_EAT,0,0,0,1));
    assert(!bore_task_active(BT_IDLE,0,0,0,0));
    assert(!bore_task_active(99,0,0,0,0));
    assert(bore_task_phase(0,0)==0 && bore_task_phase(15,0)==0 && bore_task_phase(16,0)==1);
    assert(bore_task_phase(0,1)!=bore_task_phase(0,0));
    for(int task=BT_EAT;task<BT_N;task++)for(unsigned phase=0;phase<2;phase++)for(int side=0;side<2;side++){
        BoreArm arm=bore_task_arm(task,phase,side);
        assert(arm.swing>=-1250&&arm.swing<=0&&arm.elbow>=-1100&&arm.elbow<=0);
        assert(arm.lift>=0&&arm.lift<=90&&arm.reach>=0&&arm.reach<=130);poses++;
    }
    BoreArm a=bore_task_arm(BT_EAT,0,1),b=bore_task_arm(BT_EAT,1,1),left=bore_task_arm(BT_EAT,1,0);
    assert(b.lift>a.lift&&b.reach>a.reach&&b.lift>left.lift);
    assert(bore_task_arm(BT_READ,0,0).swing==bore_task_arm(BT_READ,0,1).swing);
    assert(bore_task_arm(BT_COOK,0,0).reach!=bore_task_arm(BT_COOK,1,0).reach);
    assert(bore_task_arm(BT_IDLE,0,0).lift==0);
    printf("Native life: %d bounded context replies; %d activity-arm samples; motion and pose gates PASS\n",lines,poses);
}
