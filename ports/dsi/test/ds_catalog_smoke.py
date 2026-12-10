#!/usr/bin/env python3
"""Replay the visible Furnish browser and purchase/save/reload on the DS ROM.

Uses ordinary pad/stylus input and a fresh 8 KiB save. RAM is observed only;
there are no fixtures, emulated writes, debug shortcuts or test-build hooks.
"""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import struct
import subprocess

from ds_modal_input_check import digest, git, png_from_ppm, write_json

ROOT=Path(__file__).resolve().parents[3]
FIELDS=('mode','funds','nobj','pick','cat','bsel','bpage','buy_categories',
        'bcat_sel','bcat_page','prot','bb_yaw','ed_lv','ctl','nsim','menu_open','pcx','pcy')
def key(f,k):return f'{f}-{f+3}:{k:x}:-1,-1'
def tap(f,x,y):return f'{f}-{f+3}:0:{x},{y}'
ROUTE=[key(100,1),key(120,1),key(140,8),key(160,1),key(200,1),key(400,8),tap(440,128,74),
       tap(500,128,32),key(540,16),key(620,128),key(660,1),
       key(740,512),key(820,256),tap(900,128,32),key(940,32),key(980,1),
       tap(1060,128,108),key(1100,256),key(1180,2),key(1260,1),key(1340,1),
       key(1420,3),key(1500,3),key(1580,8),tap(1620,218,26),tap(1660,128,50),
       key(1740,8),tap(1780,218,26),tap(1820,128,122)]
SHOTS=[300,480,520,580,640,700,780,860,960,1020,1080,1140,1220,1300,1380,1460,1540,1700,1860]

def run(build,bank,runner):
    out=build/'catalog-flow';out.mkdir(exist_ok=True)
    for pattern in ('*.sav','*.ppm','*.png','*.log','*-ram_*.bin','*-ram_*.bin.gz','results.json','states.json'):
        for p in out.glob(pattern):p.unlink()
    if not all(k in runner.read_bytes() for k in (b'DBGMEMSHOTS',b'RAMDUMP')):
        runner=out/'dsrun'
        with (out/'build-runner.log').open('w') as f:
            subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-O2','-DARCHITECTURE_x86_64=1','-DGDBSTUB_ENABLED',
                            '-I/tmp/melonDS/src','-I/tmp/melonDS/src/teakra/include',str(ROOT/'tools/dsemu/run.cpp'),
                            '/tmp/mb/src/libcore.a','/tmp/mb/src/teakra/src/libteakra.a','-lpthread','-o',str(runner)],
                           stdout=f,stderr=subprocess.STDOUT,check=True)
    raw=subprocess.check_output([os.environ.get('LLVM_NM','llvm-nm'),'--defined-only','--print-size',str(build/'bore.elf')],text=True)
    (out/'symbols.txt').write_text(raw)
    syms={p[3]:{'address':int(p[0],16),'size':int(p[1],16)} for l in raw.splitlines() if len(p:=l.split())==4 and re.fullmatch('[0-9a-fA-F]+',p[0])}
    for n in FIELDS:
        if n not in syms or syms[n]['size'] not in (1,2,4):raise ValueError(f'Missing scalar production symbol {n}')
    if syms.get('objs',{}).get('size')!=2000:raise ValueError('Object layout changed; update the independent decoder')
    memory=','.join(f'{syms[n]["address"]:x}' for n in FIELDS)
    music=bank.read_bytes();rom=(build/'bore.nds').read_bytes()
    magic,count,stride,start=struct.unpack_from('<4sIII',music)
    if (magic,stride,start)!=(b'BDM2',96,16) or count not in (127,128):raise ValueError('wrong music bank')
    embedded=[]
    for m in re.finditer(rb'BMDA(.{8})BDM\.',rom,re.S):
        offset,size=struct.unpack('<II',m[1])
        if offset and size==len(music) and rom[offset:offset+size]==music:embedded.append(offset)
    if len(embedded)!=1:raise ValueError('ROM bank differs from selected bank')
    paths=git('ls-files','ports/dsi/source','src','tools/dsbuild','tools/dsemu/run.cpp').splitlines()
    paths+=['ports/dsi/test/ds_catalog_smoke.py','ports/dsi/test/ds_modal_input_check.py']
    manifest={'commit':git('rev-parse','HEAD'),'source_sha256':{p:digest(ROOT/p) for p in sorted(set(paths))},
              'rom_sha256':digest(build/'bore.nds'),'elf_sha256':digest(build/'bore.elf'),
              'bank_sha256':digest(bank),'bank_tracks':count,'runner_sha256':digest(runner),
              'method':'fresh save, ordinary pad/stylus, observed RAM only; no game test hooks',
              'scope':'emulated DS with 8 KiB EEPROM; no physical-hardware certification',
              'symbols':{n:syms[n] for n in (*FIELDS,'objs')},'route':ROUTE,'shots':SHOTS,
              'ram_snapshots':{'play':[1380],'resume':[180]}}
    write_json(out/'manifest.json',manifest)
    def replay(name,frames,route,shots):
        env=dict(os.environ,DBGMEM=memory,DBGMEMSHOTS='1',BORE_SAV=str(out/f'{name}.sav'))
        for k in ('POKE','DBGPC','RTCNOW','RAMDUMP','RAMPFX'):env.pop(k,None)
        env.update(RAMDUMP='1380' if name=='play' else '180',RAMPFX=str(out/f'{name}-ram'))
        cmd=[str(runner),str(build/'bore.nds'),str(frames),str(out/f'{name}.ppm'),';'.join(route),','.join(map(str,shots))]
        with (out/f'{name}.log').open('w') as f:subprocess.run(cmd,env=env,stdout=f,stderr=subprocess.STDOUT,check=True,timeout=180)
        states={}
        for l in (out/f'{name}.log').read_text().splitlines():
            m=re.fullmatch(r'f(\d+):((?: -?\d+)+)',l)
            if m:
                values=list(map(int,m[2].split()))
                if len(values)!=len(FIELDS):raise ValueError('memory field count')
                states[int(m[1])]={n:v if syms[n]['size']==4 else v&((1<<(8*syms[n]['size']))-1) for n,v in zip(FIELDS,values)}
        for f in shots:
            if f not in states:raise ValueError(f'Missing {name} snapshot {f}')
        return states
    states=replay('play',1900,ROUTE,SHOTS)
    save=(out/'play.sav').read_bytes()
    if len(save)!=8192:raise ValueError('expected 8 KiB EEPROM')
    (out/'resume.sav').write_bytes(save)
    resumed=replay('resume',260,[key(100,1)],[80,180,240])
    checks=[]
    def ck(ok,label):checks.append({'name':label,'passed':bool(ok)})
    s=lambda f:states[f]
    base=s(480)
    ck(s(300)['mode']==1,'fresh life reaches Live')
    ck(base['mode']==2 and base['pick']==-1 and base['cat']==0,'Furnish opens item browser directly')
    ck(s(520)['buy_categories']==1 and s(520)['bcat_page']==0,'visible category bar opens picker')
    ck(s(580)['bcat_page']==1,'pad pages category picker')
    ck(s(640)['bcat_sel']==6,'Down focuses Skate')
    ck(s(700)['cat']==6 and not s(700)['buy_categories'],'A opens named Skate category')
    ck(s(780)['cat']==5 and s(860)['cat']==6,'shoulders browse categories')
    ck(s(780)['bb_yaw']==base['bb_yaw']==s(860)['bb_yaw'],'category shoulders leave camera unchanged')
    ck(s(960)['bcat_page']==0 and s(1020)['cat']==0,'category page back reaches Seats')
    ck(s(1080)['pick']==0 and s(1080)['funds']==base['funds'] and s(1080)['nobj']==base['nobj'],'touch row release selects Chair without purchase')
    ck(s(1140)['prot']==1 and s(1140)['bb_yaw']==base['bb_yaw'],'R turns Chair without turning camera')
    ck(s(1220)['pick']==-1 and s(1220)['mode']==2 and s(1220)['bsel']==2,'Back restores item position')
    ck(s(1300)['pick']==0 and s(1300)['prot']==0 and s(1300)['nobj']==base['nobj'],'pad selection enters clean placement without buying')
    ck(s(1380)['funds']==base['funds']-90 and s(1380)['nobj']==base['nobj']+1,'separate placement purchases one Chair for 90')
    ck(s(1460)['pick']==-1 and s(1460)['nobj']==s(1380)['nobj'] and s(1460)['funds']==base['funds']-90,'placement Back owns simultaneous confirm')
    ck(s(1540)['mode']==1 and s(1540)['funds']==base['funds']-90,'browser Back owns simultaneous confirm')
    ck(s(1860)['mode']==5,'save and title completes')
    ck(resumed[180]['mode']==1 and resumed[180]['funds']==base['funds']-90 and resumed[180]['nobj']==s(1380)['nobj'],'cold process resumes purchased furniture')
    object_states={}
    for name,frame in (('play',1380),('resume',180)):
        path=out/f'{name}-ram_{frame}.bin';data=path.read_bytes()
        if len(data)!=4*1024*1024:raise ValueError('Missing or incomplete observed RAM snapshot')
        at=syms['objs']['address']-0x02000000;object_states[name]=data[at:at+s(1380)['nobj']*5]
        compressed=gzip.compress(data,compresslevel=6,mtime=0)
        if gzip.decompress(compressed)!=data:raise ValueError('RAM evidence compression changed bytes')
        path.with_suffix('.bin.gz').write_bytes(compressed);path.unlink()
    ck(object_states['play'][-5:]==bytes((s(1300)['pcx'],s(1300)['pcy'],0,0,0)),
       'purchased object is the selected Chair at the requested floor-plan cell')
    ck(object_states['play']==object_states['resume'],'cold reload preserves every placed object byte')
    for frame in (480,520,580,640,700,780,860,960,1020,1080,1140,1220,1300):
        ck(s(frame)['funds']==base['funds'] and s(frame)['nobj']==base['nobj'],f'browsing/selection at {frame} preserves economy')
    images=[]
    for ppm in sorted(out.glob('*.ppm')):
        png=ppm.with_suffix('.png');png_from_ppm(ppm);images.append({'file':png.name,'sha256':digest(png)})
    expected=[out/f'play_{f}.png' for f in SHOTS]+[out/f'resume_{f}.png' for f in (80,180,240)]
    ck(all(p.is_file() for p in expected),'all requested screenshots retained')
    write_json(out/'states.json',{'play':states,'resume':resumed})
    result={'passed':all(c['passed'] for c in checks),'checks':checks,'screenshots':images,
            'play_save_sha256':hashlib.sha256(save).hexdigest(),'resume_save_sha256':digest(out/'resume.sav'),
            'ram_sha256':{p.name:digest(p) for p in out.glob('*-ram_*.bin.gz')},
            'manifest_sha256':digest(out/'manifest.json')}
    write_json(out/'results.json',result)
    for c in checks:print(('PASS ' if c['passed'] else 'FAIL ')+c['name'])
    print(f'DS native catalog: {sum(c["passed"] for c in checks)}/{len(checks)}')
    return 0 if result['passed'] else 1

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('build',type=Path)
    ap.add_argument('--bank',type=Path,default=Path(os.environ.get('BORE_TOUKEBOX_DS',str(ROOT/'.bore2-generated/handheld')))/'dsmusic.bin')
    ap.add_argument('--runner',type=Path,default=Path(os.environ.get('DSRUN','/tmp/dsrun')))
    a=ap.parse_args();raise SystemExit(run(a.build.resolve(),a.bank.resolve(),a.runner.resolve()))
