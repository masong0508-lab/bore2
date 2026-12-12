#!/usr/bin/env python3
"""Exercise production DS service input, economy, messages and local-site rules.

Hardware drawing is recorded as visible text/rectangles. World entry and room
placement are narrow boundaries; fares, recipe/resource handling, farm ledger,
Contacts eligibility and the complete Live input dispatcher remain production.
--source allows the same assertions to demonstrate the pre-fix failures.
"""
import argparse
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--source", type=Path, default=ROOT / "ports/dsi/source/main.c")
args = p.parse_args()
source = args.source.read_text()


def block_at(start):
    depth = 0
    begin = source.index("{", start)
    for token in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', source[begin:], re.S):
        if token[0] == "{":
            depth += 1
        elif token[0] == "}":
            depth -= 1
            if not depth:
                return source[start:begin + token.end()]
    raise ValueError("Unclosed production block")


def function(name, optional=False):
    m = re.search(r"^static (?:CRel \*|const char \*|unsigned|u32|int \*|int|void)\s*" + name + r"\([^\n]*?\)\s*\{", source, re.M)
    if not m:
        if optional:
            return ""
        raise ValueError(f"Missing production function {name}")
    return block_at(m.start())


STUBS = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
#define OUTINGS_IMPLEMENTATION
#include "world_access.h"
#include "ds_contacts.h"
#include "outing_links.h"
#include "native_life.h"
#define TR_HOST
#include "persona.c"
enum { WN_NEIGHBOR=30,WN_FRIEND,WN_TOWNFRIEND,WN_OUTING,WN_CLASS,WN_COMMUNITY,EV_KIND };
#include "ds_cit_routine.h"
#include "ds_resident_home.h"
static int town_resident,town_legacy;
#include "ds_menu.h"
#undef sprintf
#undef snprintf
enum { KEY_A=1,KEY_B=2,KEY_SELECT=4,KEY_START=8,KEY_RIGHT=16,KEY_LEFT=32,KEY_UP=64,KEY_DOWN=128,KEY_R=256,KEY_L=512,KEY_X=1024,KEY_Y=2048,KEY_TOUCH=4096 };
enum { M_MAP,M_LIVE,M_BUY,M_BUILD,M_CAS,M_TITLE, UI_OK,UI_BACK,UI_MOVE, FS_SMALL,FS_BODY,FS_HEAD,FS_NUM, AL_L,AL_C,AL_R, TXT=1,PANB=2,PANH=3,PAN=4 };
enum { WN_CALL,WN_CHAT,WN_VISIT,WN_PET,WN_FUN,WN_PETFEED,EV_CHATS,EV_CARES, ID_STAIRS=99,UPN=3,GN=13,SLC=18,WHF=100,CITN=8,NCIT=8 };
enum { Z_CITY,Z_BASE,Z_ISLAND,Z_TOWN,Z_N };
enum { SERVICE_TRAVEL,SERVICE_CRAFT,SERVICE_FARM };
#define C15(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define OBJ_ID(o) ((o)->id)
#define OBJ_LV(o) ((o)->lv)
typedef struct { int x,y,wx,wy,tx,ty,age,act,act_left,act_amt,act_obj,face,need[6]; } Sim;
typedef struct { int x,y,id,lv,rot; } Obj;
typedef struct { int on,x,y,stage,visible,dir,stop,greeting; u16 id; u32 ps; } Cit;
static int seed=1234,blocked;
static int cit_street(int x,int y){return y==0&&(!blocked||x!=-1);}
static BorePeerMeeting peer_meetings[BORE_PEER_SLOTS];
static struct { unsigned ticks; } live_pacing;
typedef struct { int job,lvl,shifts; } Life;
static Sim sims[6]; static Obj objs[400]; static Cit cits[NCIT]; static Life life[6];
static struct {int x,y,hun;} dog;
static int mode,opt_on,menu_open,menu_sel,menu_tab,popup,popup_i,popup_n,action_sel,household_sel,help_page,jobui,juke,travel_ui,craft_ui,farm_ui,farm_tab,mg_ui,on_board;
static int travel_sel,craft_sel,cur_sim,ctl,nsim,info_pg,contact_sel,life_ver,ui_ver,nobj,LV,slv[6],uflr[UPN][GN][GN];
static int live_yaw,yaw_t,live_pitch,live_dist,cam_on,cam_pan,cam_free,cam_drag,cam_lx,cam_ly,camx,camz,cam_deff;
static int speed,o_spd,soc_page,dog_have,nb_ok,zone,home_bx,home_by,lot_bx,lot_by,funds,minutes;
static int msg_t,o_msgt,isl_wood,isl_stone,isl_leaves,isl_food,isl_spear,st_days,fm_built,fm_last,fm_cdone,fm_stock[4],fm_egg,fm_milk;
static int dtr[6],vbl_n,hs_heat,opened_site,room_ok=1,ledger_skill,events,trip_count,arcade_tix;
static int popup_code[8],soc_pick[8]; static const char *popup_lab[8],*msg;
static u8 ID2CH[256],hwl[GN+1][GN],vwl[GN][GN+1];
static struct {int lot,terrain;} nb[3][3];
static const char *const ZNAME[4]={"San Boreas","The Man Base","Castaway Island","Strange Town"};
static const char *const FNAMES[12]={"A","B","C","D","E","F","G","H","I","J","K","L"};
static const char *const LNAMES[8]={"One","Two","Three","Four","Five","Six","Seven","Eight"};
static const char *const FMN[6]={"Wheat","Corn","Tomatoes","Pumpkins","Eggs","Milk"};
static CRel crt[DS_CONTACT_CAP];
static char drawn[24000]; static int ntext,call_enabled;
static void record_text(const char *s){if(!s)return;strncat(drawn,s,sizeof drawn-strlen(drawn)-2);strcat(drawn,"\n");ntext++;}
static void rect(int x,int y,int w,int h,int c){(void)x;(void)y;(void)w;(void)h;(void)c;}
static void text_box(int x,int y,int w,int h,int fs,int c,int a,const char *s){(void)x;(void)y;(void)w;(void)h;(void)fs;(void)c;(void)a;record_text(s);}
static void text_fit(int x,int y,int fs,int w,int c,const char *s){(void)x;(void)y;(void)fs;(void)w;(void)c;record_text(s);}
static void chip(int x,int y,int w,int h,const char *s,int selected){(void)x;(void)y;(void)w;(void)h;if(!strcmp(s,"Call"))call_enabled=selected;record_text(s);}
static void panel(int x,int y,int w,int h,const char *s){(void)x;(void)y;(void)w;(void)h;record_text(s);}
static void backdrop(void){}
static void flow_back_button(void){chip(184,168,64,24,"Back",0);}
static void sfx(int n){(void)n;}
static void ui_snd(int n){(void)n;}
static void life_ev(int i,int ev,int n){(void)i;(void)ev;(void)n;events++;}
static void trg_ev(int ev,int n){(void)ev;(void)n;events++;}
static int cl100(int n){return CLAMP(n,0,100);}
static int stage_of(int age){return age;}
static inline int cit_activity(const Cit *c){return ds_cit_activity(c->id,c->stage,(minutes/60)%24,(minutes/1440)%7);}
static int contact_count(int friends){return ds_contact_count(crt,friends);}
static const char *relname(int rel){return rel>=3?"Friend":"Acquaintance";}
static int hs_travel_blocked(void){return hs_heat>=80;}
static void hs_open_site(int site){opened_site=site;mg_ui=3;}
int bm_nset(void){return 10;}
static int zbx(int z,int c){return 2000+z*10+c;}
#define ZB 100
static void lot_go(int x,int y){trip_count++;lot_bx=x;lot_by=y;travel_ui=craft_ui=farm_ui=popup=menu_open=0;mode=M_LIVE;}
static void set_mode(int m){mode=m;}
static int ui_rep(int held,int down,u32 now){(void)held;(void)now;return down;}
static int cosLerp(int n){(void)n;return 4096;}
static int sinLerp(int n){(void)n;return 0;}
static int fm_skl(int i){(void)i;return ledger_skill/400;}
static void fm_sk(int i,int n){(void)i;ledger_skill+=n;}
static int trf_farm_pay(const int *t,int n){(void)t;return n;}
static int spot_near(int cx,int cy,int w,int h,int *x,int *y){(void)cx;(void)cy;(void)w;(void)h;*x=3;*y=3;return room_ok;}
static void clear_ground(int x,int y,int w,int h){(void)x;(void)y;(void)w;(void)h;}
static int obj_at(int x,int y){for(int i=0;i<nobj;i++)if(objs[i].x==x&&objs[i].y==y)return i;return -1;}
static int z_put(int x,int y,int ch,int rot){int i=nobj++;ID2CH[ch&255]=(u8)ch;objs[i]=(Obj){x,y,ch&255,0,rot};return i;}
static void z_room(int x,int y,int x1,int y1,int floor,int wall){(void)x;(void)y;(void)x1;(void)y1;(void)floor;(void)wall;}
static void job_keys(int held,int down){(void)held;(void)down;}
static void job_touch(int x,int y){(void)x;(void)y;}
static void juke_touch(int x,int y){(void)x;(void)y;}
static void juke_keys(int h,int k){(void)h;(void)k;}
static void pet_center_input(int held,int down,int x,int y){(void)held;(void)x;(void)y;if(down&(KEY_B|KEY_START))popup=0;}
static void pet_open(void){}
static void pet_touch(int x,int y){(void)x;(void)y;}
static void pet_choose(int k){(void)k;}
static void household_choose(void){}
static void household_touch(int x,int y){(void)x;(void)y;}
static void help_touch(int x,int y){(void)x;(void)y;}
static void days_choose(int goal){(void)goal;popup=0;}
static void menu_clamp(void){}
static void menu_tab_change(int t){menu_tab=t;}
static void menu_do(int k){(void)k;}
static void menu_touch(int x,int y){(void)x;(void)y;}
static int interaction_count(void){return 0;}
static void interaction_clamp(void){}
static void interaction_page(int d){(void)d;}
static void interaction_choose(int n){(void)n;}
static void interaction_touch(int x,int y){(void)x;(void)y;}
static void skate_frame(int h,int d,int s){(void)h;(void)d;(void)s;}
static void skate_off(void){on_board=0;}
static void mg_frame(int h,int d,int s,int x,int y){(void)h;(void)d;(void)s;(void)x;(void)y;}
static int ds_stairs_points(int x,int y,int r,int lv,int max,int up,int gn,int *fx,int *fy,int *gx,int *gy,int *to){(void)x;(void)y;(void)r;(void)lv;(void)max;(void)up;(void)gn;*fx=*fy=*gx=*gy=*to=0;return 1;}
static int obj_solid(int x,int y){(void)x;(void)y;return 0;}
static int pick_cell_h(int x,int y,int h,int *cx,int *cy){(void)x;(void)y;(void)h;*cx=*cy=4;return 1;}
static int fdiv(int a,int b){return a>=0?a/b:-((-a+b-1)/b);}
static int cit_vis(const Cit *c){return c->visible;}
static int pick_obj(int x,int y){(void)x;(void)y;return -1;}
static int stairs_below(int lv,int x,int y){(void)lv;(void)x;(void)y;return -1;}
static int next_cell(int x,int y,int tx,int ty,int *nx,int *ny){(void)x;(void)y;*nx=tx;*ny=ty;return 1;}
static int in_shop(void){return 0;} static int in_arcade(void){return 0;} static int gtoy_of_(int i){(void)i;return 0;}
static int farm_acts(int c,const char **l,int *code){(void)c;(void)l;(void)code;return 0;}
static int arcade_game_at(int x,int y){(void)x;(void)y;return 0;} static int ag_price(int g){(void)g;return 5;} static const char *ag_title(int g){(void)g;return "Arcade";}
static struct {const char *lab;} item={"Use"};
#define IT_OF(o) (&item)
static int outing_group_ds(int i){(void)i;return outing_group(nb[1][1].lot,0);}
static void outing_start_ds(int id){(void)id;}
'''

# Production declarations/tables retain actual recipe and ledger costs.
tables = source[source.index("#define FB_N 6"):source.index("static void farm_draw(void)")]
# New service helpers are emitted separately below, not twice with this block.
tables = tables[:tables.index("static int fl_rate")]
craft = source[source.index("typedef struct { const char *nm; u8 wood"):source.index("static int has_ch")]
functions = ("hit", "say", "crel", "outing_pick_ds", "outing_contact_ds", "outing_done_ds", "zone_open", "travel_go", "fm_have", "fm_take", "fl_rate", "fl_stand", "fl_days", "fl_settle", "fl_contract", "fl_rows")
gather = re.search(r"enum \{ G_[^;]+;", source)[0]
unit = STUBS + tables + craft + gather + "\nstatic int fl_sel=-1;\n"
unit += "\n".join(function(n) for n in ("cit_mutual","cit_ambient_encounter"))
unit += "\n".join(function(n) for n in functions)
# Helpers are optional only so the same behavioural tests run against baseline.
helpers = ("service_count", "service_cursor", "service_clamp", "service_open", "service_page", "service_row", "service_footer", "service_sig")
unit += "\n" + "\n".join(function(n, True) for n in helpers)
unit += "\n" + "\n".join(function(n) for n in ("fl_act", "has_ch", "isl_can", "isl_make"))
unit += "\n" + "\n".join(function(n, True) for n in ("travel_reason", "travel_choose", "craft_reason", "craft_choose", "farm_choose", "service_keys", "service_touch"))
unit += "\n" + "\n".join(function(n) for n in ("travel_draw", "travel_touch", "craft_draw", "craft_touch", "farm_draw", "farm_touch", "contacts_clamp"))
unit += "\n" + "\n".join(function(n, True) for n in ("contact_stage", "contacts_status", "contacts_reason"))
unit += "\n" + function("contacts_call") + "\n" + function("contacts_keys", True)
unit += "\n" + "\n".join(function(n) for n in ("contacts_draw", "contacts_touch", "obj_acts", "live_hud_hit", "live_modal_open", "free_walk", "live_touch", "live_controls"))
# Execute the exact reached-service branch, with the surrounding movement and
# object-adjacency precondition covered by the existing action/native tests.
arrive = function("arrive")
offset = source.index(arrive) + arrive.index("if(m->act==WORLD_DS_PENDING)")
unit += "\nstatic int reached_service(int i){Sim *m=&sims[i];" + block_at(offset) + "return 0;}\n"
if not function("service_sig", True):
    unit += "\nstatic unsigned service_sig(void){return (unsigned)(uintptr_t)msg;}\n"

TESTS = r'''
static int checks,failures;
#define CHECK(ok,name) do{checks++;if(!(ok)){failures++;fprintf(stderr,"FAIL %s (line %d)\n",name,__LINE__);}}while(0)
static void render(int which){drawn[0]=0;ntext=call_enabled=0;if(which==0)travel_draw();else if(which==1)craft_draw();else if(which==2)farm_draw();else contacts_draw();}
static void key(int k){int f=0;live_controls(k,k,1,0,0,&f);}
static void tap(int x,int y){int f=0;live_controls(KEY_TOUCH,KEY_TOUCH,1,x,y,&f);}
static void reset(void){
    town_resident=town_legacy=0;
    memset(peer_meetings,0,sizeof peer_meetings);live_pacing.ticks=0;
    memset(sims,0,sizeof sims);memset(life,0,sizeof life);memset(crt,0,sizeof crt);memset(cits,0,sizeof cits);memset(objs,0,sizeof objs);memset(fm_stock,0,sizeof fm_stock);
    mode=M_LIVE;opt_on=menu_open=popup=jobui=juke=travel_ui=craft_ui=farm_ui=mg_ui=on_board=0;
    travel_sel=craft_sel=farm_tab=0;fl_sel=0;cur_sim=ctl=0;nsim=2;info_pg=contact_sel=life_ver=ui_ver=0;
    for(int i=0;i<nsim;i++){sims[i].age=4;for(int n=0;n<6;n++)sims[i].need[n]=40;}
    speed=1;cam_on=1;cam_pan=cam_drag=cam_free=0;live_yaw=yaw_t=4000;live_pitch=3000;live_dist=9000;camx=camz=0;
    home_bx=5;home_by=7;lot_bx=8;lot_by=9;zone=0;funds=100;minutes=600;hs_heat=0;nb_ok=1;nb[1][1].lot=LOT_HOUSE;nb[1][1].terrain=BT_GRASS;
    msg=0;msg_t=0;events=trip_count=ledger_skill=opened_site=0;isl_wood=isl_stone=isl_leaves=isl_food=isl_spear=0;room_ok=1;
    st_days=1;fm_built=0;fm_last=1;fm_cdone=fm_egg=fm_milk=0;nobj=0;vbl_n=1;drawn[0]=0;
}
static void travel_checks(void){
    reset();travel_ui=1;life[0].shifts=1;key(KEY_DOWN);key(KEY_DOWN);key(KEY_A);
    CHECK(zone==Z_ISLAND&&funds==65&&trip_count==1,"Travel pad selects island and charges one fare");
    reset();travel_ui=1;life[0].shifts=1;funds=34;travel_touch(128,100);render(0);
    CHECK(travel_ui&&funds==34&&trip_count==0,"Rejected fare leaves life unchanged");
    CHECK(msg&&strstr(drawn,msg),"Travel rejection is rendered inside the open panel");
    CHECK(msg&&strstr(msg,"$35"),"Unaffordable island ticket retains its exact fare");
    reset();travel_ui=1;life[0].shifts=1;life[0].job=1;life[0].lvl=2;funds=10;travel_touch(128,100);render(0);
    CHECK(msg&&strstr(msg,"$35")&&strstr(drawn,"$20 ticket"),"Drawing another unaffordable ticket preserves the selected refusal");
    reset();travel_ui=1;key(KEY_A);CHECK(zone==Z_CITY&&lot_bx==5&&lot_by==7&&trip_count==1,"Travel Home pad uses existing household destination");
    reset();travel_ui=1;home_bx=-1;travel_touch(128,50);render(0);
    CHECK(travel_ui&&!trip_count&&msg&&strstr(drawn,msg),"Missing home retains panel with visible reason");
    reset();travel_ui=1;life[0].shifts=1;hs_heat=80;travel_touch(128,100);render(0);
    CHECK(travel_ui&&funds==100&&!trip_count&&msg&&strstr(drawn,msg),"High heat visibly refuses paid travel");
    reset();travel_ui=1;zone=Z_ISLAND;life[0].shifts=1;travel_touch(128,100);render(0);
    CHECK(travel_ui&&funds==100&&!trip_count&&msg&&strstr(drawn,msg),"Current destination visibly remains in place");
    reset();travel_ui=1;key(KEY_DOWN);key(KEY_DOWN);key(KEY_DOWN);key(KEY_DOWN);key(KEY_A);
    CHECK(mode==M_MAP&&!travel_ui&&!trip_count&&funds==100,"Fifth Travel row opens map without payment");
    reset();travel_ui=1;lot_bx=home_bx;lot_by=home_by;key(KEY_A);render(0);
    CHECK(travel_ui&&!trip_count&&msg&&strstr(drawn,msg),"Already-home travel retains the household and explains why");
    reset();travel_ui=1;key(KEY_DOWN);key(KEY_DOWN);key(KEY_A);render(0);
    CHECK(travel_ui&&travel_sel==2&&!trip_count&&funds==100&&msg&&strstr(drawn,msg),"Locked island keeps the chosen row and visible unlock requirement");
    reset();travel_ui=1;life[0].job=1;life[0].lvl=2;funds=20;key(KEY_DOWN);key(KEY_DOWN);key(KEY_DOWN);key(KEY_A);
    CHECK(zone==Z_TOWN&&funds==0&&trip_count==1,"Promoted household buys the desert ticket at exact funds");
}
static void craft_checks(void){
    reset();craft_ui=1;isl_wood=20;isl_stone=10;isl_leaves=20;
    key(KEY_DOWN);key(KEY_DOWN);key(KEY_DOWN);key(KEY_A);
    CHECK(isl_spear&&isl_wood==18&&isl_stone==9&&isl_leaves==20,"Craft pad makes selected spear with exact resource costs");
    int wood=isl_wood;key(KEY_A);CHECK(isl_wood==wood,"Repeated spear does not charge twice");
    render(1);CHECK(msg&&strstr(drawn,msg),"Craft refusal remains visible");
    reset();craft_ui=1;isl_wood=20;isl_stone=10;isl_leaves=20;key(KEY_RIGHT);key(KEY_A);
    CHECK(has_ch(0x8B)>=0&&isl_wood==10&&isl_leaves==14,"Craft page two reaches Raft");
    int count=nobj;tap(128,74);CHECK(nobj==count&&isl_wood==10,"Blank final recipe row cannot create anything");
    reset();craft_ui=1;isl_wood=20;isl_stone=10;isl_leaves=20;tap(128,50);
    CHECK(nobj==1&&isl_wood==17&&isl_leaves==16,"Whole named Craft row accepts touch");
    reset();craft_ui=1;tap(128,50);render(1);
    CHECK(!nobj&&!isl_wood&&craft_ui&&msg&&strstr(drawn,msg),"Missing materials are visible without mutation");
    reset();craft_ui=1;isl_wood=20;isl_leaves=20;room_ok=0;tap(128,50);render(1);
    CHECK(!nobj&&isl_wood==20&&isl_leaves==20&&msg&&strstr(drawn,msg),"No craft space preserves stock and displays the failure");
}
static void farm_checks(void){
    reset();farm_ui=1;funds=1500;key(KEY_A);
    CHECK((fm_built&1)&&funds==0,"Farm pad builds Barn at exact funds");
    int skill=ledger_skill;key(KEY_A);CHECK(funds==0&&ledger_skill==skill,"Built farm row cannot charge or train twice");
    reset();farm_ui=1;fm_built=1;fm_last=1;st_days=3;key(KEY_RIGHT);key(KEY_DOWN);key(KEY_A);
    CHECK(funds==220&&fm_last==3,"Farm page two reaches seventh Collect row");
    key(KEY_A);CHECK(funds==220,"Collect cannot award the same days again");
    reset();farm_ui=1;fm_stock[0]=3;key(KEY_R);key(KEY_A);
    CHECK(farm_tab==1&&fm_stock[0]==0&&funds==112,"Farm tab keys reach Market and sell current crop");
    reset();farm_ui=1;key(KEY_R);key(KEY_R);key(KEY_A);render(2);
    CHECK(farm_tab==2&&funds==100&&fm_cdone==0&&msg&&strstr(drawn,msg),"Contract shortage keeps selection and gives visible result");
    reset();farm_ui=1;funds=1500;tap(128,50);CHECK(fm_built==1&&funds==0,"Farm named row touch shares purchase behavior");
    reset();farm_ui=1;key(KEY_RIGHT);tap(128,98);CHECK(!fm_built&&funds==100,"Farm final-page empty row has no side effects");
    reset();farm_ui=1;funds=1499;key(KEY_A);render(2);
    CHECK(!fm_built&&funds==1499&&!ledger_skill&&msg&&strstr(drawn,msg),"Farm insufficient funds preserve money and skill with visible result");
    reset();farm_ui=1;fm_milk=2;key(KEY_R);key(KEY_RIGHT);key(KEY_A);
    CHECK(farm_tab==1&&fl_sel==5&&!fm_milk&&funds==120,"Market page two reaches and sells Milk");
    reset();farm_ui=1;st_days=0;fm_stock[0]=3;key(KEY_R);key(KEY_R);key(KEY_A);
    CHECK(farm_tab==2&&fm_cdone==1&&!fm_stock[0]&&funds==121,"Fulfilled contract consumes its exact amount and pays once");
    skill=ledger_skill;key(KEY_A);CHECK(funds==121&&fm_cdone==1&&ledger_skill==skill,"Completed contract does not pay or train again");
}
static void outing_checks(void){
    reset();minutes=960;nb[1][1].lot=LOT_LIBRARY;
    for(int i=1;i<=64;i++)crel(i)->rel=3;
    cits[0]=(Cit){.stage=3,.id=77,.visible=1};
    cits[1]=(Cit){.stage=3,.id=2,.x=32,.visible=1};
    cits[2]=(Cit){.stage=3,.id=3,.x=16,.visible=1};
    CRel *known=crel(3);known->talks=DS_CONTACT_CALLED|3;
    outing_done_ds(0,2);
    CHECK(known->rel==4&&known->talks==(DS_CONTACT_CALLED|4)&&crel(2)->rel==3,"Full protected list still awards the nearest eligible existing guest");
    CHECK(msg&&strstr(msg,"D One")&&strstr(msg,"+1"),"Participant and relationship gain shown");
    CHECK(!ds_contact_find(crt,77),"Failed acquisition never evicts a protected record");
    outing_done_ds(0,2);
    CHECK(known->rel==4&&crel(2)->rel==4,"Daily limit skips the previous guest");
    reset();minutes=960;nb[1][1].lot=LOT_LIBRARY;
    cits[0]=(Cit){.stage=3,.id=7,.x=16,.visible=1};
    cits[1]=(Cit){.stage=3,.id=2,.y=16,.visible=1};
    known=crel(2);known->rel=2;
    outing_done_ds(0,2);
    CHECK(known->rel==3&&msg&&strstr(msg,"New friend")&&strstr(msg,"C One"),"Familiar guest wins equal distance and receives friend feedback");
    CHECK(!ds_contact_find(crt,7),"Previewing candidates creates no extra contacts");
    slv[0]=1;outing_done_ds(0,2);
    CHECK(known->rel==3&&msg&&!strcmp(msg,outing_get(2)->done),"No guest reward from another floor");
    slv[0]=0;
    CHECK(!peer_meetings[0].stamp,"Reading circle alone creates no community meeting");
    cits[0].ps=7007;cits[1].ps=2002;
    outing_done_ds(0,3);
    CHECK(known->rel==4&&!ds_contact_find(crt,7),"Only the main guest spends player contact budget");
    CHECK(msg&&strstr(msg,"met")&&strstr(msg,"+1"),"Community introduction feedback");
    CHECK(bore_peer_recent(peer_meetings,7007,2002,8)==1,"Persistent identity pair met");
    outing_done_ds(0,3);
    CHECK(bore_peer_recent(peer_meetings,7007,2002,8)==1,"Cannot double-credit a meeting");
    live_pacing.ticks=256;
    outing_done_ds(0,3);
    CHECK(bore_peer_recent(peer_meetings,7007,2002,16)==2&&strstr(msg,"again"),"Repeated session recognizes friends");
    reset();minutes=960;nb[1][1].lot=LOT_LIBRARY;
    cits[0]=(Cit){.stage=3,.id=4,.x=16,.visible=1};
    cits[1]=(Cit){.stage=3,.id=5,.x=16,.visible=0};
    outing_done_ds(0,3);
    CHECK(!peer_meetings[0].stamp,"No phantom introduction with hidden resident");
    cits[1].visible=1;cits[1].x=32;
    cits[2]=(Cit){.stage=3,.id=6,.x=48,.visible=1};
    crel(6)->rel=10;
    live_pacing.ticks=256;
    bore_peer_met(peer_meetings,4,6,0);
    outing_done_ds(0,3);
    CHECK(bore_peer_bond(peer_meetings,4,6)==2&&crel(6)->rel==10,"Companion can know the player at max affinity");
    live_pacing.ticks=384;
    outing_done_ds(0,3);
    CHECK(bore_peer_bond(peer_meetings,4,5)==1&&cit_mutual(&cits[1])==4,"Can meet another local while previous pair rests");
    minutes=600;
    CHECK(!outing_contact_ds(0,1),"A stopped walker due at school cannot stay for an outing");
}
static void street_checks(void){
    reset();minutes=960;
    Cit *a=cits,*b=cits+1;
    *a=(Cit){.on=1,.stage=3,.id=7,.x=-23,.dir=2,.ps=persona_town_seed(seed,7)};
    *b=(Cit){.on=1,.stage=3,.id=2,.x=-4,.dir=0,.ps=persona_town_seed(seed,2)};
    blocked=1;
    for(int i=0;i<512;i++)cit_ambient_encounter(i*32);
    CHECK(!a->stop&&!b->stop,"No greeting through a blocked pavement cell");
    blocked=0;
    for(int i=0;i<512&&!a->stop;i++)cit_ambient_encounter(i*32);
    CHECK(a->stop>0&&a->stop==b->stop&&a->greeting==1&&b->greeting==3,"Two walkers between tile centres turn to greet each other");
    CHECK(a->dir==2&&b->dir==0&&a->x==-23&&b->x==-4,"Their original routes and positions survive");
    CHECK(!cit_mutual(a),"Meeting alone cannot grant player affinity");
    crel(2)->rel=1;
    unsigned char record[BORE_PEER_SAVE_BYTES];
    bore_peer_pack(peer_meetings,512,record);
    CHECK(bore_peer_unpack(peer_meetings,0,record,sizeof record),"Greeting saved");
    b->on=0;
    CHECK(cit_mutual(a)==2,"Mutual contact is recognized after leaving the patch and reloading");
    crel(2)->taken=1;
    CHECK(!cit_mutual(a),"A removed street contact is not an introducer");
}
static void contact_checks(void){
    reset();popup=6;town_resident=1;CRel *student=ds_contact_acquire(crt,1);student->rel=4;
    render(3);CHECK(!call_enabled&&strstr(drawn,"14:00"),"Offscreen school displays the real return hour");
    key(KEY_A);CHECK(popup==6&&student->rel==4&&!student->talks&&!events&&sims[0].need[3]==40,"Offscreen school cannot reward a call");
    minutes=14*60;key(KEY_A);CHECK(!popup&&student->rel==5&&sims[0].need[3]==58,"School lets out at the suggested time");
    reset();popup=6;town_resident=1;minutes=2*1440+600;
    CRel *worker=ds_contact_acquire(crt,4);worker->rel=4;
    key(KEY_A);CHECK(popup==6&&!worker->talks&&msg&&strstr(msg,"14:00"),"Offscreen shift blocks the call");
    minutes=600;key(KEY_A);CHECK(!popup&&worker->rel==5,"Same worker answers on a day off");
    reset();town_resident=1;int matches=0;
    for(unsigned id=1;id<=128;id++){
        CRel *friend=&crt[id%DS_CONTACT_CAP];
        *friend=(CRel){.id=(u16)id,.rel=4};
        unsigned r=ds_home_hash((unsigned)seed^id*0x9e3779b9u)%100;
        int stage=r<16?2:r<30?3:r<86?4:5;
        for(int h=0;h<168;h++){
            minutes=h*60+59;
            cits[2]=(Cit){.on=1,.id=(u16)id,.stage=stage};
            int activity=cit_activity(&cits[2]);
            int expected=ds_contact_can_call(friend,h%24);
            if(expected==DS_CALL_OK&&activity!=DS_CIT_OUT&&activity!=DS_CIT_HOME)expected=DS_CALL_BUSY;
            int near=contacts_status(id%DS_CONTACT_CAP);
            cits[2].on=0;
            if(near==expected&&contacts_status(id%DS_CONTACT_CAP)==expected)matches++;
        }
    }
    CHECK(matches==128*168,"A whole week of calls agrees inside and outside the patch");
    reset();popup=6;town_legacy=1;town_resident=1;ds_contact_acquire(crt,1)->rel=4;
    key(KEY_A);CHECK(!popup,"Legacy contact without a stable home retains prior behavior");
    reset();popup=6;CRel *c=ds_contact_acquire(crt,101);c->rel=4;cits[0]=(Cit){.on=1,.stage=2,.id=101};
    render(3);CHECK(!call_enabled,"Working or school contact is not shown callable");
    key(KEY_A);render(3);CHECK(popup==6&&c->rel==4&&c->talks==0&&sims[0].need[3]==40,"Busy call retains contact and does not reward");
    CHECK(msg&&strstr(drawn,msg),"Busy call reason is visible in retained Contacts");
    reset();popup=6;c=ds_contact_acquire(crt,101);c->rel=4;sims[0].age=1;render(3);CHECK(!call_enabled,"Caller age agrees with displayed availability");
    key(KEY_A);CHECK(popup==6&&!c->talks,"Young caller refusal preserves daily counter");
    reset();popup=6;c=ds_contact_acquire(crt,101);c->rel=4;key(KEY_A);
    CHECK(!popup&&c->rel==5&&(c->talks&DS_CONTACT_CALLED)&&sims[0].need[3]==58,"Successful call rewards once with existing daily format");
    popup=6;key(KEY_A);CHECK(popup==6&&c->rel==5&&sims[0].need[3]==58,"Same-day repeat stays in Contacts without reward");
    reset();popup=6;c=ds_contact_acquire(crt,101);c->rel=2;key(KEY_A);CHECK(popup==6&&c->rel==2&&!c->talks,"Not-yet-friend refusal retains list");
    reset();popup=6;c=ds_contact_acquire(crt,101);c->rel=4;minutes=21*60;key(KEY_A);CHECK(popup==6&&!c->talks,"Closed calling hours keep list and counter");
    reset();popup=6;key(KEY_A);CHECK(popup==6&&contact_sel==0,"Empty Contacts are safe");
    reset();popup=6;for(int i=1;i<=7;i++)ds_contact_acquire(crt,(u16)i)->rel=4;
    contact_sel=5;sims[0].age=1;key(KEY_A);render(3);
    CHECK(popup==6&&contact_sel==5&&msg&&strstr(drawn,msg),"Last-page Contacts refusal retains the page and person");
    tap(128,98);CHECK(contact_sel==5&&popup==6,"Empty Contacts row on last page does not change selection");
    tap(128,74);CHECK(contact_sel==6&&popup==6&&sims[0].need[3]==40,"Touch selects the final Contact without calling it");
}
static void ownership_checks(void){
    for(int type=0;type<3;type++)for(int cancel=0;cancel<2;cancel++){
        reset();travel_ui=type==0;craft_ui=type==1;farm_ui=type==2;life[0].shifts=1;isl_wood=30;funds=2000;
        int f=0,k=(cancel?KEY_START:KEY_B)|KEY_A|KEY_TOUCH|KEY_R|KEY_X;
        live_controls(k,k,1,128,50,&f);
        CHECK(!travel_ui&&!craft_ui&&!farm_ui&&!trip_count&&!nobj&&!fm_built&&funds==2000,"Service cancel owns simultaneous confirm and touch");
        CHECK(live_dist==9000&&live_yaw==4000&&yaw_t==4000,"Service closing frame retains camera state");
    }
    reset();craft_ui=1;isl_wood=20;isl_leaves=20;int f=0;live_controls(KEY_A,KEY_A,1,0,0,&f);int n=nobj;
    live_controls(KEY_A,0,1,0,0,&f);CHECK(n==1&&nobj==1,"Held A does not repeat a craft purchase");
    reset();farm_ui=1;static char line[48];strcpy(line,"Need 3 Corn (have 0)");say(line);unsigned before=service_sig();
    strcpy(line,"Need 5 Milk (have 0)");say(line);CHECK(service_sig()!=before,"Same-buffer result changes invalidate panel rendering");
}
static void site_checks(void){
    static const int lots[]={LOT_GAS,LOT_PARK,LOT_SPACE,LOT_HOUSE};
    static const int terrain[]={BT_GRASS,BT_BEACH,BT_GRASS,BT_GRASS};
    static const int want[]={SITE_ROAD,SITE_WATER,SITE_AIR,0};
    for(int k=0;k<4;k++){
        reset();nb[1][1].lot=lots[k];nb[1][1].terrain=terrain[k];z_put(1,1,'a',0);
        const char *labels[8];int codes[8],n=obj_acts(0,labels,codes),found=0;
        for(int j=0;j<n;j++)if(codes[j]==WORLD_HEIST)found++;
        CHECK(found==(want[k]!=0),"Object choices honor road water air and invalid physical sites");
        sims[0].act=WORLD_DS_PENDING;sims[0].act_amt=WORLD_HEIST;sims[0].act_obj=0;reached_service(0);
        CHECK(opened_site==want[k],"Arrival passes actual validated site to existing activity");
    }
    reset();nb[1][1].lot=LOT_SPACE;z_put(1,1,'a',0);sims[0].age=2;const char *labels[8];int codes[8],n=obj_acts(0,labels,codes),found=0;
    for(int j=0;j<n;j++)if(codes[j]==WORLD_HEIST)found++;
    CHECK(!found,"Young resident does not see a vehicle activity");
    sims[0].act=WORLD_DS_PENDING;sims[0].act_amt=WORLD_HEIST;sims[0].act_obj=0;reached_service(0);CHECK(!opened_site,"Arrival revalidates age");
    sims[0].age=4;nb[1][1].lot=LOT_HOUSE;sims[0].act=WORLD_DS_PENDING;reached_service(0);CHECK(!opened_site,"Changed lot cannot retain a vehicle service");
}
int main(void){travel_checks();craft_checks();farm_checks();outing_checks();street_checks();contact_checks();ownership_checks();site_checks();printf("DS services: %d checks, %d failures\n",checks,failures);return failures?1:0;}
'''
unit += TESTS
with tempfile.TemporaryDirectory(prefix="bore2-ds-services-") as temporary:
    cfile = Path(temporary) / "services.c"
    binary = cfile.with_suffix("")
    cfile.write_text(unit)
    cc = shlex.split(os.environ.get("CC", "cc"))
    flags = ["-std=c99", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-Wno-unused-variable", "-Wno-misleading-indentation"]
    includes = [f"-I{ROOT / d}" for d in ("ports/dsi/source", "ports/host/shim", "src")]
    subprocess.run(cc + flags + includes + [str(cfile), "-o", str(binary)], check=True)
    raise SystemExit(subprocess.call([binary]))
