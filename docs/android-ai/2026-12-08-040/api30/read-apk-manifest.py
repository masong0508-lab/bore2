import json
import struct
import sys
import zipfile

def parse(data):
    def u16(at): return struct.unpack_from('<H',data,at)[0]
    def u32(at): return struct.unpack_from('<I',data,at)[0]
    if u16(0)!=3 or u32(4)!=len(data): raise ValueError('not a complete Android binary XML')
    strings=[]; result={}; at=u16(2)
    while at<len(data):
        kind,header,size=struct.unpack_from('<HHI',data,at)
        if size<header or header<8 or at+size>len(data): raise ValueError('invalid XML chunk')
        if kind==1:
            count=u32(at+8); flags=u32(at+16); start=at+u32(at+20)
            for i in range(count):
                pos=start+u32(at+header+4*i)
                def length8(p):
                    n=data[p]; p+=1
                    if n&128: n=((n&127)<<8)|data[p]; p+=1
                    return n,p
                def length16(p):
                    n=u16(p); p+=2
                    if n&32768: n=((n&32767)<<16)|u16(p); p+=2
                    return n,p
                if flags&256:
                    _,pos=length8(pos); n,pos=length8(pos)
                    value=data[pos:pos+n].decode('utf-8')
                else:
                    n,pos=length16(pos); value=data[pos:pos+2*n].decode('utf-16le')
                strings.append(value)
        elif kind==0x102:
            ext=at+header; name=strings[u32(ext+4)]
            first=ext+u16(ext+8); width=u16(ext+10); count=u16(ext+12)
            if first+count*width>at+size or width<20: raise ValueError('invalid attributes')
            attrs={}
            for i in range(count):
                p=first+i*width; key=strings[u32(p+4)]; raw=u32(p+8); dtype=data[p+15]; val=u32(p+16)
                if raw!=0xffffffff: value=strings[raw]
                elif dtype==3: value=strings[val]
                elif dtype==0x12: value=bool(val)
                elif dtype in (0x10,0x11): value=val
                else: value={'type':dtype,'data':val}
                attrs[key]=value
            if name in ('manifest','uses-sdk'):
                if name in result: raise ValueError('duplicate manifest section')
                result[name]=attrs
        at+=size
    return result

with zipfile.ZipFile(sys.argv[1]) as archive:
    print(json.dumps(parse(archive.read('AndroidManifest.xml')),indent=2))
