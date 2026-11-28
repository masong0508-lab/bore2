#!/usr/bin/env python3
"""Verify the actual packaged bank, not merely the source build directory."""
import argparse, hashlib, struct
from pathlib import Path
from packs import iso_files

def require(ok,why):
    if not ok:raise ValueError(why)

def verify_ps1(bank,raw,chd):
    require(len(raw)%2352==0,'raw CD sector alignment')
    loc,size=iso_files(raw)['SONGS.BIN']
    require(size==len(bank),'disc SONGS.BIN size mismatch')
    actual=b''.join(raw[i*2352+24:i*2352+2072] for i in range(loc,loc+(size+2047)//2048))[:size]
    require(actual==bank,'disc SONGS.BIN payload mismatch')
    # The repo mkchd stores the logical raw-frame SHA1, with zero subcode and
    # four-frame padding. This ties the CHD header to the audited raw image.
    frames=len(raw)//2352
    h=hashlib.sha1()
    for i in range(frames):h.update(raw[i*2352:(i+1)*2352]);h.update(bytes(96))
    h.update(bytes((-frames%4)*2448))
    require(chd[:8]==b'MComprHD' and len(chd)>=124 and struct.unpack_from('>Q',chd,32)[0]==((frames+3)//4*4)*2448 and chd[64:84]==h.digest(),'CHD raw hash differs from audited CD')
def verify_ds(bank,rom):
    require(len(rom)>=512,'DS ROM too short')
    require(struct.unpack_from('<I',rom,0x80)[0]==len(rom),'DS ROM size mismatch')
    # The bank is appended at a 512-byte boundary and can have trailing padding.
    end=len(rom);start=end-((len(bank)+511)//512*512)
    require(start>=512 and start%512==0 and rom[start:start+len(bank)]==bank,'DS appended bank mismatch')
    marker=b'BMDA'+struct.pack('<II',start,len(bank))+b'BDM.'
    require(rom[:start].count(marker)==1,'DS bank pointer mismatch')

def main():
    p=argparse.ArgumentParser();p.add_argument('kind',choices=['ps1','ds']);p.add_argument('bank',type=Path);p.add_argument('image',type=Path);p.add_argument('chd',type=Path,nargs='?');a=p.parse_args()
    b=a.bank.read_bytes();i=a.image.read_bytes()
    if a.kind=='ps1':
        require(a.chd is not None,'missing CHD')
        verify_ps1(b,i,a.chd.read_bytes())
    else:verify_ds(b,i)
    print('Packaged soundtrack verified:',a.image,hashlib.sha256(b).hexdigest())
if __name__=='__main__':main()
