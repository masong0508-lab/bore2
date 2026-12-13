"""Host fixture for the actual DS simulation/action functions.

The catalog, collision/path planner, action progression and trait modifiers are
production code. Hardware, neighboring world tiles and notification consumers
are narrow boundaries; no test entry point is compiled into the game.
"""
from pathlib import Path
import os
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]


def function(text, name, optional=False):
    match = re.search(r'^static [^\n;{]*\b' + re.escape(name) + r'\([^\n;{]*\{', text, re.M)
    if not match:
        if optional:
            return ''
        raise ValueError('Missing production function ' + name)
    begin = text.index('{', match.start())
    depth = 0
    for token in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', text[begin:], re.S):
        if token[0] == '{':
            depth += 1
        elif token[0] == '}':
            depth -= 1
            if not depth:
                return text[match.start():begin + token.end()]
    raise ValueError('Unclosed production function ' + name)


BOUNDARIES = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#define TR_HOST
#define CHEAT_DEF 0
#include "ds_trfx.h"
#include "ds_action_spots.h"
#include "ds_pacing.h"
#define C15(r,g,b) ((r)|((g)<<5)|((b)<<10))
#include "ds_items.h"
void tr_won(TrState*t,int i){(void)t;(void)i;}
void tr_toast(const char*s){(void)s;}
void tr_reward(TrState*t,int k,int a,int w){(void)t;(void)k;(void)a;(void)w;}
enum{M_MAP,M_LIVE,M_BUY,M_BUILD,M_CAS,M_TITLE};
enum{SIM_MAX=6,GN=13,SLC=18,UPN=3,PMN=28,CITN=1,T=4096,
 OUT_DS_ACTION=99,WORLD_DS_PENDING=98,WORLD_OUT_0=201,WORLD_OUT_1,WORLD_TRIP,WORLD_HEIST,
 OUT_N=4,Z_CITY=0,Z_ISLAND=3,BT_GRASS=0,SITE_NONE=0,SITE_ROAD=1};
enum{WN_NONE,WN_EAT,WN_SLEEP,WN_SHOWER,WN_FUN,WN_CHAT,WN_FRIEND,WN_JOB,WN_WORK,WN_PAID,WN_PROMO,WN_CASH,WN_BUY,WN_VISIT,WN_BABY,WN_PET,WN_SONG,WN_PETFEED,WN_HARVEST,WN_FARMSELL,WN_ANIMALS,WN_SECRET,WN_NEIGHBOR,WN_TOWNFRIEND,WN_CALL,WN_SHARE,WN_HELP,WN_STORYTIME,WN_OUTING,WN_CLASS,WN_COMMUNITY,WN_N};
enum{FR_NONE,FR_PASS,FR_WET,FR_BAD,FR_DEMOTE,FR_GHOST,FR_N};
@SIM@
@OBJ@
typedef struct{int x,y;}Cit;
static Sim sims[SIM_MAX];static TrState dtr[SIM_MAX];static Obj objs[400];static Cit cits[CITN];
#define OBJ_ID(o) ((o)->c*4+(o)->i)
#define IT_OF(o) (&ITEMS[OBJ_ID(o)<NITEM?OBJ_ID(o):0])
#define OBJ_LV(o) (((o)->rot>>2)&3)
static int nsim=2,ctl,cur_sim,LV,nobj,minutes=700,funds=1000,home_bx,home_by,lot_bx,lot_by,st_days;
static u8 slv[SIM_MAX],ID2CH[NITEM],trg_ak[SIM_MAX],trg_ah[SIM_MAX];
static int zone,nb_ok,in_arcade_flag,life_ver,events[SIM_MAX][EV_N],life_events[SIM_MAX][WN_N];
static struct{int lot,terrain;}nb[3][3];
static u8 flr[GN][GN],hwl[GN+1][GN],vwl[GN][GN+1],uflr[UPN][GN][GN],uhwl[UPN][GN+1][GN],uvwl[UPN][GN][GN+1];
static u16 occ[UPN+1][GN][GN];static int occ_ok,ui_ver,bm_gen=8,bm_edit_stamp,door_cx=6,ds_oob;
static u32 occ_sum,occ_epoch,lot_seed=1;
static int live_modal_open(void);
static int action_sel,dog_have;
static void pet_open(void){}
static int speed=1,mode=M_LIVE,menu_open,popup,jobui,juke,travel_ui,craft_ui,farm_ui,mg_ui;
static int isl_food,care_attempts,path_searches,max_care_attempts,max_path_searches;
static char message[128];static void say(const char*s){snprintf(message,sizeof message,"%s",s);}
static void sfx(int n){(void)n;}
static int cit_vis(const Cit*c){(void)c;return 0;}
static int in_arcade(void){return in_arcade_flag;}
static int ds_water_at(int x,int y){(void)x;(void)y;return 0;}
static int far_solid(int x,int y){(void)x;(void)y;return 0;}
static int pcar_solid(int x,int y){(void)x;(void)y;return 0;}
static int decline_social;
static int apply_soc(int i,int t,int id){(void)i;(void)t;(void)id;return !decline_social;}
static void trg_evi(int i,int ev,int n){events[i][ev]+=n;}
static int world_outing_anchor(int a,unsigned char b){(void)a;(void)b;return 0;}
static int world_trip_anchor(int a,unsigned char b){(void)a;(void)b;return 0;}
static int world_heist_anchor(int a,int b,unsigned char c){(void)a;(void)b;(void)c;return 0;}
static int outing_group_ds(int i){(void)i;return 0;}
static int living_outing_index(int g,int i,int d){(void)g;(void)d;return i;}
static int living_outing_group(int i){(void)i;return 0;}
static void outing_start_ds(int i){(void)i;}
static void hs_open_site(int i){(void)i;}
/* Service UI navigation has its own actual-handler suite. Here retain the
 * observable panel boundary used by read-only farm ledger and arrival hooks. */
enum { SERVICE_TRAVEL, SERVICE_CRAFT, SERVICE_FARM };
static void service_open(int which){travel_ui=which==SERVICE_TRAVEL;craft_ui=which==SERVICE_CRAFT;farm_ui=which==SERVICE_FARM;}
static void outing_done_ds(int i,int a){(void)i;(void)a;}
static void isl_done(int i,int a,int o){(void)i;(void)a;(void)o;}
static void life_ev(int i,int e,int a){(void)a;if(i>=0&&i<SIM_MAX&&e>=0&&e<WN_N)life_events[i][e]++;}
static int ds_relief_active(void){return 0;}
static int ds_relief_grade(int x,int y){(void)x;(void)y;return 0;}
static int bore_land_walk_pace(int a,int b){(void)a;(void)b;return 4;}
static int bore_land_walk_tick(int a,unsigned b){(void)a;(void)b;return 1;}
static void life_fear(int i,int f){(void)i;(void)f;}
static void dog_step(int f){(void)f;}
static void ghost_step(int f){(void)f;}
static void life_tick(void){}
static void trg_funds(void){}
static void trg_tick(int f){(void)f;}
static void rt_sync(void){}
static void gt_minute(void){}
static void day_roll(void){}
static void city_step(int f){(void)f;}
static void lot_cross(void){}
static void obj_delete(int i);
static int act_stand(const Sim*m,int o,int*x,int*y,int inside);
static void start_act(Sim*m,int o,int s);
'''

HELPERS = r'''
static int checks,fails;
#define CHECK(c,s) do{checks++;if(!(c)){fails++;fprintf(stderr,"FAIL %s (line %d)\n",s,__LINE__);}}while(0)
static void at(int i,int x,int y){sims[i].x=sims[i].tx=sims[i].wx=x*16;sims[i].y=sims[i].ty=sims[i].wy=y*16;}
static int put(int id,int x,int y,int level){int k=nobj++;objs[k]=(Obj){(u8)x,(u8)y,(u8)(id/4),(u8)(id%4),(u8)(level*4)};occ_ok=0;ui_ver++;return k;}
static void sealed(int x,int y,int level){u8(*hw)[GN]=HWv(level);u8(*vw)[GN+1]=VWv(level);hw[y][x]=hw[y+1][x]=vw[y][x]=vw[y][x+1]=1;ui_ver++;}
static void reset(void){
 memset(sims,0,sizeof sims);memset(dtr,0,sizeof dtr);memset(slv,0,sizeof slv);memset(objs,0,sizeof objs);
 memset(occ,0,sizeof occ);memset(flr,1,sizeof flr);memset(uflr,1,sizeof uflr);memset(hwl,0,sizeof hwl);memset(vwl,0,sizeof vwl);memset(uhwl,0,sizeof uhwl);memset(uvwl,0,sizeof uvwl);
 memset(events,0,sizeof events);memset(life_events,0,sizeof life_events);memset(trg_ak,0,sizeof trg_ak);memset(trg_ah,0,sizeof trg_ah);
 memset(ID2CH,0,sizeof ID2CH);for(int c=0;c<256;c++)if(PS1ID[c])ID2CH[PS1ID[c]-1]=(u8)c;
 for(int i=0;i<SIM_MAX;i++){at(i,2+i,3);sims[i].act=sims[i].act_obj=sims[i].soc=sims[i].tgt=-1;sims[i].age=25;for(int n=0;n<6;n++)sims[i].need[n]=90;}
 nsim=2;ctl=cur_sim=LV=nobj=0;occ_ok=0;occ_epoch++;ui_ver++;minutes=700;funds=1000;st_days=0;zone=Z_CITY;nb_ok=0;in_arcade_flag=0;
 mode=M_LIVE;menu_open=popup=jobui=juke=travel_ui=craft_ui=farm_ui=mg_ui=0;speed=1;
 o_need=0;o_day=4;o_pause=1;o_rt=0;pacing_reset();care_attempts=path_searches=0;message[0]=0;
}
static void step(int tick){care_attempts=path_searches=0;sims_step(tick);if(care_attempts>max_care_attempts)max_care_attempts=care_attempts;if(path_searches>max_path_searches)max_path_searches=path_searches;}
static void run_ticks(int n,int batch){while(n){int k=n<batch?n:batch;simulation_advance(k,mode,live_modal_open());n-=k;}}
'''


def fixture(source_path=None, farm=False):
    source = (source_path or ROOT/'ports/dsi/source/main.c').read_text()
    traits = (ROOT/'ports/dsi/source/ds_trgame.h').read_text()
    types = {k: re.search(r'^typedef struct \{[^\n]*\} '+k+r';', source, re.M)[0] for k in ('Sim','Obj')}
    out = BOUNDARIES.replace('@SIM@',types['Sim']).replace('@OBJ@',types['Obj'])
    out += source[source.index('static int o_rep'):source.index('#include <nds.h>')]
    out += re.search(r'^enum \{ S_CHAT.*?;', source, re.M)[0]+'\n'
    out += re.search(r'^static DsPacing live_pacing;.*?^static void pacing_reset\([^\n]*\)\s*\{.*?^\}',source,re.M|re.S)[0]
    names=('hsh','stage_of','fdiv','cl100','night_now','obj_fp','FLv','HWv','VWv','obj_cancel_use','obj_delete','occ_build','obj_at','obj_solid','edge_open')
    out += '\n'.join(function(source,n) for n in names)+'\n'
    out += function(source,'next_cell').replace('next_cell(', 'next_cell_real(',1)
    out += '\nstatic int next_cell(int x,int y,int gx,int gy,int*nx,int*ny){path_searches++;return next_cell_real(x,y,gx,gy,nx,ny);}\n'
    out += '\n'.join(function(source,n) for n in ('act_stand','social_goal','start_soc','stairs_cancel','stairs_go'))
    out += '\n'+function(source,'start_act').replace('start_act(', 'start_act_real(',1)
    out += '\nstatic void start_act(Sim*m,int o,int s){care_attempts++;start_act_real(m,o,s);}\n'
    out += '\n'.join(function(traits,n) for n in ('trg_kind_of','trg_arrive','trg_act_end'))+'\n'
    out += re.search(r'^static const signed char SREL.*', source, re.M)[0]+'\n'
    out += function(source,'arrive')+'\n'
    for name in re.findall(r'^static (?:int|void) (care_\w+)\(',source,re.M):
        out += function(source,name)+'\n'
    out += '\n'.join(function(source,n) for n in ('live_modal_open','sims_step','simulation_advance'))+'\n'
    if farm:
        out += source[source.index('static u8 fm_n[4]'):source.index('static int farm_ui, farm_tab;')]
        out += 'static int farm_tab;static int fm_skl(int i);\n'
        out += source[source.index('static const char *const FMN[6]'):source.index('static void farm_midnight(void)')]
        out += re.search(r'^enum \{ FC_PLANT.*?;',source,re.M)[0]+'\n'
        out += '\n'.join(function(source,n) for n in ('fm_skl','fm_season','farm_reset','fm_pay','fm_work'))+'\n'
        for name in re.findall(r'^static (?:int|void) (farm_(?:approach|valid|physical)\w*)\(',source,re.M):
            out += function(source,name)+'\n'
        out += function(source,'farm_do')+'\n'
    return out+HELPERS


def compile_run(code):
    with tempfile.TemporaryDirectory(prefix='bore2-ds-sim-') as d:
        unit=Path(d)/'test.c';binary=unit.with_suffix('');unit.write_text(code)
        cc=shlex.split(os.environ.get('CC','cc'))
        subprocess.run(cc+['-std=c99','-O1','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation']+[f'-I{ROOT/p}' for p in ('ports/dsi/source','src')]+[str(unit),'-o',str(binary)],check=True)
        return subprocess.call([str(binary)])
