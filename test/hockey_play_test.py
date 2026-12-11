#!/usr/bin/env python3
"""Exercise the real Air Hockey update loop without a console graphics driver."""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[1]
source = (ROOT/'src/ag_new2.c').read_text().split('// ================= AIR HOCKEY =================\n',1)[1].split('void hoc_draw(void)',1)[0]
STUBS = r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#define ABS(a) ((a)<0?-(a):(a))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define CLAMP(a,l,h) ((a)<(l)?(l):(a)>(h)?(h):(a))
enum { PAD_LEFT=1,PAD_RIGHT=2,PAD_UP=4,PAD_DOWN=8 };
enum { CUE_GOOD,CUE_WIN,CUE_BAD };
#define UI_AMBER 0u
#define UI_WHITE 1u
#define UI_RED 2u
#define UI_RGB(r,g,b) 0u
static int ag_t,ag_np,ag_level,ag_pts,ag_combo,ag_best,ag_perf,ag_shake;
static uint32_t rng=1;
static int ar8(void){rng=rng*1664525u+1013904223u;return (rng>>16)&255;}
static void cue(int v){(void)v;}
static void part(int x,int y,int vx,int vy,int t,unsigned c){(void)x;(void)y;(void)vx;(void)vy;(void)t;(void)c;}
static void pop(int x,int y,const char*s,unsigned c){(void)x;(void)y;(void)s;(void)c;}
static void burst(int x,int y,int n,unsigned c){(void)x;(void)y;(void)n;(void)c;}
'''
TEST = r'''
static void reset(int players){hoc_start();ag_t=ag_pts=ag_combo=ag_best=ag_shake=0;ag_perf=1;ag_np=players;}
static void shot(int side,int minute){
    ag_t=minute;hfz=0;qx=(side?5:235)*16;qy=87*16;qvx=side?-220:220;qvy=0;
    mx_[0]=28;my_[0]=28;mx_[1]=212;my_[1]=28;
}
int main(void){
    unsigned count=0,goals=0;
    for(int players=1;players<=2;players++){
        reset(players);shot(0,100);ag_combo=3;
        assert(hoc_tick(0,0,0,0)&&hs_[0]==1&&hs_[1]==0&&hlast==0&&hfz==45&&ag_pts==26);
        for(int t=101;t<=145;t++){ag_t=t;assert(hoc_tick(0,0,0,0));assert(hs_[0]==1&&ag_pts==26);}
        assert(hfz==0&&qx==120*16&&qvx==40);
        shot(1,200);assert(hoc_tick(0,0,0,0)&&hs_[1]==1&&hlast==1&&ag_perf==0);
        reset(players);shot(0,2699);assert(hoc_tick(0,0,0,0)&&hfz==45&&ag_pts==20);
        ag_t=2700;assert(!hoc_tick(0,0,0,0)&&hs_[0]==1&&ag_pts==115);
        reset(players);hs_[0]=6;hs_[1]=2;shot(0,500);
        assert(!hoc_tick(0,0,0,0)&&hs_[0]==7&&ag_pts==105&&hlast==0);
        for(int run=0;run<128;run++){
            reset(players);int live=1;
            for(ag_t=1;live&&ag_t<=2700;ag_t++){
                int prev=hs_[0]+hs_[1],before=ag_pts;
                live=hoc_tick(ar8()&15,0,ar8()&15,0);count++;
                int now=hs_[0]+hs_[1];assert(now>=prev&&now<=prev+1&&ag_pts>=before);
                assert(qy>=HOCKEY_TOP&&qy<=HOCKEY_BOTTOM);
                assert(hs_[0]<=7&&hs_[1]<=7);
                if(now!=prev){assert(hfz==45&&qx==120*16&&qvx==0);goals++;}
            }
            assert(!live&&ag_t<=2701);
        }
    }
    printf("Air Hockey production loop: %u input ticks, %u goals; freeze, seventh goal and buzzer PASS\n",count,goals);return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='bore-hockey-play-') as directory:
    unit=Path(directory)/'hockey.c'
    binary=unit.with_suffix('')
    unit.write_text(STUBS+source+TEST)
    subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=c99','-O2','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-misleading-indentation','-I'+str(ROOT/'src'),str(unit),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
