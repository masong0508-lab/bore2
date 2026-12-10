#!/usr/bin/env python3
"""Package audited playable files without modifying or rebuilding their bytes."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import shlex
import shutil
import zipfile


def sha(data):return hashlib.sha256(data).hexdigest()
def digest(path):return sha(path.read_bytes())
def require(ok,label):
    if not ok:raise ValueError(label)
def write(path,data):path.parent.mkdir(parents=True,exist_ok=True);path.write_text(json.dumps(data,indent=2)+'\n')


def main(args):
    spec=json.loads(args.inputs.read_text());commit=spec['source_commit'];prefix=commit[:7];date=spec['release_date']
    require(commit=='793b412f879082cecc29408dbf0e7f7c14a34ac6','Unexpected published source')
    require(spec['ci_complete_passed'] is True and spec['independent_source_review_passed'] is True,'Release gates are not complete')
    workflows=spec['ci_workflows']
    require(len(workflows)==7 and {w['id'] for w in workflows}=={48469613946,48469612093,48469612203,48469612048,48469611985,48469612000,48469612044}
            and all(w['head_sha']==commit and w['status']=='completed' and w['conclusion']=='success' for w in workflows),'Required published-source workflows are incomplete')
    require(set(spec['editions'])=={'normal','candidate'},'Both editions are required')
    args.output.mkdir(parents=True,exist_ok=True);reports=[]
    guide=args.guide.read_bytes()
    for edition,tracks in [('normal',126),('candidate',127)]:
        label='Standard 126-track edition' if edition=='normal' else 'Separate 127-track candidate'
        files=spec['editions'][edition];require(len(files)==6,'Expected DS ROM, full PS1 CHD and complete Dreamcast GDI+3tracks')
        entries={}
        for f in files:
            relative=f['package_path'];path=PurePosixPath(relative);local=Path(f['local_path']);data=local.read_bytes()
            require(not path.is_absolute() and '..' not in path.parts and str(path)==relative,'Invalid package path')
            require(relative not in entries and len(data)==f['bytes'] and sha(data)==f['sha256'],'Changed or duplicate audited playable file')
            require(f['source_commit']==commit and f['audited'] is True and f['music_tracks']==tracks,'Unreviewed input source or wrong soundtrack edition')
            entries[relative]=(data,f)
        ds=[p for p in entries if p.startswith('DS/') and p.endswith('.nds')]
        ps=[p for p in entries if p=='PS1/BORE2-full.chd']
        dc=[p for p in entries if p.startswith('Dreamcast/')]
        require(len(ds)==1 and len(ps)==1 and len(dc)==4 and 'Dreamcast/bore2_dc.gdi' in entries,'Unexpected playable set')
        lines=entries['Dreamcast/bore2_dc.gdi'][0].decode().splitlines();require(lines[0].strip()=='3','Dreamcast disc must have three tracks')
        referenced=[]
        for line in lines[1:]:
            if not line.strip():continue
            fields=shlex.split(line);require(len(fields)==6,'Malformed GDI track entry')
            referenced.append('Dreamcast/'+fields[4])
        require(len(referenced)==3 and set(referenced)==set(dc)-{'Dreamcast/bore2_dc.gdi'},'Dreamcast track names or files mismatch')
        manifest={'source_commit':commit,'edition':label,'music_tracks':tracks,'release_date':date,
                  'same_game_content':True,'ci_workflows':spec['ci_workflows'],
                  'files':[{k:v for k,v in f.items() if k not in ('local_path','audited')} for _,f in entries.values()]}
        readme=f'''BORE 2 — Everyday DS play and console stability — {date}\n{label}\nSource: {commit}\n\nPLAY\nDS / DSi: open {ds[0]} in your DS emulator or compatible loader. Checks cover normal DS mode.\nPS1: open PS1/BORE2-full.chd in a compatible PlayStation emulator. This full disc includes all packs.\nDreamcast: extract the complete Dreamcast folder, then open bore2_dc.gdi. Keep all three referenced tracks beside it with their original names.\n\nKEEP YOUR LIFE\nSave through the game's menu before replacing a build. Keep your DS .sav, PS1 memory card and Dreamcast VMU. If your emulator links saves to filenames, keep the previous basename or attach the existing save through its normal configuration. Choose Continue. Emulator save states differ from in-game saves.\n\nDS CONTROLS\nStart opens Menu. Home > Furnish opens readable five-row item lists. Up/Down selects; Left/Right changes pages; L/R changes categories. A chooses an item, then A or Place buys it at a valid location. B returns to the prior selection; Start returns to Live. R rotates during placement. Travel, Craft and Farm use the same row controls; L/R changes Farm tabs.\n\nTIME\nMenu > Game > Settings > Time: the default day lasts approximately 96 real minutes at 1x. Choose 6, 12, 24, 48, 96 or 192 minutes, set passive Needs speed separately, or select Real time. Pause in menus is on by default. Needs Off stops passive loss; actions and housemate care can still restore needs.\n\nCHANGES\nReadable furniture and service screens; exact prices and visible refusal reasons; consistent Contacts calls; physical water/air activities; reachable basic self-care for idle housemates; safer farm and interrupted social actions; mixed-input furniture crash fixed; PS1/Dreamcast cancellation precedes competing actions.\n\nPROOF\nThe source passed independent review, both local DS editions and all required published-source workflows. manifest.json binds each playable file to its source artifact, bytes and SHA-256. See DS_PLAY_GUIDE.md for the full controls/settings/save guide. Emulator checks do not certify physical-console frame rate, enhanced DSi mode or every save-flash type.\n\nNormal and candidate editions have the same gameplay content. The standard soundtrack has 126 tracks; the separate candidate has 127.\n\nRelease notes: https://github.com/masong0508-lab/bore2/blob/main/docs/DS_EVERYDAY_FLOW_2026-12-09.md\n'''
        extra={'README.txt':readme.encode(),'DS_PLAY_GUIDE.md':guide,'manifest.json':(json.dumps(manifest,indent=2)+'\n').encode()}
        name=f'BORE2-Console-Ports-{date}-{prefix}.zip' if edition=='normal' else f'BORE2-Console-Ports-127-Track-Candidate-{date}-{prefix}.zip'
        target=args.output/name;require(not target.exists(),'Refusing to replace an existing final package')
        with zipfile.ZipFile(target,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
            for relative,data in sorted({**{p:data for p,(data,_) in entries.items()},**extra}.items()):
                info=zipfile.ZipInfo(relative,(2026,12,9,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
                z.writestr(info,data,compress_type=zipfile.ZIP_DEFLATED,compresslevel=6)
        with zipfile.ZipFile(target) as z:
            require(set(z.namelist())==set(entries)|set(extra),'Package entry inventory changed')
            for relative,(data,_) in entries.items():require(z.read(relative)==data,'Package changed playable bytes')
        rom_name=f'BORE2-DS-{date}-{prefix}.nds' if edition=='normal' else f'BORE2-DS-127-Track-Candidate-{date}-{prefix}.nds'
        rom=args.output/rom_name;require(not rom.exists(),'Refusing to replace existing final ROM');shutil.copyfile(entries[ds[0]][1]['local_path'],rom)
        require(digest(rom)==entries[ds[0]][1]['sha256'],'Direct ROM copy changed bytes')
        report={'edition':edition,'tracks':tracks,'source_commit':commit,'package':{'file':name,'bytes':target.stat().st_size,'sha256':digest(target)},
                'rom':{'file':rom_name,'bytes':rom.stat().st_size,'sha256':digest(rom)},'manifest':manifest}
        reports.append(report);write(args.records/(edition+'-package.json'),report)
        print(edition,'verified',len(entries),'playable files',name,flush=True)
    write(args.records/'delivery-files.json',reports)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for field in ['inputs','output','records','guide']:p.add_argument('--'+field,type=Path,required=True)
    main(p.parse_args())
