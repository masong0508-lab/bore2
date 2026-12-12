#!/usr/bin/env python3
"""Exercise production DS timing, simulation gates, options and save phases.

The baseline's actual inline simulation loop and sims_step are accepted to
demonstrate behavioral RED. Peripheral geometry/sound have narrow host stubs;
clock advancement, action progress, traits, decay and option code are real.
"""
import argparse
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--source", type=Path, default=ROOT / "ports/dsi/source/main.c")
args = parser.parse_args()
source = args.source.read_text()


def function(name):
    match = re.search(rf"^static (?:int|void) {name}\([^\n]*?\)\s*\{{", source, re.M)
    if not match:
        raise SystemExit(f"Missing production function {name}")
    tokens = re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]',
                         source[match.end() - 1:], re.S)
    depth = 0
    for token in tokens:
        if token[0] == "{":
            depth += 1
        elif token[0] == "}":
            depth -= 1
            if not depth:
                return source[match.start():match.end() - 1 + token.end()]
    raise SystemExit(f"Unclosed production function {name}")


modern = '"ds_pacing.h"' in source
options = source[source.index("static int o_rep"):source.index("#include <nds.h>")]
if modern:
    state = re.search(r"^static DsPacing live_pacing;.*?^static void pacing_reset\([^\n]*\)\s*\{.*?^\}", source, re.M | re.S)[0]
    advance = function("simulation_advance")
    extra = function("pacing_load_options")
else:
    state = "static int o_pause=1, o_pacing=0; static void pacing_reset(void) {}"
    advance = "static void simulation_advance(int steps,int mode_before,int modal_before) {\n" + next(
        line.split("PROF(0)")[0] for line in source.splitlines() if "if (!mg_ui) for (int t = 0; t < steps;" in line
    ) + "\n(void)mode_before;(void)modal_before;frames+=steps;\n}\n"
    extra = """static void pacing_load_options(const unsigned char *old, const unsigned char *ox, int ox_n) {
    for(int i=0;i<NOPT&&i<OPT_OLD;i++)if(OPT[i].v&&old[i]<opt_cnt(i))*OPT[i].v=old[i];
    for(int i=OPT_OLD;i<NOPT;i++)if(OPT[i].v)*OPT[i].v=ox&&i-OPT_OLD<ox_n&&ox[i-OPT_OLD]<opt_cnt(i)?ox[i-OPT_OLD]:OPT[i].def;
}"""

STUBS = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TR_HOST
#include "ds_trfx.h"
#include "ds_action_spots.h"
#define CHEAT_DEF 0
void tr_won(TrState *t,int i){(void)t;(void)i;}
void tr_toast(const char *s){(void)s;}
void tr_reward(TrState *t,int k,int a,int w){(void)t;(void)k;(void)a;(void)w;}
enum {M_MAP,M_LIVE,M_BUY,M_BUILD,M_CAS,M_TITLE};
enum {SIM_MAX=6,T=4096,OUT_DS_ACTION=99,WN_EAT,WN_FUN,WN_SLEEP,WN_SHOWER,FR_PASS,FR_WET};
typedef struct {int x,y,tx,ty,wx,wy,need[6],acc[6],act,act_left,act_amt,act_obj,face,rel,dirn,age,soc,tgt;} Sim;
static Sim sims[SIM_MAX]; static TrState dtr[SIM_MAX];
static int slv[SIM_MAX],trg_ah[SIM_MAX],nsim=1,ctl,LV,minutes=700;
static int menu_open,popup,jobui,juke,travel_ui,craft_ui,farm_ui,mg_ui,mode=M_LIVE;
static int speed=1,frames,city_calls,cross_calls,day_calls,minute_calls,rtc_calls,action_done;
static int social_goal(int i,int t,int *x,int *y){(void)t;*x=sims[i].tx;*y=sims[i].ty;return 1;}
static void stairs_go(int i,int o,int d){(void)i;(void)o;(void)d;}
static void outing_done_ds(int i,int a){(void)i;(void)a;}
static void trg_act_end(int i,int a){(void)i;(void)a;action_done++;}
static void say(const char *s){(void)s;}
static void isl_done(int i,int a,int o){(void)i;(void)a;(void)o;}
static void life_ev(int i,int e,int a){(void)i;(void)e;(void)a;}
static int fdiv(int a,int b){return a/b;}
static int obj_solid(int x,int y){(void)x;(void)y;return 0;}
static int edge_open(int x,int y,int nx,int ny){(void)x;(void)y;(void)nx;(void)ny;return 1;}
static int next_cell(int x,int y,int tx,int ty,int *nx,int *ny){*nx=x+(tx>x)-(tx<x);*ny=y+(ty>y)-(ty<y);return 1;}
static int ds_relief_active(void){return 0;}
static int ds_relief_grade(int x,int y){(void)x;(void)y;return 0;}
static int bore_land_walk_pace(int a,int b){(void)a;(void)b;return 4;}
static int bore_land_walk_tick(int a,unsigned b){(void)a;(void)b;return 1;}
static int arrive(int i){(void)i;return 1;}
/* This pacing fixture has only the controlled resident. Household care is
 * covered against actual furniture/navigation in ds_household_care_test.py. */
static int care_start(int i,int frame){(void)i;(void)frame;abort();return 0;}
static int stage_of(int a){(void)a;return 4;}
static int cl100(int v){return v<0?0:v>100?100:v;}
static void life_fear(int i,int f){(void)i;(void)f;}
static void dog_step(int f){(void)f;}
static void ghost_step(int f){(void)f;}
static void life_tick(void){}
static void trg_funds(void){}
static void trg_tick(int f){(void)f;}
static void rt_sync(void){rtc_calls++;}
static void gt_minute(void){minute_calls++;}
static void day_roll(void){day_calls++;}
static void city_step(int f){(void)f;city_calls++;}
static void lot_cross(void){cross_calls++;}
"""

TESTS = r"""
static int checks,fails;
#define CHECK(c,s) do{checks++;if(!(c)){fails++;fprintf(stderr,"FAIL %s (line %d)\n",s,__LINE__);}}while(0)
static void reset(void){
    for(int i=0;i<NOPT;i++)if(OPT[i].v)*OPT[i].v=OPT[i].def;
    pacing_reset();o_rt=0;speed=1;mode=M_LIVE;frames=0;
    menu_open=popup=jobui=juke=travel_ui=craft_ui=farm_ui=mg_ui=0;
    memset(sims,0,sizeof sims);memset(dtr,0,sizeof dtr);memset(slv,0,sizeof slv);
    nsim=1;ctl=LV=0;minutes=700;city_calls=cross_calls=day_calls=minute_calls=rtc_calls=action_done=0;
    sims[0].act=-1;sims[0].age=25;
    for(int n=0;n<6;n++)sims[0].need[n]=100;
}
static void run(int ticks,int batch){
    while(ticks){int n=ticks<batch?ticks:batch;simulation_advance(n,mode,live_modal_open());ticks-=n;}
}
static void clock_boundaries(void){
    reset();CHECK(o_day==4,"new default is 144-minute day");
    run(359,1);CHECK(minutes==700,"default clock waits 359 active ticks");
    run(1,1);CHECK(minutes==701&&minute_calls==1,"tick360 advances exactly one minute");
    static const int per[8]={15,30,60,120,360,480,960,1920};
    for(int day=0;day<8;day++)for(int fast=1;fast<=3;fast++){
        reset();o_day=day;speed=fast;o_need=0;
        run(1920,4);CHECK(minutes==700+1920*fast/per[day],"all day lengths and fast-forward speeds");
        CHECK(city_calls==1920*fast,"day length does not change movement logic ticks");
    }
    reset();minutes=1439;run(360,4);CHECK(minutes==1440&&day_calls==1,"midnight fires once");
}
static void decay_and_actions(void){
    static const int intervals[4]={0,12000,6000,3000};
    for(int option=0;option<4;option++){
        reset();o_need=option;int n=intervals[option];
        if(!n){sims[0].need[0]=48;run(12000,4);CHECK(sims[0].need[0]==48,"Off neither drains nor fills needs");continue;}
        run(n-1,1);CHECK(sims[0].need[0]==100,"need does not fall before its interval");
        run(1,1);CHECK(sims[0].need[0]==99&&sims[0].need[3]==100,"one point at interval, social is slower");
        run(n,4);CHECK(sims[0].need[0]==98&&sims[0].need[3]==99,"social half rate");
    }
    reset();dtr[0].fx[E_DEC_FOOD]=2;TrState expected=dtr[0];int loss=0;
    for(int k=0;k<10;k++)loss+=trf_fall(&expected,0,0);
    run(60000,4);CHECK(sims[0].need[0]==100-loss,"production trait decay survives pacing");
    for(int day=0;day<8;day++){
        reset();o_day=day;o_need=0;sims[0].x=sims[0].wx=0;sims[0].tx=160;sims[0].ty=0;
        run(32,4);CHECK(sims[0].x==32,"day choices preserve walking pace");
        sims[0].x=sims[0].tx=sims[0].wx=0;sims[0].act=0;sims[0].act_left=sims[0].face=60;
        sims[0].need[0]=30;sims[0].act_amt=20;run(59,1);
        CHECK(sims[0].act_left==1&&sims[0].need[0]==49,"action progression unchanged before completion");
        run(1,1);CHECK(sims[0].act==-1&&sims[0].need[0]==50&&action_done==1,"action completes once");
    }
}
static void gate_checks(void){
    for(int k=0;k<8;k++){
        reset();int *flags[]={&menu_open,&popup,&jobui,&juke,&travel_ui,&craft_ui,&farm_ui,&mg_ui};*flags[k]=1;
        run(12000,4);CHECK(minutes==700&&sims[0].need[0]==100&&city_calls==0,"menu pauses world and needs");
    }
    reset();simulation_advance(4,M_LIVE,1);CHECK(city_calls==0,"closing modal frame remains paused");
    reset();menu_open=1;simulation_advance(4,M_LIVE,0);CHECK(city_calls==0,"opening modal frame remains paused");
    reset();mode=M_TITLE;simulation_advance(4,M_LIVE,0);CHECK(city_calls==0,"mode exit does not tick old Live branch");
    reset();o_pause=0;menu_open=1;run(360,4);CHECK(minutes==701&&city_calls==360,"Pause Off permits live menu simulation");
    reset();mode=M_BUY;run(12000,4);CHECK(minutes==700&&sims[0].need[0]==100,"furnishing pauses by default");
    reset();mode=M_BUILD;run(12000,4);CHECK(minutes==700&&sims[0].need[0]==100,"building pauses by default");
    reset();mode=M_BUY;o_pause=0;speed=2;run(180,4);CHECK(minutes==701,"editor opt-out uses same fast-forward pace");
    reset();mode=M_LIVE;simulation_advance(4,M_BUILD,0);CHECK(city_calls==0,"editor closing frame is consumed");
    reset();o_pause=0;mg_ui=1;run(12000,4);CHECK(minutes==700,"minigame simulation stays separate");
}
static void option_checks(void){
    unsigned char old[40]={0},ox[32]={0};old[11]=2;
    ox[0]=2;ox[1]=1;ox[10]=1;
    reset();pacing_load_options(old,ox,16);
    CHECK(o_day==4&&o_spd==2&&o_rt==1,"legacy default migrates without losing speed or RTC");
    CHECK(o_pause==1,"legacy missing menu option defaults On");
    for(int custom=0;custom<4;custom++)if(custom!=1){reset();ox[1]=custom;pacing_load_options(old,ox,16);CHECK(o_day==custom,"legacy custom duration preserved");}
#if MODERN
    reset();ox[1]=1;ox[OPT_PACING_VERSION-OPT_OLD]=1;ox[OPT_PAUSE_MENUS-OPT_OLD]=0;
    pacing_load_options(old,ox,NOPT-OPT_OLD);CHECK(o_day==1&&o_pause==0,"current save does not remigrate custom 12-minute day");
    for(int slow=6;slow<=7;slow++){
        ox[1]=slow;pacing_load_options(old,ox,NOPT-OPT_OLD);CHECK(o_day==slow,"extended day lengths persist in the original option slot");
    }
    memset(ox,255,sizeof ox);memset(old,255,sizeof old);pacing_load_options(old,ox,NOPT-OPT_OLD);
    CHECK(o_day==4&&o_need==2&&o_pause==1&&o_spd==0,"invalid options use safe defaults");
    CHECK(OPT[36].v==&o_need&&OPT[37].v==&o_day,"existing save option indices unchanged");
    CHECK(NOPT-OPT_OLD<=32,"OX stays within historical reader capacity");
    for(int rtc=0;rtc<2;rtc++)for(int need=1;need<4;need++)
        CHECK(DS_PACING_TICK_MAX%(2u*(unsigned)ds_need_interval(need,rtc))==0,"tick wrap preserves every need cadence");
    for(int rtc=0;rtc<2;rtc++)for(int need=1;need<4;need++){
        reset();o_rt=rtc;o_need=need;live_pacing.ticks=DS_PACING_TICK_MAX-1;live_pacing.minute_ticks=359;
        run(1,1);CHECK(minutes==(rtc?700:701)&&live_pacing.ticks==DS_PACING_TICK_MAX&&sims[0].need[0]==99&&sims[0].need[3]==99,"last bounded tick keeps minute and need boundaries");
        run(1,1);CHECK(live_pacing.ticks==1&&live_pacing.minute_ticks==(rtc?359u:1u)&&sims[0].need[0]==99,"tick wrap neither duplicates nor drops clock phase");
        run(ds_need_interval(need,rtc)-1,4);CHECK(sims[0].need[0]==98&&sims[0].need[3]==99,"normal and RTC need cadence stay exact across wrap");
    }
    reset();o_day=-1;run(360,1);CHECK(minutes==701,"invalid day index uses slower default");
    reset();o_day=1;ds_pacing_normalize(&live_pacing,o_day);unsigned char block[DS_PACING_SAVE_SIZE];
    run(29,1);unsigned before=live_pacing.ticks;unsigned phase=live_pacing.minute_ticks;
    CHECK(ds_pacing_pack(&live_pacing,block,sizeof block)==DS_PACING_SAVE_SIZE,"bounded pacing block packs");
    pacing_reset();CHECK(live_pacing.ticks==0&&live_pacing.minute_ticks==0,"new life resets phases");
    CHECK(ds_pacing_restore(&live_pacing,block,sizeof block,o_day)==DS_PACING_SAVE_SIZE,"pacing block restores");
    CHECK(live_pacing.ticks==before&&live_pacing.minute_ticks==phase,"pacing phase survives cold reload");
    int start=minutes;run(1,1);CHECK(minutes==start+1,"restored partial minute completes at original boundary");
    for(int length=0;length<DS_PACING_SAVE_SIZE;length++){
        live_pacing.ticks=91;live_pacing.minute_ticks=7;ds_pacing_restore(&live_pacing,block,length,o_day);
        CHECK(live_pacing.ticks==0&&live_pacing.minute_ticks==0,"truncated extension resets cleanly");
    }
    for(int byte=0;byte<8;byte++){
        unsigned char bad[DS_PACING_SAVE_SIZE];memcpy(bad,block,sizeof bad);bad[byte]=255;
        CHECK(ds_pacing_restore(&live_pacing,bad,sizeof bad,o_day)==0,"malformed version/length/phase rejected");
        CHECK(live_pacing.ticks==0&&live_pacing.minute_ticks==0,"corrupt extension leaves clean phase");
    }
    memset(block+8,255,4);CHECK(!ds_pacing_restore(&live_pacing,block,sizeof block,o_day),"unbounded tick rejected");
    reset();run(5999,1);Sim direct=sims[0];DsPacing state=live_pacing;int clock=minutes;
    ds_pacing_pack(&live_pacing,block,sizeof block);run(12001,1);Sim expected_sim=sims[0];DsPacing expected_time=live_pacing;int expected_clock=minutes;
    sims[0]=direct;live_pacing=state;minutes=clock;CHECK(ds_pacing_restore(&live_pacing,block,sizeof block,o_day)>0,"restore just before need boundary");
    run(12001,4);CHECK(!memcmp(&sims[0],&expected_sim,sizeof direct)&&!memcmp(&live_pacing,&expected_time,sizeof state)&&minutes==expected_clock,"split/reload and batched execution match");
#endif
}
int main(void){clock_boundaries();decay_and_actions();gate_checks();option_checks();printf("DS pacing: %d checks, %d failures\n",checks,fails);return fails?1:0;}
"""

code = STUBS + options + '\n' + ('#include "ds_pacing.h"\n' if modern else '') + state + '\n'
code += function("night_now") + '\n' + function("live_modal_open") + '\n' + function("sims_step")
code += '\n' + advance + '\n' + extra + '\n' + TESTS
with tempfile.TemporaryDirectory(prefix="bore2-ds-pacing-") as temporary:
    unit = Path(temporary) / "test.c"
    unit.write_text(code)
    binary = unit.with_suffix("")
    cc = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run(cc + ["-std=c99", "-O1", "-Wall", "-Wextra", "-Wno-unused-function", "-Wno-unused-variable", "-Wno-misleading-indentation", f"-DMODERN={int(modern)}"]
                   + [f"-I{ROOT / p}" for p in ("ports/dsi/source", "src")]
                   + [str(unit), "-o", str(binary)], check=True)
    raise SystemExit(subprocess.call([binary]))
