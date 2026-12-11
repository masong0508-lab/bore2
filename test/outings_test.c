#include <assert.h>
#include <stdio.h>
#define OUTINGS_IMPLEMENTATION
#include "../src/outings.h"
int main(void){
    assert(OUT_N==120);
    const int lots[]={LOT_CAFE,LOT_LIBRARY,LOT_GYM,LOT_POOL,LOT_CINEMA,LOT_FARM,LOT_PARK,LOT_ARCADE,LOT_GALLERY,LOT_HOTEL,LOT_SCHOOL,LOT_OBS};
    unsigned kinds=0,poses=0;int progress_cases=0;
    for(int g=0;g<SC_VENUE_COUNT;g++){
        assert(outing_group(lots[g],0)==g&&outing_group(lots[g],1)==-1);
        for(int k=0;k<10;k++){
            int id=g*2+(k%2)+(k/2)*24;const Outing *o=outing_get(id);assert(o&&o->title&&o->desc&&o->done);kinds|=1u<<o->kind;
            assert(o->duration>=300&&o->duration<=720&&o->from<o->to&&o->to<=24);
            assert(!outing_is_open(o,o->from*60-1)&&outing_is_open(o,o->from*60));
            assert(outing_is_open(o,o->to*60-1)&&!outing_is_open(o,o->to*60));
            assert(outing_check(id,g,o->age,o->from*60,o->fee,o->energy+8,0)==OUT_OK);
            assert(outing_check(id,g,-1,o->from*60,100,100,0)==OUT_AGE);
            assert(outing_check(id,g,o->age,o->to*60,100,100,0)==OUT_CLOSED);
            if(o->fee)assert(outing_check(id,g,o->age,o->from*60,o->fee-1,100,0)==OUT_MONEY);
            assert(outing_check(id,g,o->age,o->from*60,100,o->energy+7,0)==OUT_TIRED);
            assert(outing_check(id,g,o->age,o->from*60,100,100,1)==OUT_BUSY);
            assert(outing_check(id,(g+1)%SC_VENUE_COUNT,o->age,o->from*60,100,100,0)==OUT_NO_VENUE);
            assert(!outing_complete(id,g,1)&&!outing_complete(id,-1,0)&&outing_complete(id,g,0));
            int pose=outing_task(id);assert(pose>BT_IDLE&&pose<BT_N);poses|=1u<<pose;
            assert(outing_progress(id,o->duration+1)==0&&outing_progress(id,-1)==100);
            int previous=0;
            for(int left=o->duration;left>=0;left--){
                int percent=outing_progress(id,left);
                assert(percent==(o->duration-left)*100/o->duration&&percent>=previous&&percent<=100);
                previous=percent;progress_cases++;
            }
        }
    }
    assert(kinds==7);assert(!outing_get(-1)&&!outing_get(OUT_N));
    assert(outing_task(-1)==BT_IDLE&&outing_task(OUT_N)==BT_IDLE&&outing_progress(-1,0)==-1);
    assert(outing_task(0)==BT_EAT&&outing_task(1)==BT_COOK&&outing_task(4)==BT_EXERCISE);
    assert(outing_task(14)==BT_GAME&&outing_task(16)==BT_CRAFT&&outing_task(18)==BT_RELAX);
    assert(outing_task(2)==BT_READ&&outing_task(13)==BT_WORK&&outing_task(17)==BT_TALK);
    assert(poses==((1u<<BT_EAT)|(1u<<BT_COOK)|(1u<<BT_WORK)|(1u<<BT_READ)|(1u<<BT_TALK)|(1u<<BT_EXERCISE)|(1u<<BT_GAME)|(1u<<BT_CRAFT)|(1u<<BT_RELAX)));
    printf("All 120 local outings: eligibility, completion, nine activity poses and %d progress cases PASS\\n",progress_cases);return 0;
}
