from collections import Counter
from datetime import datetime, timezone
import gzip
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import sys
import xml.etree.ElementTree as ET
import zipfile

from PIL import Image, ImageChops

ROOT = Path('/workspace/scratch/4b6401816633')
REPO = ROOT / 'bore2'
BASE = ROOT / 'android40-builds' / 'ff67ccc' / 'platform'
OUT = Path('/tmp/bore40-platform-audit')
CI = Path('/tmp/bore40-ci')
HEAD = 'ff67ccceb963684005da2ac6c92ddd8a86fbf272'
TREE = 'fdf1cf63158d6571e718f5f218025cf9cb39328d'
NORMAL = 48224574654
CANDIDATE = 48224574671

sys.path.insert(0, str(REPO / 'test'))
sys.path.insert(0, str(REPO / 'ports/android/test'))
from emulator_log import process_log, require_healthy_app
from ps1_frame_flash import CROP, audit, local_audit

def load(path):
    return json.loads(path.read_text())

def dump(path, data):
    path.write_text(json.dumps(data, indent=2) + '\n')

def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()

def copy(label, files):
    target = OUT / label
    target.mkdir(exist_ok=True)
    for name in files:
        shutil.copyfile(BASE / label / name, target / name)
    return {name: digest(target / name) for name in files}

def artifact(run, name, label=None):
    matches = [item for item in artifact_index
               if item['workflow_run']['id'] == run and item['name'] == name]
    assert len(matches) == 1, (run, name, len(matches))
    item = matches[0]
    assert item['workflow_run']['head_sha'] == HEAD and not item['expired']
    result = {'github': item}
    if label:
        archive = BASE / (label + '.zip')
        sha = digest(archive)
        size = archive.stat().st_size
        assert item['digest'] == 'sha256:' + sha and item['size_in_bytes'] == size, item
        with zipfile.ZipFile(archive) as zipped:
            files = [member for member in zipped.infolist() if not member.is_dir()]
            for member in files:
                extracted = BASE / label / member.filename
                assert zipped.read(member) == extracted.read_bytes(), extracted
        result['local'] = {'path': str(archive), 'sha256': sha, 'bytes': size,
                           'verified_extracted_files': len(files)}
        record = OUT / (label + '-download.json')
        if record.exists():
            metadata = load(record)
            assert metadata['artifact'].get('label') == label
            assert {key: value for key, value in metadata['artifact'].items() if key != 'label'} == item
            assert metadata['verified_local_archive']['sha256'] == sha
            assert metadata['verified_local_archive']['bytes'] == size
            result['verified_at'] = metadata['verified_at']
    return result

def job_log(run, name):
    row = runs[run]
    assert row['head_sha'] == HEAD and row['head_tree'] == TREE
    assert row['source_verified'] and row['attempt'] == 1
    matches = [item for item in row['jobs'] if item['name'] == name]
    assert len(matches) == 1, (run, name, len(matches))
    job = matches[0]
    assert job['head_sha'] == HEAD and job['run_id'] == run
    assert job['status'] == 'completed' and job['conclusion'] == 'success', job
    assert all(step['conclusion'] in ('success', 'skipped') for step in job['steps']), job
    archive = log_index[str(job['id'])]
    assert archive['head_sha'] == HEAD and archive['run_id'] == run
    path = Path(archive['path'])
    assert digest(path) == archive['compressed_sha256']
    raw = gzip.decompress(path.read_bytes())
    assert hashlib.sha256(raw).hexdigest() == archive['sha256']
    lines = raw.decode().splitlines()
    assert any(line.endswith('Z ' + HEAD) for line in lines)
    return {'job': job, 'completed_log': archive}, lines

def one_line(lines, marker):
    matching = [line for line in lines if marker in line and not line.split(' ', 1)[1].startswith('\x1b')]
    assert len(matching) == 1, (marker, len(matching))
    return matching[0]

def uploaded(lines, item):
    return one_line(lines, f"Artifact {item['name']}.zip successfully finalized. Artifact ID {item['id']}")

def console():
    dsl = 'candidate-ds-outing'
    psl = 'candidate-ps1-runtime'
    ds_artifact = artifact(CANDIDATE, 'bore2_ds_full_bank_outing_native', dsl)
    ps_artifact = artifact(CANDIDATE, 'recovery-ps1-stock-runtime-evidence', psl)
    bank_artifact = artifact(CANDIDATE, 'full-content-127-bank-candidate')
    bank_dir = BASE.parent / 'candidate/bank/port-candidate'
    bank = load(bank_dir / 'port-candidate.json')
    assert digest(bank_dir / 'ds/dsmusic.bin') == bank['ds_sha256']
    assert digest(bank_dir / 'ps1/SONGS.BIN') == bank['console_sha256']
    ds = load(BASE / dsl / 'outing_results.json')
    assert (ds['result'], ds['emulator'], ds['seed']) == ('PASS', 'melonDS', 1234)
    raw_ds = (BASE / dsl / 'emulate.log').read_text()
    rows = re.findall(r'^f(\d+): ([^\r\n]+)$', raw_ds, re.M)
    assert rows
    frame, row = rows[-1]
    done, *values = map(int, row.split())
    assert done == 1 and len(values) == 40
    keys = ('clear_sidewalk', 'queued', 'wallet_queued', 'entered_plot',
            'wallet_started', 'starting_duration', 'wallet_finished', 'fun_finished')
    expected = {
        'south': (1, 1, 100, 1, 82, 540, 82, 62),
        'north': (1, 1, 100, 1, 82, 540, 82, 62),
        'wednesday': (1, 1, 100, 1, 86, 480, 86, 65),
        'tuesday': (1, 1, 100, 1, 95, 420, 95, 68),
        'thursday': (1, 1, 100, 1, 88, 480, 88, 66),
    }
    for i, (side, fields) in enumerate(expected.items()):
        assert tuple(values[8*i:8*i+8]) == fields
        assert ds['sides'][side] == dict(zip(keys, fields))
    assert ds['sides'].keys() == expected.keys()

    ps = load(BASE / psl / 'stream_motion_results.json')
    assert ps['result'] == 'PASS' and ps['issues'] == []
    assert ps['engine'] == 'DuckStation/OpenBIOS, 2 MiB, default timing; AUTO_CITY scripted movement'
    ps_log = (BASE / psl / 'emulate.log').read_text()
    assert 'Using BIOS: OpenBIOS' in ps_log and 'RAM is 2097152 bytes' in ps_log
    ps_build = (BASE / psl / 'build.log').read_text()
    assert 'out-recovery-runtime/build/content/SONGS.BIN' in ps_build
    counters = ps['final_ram_counters']
    assert (counters['state'], counters['world_zone'], counters['wsalt']) == (3, 3, 0x5eed1234)
    metrics = {'live_frames':'dbg_life_n','live_vblanks':'dbg_life_vb','window_crossings':'dbg_shifts',
               'worst_window_shift_hblanks':'dbg_shift_hb','peak_packet_bytes':'gfx_peak_bytes',
               'packet_overflow_frames_all_game_states':'dbg_pk_ovf',
               'packet_allocations_denied_all_game_states':'dbg_pk_ovf_n'}
    assert all(ps[key] == counters[source] for key, source in metrics.items())
    assert ps['window_crossings'] >= 2 and ps['live_frames'] >= 100 and ps['live_vblanks'] > 0
    assert round(60 * (ps['live_frames'] - 1) / ps['live_vblanks'], 2) == ps['mean_emulated_fps']
    shots = sorted((BASE / psl / 'shots').rglob('frame_*.png'))
    route = [int(row.split()[0]) for row in (BASE / psl / 'route.txt').read_text().splitlines()]
    bursts = [range(start, start+25) for start in range(2600, 6601, 500)]
    assert route == [tick for burst in bursts for tick in burst] and len(shots) == len(route) == 225
    scenes = {}
    for tick, path in zip(route, shots):
        with Image.open(path) as picture:
            assert picture.size == (320, 240)
            scenes[tick] = picture.convert('RGB').crop(CROP)
    recomputed = []
    for burst in bursts:
        images = [scenes[tick] for tick in burst]
        recomputed.append(dict(start=burst.start, end=burst.stop-1, **audit(images), **local_audit(images)))
    assert recomputed == ps['temporal_audit']
    assert sum(len(value['local_switch_candidates']) for value in recomputed) == ps['local_switch_candidates']
    assert sum(value['identical_adjacent_frames'] for value in recomputed) == ps['identical_adjacent_frames']
    assert all(not value['flash_candidates'] for value in recomputed)
    anchor_names = []
    for tick, colors in ps['anchor_distinct_colors'].items():
        name = f'anchor_{tick}.png'
        anchor_names.append(name)
        with Image.open(BASE / psl / name) as picture:
            assert ImageChops.difference(picture.convert('RGB').crop(CROP), scenes[int(tick)]).getbbox() is None
        assert len(set(scenes[int(tick)].get_flattened_data())) == colors >= 500
    symbol_lines = (BASE / psl / 'symbols.txt').read_text().splitlines()
    ends = [int(line.split()[0], 16) & 0x1fffffff for line in symbol_lines if line.split()[-1:] == ['_end']]
    assert len(ends) == 1
    headroom = 0x200000 - ends[0]
    assert headroom >= 16 * 1024
    memory_line = f'PS1 resident end: 0x{ends[0]:06x}; free for SDK heap and CPU stack: {headroom} bytes'
    assert (BASE / psl / 'memory.txt').read_text().strip() == memory_line

    ds_job, ds_lines = job_log(CANDIDATE, 'ds-disc')
    ps_job, ps_lines = job_log(CANDIDATE, 'ps1-runtime')
    ps_disc_job, ps_disc_lines = job_log(CANDIDATE, 'ps1-disc')
    dc_job, dc_lines = job_log(CANDIDATE, 'dreamcast-disc')
    ds_disc = artifact(CANDIDATE, 'BORE2-DS-full-content-unverified-candidate')
    ps_disc = artifact(CANDIDATE, 'BORE2-PS1-full-content-unverified-candidate')
    dc = artifact(CANDIDATE, 'BORE2-Dreamcast-full-content-candidate')
    ds_record = {'artifact': ds_artifact, 'reported_result': ds, 'raw_final_frame': int(frame),
                 'raw_result_matches': True, 'job': ds_job, 'logged': [
                     uploaded(ds_lines, ds_artifact['github']), one_line(ds_lines, 'DS OUTING PASS:'),
                     one_line(ds_lines, 'FLOW buy/save/load PASS'), one_line(ds_lines, 'FLOW job PASS'),
                     one_line(ds_lines, 'Packaged soundtrack verified: out-full-ds-outing/bore.nds ' + bank['ds_sha256'])],
                 'retained_files_sha256': copy(dsl, ['outing_results.json', 'emulate.log', 'outing.ppm'])}
    ps_record = {'artifact': ps_artifact, 'reported_result': ps, 'job': ps_job,
                 'stock_ram_bytes': 2097152, 'sdk_heap_cpu_stack_headroom_bytes': headroom,
                 'recomputed_temporal_screenshots': len(route),
                 'logged': [uploaded(ps_lines, ps_artifact['github']), one_line(ps_lines, memory_line),
                            one_line(ps_lines, 'Runtime replay candidate bank: ' + bank['console_sha256'])],
                 'retained_files_sha256': copy(psl, ['stream_motion_results.json', 'memory.txt',
                                                      'route.txt', 'emulate.log', *anchor_names])}
    return {'bank': {'artifact': bank_artifact, 'ds_sha256': bank['ds_sha256'],
                    'console_sha256': bank['console_sha256'], 'files_match_manifest': True},
            'ds_outings': ds_record, 'ps1_stock_runtime': ps_record,
            'package_log_verification': [
                {'artifact': ds_disc, 'job': ds_job, 'logged': [
                    uploaded(ds_lines, ds_disc['github']),
                    one_line(ds_lines, 'Packaged soundtrack verified: out/bore.nds ' + bank['ds_sha256'])]},
                {'artifact': ps_disc, 'job': ps_disc_job, 'logged': [
                    uploaded(ps_disc_lines, ps_disc['github']),
                    one_line(ps_disc_lines, 'Packaged soundtrack verified: build/bore2.bin ' + bank['console_sha256']),
                    one_line(ps_disc_lines, 'Packaged soundtrack verified: build/bore2_base.bin ' + bank['console_sha256'])]},
                {'artifact': dc, 'job': dc_job, 'logged': [
                    uploaded(dc_lines, dc['github']),
                    one_line(dc_lines, 'Packaged soundtrack verified: obj/bore2_dc.gdi ' + bank['console_sha256'])]}]}

def compat(run, api, label, visual):
    pages = 4096 if api == 24 else 16384
    bank = 126 if run == NORMAL else 127
    prefix = '' if run == NORMAL else 'android / '
    evidence = artifact(run, f'BORE2-android-api{api}-page{pages}-evidence', label)
    apk = artifact(run, 'BORE2-Android-candidate')
    job, lines = job_log(run, f'{prefix}API {api} / {pages}-byte pages')
    source = BASE / label
    result = load(source / 'compat-results.json')
    device = load(source / 'compat-device.json')
    assert result['result'] == 'PASS' and result['phase'] == 'complete' and 'error' not in result
    assert result['device'] == device and result['background_paused'] is True
    assert (device['expected_api'], device['api_raw'], device['api_level']) == (str(api), str(api), api)
    assert (device['expected_page_size'], device['page_size_raw'], device['page_size_bytes']) == (str(pages), str(pages), pages)
    assert device['abi'] == 'x86_64' and device['fingerprint']
    assert device['runtime_16kb_pages'] == (api == 35)
    assert device['audio_focus_api'] == ('legacy' if api == 24 else 'AudioFocusRequest')
    auxv_pages = None
    if api == 24:
        assert device['page_size_source'] == 'AT_PAGESZ in /proc/self/auxv'
        data = bytes.fromhex(device['auxv_hex'])
        pairs = list(struct.iter_unpack('<QQ', data))
        assert pairs[-1] == (0, 0) and all(tag for tag, _ in pairs[:-1])
        measured = [value for tag, value in pairs if tag == 6]
        assert measured == [4096] and 'exit status 127' in device['getconf_error']
        auxv_pages = measured[0]
    else:
        assert device['page_size_source'] == 'getconf PAGE_SIZE' and 'auxv_hex' not in device

    assert (result['bank_count'], result['archive_count']) == (bank, 74)
    assert result['pid'] > 0
    raw_music = (source / 'music-raw-1.log').read_text(errors='replace')
    music = (source / 'compat-music-logcat.txt').read_text()
    assert process_log(raw_music, 'com.bore2.game', result['pid']) == music
    require_healthy_app(music)
    assert re.findall(r'catalog count=(\d+) archive=(\d+)', music) == [(str(bank), '74')]
    assert len(re.findall('loaded track=1 name=', music)) == 1
    progress = []
    for line in music.splitlines():
        match = re.search(r'progress track=(\d+) rendered=(\d+) played=(\d+) peak=(\d+) loops=(\d+)', line)
        if match:
            track, *values = map(int, match.groups())
            assert track == 1
            progress.append((line.split()[1], values))
    focus_lines = [line for line in music.splitlines() if 'focus request source=resume result=1' in line]
    assert len(focus_lines) == 2
    focus_resume = focus_lines[-1].split()[1]
    pre_resume = [values for stamp, values in progress if stamp < focus_resume]
    post_resume = [values for stamp, values in progress if stamp > focus_resume]
    assert pre_resume[-2:] == result['initial_progress'] and post_resume[:2] == result['resumed_progress']
    for before, after in (result['initial_progress'], result['resumed_progress']):
        assert after[0] > before[0] and after[1] > before[1] > 0 and min(before[2], after[2]) > 0
    stamp_format = '%H:%M:%S.%f'
    gap = (datetime.strptime(focus_resume, stamp_format) -
           datetime.strptime(progress[-len(post_resume)-1][0], stamp_format)).total_seconds()
    assert gap >= 3.5

    captures = {}
    cropped = {}
    for name, viewport in (('compat-world', result['baseline_viewport']), ('compat-orbit', result['orbit_viewport']),
                           ('compat-resumed-world', None)):
        root = ET.parse(source / (name + '.xml'))
        assert any('Drag to orbit' in node.get('text', '') for node in root.iter('node'))
        view, = [node for node in root.iter('node')
                 if node.get('content-desc', '').startswith('San Boreas 3D neighborhood.')]
        box = [int(value) for value in re.findall(r'\d+', view.get('bounds', ''))]
        assert viewport is None or viewport == box
        with Image.open(source / (name + '.png')) as picture:
            x, y, X, Y = box
            assert 0 <= x < X <= picture.width and 0 <= y < Y <= picture.height
            cropped[name] = picture.convert('RGB').crop(box)
            bins = Counter(tuple(component//16 for component in rgb)
                           for rgb in cropped[name].resize((160, 120)).get_flattened_data())
            material_bins = sum(count >= 8 for count in bins.values())
            dominant = max(bins.values()) / (160 * 120)
            assert material_bins >= 12 and dominant < .90
            captures[name] = {'screenshot_size': list(picture.size), 'viewport': box,
                              'material_bins': material_bins, 'dominant_color_fraction': round(dominant, 4)}
    assert result['baseline_viewport'] == result['orbit_viewport']
    diff = ImageChops.difference(cropped['compat-world'], cropped['compat-orbit']).resize((160, 120))
    changed = sum(max(pixel) > 12 for pixel in diff.get_flattened_data()) / (160 * 120)
    assert changed > .04 and round(changed, 4) == result['orbit_changed_fraction']
    log_pass = one_line(lines, 'Android compatibility PASS {')
    assert json.loads(log_pass.split('Android compatibility PASS ', 1)[1]) == result
    apk_id = apk['github']['id']
    apk_hash = apk['github']['digest'].split(':', 1)[1]
    download_digest = one_line(lines, 'SHA256 digest of downloaded artifact is ' + apk_hash)
    apk_listing = one_line(lines, 'ID: ' + str(apk_id))
    install = one_line(lines, 'Performing Streamed Install')
    assert lines[lines.index(install)+1].endswith('Z Success')
    assert not (source / 'compat-failure.png').exists()

    files = ['compat-device.json', 'compat-results.json', 'compat-music-logcat.txt', 'music-raw-1.log']
    files += [name + suffix for name in captures for suffix in ('.png', '.xml')]
    return {'runtime': result, 'artifact': evidence, 'apk_bootstrap_artifact': apk, 'job': job,
            'used_raw_auxv_at_pagesz': auxv_pages, 'capture_checks': captures, 'observed_audio_quiet_seconds': gap,
            'matching_process_scoped_audio_log': True, 'visual_inspection': visual,
            'logged': [apk_listing, download_digest, install, lines[lines.index(install)+1], log_pass,
                       uploaded(lines, evidence['github'])],
            'retained_files_sha256': copy(label, files)}

artifact_index = load(CI / 'ci-artifact-index.json')['artifacts']
current = load(CI / 'ci-current.json')
assert current['source_verified'] and current['head_sha'] == HEAD and current['head_tree'] == TREE
runs = {run['id']: run for run in current['runs']}
log_index = load(CI / 'ci-log-archives.json')['archives']
observed = datetime.now(timezone.utc).isoformat()
if sys.argv[1] == 'console':
    result = console()
    dump(OUT / 'candidate-console-verification.json', result)
    print('Candidate console verified: 5 DS cases, 225 PS1 screenshots, 3 packaged-disc artifact records.')
else:
    labels = sys.argv[1:]
    changes = load(OUT / 'visual-inspection.json')
    results = {}
    for label in labels:
        api = 24 if label.endswith('24') else 35
        run = NORMAL if label.startswith('normal') else CANDIDATE
        result = compat(run, api, label, changes[label])
        dump(OUT / label / 'verification.json', result)
        results[label] = result
        print(label, 'verified', result['artifact']['github']['id'], result['runtime']['orbit_changed_fraction'])
    if len(results) == 4:
        dump(OUT / 'platform-verification.json', {
            'repository': 'masong0508-lab/bore2', 'source_commit': HEAD, 'source_tree': TREE,
            'verified_at': observed, 'compatibility': results,
            'candidate_console': load(OUT / 'candidate-console-verification.json'),
        })
