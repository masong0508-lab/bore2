/* Exercise the real console completion hook, including unbuilt street actors. */
#include <assert.h>
#include "../src/citizens.c"

Sim sims[MAX_SIMS];
int player, world_zone, pop_nper;
static Per roster[5];
Per *pop_per=roster;
static int seen, friend_events, encounters;
static char note[32];
void pop_know(int pid){assert(pid>=0&&pid<pop_nper);}
void pop_seen(int pid){seen=pid;}
const char *pop_first(int pid,char *out){return strcpy(out,pid==1?"KAI":"MIA");}
void sim_note(const char *s){assert(strlen(s)<sizeof note);strcpy(note,s);}
void wants_event(Sim *s,int kind,int value){
    assert(s==&sims[player]&&value==0);
    if(kind==W_NEIGHBOR)encounters++;
    if(kind==W_TOWNFRIEND)friend_events++;
}
static void add(int slot,int pid,int x,int rel){
    roster[pid].rel=rel;
    cits[MAIN0+slot]=(Cit){.pid=pid,.zone=ZONE_CITY,.mode=CM_WALK,.stage=AG_ADULT,
                            .x=x*TILE,.z=-4*TILE,.rel=rel};
}
int main(void){
    world_zone=ZONE_CITY;pop_nper=5;
    add(0,2,15,12);add(1,1,17,48);add(2,3,18,90);add(3,4,16,70);
    cits[MAIN0+3].vanish=1;
    citizens_outing_contact(16,4,3);
    assert(seen==1&&roster[1].met&&roster[1].rel==51&&roster[2].rel==12);
    assert(encounters==1&&friend_events==1&&strstr(note,"NEW FRIEND")&&strstr(note,"KAI +3"));
    cits[MAIN0+1].rel=roster[1].rel=98;
    citizens_outing_contact(16,4,6);
    assert(roster[1].rel==100&&friend_events==1&&strstr(note,"KAI +2"));
    citizens_outing_contact(16,4,6);
    assert(seen==2&&roster[2].rel==18&&strstr(note,"MIA +6"));
    roster[2].flags=PF_GONE;
    citizens_outing_contact(16,4,6);
    assert(encounters==3&&!roster[3].met&&!roster[4].met);
    roster[2].flags=0;
    citizens_outing_contact(16,4,0);
    world_zone=ZONE_HOME;
    citizens_outing_contact(16,4,6);
    assert(encounters==3);
    puts("Outings: same-block resident, friend milestone, persisted and capped gains passed");
}
