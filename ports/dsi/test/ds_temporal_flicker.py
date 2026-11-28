#!/usr/bin/env python3
"""Detect broad isolated flashes in six-refresh native melonDS windows.

A and C must agree closely while middle frame B differs across adjacent
gameplay tiles. Adjacent-refresh candidates retain the hard gate; stride-two
candidates (one rendered frame at 30 FPS) are diagnostic until reviewed.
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
WINDOW_REFRESHES = 6


def window_triplets(start):
    for stride in (1, 2):
        for offset in range(WINDOW_REFRESHES - 2 * stride):
            yield stride, tuple(start + offset + i * stride for i in range(3))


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
    # A bad rendered frame repeated on two 60-Hz refreshes must be visible
    # to both stride-two phases, even though all adjacent triplets miss it.
    flash = bytearray(black)
    for y in range(32, 96):
        for x in range(32, 96):
            i = (y * WIDTH + x) * 3
            flash[i:i + 3] = b'\xff\xff\xff'
    repeated = (black, black, bytes(flash), bytes(flash), black, black)
    phases = list(window_triplets(0))
    assert len(phases) == 6
    assert all(not temporal_tiles(*(repeated[i] for i in frames))
               for stride, frames in phases if stride == 1)
    assert all(largest_transient_region(temporal_tiles(*(repeated[i] for i in frames))) == 16
               for stride, frames in phases if stride == 2)


def main(root):
    selftest()
    samples = []
    for mode in MODES:
        for frame in TRIPLETS:
            captured = {f: load_playfield(root / f'{mode}_{f}.ppm')
                        for f in range(frame, frame + WINDOW_REFRESHES)}
            for stride, frames in window_triplets(frame):
                a, b, c = (captured[f] for f in frames)
                unstable = temporal_tiles(a, b, c)
                cluster = largest_transient_region(unstable)
                # Either adjacent pair can repeat during 30-FPS rendering.
                motion = max(sum(x != y for x, y in zip(a, b)),
                             sum(x != y for x, y in zip(b, c)))
                motion_key = ('consecutive_changed_channels' if stride == 1
                              else 'stride_changed_channels')
                samples.append({'mode': mode, 'frames': list(frames), 'frame_stride': stride,
                                motion_key: motion,
                                'isolated_transient_tiles': len(unstable),
                                'largest_connected_transient_tiles': cluster})
                print(f'DS temporal {mode} {frames[0]}-{frames[-1]} stride {stride}: '
                      f'{motion} changed channels, {len(unstable)} transient tiles, largest region {cluster}')
    # Reject only broad one-frame reversals. Isolated changes may be legitimate
    # animation and are retained as evidence rather than silently discarded.
    adjacent = [sample for sample in samples if sample['frame_stride'] == 1]
    flagged = [sample for sample in adjacent
               if sample['largest_connected_transient_tiles'] >= 12]
    repeated_candidates = [sample for sample in samples
                           if sample['frame_stride'] == 2
                           and sample['largest_connected_transient_tiles'] >= 12]
    # Preserve the original motion requirement using distinct windows, not
    # inflated counts from overlapping comparisons of the same refreshes.
    moving_pairs = sum(sample['consecutive_changed_channels'] >= 30
                       for sample in adjacent if sample['frames'][0] in TRIPLETS)
    report = {
        'method': 'native melonDS six-refresh 16x16 gameplay tile A/B/C',
        'refreshes_per_window': WINDOW_REFRESHES,
        'large_transient_threshold_tiles': 12,
        'camera_moving_pairs': moving_pairs,
        'samples': samples,
        'large_transient_candidates': flagged,
        'stride_two_review_candidates': repeated_candidates,
        'passed': not flagged and moving_pairs >= 2,
        'limitations': 'Stride-two results are diagnostic, not gated. May miss small, recurring, or longer flashes; does not prove absence of clipping.',
    }
    (root / 'temporal_flicker_results.json').write_text(json.dumps(report, indent=2) + '\n')
    if moving_pairs < 2:
        raise SystemExit('FAIL: no verified consecutive-frame camera motion in native DS atlas')
    if flagged:
        raise SystemExit(f'FAIL: large isolated one-frame geometry flash candidates: {flagged}')
    print(f'DS stride-two review candidates: {len(repeated_candidates)}')
    print('DS TEMPORAL SCREENSHOT GATE PASS (adjacent-refresh large reversals only)')


if __name__ == '__main__':
    if len(sys.argv) == 2 and sys.argv[1] == '--self-test':
        selftest()
        print('DS temporal synthetic regression: PASS')
    elif len(sys.argv) == 2:
        main(Path(sys.argv[1]))
    else:
        raise SystemExit('usage: ds_temporal_flicker.py <visual-atlas-outdir> | --self-test')
