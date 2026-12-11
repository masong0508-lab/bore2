#!/usr/bin/env python3
"""Exercise the production Hoops update loop with host audio/graphics stubs."""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'src/ag_new2.c').read_text().split('// ================= HOOPS =================\n',1)[1].split('void hoo_draw(void)',1)[0]
STUBS = r'''
#include <assert.h>
#include <stdio.h>
#define ABS(a) ((a)<0?-(a):(a))
#define MAX(a,b) ((a)>(b)?(a):(b))
#define CLAMP(a,l,h) ((a)<(l)?(l):(a)>(h)?(h):(a))
enum { PAD_LEFT=1,PAD_RIGHT=2,PAD_CROSS=4 };
enum { CUE_WIN,CUE_GOOD,CUE_GREAT,CUE_BAD };
#define UI_AMBER 0u
#define UI_WHITE 1u
#define UI_RED 2u
#define UI_RGB(r,g,b) 0u
static int ag_t,ag_level,ag_pts,ag_combo,ag_best,ag_perf;
static int ar8(void){return 1;}
static void cue(int v){(void)v;}
static void pop(int x,int y,const char*s,unsigned c){(void)x;(void)y;(void)s;(void)c;}
static void burst(int x,int y,int n,unsigned c){(void)x;(void)y;(void)n;(void)c;}
'''
TEST = r'''
int main(void){
    unsigned shots=0,buzzer=0;
    for(int t=1;t<HOOPS_END;t+=1)for(int x=24;x<=216;x+=32)for(int outcome=0;outcome<=3;outcome++){
        hoo_start();ag_t=t;ag_pts=ag_combo=ag_best=0;ag_perf=1;hxp=x;
        int goal=hoops_center(t+HOOPS_FLIGHT),level=1+t/360;
        int ideal=hoops_ideal(x,goal),half=hoops_half(x,goal,level);
        int error=outcome==3?0:outcome==2?half:outcome==1?half+1:half*2+1;
        int power=ideal+error<=100?ideal+error:ideal-error;
        assert(power>=0&&power<=100);
        int step=3+level;hdr=power>=step?1:-1;hmet=power-hdr*step;
        assert(hoo_tick(0,PAD_CROSS,0,0));
        assert(hst==1&&hres==outcome&&hshots==1&&hbx==x&&hby==HOOPS_RELEASE_Y&&hgoal==goal);
        int offset=hz;
        for(int i=1;i<=HOOPS_FLIGHT;i++){
            ag_t=t+i;assert(hoo_tick(PAD_LEFT,PAD_CROSS,0,0));
            assert(hgoal==goal&&hxp==x&&hshots==1);
            assert(hbx==hoops_flight_x(x,goal+offset,i)&&hby==hoops_flight_y(i));
            if(i<HOOPS_FLIGHT)assert(hst==1&&ag_pts==0);
        }
        assert(hst==2&&htm==0&&hhx==goal);
        int points=outcome>=2?(ABS(x-goal)>70?3:2)+(outcome==3):0;
        assert(ag_pts==points&&ag_perf==(outcome>=2));
        for(int i=1;i<=15;i++){
            ag_t=t+HOOPS_FLIGHT+i;
            int live=hoo_tick(PAD_LEFT,PAD_CROSS,0,0);
            assert(ag_pts==points&&hshots==1);
            if(i<15)assert(live&&hst==2);
            else assert(hst==0&&live==(ag_t<HOOPS_END));
        }
        if(ag_t>=HOOPS_END){assert(!hoo_tick(0,PAD_CROSS,0,0)&&hshots==1&&ag_pts==points);buzzer++;}
        shots++;
    }
    printf("Real Hoops update: %u timed shots, %u buzzer-crossing rounds PASS\n",shots,buzzer);return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='bore-hoops-play-') as directory:
    unit=Path(directory)/'hoops.c'
    binary=unit.with_suffix('')
    unit.write_text(STUBS+source+TEST)
    subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=c99','-O2','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-misleading-indentation','-I'+str(ROOT/'src'),str(unit),'-o',str(binary)],check=True)
    subprocess.run([str(binary)],check=True)
