#!/usr/bin/env python3
"""Targeted readback-failure regression using real DS journal recovery bodies.

The EEPROM writes deliberately fail. Packing the small counter payload is a
narrow stub; sav_write, sav_probe, sav_valid, CRC, RLE, and unpacking are extracted
from the requested production main.c. No repository or EEPROM data is modified.
"""
from pathlib import Path
import argparse
import re
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source', type=Path,
                    default=Path(__file__).resolve().parents[1] / 'source/main.c')
source = parser.parse_args().source.read_text()


def function(name):
    match = re.search(r'^static [^\n;{]*\b' + name + r'\([^\n]*?\)\s*\{', source, re.M)
    if not match:
        raise SystemExit(f'Missing production function: {name}')
    begin = source.index('{', match.start())
    depth = 0
    for token in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]',
                             source[begin:], re.S):
        if token[0] == '{':
            depth += 1
        elif token[0] == '}':
            depth -= 1
            if not depth:
                return source[match.start():begin + token.end()]
    raise SystemExit(f'Unclosed production function: {name}')


code = r'''
#include <stdint.h>
#include <string.h>
#include <stdio.h>
typedef uint8_t u8; typedef uint32_t u32;
#define SAV_MAX 65536
#define SAV_MAGIC 0x53325242u
static int SAV_STRIDE=4096,sav_type=2,sav_have,sav_seq,o_smax;
static int st_days,st_born,st_died;
typedef struct {u32 magic,seq,crc,clen,rawlen;} SavHdr;
typedef struct {int seed,minutes,funds,nsim,ctl,cur_sim,cur_set,lot_bx,lot_by;u8 opt[40];int nlots,days,born,died;} SavCore;
static u8 sav_sh[2][SAV_MAX],sav_raw[65536],sav_buf[SAV_MAX],disk[8192];
static int sav_ok(void){return 1;}
static void sav_size(void){}
static void cardReadEeprom(u32 a,u8 *p,u32 n,int t){(void)t;memcpy(p,disk+a,n);}
static void cardWriteEeprom(u32 a,const u8 *p,u32 n,int t){(void)a;(void)p;(void)n;(void)t;}
static void cardEepromSectorErase(int a){(void)a;}
'''
code += '\n'.join(function(name) for name in ('crc32b', 'rle', 'unrle', 'sav_valid', 'sav_probe'))
code += r'''
static int pack_stats(u8 *out,int days,int born,int died,int seq){
    SavCore c={0};c.days=days;c.born=born;c.died=died;
    int n=rle((const u8*)&c,sizeof c,out+sizeof(SavHdr),4096-sizeof(SavHdr));
    SavHdr h={SAV_MAGIC,(u32)seq,crc32b(out+sizeof(SavHdr),n),(u32)n,sizeof c};
    memcpy(out,&h,sizeof h);return sizeof h+n;
}
static int sav_pack(int big){(void)big;return pack_stats(sav_buf,st_days,st_born,st_died,sav_seq+1);}
'''
code += function('sav_write')
code += r'''
static int probe(int previous_save){
    memset(disk,255,sizeof disk);memset(sav_sh,255,sizeof sav_sh);
    if(previous_save)pack_stats(disk,3,1,0,1);
    memcpy(sav_sh[0],disk,sizeof disk);
    sav_have=previous_save?0:-1;sav_seq=previous_save?1:0;
    st_days=20;st_born=4;st_died=2;
    int ok=sav_write();
    printf("previous save=%d: result=%d active stats=%d/%d/%d journal=%d/%d\n",
           previous_save,ok,st_days,st_born,st_died,sav_have,sav_seq);
    return ok!=0 || st_days!=20 || st_born!=4 || st_died!=2 ||
           sav_have!=(previous_save?0:-1) || sav_seq!=(previous_save?1:0);
}
int main(void){
    int failures=probe(1)+probe(0);
    printf("DS save readback failure: 2 cases, %d failures\n",failures);
    return failures?1:0;
}
'''
with tempfile.TemporaryDirectory(prefix='ds-save-failure-') as directory:
    unit = Path(directory) / 'probe.c'
    unit.write_text(code)
    binary = unit.with_suffix('')
    subprocess.run(['cc', '-std=c99', '-Wall', '-Wextra', '-Wno-misleading-indentation',
                    str(unit), '-o', str(binary)], check=True)
    raise SystemExit(subprocess.call([str(binary)]))
