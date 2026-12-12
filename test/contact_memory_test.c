/* Run the real scheduler and population codec, comparing uninterrupted
 * play against a cold reload every night. Only the card and presentation
 * are replaced. Live actor writeback has its own save test. */
#include <assert.h>
#include "people_population_support.h"
#include "../src/pop.c"
#include "mcard.h"

static u8 card[65536];
static int pos,len;
static char note[32];
u16 bfs_q[128*128];
int aging,old_age;
void citizens_sync_relationships(void){}
void citizens_release(int slot){(void)slot;assert(0);}
void look_first_gen(u32 seed,char *name){(void)seed;strcpy(name,"TESS");}
void sim_note(const char *s){snprintf(note,sizeof note,"%s",s);}
void mcard_wput(const void *p,int n){
    assert(n>=0&&len+n<=(int)sizeof card);memcpy(card+len,p,n);len+=n;
}
void mcard_rget(void *p,int n){
    assert(n>=0&&pos+n<=len);memcpy(p,card+pos,n);pos+=n;
}
static void world(void){
    people_generate(0x5eed1234u,3,1);
    assert(pop_nper>160);
}
static void store_world(void){
    len=pos=0;pop_save();
    /* A pre-change reader uses the remainder to recover all five stages. */
    pos=8;ld_rle(bfs_q,pop_nper);
    for(int i=0;i<pop_nper;i++)assert(((u8 *)bfs_q)[i]%5==pop_per[i].stage);
}
static void reload(void){
    world();save_ver=57;pos=0;pop_load();assert(pos==len);
}
static int age_of(int p){
    int i=kn_find(p);return i>=0?kn_unseen[i]:-1;
}
static void calls(void){
    world();clock_min=12*60;clock_day=0;
    Per *q=&pop_per[0];q->stage=AG_ADULT;q->rel=70;q->met=1;q->job=0xffff;mark(chg_p,0);
    ncust=1;cust[0].pid=0;strcpy(cust[0].first,"RAYE");
    pop_know(0);pop_midnight();
    store_world();reload();
    char name[NAME_LEN];
    assert(age_of(0)==1&&!strcmp(pop_first(0,name),"RAYE"));
    assert(pop_call_friend(0)&&pop_per[0].rel==73&&age_of(0)==0);
    assert(strstr(note,"RAYE"));
    store_world();reload();
    assert(!pop_call_friend(1)&&pop_per[0].rel==73);
    pop_midnight();store_world();reload();
    assert(pop_call_friend(1)&&pop_per[0].rel==74);
    // No markers in an older v57 file. Keep the existing rebuild behavior.
    pop_kn_n=0;store_world();reload();
    assert(age_of(0)==0&&!pop_call_friend(0));
    // A newly assigned tenant must not inherit the last tenant's history.
    pop_midnight();set_person(&pop_per[0],0,AG_BABY,1);
    assert(age_of(0)==-1&&!pop_per[0].met&&!pop_custom_look(0,NULL,NULL));
}
static void long_absence(void){
    world();clock_min=12*60;clock_day=0;
    // Two equally eligible friends registered in reverse order. Even after
    // a long absence, a reload must not change who answers the next call.
    for(int p=1;p>=0;p--){
        Per *q=&pop_per[p];q->stage=AG_ADULT;q->rel=100;q->met=1;q->job=0xffff;mark(chg_p,p);
        pop_know(p);
    }
    for(int d=0;d<51;d++)pop_midnight();
    assert(age_of(0)==49&&age_of(1)==49);
    store_world();
    assert(pop_call_friend(0)&&age_of(0)==0&&age_of(1)==49);
    reload();assert(age_of(0)==49&&age_of(1)==49);
    assert(pop_call_friend(0)&&age_of(0)==0&&age_of(1)==49);
}
enum { PEOPLE=160, DAYS=7 };
typedef struct {int age,rel,rom;} Snapshot;
static Snapshot control[DAYS][PEOPLE];
static void week(int cold){
    world();
    for(int p=PEOPLE-1;p>=0;p--){
        Per *q=&pop_per[p];q->met=1;q->rel=p%3==0?-60:60;q->rom=p%4?0:25;
        pop_know(p);
    }
    for(int d=0;d<DAYS;d++){
        clock_day=d;clock_min=12*60;
        for(int p=d;p<PEOPLE;p+=19)pop_seen(p);
        pop_midnight();
        if(cold){store_world();reload();}
        assert(pop_kn_n==KN_MAX);
        for(int p=0;p<PEOPLE;p++){
            Snapshot s={age_of(p),pop_per[p].rel,pop_per[p].rom};
            if(!cold)control[d][p]=s;
            else assert(s.age==control[d][p].age&&s.rel==control[d][p].rel&&s.rom==control[d][p].rom);
        }
    }
}
int main(void){
    calls();long_absence();week(0);week(1);
    puts("Contact memory PASS: calls, texts, old cards, tenant changes and 160 residents across seven midnights");
}
