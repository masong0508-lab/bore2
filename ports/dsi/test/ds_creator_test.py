#!/usr/bin/env python3
"""Exercise the DS creator's production input, keyboard, confirmation and touch paths.

Renderer, palette/randomizer, trait picker internals and hardware are external.
Pass --source to replay against the preceding main.c implementation.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
source_dir = Path(__file__).resolve().parents[1] / 'source'
parser.add_argument('--source', type=Path, default=source_dir / 'main.c')
parser.add_argument('--sanitize', action='store_true')
args = parser.parse_args() if __name__ == '__main__' else parser.parse_args([])
src = args.source.read_text()


def function(name):
    match = re.search(r'^static [^\n;{]*\b' + name + r'\([^\n]*?\)\s*\{', src, re.M)
    if not match:
        return ''
    depth = 1
    for token in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]', src[match.end():], re.S):
        if token[0] == '{':
            depth += 1
        elif token[0] == '}':
            depth -= 1
            if not depth:
                return src[match.start():match.end()+token.end()]
    raise ValueError('unclosed ' + name)


prelude = r'''
#include <stdio.h>
#include <string.h>
typedef unsigned u32;
typedef unsigned char u8;
enum { CS_BASICS, CS_LOOKS, CS_HAIR, CS_OUTFIT, CS_TRAITS, CS_DONE, CS_N };
enum { KEY_A=1,KEY_B=2,KEY_SELECT=4,KEY_START=8,KEY_RIGHT=16,KEY_LEFT=32,
       KEY_UP=64,KEY_DOWN=128,KEY_R=256,KEY_L=512,KEY_X=1024,KEY_Y=2048,KEY_TOUCH=4096 };
enum { CPX=41,CPW=213,PADX=112,PADY=44,PADW=92,PADH=86,NHAIRD=26 };
#define CLAMP(v,lo,hi) ((v)<(lo)?(lo):(v)>(hi)?(hi):(v))
typedef struct {u8 pm[27],fc,skin,hair,hcol,beard,shirt;int cc[3];} Sim;
static Sim sims[1]; static struct {u8 hat,pants;} csx[1];
static struct {u8 i;} SLB[16],SLF[16];
static char sname[1][20],cas_first[12],cas_last[12],cas_draft[2][12];
static int cas_pop,cas_kb,cas_kbc,cas_shift,cas_mixo,cas_note,cas_done,cas_drag,cas_step,cas_sub,cas_page;
static int cas_sp,cas_sg,cas_feat,cas_mult,cas_tgt,cas_row,cas_col,cas_choice;
static int tp_open,tp_input,drag_count,o_rep=1;
static u32 vbl_n,rep_next[4],rep_cnt[4];
static void cas_load_rgb(void){}
static void cas_random(void){}
static void cas_rname(void){}
static void cas_gender(int g){}
static void cas_fit(int f){}
static void cas_drag_at(int x,int y){drag_count++;}
static int cas_coltouch(int ok,int x,int y){return 0;}
static int cas_tiles3_hit(int x,int y){return -1;}
static int cas_subhit(int n,int x,int y){return -1;}
static int sl_n(void){return 16;}
static int sl_idx(int k){return k;}
static int tp_slots_touch(int x,int y){tp_open=1;return 1;}
static int tp_wishpage_touch(int x,int y){tp_open=2;return 1;}
static int tp_touch(int x,int y){tp_open=0;return 1;}
static void tp_keys(int down){tp_input=down;if(down&KEY_B)tp_open=0;}
'''
# Share the actual adoption editor, profile and keyboard with the dog tests.
# Only the price modifier, external effects, text and hardware are stubs.
has_pets = '#include "ds_pet_center.inc"' in src
if has_pets:
    prelude += r'''
#include <assert.h>
typedef unsigned short u16;
typedef signed short s16;
#define C15(r,g,b) ((u16)((r)|((g)<<5)|((b)<<10)|0x8000))
#include "ds_items.h"
static int dog_have,life_ver,ui_ver,popup,msg_t,funds,ctl,discount=100;
static int resets,purchases;
static struct {int hun;} dog;
static char message[64];
static void say(const char *s){snprintf(message,sizeof message,"%s",s);}
static void dog_reset(void){resets++;}
enum { WN_BUY=1 };
static void life_ev(int who,int ev,int arg){assert(who==ctl&&ev==WN_BUY&&!arg);purchases++;}
static int shop_pr(const Item *item){return item->price*discount/100;}
static u16 screen[192][256];
static void rect(int x,int y,int w,int h,u16 color){
    assert(x>=0&&y>=0&&x+w<=256&&y+h<=192&&w>0&&h>0);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++)screen[y+j][x+i]=color;
}
static void backdrop(void){memset(screen,0,sizeof screen);}
static void cas_draw_kb(void){}
#define text_box(...) ((void)0)
#define text_fit(...) ((void)0)
#define chip(...) ((void)0)
'''
    start = src.index('#include "ds_pet_profile.h"')
    prelude += src[start:src.index('static void life_ev(', start)]
prelude += re.search(r'^static const char KB_R.*$', src, re.M)[0] + '\n'
prelude += '\n'.join(function(name) for name in (
    'hit', 'ui_rep', 'cas_format_name', 'cas_name', 'cas_setsub', 'cas_goto',
    'cas_kb_begin', 'cas_kb_add', 'cas_kb_command', 'cas_kb_keys', 'cas_kb_touch',
    'cas_pop_show', 'cas_pop_apply', 'cas_pop_touch', 'cas_back', 'cas_next',
    'cas_touch', 'cas_controls',
))
if has_pets:
    prelude += '\n#include "ds_pet_center.inc"\n'

# Use the actual creator frame dispatch before its redraw. Never run the mode
# switch or save code here, so we can inspect the pending Play/Leave decision.
start = src.index('} else if (mode == M_CAS) {')
frame = src[src.index('{', start):src.index('if (redraw || cas_drag)',start)]
prelude += '''
static void input(int held, int down, int x,int y){
    struct {int px,py;} tp={x,y};int forced=0;vbl_n+=5;
''' + frame + '\n}}\n'
helpers = r'''
static int checks,failures;
#define CHECK(value,reason) do{checks++;if(!(value)){failures++;fprintf(stderr,"FAIL %s\n",reason);}}while(0)
static void tap(int x,int y){input(KEY_TOUCH,KEY_TOUCH,x,y);input(0,0,0,0);}
static void key(int k){input(k,k,0,0);input(0,0,0,0);}
static void reset(void){
    strcpy(cas_first,"Jo");strcpy(cas_last,"Roe");cas_name();
    cas_step=cas_sub=cas_done=cas_pop=cas_kb=cas_kbc=cas_drag=cas_mixo=0;
    drag_count=tp_open=tp_input=0;
}
'''
checks = r'''
int main(void){
    reset();tap(60,31);tap(20,105);tap(180,158);
    CHECK(!cas_kb&&!strcmp(cas_first,"Jo")&&!strcmp(sname[0],"Jo Roe"),"Cancel restores first name");
    reset();tap(60,31);tap(20,105);tap(220,158);tap(44,105);tap(180,158);
    CHECK(!cas_kb&&!strcmp(sname[0],"Jo Roe"),"Cancel discards both fields of a chained edit");
    reset();tap(160,31);tap(228,34);tap(180,158);
    CHECK(!cas_kb&&!strcmp(cas_last,"Roe")&&!strcmp(sname[0],"Jo Roe"),"Cancel restores surname");
    reset();tap(60,31);input(KEY_TOUCH|KEY_R,KEY_TOUCH|KEY_R,180,158);
    CHECK(!cas_kb&&cas_step==CS_BASICS,"closing keyboard by touch consumes R");
    reset();cas_step=CS_TRAITS;tp_open=1;key(KEY_B|KEY_A|KEY_R);
    CHECK(!tp_open&&tp_input==KEY_B&&cas_step==CS_TRAITS,"trait Back owns conflicting buttons");
    reset();cas_step=CS_TRAITS;tp_open=1;input(KEY_TOUCH|KEY_R,KEY_TOUCH|KEY_R,12,12);
    CHECK(!tp_open&&cas_step==CS_TRAITS,"closing trait picker by touch consumes R");
    reset();cas_pop=1;input(KEY_TOUCH|KEY_R,KEY_TOUCH|KEY_R,120,130);
    CHECK(!cas_pop&&!cas_step,"welcome dismissal cannot also advance");
    reset();key(KEY_X);CHECK(cas_kb==1,"Basics X opens first name");
    reset();tap(60,31);tap(20,105);key(KEY_B|KEY_START|KEY_A);
    CHECK(!cas_kb&&!cas_step&&!strcmp(sname[0],"Jo Roe"),"B beats accept and typing");
    reset();key(KEY_B);CHECK(cas_pop==2&&!cas_done,"Basics Back asks before leaving");
    reset();tap(20,174);key(KEY_A);
    CHECK(cas_pop==3&&!cas_done,"Done A asks before playing");
    EXTRA
    printf("DS creator: %d checks, %d failures\n",checks,failures);
    return failures!=0;
}
'''
extended = r'''
    reset();key(KEY_X);key(KEY_X);key(KEY_X);key(KEY_SELECT);key(KEY_A);key(KEY_RIGHT);key(KEY_A);
    CHECK(!strcmp(cas_draft[0],"As")&&!strcmp(cas_first,"Jo")&&!strcmp(sname[0],"Jo Roe"),"draft is isolated and initial letter auto-capitalizes");
    key(KEY_START|KEY_A);CHECK(cas_kb==2&&!strcmp(cas_draft[0],"As"),"Start advances one field without adding a letter");
    key(KEY_SELECT);key(KEY_SELECT);key(KEY_A);key(KEY_SELECT);key(KEY_START);
    CHECK(!cas_kb&&!strcmp(cas_first,"As")&&!strcmp(cas_last,"Roe A")&&!strcmp(sname[0],"As Roe A"),"Start saves both, trims trailing space and prevents duplicate spaces");
    reset();tap(160,31);tap(25,158);tap(43,105);tap(220,158);
    CHECK(!cas_kb&&!strcmp(sname[0],"Jo RoeS"),"direct surname touch edit preserves first name");
    reset();tap(60,31);tap(20,105);tap(220,158);tap(44,105);tap(220,158);
    CHECK(!cas_kb&&!strcmp(sname[0],"Joa Roes"),"touch confirms both names");
    reset();key(KEY_X);key(KEY_X);key(KEY_X);
    for(int k=0;k<13;k++)key(KEY_A);
    key(KEY_START);for(int k=0;k<13;k++)key(KEY_A);key(KEY_START);
    CHECK(!strcmp(sname[0],"Aaaaaaaaa Roeaaaaaa")&&strlen(sname[0])==19,"two nine-character names fit household save buffer");
    reset();key(KEY_X);key(KEY_X);key(KEY_X);key(KEY_START);key(KEY_X);key(KEY_X);key(KEY_X);key(KEY_SELECT);key(KEY_START);
    CHECK(!strcmp(sname[0],"Sim"),"empty fields retain the existing fallback and reject leading space");
    const char *keys[]={"1234567890","QWERTYUIOP","ASDFGHJKL-","ZXCVBNM'"};
    for(int row=0;row<4;row++){
        int length=(int)strlen(keys[row]);
        for(int col=0;col<length;col++){
            reset();key(KEY_X);key(KEY_Y);
            if(row<2)for(int step=row;step<2;step++)key(KEY_UP);
            if(row==3)key(KEY_DOWN);
            for(int c=0;c<col;c++)key(KEY_RIGHT);
            key(KEY_A);
            CHECK(cas_draft[0][2]==keys[row][col],"all keyboard letters reachable by pad");
            key(KEY_B);tap(60,31);tap(24,156);
            tap(18+(10-length)*12+24*col,60+row*23);
            CHECK(cas_draft[0][2]==keys[row][col],"all visible keys type the same character by touch");
        }
    }
    reset();key(KEY_X);key(KEY_LEFT);key(KEY_DOWN);key(KEY_A);
    CHECK(!strcmp(cas_draft[0],"Jo'"),"short bottom row clamps right edge");
    key(KEY_RIGHT);key(KEY_A);CHECK(!strcmp(cas_draft[0],"Jo'z"),"bottom row wraps right safely");
    reset();key(KEY_X);input(KEY_A,KEY_A,0,0);
    for(int i=0;i<25;i++)input(KEY_A,0,0,0);
    CHECK(!strcmp(cas_draft[0],"Joa"),"held A cannot type twice");
    input(KEY_TOUCH|KEY_A,KEY_TOUCH|KEY_A,44,105);input(KEY_TOUCH|KEY_START,KEY_START,44,105);
    CHECK(cas_kb==1&&!strcmp(cas_draft[0],"Joas"),"touch and pad type once and held stylus blocks Start");
    input(KEY_TOUCH|KEY_START,KEY_TOUCH|KEY_START,180,158);
    CHECK(!cas_kb&&!cas_step&&!strcmp(sname[0],"Jo Roe"),"touch Cancel owns competing Start");
    reset();cas_pop=1;key(KEY_START);CHECK(!cas_pop&&!cas_done&&!cas_step,"Start closes welcome only");
    key(KEY_B);key(KEY_A);CHECK(!cas_pop&&!cas_done,"default Leave choice keeps edits");
    key(KEY_B);key(KEY_LEFT|KEY_A);CHECK(cas_pop==2&&!cas_done,"changing highlighted Leave choice does not accept in same frame");
    key(KEY_B|KEY_A);CHECK(!cas_done&&!cas_pop,"Back beats Leave confirmation");
    key(KEY_B);key(KEY_LEFT);key(KEY_A);CHECK(cas_done==2,"explicit Leave reaches title");
    reset();for(int i=1;i<CS_N;i++){key(KEY_A);CHECK(cas_step==i&&!cas_pop&&!cas_done,"A advances one step");}
    key(KEY_START);CHECK(cas_pop==3&&!cas_done,"Start asks before Play");
    key(KEY_RIGHT);key(KEY_A);CHECK(!cas_pop&&!cas_done&&cas_step==CS_DONE,"Edit keeps summary");
    key(KEY_A);input(KEY_TOUCH|KEY_B,KEY_TOUCH|KEY_B,78,126);
    CHECK(!cas_pop&&!cas_done&&cas_step==CS_DONE,"Back beats touch Play");
    key(KEY_A);key(KEY_A);CHECK(cas_done==1,"separate Play confirmation");
    reset();tap(20,174);tap(215,176);tap(72,122);CHECK(cas_done==1,"touch summary and Play still work");
    reset();tap(70,178);tap(72,122);CHECK(cas_done==2,"touch Leave still works");
    reset();key(KEY_R);key(KEY_R);key(KEY_L);
    CHECK(cas_step==CS_LOOKS,"shoulders retain normal step navigation");
    key(KEY_B);CHECK(!cas_step&&!cas_pop,"Back from Looks returns to Basics");
    tap(227,110);key(KEY_B);CHECK(!cas_step&&!cas_mixo&&!cas_pop,"mixer back stays on Basics");
    reset();cas_step=CS_TRAITS;input(KEY_TOUCH|KEY_A,KEY_TOUCH|KEY_A,60,50);
    CHECK(tp_open==1&&!tp_input,"opening a trait picker cannot also select a trait");
    reset();cas_step=CS_LOOKS;cas_sub=1;input(KEY_TOUCH|KEY_R,KEY_TOUCH|KEY_R,132,70);
    input(KEY_TOUCH|KEY_A,KEY_A,157,82);
    CHECK(cas_step==CS_LOOKS&&drag_count==2,"drag owns its start and held frame");
    input(0,0,0,0);CHECK(!cas_drag,"release clears drag state");
'''
def run(program, sanitize=False):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'creator.c'
        exe = path.with_suffix('')
        path.write_text(prelude + helpers + program)
        flags = ['-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-fno-omit-frame-pointer', '-no-pie'] if sanitize else []
        subprocess.run([os.environ.get('CC','cc'), '-std=c99', '-O1', '-Werror=implicit-function-declaration',
                        '-I', str(args.source.parent), '-I', str(source_dir),
                        *flags, str(path), '-o', str(exe)], check=True)
        return subprocess.run([str(exe)]).returncode


if __name__ == '__main__':
    raise SystemExit(run(checks.replace('EXTRA', extended if function('cas_controls') else ''), args.sanitize))
