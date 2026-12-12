#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/ds_cit_routine.h"
#include "../source/ds_resident_home.h"
static int available(unsigned id,void *data){return !( *(const unsigned *)data & (1u<<(id&31)) );}
static void home_roster(void){
    DsHomeRoster homes[]={{10,10,1,1,3},{11,10,4,1,2},{12,11,6,2,4},{30,30,10,1,2}};
    unsigned used=0;
    for(unsigned id=1;id<=11;id++){
        const DsHomeRoster *h=ds_home_of(homes,4,id);
        assert(h&&id>=h->first&&id<(unsigned)h->first+h->per);
    }
    assert(!ds_home_of(homes,4,0)&&!ds_home_of(homes,4,12));
    for(unsigned slot=0;slot<3;slot++){
        unsigned id=ds_home_select(homes,4,10,10,1234,slot,available,&used);
        assert(id>=1&&id<=3&&!(used&(1u<<id)));used|=1u<<id;
        assert(ds_home_of(homes,4,id)==homes);
    }
    unsigned next=ds_home_select(homes,4,10,10,1234,9,available,&used);
    assert(next==4||next==5);
    assert(!ds_home_select(homes,4,100,100,1234,9,available,&used));
    for(unsigned seed=0;seed<200;seed++)for(unsigned slot=0;slot<24;slot++){
        unsigned a=ds_home_select(homes,4,11,10,seed,slot,available,&used);
        assert(a==ds_home_select(homes,4,11,10,seed,slot,available,&used));
        assert(a>=4&&a<=5);
        assert(ds_home_of(homes,4,a)==homes+1);
    }
    puts("Stable home ledger: unique identities, occupied homes, no unassigned residents and deterministic selection PASS");
}
int main(void) {
    home_roster();
    DsCitRoutineCache cache={0};
    for(int day=0;day<7;day++)for(int hour=0;hour<24;hour++)for(int stage=2;stage<=5;stage++) {
        int key=day*24+hour;
        for(unsigned id=1;id<=32;id++) {int want=ds_cit_activity(id,stage,hour,day);assert(ds_cit_activity_cached(&cache,(unsigned short)id,stage,key)==want);assert(ds_cit_activity_cached(&cache,(unsigned short)id,stage,key)==want);}
    }
    assert(ds_cit_activity_cached(&cache,1,2,10)==DS_CIT_SCHOOL);
    assert(ds_cit_activity_cached(&cache,1,2,5*24+10)==DS_CIT_OUT);
    assert(ds_cit_activity_cached(&cache,1,2,10)==DS_CIT_SCHOOL);
    assert(ds_cit_activity(1,2,10,0)==DS_CIT_SCHOOL);
    assert(ds_cit_activity(1,2,10,5)==DS_CIT_OUT);
    assert(ds_cit_activity(1,2,15,0)==DS_CIT_OUT);
    assert(ds_cit_activity(4,4,10,2)==DS_CIT_WORK);
    assert(ds_cit_activity(8,4,15,2)==DS_CIT_WORK);
    assert(ds_cit_activity(4,4,16,2)==DS_CIT_OUT);
    assert(ds_cit_activity(300,4,12,0)==DS_CIT_OUT);
    assert(ds_cit_activity(301,4,12,0)==DS_CIT_OUT);
    assert(ds_cit_activity(5,5,23,2)==DS_CIT_SLEEP);
    assert(strcmp(ds_cit_day_line(1,2,10,0),"School is keeping me busy.")==0);
    unsigned varied=0;
    for (unsigned id=1; id<=256; id++) for (int stage=2; stage<=5; stage++) for (int day=0; day<7; day++) {
        int previous=-1, transitions=0, out=0;
        for (int hour=0; hour<24; hour++) {
            int a=ds_cit_activity(id,stage,hour,day);
            assert(a>=DS_CIT_SLEEP && a<=DS_CIT_OUT);
            if (previous>=0 && a!=previous) transitions++;
            if (a==DS_CIT_OUT) out++;
            previous=a;
        }
        assert(transitions<=7); assert(out>0&&out<=6);
        if(day>0)for(int hour=0;hour<24;hour++)if(ds_cit_activity(id,stage,hour,day)!=ds_cit_activity(id,stage,hour,day-1)){varied++;break;}
    }
    assert(varied>1000);
    printf("Identity/day outing variation: %u differing adjacent-day schedules PASS\n",varied);
    for (int dx=-1; dx<=1; dx++) for (int dy=-1; dy<=1; dy++) {
        int n=0; for (int j=0; j<9; j++) n+=ds_cit_incoming(j,dx,dy);
        assert(n==9-(3-(dx!=0))*(3-(dy!=0)));
    }
    assert(ds_cit_in_patch(-320,639,320));
    assert(!ds_cit_in_patch(640,0,320));
    assert(!ds_cit_in_patch(0,-321,320));
    puts("DS citizen routines, weekly school/work, activity dialogue and incoming fringe passed");
    return 0;
}
