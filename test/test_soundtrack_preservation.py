import struct, sys, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from winner_v9 import append_console, append_handheld
from preserve_soundtrack import verify_console, verify_ds, DJ_IDS

def console(n, change=None):
    h=bytearray(2048);struct.pack_into('<II',h,0,0x474e5342,n);out=bytearray()
    for i in range(n):
        struct.pack_into('<4I',h,8+16*i,1+len(out)//2048,1,1,16)
        out+=b'BSQ2'+bytes([i if i!=change else 255])*2044+bytes([i])*2048
    rows='\n'.join('    { 1, "%s", "ART", 0, 0, 0 },'%('DUCK & COVER' if i==126 else 'TRACK %d'%i) for i in range(n))
    return append_console(bytes(h+out), '#define NSONGS %d\nstatic const SongRow songs[NSONGS] = {\n%s\n};\n'%(n,rows))

def ds(n, change=None):
    h=bytearray((16+96*n+511)//512*512);struct.pack_into('<4sIII',h,0,b'BDM2',n,96,16);out=bytearray()
    for i in range(n):
        e=struct.pack('<IIIIIIIHBBII',len(h)+len(out),16,4,12,4,2,4,1,0,0,0,1)
        nm=('DUCK & COVER' if i==126 else 'TRACK %d'%i).encode();h[16+i*96:16+(i+1)*96]=e+nm.ljust(32,b'\0')+b'ART'.ljust(24,b'\0')
        out+=bytes([i if i!=change else 255])*16+bytes(496)
    return append_handheld(bytes(h+out))

class TestPreservation(unittest.TestCase):
    def test_full_and_refresh(self):
        verify_console(*console(126),*console(127,1));verify_ds(ds(126),ds(127,1))
    def test_regressed_count(self):
        b,c=console(126)
        with self.assertRaises(ValueError):verify_console(*console(126),b,c)
        with self.assertRaises(ValueError):verify_console(*console(126),b[:8],c)
        with self.assertRaises(ValueError):verify_ds(ds(126),ds(126))
    def test_changed_archive(self):
        with self.assertRaises(ValueError):verify_console(*console(126),*console(127,72))
        with self.assertRaises(ValueError):verify_ds(ds(126),ds(127,125))
    def test_winner_pages_and_index(self):
        b,c=console(127)
        self.assertEqual(struct.unpack_from('<I',b,8)[0],2)
        self.assertEqual(struct.unpack_from('<I',console(126)[0],8)[0],1)
        with self.assertRaises(ValueError):verify_console(*console(126),b,c.replace("WINNER V9","WINNER V8"))
        with self.assertRaises(ValueError):verify_console(*console(126),b[:-1]+bytes([b[-1]^1]),c)
        d=ds(127)
        with self.assertRaises(ValueError):verify_ds(ds(126),d[:-1]+bytes([d[-1]^1]))
        with self.assertRaises(ValueError):verify_ds(ds(126),d[:-40960])
        with self.assertRaises(ValueError):verify_ds(ds(126),d.replace(b"WINNER V9",b"WINNER V8"))
    def test_dj(self):
        for i in DJ_IDS:
            with self.assertRaises(ValueError):verify_console(*console(126),*console(127,i))
    def test_title_and_bounds(self):
        b,inc=console(127)
        with self.assertRaises(ValueError):verify_console(*console(126),b,inc.replace('TRACK 5','BAD'))
        with self.assertRaises(ValueError):verify_console(*console(126),b[:-2048],inc)
        with self.assertRaises(ValueError):verify_ds(ds(126),ds(127)[:-512])
if __name__=='__main__':unittest.main()
