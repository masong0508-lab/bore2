#!/usr/bin/env python3
"""Exercise the production DS floor/wall passes with two detached buildings.

The extracted functions are the renderer itself; stub primitive submission
records which storeys survive instead of needing DS graphics hardware.
"""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[3]
source = Path(os.environ.get("DS_SOURCE", root / "ports/dsi/source/main.c")).read_text()


def function(name):
    match = re.search(rf"^static [^\n]*\b{name}\([^\n]*\{{", source, re.M)
    if not match:
        raise ValueError(f"missing renderer function: {name}")
    start = match.start()
    at = source.index("{", start)
    depth = 0
    for end in range(at, len(source)):
        depth += (source[end] == "{") - (source[end] == "}")
        if depth == 0:
            return source[start:end + 1]
    raise ValueError(f"unterminated renderer function: {name}")


preamble = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ds_render_geom.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;
enum { GN=13, T=330, LOTN=13, WHF=T*21/5, M_LIVE=1, M_BUILD=2,
       TX_WOOD_DECK, TX_POOL_TILE, TX_SOIL, TX_GRAVEL, TX_PAVING };
typedef signed char s8;
static const u16 FLOORC[5]={1,2,3,4,5};
#define C15(r,g,b) ((r)|((g)<<5)|((b)<<10))
typedef struct { int x,y; } Sim;
static Sim sims[2];
static int ctl,nsim=2,slv[2],mode=M_LIVE,o_roof,ed_lv,tool,camx,camz;
static int tx_want,dpass=1,door_open,cutaway_building_id;
static u32 *wsig;
static u8 flr[GN][GN],uflr[1][GN][GN];
static u8 hwl[GN+1][GN],uhwl[1][GN+1][GN];
static u8 vwl[GN][GN+1],uvwl[1][GN][GN+1];
static u8 bld_id[GN][GN];
#define FLv(l) ((l)?uflr[(l)-1]:flr)
#define HWv(l) ((l)?uhwl[(l)-1]:hwl)
#define VWv(l) ((l)?uvwl[(l)-1]:vwl)
static int tl(int t){return (t-LOTN)*T;}
static int fdiv(int a,int b){return a>=0?a/b:-((-a+b-1)/b);}
static int cosLerp(int yaw){(void)yaw;return 4096;}
static int sinLerp(int yaw){(void)yaw;return 0;}
static int view_lv(void){return mode==M_LIVE?slv[ctl]:ed_lv;}
static int top_lv(void){return 1;}
static int current_level,covered[2][GN][GN],short_walls[3],walls[2][3];
static void ground(int x0,int z0,int x1,int z1,int y,u16 c){
    (void)y;(void)c;
    int a=(x0/T+LOTN)/2,b=(z0/T+LOTN)/2;
    int e=(x1/T+LOTN)/2,f=(z1/T+LOTN)/2;
    for(int z=b;z<f;++z)for(int x=a;x<e;++x)covered[current_level][z][x]++;
}
static void block(int x0,int z0,int x1,int z1,int y0,int y1,u16 w,u16 c){
    (void)y0;(void)w;ground(x0,z0,x1,z1,y1,c);
}
static void wall_seg(int x0,int z0,int x1,int z1,int v,int vertical,int height){
    (void)x1;(void)z1;(void)v;(void)vertical;
    int owner=x0>tl(12)||z0>tl(12)?2:1;
    walls[current_level][owner]++;
    if(height<WHF)short_walls[owner]++;
}
'''
helpers = ""
for name in ("camera_building", "storey_cell_visible", "storey_wall_owner", "storey_wall_visible"):
    if re.search(rf"^static [^\n]*\b{name}\(", source, re.M):
        helpers += function(name) + "\n"
if "storey_cell_visible" in helpers:
    helpers += "#define HAS_LOCAL_CUTAWAY 1\n"
code = preamble + helpers + "\n".join(function(name) for name in
    ("draw_floors", "draw_walls", "show_lv")) + r'''
static void room(int id,int a,int b,int e,int f){
    for(int L=0;L<2;++L){
        u8 (*fl)[GN]=FLv(L),(*hw)[GN]=HWv(L),(*vw)[GN+1]=VWv(L);
        for(int y=b;y<f;++y)for(int x=a;x<e;++x){fl[y][x]=1;bld_id[y][x]=id;}
        for(int x=a;x<e;++x)hw[b][x]=hw[f][x]=1;
        for(int y=b;y<f;++y)vw[y][a]=vw[y][e]=1;
    }
}
int main(void){
    room(1,1,1,5,5);room(2,7,7,11,11);
    const int px[]={0,2,8},py[]={0,2,8};
    int failures=0;
    for(int inside=0;inside<3;++inside)for(int roof=0;roof<3;++roof)for(int level=0;level<2;++level){
        sims[0]=(Sim){16*px[inside],16*py[inside]};slv[0]=level;o_roof=roof;
        sims[1]=(Sim){16*8,16*8};slv[1]=1; /* an unselected resident cannot drive cutaway */
        camx=tl(2*px[inside]+1);camz=tl(2*py[inside]+1);
        cutaway_building_id=inside&&roof!=1?inside:0;
        memset(covered,0,sizeof covered);memset(short_walls,0,sizeof short_walls);memset(walls,0,sizeof walls);
        for(int L=show_lv();L>=0;--L){current_level=L;draw_floors(L);draw_walls(L,0);}
        for(int L=0;L<2;++L)for(int y=0;y<GN;++y)for(int x=0;x<GN;++x){
            int id=bld_id[y][x],want=id&&!(L>level&&roof!=1&&inside==id);
            if(covered[L][y][x]!=want){
                fprintf(stderr,"floor continuity: camera building=%d floor=%d roof=%d; building=%d storey=%d cell=%d,%d got=%d expected=%d\n",inside,level,roof,id,L,x,y,covered[L][y][x],want);
                ++failures;goto next;
            }
        }
        for(int L=0;L<2;++L)for(int id=1;id<=2;++id){
            int want=!(L>level&&roof!=1&&inside==id);
            if(walls[L][id]!=4*want){
                fprintf(stderr,"wall continuity: building=%d storey=%d got=%d expected=%d\n",id,L,walls[L][id],4*want);
                ++failures;
            }
        }
        if(inside&&short_walls[3-inside]){
            fprintf(stderr,"cutaway reduced detached building %d walls while viewing building %d\n",3-inside,inside);
            ++failures;
        }
next:;
    }
#ifdef HAS_LOCAL_CUTAWAY
    mode=M_LIVE;slv[0]=0;cutaway_building_id=1;
    assert(!storey_cell_visible(1,2,2));
    assert(storey_cell_visible(1,-1,2)&&storey_cell_visible(1,13,2));
    assert(storey_cell_visible(1,2,-1)&&storey_cell_visible(1,2,13));
    assert(!storey_wall_visible(1,1,2,1)&&!storey_wall_visible(1,5,2,1));
    assert(!storey_wall_visible(1,2,1,0)&&!storey_wall_visible(1,2,5,0));
    assert(storey_wall_visible(1,0,13,0)&&storey_wall_visible(1,13,0,1));
#endif
    /* Build mode still edits exactly the selected floor. Boundary cells
     * and wall edges must be safe even when the camera is on the street. */
    mode=M_BUILD;ed_lv=0;tool=0;cutaway_building_id=0;
    assert(show_lv()==0);ed_lv=1;assert(show_lv()==1);
    tool=5;ed_lv=0;assert(show_lv()==1);
    if(failures)return 1;
    puts("DS cutaway PASS: detached buildings retain floors and exterior walls across all roof modes/storeys");
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="bore2-ds-cutaway-") as temporary:
    unit=Path(temporary)/"cutaway.c"
    binary=unit.with_suffix("")
    unit.write_text(code)
    cc=shlex.split(os.environ.get("CC","cc"))
    subprocess.run(cc+["-std=c99","-Wall","-Wextra","-Werror","-Wno-unused-function",
                       "-Wno-misleading-indentation","-Wno-unused-variable",
                       f"-I{root / 'ports/dsi/source'}",str(unit),"-o",str(binary)],check=True)
    raise SystemExit(subprocess.call([binary]))
