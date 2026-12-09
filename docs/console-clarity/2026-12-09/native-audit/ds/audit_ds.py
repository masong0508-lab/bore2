#!/usr/bin/env python3
"""Offline independent audit of published DS native evidence and release ROMs."""
from pathlib import Path
import argparse
import datetime
import hashlib
import importlib.util
import json
import re
import shutil
import struct
import subprocess
import sys
import zipfile
import zlib

BASE = Path('/workspace/scratch/afa59f52f896/console-clarity-release')
REPO = Path('/workspace/scratch/afa59f52f896/bore2')
OUT = BASE / 'native-audit/ds'
COMMIT = '079e77fbd060fd6cafd61f5c647f0455190dd775'
TREE = 'b1fa03854023f05784e248503916db9a28669e9f'
VERIFIER = 'ports/dsi/test/ds_modal_input_check.py'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def digest(path):
    return sha(path.read_bytes())


def blob(path):
    return subprocess.check_output(['git', '-C', str(REPO), 'show', f'{COMMIT}:{path}'])


def save(path, data):
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + '\n')


def receipt(path):
    artifact_id = int(path.name.split('-', 1)[0])
    rc = json.loads((BASE / 'ci/receipts' / f'{artifact_id}.json').read_text())
    md = json.loads((BASE / 'ci/artifact-metadata' / f'{artifact_id}.json').read_text())
    selection = json.loads((BASE / 'ci/selection.json').read_text())
    require(rc['source_commit'] == md['workflow_run']['head_sha'] == selection['source_commit'] == COMMIT,
            'receipt/metadata/source commit mismatch')
    require(selection['source_tree'] == TREE, 'selection tree mismatch')
    require(md['id'] == rc['artifact_id'] == artifact_id, 'artifact ID mismatch')
    require(md['name'] == rc['artifact_name'], 'artifact name mismatch')
    require(rc['workflow_run_id'] == md['workflow_run']['id'], 'workflow run ID mismatch')
    expected_run = [run for run in selection['runs'] if run['id'] == rc['workflow_run_id']]
    require(len(expected_run) == 1 and expected_run[0]['head_sha'] == COMMIT,
            'artifact not attached to selected exact-source run')
    archive = Path(rc['archive'])
    require(archive.stat().st_size == rc['archive_bytes'] == md['size_in_bytes'], 'archive size mismatch')
    archive_hash = digest(archive)
    require(archive_hash == rc['archive_sha256'] == md['digest'].removeprefix('sha256:'), 'archive hash mismatch')
    members = {member['path']: member for member in rc['members']}
    actual = {str(p.relative_to(path)) for p in path.rglob('*') if p.is_file()}
    require(actual == set(members), 'extracted artifact member set differs from receipt')
    with zipfile.ZipFile(archive) as package:
        zipmembers = {entry.filename: entry for entry in package.infolist() if not entry.is_dir()}
        require(set(zipmembers) == set(members), 'ZIP member set differs from receipt')
        for name, member in members.items():
            data = (path / name).read_bytes()
            require(len(data) == member['bytes'], f'member size mismatch: {name}')
            require(sha(data) == member['sha256'], f'member digest mismatch: {name}')
            require(f'{zlib.crc32(data):08x}' == member['zip_crc32'], f'member CRC mismatch: {name}')
            require(package.read(name) == data, f'extracted bytes differ from ZIP: {name}')
    return rc, md, expected_run[0], members


def audit(path, variant):
    OUT.mkdir(parents=True, exist_ok=True)
    git_tree = subprocess.check_output(['git', '-C', str(REPO), 'rev-parse', f'{COMMIT}^{{tree}}'], text=True).strip()
    require(git_tree == TREE, 'published Git tree mismatch')
    rc, md, run, members = receipt(path)
    expected_count = 126 if variant == 'normal' else 127
    expected_name = 'bore2_ds_modal_input_native' if variant == 'normal' else 'bore2_ds_full_bank_modal_input_native'
    expected_workflow = '.github/workflows/build-ds.yml' if variant == 'normal' else '.github/workflows/toukebox-integration.yml'
    require(rc['artifact_name'] == expected_name and run['path'] == expected_workflow, 'wrong variant artifact/workflow')
    manifest = json.loads((path / 'manifest.json').read_text())
    require(manifest['commit'] == COMMIT and manifest['tracked_worktree_status'] == '', 'native build source not clean/published')
    require(manifest['bank_tracks'] == expected_count, 'native bank count differs from requested variant')
    source_hashes = {}
    for name, wanted in manifest['source_sha256'].items():
        actual = sha(blob(name))
        require(actual == wanted, f'published source mismatch: {name}')
        source_hashes[name] = actual
    required_sources = {VERIFIER, 'ports/dsi/source/main.c', 'ports/dsi/test/ds_modal_input_smoke.sh',
                        'ports/dsi/test/ds_modal_input_test.py', 'tools/dsemu/run.cpp'}
    require(set(source_hashes) == required_sources, 'unexpected native source manifest coverage')
    require(digest(path / 'dsrun') == manifest['runner_sha256'], 'archived runner does not match recorded runner')

    published = OUT / 'published/ports/dsi/test/ds_modal_input_check.py'
    published.parent.mkdir(parents=True, exist_ok=True)
    published.write_bytes(blob(VERIFIER))
    spec = importlib.util.spec_from_file_location('published_ds_modal_verifier', published)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    require(manifest['input_route'] == module.ROUTE == (path / 'route.txt').read_text().strip(), 'native route mismatch')
    require(manifest['screenshots'] == list(module.SHOTS), 'native screenshot schedule differs from published script')
    require(manifest['ram_frames'] == list(module.RAM_FRAMES), 'native RAM schedule differs from published script')
    require(manifest['fields'] == list(module.FIELDS), 'native symbol field list differs from published script')
    require((path / 'shots.txt').read_text().strip() == ','.join(map(str, module.SHOTS)), 'shots.txt mismatch')
    require((path / 'ram-frames.txt').read_text().strip() == ','.join(map(str, module.RAM_FRAMES)), 'ram-frames.txt mismatch')
    symbol_map = module.symbols(path / 'symbols.txt')
    expected_addresses = {name: f'{symbol_map[name]:08x}' for name in module.FIELDS}
    require(manifest['symbol_addresses'] == expected_addresses, 'manifest symbol map differs from archived nm output')
    require((path / 'dbgmem.txt').read_text().strip() == ','.join(expected_addresses.values()), 'DBGMEM address schedule mismatch')

    isolated = OUT / variant
    copied = isolated / 'modal-input'
    if copied.exists():
        shutil.rmtree(copied)
    copied.parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(path, copied)
    completed = subprocess.run([sys.executable, str(published), 'verify', str(isolated)], text=True, capture_output=True)
    (isolated / 'verifier-rerun.log').write_text(completed.stdout + completed.stderr)
    require(completed.returncode == 0, 'published verifier failed on isolated artifact copy: ' + completed.stdout + completed.stderr)
    generated = json.loads((copied / 'results.json').read_text())
    original = json.loads((path / 'results.json').read_text())
    require(generated == original and (copied / 'results.json').read_bytes() == (path / 'results.json').read_bytes(),
            'regenerated result report differs from original')
    require((copied / 'states.json').read_bytes() == (path / 'states.json').read_bytes(), 'regenerated states differ from original')
    require(generated['passed'] and all(check['passed'] for check in generated['checks']), 'native report contains a failure')
    capture_hashes = {}
    for frame in module.SHOTS:
        name = f'modal_{frame}.png'
        require((copied / name).read_bytes() == (path / name).read_bytes(), f'regenerated PNG differs: {name}')
        capture_hashes[name] = digest(path / name)
    ppm_hashes = {entry['ppm']: digest(path / entry['ppm']) for entry in generated['screenshots']}
    require(all(ppm_hashes[entry['ppm']] == entry['sha256'] for entry in generated['screenshots']), 'screenshot report hashes mismatch')
    ram_hashes = {f'ram_{frame}.bin': digest(path / f'ram_{frame}.bin') for frame in module.RAM_FRAMES}
    states = json.loads((path / 'states.json').read_text())
    report = {
        'status': 'PASS_NATIVE_EVIDENCE_ROM_LINK_PENDING',
        'source_commit': COMMIT, 'source_tree': TREE, 'variant': variant,
        'artifact_id': rc['artifact_id'], 'artifact_name': rc['artifact_name'], 'workflow_run_id': rc['workflow_run_id'],
        'workflow_path': run['path'], 'workflow_url': run['html_url'], 'run_attempt': run['attempt'],
        'archive_sha256': rc['archive_sha256'], 'checked_members': len(members),
        'manifest_sha256': digest(path / 'manifest.json'), 'source_sha256_verified_against_git_blobs': source_hashes,
        'verifier_sha256': digest(published), 'verifier_exit_code': completed.returncode,
        'native_acceptance_checks': len(generated['checks']), 'results_byte_identical': True, 'states_byte_identical': True,
        'regenerated_png_count': len(capture_hashes), 'regenerated_pngs_byte_identical': True,
        'screenshot_png_sha256': capture_hashes, 'screenshot_ppm_sha256': ppm_hashes, 'ram_sha256': ram_hashes,
        'runner_sha256': manifest['runner_sha256'], 'route_sha256': digest(path / 'route.txt'),
        'native_rom_sha256': manifest['rom_sha256'], 'native_elf_sha256': manifest['elf_sha256'],
        'bank_tracks': expected_count, 'bank_sha256': manifest['bank_sha256'], 'embedded_music': manifest['embedded_music'],
        'simulation_minutes': {'frame450': states['450']['minutes'], 'frame1050': states['1050']['minutes']},
        'camera_checkpoints': {frame: {key: states[frame][key] for key in ('live_yaw', 'yaw_t', 'live_pitch', 'live_dist', 'cam_drag', 'menu_open', 'jobui')}
                               for frame in ('450', '1050', '1110', '1200', '1290', '1350', '1410', '1500', '1590')},
        'limitations': ['No new emulator execution: re-verification of native CI state/RAM/screenshots.',
                        'Physical console and enhanced DSi behavior are not established.',
                        'Visual inspection is assigned to the root agent.',
                        'Delivered release ROM and embedded bank byte linkage remains pending until its artifact arrives.'],
    }
    save(OUT / f'{variant}-audit.json', report)
    print(json.dumps({key: report[key] for key in ('status', 'variant', 'artifact_id', 'checked_members', 'native_acceptance_checks', 'bank_tracks', 'native_rom_sha256')}, indent=2))


def link_rom(variant, rom):
    report_path = OUT / f'{variant}-audit.json'
    report = json.loads(report_path.read_text())
    artifact = next(parent for parent in rom.parents if parent.parent == BASE / 'ci/extracted')
    rc, md, run, members = receipt(artifact)
    require(rc['workflow_run_id'] == report['workflow_run_id'], 'release ROM comes from another workflow run')
    wanted_name = 'bore2_dsi_rom' if variant == 'normal' else 'BORE2-DS-full-content-unverified-candidate'
    require(rc['artifact_name'] == wanted_name, 'unexpected release-ROM artifact name')
    raw = rom.read_bytes()
    actual_rom_sha = sha(raw)
    require(actual_rom_sha == report['native_rom_sha256'], 'delivered release ROM bytes differ from native replay manifest')
    music = report['embedded_music']
    marker = music['marker_offset']
    require(raw[marker:marker + 4] == b'BMDA' and raw[marker + 12:marker + 16] == b'BDM.', 'delivered ROM marker missing')
    require(struct.unpack_from('<II', raw, marker + 4) == (music['bank_offset'], music['bank_bytes']), 'delivered ROM marker offset/size mismatch')
    bank = raw[music['bank_offset']:music['bank_offset'] + music['bank_bytes']]
    require(len(bank) == music['bank_bytes'], 'delivered ROM bank truncated')
    bank_sha = sha(bank)
    require(bank_sha == report['bank_sha256'], 'delivered ROM embedded bank hash mismatch')
    require(struct.unpack_from('<4sIII', bank) == (b'BDM2', report['bank_tracks'], 96, 16), 'delivered ROM bank header/count mismatch')
    elf_paths = list(artifact.rglob('bore.elf'))
    elf_verified = bool(elf_paths)
    if elf_paths:
        require(len(elf_paths) == 1 and digest(elf_paths[0]) == report['native_elf_sha256'], 'release ELF differs from native manifest')
    candidate_bank_comparison = None
    candidate_bank_receipt = None
    if variant == 'candidate':
        banks = list((BASE / 'ci/extracted').glob('*-full-content-127-bank-candidate/port-candidate/ds/dsmusic.bin'))
        require(len(banks) == 1 and banks[0].read_bytes() == bank, 'candidate ROM bank differs from candidate bank artifact')
        candidate_bank_comparison = str(banks[0])
        bank_artifact = next(parent for parent in banks[0].parents if parent.parent == BASE / 'ci/extracted')
        bank_rc, _, _, bank_members = receipt(bank_artifact)
        require(bank_rc['workflow_run_id'] == report['workflow_run_id'], 'candidate bank artifact comes from another workflow run')
        candidate_bank_receipt = {key: bank_rc[key] for key in ('artifact_id', 'artifact_name', 'workflow_run_id', 'archive_sha256')}
        candidate_bank_receipt['checked_members'] = len(bank_members)
    report['status'] = 'PASS'
    report['release_rom_link'] = {
        'artifact_id': rc['artifact_id'], 'artifact_name': rc['artifact_name'], 'workflow_run_id': rc['workflow_run_id'],
        'archive_sha256': rc['archive_sha256'], 'checked_members': len(members), 'rom_path': str(rom),
        'rom_bytes': len(raw), 'rom_sha256': actual_rom_sha, 'same_bytes_as_native_replay': True,
        'embedded_bank_bytes': len(bank), 'embedded_bank_sha256': bank_sha, 'embedded_bank_tracks': report['bank_tracks'],
        'matching_release_elf_present_and_verified': elf_verified, 'candidate_bank_artifact_byte_comparison': candidate_bank_comparison,
        'candidate_bank_artifact_receipt': candidate_bank_receipt,
    }
    report['limitations'] = [item for item in report['limitations'] if not item.startswith('Delivered release ROM')]
    elf_limit = 'Playable artifact omits ELF; native manifest/symbols identify it, but the published release ROM itself is byte-linked directly.'
    if not elf_verified and elf_limit not in report['limitations']:
        report['limitations'].append(elf_limit)
    save(report_path, report)
    print(json.dumps(report['release_rom_link'], indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('audit', 'link-rom'))
    parser.add_argument('variant', choices=('normal', 'candidate'))
    parser.add_argument('path', type=Path)
    args = parser.parse_args()
    try:
        if args.action == 'audit':
            audit(args.path.resolve(), args.variant)
        else:
            link_rom(args.variant, args.path.resolve())
    except Exception as error:
        print(f'DS AUDIT FAILURE: {error}', file=sys.stderr)
        raise
