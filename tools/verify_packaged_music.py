#!/usr/bin/env python3
"""Verify the actual packaged bank, not merely the source build directory."""
import argparse, hashlib, io, shlex, struct, zipfile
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

def verify_android(bank,apk):
    with zipfile.ZipFile(io.BytesIO(apk)) as archive:
        entries=[e for e in archive.infolist() if e.filename=='assets/dsmusic.bin']
        require(len(entries)==1,'APK must contain exactly one soundtrack bank')
        require(entries[0].file_size==len(bank),'APK bank size mismatch')
        require(archive.read(entries[0])==bank,'APK soundtrack payload mismatch')

def verify_dc(bank,gdi):
    lines=gdi.read_text().splitlines()
    require(lines and int(lines[0])==len(lines)-1,'GDI track count mismatch')
    tracks=[shlex.split(line) for line in lines[1:]]
    tracks=[t for t in tracks if len(t)==6 and t[0]=='3' and t[2:4]==['4','2048']]
    require(len(tracks)==1,'GDI high-density data track missing')
    t=tracks[0];base,offset=int(t[1]),int(t[5])
    path=(gdi.parent/t[4]).resolve()
    require(path.parent==gdi.parent.resolve(),'GDI track must be beside descriptor')
    raw=path.read_bytes();sec=2048
    require(offset>=0 and offset%sec==0,'GDI data offset alignment')
    raw=raw[offset:];pvd=16*sec
    require(len(raw)>=pvd+sec and len(raw)%sec==0 and raw[pvd:pvd+7]==b'\x01CD001\x01','Dreamcast ISO header')
    root=pvd+156
    loc=struct.unpack_from('<I',raw,root+2)[0]-base
    size=struct.unpack_from('<I',raw,root+10)[0]
    require(loc>=0 and size>0 and loc*sec+size<=len(raw),'Dreamcast ISO root bounds')
    pos,end=loc*sec,loc*sec+size;found=[]
    while pos<end:
        length=raw[pos]
        if not length:pos=(pos//sec+1)*sec;continue
        require(length>=34 and pos+length<=end,'Dreamcast directory record bounds')
        name_len=raw[pos+32]
        require(33+name_len<=length,'Dreamcast directory name bounds')
        if raw[pos+33:pos+33+name_len]==b'SONGS.BIN;1':
            a=(struct.unpack_from('<I',raw,pos+2)[0]-base)*sec
            n=struct.unpack_from('<I',raw,pos+10)[0]
            require(a>=0 and a+n<=len(raw),'Dreamcast bank bounds')
            found.append(raw[a:a+n])
        pos+=length
    require(len(found)==1 and found[0]==bank,'Dreamcast packaged bank mismatch')

def main():
    p=argparse.ArgumentParser();p.add_argument('kind',choices=['ps1','ds','dc','android']);p.add_argument('bank',type=Path);p.add_argument('image',type=Path);p.add_argument('chd',type=Path,nargs='?');a=p.parse_args()
    b=a.bank.read_bytes();i=a.image.read_bytes() if a.kind!='dc' else None
    if a.kind=='ps1':
        require(a.chd is not None,'missing CHD')
        verify_ps1(b,i,a.chd.read_bytes())
    elif a.kind=='ds':verify_ds(b,i)
    elif a.kind=='android':verify_android(b,i)
    else:verify_dc(b,a.image)
    print('Packaged soundtrack verified:',a.image,hashlib.sha256(b).hexdigest())
if __name__=='__main__':main()
