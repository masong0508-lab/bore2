#!/usr/bin/env python3
"""Exercise production DS navigation transitions with narrow hardware stubs.

--source accepts the pre-change main.c: adapters contain its original inline
Map/Continue/editor statements verbatim, allowing behavioral RED evidence.
"""
import argparse
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--source', type=Path, default=ROOT / 'ports/dsi/source/main.c')
args = ap.parse_args()
src = args.source.read_text()

def block(start):
    begin = src.index('{', start)
    depth = 0
    for m in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', src[begin:], re.S):
        if m[0] == '{': depth += 1
        elif m[0] == '}':
            depth -= 1
            if not depth: return src[begin:begin + m.end()]
    raise AssertionError('unclosed function')

def function(name):
    m = re.search(r'^static [^\n;{]*\b' + name + r'\([^\n]*?\)\s*\{', src, re.M)
    return src[m.start():src.index('{', m.start())] + block(m.start()) if m else None

new = function('map_navigation_back') is not None
parts = []
if new:
    parts += [function(n) for n in ('map_navigation_back','map_visit','title_continue','menu_save_title','editor_controls','new_household','title_begin','title_choose','household_choose')]
else:
    start = src.index('if (down & KEY_START) { seed =', src.index('} else if (mode == M_MAP)'))
    parts.append('static int map_navigation_back(int down) { if(down & KEY_START) ' + block(start) + ' return 0; }')
    start = src.index('if (enter && !ne_on) { BInfo b;')
    parts.append('static void map_visit(void) ' + block(start))
    start = src.index('if (sav_have >= 0 && sav_apply()) { say("Welcome back!"); }')
    end = src.index('   // (D37: saved on a trip', start)
    parts.append('static int title_continue(void) { ' + src[start:end].rstrip().removesuffix('}') + ' return mode==M_LIVE; }')
    start = src.index('else if (k == 5) { if (sav_ok() && lot_bx >= 0) sav_write();')
    parts.append('static int menu_save_title(void) ' + block(start)[:-1] + ' return mode==M_TITLE; }')
    floor_line = next(l for l in src.splitlines() if 'if ((down & KEY_A) && tool == 0)' in l)
    parts.append(function('new_household'))
    parts.append('static int editor_controls(int down) { if(mode==M_BUY && pick>=0 && (down&KEY_B))pick=-1; if(mode==M_BUILD){' + floor_line + '} return down; }')

stub = r'''
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char u8; typedef unsigned u32;
#include "native_life.h"
static BorePeerMeeting peer_meetings[BORE_PEER_SLOTS];
enum { M_MAP,M_LIVE,M_BUY,M_BUILD,M_CAS,M_TITLE,KEY_A=1,KEY_B=2,KEY_START=8,KEY_TOUCH=4096,
       BT_SEA=99,BM_GEN_CURRENT=8,UI_BACK=1,UI_OK=2,Z_CITY=0,GN=13,UPN=3 };
typedef struct { int age,need[6],x,y,tx,ty,wx,wy,act,act_left; u8 skin,hair,hcol,shirt,beard,fc,pm[8],cc[6]; } Sim;
enum { PMN=8 };
typedef struct { int terrain; } BInfo;
static Sim sims[6]; static char sname[6][20]; static u8 slv[6],flr[GN][GN],uflr[UPN][GN][GN];
static int mode,lot_bx,lot_by,sel_x,sel_y,nsim,ctl,cur_sim,home_bx,home_by,nb_ok,zone,seed,frames,town_legacy,town_resident,bm_gen;
static int nown,lsv_n,lsv_next,cur_set,map_x0,map_y0,dirty,forced,pick,ne_on,menu_open,popup,jobui,juke,travel_ui,craft_ui,farm_ui;
static int cam_drag,cam_free,drag,drag_card,move_obj,life_ver,ui_ver,action_sel,household_sel,help_page,title_help,title_new_kind,title_confirm_sel,buy_categories;
static int sav_have,slot_sel,title_rd,info_pg,ed_lv,LV,pcx,pcy,tool,pal,minutes,funds,held,down;
static int sav_worlds=1, sav_active, title_latest, title_worlds, title_setup;
static struct { int saved; } title_cards[3];
static int title_del_armed,isl_wood,isl_stone,isl_leaves,isl_spear,isl_shells,isl_food,isl_secrets,st_days,st_born,st_died,rt_jump;
static u8 csx[6][8]; enum { NHAIRD=26,BEARDV=0 };
#define CLAMP(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
static void farm_reset(void){} static void mg_reset(void){} static void trg_begin(void){} static void pacing_reset(void){}
static void cas_enter(void){} static void opt_enter(void){}
static int stage_of(int age){return age<3?0:4;}
static u32 lot_seed,lastsig; static int reset_calls,entered,placed,save_calls,save_ok,write_ok,apply_ok,spawn_calls,stopped;
static int MW=32,MH=20,BM_N=1024; static const char *message;
static void say(const char *s){message=s;}
static int starter_price(const BInfo *b,int x,int y){(void)x;(void)y;return b->terrain==BT_SEA?0:100;}
static int sav_ok(void){return save_ok;}
static int sav_write(void){save_calls++;return write_ok;}
static void sav_probe(void){}
static void title_scan(void){}
static void title_open_worlds(void){title_worlds=1;}
static int sav_apply(void){return apply_ok;}
static void ui_snd(int n){(void)n;}
static void gf_stop(void){stopped++;}
static void set_mode(int m){mode=m;}
static void city_spawn(void){spawn_calls++;}
static void nb_load(void){nb_ok=1;}
static void bm_new(u32 s){(void)s;}
static void pop_build(void){}
static void life_reset(void){reset_calls++;}
static int bm_capital(void){return 1;}
static void town_pick(int n){(void)n;}
static void ds_mapview_follow(int *a,int *b,int c,int d,int e,int f,int g,int h){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;}
static int terrain;
static void bm_block(int x,int y,BInfo *b){(void)x;(void)y;b->terrain=terrain;}
static void own_add(int x,int y){(void)x;(void)y;nown++;}
static int lot_owned(int x,int y){(void)x;(void)y;return nown>0;}
static void lot_save(void){}
static void lot_enter(int x,int y){lot_bx=x;lot_by=y;entered++;}
static void place_sims(void){placed++;for(int i=0;i<nsim;i++){slv[i]=0;sims[i].x=16+i*16;sims[i].y=160;sims[i].act=-1;sims[i].act_left=0;}}
static void lot_reset(void){reset_calls++;nsim=3;ctl=cur_sim=0;memset(sims,0,sizeof sims);memset(sname,0,sizeof sname);}

static void live_clear_panels(void){menu_open=popup=jobui=juke=travel_ui=craft_ui=farm_ui=0;cam_drag=0;}
static void lot_go(int x,int y){lot_save();lot_enter(x,y);place_sims();city_spawn();nb_ok=1;live_clear_panels();set_mode(M_LIVE);life_ver++;}
static void build_apply(int cell){int x=cell%GN,y=cell/GN;if(LV)uflr[LV-1][y][x]=(u8)pal;else flr[y][x]=(u8)pal;ui_ver++;}
'''

tests = r'''
static int checks,failures;
#define CHECK(v,s) do{checks++;if(!(v)){failures++;fprintf(stderr,"FAIL %s\n",s);}}while(0)
static void reset(void){
 mode=M_LIVE;lot_bx=55;lot_by=66;sel_x=60;sel_y=70;nsim=6;ctl=cur_sim=4;home_bx=55;home_by=66;
 nb_ok=1;zone=Z_CITY;seed=1234;frames=10;bm_gen=8;nown=3;lsv_n=4;lsv_next=1;cur_set=1;ne_on=0;
 minutes=700;funds=3500;menu_open=popup=jobui=juke=travel_ui=craft_ui=farm_ui=0;
 cam_drag=drag=drag_card=0;move_obj=pick=-1;ed_lv=LV=2;pcx=4;pcy=5;tool=0;pal=3;terrain=0;
 sav_have=0;slot_sel=0;title_cards[0].saved=1;title_new_kind=title_help=title_confirm_sel=0;save_ok=write_ok=apply_ok=1;reset_calls=entered=placed=save_calls=spawn_calls=0;
 memset(flr,0,sizeof flr);memset(uflr,0,sizeof uflr);memset(sims,0,sizeof sims);
 for(int i=0;i<6;i++){sprintf(sname[i],"Family%d",i);sims[i].age=20+i;sims[i].need[0]=33+i;sims[i].x=41+i;slv[i]=(u8)(i%4);}
}
int main(void){
 for(int key=KEY_B;key<=KEY_START;key*=4){reset();mode=M_MAP;map_navigation_back(key);
 CHECK(mode==M_LIVE,"Map back/start resumes Live");CHECK(seed==1234&&nown==3&&lsv_n==4&&lsv_next==1,"Map back/start preserves world edits and ownership");
 CHECK(!reset_calls&&nsim==6&&ctl==4&&sims[4].need[0]==37,"Map return preserves household");}
 reset();mode=M_MAP;ne_on=1;map_navigation_back(KEY_B);CHECK(!ne_on&&mode==M_MAP,"Map editor Back closes editor before map");
 reset();mode=M_MAP;lot_bx=-1;map_navigation_back(KEY_B);CHECK(mode==M_TITLE&&!reset_calls,"First home selection Back returns safely");
 reset();mode=M_MAP;Sim before[6];char names[6][20];memcpy(before,sims,sizeof before);memcpy(names,sname,sizeof names);map_visit();
 CHECK(mode==M_LIVE&&lot_bx==60&&lot_by==70,"Map visit reaches chosen lot");
 CHECK(nsim==6&&ctl==4&&!reset_calls&&!memcmp(names,sname,sizeof names),"Map visit preserves six-member family identity");
 for(int i=0;i<6;i++)CHECK(sims[i].age==before[i].age&&sims[i].need[0]==before[i].need[0],"Map visit preserves each resident age/needs");
 reset();mode=M_MAP;sel_x=lot_bx;sel_y=lot_by;map_visit();CHECK(!placed&&ctl==4&&slv[4]==0&&sims[4].x==45,"Reenter current lot preserves position and controlled member");
 reset();mode=M_MAP;terrain=BT_SEA;map_visit();CHECK(mode==M_MAP&&!entered&&!reset_calls,"Cannot visit sea");
 reset();mode=M_TITLE;slv[4]=2;title_continue();CHECK(mode==M_LIVE&&ctl==4&&slv[4]==2&&sims[4].x==45&&!placed,"Continue resumes current lot/member/storey without respawn");
 reset();mode=M_TITLE;apply_ok=0;title_continue();CHECK(mode==M_TITLE&&!reset_calls,"Damaged Continue keeps save and title");
 reset();mode=M_TITLE;sav_have=-1;title_continue();CHECK(mode==M_TITLE&&!reset_calls,"No save Continue does not start unintended life");
 reset();write_ok=0;menu_save_title();CHECK(mode==M_LIVE&&save_calls==1,"Failed save retains live session");
 reset();save_ok=0;menu_save_title();CHECK(mode==M_LIVE&&!save_calls,"Missing save storage retains live session");
 reset();menu_save_title();CHECK(mode==M_TITLE&&save_calls==1,"Successful save permits Title");
 reset();mode=M_BUY;pick=7;editor_controls(KEY_B|KEY_A);CHECK(mode==M_BUY&&pick==-1,"First Buy Back cancels selected item");
 editor_controls(KEY_B);CHECK(mode==M_LIVE,"Second Buy Back returns to Live");
 reset();mode=M_BUILD;drag=3;editor_controls(KEY_START|KEY_A);CHECK(mode==M_LIVE&&!drag,"Start leaves editor without painting");
 CHECK(!flr[5][4]&&!uflr[1][5][4],"Editor exit frame does not mutate a floor");
 reset();mode=M_BUILD;editor_controls(KEY_A);CHECK(uflr[1][5][4]==3&&!flr[5][4],"Build A applies validated active-storey floor action");
 printf("DS play transitions: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
'''

if new:
    extra = r"""
+ reset();mode=M_TITLE;int oldsave=save_calls;title_choose(1);
+ CHECK(title_new_kind==1&&title_confirm_sel==0&&mode==M_TITLE&&!reset_calls,"New life keeps existing save until explicit confirmation");
+ CHECK(save_calls==oldsave&&sav_have==0,"Selecting New life never writes over a save");
+ bore_peer_met(peer_meetings,12,18,5);
+ title_begin(0,5678);CHECK(mode==M_CAS&&seed==5678&&lsv_n==0&&nown==0&&lot_bx<0,"Confirmed new life clears prior edited lots and ownership in memory");
+ CHECK(bore_peer_recent(peer_meetings,12,18,5)==0,"Confirmed new life clears runtime peer history");
+ CHECK(town_resident&&!town_legacy,"New life uses stable residence identities");
+ CHECK(sav_have==0&&!save_calls,"Confirmed new life still keeps old saved bytes");
+ reset();mode=M_TITLE;sav_have=-1;title_cards[0].saved=0;title_choose(1);CHECK(mode==M_CAS&&!save_calls,"Create a Bore starts existing creator without save write");
+ for(int who=0;who<6;who++){reset();household_sel=who;popup=7;household_choose();CHECK(ctl==who&&cur_sim==who&&!popup,"Every grown household member selectable");}
+ reset();sims[1].age=1;household_sel=1;popup=7;household_choose();CHECK(ctl==4&&cur_sim==1&&info_pg==0,"Baby is inspected without changing controlled Bore");
+ reset();household_sel=999;household_choose();CHECK(ctl==5&&cur_sim==5,"Household selection clamps after resize");
+ reset();nsim=0;popup=7;household_choose();CHECK(!popup,"Empty household screen closes safely");
+""".replace('\n+','\n')
    tests = tests.replace(' printf("DS play transitions:', extra + ' printf("DS play transitions:')

with tempfile.TemporaryDirectory(prefix='ds-play-flow-') as tmp:
    c = Path(tmp)/'flow.c'; exe = Path(tmp)/'flow'
    c.write_text(stub + '\n'.join(parts) + tests)
    subprocess.run(['cc','-std=c99','-I'+str(ROOT/'src'),'-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(c),'-o',str(exe)],check=True)
    result = subprocess.run([str(exe)])
    if result.returncode: raise SystemExit(result.returncode)


if new:
    # Keep the actual main-loop editor branch: a helper-only test cannot catch
    # ui_down changing mode halfway through a pass, before stale A/camera work.
    editor_body = block(src.index('} else {   // BUY / BUILD:'))
    # The real toolbar dispatch is the prefix of ui_down. Furniture/painting
    # touch branches are unreachable in these title-bar exit regressions.
    toolbar = function('ui_down').split('    if (hit(210,')[0] + '}\n'
    editor_stub = r'''
enum { KEY_SELECT=4,KEY_UP=64,KEY_DOWN=128,KEY_LEFT=32,KEY_RIGHT=16,
       KEY_L=512,KEY_R=256,KEY_X=1024,KEY_Y=2048 };
static int steps=2,cat,bpage,prot,nobj,bb_dist,bb_yaw,bb_pitch,o_cam=1;
static int yaw,pitch,dist,msg_t,last_tx,last_ty,simulation_calls,draw_calls,place_calls;
static unsigned sig; static const char *msg;
static unsigned short *scr,*offbuf,*scr_sub;
static struct { int px,py; } tp;
static int hit(int x,int y,int w,int h,int tx,int ty){return tx>=x&&tx<x+w&&ty>=y&&ty<y+h;}
static int keysUp(void){return 0;}
static void ui_hold(int x,int y){(void)x;(void)y;}
static void ui_up(void){}
static void catalog_touch(int x,int y){(void)x;(void)y;}
static void catalog_keys(int d){(void)d;}
static void place_here(void){place_calls++;}
static void sims_step(int frame){(void)frame;simulation_calls++;}
static void simulation_advance(int count,int before,int modal){(void)before;(void)modal;simulation_calls+=count;}
static void draw_ui(void){draw_calls++;}
static void off_show(unsigned short *p){(void)p;}
#define DBGT(k,...) do{__VA_ARGS__;}while(0)
'''
    editor_tests = r'''
static int checks,failures;
#define CHECK(v,s) do{checks++;if(!(v)){failures++;fprintf(stderr,"FAIL editor frame %s\n",s);}}while(0)
static void reset_editor(int start){
 mode=start;ed_lv=LV=2;pick=start==M_BUY?0:-1;pcx=4;pcy=5;tool=0;pal=3;
 drag=drag_card=0;bb_dist=12500;bb_yaw=3000;bb_pitch=3900;
 yaw=777;pitch=888;dist=999;simulation_calls=draw_calls=place_calls=0;
 memset(flr,0,sizeof flr);memset(uflr,0,sizeof uflr);
}
int main(void){
 for(int start=M_BUY;start<=M_BUILD;start++)for(int target=M_MAP;target<=M_LIVE;target++)for(int direction=0;direction<2;direction++){
  reset_editor(start);tp.px=target*52+25;tp.py=8;
  held=KEY_TOUCH|(direction?KEY_Y:KEY_X);down=KEY_TOUCH|KEY_A|(direction?KEY_R:KEY_L);
  editor_frame();
  CHECK(mode==target,"visible toolbar reaches requested Map/Live mode");
  CHECK(!flr[5][4]&&!uflr[1][5][4]&&!place_calls,"touch exit plus A does not paint or buy");
  CHECK(bb_dist==12500&&bb_yaw==3000&&bb_pitch==3900,"touch exit does not apply held editor camera controls");
  CHECK(yaw==777&&pitch==888&&dist==999,"touch exit does not assign editor render camera");
  CHECK(!simulation_calls&&!draw_calls,"touch exit skips remaining editor simulation and screen draw");
 }
 reset_editor(M_BUILD);held=0;down=KEY_A;editor_frame();
 CHECK(uflr[1][5][4]==3&&!flr[5][4],"ordinary Build A still paints active storey");
 CHECK(draw_calls==1,"ordinary editor frame still draws");
 printf("DS editor frame: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
'''
    with tempfile.TemporaryDirectory(prefix='ds-editor-frame-') as tmp:
        c=Path(tmp)/'editor.c';exe=Path(tmp)/'editor'
        c.write_text(stub + editor_stub + toolbar + function('editor_controls') +
                     '\nstatic void editor_frame(void)' + editor_body + editor_tests)
        subprocess.run(['cc','-std=c99','-I'+str(ROOT/'src'),'-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(c),'-o',str(exe)],check=True)
        result=subprocess.run([str(exe)])
        if result.returncode: raise SystemExit(result.returncode)

if new:
    menu_path = ROOT / 'ports/dsi/source/ds_menu.h'
    fonts_path = ROOT / 'ports/dsi/source/ds_fonts.h'
    # These are the shipped font metrics and production wrapping algorithm,
    # not a character-count approximation of what fits on a DS.
    font_unit = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char u8; typedef signed char s8; typedef unsigned short u16;
""" + f'#include "{menu_path}"\n#include "{fonts_path}"\n'
    font_unit += r"""
enum { FS_BODY=1,FS_HEAD=2,FS_SMALL=3,FS_NUM=4,FS_TITLE=5 };
static int t_tight,ink_chars,lines;
static void text(int x,int y,int f,u16 c,const char *s){(void)x;(void)y;(void)f;(void)c;lines++;for(;*s;s++)if(*s!=' ')ink_chars++;}
"""
    for name in ('fnt','tw','fit_font','ui_wrap'):
        if name=='fit_font':
            font_unit += next(line for line in src.splitlines() if line.startswith('static const u8 FS_SMALLER')) + '\n'
        font_unit += function(name) + '\n'
    start=src.index('static const char *const HELP_TEXT[DS_HELP_PAGES][4]')
    end=src.index('static void help_draw',start)
    font_unit += src[start:end]
    font_unit += r"""
static int fail,checks;
#define CHECK(v,s) do{checks++;if(!(v)){fail++;fprintf(stderr,"FAIL layout %s\n",s);}}while(0)
int main(void){
 for(int tab=0;tab<4;tab++){
  CHECK(fit_font(FS_BODY,52,DS_MENU_TABS[tab])!=0,"tab label fits without truncation");
  for(int row=0;row<DS_MENU_COUNT[tab];row++){
   CHECK(tw(FS_BODY,DS_MENU_ROWS[tab][row].label)<=224,"full row label fits");
   CHECK(tw(FS_SMALL,DS_MENU_ROWS[tab][row].help)<=240,"selected explanation fits");
   CHECK(ds_menu_action(tab,row)==DS_MENU_ROWS[tab][row].action,"visible action dispatch identity");
   int y=DS_ROW_Y+24*row;for(int dx=0;dx<240;dx+=239)for(int dy=0;dy<24;dy+=23)
    CHECK(ds_row_hit(8+dx,y+dy,DS_ROW_Y,DS_MENU_COUNT[tab])==row,"row corner hits same visible action");
  }
 }
 CHECK(ds_row_hit(8,158,DS_ROW_Y,5)==-1,"help region cannot activate last row");
 CHECK(ds_row_hit(7,50,DS_ROW_Y,5)==-1,"outside list cannot activate row");
 CHECK(ds_row_hit(248,50,DS_ROW_Y,5)==-1,"right edge cannot activate row");
 CHECK(ds_menu_action(-1,0)==-1&&ds_menu_action(4,0)==-1&&ds_menu_action(0,4)==DM_ADOPT&&ds_menu_action(0,5)==-1,"invalid tab/row rejected");
 CHECK(ds_help_page(0,-1)==DS_HELP_PAGES-1&&ds_help_page(DS_HELP_PAGES-1,1)==0,"Help wraps from either end");
 for(int pg=0;pg<DS_HELP_PAGES;pg++)for(int i=0;i<4;i++){
  const char *s=HELP_TEXT[pg][i];int chars=0;for(const char*p=s;*p;p++)if(*p!=' ')chars++;
  ink_chars=lines=0;ui_wrap(12,29+i*33,232,10,3,FS_BODY,0,s);
  CHECK(ink_chars==chars&&lines<=3,"entire help paragraph fits three real-font lines");
 }
 printf("DS flow layout: %d checks, %d failures\n",checks,fail);return fail?1:0;
}
"""
    with tempfile.TemporaryDirectory(prefix='ds-flow-layout-') as tmp:
        c=Path(tmp)/'layout.c';exe=Path(tmp)/'layout'
        c.write_text(font_unit)
        subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Wno-unused-function',str(c),'-o',str(exe)],check=True)
        raise SystemExit(subprocess.call([str(exe)]))
