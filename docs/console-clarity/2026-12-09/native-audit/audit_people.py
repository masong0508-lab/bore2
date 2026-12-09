#!/usr/bin/env python3
"""Independently audit downloaded People evidence without changing originals."""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import re
import shutil
import subprocess
import sys
import zipfile

ROOT = Path('/workspace/scratch/afa59f52f896/console-clarity-release')
REPO = ROOT.parent / 'bore2'
AUDIT = ROOT / 'native-audit'
COMMIT = '079e77fbd060fd6cafd61f5c647f0455190dd775'
TREE = 'b1fa03854023f05784e248503916db9a28669e9f'
NAMES = {
    'bore2_ps1_people_native': ('ps1', 126, 48429930463),
    'bore2_dc_people_native': ('dreamcast', 126, None),
    'bore2_ps1_full_bank_people_native': ('ps1', 127, 48429930678),
    'bore2_dc_full_bank_people_native': ('dreamcast', 127, 48429930678),
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def digest(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def git_blob(path):
    return subprocess.check_output(['git', '-C', str(REPO), 'show', f'{COMMIT}:{path}'])


def export(path):
    destination = AUDIT / 'published-source' / path
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(git_blob(path))
    return destination


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def audit_receipt(receipt):
    archive = Path(receipt['archive'])
    destination = Path(receipt['destination'])
    require(receipt['source_commit'] == COMMIT, 'receipt source differs')
    require(archive.stat().st_size == receipt['archive_bytes'], 'archive size differs')
    require(digest(archive) == receipt['archive_sha256'], 'archive SHA-256 differs')
    entries = receipt['members']
    require(len({e['path'] for e in entries}) == len(entries), 'duplicate receipt member')
    with zipfile.ZipFile(archive) as z:
        names = [i.filename for i in z.infolist() if not i.is_dir()]
        require(len(set(names)) == len(names), 'duplicate ZIP file member')
        require(set(names) == {e['path'] for e in entries}, 'ZIP and receipt member sets differ')
        for entry in entries:
            path = destination / entry['path']
            info = z.getinfo(entry['path'])
            archived = z.read(entry['path'])
            require(path.is_file(), f'missing extraction: {path}')
            require(len(archived) == path.stat().st_size == info.file_size == entry['bytes'], f'member size differs: {path}')
            require(sha(archived) == digest(path) == entry['sha256'], f'member SHA-256 differs: {path}')
            require(f'{info.CRC:08x}' == entry['zip_crc32'], f'member ZIP CRC differs: {path}')
    found = {p.relative_to(destination).as_posix() for p in destination.rglob('*') if p.is_file()}
    require(found == set(names), 'extracted file set differs from archive')
    return len(entries)


def reference_bank(count):
    references = AUDIT / 'people' / 'reference-banks'
    references.mkdir(parents=True, exist_ok=True)
    if count == 127:
        bank_root = ROOT / 'ci/extracted/16347073009-full-content-127-bank-candidate/port-candidate/ps1'
        bank, catalog = bank_root / 'SONGS.BIN', bank_root / 'songs.inc'
        n = int(re.search(r'^#define NSONGS (\d+)$', catalog.read_text(), re.M)[1])
        require(n == 127, 'candidate reference catalog count differs')
        return {'source': str(bank.relative_to(ROOT)), 'bank_sha256': digest(bank),
                'catalog_sha256': digest(catalog), 'catalog_count': n}
    raw_path = ROOT / 'ci/extracted/16347497304-bore2_disc/bore2.bin'
    packs = load_module('published_packs', export('tools/packs.py'))
    raw = raw_path.read_bytes()
    location, size = packs.iso_files(raw)['SONGS.BIN']
    bank = b''.join(raw[i * 2352 + 24:i * 2352 + 2072]
                    for i in range(location, location + (size + 2047) // 2048))[:size]
    target = references / 'normal-console-SONGS.BIN'
    target.write_bytes(bank)
    return {'source': str(raw_path.relative_to(ROOT)) + ':SONGS.BIN', 'raw_disc_sha256': sha(raw),
            'bank_sha256': sha(bank), 'bank_bytes': size,
            'catalog_count': None,
            'note': 'Baseline bank independently extracted from the collected normal release raw disc.'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('artifact_id', type=int)
    args = parser.parse_args()
    require(subprocess.check_output(['git', '-C', str(REPO), 'rev-parse', f'{COMMIT}^{{tree}}'], text=True).strip() == TREE,
            'published Git tree differs')
    receipt_path = ROOT / 'ci/receipts' / f'{args.artifact_id}.json'
    receipt = json.loads(receipt_path.read_text())
    port, count, run = NAMES[receipt['artifact_name']]
    if run is not None:
        require(receipt['workflow_run_id'] == run, 'receipt run differs')
    member_count = audit_receipt(receipt)
    original = Path(receipt['destination'])
    target = AUDIT / 'people' / str(args.artifact_id) / 'evidence-copy'
    target.parent.mkdir(parents=True, exist_ok=True)
    if target.exists():
        shutil.rmtree(target)
    shutil.copytree(original, target)
    source_start = json.loads((original / 'source-start.json').read_text())
    source_bank = json.loads((original / 'source-bank.json').read_text())
    archived_report = json.loads((original / 'people_results.json').read_text())
    require(source_start['commit'] == source_bank['commit'] == archived_report['source_commit'] == COMMIT,
            'evidence source commits differ')
    require(source_start['tracked_changes'] == source_bank['tracked_changes'] == [], 'native build recorded tracked source changes')
    require(source_start['source_sha256'] == source_bank['source_sha256'], 'source changed between build manifests')
    source_digests = source_bank['source_sha256']
    for path, expected in source_digests.items():
        require(sha(git_blob(path)) == expected, f'published source hash differs: {path}')
    require(source_bank['port'] == archived_report['port'] == port, 'port identity differs')
    require(source_bank['song_count'] == archived_report['song_count'] == count, 'selected song count differs')
    require(bool(source_bank['selected_override']) == (count == 127), 'baseline/candidate override designation differs')
    require(source_bank['compile_flags'] == ['AUTO_CITY=1', 'NATIVE_PEOPLE_SMOKE=1'], 'fixture compile flags differ')
    require(source_bank['packaged_soundtrack_verified'] is True, 'native build did not validate packaged soundtrack')
    require(source_bank['route_sha256'] == digest(original / 'route.txt'), 'recorded route SHA-256 differs')
    require(source_bank['soundtrack_sha256'] == archived_report['soundtrack_sha256'], 'manifest/report soundtrack hashes differ')
    reference = reference_bank(count)
    require(reference['bank_sha256'] == source_bank['soundtrack_sha256'], 'selected native bank differs from independent reference')
    if reference.get('catalog_sha256'):
        require(reference['catalog_sha256'] == source_bank['catalog_sha256'], 'selected candidate catalog differs')
    verifier_path = export('test/native_people_verify.py')
    verifier = load_module('published_native_people_verify', verifier_path)
    require(set(source_digests) == set(verifier.sources(REPO)), 'source manifest omits or adds an expected source path')
    generated = target.parent / 'regenerated-route'
    generated.mkdir(exist_ok=True)
    verifier.prepare(port, generated, REPO)
    for name in ('route.txt', 'route.json'):
        require((generated / name).read_bytes() == (original / name).read_bytes(), f'published route regeneration differs: {name}')
    result = subprocess.run([sys.executable, str(verifier_path), 'verify', port, str(target)], text=True, capture_output=True)
    (target.parent / 'verifier-rerun.log').write_text(result.stdout + result.stderr)
    require(result.returncode == 0, f'published verifier fails: {result.stdout}{result.stderr}')
    require((target / 'people_results.json').read_bytes() == (original / 'people_results.json').read_bytes(),
            'regenerated result bytes differ from archived result')
    require(json.loads((target / 'people_results.json').read_text()) == archived_report, 'regenerated result object differs')
    route = json.loads((original / 'route.json').read_text())
    shot_frames = []
    if port == 'ps1':
        starts = re.findall(r'GAMESTART (\d+)', (original / 'emulate.log').read_text(errors='replace'))
        require(len(starts) == 1, 'missing/ambiguous PS1 GAMESTART offset')
        for scheduled, captured in zip(route['screenshots'], archived_report['screenshots']):
            actual = int(re.search(r'frame_(\d+)\.png$', captured['image'])[1]) - 100000
            require(actual == scheduled['frame'] + int(starts[0]), 'PS1 screenshot does not match scheduled frame')
            shot_frames.append({'label': scheduled['label'], 'scheduled': scheduled['frame'], 'emulator_frame': actual})
        guard = export('test/ps1_stack_headroom.py')
        memory = subprocess.run([sys.executable, str(guard), str(original / 'symbols.txt')], capture_output=True, text=True)
        (target.parent / 'memory-rerun.log').write_text(memory.stdout + memory.stderr)
        require(memory.returncode == 0, 'stock PS1 memory guard fails')
        require(memory.stdout == (original / 'memory.txt').read_text(), 'regenerated PS1 memory result differs')
        free = int(re.search(r'stack: (\d+) bytes', memory.stdout)[1])
    else:
        free = None
        for index, (scheduled, captured) in enumerate(zip(route['screenshots'], archived_report['screenshots'])):
            actual = int(re.search(r'people_(\d+)\.ppm$', captured['image'])[1])
            # Flycast can deliver a queued shot at its next rendered frame.
            # Ensure it is captured before the next scripted pad event.
            next_pad = min((int(line.split()[0]) for line in (original / 'route.txt').read_text().splitlines()
                            if line and not line.startswith('#') and line.split()[1] != 'shot'
                            and int(line.split()[0]) > scheduled['frame']), default=route['frames'])
            require(scheduled['frame'] <= actual < next_pad, 'Dreamcast capture crosses the next input event')
            shot_frames.append({'label': scheduled['label'], 'scheduled': scheduled['frame'], 'emulator_frame': actual})
    rehashed_members = audit_receipt(receipt)
    report = {
        'result': 'PASS', 'source_commit': COMMIT, 'source_tree': TREE,
        'artifact_id': args.artifact_id, 'artifact_name': receipt['artifact_name'], 'workflow_run_id': receipt['workflow_run_id'],
        'port': port, 'song_count': count, 'archive_sha256': receipt['archive_sha256'],
        'receipt_sha256': digest(receipt_path), 'receipt_and_extraction_members_verified': member_count,
        'originals_unchanged_after_rerun': rehashed_members == member_count,
        'published_source_hashes_verified': len(source_digests), 'source_start_bank_hashes_equal': True,
        'verifier_git_blob_sha256': sha(git_blob('test/native_people_verify.py')),
        'published_verifier_exit_code': result.returncode, 'regenerated_report_byte_identical': True,
        'report_sha256': digest(original / 'people_results.json'), 'route_regeneration_byte_identical': True,
        'trace_rows': len(archived_report['trace']), 'fixture_entry': archived_report['entry'],
        'ram_bytes': archived_report['ram_bytes'], 'ram_sha256': archived_report['ram_sha256'],
        'screenshots_revalidated': len(archived_report['screenshots']), 'capture_schedule': shot_frames,
        'stock_ps1_free_bytes': free, 'stock_ps1_required_free_bytes': 16384 if port == 'ps1' else None,
        'independent_bank_reference': reference, 'selected_soundtrack_sha256': source_bank['soundtrack_sha256'],
        'selected_catalog_sha256': source_bank['catalog_sha256'],
        'instrumented_image_hashes_recorded_by_ci': source_bank['image_sha256'],
        'instrumented_images_exported_in_artifact': False,
        'scope': 'Native RAM/capture evidence independently revalidated with exact published verifier. People runs use test-instrumented images, not delivered release images. Instrumented image binary hashes are CI records; their unexported image files cannot be independently rehashed here. No physical-console or FPS conclusion.',
    }
    output = target.parent / 'audit.json'
    output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k:report[k] for k in ('result','artifact_id','artifact_name','port','song_count','published_source_hashes_verified','trace_rows','screenshots_revalidated','stock_ps1_free_bytes')}, indent=2))
    print(output)


if __name__ == '__main__':
    try:
        main()
    except Exception as exc:
        raise SystemExit(f'NATIVE PEOPLE AUDIT FAIL: {exc}') from exc
