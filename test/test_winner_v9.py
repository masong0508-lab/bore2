"""Exercise the shipped assets and production paging helpers without the source project."""
from pathlib import Path
import collections
import json
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'test'))
from test_soundtrack_preservation import console
from winner_v9 import ASSETS, DURATION, PAGES, DS_PAGE, SPU_PAGE, TITLE, ARTIST, asset, sha
from music_audit import rows_iter, unlz

TICK = 33513982 / 32768


class Winner(unittest.TestCase):
    def test_lead_integrity(self):
        manifest = json.loads((ASSETS/'manifest.json').read_text())
        self.assertEqual(manifest['source_events'], dict(drums=3118, bass=1014, keys=1129,
                                                       guitar=750, intro=6, voice=23, sax=13))
        for kind, size in [('handheld', DS_PAGE), ('console', SPU_PAGE)]:
            raw = asset(kind)[-size * PAGES:]
            pages = [raw[i:i + size] for i in range(0, len(raw), size)]
            self.assertEqual([sha(p) for p in pages], manifest[kind]['page_hashes'])
            for page in pages:
                if kind == 'console':
                    self.assertEqual(page[-15], 1)
                else:
                    self.assertLessEqual(struct.unpack_from('<H', page, 2)[0], 88)
            self.assertLess(abs(manifest[kind]['duration'] - DURATION), .001)
            self.assertLessEqual(max(p.stat().st_size for p in ASSETS.glob(kind+'-*.bin')), 700*1024)

    def check_events(self, events):
        counts = collections.Counter()
        pages = []
        for t, ch, ins in events:
            if ins < 24:
                counts[ins] += 1
            else:
                self.assertEqual(ins, 24 + len(pages) % 2)
                self.assertLess(abs(t - len(pages) * 4), .002)
                pages.append((t,ch))
        self.assertEqual(len(pages), PAGES)
        self.assertEqual(len(counts), 24)
        self.assertEqual([sum(counts[i] for i in indices) for indices in
                         [range(12), range(12,16), range(16,20), range(20,24)]], [3118,1014,1129,750])

    def test_console(self):
        raw = asset('console')
        _, sec, total, resident = struct.unpack_from('<4I', raw)
        self.assertLessEqual(sec, 18)
        self.assertLessEqual(resident, 286720)
        self.assertEqual(len(raw), 16 + (sec + total)*2048)
        self.assertEqual(total * 2048, resident + (PAGES-2)*SPU_PAGE)
        b = raw[16:16+sec*2048]
        h = struct.unpack_from('<20I', b)
        self.assertEqual((h[0],h[2],h[6],h[9]), (0x32515342,0,26,resident))
        pointers = struct.unpack_from('<26I', b, h[16])
        self.assertEqual(pointers[-2:], (resident - 2*SPU_PAGE, resident - SPU_PAGE))
        vt = struct.unpack_from('<%dH'%h[7],b,h[14])
        _, start, n, _ = struct.unpack_from('<4I',b,h[19])
        rows = rows_iter(unlz(b[start:],n))
        events = []
        step = (h[3] + h[4]/256) / 18157
        for row, notes in enumerate(rows):
            for v, nt, vol in notes:
                if nt < 96:
                    self.assertGreater(vol,0)
                    events.append((row*step, vt[v]&15, (vt[v]>>4)&31))
        self.assertLess(abs((row+1)*step-DURATION), .001)
        self.check_events(events)

    def test_handheld(self):
        raw = asset('handheld')
        _, size, table, start, _, _, length, ni, _, pages, loop, duration = struct.unpack_from('<7IHBBII',raw)
        self.assertEqual((ni,pages,loop,duration), (26,96,0,390534))
        self.assertEqual(raw[40:72].rstrip(b'\0').decode(),TITLE)
        self.assertEqual(raw[72:96].rstrip(b'\0').decode(),ARTIST)
        self.assertLessEqual(size,0x4a000)
        self.assertEqual(len(raw),96+size+(PAGES-2)*DS_PAGE)
        b=raw[96:]
        self.assertEqual(struct.unpack_from('<4I',b,table+24*8),
                         (size-start-2*DS_PAGE,DS_PAGE,size-start-DS_PAGE,DS_PAGE))
        i=tick=0
        events=[]
        while i<length:
            d=b[i]; i+=1
            if d==255:
                tick+=254
                continue
            tick+=d
            op=b[i]; i+=1
            if op==255:
                break
            if op&128:
                continue
            ins, hz, vol, pan = struct.unpack_from('<BHBB',b,i); i+=5
            self.assertTrue(0<vol<=127 and 256<=hz<=65000 and pan<=127 and (op&15)<10)
            events.append((tick/TICK,op&15,ins))
        self.assertEqual((i,tick),(length,duration))
        self.check_events(events)

    def test_production_console(self):
        # Simulate the CD and SPU only. The previous slots use fixture data.
        # The real V9 entry crosses into a second directory sector at 128.
        with tempfile.TemporaryDirectory() as d:
            tmp = Path(d)
            exe, bank = tmp/'player', tmp/'SONGS.BIN'
            dc = ROOT/'ports/dreamcast'
            for baseline in (126, 127):
                payload, listing = console(baseline)
                bank.write_bytes(payload)
                declaration = (ROOT/'assets/songs.inc').read_text().split('#define NSONGS')[0]
                (tmp/'songs.inc').write_text(declaration + listing)
                subprocess.run(['cc','-std=gnu99','-O2','-fdata-sections','-ffunction-sections',
                                '-Wl,--gc-sections','-include',str(dc/'dc_shared_pre.h'),
                                '-I',str(dc/'psx'),'-I',str(dc),'-I',str(tmp),'-I',str(ROOT/'src'),
                                '-I',str(ROOT/'assets'),str(ROOT/'test/winner_console_player.c'),
                                '-o',str(exe)],check=True)
                subprocess.run([str(exe),str(bank)],check=True)

    def test_production_paging(self):
        with tempfile.TemporaryDirectory() as d:
            exe = Path(d)/'pages'
            data = Path(d)/'song'
            data.write_bytes(asset('handheld'))
            subprocess.run(['cc','-std=c99','-O2','-Wall','-Wextra','-Werror','-I',str(ROOT/'src'),
                            str(ROOT/'test/winner_pages_test.c'),'-o',str(exe)],check=True)
            subprocess.run([str(exe),str(data)],check=True)


if __name__=='__main__':
    unittest.main()
