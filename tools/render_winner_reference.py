#!/usr/bin/env python3
"""Render BORE 1's actual Winner score and original singer to a PS1 stream.
The reference and PS1 stream follow the source row clock, pitch anchors, pan, releases,
two vocal slots and room/limiter. It is a host reference, not a hardware
capture; the native PS1 stream still needs emulator playback verification.
The sequenced DS candidate is deliberately unchanged pending vocal playback.
"""
import argparse, ctypes as C, hashlib, json, re, struct, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
import soundfile as sf

ROOT = Path(__file__).resolve().parents[1]
RATE = 18157
STEP = (7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767)
INDEX = (-1,-1,-1,-1,2,4,6,8)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def ima_decode(data, count):
    """Same low-nibble-first IMA decoder and zero starting state as GBA."""
    assert 0 < count <= len(data)*2
    out = np.empty(count, dtype=np.int16)
    pred = idx = 0
    for i in range(count):
        v = (data[i//2] >> (4*(i&1))) & 15
        step = STEP[idx]
        diff = (step>>3) + ((step>>2) if v&1 else 0) + ((step>>1) if v&2 else 0) + (step if v&4 else 0)
        pred = max(-32768,min(32767,pred + (-diff if v&8 else diff)))
        idx = max(0,min(88,idx + INDEX[v&7]))
        out[i] = pred
    return out

def clock(x):
    return np.arange(len(x["grid"])+1,dtype=np.int64)*(256*x["rowN"]+x["rfr"])//256

def render_tracker(x, times):
    """Render every original note and explicit key-off at its source row."""
    total=int(times[-1]); mix=np.zeros((total,2),dtype=np.int32)
    waves=[np.r_[np.frombuffer(b,np.int8).astype(np.int32),0] for b in x["samples"]]
    tuning={tuple(x["fx"][i:i+2]):x["fx"][i+2]-(256 if x["fx"][i+2]>127 else 0) for i in range(0,len(x["fx"])-2,3)}
    xt=[round(2**(j/12)*2**30) for j in range(12)]
    chans=[[] for _ in range(16)]
    for row,events in enumerate(x["grid"]):
        for ch,ins,bus,n,v in events:
            chans[ch].append((int(times[row]),ins,bus,n,v))
    count=release=0
    for channel in chans:
        for j,(at,ins,bus,n,v) in enumerate(channel):
            if n==96:
                release+=1
                continue
            assert n<96 and len(waves[ins])>1
            count+=1
            q=n//12; shift=46-q
            step=((x["anc"][ins]*xt[n%12]+(1<<(shift-1)))>>shift)+tuning.get((ins,n),0)
            assert step>0
            wave=waves[ins]
            end=channel[j+1][0] if j+1<len(channel) else total
            size=min(end-at,((len(wave)-1)*65536+step-1)//step)
            if size<=0: continue
            p=np.arange(size,dtype=np.int64)*step
            i=p>>16; f=(p>>8)&255
            values=wave[i]*256+(wave[i+1]-wave[i])*f
            gains=np.array((v*x["bl"][bus],v*x["br"][bus]),dtype=np.int64)
            seg=(values[:,None]*gains[None,:])>>21
            mix[at:at+size]+=seg.astype(np.int32)
            # Match the short declick envelope, without extending note gates.
            tail=min(256,total-at-size)
            if tail:
                mix[at+size:at+size+tail]+=np.rint(seg[-1]*((31/32)**np.arange(tail))[:,None]).astype(np.int32)
            # New note fades the initial discontinuity over the same ~2ms.
            fade=min(256,size)
            mix[at:at+fade]-=np.rint(seg[0]*((31/32)**np.arange(fade))[:,None]).astype(np.int32)
    assert count==8813 and release==4623,(count,release)
    return mix

def render_vocals(gba,times):
    source=(gba/"tools/corporations/digital/vocals.adp").read_bytes()
    header=(gba/"source/winner_vocals.h").read_text()
    cues=[tuple(map(int,m)) for m in re.findall(r"\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}",header)]
    clips=json.loads((gba/"tools/corporations/digital.json").read_text())["stems"]["vocals"]["clips"]
    assert len(cues)==len(clips)==56 and cues[0][0]==54 and cues[-1][0]==10585
    assert all(cues[i][0]<cues[i+1][0] for i in range(55))
    stem=np.zeros(int(times[-1]),dtype=np.int32); report=[]
    for i,(row,gain,off) in enumerate(cues):
        assert clips[i]["offset"]==off and 0<=row<len(times)-1
        count=struct.unpack_from("<I",source,off)[0]
        assert count==clips[i]["samples"] and off+4+(count+1)//2<=len(source)
        pcm=ima_decode(source[off+4:off+4+(count+1)//2],count)
        start=int(times[row]); stop=int(times[cues[i+2][0]]) if i+2<len(cues) else len(stem)
        # GBA alternates two vocal slots; retriggering a slot ends its old clip.
        n=min(count,stop-start,len(stem)-start)
        assert n>0 and np.max(np.abs(pcm[:n].astype(np.int32)))>0
        scaled=((pcm[:n].astype(np.int32)>>8)*gain)>>6
        stem[start:start+n]+=scaled
        report.append(dict(phrase=i,row=row,start_sample=start,start_seconds=start/RATE,gain=gain,source_samples=count,played_samples=n,pcm_sha256=sha(pcm.tobytes()),peak=int(np.abs(scaled).max())))
    assert len(report)==56 and all(c["peak"]>0 for c in report)
    return stem,report,sha(source)

# GBA's room bus is recursive, so run that exact integer filter in a small
# portable helper rather than a slow Python per-sample loop.
ROOM_C = """
#include <stdint.h>
static int clip(int x) {
    if(x>96){int d=x-96;if(d>1023)d=1023;return 96+d*31/(d+31);}
    if(x<-96){int d=-96-x;if(d>1023)d=1023;return -96-d*32/(d+32);}
    return x;
}
void winner_room(const int32_t *in,int n,int16_t *out) {
    int8_t room[4096]={0};unsigned p=0;int low=0;
    for(int i=0;i<n;i++){
        int l=in[2*i],r=in[2*i+1],d=(l+r)>>3;
        low+=(d-low)>>4;
        int a=room[(p-1567u)&4095],b=room[(p-3181u)&4095];
        int feed=((d-low)*3+a+b)>>3;
        if(feed>127)feed=127;if(feed<-128)feed=-128;
        room[p]=(int8_t)feed;p=(p+1)&4095;
        out[2*i]=clip((l>>2)+((a*21+b*9)>>7))*256;
        out[2*i+1]=clip((r>>2)+((b*21+a*9)>>7))*256;
    }
}
"""

def make_stream(lib, pcm):
    """Encode the full mix using the existing 4 KiB L/R SPU stream format."""
    frames_per_chunk=4096//16*28
    chunks=(len(pcm)+frames_per_chunk-1)//frames_per_chunk
    padded=np.zeros((chunks*frames_per_chunk,2),dtype=np.int16)
    padded[:len(pcm)]=pcm
    channels=[];snr=[]
    for ch in range(2):
        q=np.ascontiguousarray(padded[:,ch])
        buf=(C.c_uint8*(chunks*4096))()
        n=lib.content_spu_encode(q.ctypes.data,len(q),buf)
        assert n==chunks*4096
        # Independent native-format decode checks every frame, including
        # the final partial chunk. Clear no flags until after this check.
        dec=np.empty(len(q),dtype=np.int16)
        assert lib.spu_decode(buf,n,dec.ctypes.data)==len(q)
        ref=q[:len(pcm)].astype(np.float64)
        err=ref-dec[:len(pcm)]
        db=10*np.log10(np.sum(ref*ref)/max(1,np.sum(err*err)))
        assert db>18,(ch,db)
        snr.append(float(db))
        b=bytearray(buf)
        for off in range(0,len(b),16): b[off+1]=0
        for k in range(chunks):b[(k+1)*4096-15]=3
        channels.append(b)
    stream=b"".join(bytes(c[k*4096:(k+1)*4096]) for k in range(chunks) for c in channels)
    assert len(stream)==8192*chunks
    assert 0<=chunks*frames_per_chunk-len(pcm)<frames_per_chunk
    return stream,chunks,snr

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("gba",type=Path);ap.add_argument("staged",type=Path)
    a=ap.parse_args();a.gba=a.gba.resolve();a.staged=a.staged.resolve()
    sys.path.insert(0,str(a.gba/"tools"))
    from toukebox_bank import Bank
    x=Bank(a.gba).get("winner_koala"); times=clock(x)
    assert 387<len(x["grid"])*(x["rowN"]+x["rfr"]/256)/RATE<389
    music=render_tracker(x,times);vocals,cues,vsha=render_vocals(a.gba,times)
    mix=music+vocals[:,None]
    with tempfile.TemporaryDirectory() as td:
        td=Path(td);src=td/"room.c";src.write_text(ROOM_C)
        dll=td/"mix.so";subprocess.run(["cc","-O2","-shared","-fPIC",str(src),str(ROOT/"tools/content_spu.c"),str(ROOT/"tools/dsmusic/adpcm.c"),"-o",str(dll)],check=True)
        lib=C.CDLL(str(dll))
        lib.winner_room.argtypes=[C.c_void_p,C.c_int,C.c_void_p]
        lib.content_spu_encode.argtypes=[C.c_void_p,C.c_int,C.c_void_p];lib.content_spu_encode.restype=C.c_int
        lib.spu_decode.argtypes=[C.c_void_p,C.c_int,C.c_void_p];lib.spu_decode.restype=C.c_int
        pcm=np.empty_like(mix,dtype=np.int16)
        lib.winner_room(np.ascontiguousarray(mix).ctypes.data,len(mix),pcm.ctypes.data)
        assert np.max(np.abs(pcm.astype(np.int32)))<32768
        assert np.mean(np.abs(pcm[:,0].astype(np.int32)-pcm[:,1])>0)>.1
        # Preserve a full-length listening reference and a separate original
        # vocal stem. The DS runtime is not changed by this reference.
        out=a.staged/"winner-reference";out.mkdir(exist_ok=True)
        sf.write(out/"winner-full-mix.flac",pcm,RATE,subtype="PCM_16")
        # Stem remains in the source mixer gain domain; match its >>2 output.
        sf.write(out/"winner-original-vocal-stem.flac",np.clip(vocals*64,-32768,32767).astype(np.int16),RATE,subtype="PCM_16")
        assert sf.info(out/"winner-full-mix.flac").frames==len(pcm)
        stream,chunks,snr=make_stream(lib,pcm)
        (out/"winner-full-mix.spu-stream").write_bytes(stream)
        report=dict(stream_chunks=chunks,stream_bytes=len(stream),stream_sha256=sha(stream),stream_roundtrip_snr_db=snr,status="source-clock host listening reference, not a hardware capture",
                    source_sample_rate=RATE,frames=len(pcm),seconds=len(pcm)/RATE,
                    source_note_ons=8813,source_note_releases=4623,source_vocal_sha256=vsha,
                    vocal_phrases=cues,stereo_difference_rms=float(np.sqrt(np.mean((pcm[:,0].astype(np.float64)-pcm[:,1])**2))),
                    peak=int(np.abs(pcm.astype(np.int32)).max()),
                    full_mix_pcm_sha256=sha(pcm.tobytes()))
        (out/"reference-report.json").write_text(json.dumps(report,indent=2)+"\n")
        print("Winner full-mix reference: %d source vocal cues, %.3f seconds, peak %d; no pitch/time change to vocals"%(len(cues),report["seconds"],report["peak"]),flush=True)
if __name__=="__main__":main()
