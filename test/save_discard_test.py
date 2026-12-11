#!/usr/bin/env python3
"""Run the production PackBits reader, encoder and obsolete-field skipper."""
from pathlib import Path
import os
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/save.c").read_text()
source = source[source.index("void ld_rle("):source.index("int rle_unpack(")]
STUB = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;
static int ld_bad,read_bad,position,length;
static const u8 *stream;
static void reset(const u8 *input,int size){stream=input;length=size;position=ld_bad=read_bad=0;}
static void ld_n(void *out,int n){
    u8 *p=out;
    for(int j=0;j<n;j++){
        if(position<length)p[j]=stream[position];else{p[j]=0;read_bad=1;}
        position++;
    }
}
static int ld_u8(void){u8 value;ld_n(&value,1);return value;}
'''
TEST = r'''
static uint32_t rng=0x6d932ab1u;
static unsigned next(void){rng=rng*1664525u+1013904223u;return rng>>8;}
static void parity(const u8 *packed,int bytes,int n){
    u8 decoded[1536];assert(n>=0&&n<=(int)sizeof decoded);
    reset(packed,bytes);ld_rle(decoded,n);
    int pos=position,bad=ld_bad,short_read=read_bad;
    reset(packed,bytes);ld_rle_skip(n);
    assert(position==pos&&ld_bad==bad&&read_bad==short_read);
}
int main(void){
    u8 data[1536],packed[4096],decoded[1536];unsigned valid=0,malformed=0;
    const int sizes[]={0,1,2,3,127,128,129,130,131,255,256,257,1535,1536};
    for(unsigned k=0;k<sizeof sizes/sizeof sizes[0];k++)for(int trial=0;trial<256;trial++){
        int n=sizes[k];
        for(int j=0;j<n;){
            int count=1+(int)(next()%145);u8 value=(u8)next();
            if(trial&1)count=1;
            while(count--&&j<n)data[j++]=value;
        }
        int bytes=rle_pack(data,n,packed,sizeof packed-1);assert(bytes>=0);
        packed[bytes]=0xA7;
        reset(packed,bytes+1);ld_rle(decoded,n);
        assert(!ld_bad&&!read_bad&&position==bytes&&!memcmp(decoded,data,n)&&ld_u8()==0xA7);
        reset(packed,bytes+1);ld_rle_skip(n);
        assert(!ld_bad&&!read_bad&&position==bytes&&ld_u8()==0xA7);valid++;
        // Include truncated streams, corrupt controls and a short expected field.
        if(bytes){
            parity(packed,(int)(next()%(unsigned)bytes),n);malformed++;
            int at=(int)(next()%(unsigned)bytes);packed[at]^=(u8)(1u<<(next()%8));
            parity(packed,bytes,n);malformed++;
        }
        parity(packed,bytes,n/2);malformed++;
    }
    for(int c=0;c<256;c++)for(int n=0;n<=131;n++){
        memset(packed,0x91,sizeof packed);packed[0]=(u8)c;
        parity(packed,128,n);malformed++;
    }
    printf("Legacy save discard: %u valid fields, %u malformed/boundary parity cases PASS\n",valid,malformed);
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="bore-save-skip-") as directory:
    unit = Path(directory) / "skip.c"
    binary = unit.with_suffix("")
    unit.write_text(STUB + source + TEST)
    subprocess.run(shlex.split(os.environ.get("CC", "cc")) + ["-std=c99", "-O2", "-Wall", "-Wextra", "-Werror",
                   "-fsanitize=undefined", "-fno-sanitize-recover=all", str(unit), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
