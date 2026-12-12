#!/usr/bin/env python3
"""Release-ROM household care replay with a disclosed, CRC-valid save fixture."""
import argparse
import copy
import csv
import difflib
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import time

import ds_play_flow_check as flow
from ds_modal_input_check import digest, git, png_from_ppm, write_json

ROOT = Path(__file__).resolve().parents[3]
key, tap = flow.key, flow.tap
RUNS = {
    'seed': {'frames': 600, 'route': [key(100, 1), key(120, 1), key(140, 8), key(160, 1), key(200, 1), key(350, 8),
             tap(390, 218, 26), tap(430, 128, 122)], 'shots': [80, 300, 550], 'ram': [550]},
    'care': {'frames': 1160, 'route': [key(100, 1), key(105, 8), key(220, 8), key(760, 8),
             tap(820, 98, 26), tap(860, 128, 50), key(940, 2), key(980, 8),
             tap(1020, 218, 26), tap(1060, 128, 122)],
             'shots': [180, 260, 350, 450, 700, 800, 900, 1120],
             'ram': [180, 260, 350, 450, 700, 800, 900, 1120]},
    'resume': {'frames': 480, 'route': [key(100, 1), key(105, 8), tap(240, 98, 26),
               tap(280, 128, 50)], 'shots': [180, 320, 440], 'ram': [180, 320]},
}


def prepare(build, bank_dir, runner):
    e = build / 'household'
    e.mkdir(exist_ok=True)
    symbols = flow.symbol_table(e / 'symbols.txt')
    layout = flow.trait_layout(e)
    if layout['size'] * 6 != symbols['dtr']['size']:
        raise ValueError('Native trait layout disagrees with production header')
    music = (bank_dir / 'dsmusic.bin').resolve()
    data = music.read_bytes()
    magic, tracks, stride, start = struct.unpack_from('<4sIII', data)
    if (magic, stride, start) != (b'BDM2', 96, 16) or tracks not in (127, 128):
        raise ValueError('Expected the selected complete 127/128-track bank')
    rom = (build / 'bore.nds').read_bytes()
    embedded = []
    for match in re.finditer(rb'BMDA(.{8})BDM\.', rom, re.S):
        off, size = struct.unpack('<II', match[1])
        if off and rom[off:off+size] == data:
            embedded.append({'offset': off, 'bytes': size})
    if len(embedded) != 1:
        raise ValueError('Release ROM does not contain exactly the selected bank')
    paths = git('ls-files', 'ports/dsi/source', 'src', 'tools/dsbuild', 'tools/dsemu/run.cpp',
                'tools/neighborhood_music.py', 'tools/preserve_soundtrack.py').splitlines()
    paths += ['ports/dsi/test/' + p for p in ('ds_household_check.py', 'ds_household_smoke.sh',
              'ds_play_flow_check.py', 'ds_modal_input_check.py')]
    manifest = {'method': 'release ROM, actual pad/stylus input, no POKE or test build',
        'save_scope': '8 KiB EEPROM; physical cartridges and 64 KiB flash are outside this replay',
        'commit': git('rev-parse', 'HEAD'), 'source_sha256': {p: digest(ROOT / p) for p in sorted(set(paths))},
        'rom_sha256': digest(build / 'bore.nds'), 'elf_sha256': digest(build / 'bore.elf'),
        'bank_path': str(music), 'bank_sha256': digest(music), 'bank_tracks': tracks,
        'runner_path': str(runner), 'runner_sha256': digest(runner), 'embedded_music': embedded[0],
        'symbols': symbols, 'trait_layout': layout, 'runs': RUNS}
    write_json(e / 'manifest.json', manifest)
    shutil.copyfile(build / 'bore.elf', e / 'bore.elf')


def make_fixture(build):
    e = build / 'household'
    save = flow.decode_save(e / 'seed.sav')
    original = save['raw']
    raw = bytearray(original[:flow.LOT_START])
    struct.pack_into('<2i', raw, 16, 0, 0)
    # Preserve the generated home and its real catalog objects. Pick a clear
    # indoor position a short walk from its existing ordinary kitchen items.
    lot = next(l for l in save['lots'] if l['coords'] == [save['core']['lot_bx'], save['core']['lot_by']])
    footprints, _ = flow.item_footprints()
    catalog = (ROOT/'ports/dsi/source/ds_items.h').read_text().split('static const Item ITEMS[NITEM] = {',1)[1].split('};',1)[0]
    items = [next(csv.reader([re.sub(r'C15\([^)]*\)','0',line.split('}',1)[0].split('{',1)[1])],skipinitialspace=True))
             for line in catalog.splitlines() if line.lstrip().startswith('{ "')]
    # Original household kitchen IDs have ordinary, free actions. No island,
    # farm, transport or paid arcade item is introduced into the fixture.
    kitchen = {i for i,item in enumerate(items[:52]) if int(item[12])==0 and int(item[13])>0}
    occupied = set()
    food = []
    for index, (x, y, c, i, rot) in enumerate(lot['objects']):
        kind, w, h = footprints[c * 4 + i]
        if rot & 1:
            w, h = h, w
        if not rot >> 2:
            if c * 4 + i in kitchen:
                food.append((index, x, y))
            if kind != 1:
                occupied.update((xx, yy) for xx in range(x, x+w) for yy in range(y, y+h))
    if not food:
        raise ValueError('Generated home has no real ordinary kitchen furniture for this fixture')
    ground = lot['ground']
    free = [(x, y) for y in range(1, 12) for x in range(1, 12)
            if (x, y) not in occupied and ground[y*13+x]]
    def edge(a, b):
        x, y = a; xx, yy = b
        if xx != x:
            return ground[169+182+y*14+max(x, xx)] in (0, 5)
        return ground[169+max(y, yy)*13+x] in (0, 5)
    goals = {(x+dx, y+dy) for _, x, y in food for dx, dy in ((1,0),(-1,0),(0,1),(0,-1))
             if (x+dx, y+dy) in free and edge((x,y),(x+dx,y+dy))}
    distance = {cell: 0 for cell in goals}
    queue = list(goals)
    for cell in queue:
        for dx, dy in ((1,0),(-1,0),(0,1),(0,-1)):
            other = cell[0]+dx, cell[1]+dy
            if other in free and other not in distance and edge(cell,other):
                distance[other] = distance[cell]+1
                queue.append(other)
    starts = sorted((c for c in free if distance.get(c) == 3), key=lambda c: (c[1],c[0]))
    if not starts:
        raise ValueError('No clear three-cell approach to real generated furniture')
    npc = starts[0]
    poses = [next(c for c in free if c != npc), npc]
    poses += [c for c in free if c not in poses][:save['core']['nsim']-2]
    for i, (x, y) in enumerate(poses):
        offset = 212+i*152
        struct.pack_into('<6i', raw, offset, *([x*16,y*16]*3))
        struct.pack_into('<6i', raw, offset+24, *([90]*6))
        struct.pack_into('<6i', raw, offset+48, *([0]*6))
        struct.pack_into('<5i', raw, offset+72, -1,0,0,-1,0)
        struct.pack_into('<2i', raw, offset+104, -1,-1)
    struct.pack_into('<i', raw, 212+152+24, 20)
    raw[36+11] = 0       # Game speed 1x, legacy core option index.
    raw[36+28] = 0       # Autosave off, explicit saves remain the only writes.
    changes = {0x4c53: bytes(6), 0x4350: struct.pack('<HHI',1,0,0)}
    options = bytearray(flow.block(save,0x584f))
    options[0],options[1],options[10],options[16],options[17] = 0,4,0,1,1
    changes[0x584f] = bytes(options)
    for entry in save['lots']:
        raw.extend(entry['raw'])
    for block in save['blocks']:
        raw.extend(struct.pack('<HH',block['tag'],block['length']))
        raw.extend(changes.get(block['tag'],block['data']))
    raw = bytes(raw)
    flow.write_save(e / 'fixture-input.sav',raw,save['seq']+1)
    if flow.decode_save(e / 'fixture-input.sav')['raw'] != raw:
        raise ValueError('Independent save decoder rejected fixture roundtrip')
    (e / 'fixture-original-raw.bin').write_bytes(original)
    (e / 'fixture-input-raw.bin').write_bytes(raw)
    edits = [{'old_start':a,'old_end':b,'new_start':c,'new_end':d,
              'old_hex':original[a:b].hex(),'new_hex':raw[c:d].hex()}
             for tag,a,b,c,d in difflib.SequenceMatcher(None,original,raw,autojunk=False).get_opcodes() if tag!='equal']
    manifest=json.loads((e / 'manifest.json').read_text())
    write_json(e / 'fixture.json',{'purpose':'isolated hungry-housemate setup derived from this release ROM save',
        'origin_save_sha256':digest(e/'seed.sav'),'fixture_save_sha256':digest(e/'fixture-input.sav'),
        'rom_sha256':manifest['rom_sha256'],'source_sha256':manifest['source_sha256'],
        'changed_fields':['ctl=cur_sim=0','members placed in distinct clear existing home cells on floor0',
                          'all needs90 except member1 hunger20','idle actions, zero action remainders',
                          '1x, 144-minute day, passive loss off, menu pause on, real-time off, autosave off',
                          'persisted active/minute phase reset to0'],
        'member_cells':poses,'food_objects':food,'approach_distance_cells':3,'raw_edits':edits})


def replay(build, runner, name):
    e=build/'household';manifest=json.loads((e/'manifest.json').read_text());run=RUNS[name]
    env=os.environ.copy()
    for flag in ('POKE','DBGPC','RTCNOW'):
        env.pop(flag,None)
    env.update(BORE_SAV=str(e/f'{name}.sav'),DBGMEMSHOTS='1',
        DBGMEM=','.join(f"{manifest['symbols'][n]['address']:08x}" for n in flow.FIELDS),
        RAMDUMP=','.join(map(str,run['ram'])),RAMPFX=str(e/f'{name}-ram'))
    begin=time.monotonic()
    with (e/f'{name}.log').open('w') as log:
        subprocess.run([str(runner),str(build/'bore.nds'),str(run['frames']),str(e/f'{name}.ppm'),
            ';'.join(run['route']),','.join(map(str,run['shots']))],env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    write_json(e/f'{name}-runtime.json',{'emulator_frames':run['frames'],'host_seconds':time.monotonic()-begin,
               'scope':'diagnostic host runtime; not a physical DS frame-rate measurement'})


def read_state(path,manifest):
    state=flow.ram_state(path,manifest)
    data=path.read_bytes() if path.exists() else gzip.decompress(path.with_suffix('.bin.gz').read_bytes())
    off=manifest['symbols']['sims']['address']-0x02000000
    state['actions']=[dict(zip(('act','left','amount','object','duration'),struct.unpack_from('<5i',data,off+i*152+72)))
                       for i in range(state['nsim'])]
    return state


def evaluate(states,logs,saves,fixture,tracks):
    checks=[]
    def check(label,condition):checks.append({'check':label,'passed':bool(condition)})
    for name,run in RUNS.items():
        for frame in run['ram']:
            check(f'{name} frame{frame} RAM agrees with telemetry',
                  {k:states[name][frame][k] for k in flow.FIELDS}==logs[name].get(frame))
    start=states['care'][180];walk=states['care'][350];active=states['care'][450]
    done=states['care'][700];pause=states['care'][800];household=states['care'][900];saved=states['care'][1120]
    resume=states['resume'][180]
    check('pristine new life produces CRC-valid save and visible title',states['seed'][550]['mode']==5 and saves['seed']['core']['nsim']==3)
    check('fixture Continue starts paused before any active tick',start['mode']==1 and start['menu_open']==1 and start['active_ticks']==start['minute_ticks']==0)
    check('fixture hungry member and manual controlled member load exactly',start['ctl']==0 and start['members'][1]['needs'][0]==20 and all(v==90 for v in start['members'][0]['needs']))
    check('housemate begins ordinary kitchen action while walking to it',walk['actions'][1]['act']==0 and walk['actions'][1]['left']==0 and walk['members'][1]['position'][:2]!=start['members'][1]['position'][:2])
    check('care uses existing real generated kitchen furniture',walk['actions'][1]['object'] in [v[0] for v in fixture['food_objects']])
    check('arrival reaches ordinary timed recovery',active['actions'][1]['act']==0 and active['actions'][1]['left']>0 and active['members'][1]['needs'][0]>20)
    check('housemate completes need recovery',done['actions'][1]['act']==-1 and done['members'][1]['needs'][0]>45)
    check('only hunger changes during the household meal',done['members'][1]['needs'][1:]==start['members'][1]['needs'][1:])
    for frame in RUNS['care']['ram']:
        state=states['care'][frame]
        check(f'controlled member remains manual at frame{frame}',state['ctl']==0 and state['members'][0]['position'][:2]==start['members'][0]['position'][:2] and state['members'][0]['needs']==start['members'][0]['needs'] and state['actions'][0]['act']==-1)
    check('no autonomous spending',all(states['care'][f]['funds']==start['funds'] for f in RUNS['care']['ram']))
    check('native active simulation advances across ordinary care',240<=done['active_ticks']-states['care'][260]['active_ticks']<=450)
    check('144-minute setting advances game time by active phase',done['minutes']==start['minutes']+done['active_ticks']//360 and done['minute_ticks']==done['active_ticks']%360)
    check('household panel is reachable and pauses care/walking',pause['menu_open']==1 and household['popup']==7 and pause['active_ticks']==household['active_ticks'] and flow.member_poses(pause)==flow.member_poses(household) and flow.persisted_members(pause)==flow.persisted_members(household))
    check('care result saves and reaches title',saved['mode']==5 and saves['care']['core']['nsim']==start['nsim'])
    events=len(bytes.fromhex(resume['members'][0]['trait_events']))
    check('saved member identity, needs and progress match exact native state',flow.save_identity(saves['care'],events)==flow.persisted_members(saved) and flow.save_poses(saves['care'])==flow.member_poses(saved))
    version,minute_ticks,ticks=struct.unpack('<HHI',flow.block(saves['care'],0x4350))
    check('cold Continue pauses before timing or action advance',version==2 and resume['menu_open']==1 and resume['active_ticks']==ticks and resume['minute_ticks']==minute_ticks and resume['minutes']==saves['care']['core']['minutes'])
    check('cold Continue preserves every member position/floor/needs/identity/progress',flow.save_identity(saves['care'],events)==flow.persisted_members(resume) and flow.save_poses(saves['care'])==flow.member_poses(resume))
    check('cold household inspection pauses without new care reward',states['resume'][320]['popup']==7 and flow.persisted_members(resume)==flow.persisted_members(states['resume'][320]) and flow.member_poses(resume)==flow.member_poses(states['resume'][320]) and resume['active_ticks']==states['resume'][320]['active_ticks'])
    check('selected complete soundtrack remains ready',all(states[name][frame]['mus_n']==tracks and states[name][frame]['mus_ok']==1 for name in RUNS for frame in RUNS[name]['ram']))
    return checks


def verify(build):
    e=build/'household';manifest=json.loads((e/'manifest.json').read_text());fixture=json.loads((e/'fixture.json').read_text())
    states={name:{frame:read_state(e/f'{name}-ram_{frame}.bin',manifest) for frame in run['ram']} for name,run in RUNS.items()}
    logs={name:flow.log_states(e/f'{name}.log') for name in RUNS}
    saves={name:flow.decode_save(e/f'{name}.sav') for name in RUNS}
    checks=evaluate(states,logs,saves,fixture,manifest['bank_tracks'])
    def check(label,condition):checks.append({'check':label,'passed':bool(condition)})
    check('ROM, ELF, source, bank and runner match pinned inputs',digest(build/'bore.nds')==manifest['rom_sha256'] and digest(build/'bore.elf')==digest(e/'bore.elf')==manifest['elf_sha256'] and digest(Path(manifest['bank_path']))==manifest['bank_sha256'] and digest(Path(manifest['runner_path']))==manifest['runner_sha256'] and all(digest(ROOT/p)==sha for p,sha in manifest['source_sha256'].items()))
    check('fixture original and initialized saves match disclosed hashes',digest(e/'seed.sav')==fixture['origin_save_sha256'] and digest(e/'fixture-input.sav')==fixture['fixture_save_sha256'] and fixture['source_sha256']==manifest['source_sha256'] and fixture['rom_sha256']==manifest['rom_sha256'])
    check('cold Continue and panel inspection do not rewrite EEPROM',(e/'resume.sav').read_bytes()==(e/'care.sav').read_bytes())
    captures=[]
    for name,run in RUNS.items():
        for frame in run['shots']:
            captures.append(png_from_ppm(e/f'{name}_{frame}.ppm'))
    for name,frame in (('care',900),('resume',320)):
        check(f'all household rows are visibly drawn in {name} frame{frame}',flow.text_rows(e/f'{name}_{frame}.ppm',20,24,states[name][frame]['nsim'],38,175))
    if all(c['passed'] for c in checks):
        for label,run,frame,field,value in (('lost recovery','care',700,'needs',[20,90,90,90,90,90]),
             ('cold position loss','resume',180,'position',[0]*6),('cold wish loss','resume',180,'wishes_done','ff'*8)):
            broken=copy.deepcopy(states);broken[run][frame]['members'][1][field]=value
            check('verifier rejects '+label,not all(c['passed'] for c in evaluate(broken,logs,saves,fixture,manifest['bank_tracks'])))
        broken=copy.deepcopy(logs);broken['care'][180]['active_ticks']=1
        check('verifier rejects RAM/telemetry mismatch',not all(c['passed'] for c in evaluate(states,broken,saves,fixture,manifest['bank_tracks'])))
    write_json(e/'states.json',{'ram':states,'telemetry':logs})
    passed=all(c['passed'] for c in checks)
    write_json(e/'results.json',{'passed':passed,'method':manifest['method'],'commit':manifest['commit'],
        'rom_sha256':manifest['rom_sha256'],'elf_sha256':manifest['elf_sha256'],'bank_tracks':manifest['bank_tracks'],
        'bank_sha256':manifest['bank_sha256'],'save_scope':manifest['save_scope'],'checks':checks,'screenshots':captures,
        'save_sha256':{name:digest(e/f'{name}.sav') for name in RUNS}})
    for c in checks:
        if not c['passed']:print('FAIL:',c['check'])
    print(f"DS HOUSEHOLD NATIVE {'PASS' if passed else 'FAIL'}: {len(checks)} checks; {manifest['bank_tracks']} tracks; evidence {e}")
    if passed:
        archive=[]
        for path in sorted(e.glob('*-ram_*.bin')):
            data=path.read_bytes();out=path.with_suffix('.bin.gz');out.write_bytes(gzip.compress(data,mtime=0))
            if gzip.decompress(out.read_bytes())!=data:raise ValueError('RAM archive mismatch')
            archive.append({'file':out.name,'raw_sha256':hashlib.sha256(data).hexdigest(),'compressed_sha256':digest(out)});path.unlink()
        write_json(e/'ram-archive.json',archive)
    return 0 if passed else 1


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('command',choices=('prepare','fixture','run','verify'))
    parser.add_argument('build',type=Path);parser.add_argument('bank',type=Path,nargs='?');parser.add_argument('runner',type=Path,nargs='?')
    args=parser.parse_args();build=args.build.resolve()
    if args.command=='prepare':prepare(build,args.bank.resolve(),args.runner.resolve())
    elif args.command=='fixture':make_fixture(build)
    elif args.command=='verify':return verify(build)
    else:
        runner=args.runner.resolve();prepare(build,args.bank.resolve(),runner)
        (build/'household/seed.sav').unlink(missing_ok=True)
        replay(build,runner,'seed');make_fixture(build)
        shutil.copyfile(build/'household/fixture-input.sav',build/'household/care.sav')
        replay(build,runner,'care');shutil.copyfile(build/'household/care.sav',build/'household/resume.sav')
        replay(build,runner,'resume');return verify(build)
    return 0


if __name__=='__main__':raise SystemExit(main())
