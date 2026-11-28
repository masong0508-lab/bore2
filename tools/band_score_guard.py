"""Keep the Superstar band's fixed instrument-role map valid across refreshes."""
import hashlib, struct
BAND_IDS=(3,6,7,8,9,11,13,14,16,17,19,20,21,23,25,26,28,29,31,32,33,34,35,48,50)

def _unpack(data,n):
    if n<0 or n>8*1024*1024:raise ValueError('band score decompression bound')
    out=bytearray();p=0
    while len(out)<n:
        flags=data[p];p+=1
        for bit in range(8):
            if len(out)==n:break
            if flags>>bit&1:out.append(data[p]);p+=1
            else:
                a,b=data[p:p+2];p+=2;distance=(a|((b&15)<<8))+1
                if distance>len(out):raise ValueError('invalid band score backreference')
                for _ in range((b>>4)+3):
                    out.append(out[-distance])
                    if len(out)>n:raise ValueError('invalid band score length')
    return out

def signature(seq):
    try:
        h=struct.unpack_from('<20I',seq);magic,nord,loop,rn,rf,npat,ni,nvt,_,_,_,oo,rr,_,vt,_,_,_,ev,extra=h
        if magic!=0x32515342 or not 0<=loop<nord or not 0<ni<=32:raise ValueError('invalid band score header')
        il,bo,bl,_=struct.unpack_from('<4I',seq,extra)
        if not 80<=ev<=bo<=extra<=len(seq)-16:raise ValueError('invalid band score offsets')
        order=seq[oo:oo+nord];rows=struct.unpack_from('<%dH'%npat,seq,rr)
        ordered=tuple(rows[i] for i in order)
        vals=struct.unpack_from('<%dH'%nvt,seq,vt)
        data=_unpack(seq[ev:bo],il)+_unpack(seq[bo:extra],bl)
        digest=hashlib.sha256();row=0;p=0
        while p<len(data):
            n=data[p];p+=1
            if n&128:row+=n&127;continue
            for _ in range(n):
                if p+3>len(data):raise ValueError('truncated band score note')
                w=int.from_bytes(data[p:p+3],'little');p+=3;v=vals[(w&255)|((w>>22)<<8)];note=(w>>8)&127
                if note<96:digest.update(struct.pack('<IBBB',row,v&15,(v>>4)&31,note))
            row+=1
        return ni,rn,rf,nord,loop,ordered,row,digest.digest()
    except (IndexError,struct.error) as exc:raise ValueError('invalid band score data') from exc

def verify_band_score(slot,old,new):
    if slot in BAND_IDS and old!=new and signature(old)!=signature(new):
        raise ValueError('Superstar instrument/timing mapping changed at slot %d'%slot)
