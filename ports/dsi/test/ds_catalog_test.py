#!/usr/bin/env python3
"""Run the real DS catalog/touch/placement/editor frame with hardware stubs.

--source permits the preceding main.c for behavioral RED evidence. Catalog,
input ownership and transaction decisions are production code; drawing, trait
discount lookup and external life notifications are disclosed boundaries.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[3]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--source', type=Path, default=ROOT/'ports/dsi/source/main.c')
ap.add_argument('--sanitize', action='store_true', help='Check handler memory accesses and undefined behavior')
args = ap.parse_args()
src = args.source.read_text()

def block(start):
    begin = src.index('{', start)
    depth = 0
    for m in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', src[begin:], re.S):
        if m[0] == '{': depth += 1
        elif m[0] == '}':
            depth -= 1
            if not depth: return src[begin:begin+m.end()]
    raise AssertionError('unclosed function')

def function(name):
    m = re.search(r'^static [^\n;{]*\b'+name+r'\([^\n]*?\)\s*\{', src, re.M)
    return src[m.start():src.index('{',m.start())]+block(m.start()) if m else None

new = function('catalog_keys') is not None
stub = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8;typedef unsigned short u16;typedef signed short s16;typedef unsigned u32;
#define C15(r,g,b) ((u16)((r)|((g)<<5)|((b)<<10)|0x8000))
#define CLAMP(v,a,b) ((v)<(a)?(a):(v)>(b)?(b):(v))
'''+f'#include "{ROOT / "ports/dsi/source/ds_items.h"}"\n'+r'''
enum { M_MAP,M_LIVE,M_BUY,M_BUILD, GN=13,UPN=3,PX=2,PY=22,
KEY_A=1,KEY_B=2,KEY_SELECT=4,KEY_START=8,KEY_RIGHT=16,KEY_LEFT=32,
KEY_UP=64,KEY_DOWN=128,KEY_R=256,KEY_L=512,KEY_X=1024,KEY_Y=2048,KEY_TOUCH=4096,
WN_BUY=1, CATALOG_ROWS=5,CATALOG_Y=48,CATALOG_H=24 };
typedef struct {u8 x,y,c,i,rot;} Obj;
static Obj objs[400];static int nobj,occ_ok,LV,ed_lv,ctl,dog_have,life_ver;
static u8 flr[GN][GN],uflr[UPN][GN][GN],hwl[GN+1][GN],vwl[GN][GN+1];
static u8 uhwl[UPN][GN+1][GN],uvwl[UPN][GN][GN+1];
#define OBJ_ID(o) (((o)->c<<2)|(o)->i)
#define OBJ_LV(o) ((o)->rot>>2)
#define IT_OF(o) (&ITEMS[OBJ_ID(o)])
#define FLv(l) ((l)?uflr[(l)-1]:flr)
#define HWv(l) ((l)?uhwl[(l)-1]:hwl)
#define VWv(l) ((l)?uvwl[(l)-1]:vwl)
static int mode,cat,pick,pcx,pcy,prot,tool,pal,funds,ui_ver;
static u8 tab_id[NTAB][64];static int tab_n[NTAB],bpage,bsel,buy_categories,bcat_page,bcat_sel;
static int drag,drag_card,dsx,dsy,drag_item,wall_val,move_obj,last_tx,last_ty,cam_drag;
static int held,down,up,steps=2,forced,msg_t,bb_dist,bb_yaw,bb_pitch,o_cam=1,yaw,pitch,dist;
static unsigned sig,lastsig;static const char *msg;static u16 *scr,*offbuf,*scr_sub;
static struct {int px,py;} tp;static int notifications,simulation_calls,discount=100;
static int dtr[6];
static int trf_shop(const int *t,int price){(void)t;return price*discount/100;}
static void say(const char*s){msg=s;msg_t=150;}
static struct {int hun;} dog;static void dog_reset(void){}static void life_ev(int a,int b,int c){(void)a;(void)b;(void)c;notifications++;}
static void set_mode(int m){mode=m;}
static int hit(int x,int y,int w,int h,int tx,int ty){return tx>=x&&tx<x+w&&ty>=y&&ty<y+h;}
static void obj_fp(const Obj*o,int*w,int*h){const Item*it=IT_OF(o);*w=o->rot&1?it->fl:it->fw;*h=o->rot&1?it->fw:it->fl;}
static int obj_at(int x,int y){for(int i=0;i<nobj;i++){int w,h;obj_fp(&objs[i],&w,&h);if(OBJ_LV(&objs[i])==LV&&x>=objs[i].x&&x<objs[i].x+w&&y>=objs[i].y&&y<objs[i].y+h)return i;}return -1;}
static void obj_cancel_use(int i){(void)i;}static void obj_delete(int i){memmove(objs+i,objs+i+1,(nobj-i-1)*sizeof *objs);nobj--;}
static int roof_st;
static int keysUp(void){return up;}
static void simulation_advance(int n,int a,int b){(void)a;(void)b;simulation_calls+=n;}
static void draw_ui(void){}static void off_show(u16*p){(void)p;}
#define DBGT(k,...) do{__VA_ARGS__;}while(0)
'''
parts=[]
for name in ('shop_pr','tabs_init','tab_pages','catalog_count','catalog_pages','catalog_clamp','catalog_page','catalog_category','catalog_choose','catalog_keys','catalog_touch','stairs_below','lot_touch','edge_at','fp_free','place_here','floor_ok','build_apply','buy_card_pos','ui_down','ui_hold','ui_up','editor_controls'):
    f=function(name)
    if f:parts.append(f)
parts.append('static void editor_frame(void)'+block(src.index('} else {   // BUY / BUILD:')))
tests=r'''
static int checks,fail;
#define CHECK(v,s) do{checks++;if(!(v)){fail++;fprintf(stderr,"FAIL catalog %s\n",s);}}while(0)
static void reset(void){mode=M_BUY;cat=bpage=bsel=buy_categories=bcat_page=bcat_sel=0;pick=-1;
 pcx=pcy=6;prot=tool=LV=ed_lv=0;pal=1;funds=100000;discount=100;nobj=dog_have=notifications=0;
 drag=drag_card=cam_drag=0;move_obj=-1;held=down=up=0;msg="";msg_t=0;
 bb_dist=12500;bb_yaw=3000;bb_pitch=3900;simulation_calls=0;
 memset(objs,0,sizeof objs);memset(flr,0,sizeof flr);memset(uflr,0,sizeof uflr);tabs_init();}
static void key(int k){held=down=k;up=0;editor_frame();held=down=0;}
int main(void){
 reset();int first=tab_id[0][0];key(KEY_A);
 CHECK(pick==first,"A selects visible item from browser");CHECK(!nobj&&funds==100000,"selecting A does not also place or charge");
 reset();pick=first;key(KEY_R);CHECK(prot==1,"R rotates placement once");CHECK(bb_yaw==3000,"R placement rotation does not also rotate camera");
 reset();discount=50;funds=shop_pr(&ITEMS[first]);
 TOUCH_FIRST
 ui_up();CHECK(pick==first,"touch accepts exact effective discounted price");
 CHECK(!nobj&&funds==shop_pr(&ITEMS[first]),"touch selection and release cannot buy");
 EXTENDED
 printf("DS catalog: %d checks, %d failures\n",checks,fail);return fail?1:0;
}
'''.replace('TOUCH_FIRST','ui_down(128,60);' if new else 'ui_down(80,48);')
extended=r'''
 for(int t=0;t<NTAB;t++){
  reset();catalog_category(t);int count=tab_n[t];CHECK(tab_pages()==(count+4)/5,"five rows per item page");
  for(int q=0;q<count;q++){bsel=q;bpage=q/5;catalog_clamp();int id=tab_id[t][q];int before=funds;
   key(KEY_A);CHECK(pick==id&&!nobj&&funds==before,"every item is reachable by pad without payment");key(KEY_B);
   CHECK(mode==M_BUY&&pick<0&&bsel==q&&bpage==q/5,"placement Back retains list position");}
  int old=tab_n[t];tab_n[t]=0;bpage=99;bsel=99;catalog_clamp();key(KEY_A);
  CHECK(pick<0&&catalog_pages()==1&&bsel==0&&bpage==0,"empty category is safe");tab_n[t]=old;
 }
 reset();key(KEY_DOWN);CHECK(bsel==1,"Down moves item focus");key(KEY_UP);CHECK(bsel==0,"Up returns focus");
 key(KEY_LEFT);CHECK(bpage==tab_pages()-1&&bsel==bpage*5,"Left wraps pages to last page");
 key(KEY_RIGHT);CHECK(bpage==0&&bsel==0,"Right wraps to first page");
 key(KEY_L);CHECK(cat==NTAB-1&&bb_yaw==3000,"L changes category without camera movement");
 key(KEY_R);CHECK(cat==0&&bb_yaw==3000,"R changes category without camera movement");
 reset();ui_down(128,32);CHECK(buy_categories&&pick<0,"visible category bar opens named picker");
 for(int t=0;t<NTAB;t++){buy_categories=1;bcat_sel=t;bcat_page=t/5;key(KEY_A);CHECK(!buy_categories&&cat==t&&pick<0,"all named categories selectable");}
 reset();ui_down(128,32);key(KEY_B|KEY_A);CHECK(!buy_categories&&mode==M_BUY&&pick<0&&!nobj,"category Back consumes confirm");
 key(KEY_B|KEY_A);CHECK(mode==M_LIVE&&!nobj,"browser Back consumes confirm and leaves");
 reset();pick=first;key(KEY_START|KEY_B|KEY_A);CHECK(mode==M_LIVE&&!nobj,"Start always exits even with Back and confirm");
 reset();buy_categories=1;key(KEY_START);CHECK(mode==M_LIVE&&!buy_categories,"Start exits category picker");
 reset();funds=ITEMS[first].price-1;key(KEY_A);CHECK(pick<0&&!nobj&&strstr(msg,"wallet"),"unaffordable pad selection stays in browser with reason");
 reset();funds=0;ui_down(128,60);ui_up();CHECK(pick<0&&!nobj&&strstr(msg,"wallet"),"unaffordable touch selection stays in browser");
 reset();bpage=tab_pages()-1;bsel=bpage*5;int last=tab_n[0]-bpage*5;
 if(last<5){ui_down(128,48+last*24+5);ui_up();CHECK(pick<0&&!nobj,"blank last-page rows cannot select");}
 reset();ui_down(128,60);ui_hold(22,130);ui_up();CHECK(pick<0&&!nobj,"dragging off a browser row cancels selection");
 reset();ui_down(128,60);ui_up();CHECK(pick==first&&!nobj,"tap release enters placement");ui_up();CHECK(!nobj,"duplicate release cannot buy");
 reset();tp.px=128;tp.py=60;held=KEY_TOUCH|KEY_X;down=KEY_TOUCH|KEY_A|KEY_R;editor_frame();
 CHECK(pick<0&&!nobj&&bb_dist==12500&&bb_yaw==3000,"touch browser press owns combined pad/camera input");
 down=KEY_A|KEY_R;held=KEY_X;up=KEY_TOUCH;editor_frame();up=down=held=0;
 CHECK(pick==first&&!nobj&&prot==0&&bb_dist==12500&&bb_yaw==3000,"selection release frame cannot place rotate or zoom");
 reset();key(KEY_A);key(KEY_A);CHECK(nobj==1&&funds==100000-ITEMS[first].price&&notifications==1,"separate placement A buys once at displayed price");
 key(KEY_A);CHECK(nobj==1&&funds==100000-ITEMS[first].price,"occupied placement cannot charge again");
 reset();discount=50;funds=shop_pr(&ITEMS[first]);key(KEY_A);key(KEY_A);CHECK(nobj==1&&funds==0,"discounted exact-funds purchase succeeds");
 reset();ed_lv=LV=2;key(KEY_A);key(KEY_A);CHECK(!nobj&&funds==100000,"upper-floor void cannot charge");
 uflr[1][6][6]=1;key(KEY_A);CHECK(nobj==1&&OBJ_LV(&objs[0])==2&&funds==100000-ITEMS[first].price,"valid upper-floor placement keeps storey");
 reset();pick=ID_STAIRS;ed_lv=LV=UPN;uflr[UPN-1][6][6]=1;place_here();CHECK(!nobj&&funds==100000,"top-storey stairs cannot charge");
 reset();pick=48;funds=150;place_here();CHECK(dog_have&&!nobj&&funds==0,"puppy uses existing unique pet purchase");pick=48;funds=150;place_here();CHECK(funds==150&&!nobj,"duplicate puppy cannot charge");
 reset();pick=48;funds=150;ui_down(80,80);tp.px=80;tp.py=80;down=KEY_A;held=KEY_TOUCH;editor_frame();
 CHECK(dog_have&&pick==-1&&funds==0&&!drag,"Puppy pad purchase finishes the outstanding touch gesture");
 down=held=0;up=KEY_TOUCH;editor_frame();CHECK(dog_have&&funds==0&&!nobj&&!drag,"Puppy touch release after pad purchase is harmless");
 reset();pick=first;funds=0;ui_down(80,80);tp.px=80;tp.py=80;down=KEY_A;held=KEY_TOUCH;editor_frame();
 CHECK(pick==-1&&!drag&&funds==0&&!nobj,"failed affordability finishes the outstanding touch gesture");
 down=held=0;up=KEY_TOUCH;editor_frame();CHECK(funds==0&&!nobj&&!drag,"touch release after affordability refusal is harmless");
 reset();pick=first;ui_down(80,80);tp.px=80;tp.py=80;down=KEY_A;held=KEY_TOUCH;editor_frame();
 int paid=funds;CHECK(nobj==1&&!drag,"ordinary pad purchase finishes a plan drag");
 down=0;tp.px=104;ui_hold(104,80);held=0;up=KEY_TOUCH;editor_frame();CHECK(nobj==1&&funds==paid,"moving and releasing old touch cannot buy a second item");
 reset();pick=-1;drag=2;place_here();CHECK(pick==-1&&!drag&&!nobj&&funds==100000,"invalid negative item is rejected before catalog access");
 pick=NITEM;drag=2;place_here();CHECK(pick==-1&&!drag&&!nobj&&funds==100000,"out-of-range item is rejected before catalog access");
 reset();mode=M_BUILD;key(KEY_R);CHECK(bb_yaw==7096,"Build R still controls camera");
'''
tests=tests.replace('EXTENDED',extended if new else '')
with tempfile.TemporaryDirectory(prefix='ds-catalog-') as td:
    c=Path(td)/'catalog.c';exe=Path(td)/'catalog'
    c.write_text(stub+'\n'.join(parts)+tests)
    sanitizer=['-fsanitize=address,undefined','-fno-sanitize-recover=all'] if args.sanitize else []
    subprocess.run(['cc','-std=c99',*sanitizer,'-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(c),'-o',str(exe)],check=True)
    # This fixed-storage harness checks invalid access and UB, not heap leaks.
    # LeakSanitizer cannot enumerate threads under some traced CI executors.
    env=dict(os.environ)
    if args.sanitize:env['ASAN_OPTIONS']=env.get('ASAN_OPTIONS','')+':detect_leaks=0'
    result=subprocess.call([str(exe)],env=env)
    if result:raise SystemExit(result)

if new:
    # Render the production list into a text/preview recorder using the actual
    # shipped font metrics and fitting. Check every page, not a guessed width.
    font_stub=r'''
typedef signed char s8;
'''+f'#include "{ROOT / "ports/dsi/source/ds_fonts.h"}"\n'+r'''
enum {FS_BODY=1,FS_HEAD=2,FS_SMALL=3,FS_NUM=4,FS_TITLE=5,AL_C=0,AL_L=-1,AL_R=1};
static int t_tight,printed_n,previews,overflow;
static char printed[80][80];static int preview_ids[5];
static const u16 TXT=C15(31,31,31),PAN=C15(8,16,28),PANH=C15(5,12,26),PANB=C15(2,7,20);
static int tw(int s,const char*t);
static void text(int x,int y,int s,u16 c,const char*t){(void)c;
 if(x<0||x+tw(s,t)>256||y<0||y>191)overflow++;
 if(printed_n<80)snprintf(printed[printed_n++],80,"%s",t);}
static void rect(int x,int y,int w,int h,u16 c){(void)c;if(x<0||y<0||x+w>256||y+h>192)overflow++;}
static void draw_mini(int x,int y,int w,int h,int id){(void)x;(void)y;(void)w;(void)h;if(previews<5)preview_ids[previews++]=id;else overflow++;}
static void cat_icon(int x,int y,int i,u16 c){(void)x;(void)y;(void)i;(void)c;}
static void text_box(int x,int y,int w,int h,int s,u16 c,int al,const char*t);
static void chip(int x,int y,int w,int h,const char*t,int on){(void)on;text_box(x,y,w,h,FS_HEAD,TXT,AL_C,t);}
static void toast(int x,int y,const char*t){(void)x;(void)y;(void)t;}
'''
    font_parts=[]
    for prefix in ('static const u8 FS_SMALLER','static const char *const STGN','static const u8 TABICON'):
        font_parts.append(next(l for l in src.splitlines() if l.startswith(prefix)))
    font_parts.extend(function(n) for n in ('fnt','th','tw','fit_font','box_mid','text_box','age_txt','catalog_draw'))
    layout=r'''
static int checks,fail;
#define CHECK(v,s) do{checks++;if(!(v)){fail++;fprintf(stderr,"FAIL catalog layout %s\n",s);}}while(0)
static int seen(const char*s){for(int i=0;i<printed_n;i++)if(!strcmp(s,printed[i]))return 1;return 0;}
int main(void){tabs_init();funds=100000;discount=100;
 for(int t=0;t<NTAB;t++){catalog_category(t);
  for(int p=0;p<tab_pages();p++){bsel=p*5;bpage=p;printed_n=previews=overflow=0;catalog_draw();
   CHECK(!overflow,"all list bounds fit the DS screen");CHECK(seen(TABN[t]),"category heading is complete");
   for(int r=0;r<previews;r++){int id=tab_id[t][p*5+r];char price[24];sprintf(price,"$%d",shop_pr(&ITEMS[id]));
    CHECK(preview_ids[r]==id,"preview and visible row refer to same item");
    CHECK(seen(ITEMS[id].name),"entire item name is visible with real fonts");CHECK(seen(price),"entire effective price is visible");
   }
  }
 }
 buy_categories=1;
 for(int p=0;p<(NTAB+4)/5;p++){bcat_sel=p*5;printed_n=previews=overflow=0;catalog_draw();
  CHECK(!overflow,"category picker stays on screen");for(int q=p*5;q<NTAB&&q<p*5+5;q++)CHECK(seen(TABN[q]),"every full category name is visible");}
 CHECK(fit_font(FS_SMALL,122,"2 / 2   A: choose")!=0,"page and confirm hint fits");
 printf("DS catalog layout: %d checks, %d failures\n",checks,fail);return fail?1:0;}
'''
    with tempfile.TemporaryDirectory(prefix='ds-catalog-layout-') as td:
        c=Path(td)/'layout.c';exe=Path(td)/'layout'
        c.write_text(stub+'\n'.join(parts)+font_stub+'\n'.join(font_parts)+layout)
        subprocess.run(['cc','-std=c99','-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-misleading-indentation',str(c),'-o',str(exe)],check=True)
        raise SystemExit(subprocess.call([str(exe)]))
