"""Install one native, paged Winner V9 song. Normal builds need only stdlib.

The hardware keeps two short lead instruments with the ordinary resident
samples. Remaining lead pages immediately follow those buffers on disc/cart.
No extra catalog IDs are consumed by the pages.
"""
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

ASSETS = Path(__file__).resolve().parents[1] / 'assets' / 'winner_v9'
TITLE = "YOU'RE A WINNER V9"
ARTIST = 'DIPPINN CORPORATIONS'
DURATION = 381.8411875
PAGES, DS_PAGE, SPU_PAGE = 96, 40960, 51200
SOURCE = 'ef5041bc72c0976ac9c2add9412d9939c81cb1d4768f3872a9098779b8f7e56f'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def asset(kind):
    metadata = json.loads((ASSETS / 'manifest.json').read_text())
    entry = metadata[kind]
    data = b''.join((ASSETS / f'{kind}-{i:02d}.bin').read_bytes() for i in range(entry['parts']))
    if metadata['koala_sha256'] != SOURCE or sha(data) != entry['sha256']:
        raise ValueError(f'Incorrect {kind} V9 source or native data')
    return data


def append_handheld(bank):
    magic, count, stride, start = struct.unpack_from('<4sIII', bank)
    if (magic, stride, start) != (b'BDM2', 96, 16) or count not in (126, 127):
        raise ValueError('Expected full 126/127 track BDM2 bank before appending V9')
    data = asset('handheld')
    old = (16 + count * 96 + 511) & ~511
    new = (16 + (count + 1) * 96 + 511) & ~511
    header = bytearray(new)
    header[:16 + count * 96] = bank[:16 + count * 96]
    struct.pack_into('<I', header, 4, count + 1)
    for i in range(count):
        at = 16 + i * 96
        pos = struct.unpack_from('<I', bank, at)[0]
        if bank[at + 31] or pos < old or pos >= len(bank) or pos % 512:
            raise ValueError('Bad old BDM2 position or already paged')
        struct.pack_into('<I', header, at, pos + new - old)
    at = 16 + count * 96
    header[at:at + 96] = data[:96]
    struct.pack_into('<I', header, at, len(bank) + new - old)
    return bytes(header) + bank[old:] + data[96:]


def append_console(bank, catalog):
    magic, count = struct.unpack_from('<II', bank)
    if magic != 0x474e5342 or count not in (126, 127) or TITLE in catalog:
        raise ValueError('Expected full BSNG bank before appending V9')
    data = asset('console')
    sectors = (8 + 16 * (count + 1) + 2047) // 2048
    header = bytearray(sectors * 2048)
    header[:2048] = bank[:2048]
    struct.pack_into('<I', header, 4, count + 1)
    for i in range(count):
        at = 8 + i * 16
        pos = struct.unpack_from('<I', bank, at)[0]
        struct.pack_into('<I', header, at, pos + sectors - 1)
    at = 8 + 16 * count
    header[at:at + 16] = data[:16]
    struct.pack_into('<I', header, at, len(bank) // 2048 + sectors - 1)
    catalog = re.sub(r'^#define NSONGS \d+$', f'#define NSONGS {count + 1}', catalog, flags=re.M)
    before, after = catalog.rsplit('};', 1)
    row = '    { %d, "%s", "%s", 1, 0, %d },\n' % (round(DURATION), TITLE, ARTIST, PAGES)
    return bytes(header) + bank[2048:] + data[16:], before + row + '};' + after


def install(kind, src, out):
    out.mkdir(parents=True, exist_ok=True)
    if kind == 'console':
        data, catalog = append_console((src / 'SONGS.BIN').read_bytes(), (src / 'songs.inc').read_text())
        (out / 'SONGS.BIN').write_bytes(data)
        (out / 'songs.inc').write_text(catalog)
    else:
        data = append_handheld((src / 'dsmusic.bin').read_bytes())
        (out / 'dsmusic.bin').write_bytes(data)
    return {'title': TITLE, 'artist': ARTIST, 'id': struct.unpack_from('<I', data, 4)[0] - 1,
            'duration_seconds': DURATION, 'pages': PAGES}


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument('kind', choices=['console', 'handheld'])
    args.add_argument('base', type=Path)
    args.add_argument('output', type=Path)
    opts = args.parse_args()
    print(json.dumps(install(opts.kind, opts.base, opts.output)))
