#!/usr/bin/env python3
"""Read-only audit of relocated catalog/services/household native CI evidence.

Checks exact source/build/bank identities, fixed capture recipes, decoded RAM,
fixtures, screenshots and save receipts. Does not rerun the emulator or change
recorded CI paths. The maintained native gates remain the gameplay acceptance.
"""
import argparse
import gzip
import hashlib
import importlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys


def sha(data):return hashlib.sha256(data).hexdigest()
def digest(path):return sha(path.read_bytes())
def read(path):return json.loads(path.read_text())
def require(ok,label):
    if not ok:raise ValueError(label)
def git(repo,*args):return subprocess.check_output(['git','-C',str(repo),*args])
def raw_ram(path):
    data=path.read_bytes() if path.exists() else gzip.decompress(path.with_suffix('.bin.gz').read_bytes())
    require(len(data)==4*1024*1024,'Incomplete full RAM capture: '+path.name)
    return data

def image_check(e,name,png_sha=None,ppm_sha=None):
    from PIL import Image
    ppm=e/name;png=ppm.with_suffix('.png');raw=ppm.read_bytes()
    require(raw.startswith(b'P6\n256 384\n255\n') and len(raw)==15+256*384*3,'Invalid screenshot: '+name)
    if ppm_sha:require(sha(raw)==ppm_sha,'PPM receipt mismatch: '+name)
    if png_sha:require(digest(png)==png_sha,'PNG receipt mismatch: '+png.name)
    with Image.open(png) as im:
        require(im.size==(256,384) and im.convert('RGB').tobytes()==raw[15:],'PNG pixels differ from native PPM: '+name)
    require(len(set(raw[15:]))>16,'Blank screenshot: '+name)


def reconstruct(original,saved,edits):
    output=bytearray();prior=0
    for change in edits:
        a,b=change['old_start'],change['old_end'];replacement=bytes.fromhex(change['new_hex'])
        require(prior<=a<=b<=len(original) and original[a:b].hex()==change['old_hex'],'Fixture original edit mismatch')
        output+=original[prior:a]
        require(change['new_start']==len(output) and change['new_end']==len(output)+len(replacement),'Fixture new edit offsets mismatch')
        output+=replacement;prior=b
    output+=original[prior:]
    require(output==saved,'Declared fixture edits do not reconstruct the actual save')


def main(a):
    e=a.evidence.resolve();m=read(e/'manifest.json');r=read(e/'results.json')
    commit=git(a.repo,'rev-parse',a.commit+'^{commit}').decode().strip()
    require(m['commit']==commit,'Manifest is not from expected CI head')
    require(r['passed'] is True and len(r['checks'])=={'catalog':34,'services':250,'household':46}[a.kind] and all(c.get('passed') is True for c in r['checks']),'Native checks missing or failed')
    for key in ('commit','rom_sha256','elf_sha256','bank_tracks','bank_sha256'):
        if key in r:require(r[key]==m[key],'Result identity differs: '+key)
    rom=a.rom.read_bytes();bank=a.bank.read_bytes()
    require(sha(rom)==m['rom_sha256'] and digest(a.elf)==m['elf_sha256'],'Selected ROM/ELF identity mismatch')
    if (e/'bore.elf').exists():require(digest(e/'bore.elf')==m['elf_sha256'],'Retained ELF mismatch')
    require(sha(bank)==m['bank_sha256'] and m['bank_tracks']==a.tracks and struct.unpack_from('<4sIII',bank)==(b'BDM2',a.tracks,96,16),'Bank identity/header mismatch')
    embedded=[]
    for match in re.finditer(rb'BMDA(.{8})BDM\.',rom,re.S):
        offset,size=struct.unpack('<II',match[1])
        if offset and size==len(bank) and rom[offset:offset+size]==bank:embedded.append({'offset':offset,'bytes':size})
    require(len(embedded)==1,'Complete selected bank not embedded exactly once')
    if 'embedded_music' in m:require(m['embedded_music']==embedded[0],'Embedded bank receipt mismatch')
    roots=['ports/dsi/source','src','tools/dsbuild','tools/dsemu/run.cpp']
    if a.kind!='catalog':roots+=['tools/neighborhood_music.py','tools/preserve_soundtrack.py']
    extras={'catalog':['ds_catalog_smoke.py','ds_modal_input_check.py'],
            'services':['ds_services_smoke.sh','ds_services_check.py','ds_services_test.py','ds_play_flow_check.py','ds_modal_input_check.py'],
            'household':['ds_household_check.py','ds_household_smoke.sh','ds_play_flow_check.py','ds_modal_input_check.py']}[a.kind]
    expected=set(git(a.repo,'ls-tree','-r','--name-only',commit,'--',*roots).decode().splitlines())|{'ports/dsi/test/'+p for p in extras}
    require(set(m['source_sha256'])==expected,'Incomplete source input inventory')
    for path in expected:require(sha(git(a.repo,'show',commit+':'+path))==m['source_sha256'][path],'Source hash mismatch: '+path)
    # Only import helpers after the local verifier modules are pinned to the
    # expected committed bytes. These helpers decode evidence; no replay runs.
    helpers=['ds_modal_input_check.py','ds_play_flow_check.py','ds_catalog_smoke.py','ds_services_check.py','ds_household_check.py']
    for name in helpers:
        path='ports/dsi/test/'+name
        require(digest(a.repo/path)==sha(git(a.repo,'show',commit+':'+path)),'Local decoder differs: '+name)
    sys.path.insert(0,str(a.repo/'ports/dsi/test'))
    nm=shutil.which(os.environ.get('LLVM_NM','llvm-nm')) or shutil.which('nm')
    require(nm is not None,'A native ELF symbol reader is required')
    text=subprocess.check_output([nm,'--defined-only','--print-size',str(a.elf)],text=True)
    symbols={p[3]:{'address':int(p[0],16),'size':int(p[1],16)} for line in text.splitlines()
             if len(p:=line.split())==4 and re.fullmatch('[0-9a-fA-F]+',p[0])}
    if a.kind=='catalog':
        c=importlib.import_module('ds_catalog_smoke');required=(*c.FIELDS,'objs')
    elif a.kind=='services':
        s=importlib.import_module('ds_services_check');required=(*s.INTS,*s.SHORTS,*s.BYTES,*s.ARRAYS,'msg')
    else:
        f=importlib.import_module('ds_play_flow_check');required=(*f.FIELDS,*f.BUFFERS)
        for name,offset in (('active_ticks',0),('minute_ticks',4)):
            symbols[name]={'address':symbols['live_pacing']['address']+offset,'size':4}
    require(m['symbols']=={name:symbols[name] for name in required},'Manifest symbol inventory/address/size differs from supplied ELF')
    captures=0;ram_count=0;fixture_count=0
    if a.kind=='catalog':
        c=importlib.import_module('ds_catalog_smoke');states=read(e/'states.json')
        require(m['route']==c.ROUTE and m['shots']==c.SHOTS and m['ram_snapshots']=={'play':[1380],'resume':[180]},'Catalog capture/input recipes changed')
        require(digest(e/'manifest.json')==r['manifest_sha256'],'Catalog manifest receipt mismatch')
        images={x['file']:x for x in r['screenshots']}
        for name,shots in [('play',c.SHOTS),('resume',[80,180,240])]:
            logged={}
            for line in (e/(name+'.log')).read_text().splitlines():
                match=re.fullmatch(r'f(\d+):((?: -?\d+)+)',line)
                if match:
                    values=list(map(int,match[2].split()))
                    require(len(values)==len(c.FIELDS),'Catalog telemetry width mismatch')
                    logged[str(int(match[1]))]={n:v if m['symbols'][n]['size']==4 else v&((1<<(8*m['symbols'][n]['size']))-1) for n,v in zip(c.FIELDS,values)}
            for frame in shots:
                require(states[name][str(frame)]==logged[str(frame)],'Catalog state differs from native telemetry')
                png=f'{name}_{frame}.png';image_check(e,f'{name}_{frame}.ppm',images[png]['sha256']);captures+=1
            require(digest(e/(name+'.sav'))==r[name+'_save_sha256'],'Catalog save receipt mismatch')
        objects=[]
        for name,frame in [('play',1380),('resume',180)]:
            path=e/f'{name}-ram_{frame}.bin';data=raw_ram(path);ram_count+=1
            require(digest(path.with_suffix('.bin.gz'))==r['ram_sha256'][path.name+'.gz'],'Catalog RAM archive hash mismatch')
            for n in c.FIELDS:
                sym=m['symbols'][n];fmt={1:'<B',2:'<H',4:'<i'}[sym['size']]
                require(struct.unpack_from(fmt,data,sym['address']-0x02000000)[0]==states[name][str(frame)][n],'Catalog RAM differs from telemetry: '+n)
            count=states[name][str(frame)]['nobj'];offset=m['symbols']['objs']['address']-0x02000000
            objects.append(data[offset:offset+count*5])
        require(objects[0]==objects[1] and objects[0][-5:]==bytes((6,11,0,0,0)),'Catalog purchased objects lost on reload')
    elif a.kind=='services':
        s=importlib.import_module('ds_services_check');states=read(e/'states.json')
        require(m['tracked_worktree_status']=='','Service CI checkout was dirty')
        require(m['cases']==list(s.CASES) and m['runs']==s.evidence_recipes(e,m),'Service mandatory input/capture recipes differ')
        images={(x['run'],x['frame']):x for x in r['screenshots']}
        for name in s.CASES[:-1]:s.fixture_proof(e,m,name);fixture_count+=1
        for name,run in m['runs'].items():
            logged={}
            for line in (e/f'{name}.log').read_text().splitlines():
                match=re.fullmatch(r'f(\d+):\s+((?:-?\d+\s*)+)',line)
                if match:
                    values=list(map(int,match[2].split()))
                    if len(values)==len(s.LOG_FIELDS):logged[int(match[1])]=dict(zip(s.LOG_FIELDS,values))
            for frame in run['ram_frames']:
                decoded=s.ram(e/f'{name}-ram_{frame}.bin',m);ram_count+=1
                require(decoded==states[name][str(frame)],'Service decoded RAM differs from recorded state')
                require(logged[frame]=={n:decoded[n] for n in s.LOG_FIELDS},'Service native telemetry differs from RAM')
            for frame in run['screenshots']:
                record=images[name,frame];image_check(e,f'{name}_{frame}.ppm',record['png_sha256'],record['sha256']);captures+=1
        p=states['travel-poor']['780']
        require(p['funds']==34 and p['travel_sel']==2 and '$35' in p['message'],'Unaffordable ticket lost its fare/state')
        refusals=read(e/'verifier-refusal.json')
        required_refusals={'missing screenshot','omitted screenshot list','erased named row','missing RAM',
                           'changed ROM identity','missing source identity','changed fixture',
                           'changed fixture declaration','missing route'}
        require(refusals['passed'] is True and len(refusals['tests'])==len(required_refusals)
                and {x['mutation'] for x in refusals['tests']}==required_refusals
                and all(x['rejected'] is True for x in refusals['tests']),'Evidence refusal cases failed/missing')
    else:
        h=importlib.import_module('ds_household_check');f=importlib.import_module('ds_play_flow_check')
        require(m['runs']==h.RUNS,'Household capture/input recipes differ')
        recorded=read(e/'states.json');fixture=read(e/'fixture.json')
        states={n:{frame:h.read_state(e/f'{n}-ram_{frame}.bin',m) for frame in run['ram']} for n,run in h.RUNS.items()}
        logs={n:f.log_states(e/f'{n}.log') for n in h.RUNS}
        saves={n:f.decode_save(e/f'{n}.sav') for n in h.RUNS}
        evaluated=h.evaluate(states,logs,saves,fixture,a.tracks)
        require(all(x['passed'] for x in evaluated),'Re-evaluated household state check failed')
        require(json.loads(json.dumps(states))==recorded['ram'],'Household RAM differs from recorded state')
        require(digest(e/'seed.sav')==fixture['origin_save_sha256'] and digest(e/'fixture-input.sav')==fixture['fixture_save_sha256'],'Household fixture hashes differ')
        require(fixture['source_sha256']==m['source_sha256'] and fixture['rom_sha256']==m['rom_sha256'],'Household fixture build differs')
        reconstruct(saves['seed']['raw'],f.decode_save(e/'fixture-input.sav')['raw'],fixture['raw_edits']);fixture_count=1
        images={x['ppm']:x for x in r['screenshots']}
        archives={x['file']:x for x in read(e/'ram-archive.json')}
        for name,run in h.RUNS.items():
            require(digest(e/(name+'.sav'))==r['save_sha256'][name],'Household save receipt differs')
            for frame in run['ram']:
                path=e/f'{name}-ram_{frame}.bin';data=raw_ram(path);record=archives[path.name+'.gz'];ram_count+=1
                require(sha(data)==record['raw_sha256'] and digest(path.with_suffix('.bin.gz'))==record['compressed_sha256'],'Household RAM archive receipt differs')
            for frame in run['shots']:
                name_ppm=f'{name}_{frame}.ppm';image_check(e,name_ppm,ppm_sha=images[name_ppm]['sha256']);captures+=1
        require((e/'care.sav').read_bytes()==(e/'resume.sav').read_bytes(),'Household cold reload rewrote EEPROM')
    return {'passed':True,'scope':__doc__.strip(),'kind':a.kind,'commit':commit,'evidence':str(e),
            'rom_sha256':sha(rom),'elf_sha256':digest(a.elf),'tracks':a.tracks,'bank_sha256':sha(bank),
            'source_files':len(expected),'native_checks':len(r['checks']),'screenshots_checked':captures,
            'ram_captures_checked':ram_count,'fixtures_reconstructed':fixture_count}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('kind',choices=('catalog','services','household'));p.add_argument('evidence',type=Path)
    for option in ('rom','elf','bank','repo'):p.add_argument('--'+option,type=Path,required=True)
    p.add_argument('--commit',required=True);p.add_argument('--tracks',type=int,choices=(126,127),required=True)
    args=p.parse_args()
    try:report=main(args)
    except (OSError,ValueError,KeyError,TypeError,struct.error,subprocess.CalledProcessError) as error:report={'passed':False,'error':str(error)}
    print(json.dumps(report,indent=2));raise SystemExit(0 if report['passed'] else 1)
