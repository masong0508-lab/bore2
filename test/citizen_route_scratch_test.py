#!/usr/bin/env python3
"""Run the actual native citizen route and party placement code with poisoned shared scratch."""
from pathlib import Path
import os
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / 'src/citizens.c').read_text()
route = source[source.index('#define BW 12'):source.index('static int route_step(')]
party = source[source.index('static int party_tile_ok('):source.index('COLD static void party_entry(')]
# Compile a second version with the original private arrays. Compare entire
# packed routes and ordered party cells, not merely success or path length.
marker = 'static int tile_ok('
reference = '#define BW 12\nstatic u8 bdist[25][25]; static u16 bq[625];\n' + route[route.index(marker):] + party
reference = re.sub(r'\b(bdist|bq|tile_ok|route_next|route_plan|party_tile_ok|party_spots)\b', r'old_\1', reference)
STUB = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
#define MW 64
#define MH 64
#define FL_GRASS 1
#define FL_WATER 2
#define PARTY_MAX 60
#define COLD
#define CP(k,v) ((void)0)
typedef struct {u8 path[8],plen,pi,gx,gy,wv;} Cit;
static u8 floorMap[MH][MW],blocked[MH][MW];
u16 bfs_q[128*128];
static int party_cx,party_cy,party_in;
static u8 party_sx[PARTY_MAX],party_sy[PARTY_MAX];
static int world_walkable(int x,int y){return !blocked[y][x];}
'''
TEST = r'''
static unsigned rng=0x12345678u;
static unsigned next(void){rng=rng*1664525u+1013904223u;return rng>>8;}
static void poison(void){memset(bfs_q,0xA7,sizeof bfs_q);}
static void bounds(void){
    const u8 *p=(const u8 *)bfs_q;
    for(size_t i=25*25*3;i<sizeof bfs_q;i++)assert(p[i]==0xA7);
}
int main(void){
    unsigned routes=0,parties=0,found=0;
    for(int trial=0;trial<600;trial++){
        int in=trial&1;
        for(int y=0;y<MH;y++)for(int x=0;x<MW;x++){
            unsigned v=next();blocked[y][x]=(v%5)==0;
            floorMap[y][x]=(v%23)==0?FL_WATER:in?0:FL_GRASS;
        }
        int gx=2+next()%60,gy=2+next()%60;
        floorMap[gy][gx]=in?0:FL_GRASS;blocked[gy][gx]=0;
        for(int j=0;j<24;j++){
            int sx=gx+(int)(next()%29)-14,sy=gy+(int)(next()%29)-14;
            if(sx<1||sx>=MW-1||sy<1||sy>=MH-1)continue;
            Cit a={0},b={0};
            int want=old_route_plan(&a,gx,gy,sx,sy,in);
            poison();int got=route_plan(&b,gx,gy,sx,sy,in);bounds();
            assert(want==got&&!memcmp(&a,&b,sizeof a));
            routes++;found+=got;
        }
        party_cx=gx;party_cy=gy;party_in=in;
        u8 x[PARTY_MAX],y[PARTY_MAX];
        int want=old_party_spots();memcpy(x,party_sx,want);memcpy(y,party_sy,want);
        poison();int got=party_spots();bounds();
        assert(want==got&&!memcmp(x,party_sx,got)&&!memcmp(y,party_sy,got));parties++;
    }
    assert(routes>10000&&found>1000&&parties==600);
    printf("Citizen scratch: %u route comparisons (%u found), %u party layouts, untouched shared-buffer tail PASS\n",routes,found,parties);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix='bore-cit-route-') as tmp:
    unit=Path(tmp)/'route.c'; exe=unit.with_suffix('')
    unit.write_text(STUB+reference+route+party+TEST)
    subprocess.run(shlex.split(os.environ.get('CC','cc'))+['-std=c99','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all',str(unit),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
