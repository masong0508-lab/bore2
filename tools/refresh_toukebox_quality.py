#!/usr/bin/env python3
"""Refresh every existing song with a matching current GBA source score.

No full-song recordings or streaming entries. Every candidate is checked
against its uncompressed note stream and DS buffer bounds. Preserve the
prior version of any track that cannot fit the target formats; document
exactly which songs fell back. Contextual tracks retain their IDs and data.
"""
import argparse, ctypes as C, json, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from preserve_soundtrack import verify_console, verify_ds, DJ_IDS
from band_score_guard import verify_band_score
from sync_gba_toukebox import (bank_records, bank_write, ds_records, ds_write,
    song_block,check_ds,SAMPLE_LIMIT,SEQ_LIMIT,sha,name)

ROOT=Path(__file__).resolve().parents[1]
def run(args):
    r=subprocess.run(args,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    if r.returncode:raise RuntimeError(r.stdout[-2500:])
    return r.stdout

def main():
    ap=argparse.ArgumentParser();ap.add_argument("gba",type=Path);ap.add_argument("generated",type=Path)
    ap.add_argument("staged",type=Path);ap.add_argument("out",type=Path);a=ap.parse_args()
    sys.path.insert(0,str(a.gba.resolve()/"tools"))
    from toukebox_bank import Bank
    gba=Bank(a.gba)
    source={name(x["title"]):sid for sid,x in gba.catalog.items() if x["kind"]=="XM"}
    g,s,o=a.generated,a.staged,a.out
    console=bank_records((g/"SONGS.BIN").read_bytes());hand=ds_records((g/"dsmusic.bin").read_bytes())
    staged=bank_records((s/"SONGS.BIN").read_bytes());shand=ds_records((s/"dsmusic.bin").read_bytes())
    inc=(g/"songs.inc").read_text();si=(s/"songs.inc").read_text()
    pattern=r'^\s*\{\s*(\d+),\s*"([^"]+)",\s*"([^"]*)",.*\},\s*$'
    matches=list(re.finditer(pattern,inc,re.M));newrows=list(re.finditer(pattern,si,re.M))
    assert len(console)==len(hand)==len(matches)==126 and len(staged)==len(shand)==len(newrows)==55
    assert all(q[0] for q in console+staged)
    old_console=(g/"SONGS.BIN").read_bytes();old_ds=(g/"dsmusic.bin").read_bytes();old_inc=inc
    replacements={};audit=[]
    with tempfile.TemporaryDirectory() as td:
        d=Path(td);dll=d/"spu.so";exe=d/"seqcheck"
        run(["cc","-O2","-shared","-fPIC",str(ROOT/"tools/content_spu.c"),"-o",str(dll)])
        run(["cc","-O2","-shared","-fPIC",str(ROOT/"tools/dsmusic/adpcm.c"),"-o","/tmp/adpcm.so"])
        run(["cc","-O2","-I",str(ROOT/"src"),str(ROOT/"test/seqcheck.c"),"-o",str(exe)])
        lib=C.CDLL(str(dll));lib.content_spu_encode.argtypes=[C.c_void_p,C.c_int,C.c_void_p];lib.content_spu_encode.restype=C.c_int
        pcm_dir=d/"pcm";pcm_dir.mkdir()
        for i,m in enumerate(matches):
            title=m[2];item=dict(slot=i,title=title)
            if i>=52:
                item["status"]="unchanged contextual score";audit.append(item);continue
            if i in DJ_IDS:
                item["status"]="original retained for fixed DJ excerpt offsets and SPU slot budget";audit.append(item);continue
            sid=source.get(title)
            if not sid:
                item["status"]="no matching GBA tracker source; original retained";audit.append(item);continue
            try:
                x=gba.get(sid)
                r,meta=song_block(x,lib)
                overhead=meta["note_ons"]*8+meta["note_offs"]*3+16384
                budget=min(SAMPLE_LIMIT,max(64000,int((0x4a000-overhead)/.90)))
                pcm=[];dr,dm=song_block(x,lib,budget,pcm_export=pcm)
                packed=[]
                for rec in (r,dr):
                    raw=d/"raw.bin";pack=d/"packed.bin";raw.write_bytes(bank_write([rec]))
                    run([sys.executable,str(ROOT/"tools/pack_songs.py"),str(raw),str(pack)])
                    run([str(exe),str(raw),str(pack)])
                    packed.append(bank_records(pack.read_bytes())[0])
                assert 0<len(packed[0][0])<=SEQ_LIMIT and packed[0][2]<=SAMPLE_LIMIT
                dsinput=d/"dsinput.bin";dsinput.write_bytes(bank_write([packed[1]]))
                sub=d/"songs.inc";sub.write_text('static const SongRow songs[] = {\n    { %d, "%s", "%s", 1, 0, 0 },\n};\n'%(meta["seconds"],title,m[3]))
                np.savez(pcm_dir/"0.npz",**{str(j):p for j,p in enumerate(pcm)})
                dsout=d/"ds.bin"
                run([sys.executable,str(ROOT/"tools/dsmusic/mk_dsmusic.py"),str(dsinput),str(sub),str(dsout),str(pcm_dir)])
                ds=ds_records(dsout.read_bytes())[0];check_ds(ds,meta)
                # Superstar's fixed instrument-role map must still match the refreshed note score.
                verify_band_score(i,console[i][0],packed[0][0])
                console[i]=packed[0];hand[i]=ds
                replacements[i]=re.sub(r'(\{\s*)\d+',r'\g<1>'+str(meta["seconds"]),m[0],count=1)
                item.update(status="refreshed from original score and PCM",source=sid,console_quality=meta["quality"],ds_quality=dm["quality"],console_bytes=packed[0][2],ds_bytes=len(ds[0]),notes=meta["note_ons"],releases=meta["note_offs"])
            except (AssertionError,ValueError,KeyError,RuntimeError,IndexError,struct_error) as e:
                item.update(status="original retained after validation failure",reason=str(e)[:500])
            audit.append(item);print(json.dumps(item),flush=True)
    # Keep the complete Winner backing and 56 original vocal clips in the
    # staging area until native vocal scheduling can be tested. A public
    # soundtrack must not silently substitute a backing-only or stream mix.
    console.append(staged[53]);hand.append(shand[53])
    assert all(q[0] for q in console)
    pieces=[];last=0
    for i,m in enumerate(matches):
        pieces.extend([inc[last:m.start()],replacements.get(i,m[0])]);last=m.end()
    pieces.append(inc[last:]);inc="".join(pieces)
    before,after=inc.rsplit("};",1)
    before=re.sub(r"#define NSONGS 126\b","#define NSONGS 127",before)
    newinc=before+"    "+newrows[53][0].strip()+"\n};"+after
    o.mkdir(parents=True,exist_ok=True);(o/"ps1").mkdir(exist_ok=True);(o/"ds").mkdir(exist_ok=True)
    cb=bank_write(console);db=ds_write(hand)
    assert len(bank_records(cb))==len(ds_records(db))==127
    verify_console(old_console,old_inc,cb,newinc)
    verify_ds(old_ds,db)
    (o/"ps1"/"SONGS.BIN").write_bytes(cb);(o/"ps1"/"songs.inc").write_text(newinc)
    (o/"ds"/"dsmusic.bin").write_bytes(db)
    rep=dict(status="sequenced audio quality candidate; no streamed songs",tracks=127,
             refreshed=sum(x["status"].startswith("refreshed") for x in audit),legacy_slots=126,protected_calendar_slots=list(range(52,126)),protected_dj_slots=list(DJ_IDS),
             duck_cover_id=126,winner="native backing and original vocal assets staged; public playback pending",
             hidden_original="retained in staged source bank",audit=audit,
             console_sha256=sha(cb),ds_sha256=sha(db))
    assert rep["refreshed"]>0
    (o/"port-candidate.json").write_text(json.dumps(rep,indent=2)+"\n")
    print("Native quality refresh:",rep["refreshed"],"existing tracks rebuilt; 127 sequenced public/contextual slots",flush=True)
from struct import error as struct_error
if __name__=="__main__":main()
