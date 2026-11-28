#!/usr/bin/env python3
"""Detect broad isolated one-frame flashes in consecutive native melonDS frames.

A and C must agree closely while middle frame B differs across adjacent
gameplay tiles. Small transient changes are recorded for human review.
This does not establish flicker-free gameplay or eliminate other clipping.
"""
import json
from pathlib import Path
import sys

HEADER = b'P6\n256 384\n255\n'
WIDTH, HEIGHT, TILE = 256, 192, 16
GAME_BYTES = WIDTH * HEIGHT * 3
TRIPLETS = (345, 385, 425, 465)
MODES = ('cutaway', 'always')


def load_playfield(path):
    data = path.read_bytes()
    if not data.startswith(HEADER) or len(data) != len(HEADER) + 2 * GAME_BYTES:
        raise ValueError(f'invalid native 256x384 PPM: {path}')
    return data[len(HEADER) + GAME_BYTES:]


def temporal_tiles(a, b, c):
    if not (len(a) == len(b) == len(c) == GAME_BYTES):
        raise ValueError('invalid gameplay screen size')
    unstable = set()
    for ty in range(HEIGHT // TILE):
        for tx in range(WIDTH // TILE):
            ab = bc = ac = 0
            for y in range(ty * TILE, (ty + 1) * TILE):
                start = (y * WIDTH + tx * TILE) * 3
                end = start + TILE * 3
                for i in range(start, end):
                    ab += a[i] != b[i]
                    bc += b[i] != c[i]
                    ac += a[i] != c[i]
            count = TILE * TILE * 3
            if ab * 100 >= count * 35 and bc * 100 >= count * 35 and ac * 100 <= count * 10:
                unstable.add((tx, ty))
    return unstable


def largest_transient_region(tiles):
    left = set(tiles)
    largest = 0
    while left:
        first = left.pop()
        todo = [first]
        component = [first]
        while todo:
            x, y = todo.pop()
            for nxt in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if nxt in left:
                    left.remove(nxt)
                    component.append(nxt)
                    todo.append(nxt)
        wide = max(x for x, y in component) > min(x for x, y in component)
        tall = max(y for x, y in component) > min(y for x, y in component)
        if wide and tall:
            largest = max(largest, len(component))
    return largest


def selftest():
    black = bytes(GAME_BYTES)
    mid = bytearray(black)
    for y in range(32, 64):
        for x in range(32, 64):
            i = (y * WIDTH + x) * 3
            mid[i:i + 3] = b'\xff\xff\xff'
    changed = temporal_tiles(black, mid, black)
    assert len(changed) == 4 and largest_transient_region(changed) == 4
    assert not temporal_tiles(black, bytes([127]) * GAME_BYTES, bytes([255]) * GAME_BYTES)
    mid = bytearray(black)
    for y in range(16, 32):
        for x in range(16, 32):
            i = (y * WIDTH + x) * 3
            mid[i:i + 3] = b'\xff\xff\xff'
    assert len(temporal_tiles(black, mid, black)) == 1
    assert largest_transient_region({(1, 1)}) == 0


def main(root):
    selftest()
    samples = []
    for mode in MODES:
        for frame in TRIPLETS:
            a, b, c = (load_playfield(root / f'{mode}_{f}.ppm') for f in (frame, frame + 1, frame + 2))
            unstable = temporal_tiles(a, b, c)
            cluster = largest_transient_region(unstable)
            # 30-FPS rendering on 60-Hz video may repeat either adjacent
            # pair. Require motion in A/B OR B/C, not a particular parity.
            motion = max(sum(x != y for x, y in zip(a, b)),
                         sum(x != y for x, y in zip(b, c)))
            samples.append({'mode': mode, 'frames': [frame, frame + 1, frame + 2],
                            'consecutive_changed_channels': motion,
                            'isolated_transient_tiles': len(unstable),
                            'largest_connected_transient_tiles': cluster})
            print(f'DS temporal {mode} {frame}-{frame+2}: {motion} camera-changed channels, '
                  f'{len(unstable)} transient tiles, largest region {cluster}')
    # Reject only broad one-frame reversals. Isolated changes may be legitimate
    # animation and are retained as evidence rather than silently discarded.
    flagged = [sample for sample in samples
               if sample['largest_connected_transient_tiles'] >= 12]
    moving_pairs = sum(sample['consecutive_changed_channels'] >= 30 for sample in samples)
    report = {
        'method': 'native melonDS consecutive 16x16 gameplay tile A/B/C',
        'large_transient_threshold_tiles': 12,
        'camera_moving_pairs': moving_pairs,
        'samples': samples,
        'large_transient_candidates': flagged,
        'passed': not flagged and moving_pairs >= 2,
        'limitations': 'May miss small, recurring, or multi-frame flicker; does not prove absence of clipping.',
    }
    (root / 'temporal_flicker_results.json').write_text(json.dumps(report, indent=2) + '\n')
    if moving_pairs < 2:
        raise SystemExit('FAIL: no verified consecutive-frame camera motion in native DS atlas')
    if flagged:
        raise SystemExit(f'FAIL: large isolated one-frame geometry flash candidates: {flagged}')
    print('DS TEMPORAL SCREENSHOT GATE PASS (moving-camera samples, large transient reversals only)')


if __name__ == '__main__':
    if len(sys.argv) == 2 and sys.argv[1] == '--self-test':
        selftest()
        print('DS temporal synthetic regression: PASS')
    elif len(sys.argv) == 2:
        main(Path(sys.argv[1]))
    else:
        raise SystemExit('usage: ds_temporal_flicker.py <visual-atlas-outdir> | --self-test')
