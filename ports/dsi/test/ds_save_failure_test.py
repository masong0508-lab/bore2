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
enum { DS_WORLDS=3, DS_WORLD_EEPROM=10880 };
static int SAV_STRIDE=4096,sav_type=2,sav_have,sav_seq,o_smax,sav_worlds=1,sav_active;
static u32 sav_order;
static int st_days,st_born,st_died;
typedef struct {u32 magic,seq,crc,clen,rawlen;} SavHdr;
typedef struct {int seed,minutes,funds,nsim,ctl,cur_sim,cur_set,lot_bx,lot_by;u8 opt[40];int nlots,days,born,died;} SavCore;
static u8 sav_sh[2][SAV_MAX],sav_raw[65536],sav_buf[SAV_MAX],disk[65536];
static int writes;
static int sav_ok(void){return 1;}
static void sav_size(void){}
static void cardReadEeprom(u32 a,u8 *p,u32 n,int t){(void)t;memcpy(p,disk+a,n);}
static void cardWriteEeprom(u32 a,const u8 *p,u32 n,int t){(void)t;if(writes)memcpy(disk+a,p,n);}
static void cardEepromSectorErase(int a){(void)a;}
'''
code += '\n'.join(function(name) for name in ('crc32b', 'rle', 'unrle', 'sav_copies', 'sav_bytes',
    'sav_addr', 'sav_valid', 'sav_read_journal', 'sav_probe'))
code += r'''
static int pack_stats(u8 *out,int days,int born,int died,int seq){
    SavCore c={0};c.days=days;c.born=born;c.died=died;
    int n=rle((const u8*)&c,sizeof c,out+sizeof(SavHdr),4096-sizeof(SavHdr));
    SavHdr h={SAV_MAGIC,(u32)seq,crc32b(out+sizeof(SavHdr),n),(u32)n,sizeof c};
    memcpy(out,&h,sizeof h);return sizeof h+n;
}
static int sav_pack(int big){(void)big;return pack_stats(sav_buf,st_days,st_born,st_died,(sav_worlds>1?sav_order:(u32)sav_seq)+1);}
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
    SAV_STRIDE=32768; sav_worlds=3; sav_order=0; writes=1;
    memset(disk,255,sizeof disk);
    for (int slot=0;slot<DS_WORLDS;slot++){
        sav_active=slot; sav_probe(); st_days=10+slot;
        if(!sav_write())failures++;
    }
    u8 original[DS_WORLD_EEPROM]; memcpy(original,disk,sizeof original);
    sav_active=1; sav_probe(); st_days=77;
    if(!sav_write()||sav_have!=1||sav_seq!=4||memcmp(original,disk,sizeof original))failures++;
    for(int slot=0;slot<DS_WORLDS;slot++){
        sav_active=slot;sav_probe(); SavHdr h; SavCore c;
        if(sav_have<0){failures++;continue;}
        memcpy(&h,sav_sh[sav_have],sizeof h);
        if(unrle(sav_sh[sav_have]+sizeof h,h.clen,sav_raw,sizeof sav_raw)!=sizeof c){failures++;continue;}
        memcpy(&c,sav_raw,sizeof c);
        if(c.days!=(slot==1?77:10+slot))failures++;
    }
    printf("DS journal isolation and readback failure: %d failures\n",failures);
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
