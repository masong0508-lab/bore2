#!/usr/bin/env python3
"""Run the real shared Munch Maze update loop on a host, without graphics."""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/ag_new1.c").read_text().split("// ================= MUNCH MAZE =================\n", 1)[1].split("void mze_draw(void)", 1)[0]

STUBS = r'''
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef uint8_t u8; typedef uint16_t u16; typedef int8_t s8; typedef int16_t s16;
#define ABS(a) ((a)<0?-(a):(a))
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
enum { PAD_LEFT=1, PAD_RIGHT=2, PAD_UP=4, PAD_DOWN=8 };
enum { CUE_GREAT,CUE_GOOD,CUE_WIN,CUE_BAD };
#define UI_AMBER 0u
#define UI_WHITE 0u
#define UI_RGB(r,g,b) 0u
static int ag_pts,ag_level,ag_lives,ag_combo,ag_best,ag_perf,ag_shake;
static unsigned rng=1234;
static int ar8(void){rng=rng*1664525u+1013904223u;return (rng>>16)&255;}
static void cue(int c){(void)c;}
static void pop(int x,int y,const char*s,unsigned c){(void)x;(void)y;(void)s;(void)c;}
static void burst(int x,int y,int n,unsigned c){(void)x;(void)y;(void)n;(void)c;}
'''
TESTS = r'''
static void quiet_ghosts(void){for(int i=0;i<4;i++)mg[i].out=60000;}
static int remaining_dots(void){int n=0;for(int y=0;y<ZH;y++)for(int x=0;x<ZW;x++)n+=!!mdot[y][x];return n;}
static unsigned ghost_routes(void){
    unsigned routes=0;
    for(int stage=1;stage<=3;stage++){
        mlv=stage;mfill();
        for(int y=1;y<ZH-1;y++)for(int x=1;x<ZW-1;x++)if(!mwall(x,y)){
            mreset();quiet_ghosts();mdx=mdy=0;mt=0;
            mg[0].x=(s16)(x*16);mg[0].y=(s16)(y*16);mg[0].st=2;mg[0].out=0;
            int ticks=0,expected=mhome[y*ZW+x]*8+1;
            while(mg[0].st==2&&ticks<BORE_MAZE_N*8+1){assert(mze_tick(0,0,0,0));ticks++;}
            assert(ticks==expected&&mg[0].x==7*16&&mg[0].y==3*16&&mg[0].out==30&&mg[0].st==0);
            assert(mdie==0&&mleft==minitial);routes++;
        }
    }
    mze_start();mdx=mdy=0;quiet_ghosts();mg[0].out=1;mpow=20;
    assert(mze_tick(0,0,0,0)&&mg[0].out==0&&mg[0].st==1&&mpow==19);
    return routes;
}
// Find an uncollected dot by an independent breadth-first search, then
// drive the real player's held direction for exactly one tile at a time.
static int next_direction(void){
    int first[BORE_MAZE_N],queue[BORE_MAZE_N],head=0,tail=0;
    for(int i=0;i<BORE_MAZE_N;i++)first[i]=-1;
    int start=mpy/16*ZW+mpx/16;
    first[start]=4;queue[tail++]=start;
    while(head<tail){int c=queue[head++];if(c!=start&&mdot[c/ZW][c%ZW])return first[c];
        for(int d=0;d<4;d++){
            int x=c%ZW+bore_maze_dx[d],y=c/ZW+bore_maze_dy[d];
            if(mwall(x,y))continue;
            int next=y*ZW+x;if(first[next]>=0)continue;
            first[next]=c==start?d:first[c];queue[tail++]=next;
        }
    }
    // The last dot is under the player and will be collected next tick.
    assert(mdot[start/ZW][start%ZW]);
    for(int d=0;d<4;d++)if(!mwall(start%ZW+bore_maze_dx[d],start/ZW+bore_maze_dy[d]))return d;
    assert(0);return 0;
}
static unsigned clear_all(void){
    static const int pad[4]={PAD_RIGHT,PAD_DOWN,PAD_LEFT,PAD_UP};
    ag_pts=0;mze_start();quiet_ghosts();
    int stages=0,done=0;unsigned ticks=0;
    while(!done&&ticks<20000){
        assert(!(mpx%16)&&!(mpy%16)&&mleft==remaining_dots()&&!mwall(mpx/16,mpy/16));
        int stage=mlv,cell=mpy/16*ZW+mpx/16,d=next_direction();
        int next=bore_maze_neighbor(MZ,cell,d);assert(next>=0);
        for(int step=0;step<4;step++){
            int alive=mze_tick(pad[d],0,0,0);ticks++;
            if(mlv!=stage){
                stages++;
                if(!alive){assert(mlv==4&&mleft==0);done=1;}
                else{assert(mlv==stage+1&&mleft==minitial&&MZ==bore_maze_layout(mlv));quiet_ghosts();}
                break;
            }
            assert(alive&&mdie==0&&ag_lives==3);
        }
        if(mlv==stage)assert(mpx==(next%ZW)*16&&mpy==(next/ZW)*16);
    }
    assert(done&&stages==3&&ag_pts>=3*4*10+200*(1+2+3));return ticks;
}
int main(void){
    unsigned routes=ghost_routes(),ticks=clear_all();
    printf("Real maze loop: %u ghost returns, three full board clears in %u held-input ticks PASS\n",routes,ticks);return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="bore-maze-play-") as directory:
    unit = Path(directory) / "maze.c"
    binary = unit.with_suffix("")
    unit.write_text(STUBS + source + TESTS)
    cc = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run(cc + ["-std=c99", "-O2", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter", "-Wno-misleading-indentation", "-I" + str(ROOT / "src"), str(unit), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
