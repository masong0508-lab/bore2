#!/usr/bin/env python3
"""Exercise the center, the shared dog editor and persistence with unmodified DS images."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
from ds_modal_input_check import png_from_ppm
from ds_play_flow_check import key, tap, decode_save

A,B,SEL,START,RIGHT,LEFT,UP,DOWN,R,L,X,Y=(1<<i for i in range(12))
paid=[key(100,A),key(120,A),key(140,START),key(160,A),key(200,A),key(330,START),tap(400,128,146),key(470,RIGHT),
      key(530,A),key(595,B),key(660,X),key(710,RIGHT),key(765,B),
      tap(830,200,177),tap(890,200,177),tap(950,184,137),
      key(1050,START),tap(1120,128,146),key(1180,UP),key(1240,A),
      key(1310,START),tap(1370,100,26),tap(1430,128,50),key(1490,Y),key(1550,UP),
      key(1610,A),key(1680,B),key(1750,START),tap(1810,218,26),tap(1870,128,122)]
custom=[tap(100,128,40),key(160,A),tap(225,192,142),
        key(280,LEFT),key(330,DOWN),key(380,RIGHT),tap(430,230,122),
        key(480,X),key(530,SEL),key(580,A),key(630,RIGHT),key(680,A),
        tap(730,139,106),key(780,START),key(845,A),key(900,Y),
        key(955,Y),key(1010,B),key(1060,B),
        tap(1110,18,171),key(1180,A),key(1260,A),key(1400,A),key(1600,START),
        tap(1660,218,26),tap(1720,128,122)]
resume=[key(100,A),key(210,START),tap(265,100,26),tap(320,128,50),key(390,Y)]
FIELDS=['mode','nsim','funds','popup','pet_page','pet_field','pet_is_cas','cas_kb','cas_step',
        'cas_pop','dog_have','dog.6','dog_coat','dog_ears','dog_size','dog_name','pet_draft','sname',
        'menu_tab','menu_open','action_sel','nobj','mus_n','sav_have']

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def run(build):
    folder=build/'pet-center'
    folder.mkdir(exist_ok=True)
    runner=Path(os.getenv("DSRUN","/tmp/dsrun"))
    if not all(marker in runner.read_bytes() for marker in (b"RAMDUMP",b"REALTOUCH")):
        runner=folder/"dsrun"
        subprocess.run([os.getenv("CXX","g++"),"-std=c++17","-O2","-DARCHITECTURE_x86_64=1",
                        "-DGDBSTUB_ENABLED","-I/tmp/melonDS/src","-I/tmp/melonDS/src/teakra/include",
                        str(Path(__file__).resolve().parents[3]/"tools/dsemu/run.cpp"),"/tmp/mb/src/libcore.a",
                        "/tmp/mb/src/teakra/src/libteakra.a","-lpthread","-o",str(runner)],check=True)
    sym={c[3]:[int(c[0],16)-0x2000000,int(c[1],16)] for row in subprocess.check_output(
        [os.getenv('LLVM_NM','llvm-nm'),'-S','--defined-only',str(build/'bore.elf')],text=True).splitlines()
        if len(c:=row.split())==4 and c[3] in FIELDS}
    assert set(sym)==set(FIELDS),set(FIELDS)-set(sym)
    result=dict(rom_sha256=sha(build/'bore.nds'),method='Fresh EEPROM, ordinary buttons and touch, observation only',routes={},checks=[])
    def replay(label,events,frames,sav):
        env={k:v for k,v in os.environ.items() if k not in ['POKE','RTCNOW','DBGPC','DBGMEM']}
        shots=','.join(map(str,frames))
        env.update(BORE_SAV=str(sav),REALTOUCH='1',RAMDUMP=shots,RAMPFX=str(folder/(label+'-ram')))
        with (folder/(label+'.log')).open('w') as log:
            subprocess.run([str(runner),str(build/'bore.nds'),str(frames[-1]+10),
                            str(folder/(label+'.ppm')),';'.join(events),shots],
                           env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
        states={}
        for f in frames:
            m=folder/f'{label}-ram_{f}.bin'
            data=m.read_bytes()
            assert len(data)==4194304
            s=states[f]={}
            for name,(off,size) in sym.items():
                assert 0<=off<off+size<=len(data)
                b=data[off:off+size]
                if name in ('dog_name','sname','pet_draft'):
                    s[name]=b.split(b'\0')[0].decode('ascii')
                    if name=='pet_draft':s['look']=list(b[10:13])
                else:s[name]=int.from_bytes(b,'little',signed=True)
            screenshot=folder/f'{label}_{f}.ppm'
            png_from_ppm(screenshot)
            s['png_sha256']=sha(screenshot.with_suffix('.png'))
            s['ram_sha256']=sha(m)
            m.unlink()
            screenshot.unlink()
        result['routes'][label]=dict(events=events,states=states,save_sha256=sha(sav))
        (folder/'results.json').write_text(json.dumps(result,indent=2))
        return states
    def check(title,ok):
        result['checks'].append(dict(name=title,passed=bool(ok)))
        if not ok:print('FAIL',title,flush=True)
    def verify_resume(label,sav,name,look,funds,food):
        before=sha(sav)
        life=decode_save(sav)
        dog=next(x['data'] for x in life['blocks'] if x['tag']==0x3144)
        check(label+' journal stores dog identity',dog[:9].split(b'\0')[0].decode()==name and list(dog[9:])==look)
        s=replay(label,resume,[80,180,355,450],sav)
        check(label+' cold Continue preserves save bytes',sha(sav)==before)
        check(label+' opens Household, then dog care',s[355]['popup']==7 and s[450]['popup']==4)
        check(label+' restored exact name and dog',s[180]['dog_have']==1 and s[450]['dog_name']==name)
        check(label+' restored coat, ears and size',[s[450]['dog_'+k] for k in ('coat','ears','size')]==look)
        check(label+' restored balance and food',s[450]['funds']==funds and s[450]['dog.6']==food)
    for title in ('adopt','create'):
        sav=folder/(title+'.sav')
        if sav.exists():sav.unlink()
        if title=='adopt':
            s=replay(title,paid,[300,370,440,500,560,630,745,795,870,920,1010,1155,1215,1275,1460,1520,1650,2050],sav)
            check('New life has no dog',s[300]['mode']==1 and not s[300]['dog_have'])
            check('Adoption Center is on Home',s[370]['menu_open'] and s[440]['popup']==9 and s[440]['pet_page']==1)
            check('Browse and cancel confirmation',s[500]['pet_draft']=='Penny' and s[560]['pet_page']==3 and s[630]['pet_page']==1)
            check('Cancel restores advertised dog',s[745]['look']==[2,1,0] and s[795]['look']==[1,1,0])
            check('Repeat tap on Review cannot confirm',s[870]['pet_page']==s[920]['pet_page']==3)
            check('Browsing never spends money',all(v['funds']==s[300]['funds'] and not v['dog_have'] for f,v in s.items() if f<=920))
            check('Pay $150 once and keep furniture intact',s[1010]['dog_name']=='Penny' and s[1010]['dog_have']==1 and
                  s[1010]['nobj']==s[300]['nobj'] and s[1010]['funds']==s[300]['funds']-150 and not s[1010]['popup'])
            check('Home now opens care',s[1155]['popup']==4 and s[1215]['action_sel']==2)
            check('Feed for $5',s[1275]['funds']==s[300]['funds']-155 and s[1275]['dog.6']==100)
            check('People shortcut and full dog guard',s[1520]['popup']==s[1650]['popup']==4 and s[1650]['funds']==s[300]['funds']-155)
            check('Saved paid adoption',s[2050]['mode']==5 and s[2050]['sav_have']>=0)
            verify_resume('paid-resume',sav,'Penny',[1,1,0],s[300]['funds']-155,100)
        else:
            s=replay(title,custom,[195,255,460,505,756,815,875,930,990,1040,1090,1150,1220,1350,1550,1900],sav)
            check('Create a Bore opens Create a Dog',s[255]['pet_is_cas'] and s[255]['pet_page']==2)
            check('Coat, ears and size independently edited',s[460]['look']==[5,1,2])
            check('Dog keyboard accepts Ash',s[505]['cas_kb']==2 and s[815]['pet_draft']=='Ash' and not s[815]['cas_kb'])
            check('Resident name untouched',s[195]['sname']==s[875]['sname']!=s[875]['dog_name'])
            check('Remove confirmation defaults to keep on B',s[990]['pet_page']==4 and s[1040]['pet_page']==2 and s[1090]['dog_have'])
            check('Done page retains dog and accepts family',s[1150]['cas_step']==5 and s[1220]['cas_pop']==3 and s[1350]['mode']==0)
            check('Starter dog is free in Live',s[1550]['mode']==1 and s[1550]['dog_have'] and 0 < s[1550]['funds'] < s[1350]['funds'])
            check('Saved custom dog',s[1900]['mode']==5 and s[1900]['sav_have']>=0)
            verify_resume('custom-resume',sav,'Ash',[5,1,2],s[1550]['funds'],80)
    result['passed']=all(c['passed'] for c in result['checks'])
    (folder/'results.json').write_text(json.dumps(result,indent=2))
    print('Pet Center',sum(c['passed'] for c in result['checks']),'/',len(result['checks']))
    return result['passed']

if __name__=='__main__':
    sys.exit(not run(Path(sys.argv[1]).resolve()))
