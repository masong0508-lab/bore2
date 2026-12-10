#!/usr/bin/env python3
"""Read-only audit of relocated DS modal CI evidence; never reruns gameplay."""
import argparse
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
def require(ok,why):
    if not ok:raise ValueError(why)
def git(repo,*args):return subprocess.check_output(['git','-C',str(repo),*args])


def audit(a):
    e=a.evidence.resolve();manifest=read(e/'manifest.json');results=read(e/'results.json')
    commit=git(a.repo,'rev-parse',a.commit+'^{commit}').decode().strip()
    require(manifest['commit']==commit and manifest['tracked_worktree_status']=='','Modal source identity/clean checkout mismatch')
    require(results['passed'] is True and len(results['checks'])==70 and all(c.get('passed') is True for c in results['checks']),'Missing or failed native modal checks')
    for key in ('method','commit','rom_sha256','bank_tracks','bank_sha256'):
        require(results[key]==manifest[key],'Result identity differs: '+key)
    rom=a.rom.read_bytes();bank=a.bank.read_bytes()
    require(sha(rom)==manifest['rom_sha256'] and digest(a.elf)==manifest['elf_sha256'],'Downloaded ROM/retained ELF mismatch')
    require(sha(bank)==manifest['bank_sha256'] and manifest['bank_tracks']==a.tracks and
            struct.unpack_from('<4sIII',bank)==(b'BDM2',a.tracks,96,16),'Selected bank mismatch')
    embedded=[]
    for marker in re.finditer(rb'BMDA(.{8})BDM\.',rom,re.S):
        offset,size=struct.unpack('<II',marker[1])
        if offset and size==len(bank) and rom[offset:offset+size]==bank:
            embedded.append({'marker_offset':marker.start(),'bank_offset':offset,'bank_bytes':size})
    require(embedded==[manifest['embedded_music']],'Complete embedded bank receipt mismatch')
    paths={'ports/dsi/source/main.c','ports/dsi/test/ds_modal_input_test.py',
           'ports/dsi/test/ds_modal_input_smoke.sh','ports/dsi/test/ds_modal_input_check.py','tools/dsemu/run.cpp'}
    require(set(manifest['source_sha256'])==paths,'Source inventory mismatch')
    for path in paths:require(sha(git(a.repo,'show',commit+':'+path))==manifest['source_sha256'][path],'Committed source mismatch: '+path)
    helper='ports/dsi/test/ds_modal_input_check.py'
    require(digest(a.repo/helper)==manifest['source_sha256'][helper],'Local decoder is not the pinned committed version')
    sys.path.insert(0,str(a.repo/'ports/dsi/test'));m=importlib.import_module('ds_modal_input_check')
    require(manifest['frames']==1620 and manifest['input_route']==m.ROUTE and manifest['screenshots']==list(m.SHOTS) and
            manifest['ram_frames']==list(m.RAM_FRAMES) and manifest['fields']==list(m.FIELDS),'Fixed modal input/capture recipes differ')
    nm=shutil.which(os.environ.get('LLVM_NM','llvm-nm')) or shutil.which('nm')
    require(nm is not None,'ELF symbol reader unavailable')
    text=subprocess.check_output([nm,'--defined-only',str(a.elf)],text=True)
    symbols={p[2]:p[0].lower() for line in text.splitlines() if len(p:=line.split())==3 and re.fullmatch('[0-9a-fA-F]+',p[0])}
    require(manifest['symbol_addresses']=={n:symbols[n] for n in m.FIELDS},'Symbol addresses do not match retained CI ELF')
    for filename,value in [('route.txt',m.ROUTE),('shots.txt',','.join(map(str,m.SHOTS))),
                           ('ram-frames.txt',','.join(map(str,m.RAM_FRAMES))),
                           ('dbgmem.txt',','.join(manifest['symbol_addresses'][n] for n in m.FIELDS))]:
        require((e/filename).read_text().strip()==value,'Input receipt differs: '+filename)
    states=m.read_states(e/'emulate.log');recorded=read(e/'states.json')
    evaluated=m.evaluate(states,a.tracks)
    require(all(c['passed'] for c in evaluated),'Re-evaluated native modal behavior failed')
    require(recorded=={str(frame):states[frame] for frame in m.SHOTS},'Recorded states differ from exact native telemetry')
    images={x['ppm']:x for x in results['screenshots']}
    expected={f'modal_{frame}.ppm' for frame in m.SHOTS}
    require(len(images)==len(results['screenshots'])==len(expected) and set(images)==expected,'Screenshot inventory mismatch')
    from PIL import Image
    image_hashes=[]
    for filename in sorted(expected):
        record=images[filename];require(record['png']==Path(filename).with_suffix('.png').name,'Unexpected PNG filename')
        raw=(e/filename).read_bytes()
        require(raw.startswith(b'P6\n256 384\n255\n') and len(raw)==15+256*384*3 and sha(raw)==record['sha256'],'Native screenshot receipt mismatch')
        lower=raw[15+256*192*3:]
        require(len({lower[i:i+3] for i in range(0,len(lower),3)})>=3,'Blank lower-screen screenshot')
        with Image.open(e/record['png']) as im:
            require(im.size==(256,384) and im.convert('RGB').tobytes()==raw[15:],'PNG pixels differ from native screenshot')
        image_hashes.append({'ppm':filename,'ppm_sha256':sha(raw),'png_sha256':digest(e/record['png'])})
    ram_hashes=[]
    for frame in m.RAM_FRAMES:
        path=e/f'ram_{frame}.bin';raw=path.read_bytes()
        require(len(raw)==4*1024*1024,'Incomplete native RAM capture')
        decoded={n:struct.unpack_from('<i',raw,int(manifest['symbol_addresses'][n],16)-0x02000000)[0] for n in m.FIELDS}
        require(decoded==states[frame],'RAM disagrees with exact-frame telemetry')
        ram_hashes.append({'file':path.name,'sha256':sha(raw)})
    return {'passed':True,'scope':__doc__.strip(),'commit':commit,'rom_sha256':sha(rom),
            'elf_sha256':digest(a.elf),'bank_tracks':a.tracks,'bank_sha256':sha(bank),
            'source_files':len(paths),'native_checks':len(results['checks']),
            'behavior_checks_re_evaluated':len(evaluated),'screenshots_checked':len(image_hashes),
            'ram_captures_checked':len(ram_hashes),'capture_hashes':image_hashes,'ram_hashes':ram_hashes}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('evidence',type=Path)
    for flag in ('rom','elf','bank','repo'):p.add_argument('--'+flag,type=Path,required=True)
    p.add_argument('--commit',required=True);p.add_argument('--tracks',type=int,choices=(126,127),required=True)
    args=p.parse_args()
    try:result=audit(args)
    except (OSError,ValueError,KeyError,TypeError,struct.error,subprocess.CalledProcessError) as exc:result={'passed':False,'error':str(exc)}
    print(json.dumps(result,indent=2));raise SystemExit(0 if result['passed'] else 1)
