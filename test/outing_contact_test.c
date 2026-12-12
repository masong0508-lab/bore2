/* Exercise the real console completion hook, including unbuilt street actors. */
#include <assert.h>
#include "../src/citizens.c"

Sim sims[MAX_SIMS];
int player, nsims, world_zone, pop_nper;
int world_wbx, world_wby, pop_nplace=2;
Place pop_place[2];
u8 floorMap[MH][MW];
static int blocked;
int world_walkable(int x,int y){(void)x;(void)y;return !blocked;}
static Per roster[5];
static int duty[5];
int pop_where(int pid,int *place){*place=1;return duty[pid];}
Per *pop_per=roster;
static int seen, friend_events, encounters;
static char note[32];
static int notifications;
void pop_know(int pid){assert(pid>=0&&pid<pop_nper);}
void pop_seen(int pid){seen=pid;}
const char *pop_first(int pid,char *out){return strcpy(out,pid==1?"KAI":"MIA");}
void sim_note(const char *s){assert(strlen(s)<sizeof note);notifications++;strcpy(note,s);}
void wants_event(Sim *s,int kind,int value){
    assert(s==&sims[player]&&value==0);
    if(kind==W_NEIGHBOR)encounters++;
    if(kind==W_TOWNFRIEND)friend_events++;
}
static void add(int slot,int pid,int x,int rel){
    roster[pid]=(Per){.seed=100+pid,.rel=rel,.slot=MAIN0+slot};
    duty[pid]=AT_OUT;
    cits[MAIN0+slot]=(Cit){.pid=pid,.seed=100+pid,.mplace=1,.zone=ZONE_CITY,.mode=CM_WALK,.stage=AG_ADULT,
                            .x=x*TILE,.z=-4*TILE,.rel=rel};
}
int main(void){
    // Use the game's formatter. Precision must consume the string argument
    // before the price or hours are read by the next conversion.
    char label[24];
    snprintf(label,sizeof label,"%.17s $%d","Neighborhood reading",25);
    assert(!strcmp(label,"Neighborhood read $25"));
    snprintf(label,sizeof label,"%.13s %02d-%02d","Library volunteer",9,18);
    assert(!strcmp(label,"Library volun 09-18"));
    assert(snprintf(label,5,"%.0s%.12s","omit","ABCDE")==5&&!strcmp(label,"ABCD"));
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
    world_zone=ZONE_CITY;
    // A community session gives the one player reward and lets two
    // residents meet, independently of streaming slot or avatar creation.
    memset(peer_meetings,0,sizeof peer_meetings);
    add(0,2,15,15);add(1,1,17,21);
    notifications=0;
    cfr=64;
    citizens_outing_contact(16,4,6);
    assert(roster[1].rel==27 && roster[2].rel==15 && seen==1);
    assert(notifications==1 && strstr(note,"KAI +6") && strstr(note,"MET MIA"));
    assert(!cits[MAIN0+1].say_t);
    assert(bore_peer_recent(peer_meetings,101,102,10)==1);
    citizens_outing_contact(16,4,6);
    assert(bore_peer_recent(peer_meetings,101,102,10)==1);
    cfr=320;
    citizens_outing_contact(16,4,3);
    assert(bore_peer_recent(peer_meetings,101,102,10)==1);
    citizens_outing_contact(16,4,6);
    assert(bore_peer_recent(peer_meetings,101,102,18)==2);
    assert(strstr(note,"KAI +6") && strstr(note,"MIA AGAIN"));
    memset(peer_meetings,0,sizeof peer_meetings);
    cits[MAIN0].vanish=1;
    citizens_outing_contact(16,4,6);
    for(int k=0;k<BORE_PEER_SLOTS;k++)assert(!peer_meetings[k].stamp);
    // A full player bond doesn't bar the guest's own acquaintances.
    add(0,2,15,0);add(1,1,16,15);add(2,3,14,100);
    bore_peer_met(peer_meetings,101,103,0);
    citizens_outing_contact(16,4,6);
    assert(bore_peer_recent(peer_meetings,101,103,18)==2);
    assert(roster[3].rel==100&&roster[2].rel==0&&seen==1);
    // Pair still cooling down. Another local can meet our guest instead.
    cfr=14*32;
    citizens_outing_contact(16,4,6);
    assert(bore_peer_recent(peer_meetings,101,102,22)==1);
    unsigned char save[BORE_PEER_SAVE_BYTES];
    bore_peer_pack(peer_meetings,14,save);
    assert(bore_peer_unpack(peer_meetings,0,save,sizeof save));
    // No introduction from a stale slot or a friend who is gone. A real
    // contact's current feelings take precedence over the streamed copy.
    Cit *stranger=&cits[MAIN0];
    assert(mutual_contact(stranger)==1);
    cits[MAIN0+1].rel=-1;
    assert(mutual_contact(stranger)==-1);
    roster[1].slot=255;roster[1].flags=PF_GONE;
    assert(mutual_contact(stranger)==-1);
    roster[1].flags=0;
    int mutual=mutual_contact(stranger);
    assert(mutual==1);
    meet(stranger);introduced_chat(stranger,mutual);
    assert(stranger->rel==2&&!strcmp(stranger->say,"KAI? I KNOW THEM TOO!")&&roster[2].met);
    stranger->rel=0;
    assert(mutual_contact(stranger)==-1);
    pie_c=MAIN0;citizens_pie_close();assert(pie_c==-1);
    duty[1]=AT_WORK;duty[2]=AT_SLEEP;
    assert(!citizens_outing_contact(16,4,6));
    duty[1]=AT_SCHOOL;
    assert(!citizens_outing_contact(16,4,3));
    pop_place[1].bx=1;
    assert(!citizens_outing_contact(16,4,6));
    pop_place[1].bx=0;
    assert(citizens_outing_contact(16,4,6));
    cits[MAIN0+1].mplace=2;
    assert(!citizens_outing_contact(16,4,6));
    // The action prompt follows the actual target, including changes of
    // name or action. No prompt is retained when the resident leaves.
    nsims=1;
    cur=MAIN0+1;
    strcpy(cits[cur].first,"KAI");
    assert(!strcmp(citizens_hint(),"TALK TO KAI"));
    cur=MAIN0+2;
    strcpy(cits[cur].first,"ABCDEFGHIJK");
    assert(!strcmp(citizens_hint(),"TALK TO ABCDEFGHIJK"));
    cits[cur].mode=CM_SLEEP;
    assert(!strcmp(citizens_hint(),"WAKE ABCDEFGHIJK"));
    cur=-1;
    assert(!*citizens_hint());
    // Familiar walkers can pause in passing, but only on their own time
    // and on a clear stretch of pavement. No player award for watching.
    add(0,2,15,0);add(1,1,16,15);
    memset(floorMap,FL_GRASS,sizeof floorMap);
    sims[0].x=15*TILE;sims[0].z=-4*TILE;
    u8 nearby[]={MAIN0,MAIN0+1};
    Cit *a=&cits[MAIN0],*b=&cits[MAIN0+1];
    int prior=encounters;
    duty[1]=AT_WORK;
    for(int slot=8;slot<64;slot++)ambient_encounter(nearby,2,32*slot);
    assert(a->mode==CM_WALK&&b->mode==CM_WALK);
    duty[1]=AT_OUT;blocked=1;
    for(int slot=64;slot<128;slot++)ambient_encounter(nearby,2,32*slot);
    assert(!a->say_t&&!b->say_t);
    blocked=0;
    for(int slot=128;slot<192&&!a->say_t;slot++)ambient_encounter(nearby,2,32*slot);
    assert(a->mode==CM_IDLE&&b->mode==CM_IDLE&&a->say_t&&b->say_t==a->say_t);
    assert(((a->yaw-b->yaw)&4095)==2048&&bore_peer_bond(peer_meetings,101,102)==2);
    assert(a->rel==0&&b->rel==15&&encounters==prior);
    puts("Outings: single result, friend milestone, capped gains and named prompts passed");
}
