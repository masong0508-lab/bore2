#!/usr/bin/env python3
"""Exercise production atlas allocation with the compact and original shelf layouts."""
from pathlib import Path
import os
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/atlas.c").read_text()
common = source[source.index("#define PAGES"):source.index("// Uploads in the middle")]
aligned = source[source.index("TexRef atlas_add_aligned"):source.index("TexRef atlas_add_spill")]
actual = common + aligned
reference = actual.replace("u8 y, hm1; u16 x;", "u16 y, h, x;")
reference = reference.replace("(int)shl[i][k].hm1 + 1 - h", "shl[i][k].h - h")
reference = reference.replace(".hm1 = (u8)(h-1)", ".h = (u16)h")
reference = reference.replace(".y = (u8)pg[i].y", ".y = (u16)pg[i].y")
reference = reference.replace(".y = (u8)y", ".y = (u16)y")
assert ".hm1" not in reference
names = r"\b(pg|shl|nsh|used|atlas_fails|atlas_fail_wh|bfs_q|upload_buf|atlas_init|alloc_in|atlas_alloc|atlas_alloc_page|atlas_try|atlas_add_aligned)\b"
reference = re.sub(names, r"old_\1", reference)
STUB = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef struct {u16 tpage;u8 u,v,w,h,cap;} TexRef;
static u16 getTPage(int mode,int blend,int x,int y){
    (void)mode;(void)blend;return (u16)(1+x/64+y/256*16);
}
static void atlas_upload(const TexRef *t,const u16 *pixels){(void)t;(void)pixels;}
'''
TEST = r'''
static unsigned rng=0x2a9162bfu;
static unsigned next(void){rng=rng*1664525u+1013904223u;return rng>>8;}
static void equal(TexRef a,TexRef b){
    assert(a.tpage==b.tpage&&a.u==b.u&&a.v==b.v&&a.w==b.w&&a.h==b.h&&a.cap==b.cap);
    assert(used==old_used&&atlas_fails==old_atlas_fails&&atlas_fail_wh==old_atlas_fail_wh);
    for(int page=0;page<PAGES;page++){
        assert(nsh[page]==old_nsh[page]&&pg[page].y==old_pg[page].y);
        for(int k=0;k<nsh[page];k++){
            assert(shl[page][k].y==old_shl[page][k].y);
            assert(shl[page][k].hm1+1==old_shl[page][k].h);
            assert(shl[page][k].x==old_shl[page][k].x);
        }
    }
}
int main(void){
    assert(sizeof old_shl-sizeof shl==512);
    unsigned checks=0,placed=0;
    atlas_init();old_atlas_init();
    equal(atlas_alloc(256,1),old_atlas_alloc(256,1));
    equal(atlas_add_aligned(128,256,1,0),old_atlas_add_aligned(128,256,1,0));
    equal(atlas_try(2,1),old_atlas_try(2,1));
    for(int trial=0;trial<400;trial++){
        atlas_init();old_atlas_init();
        for(int i=0;i<600;i++){
            int w=1+next()%((trial&1)?32:256),h=1+next()%((trial&1)?24:256);
            int op=next()%4,p=next()%4,align=1<<(next()%6);
            TexRef a,b;
            switch(op){
            case 0:a=atlas_alloc(w,h);b=old_atlas_alloc(w,h);break;
            case 1:a=atlas_alloc_page(p,w,h);b=old_atlas_alloc_page(p,w,h);break;
            case 2:a=atlas_try(w,h);b=old_atlas_try(w,h);break;
            default:a=atlas_add_aligned(w,h,align,0);b=old_atlas_add_aligned(w,h,align,0);break;
            }
            equal(a,b);checks++;placed+=a.tpage!=0;
        }
    }
    assert(placed>1000);
    printf("Atlas compact shelves: %u exact placements/failures (%u allocated); 512 bytes recovered PASS\n",checks,placed);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="bore-atlas-parity-") as folder:
    unit = Path(folder) / "atlas.c"
    unit.write_text(STUB + reference + actual + TEST)
    binary = unit.with_suffix("")
    subprocess.run(shlex.split(os.environ.get("CC", "cc")) + ["-std=c99", "-O2", "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined", "-fno-sanitize-recover=all", str(unit), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
