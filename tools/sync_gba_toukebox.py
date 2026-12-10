#!/usr/bin/env python3
"""Import the missing current BORE 1 Toukebox sequences, not new arrangements.

Run after preparing the GBA game's Winner and Duck & Cover compiled banks.
Existing sequel tracks remain byte-identical and retain their original IDs.
Writes staged assets, never rewrites the checked-in assets automatically.
"""
import argparse, ctypes as C, hashlib, json, re, struct, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from scipy import signal

ROOT=Path(__file__).resolve().parents[1]
IDS=("winner_koala","duck_cover_remix","duck_cover_dnb")
SECTOR=2048
SAMPLE_LIMIT=286720
SEQ_LIMIT=36864
from native_sample_quality import RATE_STEPS,choose_rates
def pad(b,n):return bytes(b)+bytes((-len(b))%n)
def sha(b):return hashlib.sha256(b).hexdigest()
def u32(b,p):return struct.unpack_from("<I",b,p)[0]
def pack(fmt,*a):return struct.pack("<"+fmt,*a)
def name(s):
    import unicodedata
    return ''.join(c for c in unicodedata.normalize("NFKD",s.upper()) if 32<=ord(c)<127 and c not in '"\\')
def bank_records(data):
    assert u32(data,0)==0x474e5342
    n=u32(data,4);assert n<=128 and len(data)%SECTOR==0
    result=[]
    for i in range(n):
        sec,ns,nm,sz=struct.unpack_from("<4I",data,8+i*16)
        a=sec*SECTOR;b=a+ns*SECTOR;c=b+nm*SECTOR
        assert 0<a<=b<=c<=len(data) and sz<=nm*SECTOR
        result.append((data[a:b],data[b:c],sz))
    return result
def bank_write(records):
    assert len(records)<=128
    h=bytearray(pad(bytes(8+16*len(records)),SECTOR));struct.pack_into("<2I",h,0,0x474e5342,len(records));out=bytearray()
    for i,(seq,smp,n) in enumerate(records):
        seq,smp=pad(seq,SECTOR),pad(smp,SECTOR)
        struct.pack_into("<4I",h,8+i*16,(len(h)+len(out))//SECTOR,len(seq)//SECTOR,len(smp)//SECTOR,n)
        out+=seq+smp
    return bytes(h+out)
def enc(lib,pcm):
    q=np.ascontiguousarray(np.clip(np.rint(pcm*32768),-32768,32767),dtype=np.int16)
    out=(C.c_uint8*(len(q)+64))()
    n=lib.content_spu_encode(q.ctypes.data,len(q),out)
    assert 0<n<=len(out) and n%16==0 and out[n-15]&1
    return bytes(out[:n])
def song_block(x,lib,sample_limit=SAMPLE_LIMIT,pcm_export=None):
    orig=[np.frombuffer(b,np.int8).astype(float)/128 for b in x["samples"]]
    n=len(orig);rs,quality=choose_rates(orig,x["grid"],sample_limit)
    native_pcm=[signal.resample_poly(v,*RATE_STEPS[rs[i]]) if len(v) and rs[i] else v for i,v in enumerate(orig)]
    patches=[enc(lib,v) if len(v) else b'' for v in native_pcm]
    assert sum(map(len,patches))==quality["selected_bytes"]<=sample_limit
    if pcm_export is not None:
        pcm_export.extend(np.ascontiguousarray(np.clip(np.rint(v*32768),-32768,32767),dtype=np.int16) for v in native_pcm)
    smp=bytearray();offsets=[]
    for p in patches:
        offsets.append(len(smp) if p else 0xffffffff);smp+=p
    fx={(x["fx"][i],x["fx"][i+1]):x["fx"][i+2]-(256 if x["fx"][i+2]>127 else 0) for i in range(0,len(x["fx"])-2,3)}
    xt=[round(2**(j/12)*2**30) for j in range(12)]
    pitches=[];maxerr=0
    for i,A in enumerate(x["anc"]):
        a,b=RATE_STEPS[rs[i]]
        for nt in range(96):
            sh=46-nt//12
            step=((A*xt[nt%12]+(1<<(sh-1)))>>sh)+fx.get((i,nt),0)
            p=step*18157/705600*a/b
            pitches.append(max(1,min(16383,round(p))) if patches[i] else 0)
    # Preserve the encoded GBA events byte-for-byte except the target's
    # explicit note-release marker (GBA 96, BORE 2 sequencer 127).
    ev=bytearray(x["ev"]);ons=offs=0
    for pi,nrows in enumerate(x["rows"]):
        at=x["off"][pi];row=0
        while row<nrows:
            h=ev[at];at+=1
            if h&128:row+=h&127;continue
            row+=1
            for _ in range(h):
                w=int.from_bytes(ev[at:at+3],"little");nt=(w>>8)&127
                if nt==96:
                    w=(w&~(127<<8))|(127<<8);ev[at:at+3]=w.to_bytes(3,"little");offs+=1
                else:
                    assert nt<96
                    v=x["vt"][(w&255)|((w>>22)<<8)];i=(v>>4)&31
                    assert offsets[i]!=0xffffffff
                    A=x["anc"][i];sh=46-nt//12;step=((A*xt[nt%12]+(1<<(sh-1)))>>sh)+fx.get((i,nt),0)
                    a,b=RATE_STEPS[rs[i]];target=step*18157/705600*a/b
                    actual=pitches[i*96+nt]
                    assert target>0 and target<=16383.5, (x["meta"]["title"],i,nt,target)
                    maxerr=max(maxerr,abs(actual-target)/target)
                    ons+=1
                at+=3
        assert row==nrows
    # Consolidate the densely sequenced Winner's adjacent orders. Its 206
    # 64-row patterns waste space in the packed tables; keep the intro/loop
    # split exactly, and preserve every source event including releases.
    order=x["order"];rows=x["rows"];po=x["off"];loop=x["loop"]
    if x["meta"]["id"]=="winner_koala":
        grid=x["grid"]
        split=sum(rows[i] for i in order[:loop])
        rows=[];po=[];order=[];ev=bytearray()
        voices={v:i for i,v in enumerate(x["vt"])}
        def append_part(part):
            for begin in range(0,len(part),1024):
                block=part[begin:begin+1024]
                order.append(len(rows));rows.append(len(block));po.append(len(ev))
                run=0
                for events in block:
                    if not events:
                        run+=1
                        if run==127:ev.append(255);run=0
                        continue
                    if run:ev.append(128|run);run=0
                    ev.append(len(events))
                    for ch,ins,bus,nt,vol in events:
                        v=voices[ch|(ins<<4)|(bus<<9)]
                        w=(v&255)|((127 if nt==96 else nt)<<8)|(vol<<15)|((v>>8)<<22)
                        ev.extend(w.to_bytes(3,"little"))
                if run:ev.append(128|run)
        append_part(grid[:split]);loop=len(order);append_part(grid[split:])
        assert sum(rows)==len(grid) and sum(rows[:loop])==split
        decoded=[]
        for nrows,p in zip(rows,po):
            end=len(decoded)+nrows
            while len(decoded)<end:
                h=ev[p];p+=1
                if h&128:decoded.extend([] for _ in range(h&127));continue
                row=[]
                for _ in range(h):
                    w=int.from_bytes(ev[p:p+3],"little");p+=3
                    v=x["vt"][(w&255)|((w>>22)<<8)];nt=(w>>8)&127
                    row.append((v&15,(v>>4)&31,(v>>9)&7,96 if nt==127 else nt,(w>>15)&127))
                decoded.append(row)
            assert len(decoded)==end
        assert decoded==grid
    b=bytearray(80);o={}
    def put(k,v):
        b.extend(bytes((-len(b))%4));o[k]=len(b);b.extend(v)
    put("order",bytes(order));put("rows",pack(str(len(rows))+"H",*rows))
    put("patoff",pack(str(len(po))+"I",*po));put("vt",pack(str(len(x["vt"]))+"H",*x["vt"]))
    put("pitch",pack(str(len(pitches))+"H",*pitches));put("smpoff",pack(str(n)+"I",*offsets))
    put("bus",bytes(x["bl"]+x["br"]));put("ev",ev)
    sec=len(x["grid"])*(x["rowN"]+x["rfr"]/256)/18157
    struct.pack_into("<20I",b,0,0x31515342,len(order),loop,x["rowN"],x["rfr"],len(rows),n,len(x["vt"]),len(ev),len(smp),round(sec),*[o[k] for k in ("order","rows","patoff","vt","pitch","smpoff","bus","ev")],0)
    source_ons=sum(nt<96 for row in x["grid"] for _,_,_,nt,_ in row)
    source_offs=sum(nt==96 for row in x["grid"] for _,_,_,nt,_ in row)
    # Source patterns may be repeated: compare exact flattened playback in
    # the C seqcheck tool after packing, not just unique-pattern counts.
    meta=dict(x["meta"],seconds=round(sec),duration_seconds=sec,note_ons=source_ons,note_offs=source_offs,unique_pattern_ons=ons,unique_pattern_offs=offs,source_event_sha256=sha(x["ev"]),spu_bytes=len(smp),sample_rate_ratios=[a/b for a,b in (RATE_STEPS[i] for i in rs)],max_relative_pitch_rounding_error=maxerr,quality=quality)
    assert source_ons>0 and maxerr<.025
    return (bytes(b),bytes(smp),len(smp)),meta

def ds_records(data):
    mg,n,entry,off=struct.unpack_from("<4sIII",data)
    assert mg==b"BDM2" and entry==96 and off==16
    result=[]
    for i in range(n):
        e=bytearray(data[16+i*96:16+(i+1)*96]);p,nbytes=struct.unpack_from("<II",e)
        if e[31]:
            from winner_v9 import DS_PAGE, PAGES
            assert e[31]==PAGES
            nbytes+=(PAGES-2)*DS_PAGE
        assert p%512==0 and p+nbytes<=len(data)
        result.append((bytes(data[p:p+nbytes]),e))
    return result
def ds_write(records):
    h=bytearray(pad(pack("4sIII",b"BDM2",len(records),96,16)+bytes(96*len(records)),512));out=bytearray()
    for i,(data,entry) in enumerate(records):
        struct.pack_into("<I",entry,0,len(h)+len(out));h[16+i*96:16+(i+1)*96]=entry;out+=pad(data,512)
    return bytes(h+out)
def check_ds(record,meta):
    data,e=record
    pos,n,table,samples,smpbytes,loop,seqbytes,ninst,fx,flags,loop_tick,end=struct.unpack_from("<IIIIIIIHBBII",e)
    assert len(data)<=0x4a000 and 0<seqbytes<=table<=samples<=len(data) and samples+smpbytes==len(data)
    seq=data[:seqbytes];p=0;t=0;notes=0;ends=0;markers=0
    while p<len(seq):
        d=seq[p];p+=1
        if d==255:t+=254;continue
        t+=d;op=seq[p];p+=1
        if op==0xff:ends+=1;break
        if op==0xfe:markers+=1;continue
        if op&0x80:assert (op&15)<10;continue
        slot,ins,hz,v,pan=struct.unpack_from("<BBHBB",seq,p-1);p+=5
        assert (slot&15)<10 and ins<ninst and 256<=hz<=65000 and 0<v<=127 and pan<=127
        soff,slen=struct.unpack_from("<II",data,table+ins*8)
        assert slen>=4 and slen%4==0 and soff+slen<=smpbytes
        notes+=1
    assert ends==markers==1 and p==len(seq) and t==end
    assert notes==meta["note_ons"],(meta["title"],notes,meta["note_ons"])
    assert abs(t/(33513982/64/512)-meta["duration_seconds"])<.003
    return dict(ds_bytes=len(data),ds_note_ons=notes,ds_duration_ticks=t)

def main():
    ap=argparse.ArgumentParser();ap.add_argument("gba",type=Path);ap.add_argument("out",type=Path);a=ap.parse_args()
    sys.path.insert(0,str(a.gba.resolve()/"tools"))
    from toukebox_bank import Bank
    g=Bank(a.gba);base=ROOT/"assets";a.out.mkdir(parents=True,exist_ok=True)
    existing=bank_records((base/"SONGS.BIN").read_bytes());old_ds=ds_records((base/"dsmusic.bin").read_bytes())
    inc=(base/"songs.inc").read_text();assert len(existing)==len(old_ds)==52
    oldnames=set(re.findall(r'\{\s*\d+,\s*"([^"]+)"',inc))
    records=[];handheld=[];report=[];direct_pcm=[]
    with tempfile.TemporaryDirectory() as d:
        d=Path(d);dll=d/"spu.so"
        subprocess.run(["cc","-O2","-shared","-fPIC",str(ROOT/"tools/content_spu.c"),"-o",str(dll)],check=True)
        lib=C.CDLL(str(dll));lib.content_spu_encode.argtypes=[C.c_void_p,C.c_int,C.c_void_p];lib.content_spu_encode.restype=C.c_int
        for sid in IDS:
            x=g.get(sid);assert name(x["meta"]["title"]) not in oldnames
            r,m=song_block(x,lib);records.append(r);report.append(m)
            # DS uses a single 296 KiB song buffer including the event list.
            # Retain the higher console rates independently; account for
            # the flattened event list before choosing the handheld budget.
            overhead=m["note_ons"]*8+m["note_offs"]*3+16384
            ds_budget=min(SAMPLE_LIMIT,max(64000,int((0x4a000-overhead)/0.90)))
            pcm=[];dr,dm=song_block(x,lib,ds_budget,pcm_export=pcm)
            handheld.append(dr);direct_pcm.append(pcm);m["ds_sample_rate_ratios"]=dm["sample_rate_ratios"];m["ds_quality"]=dm["quality"]
        raw=d/"raw.bin";packed=d/"packed.bin";raw.write_bytes(bank_write(records))
        subprocess.run([sys.executable,str(ROOT/"tools/pack_songs.py"),str(raw),str(packed)],check=True)
        exe=d/"seqcheck";subprocess.run(["cc","-O2","-I",str(ROOT/"src"),str(ROOT/"test/seqcheck.c"),"-o",str(exe)],check=True)
        subprocess.run([str(exe),str(raw),str(packed)],check=True)
        converted=bank_records(packed.read_bytes())
        assert all(0<len(s)<=SEQ_LIMIT and n<=SAMPLE_LIMIT for s,_,n in converted),[(len(s),n) for s,_,n in converted]
        addrows="".join('    { %d, "%s", "%s", 1, 0, 0 },\n'%(m["seconds"],name(m["title"]),name(m["artist"])) for m in report)
        subinc=d/"songs.inc";subinc.write_text("static const SongRow songs[] = {\n"+addrows+"};\n")
        subprocess.run(["cc","-O2","-shared","-fPIC",str(ROOT/"tools/dsmusic/adpcm.c"),"-o","/tmp/adpcm.so"],check=True)
        dsraw=d/"dsraw.bin";dspacked=d/"dspacked.bin"
        dsraw.write_bytes(bank_write(handheld))
        subprocess.run([sys.executable,str(ROOT/"tools/pack_songs.py"),str(dsraw),str(dspacked)],check=True)
        subprocess.run([str(exe),str(dsraw),str(dspacked)],check=True)
        ds=d/"ds.bin"; pcm_dir=d/"pcm";pcm_dir.mkdir()
        for si,pcms in enumerate(direct_pcm):
            np.savez(pcm_dir/f"{si}.npz",**{str(i):p for i,p in enumerate(pcms)})
        subprocess.run([sys.executable,str(ROOT/"tools/dsmusic/mk_dsmusic.py"),str(dspacked),str(subinc),str(ds),str(pcm_dir)],check=True)
        new_ds=ds_records(ds.read_bytes())
        for i,m in enumerate(report):
            m.update(check_ds(new_ds[i],m),console_sequence_bytes=len(converted[i][0]),id_in_bore2=52+i)
        full=bank_write(existing+converted);dfull=ds_write(old_ds+new_ds)
        assert bank_records(full)[:52]==existing
        assert [x[0] for x in ds_records(dfull)[:52]]==[x[0] for x in old_ds]
        before,after=inc.rsplit("};",1)
        newinc=re.sub(r"#define NSONGS 52\b","#define NSONGS 55",before)+addrows+"};"+after
        (a.out/"SONGS.BIN").write_bytes(full);(a.out/"songs.inc").write_text(newinc);(a.out/"dsmusic.bin").write_bytes(dfull)
    # The GBA Winner has a separate 56-phrase vocal overlay beyond its XM
    # bank. Preserve it and its exact cue timing; it is NOT yet mixed into
    # these native sequences, and the staged bank is not a final vocal mix.
    vsrc=a.gba/"tools/corporations/digital/vocals.adp"
    vcues=a.gba/"source/winner_vocals.h"
    assert vsrc.is_file() and vcues.is_file()
    (a.out/"winner-original-vocals.adp").write_bytes(vsrc.read_bytes())
    (a.out/"winner-vocal-cues.h").write_bytes(vcues.read_bytes())
    assert "#define WINNER_VOCAL_CUES 56" in vcues.read_text()
    report[0]["vocal_overlay"]={"phrases":56,"source_sha256":sha(vsrc.read_bytes()),"status":"archived; target mixer integration required"}
    # Existing full GBA hidden stream is archived unchanged, not mislabeled
    # as a playable DS/SPU sequence. Do not remove the source from either game.
    archived=g.catalog.get("corporations")
    if archived:
        p=a.gba/archived["path"]
        if p.is_file():
            b=p.read_bytes();(a.out/"corporations-original.gba.adp").write_bytes(b)
            archived=dict(archived,bytes=len(b),sha256=sha(b),status="archived; native streaming conversion pending")
    titles={name(s["title"]) for s in g.catalog.values() if not s["hidden"] and not s["locked"]}
    have=oldnames|{name(m["title"]) for m in report};missing=sorted(titles-have)
    assert not missing,missing
    (a.out/"toukebox_manifest.json").write_text(json.dumps(dict(source_commit=subprocess.check_output(["git","-C",str(a.gba),"rev-parse","HEAD"],text=True).strip(),tracks=report,original_tracks=52,new_tracks=55,missing_visible_titles=missing,archived_original=archived,console_sha256=sha(full),ds_sha256=sha(dfull)),indent=2))
    print("BORE 2 candidate: 55 base tracks; existing 52 preserved; missing visible GBA titles:",missing)
if __name__=="__main__":main()
