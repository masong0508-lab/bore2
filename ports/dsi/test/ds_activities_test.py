#!/usr/bin/env python3
"""Use the DS gameplay functions directly, including furniture arrival and food decay."""
import re
from ds_sim_fixture import ROOT, fixture, function, compile_run

source = (ROOT/'ports/dsi/source/main.c').read_text()
code = fixture().replace('static void dog_step(int f){(void)f;}', 'static void dog_step(int f);')
code = code.replace('static void pet_open(void){}', 'static void pet_open(void);')
code += '''
#include "ds_menu.h"
#include "music_library.h"
static void pet_begin(int creating){(void)creating;popup=9;}
static void pet_message(const char *p,const char *s){(void)p;(void)s;}
#define JOBN 6
static int trg_mp[SIM_MAX],mus_ok,mus_n,mus_cur,juke_archive,area_context,msg_t;
static void trg_ev(int e,int n){trg_evi(ctl,e,n);}
'''
code += re.search(r'^typedef struct .*\} Life;', source, re.M)[0] + '\nstatic Life life[SIM_MAX];\n'
code += re.search(r'^static struct .* dog;', source, re.M)[0] + '\n'
code += source[source.index('static const char *const JOBNM'):source.index('static const char *const WNM')]
code += '\n'.join(function(source,n) for n in (
    'social_progress','household_social',
    'hit','job_rate','job_new_day','job_blocked','job_good_shift','job_take','job_work','job_choose',
    'job_touch','juke_count','juke_archive_toggle','juke_play','juke_skip','juke_page',
    'juke_touch','pet_open','pet_choose','pet_touch','dog_reset','dog_step'))
code += r'''
static void fresh(void){
    reset();memset(life,0,sizeof life);dog_have=action_sel=0;
    memset(&dog,0,sizeof dog);dog.hun=80;
}
static void career(void) {
    for (int j=0;j<JOBN;j++) {
        fresh();jobui=1;job_touch(100,32+24*j);
        CHECK(life[0].job==j+1&&!jobui,"career row maps to right job");
        dtr[0].fx[E_JOB_PAY]=1;
        int pay=job_rate(0,j,0);
        CHECK(pay>JOBPAY[j]*10,"job quote includes pay trait");
        jobui=1;job_touch(100,120);
        CHECK(!jobui&&minutes==1060&&funds==1000+pay&&life[0].shifts==1,"quoted pay and duration");
        jobui=1;job_touch(100,120);
        CHECK(jobui&&minutes==1060&&funds==1000+pay&&events[0][EV_PAYDAYS]==1,"no double shift");
        job_touch(100,144);job_touch(100,144);
        CHECK(jobui==2&&!action_sel&&life[0].job==j+1,"double tap cannot quit");
        job_touch(212,180);CHECK(jobui==1&&life[0].job==j+1,"back keeps job");
        job_touch(100,144);job_touch(100,118);
        CHECK(!jobui&&!life[0].job,"explicit resignation");
        job_take(j);minutes=720;job_work();
        CHECK(funds==1000+pay&&minutes==720,"switching careers does not reset day");
    }
    fresh();job_take(0);
    sims[0].act=1;sims[0].tx+=16;
    job_work();
    CHECK(minutes==700&&funds==1000&&!life[0].worked&&sims[0].act==1,"do not skip a queued action to work");
    sims[0].act=-1;sims[0].act_left=30;
    job_work();
    CHECK(minutes==700&&funds==1000&&sims[0].act_left==30,"finish ongoing activity before work");
    sims[0].act_left=0;o_need=3;o_rt=1;
    job_work();
    CHECK(minutes==700&&life[0].shifts==1&&sims[0].need[0]==55,"only the worker did a real-time shift");
    CHECK(sims[1].need[0]==90&&sims[1].need[2]==90,"roommates do not lose six hours in real time");
    CHECK(sims[0].tx==sims[0].x&&sims[0].wx==sims[0].x,"old walking route ends on shift");
    fresh();job_take(0);minutes=2*1440+700;job_work();
    CHECK(job_blocked()!=NULL,"one shift per weekday");
    for(int i=0;i<250;i++) { minutes+=1440;job_new_day(); }
    minutes=252*1440+700;
    CHECK(job_blocked()==NULL,"old shift stamp cannot lock out day 252");
    fresh();sims[0].age=12;jobui=1;job_touch(90,32);CHECK(!life[0].job,"child cannot sign up");
    sims[0].age=13;job_touch(100,32);
    int times[]={359,360,959,960,5*1440+360,6*1440+360,7*1440+360};
    int open[]={0,1,1,0,0,0,1};
    for (int k=0;k<7;k++) { minutes=times[k];CHECK((job_blocked()==NULL)==open[k],"weekday shift window"); }
    for(int k=0;k<6;k++)sims[0].need[k]=2;
    o_rt=1;job_work();
    CHECK(minutes==times[6]&&funds==1040&&life[0].strike==1,"poor mood half pay and real time");
    CHECK(sims[0].need[0]==2,"Needs Off cannot refill very low needs during work");
    fresh();job_take(5);life[0].prog=2;job_work();
    CHECK(funds==1220&&life[0].lvl==1&&strstr(message,"$220"),"promotion includes bonus and pay");
    life[0].lvl=4;life[0].shifts=65535;minutes=1440+700;job_work();
    CHECK(life[0].shifts==65535&&life[0].prog==0&&life[0].lvl==4,"career counters stay bounded");
}
static void music(void){
    for(int size=126;size<=128;size++) {
        fresh();mus_n=size;mus_ok=1;juke_archive=0;juke=1;o_song=0;
        int seen[129]={0};
        for(int bank=0;bank<2;bank++) {
            int n=bank?74:size-74;
            CHECK(juke_count()==n&&action_sel==0,"visible count and initial focus");
            for(int k=0;k<n;k++){
                if(k&&k%5==0)juke_touch(65,180);
                juke_touch(100,50+24*(k%5));
                int id=bank?k+53:k>=52?k+75:k+1;
                CHECK(o_song==id&&action_sel==k,"touch maps to the correct song");
                if(o_song>0&&o_song<=size)seen[o_song]++;
            }
            int last=o_song,count=life_events[0][WN_SONG];
            juke_touch(100,50+24*(n%5));
            CHECK(o_song==last&&life_events[0][WN_SONG]==count,"no phantom song in empty row");
            juke_skip(1);CHECK(o_song==(bank?53:1),"skip wraps within list");
            juke_skip(-1);CHECK(o_song==last,"reverse skip wraps");
            juke_touch(148,180);CHECK(!o_song&&area_context==bank,"auto respects selected list");
            juke_touch(208,12);
        }
        for(int i=1;i<=size;i++)CHECK(seen[i]==1,"all songs appear exactly once");
    }
    mus_ok=0;o_song=0;juke_touch(100,50);CHECK(!o_song,"unavailable music bank");
}
static void pets(void){
    fresh();pet_open();CHECK(popup==9&&!dog_have,"adoption center before acquiring a dog");
    dog_have=1;dog.hun=18;LV=2;slv[0]=2;at(1,8,8);dog_reset();
    CHECK(LV==2&&dog.hun==18&&dog.x==9*16&&dog.y==8*16&&dog.tx==dog.x,"ground floor respawn preserves food");
    LV=slv[0]=0;pet_open();funds=4;pet_touch(120,122);
    CHECK(popup==4&&funds==4&&dog.hun==18,"cannot afford food");
    funds=5;pet_touch(120,122);
    CHECK(!popup&&!funds&&dog.hun==100&&life_events[0][WN_PETFEED]==1,"feed once");
    funds=20;pet_open();pet_touch(120,122);
    CHECK(popup==4&&funds==20&&life_events[0][WN_PETFEED]==1,"full dog never charged");
    pet_touch(120,98);CHECK(!popup&&sims[0].need[2]==82&&sims[0].need[1]==100,"fetch");
    for (int rt=0;rt<=1;rt++) for (int speed_id=0;speed_id<4;speed_id++) {
        fresh();dog_have=1;dog_reset();o_need=speed_id;o_rt=rt;
        int gap=ds_need_interval(o_need,o_rt);
        dog_step(gap?gap-1:500);CHECK(dog.hun==80,"no early loss");
        dog_step(gap?gap:2400);CHECK(dog.hun==(gap?79:80),"pet follows Needs and RTC");
    }
}
static void objects(void){
    for (int bowl=0;bowl<2;bowl++){
        fresh();dog_have=1;int o=put(bowl?ID_DOG_BOWL:93,3,3,0);
        start_act(&sims[0],o,-1);arrive(0);
        CHECK(bowl?(popup==4&&action_sel==2&&sims[0].act<0):juke==1,"physical item opens activity");
        CHECK(funds==1000&&dog.hun==80,"opening never spends money");
        fresh();o=put(bowl?ID_DOG_BOWL:93,3,3,0);dog_have=1;
        start_act(&sims[0],o,-1);sealed(3,3,0);arrive(0);
        CHECK(!popup&&!juke&&sims[0].act<0,"wall blocks activation");
        fresh();o=put(bowl?ID_DOG_BOWL:93,3,3,0);dog_have=1;at(1,4,3);sims[1].need[1]=3;
        CHECK((care_rank(1,o)<0)==bowl,"housemates can enjoy jukebox but never use a bowl for fun");
        start_act(&sims[1],o,-1);arrive(1);CHECK(!popup&&!juke,"housemates never open player panels");
    }
    fresh();int o=put(ID_DOG_BOWL,3,3,0);start_act(&sims[0],o,-1);arrive(0);
    CHECK(popup==9&&!dog_have&&sims[0].act<0,"empty bowl opens adoption center");
}
static void interrupted_walks(void){
    Sim *m=&sims[0];
    fresh();dog_have=1;m->tx=6*16;
    for(int t=1;t<=5;t++)step(t);
    CHECK(m->x==37&&m->wx==48,"walk is between two cell centers");
    /* Continue restores the exact position but clears old destinations. */
    m->tx=m->wx=m->x;m->ty=m->wy=m->y;
    step(6);CHECK(m->x==37,"idle Continue preserves the saved position");
    start_act(m,put(ID_DOG_BOWL,6,3,0),-1);
    step(7);CHECK(m->x==36&&m->wx==32,"first new command walks back to center without warping");
    for(int t=8;t<100&&!popup;t++)step(t);
    CHECK(popup==4&&action_sel==2&&m->x==80&&funds==1000,"after Continue the new command reaches Rex's bowl");

    fresh();dog_have=1;start_act(m,put(ID_DOG_BOWL,2,8,0),-1);
    for(int t=1;t<=11;t++)step(t);
    obj_delete(0);
    CHECK(m->y==59&&m->wy==59&&m->act<0,"removing a bowl interrupts the walk partway");
    start_act(m,put(93,2,8,0),-1);
    for(int t=12;t<120&&!juke;t++)step(t);
    CHECK(juke&&!popup&&m->y==112,"a new jukebox order works after interrupted movement");

    fresh();at(0,-1,3);m->x=m->wx=-11;m->tx=-3*16;
    step(1);CHECK(m->x==-12&&m->wx==-16,"negative street coordinates round to the containing cell");
    for(int t=2;t<=80;t++)step(t);
    CHECK(m->x==-48&&m->y==48,"street walking resumes");

    fresh();m->x=m->wx=37;m->tx=5*16;sealed(2,3,0);
    for(int t=1;t<=60;t++)step(t);
    CHECK(m->x==32&&m->tx==32&&strstr(message,"Cannot get there"),"new walls block the replanned route");
    fresh();m->x=m->wx=37;m->tx=5*16;put(11,2,3,0);
    step(1);CHECK(m->x==38&&m->wx==48,"new furniture blocks the nearer center, use the open end of this step");
    fresh();m->x=m->wx=37;m->tx=5*16;put(11,2,3,0);vwl[3][3]=1;
    step(1);CHECK(m->x==37&&m->tx==37,"blocked center does not permit crossing a new wall");
    fresh();slv[0]=1;m->x=m->wx=37;m->tx=5*16;uflr[0][3][2]=uflr[0][3][3]=0;
    step(1);CHECK(m->x==37&&m->tx==37,"missing upper floor blocks both step endpoints");
    fresh();m->x=m->wx=37;m->tx=5*16;put(11,5,3,0);
    step(1);CHECK(m->x==37&&m->tx==37,"recovery rejects a newly obstructed destination");
}
static void conversations(void){
    fresh();sims[0].rel=1;sims[1].rel=2;
    household_social(0,S_JOKE,1);household_social(1,S_JOKE,1);
    CHECK(events[0][EV_CHATS]==1&&events[1][EV_CHATS]==1,"both residents remember a good chat");
    CHECK(!life_events[0][WN_FRIEND]&&life_events[1][WN_FRIEND]==1,"listener crosses first");
    household_social(1,S_HELP,2);household_social(0,S_HELP,2);
    CHECK(life_events[0][WN_FRIEND]==1&&life_events[1][WN_FRIEND]==1,"one milestone each");
    household_social(1,S_TEASE,-1);household_social(0,S_ARGUE,-2);
    CHECK(sims[1].rel==4&&sims[0].rel==2,"negative reactions persist");
    CHECK(events[0][EV_CHATS]==2&&events[1][EV_CHATS]==2&&life_events[1][WN_CHAT]==2,"no friendly credit for insults");
    social_progress(1,S_SHARE,2,4,1);
    CHECK(life_events[1][WN_TOWNFRIEND]==1&&life_events[1][WN_NEIGHBOR]==1&&!life_events[0][WN_NEIGHBOR],"town credit stays with the visitor");
}
int main(void){
    conversations();
    career();music();pets();objects();interrupted_walks();
    printf("DS activities: %d checks, %d failures\n",checks,fails);return fails!=0;
}
'''
if __name__ == '__main__':
    raise SystemExit(compile_run(code))
