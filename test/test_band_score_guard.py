import struct,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from band_score_guard import signature,verify_band_score

def seq(note=40,inst=1,vol=90):
    data=bytes([1])+((note<<8)|(vol<<15)).to_bytes(3,'little')+b'\x81'
    packed=bytes([(1<<len(data))-1])+data
    order=80;rows=81;vt=83;ev=85;extra=ev+len(packed)
    h=struct.pack('<20I',0x32515342,1,0,394,184,1,2,1,len(packed),16,1,order,rows,0,vt,0,0,0,ev,extra)
    return h+b'\x00'+struct.pack('<H',2)+struct.pack('<H',inst<<4)+packed+struct.pack('<4I',0,ev,len(data),0)
class TestBandScore(unittest.TestCase):
    def test_same_mapping(self):
        verify_band_score(31,seq(),seq(vol=80))
    def test_instrument(self):
        with self.assertRaises(ValueError):verify_band_score(48,seq(),seq(inst=0))
    def test_note(self):
        with self.assertRaises(ValueError):verify_band_score(50,seq(),seq(note=41))
    def test_non_band(self):
        verify_band_score(0,seq(),seq(note=41))
    def test_bad_sequence(self):
        with self.assertRaises(ValueError):verify_band_score(31,seq(),b'BSQ2')
if __name__=='__main__':unittest.main()
