#!/usr/bin/env python3
"""Reject missing, substituted, duplicate or truncated delivered port banks."""
import io, struct, sys, tempfile, unittest, zipfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import verify_packaged_music as check

class DeliveredBanks(unittest.TestCase):
    def apk(self,items):
        raw=io.BytesIO()
        with zipfile.ZipFile(raw,'w') as z:
            for name,value in items:z.writestr(name,value)
        return raw.getvalue()
    def test_android_uses_exact_bank(self):
        bank=b'BDM2 test bank'
        check.verify_android(bank,self.apk([('assets/dsmusic.bin',bank)]))
        for items in [[],[('assets/dsmusic.bin',b'other')],[('assets/dsmusic.bin',bank),('assets/dsmusic.bin',bank)]]:
            with self.assertRaises(ValueError):check.verify_android(bank,self.apk(items))
    def test_dreamcast_iso_absolute_lba(self):
        bank=b'exact candidate soundtrack';sec=2048;base=45000
        raw=bytearray(24*sec);raw[16*sec:16*sec+7]=b'\x01CD001\x01'
        def record(name,lba,size):
            n=name.encode();r=bytearray(34+len(n)+(len(n)&1));r[0]=len(r)
            struct.pack_into('<I',r,2,lba);struct.pack_into('<I',r,10,size);r[32]=len(n);r[33:33+len(n)]=n;return r
        root=record('x',base+20,sec);raw[16*sec+156:16*sec+156+len(root)]=root
        entry=record('SONGS.BIN;1',base+21,len(bank));raw[20*sec:20*sec+len(entry)]=entry;raw[21*sec:21*sec+len(bank)]=bank
        with tempfile.TemporaryDirectory() as d:
            path=Path(d);(path/'track03.bin').write_bytes(raw)
            gdi=path/'bore2_dc.gdi';gdi.write_text('1\n3 45000 4 2048 track03.bin 0\n')
            check.verify_dc(bank,gdi)
            with self.assertRaises(ValueError):check.verify_dc(b'wrong',gdi)
            (path/'track03.bin').write_bytes(raw[:20*sec])
            with self.assertRaises(ValueError):check.verify_dc(bank,gdi)

if __name__=='__main__':unittest.main()
