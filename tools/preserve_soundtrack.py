#!/usr/bin/env python3
"""Fail closed on a truncated, reordered or changed calendar/DJ bank."""
import argparse, re, struct
from pathlib import Path
from band_score_guard import verify_band_score
from winner_v9 import TITLE, ARTIST, PAGES, DS_PAGE, SPU_PAGE, asset
BASE, FULL = 127, 128
DJ_IDS = (7,9,11,16,17,19,32,35)

def require(ok, why):
    if not ok: raise ValueError(why)

def console_records(b,inc,count):
    require(len(b)>=2048 and len(b)%2048==0,'PS1 sector alignment')
    require(struct.unpack_from('<II',b)==(0x474e5342,count),'PS1 bank count')
    require(re.search(r'^#define NSONGS '+str(count)+r'\s*$',inc,re.M),'PS1 catalog count')
    rows=re.findall(r'^\s*(\{\s*\d+,\s*"([^"]+)",\s*"([^"]*)"[^\n]*\},)\s*$',inc,re.M)
    require(len(rows)==count,'PS1 catalog rows')
    out=[];pos=(8+count*16+2047)//2048*2048
    for i in range(count):
        s,q,m,n=struct.unpack_from('<4I',b,8+i*16);a=s*2048;end=a+(q+m)*2048
        require(a==pos and 0<q<=18 and 0<n<=m*2048 and end<=len(b),'PS1 slot %d bounds'%i)
        require(b[a:a+4]==b'BSQ2','PS1 slot %d is not packed native music'%i)
        if i == count - 1:
            require(rows[i][1:] == (TITLE, ARTIST), 'PS1 Winner missing or wrong artist')
            require(n % 2048 == 0 and n <= 286720 and n+(PAGES-2)*SPU_PAGE == m*2048,
                    'PS1 Winner resident or paged sample bounds')
            require(re.search(r',\s*1,\s*0,\s*96\s*\},$', rows[i][0]), 'PS1 missing page count')
            require(struct.pack('<4I',0,q,m,n)+b[a:end] == asset('console'), 'PS1 Winner data mismatch')
        else:
            require((n+2047)//2048 == m, 'PS1 unexpected extra sample sectors')
        out.append((b[a:end],q,m,n));pos=end
    require(pos==len(b),'PS1 bank trailing data')
    return rows,out

def ds_records(b,count):
    require(len(b)>=16 and struct.unpack_from('<4sIII',b)==(b'BDM2',count,96,16),'DS bank count/header')
    pos=(16+96*count+511)//512*512
    require(pos<=12800 and pos<=len(b),'DS directory size')
    out=[]
    for i in range(count):
        e=b[16+i*96:16+(i+1)*96]
        a,n,t,s,m,l,q,ni=struct.unpack_from('<IIIIIIIH',e)
        require(a==pos and 0<q<=t<=s<=n<=0x4a000 and 0<ni<=32 and t+ni*8<=s and s+m==n and 0<=l<q,'DS slot %d bounds'%i)
        size=n
        if i == count - 1:
            require(e[31]==PAGES and e[40:72].rstrip(b'\0')==TITLE.encode() and
                    e[72:96].rstrip(b'\0')==ARTIST.encode(), 'DS Winner missing or wrong artist')
            size+=(PAGES-2)*DS_PAGE
            require(bytes(4)+e[4:]+b[a:a+size] == asset('handheld'), 'DS Winner data mismatch')
        else:
            require(not e[31], 'DS unexpected lead pages')
        end=a+(size+511)//512*512
        require(end<=len(b),'DS slot %d truncated'%i)
        out.append((e[4:],b[a:a+size]));pos=end
    require(pos==len(b),'DS bank trailing data')
    return out

def verify_console(old,old_inc,new,new_inc):
    r,b=console_records(old,old_inc,BASE);rr,bb=console_records(new,new_inc,FULL)
    for i in range(BASE-1):
        require(r[i][1:]==rr[i][1:],'PS1 changed name/artist at %d'%i)
        if i>=52 or i in DJ_IDS:
            require(r[i][0]==rr[i][0] and b[i]==bb[i],'PS1 changed protected slot %d'%i)
        elif b[i]!=bb[i]:
            verify_band_score(i,b[i][0][:b[i][1]*2048],bb[i][0][:bb[i][1]*2048])
    require(r[-1]==rr[-1] and b[-1]==bb[-1],'PS1 changed Winner')
    require(rr[126][1].startswith('DUCK & COVER'),'PS1 missing imported song')

def verify_ds(old,new):
    b=ds_records(old,BASE);bb=ds_records(new,FULL)
    for i in range(BASE-1):
        require(b[i][0][36:]==bb[i][0][36:],'DS changed name/artist at %d'%i)
        if i>=52 or i in DJ_IDS:require(b[i]==bb[i],'DS changed protected slot %d'%i)
    require(b[-1]==bb[-1],'DS changed Winner')
    require(bb[126][0][36:68].startswith(b'DUCK & COVER'),'DS missing imported song')

def main():
    p=argparse.ArgumentParser();p.add_argument('kind',choices=['console','handheld','both','baseline']);p.add_argument('baseline',type=Path);p.add_argument('candidate',type=Path,nargs='?');a=p.parse_args()
    b,c=a.baseline,a.candidate
    if a.kind=='baseline':
        console_records((b/'SONGS.BIN').read_bytes(),(b/'songs.inc').read_text(),BASE)
        ds_records((b/'dsmusic.bin').read_bytes(),BASE)
        print('Full 127-slot baseline and Winner verified');return
    require(c is not None,'missing candidate path')
    if a.kind in ('console','both'):
        d=c/'ps1' if a.kind=='both' else c
        verify_console((b/'SONGS.BIN').read_bytes(),(b/'songs.inc').read_text(),(d/'SONGS.BIN').read_bytes(),(d/'songs.inc').read_text())
    if a.kind in ('handheld','both'):
        d=c/'ds' if a.kind=='both' else c
        verify_ds((b/'dsmusic.bin').read_bytes(),(d/'dsmusic.bin').read_bytes())
    print('128 slots; original IDs, Winner, all 74 calendar entries and DJ source banks preserved')
if __name__=='__main__':main()
