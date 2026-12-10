#!/usr/bin/env python3
"""Exercise the title's save decoding and display using the production DS functions."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--source', type=Path, default=Path(__file__).resolve().parents[1] / 'source/main.c')
parser.add_argument('--sanitize', action='store_true')
args = parser.parse_args()
source = args.source.read_text()


def function(name):
    match = re.search(r'^static [^\n;{]*\b' + name + r'\([^\n]*?\)\s*\{', source, re.M)
    if not match:
        raise SystemExit('Missing production function ' + name)
    start = source.index('{', match.start())
    depth = 0
    for token in re.finditer(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|[{}]', source[start:], re.S):
        if token[0] == '{':
            depth += 1
        elif token[0] == '}':
            depth -= 1
            if not depth:
                return source[match.start():start + token.end()]
    raise ValueError('unclosed function ' + name)


if 'draw_title_preview();' not in function('draw_title'):
    raise SystemExit('The title must draw the saved household preview')

code = r'''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
'''
for macro in ('PMN', 'SIM_MAX', 'SAV_MAGIC', 'SAV_MAX'):
    code += re.search(r'^#define ' + macro + r' .+$', source, re.M)[0] + '\n'
for name in ('Sim', 'SavHdr', 'SavCore', 'TitlePreview'):
    code += re.search(r'^typedef struct \{[^{}\n]*\} ' + name + r';', source, re.M)[0] + '\n'

code += r'''
static u8 sav_sh[2][SAV_MAX],sav_raw[65536],crt[64*6];
static int SAV_STRIDE=4096,sav_have=-1,sav_active,o_c24,sav_worlds=1,sav_type=2;
enum {DS_WORLD_EEPROM=10880};
static Sim sims[SIM_MAX];
static char sname[SIM_MAX][20];
enum {FS_HEAD,FS_BODY,FS_NUM,TXT,AL_C,EX_NEU};
static int faces;
static Sim shown;
static char labels[512];
static void record(const char *s) {strcat(labels,s);strcat(labels,"|");}
#define text_box(x,y,w,h,f,c,a,t) record(t)
#define panel(x,y,w,h,t) record(t)
#define rect(...) ((void)0)
#define house_icon(...) ((void)0)
#define draw_portrait(x,y,z,m,h,e) do {faces++;shown=*(m);} while (0)
'''
code += '\n'.join(function(name) for name in (
    'crc32b', 'rle', 'unrle', 'sav_bytes', 'sav_valid', 'clk', 'title_preview', 'draw_title_preview'))
code += r'''
static int checks;
#define CHECK(condition) do { checks++;if(!(condition)){fprintf(stderr,"FAIL %s\n",#condition);return 1;} } while(0)
static void redraw(void){faces=0;labels[0]=0;draw_title_preview();}
static void journal(int slot,unsigned seq,SavCore c,int trim) {
    u8 data[sizeof c+sizeof sname+sizeof sims+sizeof crt]={0};
    memcpy(data,&c,sizeof c);
    memcpy(data+sizeof c,sname,sizeof sname);
    memcpy(data+sizeof c+sizeof sname,sims,sizeof sims);
    int n=(int)sizeof data-trim;
    u8 *payload=sav_sh[slot]+sizeof(SavHdr);
    int size=rle(data,n,payload,SAV_STRIDE-(int)sizeof(SavHdr));
    SavHdr h={SAV_MAGIC,seq,crc32b(payload,size),(u32)size,(u32)n};
    memcpy(sav_sh[slot],&h,sizeof h);
    sav_have=slot;
}
int main(void) {
    SavCore c={0};
    c.nsim=6;c.ctl=5;c.cur_sim=3;c.minutes=1440+13*60+8;c.days=11;c.funds=8642;
    strcpy(sname[0],"Starter");
    strcpy(sname[5],"123456789 Long Name");
    sims[5].hair=24;sims[5].shirt=2;sims[5].skin=4;sims[5].cc[2]=0x8fff;
    redraw();CHECK(!faces&&strstr(labels,"Create a Bore")&&!strstr(labels,"Continue"));
    journal(0,1,c,0);
    u8 original[8192];memcpy(original,sav_sh[0],sizeof original);
    // Cold boot and a canceled creator both leave unrelated live data.
    memset(sims,0,sizeof sims);strcpy(sname[5],"Discard me");
    redraw();CHECK(faces==1&&shown.hair==24&&shown.skin==4&&shown.shirt==2&&shown.cc[2]==0x8fff);
    CHECK(strstr(labels,"123456789 Long Name|")&&!strstr(labels,"Starter"));
    CHECK(strstr(labels,"$8642|")&&strstr(labels,"Day 12|")&&strstr(labels,"1:08 pm|"));
    CHECK(!memcmp(original,sav_sh[0],sizeof original));
    CHECK(!strcmp(sname[5],"Discard me")&&sims[5].skin==0);
    // The shared unpack buffer is transient. Never retain pointers into it.
    memset(sav_raw,0xff,sizeof sav_raw);o_c24=1;
    redraw();CHECK(faces==1&&shown.hair==24&&strstr(labels,"123456789 Long Name|"));
    CHECK(strstr(labels,"13:08|")&&sav_raw[0]==0xff);
    c.ctl=0;c.funds=42;strcpy(sname[0],"Next family");
    journal(1,2,c,0);redraw();CHECK(faces==1&&strstr(labels,"Next family|")&&strstr(labels,"$42|"));
    strcpy(sname[0],"Another save");
    journal(1,3,c,0);redraw();CHECK(faces==1&&strstr(labels,"Another save|"));
    sav_have=-1;redraw();CHECK(!faces&&strstr(labels,"Create a Bore")&&!strstr(labels,"Continue")&&!strstr(labels,"Another save"));
    journal(0,4,c,0);sav_sh[0][sizeof(SavHdr)]^=1;redraw();CHECK(!faces&&strstr(labels,"Preview unavailable"));
    journal(0,5,c,1);redraw();CHECK(!faces);
    c.ctl=-1;journal(0,6,c,0);redraw();CHECK(!faces);
    c.ctl=6;journal(0,7,c,0);redraw();CHECK(!faces);
    c.ctl=0;c.nsim=7;journal(0,8,c,0);redraw();CHECK(!faces);
    c.nsim=1;sims[0].skin=6;journal(0,9,c,0);redraw();CHECK(!faces);
    sims[0].skin=0;sims[0].hcol=6;journal(0,10,c,0);redraw();CHECK(!faces);
    sims[0].hcol=0;sims[0].shirt=6;journal(0,11,c,0);redraw();CHECK(!faces);
    sims[0].shirt=0;memset(sname[0],'X',sizeof sname[0]);
    journal(0,12,c,0);redraw();CHECK(faces==1&&strstr(labels,"XXXXXXXXXXXXXXXXXXX|"));
    printf("DS saved title preview: %d checks passed\n",checks);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / 'title.c'
    path.write_text(code)
    flags = ['-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie'] if args.sanitize else []
    subprocess.run([os.getenv('CC', 'cc'), '-std=c99', '-O1', '-Wall', '-Wextra', '-Werror',
                    *flags, str(path), '-o', str(path.with_suffix(''))], check=True)
    subprocess.run([str(path.with_suffix(''))], check=True)
