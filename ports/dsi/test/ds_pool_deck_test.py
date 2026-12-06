#!/usr/bin/env python3
"""Compare native DS pool preview/proxy geometry at all neighborhood offsets."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root=Path(__file__).resolve().parents[3]
source=Path(os.environ.get("DS_SOURCE",root/"ports/dsi/source/main.c")).read_text()


def pool_clause(name):
    start=source.index("if(bm_gen>=9&&k==LOT_POOL){",source.index(f"static void {name}("))
    at=source.index("{",start)
    depth=0
    for end in range(at,len(source)):
        depth+=(source[end]=="{")-(source[end]=="}")
        if depth==0:return source[start:end+1]
    raise ValueError("unterminated pool renderer")


code=r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { T=330,LOTN=13,LOT_POOL=17,LF_NORTH=1 };
#define C15(r,g,b) ((r)|((g)<<5)|((b)<<10))
#define ABS(x) abs(x)
typedef struct { int face; } LotPlan;
static int bm_gen=9,r7_bx=-1,r7_by,lot_bx,lot_by;
static int t7(void){return 1;}
static int tl(int t){return (t-LOTN)*T;}
static int faces[2][6],count;
static void ground(int x0,int z0,int x1,int z1,int y,int color){
    if(count>=2)abort();
    int face[]={x0,z0,x1,z1,y,color};memcpy(faces[count++],face,sizeof face);
}
static void preview(unsigned h,const LotPlan *pl){int k=LOT_POOL;
'''+pool_clause('draw_lot')+r'''
}
static void proxy(unsigned h,const LotPlan *pl,int ox,int oz){int k=LOT_POOL;
'''+pool_clause('far_lot')+r'''
}
int main(void){
    int checks=0;
    for(int facing=0;facing<2;++facing)for(unsigned h=0;h<4;++h){
        LotPlan p={facing};int expected[2][6];
        count=0;preview(h,&p);if(count!=2)return 2;
        memcpy(expected,faces,sizeof expected);
        for(int sy=-1;sy<=1;++sy)for(int sx=-1;sx<=1;++sx){
            int ox=36*sx*T,oz=36*sy*T;
            count=0;proxy(h,&p,ox,oz);if(count!=2)return 2;
            for(int f=0;f<2;++f)for(int axis=0;axis<6;++axis){
                int want=expected[f][axis]+(axis==0||axis==2?ox:axis==1||axis==3?oz:0);
                if(faces[f][axis]!=want){
                    fprintf(stderr,"pool continuity: facing=%d offset=%d,%d face=%d coordinate=%d got=%d expected=%d\n",facing,sx,sy,f,axis,faces[f][axis],want);
                    return 1;
                }
            }
            ++checks;
        }
    }
    printf("DS pool deck PASS: preview and neighborhood agree in all %d orientation/size/offset cases\n",checks);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="bore2-ds-pool-") as temporary:
    unit=Path(temporary)/"pool.c";binary=unit.with_suffix("");unit.write_text(code)
    cc=shlex.split(os.environ.get("CC","cc"))
    subprocess.run(cc+["-std=c99","-Wall","-Wextra","-Werror",str(unit),"-o",str(binary)],check=True)
    raise SystemExit(subprocess.call([binary]))
