#!/usr/bin/env python3
"""Compile the production DS Live dispatcher/touch routing with narrow host stubs.

The old inline dispatcher is also accepted, so this regression can demonstrate
RED on the previous source. No replacement input policy is implemented here.
Simulation, drawing, peripheral UI actions and hardware trig have small stubs;
the tested ownership decisions, menu actions, touch routing, Contacts selection,
camera mutations and toolbar visibility are extracted verbatim from main.c.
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
parser.add_argument("--dstest", action="store_true", help="also exercise the production test-build close-up zoom")
args = parser.parse_args()
source = args.source.read_text()


def function(name):
    match = re.search(rf"^static (?:int|void) {name}\([^\n]*?\)\s*\{{", source, re.M)
    if not match:
        raise SystemExit(f"Missing production function {name}")
    # Keep every source byte; ignore braces inside comments/string literals only
    # while locating the matching closing brace, including one-line functions.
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


if re.search(r"^static int live_controls\(", source, re.M):
    dispatcher = function("live_controls")
    predicate = function("live_modal_open")
    print("DS modal input: extracting production live_controls" + (" (DSTEST)" if args.dstest else ""), flush=True)
else:
    begin = source.index("            if (cam_on) {   // stylus camera:")
    end = source.index("#ifdef DSTEST\n            if (zone == Z_ISLAND", begin)
    zoom = re.search(r"^            if \(!on_board && !mg_ui\) \{ if \(held & KEY_X\).*", source, re.M)[0]
    test_zoom = next(line for line in source.splitlines() if "if (down & KEY_SELECT) test_ex = test_ex % EX_N + 1; if (down & KEY_START)" in line)
    dispatcher = """static int live_controls(int held, int down, int steps, int tx, int ty, int *changed) {
    struct { int px, py; } tp = {tx, ty};
    int forced = *changed;
""" + source[begin:end] + "\n#ifdef DSTEST\n    int test_ex=0; enum { EX_N=9 };\n" + test_zoom + "\n#endif\n" + zoom + "\n    *changed = forced; return down;\n}\n"
    predicate = ""
    print("DS modal input: extracting legacy inline production dispatcher", flush=True)

toolbar = next(line for line in source.splitlines() if '"Drag to look round"' in line)

STUBS = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
enum { KEY_A=1, KEY_B=2, KEY_SELECT=4, KEY_START=8, KEY_RIGHT=16,
       KEY_LEFT=32, KEY_UP=64, KEY_DOWN=128, KEY_R=256, KEY_L=512,
       KEY_X=1024, KEY_Y=2048, KEY_TOUCH=4096 };
enum { M_MAP, M_LIVE, M_BUY, M_BUILD, M_CAS, M_TITLE };
enum { UI_OK, UI_BACK, UI_MOVE, WN_PET, WN_FUN, WN_PETFEED, EV_CARES,
       ID_STAIRS=99, UPN=3, GN=13, SLC=18, WHF=100, CITN=4,
       FS_BODY, TXT, AL_C, PANB, PANH };
#define MIN(a,b) ((a)<(b)?(a):(b))
#define C15(r,g,b) ((r)|((g)<<5)|((b)<<10))
#ifdef DSTEST
#define TEST_ZOOM_STEP 120
#else
#define TEST_ZOOM_STEP 80
#endif
#define OBJ_ID(o) ((o)->id)
#define OBJ_LV(o) ((o)->lv)
typedef struct { int x,y,tx,ty,act,act_left,act_amt,face,act_obj,age,need[6]; } Sim;
typedef struct { int x,y,id,lv,rot; } Obj;
typedef struct { int x,y,visible; } Cit;
static Sim sims[6]; static Obj objs[4]; static Cit cits[CITN];
static struct { int x,y,hun; } dog;
static int slv[6], uflr[UPN][GN][GN];
static int mode, opt_on, opt_ret, menu_open, menu_sel, popup, popup_i, popup_n;
static int popup_code[8], soc_pick[8]; static const char *popup_lab[8];
static int jobui, juke, juke_pg, travel_ui, craft_ui, farm_ui, mg_ui, on_board;
static int cam_on,cam_pan,cam_free,cam_drag,cam_lx,cam_ly,camx,camz,cam_deff;
static int live_yaw,yaw_t,live_pitch,live_dist;
static int cur_sim,nsim,ctl,info_pg,life_ver,ui_ver,contact_sel,speed;
static int dog_have,funds,nobj,LV,mark_x,mark_y,mark_t,pick,lot_bx,soc_page;
static unsigned vbl_n;
static int crt[64], contact_total, call_count, touch_kind, menu_action, move_sounds;
static int skate_calls,skate_held,skate_down,skate_steps,mg_calls,mg_held,mg_down,mg_steps,mg_tx,mg_ty,mg_closes;
static int juke_archive_calls,juke_skip_calls,toolbar_prompts,option_keeps_live;
static int picked_obj, popup_picks;
static int contact_count(int friends) { (void)friends; return contact_total; }
static int ds_contact_slot(const int *contacts,int i) { (void)contacts; return i>=0&&i<contact_total?i:-1; }
static void contacts_call(void) { call_count++; popup=0; }
static void job_touch(int x,int y) { (void)x; (void)y; touch_kind=1; jobui=0; }
static void juke_touch(int x,int y) { (void)x; (void)y; touch_kind=2; juke=0; }
static void travel_touch(int x,int y) { (void)x; (void)y; touch_kind=3; travel_ui=0; }
static void craft_touch(int x,int y) { (void)x; (void)y; touch_kind=4; craft_ui=0; }
static void farm_touch(int x,int y) { (void)x; (void)y; touch_kind=5; farm_ui=0; }
static void juke_archive_toggle(void) { juke_archive_calls++; }
static void juke_skip(void) { juke_skip_calls++; }
static void skate_frame(int held,int down,int steps) { skate_calls++; skate_held=held; skate_down=down; skate_steps=steps; }
static void mg_frame(int held,int down,int steps,int x,int y) { mg_calls++; mg_held=held; mg_down=down; mg_steps=steps; mg_tx=x; mg_ty=y; if(mg_closes)mg_ui=0; }
static int ui_rep(int held,int down,unsigned v) { (void)held; (void)v; return down; }
static void ui_snd(int kind) { if(kind==UI_MOVE)move_sounds++; }
static int cosLerp(int a) { (void)a; return 4096; }
static int sinLerp(int a) { (void)a; return 0; }
static void say(const char *s) { (void)s; }
static int cl100(int a) { return a<0?0:a>100?100:a; }
static void life_ev(int a,int b,int c) { (void)a; (void)b; (void)c; }
static void trg_ev(int a,int b) { (void)a; (void)b; }
static void set_mode(int m) { if(!(option_keeps_live&&m==M_TITLE))mode=m; menu_action=m; }
static void opt_enter(void) { opt_on=1; }
static void gm_open(void) { mg_ui=5; }
static int sav_ok(void) { return 1; }
static int sav_write(void) { menu_action=100; return 1; }
static void sav_probe(void) {}
static void skate_off(void) { on_board=0; }
static void popup_pick(int n) { popup_picks=n+1; popup=0; }
static int ds_stairs_points(int x,int y,int rot,int lv,int maxlv,int up,int gn,int *fx,int *fy,int *gx,int *gy,int *to) {
    (void)x;(void)y;(void)rot;(void)lv;(void)maxlv;(void)up;(void)gn;
    *fx=*fy=*gx=*gy=*to=0; return 1;
}
static int obj_solid(int x,int y) { (void)x; (void)y; return 0; }
static int soc_list(int target) { (void)target; return 8; }
static void start_soc(int i,int target,int action) { (void)i; (void)target; (void)action; }
static int stage_of(int age) { (void)age; return 4; }
static int pick_cell_h(int x,int y,int h,int *cx,int *cy) { (void)x; (void)y; (void)h; *cx=*cy=4; return 1; }
static int fdiv(int a,int b) { return a>=0?a/b:-((-a+b-1)/b); }
static int cit_vis(const Cit *c) { return c->visible; }
static int pick_obj(int x,int y) { (void)x; (void)y; return picked_obj; }
static int obj_at(int x,int y) { (void)x; (void)y; return -1; }
static int obj_acts(int obj,const char **labels,int *codes) { (void)obj; (void)labels; (void)codes; return 2; }
static int stairs_below(int lv,int x,int y) { (void)lv; (void)x; (void)y; return -1; }
static int next_cell(int sx,int sy,int x,int y,int *nx,int *ny) { (void)sx; (void)sy; *nx=x; *ny=y; return 1; }
static void rect(int x,int y,int w,int h,int col) { (void)x; (void)y; (void)w; (void)h; (void)col; }
static void text_box(int x,int y,int w,int h,int fs,int col,int align,const char *s) {
    (void)x;(void)y;(void)w;(void)h;(void)fs;(void)col;(void)align;
    if(!strcmp(s,"Drag to look round"))toolbar_prompts++;
}
"""

TESTS = r"""
static int failures, checks;
#define CHECK(ok, label) do { ++checks; if(!(ok)) { ++failures; fprintf(stderr,"FAIL %s (line %d)\n",label,__LINE__); } } while(0)
typedef struct { int v[9]; } Camera;
static Camera camera(void) { return (Camera){{live_yaw,yaw_t,live_pitch,live_dist,camx,camz,cam_on,cam_pan,cam_free}}; }
static int same_camera(Camera a) { Camera b=camera(); return !memcmp(&a,&b,sizeof a); }
static void reset(void) {
    mode=M_LIVE; opt_on=0; opt_ret=-1; menu_open=popup=jobui=juke=travel_ui=craft_ui=farm_ui=mg_ui=on_board=0;
    menu_sel=0; popup_i=0; popup_n=2; cam_on=1; cam_pan=0; cam_free=1; cam_drag=0; cam_lx=100;cam_ly=80;
    live_yaw=yaw_t=5000;live_pitch=4500;live_dist=10000;camx=400;camz=700;cam_deff=9000;
    cur_sim=ctl=0;nsim=3;info_pg=life_ver=ui_ver=contact_sel=0;speed=1;
    dog_have=0;funds=3500;nobj=LV=mark_x=mark_y=mark_t=pick=lot_bx=soc_page=0;vbl_n=10;
    memset(sims,0,sizeof sims);memset(objs,0,sizeof objs);memset(cits,0,sizeof cits);memset(slv,0,sizeof slv);
    for(int i=0;i<nsim;i++){sims[i].x=sims[i].y=160;sims[i].age=30;}
    contact_total=12;call_count=touch_kind=menu_action=move_sounds=0;
    skate_calls=skate_held=skate_down=skate_steps=mg_calls=mg_held=mg_down=mg_steps=mg_tx=mg_ty=mg_closes=0;
    juke_archive_calls=juke_skip_calls=toolbar_prompts=option_keeps_live=popup_picks=0;picked_obj=-1;
}
static int dispatch(int held,int down,int x,int y) { int forced=0; return live_controls(held,down,3,x,y,&forced); }
static void modal(int k) {
    switch(k){case 0:menu_open=1;break;case 1:popup=1;break;case 2:popup=2;break;
    case 3:popup=3;break;case 4:popup=4;break;case 5:popup=5;break;case 6:popup=6;break;
    case 7:jobui=1;break;case 8:juke=1;break;case 9:travel_ui=1;break;
    case 10:craft_ui=1;break;case 11:farm_ui=1;break;case 12:mg_ui=1;break;case 13:opt_on=1;break;}
}
static void exclusive_modals(void) {
    static const int keys[]={KEY_UP,KEY_DOWN,KEY_LEFT,KEY_RIGHT,KEY_L,KEY_R,KEY_SELECT,KEY_X,KEY_Y};
    for(int m=0;m<14;m++) for(unsigned k=0;k<sizeof keys/sizeof keys[0];k++) {
        reset();modal(m);Camera c=camera();cam_drag=3;
        dispatch(keys[k],keys[k],120,90);
        char label[96];snprintf(label,sizeof label,"modal %d owns camera key 0x%x",m,keys[k]);
        CHECK(same_camera(c),label);CHECK(cam_drag==0,"modal clears suspended drag");
    }
    for(int m=0;m<14;m++) {
        reset();modal(m);cam_drag=3;Camera c=camera();
        dispatch(KEY_TOUCH,0,180,130);
        CHECK(same_camera(c),"modal blocks held stylus drag");CHECK(cam_drag==0,"held modal drag reset");
        production_camera_toolbar();CHECK(!toolbar_prompts,"modal hides camera toolbar and prompt");
    }
}
static void menu_choices(void) {
    for(int use_pad=0;use_pad<2;use_pad++) for(int item=0;item<=12;item++) {
        if(item==10||item==11)continue;
        reset();menu_open=1;menu_sel=item;Camera c=camera();
        int x=item==12?185:41+(item%4)*58,y=item==12?48:75+(item/4)*36;
        int held=KEY_L|KEY_UP|KEY_X|KEY_SELECT;
        int down=use_pad?KEY_A:KEY_TOUCH;
        int remaining=dispatch(held|down,down,x,y);
        CHECK(!menu_open,"menu choice closes Menu with camera tool selected");
        CHECK(same_camera(c),"menu choice preserves all camera preferences and values");
        CHECK(!use_pad||!(remaining&KEY_A),"Menu consumes A for existing debug hooks");
        if(item==0)CHECK(mode==M_BUY,"Buy reachable");
        if(item==1)CHECK(mode==M_BUILD,"Build reachable");
        if(item==2)CHECK(mode==M_MAP,"Map reachable");
        if(item==3)CHECK(menu_action==100,"Save reachable");
        if(item==4)CHECK(opt_on,"Options reachable");
        if(item==5)CHECK(mode==M_TITLE,"Title reachable");
        if(item==6)CHECK(jobui,"Job reachable");
        if(item==7)CHECK(juke,"Songs reachable");
        if(item==8)CHECK(info_pg==1,"Life reachable");
        if(item==9)CHECK(mg_ui==5,"Games reachable");
        if(item==12)CHECK(popup==6&&contact_sel==0,"Contacts reachable");
    }
    reset();menu_open=1;option_keeps_live=1;Camera c=camera();
    dispatch(KEY_RIGHT|KEY_UP|KEY_X|KEY_SELECT|KEY_TOUCH,KEY_TOUCH,41,111);
    CHECK(opt_on&&same_camera(c),"Options ownership also holds when mode remains Live");
}
static void transitions(void) {
    const int motion=KEY_RIGHT|KEY_UP|KEY_X|KEY_SELECT|KEY_R;
    reset();cam_drag=3;Camera c=camera();
    dispatch(motion|KEY_START|KEY_TOUCH,motion|KEY_START|KEY_TOUCH,157,111);
    CHECK(menu_open&&!jobui&&same_camera(c),"Start opens Menu before simultaneous touch/pad");
    CHECK(cam_drag==0,"Menu opening discards old drag");
    dispatch(KEY_TOUCH,0,230,160);CHECK(same_camera(c),"held drag cannot cross Menu opening");
    dispatch(motion|KEY_START|KEY_TOUCH,motion|KEY_START|KEY_TOUCH,157,111);
    CHECK(!menu_open&&!jobui&&same_camera(c),"Start closes Menu without touch or camera fallthrough");
    dispatch(KEY_TOUCH,0,200,140);CHECK(same_camera(c),"held drag cannot resume after Start closes Menu");
    for(int m=0;m<12;m++) {
        reset();modal(m);cam_drag=3;c=camera();
        int remaining=dispatch(motion|KEY_B|KEY_TOUCH,motion|KEY_B|KEY_TOUCH,157,111);
        CHECK(!(remaining&KEY_B),"Back is consumed before skateboard/debug handlers");
        CHECK(same_camera(c)&&cam_drag==0,"Back frame owns simultaneous camera input");
        dispatch(KEY_TOUCH,0,220,140);CHECK(same_camera(c),"held drag cannot resume after Back");
    }
    reset();cam_on=0;c=camera();
    dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,128,185);
    CHECK(menu_open&&same_camera(c),"touch opening Menu owns same-frame buttons");
    reset();cam_drag=3;c=camera();
    dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,128,185);
    CHECK(menu_open&&same_camera(c)&&cam_drag==0,"visible Menu touch opens while camera tool is active");
    reset();cam_on=0;picked_obj=0;nobj=1;c=camera();
    dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,120,80);
    CHECK(popup==1&&same_camera(c),"touch opening interaction owns same-frame buttons");
    reset();menu_open=1;c=camera();
    dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,250,190);
    CHECK(!menu_open&&same_camera(c),"outside Menu tap closes without camera fallthrough");
    reset();cam_on=0;c=camera();
    dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,14,14);
    CHECK(mode==M_MAP&&same_camera(c),"direct Map touch stops live camera on the leaving frame");
    for(int m=1;m<14;m++) {
        reset();modal(m);c=camera();dispatch(KEY_START,KEY_START,0,0);
        CHECK(!menu_open&&same_camera(c),"another modal owns Start without opening Menu behind it");
    }
    for(int m=7;m<=11;m++) {
        reset();modal(m);c=camera();
        dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,225,28);
        CHECK(touch_kind==m-6,"modal touch goes to existing screen handler");
        CHECK(same_camera(c),"modal touch closing frame owns pad");
    }
    reset();popup=1;c=camera();dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,80,132);
    CHECK(popup_picks==1&&!popup&&same_camera(c),"object action touch works with active camera preference");
    reset();popup=6;c=camera();dispatch(motion|KEY_TOUCH,motion|KEY_TOUCH,220,28);
    CHECK(!popup&&same_camera(c),"Contacts close touch owns camera keys");
}
static void navigation(void) {
    reset();menu_open=1;Camera c=camera();
    dispatch(KEY_RIGHT,KEY_RIGHT,0,0);CHECK(menu_sel==1,"Menu Right selection");
    dispatch(KEY_DOWN,KEY_DOWN,0,0);CHECK(menu_sel==5,"Menu Down selection");
    dispatch(KEY_LEFT,KEY_LEFT,0,0);CHECK(menu_sel==4,"Menu Left selection");
    dispatch(KEY_UP,KEY_UP,0,0);CHECK(menu_sel==0,"Menu Up selection");
    dispatch(KEY_UP,KEY_UP,0,0);CHECK(menu_sel==12,"Menu reaches Contacts chip");
    CHECK(same_camera(c)&&move_sounds==5,"Menu navigation only moves focus");
    reset();popup=6;c=camera();
    dispatch(KEY_DOWN,KEY_DOWN,0,0);CHECK(contact_sel==1,"Contacts Down");
    dispatch(KEY_RIGHT,KEY_RIGHT,0,0);CHECK(contact_sel==6,"Contacts next page");
    dispatch(KEY_LEFT,KEY_LEFT,0,0);CHECK(contact_sel==1,"Contacts previous page");
    dispatch(KEY_UP,KEY_UP,0,0);CHECK(contact_sel==0,"Contacts Up");
    dispatch(KEY_UP,KEY_UP,0,0);CHECK(contact_sel==0,"Contacts lower clamp");
    contact_sel=11;dispatch(KEY_RIGHT,KEY_RIGHT,0,0);CHECK(contact_sel==11,"Contacts upper clamp");
    dispatch(KEY_A|KEY_X,KEY_A,0,0);CHECK(call_count==1&&!popup&&same_camera(c),"Contacts A call closes without zoom");
    reset();popup=6;c=camera();dispatch(KEY_TOUCH,KEY_TOUCH,76,153);
    CHECK(contact_sel==5&&same_camera(c),"Contacts touch page with camera enabled");
    dispatch(KEY_TOUCH,KEY_TOUCH,60,86);CHECK(contact_sel==7,"Contacts touch row");
    dispatch(KEY_TOUCH,KEY_TOUCH,134,153);CHECK(call_count==1&&!popup,"Contacts touch Call");
    reset();juke=1;c=camera();dispatch(KEY_SELECT|KEY_RIGHT,KEY_SELECT|KEY_RIGHT,0,0);
    CHECK(juke_archive_calls==1&&juke_skip_calls==1&&same_camera(c),"Songs keeps Select and Right ownership");
    reset();cam_on=0;info_pg=2;c=camera();dispatch(KEY_RIGHT,KEY_RIGHT,0,0);
    CHECK(cur_sim==1&&life_ver==1&&ui_ver==1&&same_camera(c),"traits page Right changes household member");
    dispatch(KEY_LEFT,KEY_LEFT,0,0);CHECK(cur_sim==0,"traits page Left changes member");
    travel_ui=1;dispatch(KEY_RIGHT,KEY_RIGHT,0,0);CHECK(cur_sim==0,"modal prevents trait-page member switching");
}
static void live_and_other_owners(void) {
    reset();production_camera_toolbar();CHECK(toolbar_prompts==1,"live camera toolbar restored");
    dispatch(KEY_L,KEY_L,0,0);CHECK(yaw_t==5000-4096,"live L quarter turn");
    dispatch(KEY_R,KEY_R,0,0);CHECK(yaw_t==5000,"live R quarter turn");
    dispatch(KEY_RIGHT,0,0,0);CHECK(yaw_t==5120&&live_yaw==5120,"live held Right orbit");
    dispatch(KEY_LEFT,0,0,0);CHECK(yaw_t==5000&&live_yaw==5000,"live held Left orbit");
    dispatch(KEY_UP,0,0,0);CHECK(live_pitch==4550,"live Up tilt");
    dispatch(KEY_DOWN,0,0,0);CHECK(live_pitch==4500,"live Down tilt");
    dispatch(KEY_X,0,0,0);CHECK(live_dist==10000-TEST_ZOOM_STEP,"live X zoom in");
    dispatch(KEY_Y,0,0,0);CHECK(live_dist==10080-TEST_ZOOM_STEP,"live Y zoom out");
    live_dist=10000;
    dispatch(KEY_SELECT,KEY_SELECT,0,0);CHECK(!cam_free&&live_yaw==4096&&yaw_t==4096&&live_pitch==4300,"live Select restores follow");
    dispatch(KEY_SELECT,KEY_SELECT,0,0);CHECK(cam_free,"live Select enables free camera");
    dispatch(KEY_TOUCH,KEY_TOUCH,110,80);dispatch(KEY_TOUCH,0,120,90);
    CHECK(live_yaw==4696&&live_pitch==4600,"fresh drag orbits and tilts");
    dispatch(KEY_TOUCH,KEY_TOUCH,230,45);CHECK(cam_pan,"Pan tool remains reachable");
    int x=camx,z=camz;dispatch(KEY_TOUCH,KEY_TOUCH,110,80);dispatch(KEY_TOUCH,0,126,96);
    CHECK(camx!=x&&camz!=z,"fresh pan drags the camera");
    dispatch(KEY_TOUCH,KEY_TOUCH,230,65);dispatch(KEY_TOUCH,0,230,65);CHECK(live_dist==9930,"stylus In zoom");
    dispatch(KEY_TOUCH,KEY_TOUCH,230,85);dispatch(KEY_TOUCH,0,230,85);CHECK(live_dist==10000,"stylus Out zoom");
    dispatch(KEY_TOUCH,KEY_TOUCH,230,110);CHECK(!cam_free,"stylus Follow");
    dispatch(KEY_TOUCH,KEY_TOUCH,230,130);CHECK(live_yaw==4096&&live_pitch==4300&&live_dist==12000,"stylus Reset");
    dispatch(KEY_TOUCH,KEY_TOUCH,230,155);CHECK(!cam_on,"stylus Done");
    reset();on_board=1;Camera c=camera();int keys=KEY_UP|KEY_RIGHT|KEY_X|KEY_Y|KEY_L|KEY_R;
    dispatch(keys,keys,0,0);CHECK(skate_calls==1&&skate_held==keys&&skate_down==keys&&skate_steps==3,"skate owns pad and timing");
    CHECK(same_camera(c),"skate keys do not also orbit/zoom");
    dispatch(KEY_SELECT,KEY_SELECT,0,0);CHECK(!cam_free,"skate retains existing Select follow toggle");
    reset();on_board=1;menu_open=1;c=camera();dispatch(KEY_UP|KEY_X,KEY_UP|KEY_X,0,0);
    CHECK(!skate_calls&&same_camera(c),"Menu suspends skateboard input");
    reset();mg_ui=1;mg_closes=1;c=camera();cam_drag=3;keys|=KEY_SELECT|KEY_TOUCH|KEY_B;
    dispatch(keys,keys,130,90);
    CHECK(mg_calls==1&&mg_held==keys&&mg_down==keys&&mg_steps==3&&mg_tx==130&&mg_ty==90,"minigame owns original pad/stylus/steps");
    CHECK(!mg_ui&&same_camera(c)&&cam_drag==0,"minigame closing frame does not move live camera");
    dispatch(KEY_TOUCH,0,220,140);CHECK(same_camera(c),"minigame closure cannot resume an old drag");
}
int main(void) {
    exclusive_modals();menu_choices();transitions();navigation();live_and_other_owners();
    printf("DS modal input: %d checks, %d failures\n",checks,failures);
    if(failures)return 1;
    puts("DS MODAL INPUT PASS: production dispatcher, touch/menu actions, Contacts, toolbar, transitions, camera, traits, skate and minigame ownership");
    return 0;
}
"""

unit = STUBS + "\n".join(function(name) for name in ("hit", "open_opts", "menu_do", "contacts_clamp", "contacts_touch"))
unit += "\n" + predicate + "\n" + function("live_touch") + "\n" + dispatcher
unit += "\nstatic void production_camera_toolbar(void) {\n" + toolbar + "\n}\n" + TESTS
with tempfile.TemporaryDirectory(prefix="bore2-ds-modal-") as temporary:
    cfile = Path(temporary) / "test.c"
    binary = cfile.with_suffix("")
    cfile.write_text(unit)
    cc = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run(cc + (["-DDSTEST"] if args.dstest else []) + ["-std=c99", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
                         "-Wno-misleading-indentation", str(cfile), "-o", str(binary)], check=True)
    raise SystemExit(subprocess.call([binary]))
