/* Real population and acquaintance codecs with an in-memory card stream.
 * Save while the other person is still on screen, then load a fresh roster. */
#include <assert.h>
#include "../src/citizens.c"
#include "mcard.h"

u16 bfs_q[128*128];
static u8 card[4096];
static int size,cursor;
void mcard_wput(const void *src,int n){
    assert(n>=0&&size+n<=(int)sizeof card);
    memcpy(card+size,src,n);size+=n;
}
void mcard_rget(void *dest,int n){
    assert(n>=0&&cursor+n<=size);
    memcpy(dest,card+cursor,n);cursor+=n;
}
static void generate(int count){
    pop_nper=count;
    for(int p=0;p<pop_nper;p++)
        pop_per[p]=(Per){.seed=101+p,.hp=100,.slot=255,.stage=AG_ADULT};
    memset(cits,0,sizeof cits);
    for(int i=0;i<NCIT;i++)cits[i].pid=NOPID;
    memset(peer_meetings,0,sizeof peer_meetings);
}
static Cit *nearby(int p){
    int i=MAIN0+p%(NCIT-MAIN0);
    pop_per[p].slot=i;
    cits[i]=(Cit){.mode=CM_CHAT,.pid=p,.seed=pop_per[p].seed,.hp=100,.zone=ZONE_CITY,
                  .rel=pop_per[p].rel,.rom=pop_per[p].rom,.flg=pop_per[p].met?F_MET:0};
    return &cits[i];
}
static void repeated_loads(void){
    enum { PEOPLE=160, GROUP=40, CYCLES=28 };
    int expected[PEOPLE]={0};
    generate(PEOPLE);pop_known_rebuild();
    for(int cycle=0;cycle<CYCLES;cycle++){
        // Rotate four neighborhoods through the live slots. More people
        // remember the player than fit on the offscreen call list.
        for(int k=0;k<GROUP;k++){
            int p=(cycle*GROUP+k)%PEOPLE;
            Cit *c=nearby(p);
            assert(c->rel==expected[p]);
            meet(c);
            int change=p%2?5:-2;
            rel_add(c,change);expected[p]+=change;
        }
        size=cursor=0;
        pop_save();citizens_save();
        generate(PEOPLE);pop_load();citizens_load();
        assert(cursor==size);
        for(int p=0;p<PEOPLE;p++){
            assert(pop_per[p].rel==expected[p]);
            assert(pop_per[p].met==(expected[p]!=0));
        }
    }
    printf("%d live relationship updates and %d relationship reload checks PASS\n",GROUP*CYCLES,PEOPLE*CYCLES);
}
int main(void){
    generate(6);
    Cit *a=nearby(0),*b=nearby(1);
    meet(a);rel_add(a,8);
    a->rom=13;
    pop_per[1].rel=34;
    meet(b);rel_add(b,-4);
    // No changes to unrelated, recycled, or departed residents.
    nearby(2)->rel=55;pop_per[2].slot=255;
    nearby(3)->rel=66;pop_per[3].seed++;
    nearby(4)->rel=77;pop_per[4].flags=PF_GONE;
    assert(bore_peer_outing(peer_meetings,101,106,0)==BORE_PEER_INTRODUCED);
    cfr=96;
    pop_save();citizens_save();
    assert(pop_per[0].slot==MAIN0&&a->mode==CM_CHAT);
    int length=size;
    pop_save();citizens_save();
    assert(size==2*length&&!memcmp(card,card+length,length));
    generate(6);
    save_ver=57;cfr=0;
    pop_load();citizens_load();
    assert(cursor==length);
    assert(pop_per[0].met&&pop_per[0].rel==8&&pop_per[0].rom==13);
    assert(pop_per[1].met&&pop_per[1].rel==-4);
    assert(pop_kn_n==2);
    for(int p=2;p<6;p++)assert(!pop_per[p].rel&&!pop_per[p].met);
    assert(bore_peer_recent(peer_meetings,101,106,4)==-1);
    assert(bore_peer_recent(peer_meetings,101,106,5)==1);
    assert(mutual_contact(nearby(5))==0);
    repeated_loads();
    puts("Live contacts, uncredited bystanders and mutual acquaintance across save/load PASS");
}
