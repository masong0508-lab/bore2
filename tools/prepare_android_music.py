#!/usr/bin/env python3
"""Package the full baseline or a validated recovery bank for the Android player."""
import argparse, hashlib, json, os, subprocess, sys
from pathlib import Path
from preserve_soundtrack import ds_records, verify_ds

ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser();p.add_argument('output',type=Path);p.add_argument('--candidate',type=Path);a=p.parse_args()
    out=a.output.resolve();baseline=out.parent/'music-baseline'
    subprocess.run([sys.executable,str(ROOT/'tools/neighborhood_music.py'),'handheld',str(ROOT/'assets'),str(baseline)],check=True,stdout=subprocess.DEVNULL)
    original=(baseline/'dsmusic.bin').read_bytes();ds_records(original,127)
    selected=original;count=127
    candidate=a.candidate or (Path(os.environ['BORE_TOUKEBOX_DS']) if os.environ.get('BORE_TOUKEBOX_DS') else None)
    if candidate:
        selected=(candidate/'dsmusic.bin').read_bytes();verify_ds(original,selected);count=128
    out.mkdir(parents=True,exist_ok=True)
    target=out/'dsmusic.bin'
    if not target.exists() or target.read_bytes()!=selected:
        temporary=out/'dsmusic.bin.tmp';temporary.write_bytes(selected);temporary.replace(target)
    manifest={'count':count,'archive_count':74,'sha256':hashlib.sha256(selected).hexdigest(),'format':'BDM2','source':'validated recovery' if candidate else 'full baseline'}
    (out/'soundtrack.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print('Android soundtrack:',json.dumps(manifest))

if __name__=='__main__':main()
