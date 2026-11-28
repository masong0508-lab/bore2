#!/usr/bin/env python3
"""Compose audio-only port candidates without moving any existing song IDs.

Base assets still hold 52 tracks. The normal content generator first adds
20 neighborhood/venue songs, retaining their established slots 52..71.
This tool then appends complete Winner and Duck & Cover to the PS1
candidate; DS receives only Duck & Cover until Winner's vocals can play.
The debug-only original Duck & Cover remains in the separate staged bank.
No checked-in binary or default release is overwritten.
"""
import argparse, hashlib, json, re
from pathlib import Path
from sync_gba_toukebox import bank_records,bank_write,ds_records,ds_write

def sha(x): return hashlib.sha256(x).hexdigest()

def main():
    p=argparse.ArgumentParser()
    p.add_argument("generated",type=Path)
    p.add_argument("staged",type=Path)
    p.add_argument("out",type=Path)
    a=p.parse_args()
    g,s,o=a.generated,a.staged,a.out
    console=bank_records((g/"SONGS.BIN").read_bytes())
    staged=bank_records((s/"SONGS.BIN").read_bytes())
    assert len(console)==72 and len(staged)==55 and console[:52]==staged[:52]
    hand=ds_records((g/"dsmusic.bin").read_bytes())
    shand=ds_records((s/"dsmusic.bin").read_bytes())
    assert len(hand)==72 and len(shand)==55
    assert [x[0] for x in hand[:52]]==[x[0] for x in shand[:52]]
    ref=s/"winner-reference"
    report=json.loads((ref/"reference-report.json").read_text())
    stream=(ref/"winner-full-mix.spu-stream").read_bytes()
    assert sha(stream)==report["stream_sha256"] and len(stream)==8192*report["stream_chunks"]
    assert len(report["vocal_phrases"])==56
    assert report["source_sample_rate"]==18157 and min(report["stream_roundtrip_snr_db"])>18
    # PS1 stream index stores its number of chunks in the fourth field.
    full=bank_write(console+[(b"",stream,report["stream_chunks"]),staged[53]])
    assert bank_records(full)[:72]==console
    inc=(g/"songs.inc").read_text()
    si=(s/"songs.inc").read_text()
    rows=re.findall(r'^\s*\{\s*\d+,\s*"[^"]+",.*\},\s*$',si,re.M)
    assert len(rows)==55 and "DUCK & COVER" in rows[53] and "(ORIGINAL)" in rows[54]
    winner=rows[52].strip()
    assert "WINNER" in winner and winner.endswith("1, 0, 0 },")
    winner=winner[:-len("1, 0, 0 },")]+"0, 1, 18157 },"
    before,after=inc.rsplit("};",1)
    assert re.search(r"#define NSONGS 72\b",before)
    newinc=re.sub(r"#define NSONGS 72\b","#define NSONGS 74",before)
    newinc+="    "+winner+"\n    "+rows[53].strip()+"\n};"+after
    pc=o/"ps1";pc.mkdir(parents=True,exist_ok=True)
    (pc/"SONGS.BIN").write_bytes(full);(pc/"songs.inc").write_text(newinc)
    # Do not present a backing-only song as the completed Winner on DS.
    ds=ds_write(hand+[shand[53]])
    assert [x[0] for x in ds_records(ds)[:72]]==[x[0] for x in hand]
    nd=o/"ds";nd.mkdir(parents=True,exist_ok=True)
    (nd/"dsmusic.bin").write_bytes(ds)
    manifest=dict(status="staged audio assets; ROM playback not yet verified",
      preserved_existing_ids=list(range(72)),ps1=dict(winner_id=72,duck_cover_id=73,tracks=74,sha256=sha(full)),
      ds=dict(duck_cover_id=72,tracks=73,sha256=sha(ds),winner="pending complete vocal playback"),
      hidden_original="preserved in staged 55-track source bank; not exposed in normal candidate")
    (o/"port-candidate.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print(json.dumps(manifest,indent=2))
if __name__=="__main__":main()
