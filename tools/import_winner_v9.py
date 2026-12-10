#!/usr/bin/env python3
"""Reproduce the native assets from You're A Winner V9 Note by Note.koala.

Run python3 tools/import_winner_v9.py path/to/project.koala assets/winner_v9
with NumPy, SciPy and a C compiler. This is an offline authoring step only.
Uses the score and the 64 original sampler pads, never the preview mix.
"""
import argparse
import collections
import io
import json
import math
import struct
import subprocess
import tempfile
import zipfile
from pathlib import Path

import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

from neighborhood_music import ROOT, MIXR, TICK, encoder, enc, pack, pad
from pack_songs import pack_block
from winner_v9 import ARTIST, TITLE, SOURCE, DURATION, PAGES, SPU_PAGE, DS_PAGE, sha

SR = 48000
# Native rate allocation favors hi-hats and cymbals. Bass harmonics need
# less bandwidth. Full sample lengths are retained, including long decays.
RATES = [22050]*2 + [30000]*4 + [32000]*2 + [38000]*4 + [13000]*4 + [16500]*4 + [24000]*4
TYPES = ['drums']*12 + ['bass']*4 + ['keys']*4 + ['guitar']*4 + ['intro']*4 + ['voice']*23 + ['sax']*13
LEVEL = .70


def resample(x, source, dest):
    g = math.gcd(source, dest)
    return resample_poly(x, dest // g, source // g)


def sample(dll, values, kind):
    pcm = np.ascontiguousarray(np.clip(np.rint(values * 32767), -32768, 32767), dtype=np.int16)
    return enc(dll, pcm, kind)


def read_source(z):
    score = json.loads(z.read('sequence.json'))
    pads = json.loads(z.read('sampler/sampler.json'))['pads']
    seconds = 60 / (score['bpm'] * 4096)
    events = []
    start = 0
    for s in score['sequences']:
        q = s['noteSequence']['pattern']
        if not q['notes']:
            continue
        for n in q['notes']:
            assert n['chance'] == 1 and n['pitch'].is_integer()
            events.append(((start + n['timeOffset']) * seconds, n['num'], int(n['pitch']),
                           round(n['vel']), n['length'] * seconds))
        start += q['numBars'] * 16384
    events.sort()
    counts = collections.Counter(TYPES[i] for _, i, *_ in events)
    assert len(events) == 6053 and counts == dict(drums=3118, bass=1014, keys=1129,
                                                 guitar=750, intro=6, voice=23, sax=13)
    assert start == 203 * 16384 and len(pads) == 64
    # The 36 one-use voice/sax performances and the six long, overlapping
    # intro cues share one paged instrument pair. The rhythm section and
    # harmony stay ordinary independent pitched notes, never a backing tape.
    lead = np.zeros(round(DURATION * SR))
    band = []
    for i, p in enumerate(pads):
        hz, audio = wavfile.read(io.BytesIO(z.read('sampler/%d.wav' % p['sampleId'])))
        assert hz == SR and audio.shape == (p['end'], 2) and p['start'] == 0
        audio = audio.astype(float) / 2147483648
        x = np.mean(audio, axis=1)
        if i < 24:
            left, right = np.std(audio, axis=0)
            pan = round(63.5 + 63.5 * (right - left) / (right + left))
            band.append((x, p['vol'], pan))
            continue
        for t, j, pitch, vel, gate in events:
            if i != j:
                continue
            at = round(t * SR)
            y = x if pitch == 0 else np.interp(np.arange(0, len(x), 2**(pitch/12)), np.arange(len(x)), x)
            if p['oneshot'] == 'false':
                y = y[:round(gate * SR)].copy()
                y[-240:] *= np.linspace(1, 0, 240)
            assert at + len(y) <= len(lead)
            lead[at:at + len(y)] += y * (p['vol'] * vel / 127)
    assert np.max(np.abs(lead)) < LEVEL, np.max(np.abs(lead))
    return band, lead / LEVEL, events, dict(counts)


def pages(dll, kind, lead):
    # 22.05 kHz console, 20.36 kHz handheld (DS sound timer divisor 823).
    rate, size = (22050, SPU_PAGE) if kind == 'console' else (20361, DS_PAGE)
    x = resample(lead, SR, rate)
    fade = np.linspace(0, 1, round(.012 * rate))
    step = 4 * rate
    n = size * 28 // 16 if kind == 'console' else (size - 4) * 2
    assert step + len(fade) <= n
    result = []
    for i in range(PAGES):
        a = i * step
        y = np.zeros(n)
        v = x[a:a + step + len(fade)]
        y[:len(v)] = v
        if i:
            y[:len(fade)] *= fade
        y[step:step + len(fade)] *= 1 - fade
        raw = sample(dll, y, kind)
        assert len(raw) == size
        result.append(raw)
    return result


def score(dll, kind, band, events, lead):
    console = kind == 'console'
    rates = RATES if console else [min(40000, round(r * 1.04)) for r in RATES]
    patches, volumes, pans = [], [], []
    for (x, gain, pan), rate in zip(band, rates):
        y = resample(x, SR, rate)
        peak = np.max(np.abs(y)) / .96
        patches.append(sample(dll, y / peak, kind))
        volumes.append(gain * peak / LEVEL)
        pans.append(pan)
    rates += [22050 if console else 20361] * 2
    page_data = pages(dll, kind, lead)
    notes = []
    # Reserve two alternating channels for the handoff. For a full band,
    # recycle the quietest decaying voice, never a new attack on that tick.
    cap = 14 if console else 8
    voices = [None] * cap
    steals = 0
    for t, i, pitch, vel, gate in events:
        if i >= 24:
            continue
        dur = len(band[i][0]) / SR * 2**(-pitch/12)
        end = t + (dur if i < 12 else min(gate, dur))
        free = [k for k, v in enumerate(voices) if not v or v[0] <= t]
        if free:
            ch = min(free, key=lambda k: voices[k][0] if voices[k] else -1)
        else:
            steals += 1
            ch = min(range(cap), key=lambda k: voices[k][2] / max(.00001, t - voices[k][1]))
            assert t > voices[ch][1] + .0021
        vol = max(2, min(127, round(vel * volumes[i])))
        voices[ch] = end, t, vol
        notes.append((t, ch, i, 48 + pitch, vol, pans[i], end if dur > gate and i >= 12 else None))
    for page in range(PAGES):
        slot = page & 1
        notes.append((4 * page, cap + slot, 24 + slot, 48, 127, 64, None))
    # A previous gate must never cut off a newer note on its reused voice.
    timeline = []
    next_attack = [DURATION] * (cap + 2)
    for t, ch, i, nt, vol, pan, off in sorted(notes, reverse=True):
        assert next_attack[ch] - t > .0021
        if off and off < next_attack[ch] - .003:
            timeline.append((off, ch, i, 127, 0, pan))
        timeline.append((t, ch, i, nt, vol, pan))
        next_attack[ch] = t
    return sorted(timeline), rates, patches, page_data, steals


def console_file(timeline, rates, patches, pages, tmp):
    clock = round(MIXR * 256 / 320)
    freq = MIXR * 256 / clock
    rows = [[] for _ in range(round(DURATION * freq))]
    voices = []
    for t, ch, i, nt, vol, pan in timeline:
        bus = max(0, min(6, 3 + round((pan - 64) / 11)))
        value = ch | i << 4 | bus << 9
        if value not in voices:
            voices.append(value)
        v = voices.index(value)
        w = (v & 255) | nt << 8 | vol << 15 | (v >> 8) << 22
        row = rows[round(t * freq)]
        assert all(old != ch for old, _ in row)
        row.append((ch, w))
    raw = bytearray()
    lengths, offsets = [], []
    for j in range(0, len(rows), 1024):
        lengths.append(min(1024, len(rows) - j))
        offsets.append(len(raw))
        for row in rows[j:j + 1024]:
            raw.append(len(row) or 129)
            for _, w in row:
                raw += w.to_bytes(3, 'little')
    data = bytearray(80)
    tables = []
    samples, pointers = bytearray(), []
    for x in patches:
        pointers.append(len(samples))
        samples.extend(x)
    samples = pad(samples, 2048)
    pointers += [len(samples), len(samples) + SPU_PAGE]
    resident = samples + pages[0] + pages[1]
    pitch = [max(1, min(16383, round(rate * 4096 / 44100 * 2**((n-48)/12)))) for rate in rates for n in range(96)]
    count = len(lengths)
    for field in [bytes(range(count)), pack(f'{count}H', *lengths), pack(f'{count}I', *offsets),
                  pack(f'{len(voices)}H', *voices), pack('2496H', *pitch), pack('26I', *pointers),
                  bytes([210,186,163,140,117,94,70,70,94,117,140,163,186,210]), raw]:
        data.extend(bytes(-len(data) % 4))
        tables.append(len(data))
        data.extend(field)
    struct.pack_into('<20I', data, 0, 0x31515342, count, 0, clock // 256, clock % 256,
                     count, 26, len(voices), len(raw), len(resident), round(DURATION), *tables, 0)
    compressed = pack_block(bytes(data))[0]
    assert len(compressed) <= 36864 and len(resident) <= 286720, (len(compressed), len(resident))
    for key, seq in [('raw', data), ('packed', compressed)]:
        seq = pad(seq, 2048)
        one = pad(pack('6I', 0x474e5342, 1, 1, len(seq)//2048, len(resident)//2048, len(resident)), 2048)
        (tmp/key).write_bytes(one + seq + resident)
    subprocess.run(['cc', '-O2', '-I', str(ROOT/'src'), str(ROOT/'test/seqcheck.c'), '-o', str(tmp/'seqcheck')], check=True)
    subprocess.run([str(tmp/'seqcheck'), str(tmp/'raw'), str(tmp/'packed')], check=True)
    full = samples + b''.join(pages)
    return (pack('4I', 0, len(seq)//2048, len(full)//2048, len(resident)) + seq + full,
            dict(sequence_bytes=len(compressed), resident_bytes=len(resident), rows=len(rows), duration=len(rows)/freq))


def handheld_file(timeline, rates, patches, pages):
    seq = bytearray([0, 254])
    prev = 0
    def wait(t):
        nonlocal prev
        now = round(t * TICK)
        delta = now - prev
        while delta > 254:
            seq.append(255)
            delta -= 254
        seq.append(delta)
        prev = now
    for t, ch, i, nt, vol, pan in timeline:
        wait(t)
        if nt == 127:
            seq.append(128 | ch)
        else:
            seq.extend(pack('BBHBB', 64 | ch, i, round(rates[i] * 2**((nt-48)/12)), vol, pan))
    wait(DURATION)
    seq.append(255)
    block = bytearray(pad(seq, 4))
    table = len(block)
    samples = table + 26 * 8
    blob = bytearray()
    for x in patches:
        block.extend(pack('II', len(blob), len(x)))
        blob.extend(x)
    blob.extend(bytes(-(len(blob) + samples) % 512))
    for j in (0, 1):
        block.extend(pack('II', len(blob) + j * DS_PAGE, DS_PAGE))
    block.extend(blob)
    resident = len(block) + 2 * DS_PAGE
    assert resident <= 0x4a000 and prev == 390534, (resident, prev)
    entry = pack('IIIIIIIHBBII', 0, resident, table, samples, resident - samples, 2, len(seq),
                 26, 1, PAGES, 0, prev) + TITLE.encode().ljust(32, b'\0') + ARTIST.encode().ljust(24, b'\0')
    return (entry + block + b''.join(pages),
            dict(sequence_bytes=len(seq), resident_bytes=resident, ticks=prev, duration=prev/TICK))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('project', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    if sha(args.project.read_bytes()) != SOURCE:
        raise ValueError('Expected the verified V9 Note by Note Koala source')
    args.output.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.project) as z:
        band, lead, events, counts = read_source(z)
    result = dict(title=TITLE, artist=ARTIST, koala_sha256=SOURCE, source_events=counts, seconds=DURATION)
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        dll = encoder(tmp)
        for kind, build in [('handheld', handheld_file), ('console', console_file)]:
            timeline, rates, patches, pages_out, steals = score(dll, kind, band, events, lead)
            data, meta = build(timeline, rates, patches, pages_out, *([tmp] if kind == 'console' else []))
            chunk = 655360
            for i, pos in enumerate(range(0, len(data), chunk)):
                (args.output/f'{kind}-{i:02d}.bin').write_bytes(data[pos:pos + chunk])
            result[kind] = dict(meta, parts=i+1, sha256=sha(data), rates=rates,
                                note_ons=sum(v[3] != 127 for v in timeline),
                                released_early=steals, page_hashes=[sha(p) for p in pages_out])
            print(kind, meta, 'voice reallocations', steals, flush=True)
    (args.output/'manifest.json').write_text(json.dumps(result, indent=2) + '\n')


if __name__ == '__main__':
    main()
