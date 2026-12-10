#!/usr/bin/env python3
"""Audit collected console evidence against one explicit published source.

Original downloaded artifacts are read only. Native verifier reruns use a
temporary copy. A candidate DC bank path is rebound in that copy only; source,
gameplay, route, RAM, image and bank values remain the archived values.
"""
from pathlib import Path
import argparse
import contextlib
import hashlib
import importlib.util
import io
import json
import os
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile


def require(value, message):
    if not value:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def digest(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def record(path):
    path = Path(path)
    return dict(bytes=path.stat().st_size, sha256=digest(path))


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result


def git_blob(a, path):
    return subprocess.check_output(['git', '-C', str(a.repo), 'show', f'{a.source}:{path}'])


def receipt_check(a, path):
    receipt = json.loads(path.read_text())
    require(receipt['source_commit'] == a.source, 'receipt source mismatch')
    archive, dest = Path(receipt['archive']), Path(receipt['destination'])
    require(record(archive) == dict(bytes=receipt['archive_bytes'], sha256=receipt['archive_sha256']), 'archive fingerprint mismatch')
    with zipfile.ZipFile(archive) as z:
        entries = [i for i in z.infolist() if not i.is_dir()]
        require(len(entries) == len({i.filename for i in entries}), 'duplicate ZIP file')
        wanted = {e['path']: e for e in receipt['members']}
        require(set(wanted) == {e.filename for e in entries}, 'ZIP/receipt file set mismatch')
        require(set(wanted) == {p.relative_to(dest).as_posix() for p in dest.rglob('*') if p.is_file()}, 'extraction file set mismatch')
        for info in entries:
            entry = wanted[info.filename]
            require(record(dest / info.filename) == dict(bytes=entry['bytes'], sha256=entry['sha256']), 'extracted file differs: ' + info.filename)
            require(info.file_size == entry['bytes'] and f'{info.CRC:08x}' == entry['zip_crc32'], 'ZIP metadata differs: ' + info.filename)
            h = hashlib.sha256()
            with z.open(info) as stream:
                for chunk in iter(lambda: stream.read(1024 * 1024), b''):
                    h.update(chunk)
            require(h.hexdigest() == entry['sha256'], 'archived file differs: ' + info.filename)
    return receipt, dest


def unique(root, name):
    found = list(root.rglob(name))
    require(len(found) == 1, f'Expected exactly one {name}: {found}')
    return found[0]


def verify_source(a, records):
    for path, expected in records.items():
        data = git_blob(a, path)
        actual = dict(bytes=len(data), sha256=sha(data))
        require(actual == expected if isinstance(expected, dict) else actual['sha256'] == expected, 'published source differs: ' + path)
    return len(records)


def verify_bank_count(path, tracks):
    data = path.read_bytes()
    require(len(data) >= 2048 and struct.unpack_from('<II', data) == (0x474e5342, tracks), 'console bank header/count mismatch')
    return data


def verify_gdi(path):
    lines = path.read_text().splitlines()
    require(lines and int(lines[0]) == len(lines) - 1, 'GDI track count mismatch')
    records, ids = {}, set()
    for line in lines[1:]:
        fields = shlex.split(line)
        require(len(fields) == 6, 'invalid GDI record')
        num, lba, kind, sector, name, offset = fields
        require(int(num) not in ids, 'duplicate GDI track')
        ids.add(int(num))
        require(int(lba) >= 0 and int(kind) in (0, 4) and int(sector) in (2048, 2352), 'invalid GDI dimensions')
        target = (path.parent / name).resolve()
        require(target.parent == path.parent.resolve() and target.is_file(), 'missing or unsafe GDI track')
        require(0 <= int(offset) < target.stat().st_size and int(offset) % int(sector) == 0, 'invalid GDI offset')
        records[name] = record(target)
    require(ids == {1, 2, 3}, 'unexpected game GDI track IDs')
    return records


def dc_build(a, receipt, original):
    source = json.loads((original / 'source-start.json').read_text())
    archived = json.loads((original / 'build_ux_results.json').read_text())
    require(source == archived['source'], 'DC source/report mismatch')
    require(source['commit'] == a.source and source['tracked_clean'] is True and source['tracked_diff_sha256'] == sha(b''), 'DC source is not clean published source')
    require(source['compile_flags'] == ['AUTO_CITY=1', 'CIT_STAND=1', 'DC_BUILD_UX_SMOKE=1'], 'DC fixture flags differ')
    verifier = module('published_dc_build_verify', a.repo / 'test/dc_build_ui_verify.py')
    require(set(source['files']) == set(verifier.SOURCE_FILES), 'DC source manifest membership differs')
    count = verify_source(a, source['files'])
    require(archived['result'] == 'PASS' and archived['bank']['song_count'] == a.tracks, 'DC result/bank mismatch')
    require(bool(source['selected_override']) == (a.tracks == 127), 'DC bank designation mismatch')
    require(record(a.bank) == record(original / 'rom/content/SONGS.BIN'), 'DC native bank differs from collected reference')
    verify_bank_count(a.bank, a.tracks)
    if a.catalog:
        require(record(a.catalog) == record(original / 'rom/content/songs.inc'), 'DC catalog differs from reference')
    for name, expected in archived['files'].items():
        require(record(original / name) == expected, 'DC retained evidence differs: ' + name)
    require(subprocess.check_output(['git', '-C', str(a.repo), 'rev-parse', 'HEAD'], text=True).strip() == a.source, 'rerun requires exact published source HEAD')
    require(not subprocess.check_output(['git', '-C', str(a.repo), 'diff', '--binary', 'HEAD']), 'rerun requires clean tracked source')
    old_env = os.environ.get('BORE_TOUKEBOX_PS1')
    try:
        with tempfile.TemporaryDirectory(prefix='dc-build-audit-', dir=a.report.parent) as temp:
            copied = Path(temp) / 'evidence'
            shutil.copytree(original, copied)
            portable = dict(source)
            if a.tracks == 127:
                bankdir = original / 'rom/content'
                portable['selected_override'] = str(bankdir.resolve())
                os.environ['BORE_TOUKEBOX_PS1'] = portable['selected_override']
                (copied / 'source-start.json').write_text(json.dumps(portable, indent=2) + '\n')
            else:
                os.environ.pop('BORE_TOUKEBOX_PS1', None)
            stdout = io.StringIO()
            with contextlib.redirect_stdout(stdout):
                verifier.verify(copied)
            a.report.with_suffix('.verifier.log').write_text(stdout.getvalue())
            regenerated = json.loads((copied / 'build_ux_results.json').read_text())
            if a.tracks == 127:
                regenerated['source']['selected_override'] = source['selected_override']
                regenerated['bank']['selected_override'] = source['selected_override']
                regenerated['files']['source-start.json'] = archived['files']['source-start.json']
            require(regenerated == archived, 'published DC verifier produced a different result')
    finally:
        if old_env is None:
            os.environ.pop('BORE_TOUKEBOX_PS1', None)
        else:
            os.environ['BORE_TOUKEBOX_PS1'] = old_env
    result = dict(published_source_files=count, published_verifier_rerun='PASS', regenerated_report_equal=True,
                  portable_candidate_bank_path_rebound=a.tracks == 127,
                  screenshots=sum(len(x) for x in archived['screenshots'].values()), ram_snapshots=6,
                  cancellation=archived['cancellation'], native_bank=archived['bank'],
                  native_elf=record(original / 'rom/bore2_dc.elf'), native_gdi=record(original / 'rom/bore2_dc.gdi'),
                  note=archived['note'])
    return result


def people(a, receipt, original):
    before = json.loads((original / 'source-start.json').read_text())
    bank = json.loads((original / 'source-bank.json').read_text())
    archived = json.loads((original / 'people_results.json').read_text())
    require(before['commit'] == bank['commit'] == archived['source_commit'] == a.source, 'People source mismatch')
    require(before['tracked_changes'] == bank['tracked_changes'] == [], 'People recorded tracked changes')
    require(before['source_sha256'] == bank['source_sha256'], 'People source changed during build')
    count = verify_source(a, bank['source_sha256'])
    require(bank['song_count'] == archived['song_count'] == a.tracks, 'People song count mismatch')
    require(bank['soundtrack_sha256'] == archived['soundtrack_sha256'] == digest(a.bank), 'People soundtrack mismatch')
    verify_bank_count(a.bank, a.tracks)
    require(bank['compile_flags'] == ['AUTO_CITY=1', 'NATIVE_PEOPLE_SMOKE=1'], 'People fixture flags mismatch')
    require(bank['packaged_soundtrack_verified'] is True and bool(bank['selected_override']) == (a.tracks == 127), 'People selected bank evidence mismatch')
    verifier = module('published_people_verify', a.repo / 'test/native_people_verify.py')
    require(set(bank['source_sha256']) == set(verifier.sources(a.repo)), 'People source membership mismatch')
    port = bank['port']
    with tempfile.TemporaryDirectory(prefix='people-audit-', dir=a.report.parent) as temp:
        copied = Path(temp) / 'evidence'
        shutil.copytree(original, copied)
        route = Path(temp) / 'route'
        route.mkdir()
        verifier.prepare(port, route, a.repo)
        for name in ('route.txt', 'route.json'):
            require((route / name).read_bytes() == (original / name).read_bytes(), 'People route regeneration differs')
        stdout = io.StringIO()
        with contextlib.redirect_stdout(stdout):
            verifier.verify(port, copied)
        a.report.with_suffix('.verifier.log').write_text(stdout.getvalue())
        require((copied / 'people_results.json').read_bytes() == (original / 'people_results.json').read_bytes(), 'People result regeneration differs')
    free = None
    if port == 'ps1':
        run = subprocess.run([sys.executable, str(a.repo / 'test/ps1_stack_headroom.py'), str(original / 'symbols.txt')], text=True, capture_output=True)
        a.report.with_suffix('.memory.log').write_text(run.stdout + run.stderr)
        require(run.returncode == 0 and run.stdout == (original / 'memory.txt').read_text(), 'PS1 People memory guard differs/fails')
        free = int(re.search(r'stack: (\d+) bytes', run.stdout)[1])
    return dict(port=port, published_source_files=count, published_verifier_rerun='PASS', regenerated_report_byte_identical=True,
                route_regeneration_byte_identical=True, screenshots=len(archived['screenshots']), trace_rows=len(archived['trace']),
                ram_bytes=archived['ram_bytes'], instrumented_image_hashes=bank['image_sha256'],
                instrumented_images_exported=False, stock_ps1_fixture_free_bytes=free,
                note='People uses test-instrumented native images. Their unexported binaries cannot be rehashed offline; RAM/capture/source evidence is revalidated.')


def dc_release(a, receipt, original):
    gdi, elf = unique(original, 'bore2_dc.gdi'), unique(original, 'bore2_dc.elf')
    tracks = verify_gdi(gdi)
    bank = verify_bank_count(a.bank, a.tracks)
    sys.path.insert(0, str(a.repo / 'tools'))
    from verify_packaged_music import verify_dc
    verify_dc(bank, gdi)
    return dict(gdi=record(gdi), elf=record(elf), tracks=tracks, packaged_soundtrack_verified=True,
                gdi_path=str(gdi), elf_path=str(elf), soundtrack=record(a.bank),
                note='Playable release identity is separate from the instrumented native test image.')


def ps1_release(a, receipt, original):
    require(a.raw_receipt is not None and a.tracks == 126, 'normal PS1 audit requires raw-disc receipt')
    raw_receipt, rawroot = receipt_check(a, a.raw_receipt)
    rawpath, elf = unique(rawroot, 'bore2.bin'), unique(rawroot, 'bore2.elf')
    chd = unique(original, 'BORE2-full.chd')
    sys.path.insert(0, str(a.repo / 'tools'))
    from packs import iso_files
    from verify_packaged_music import verify_ps1
    raw = rawpath.read_bytes()
    loc, size = iso_files(raw)['SONGS.BIN']
    bank = b''.join(raw[i * 2352 + 24:i * 2352 + 2072] for i in range(loc, loc + (size + 2047) // 2048))[:size]
    require(bank == verify_bank_count(a.bank, a.tracks), 'normal PS1 packaged bank differs from selected bank')
    verify_ps1(bank, raw, chd.read_bytes())
    symbols = a.report.with_suffix('.symbols.txt')
    nm = subprocess.run(['nm', '--defined-only', '--print-size', str(elf)], text=True, capture_output=True)
    require(nm.returncode == 0, 'host nm cannot read production PS1 ELF: ' + nm.stderr)
    symbols.write_text(nm.stdout)
    guard = subprocess.run([sys.executable, str(a.repo / 'test/ps1_stack_headroom.py'), str(symbols)], capture_output=True, text=True)
    a.report.with_suffix('.memory.log').write_text(guard.stdout + guard.stderr)
    require(guard.returncode == 0, 'production PS1 memory guard failed')
    free = int(re.search(r'stack: (\d+) bytes', guard.stdout)[1])
    return dict(raw_artifact_id=raw_receipt['artifact_id'], raw_disc=record(rawpath), full_chd=record(chd),
                production_elf=record(elf), production_headroom_bytes=free, required_headroom_bytes=16384,
                packaged_soundtrack_verified=True, chd_header_matches_audited_raw=True,
                soundtrack=record(a.bank))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mode', choices=['dc-build', 'people', 'dc-release', 'ps1-release'])
    p.add_argument('--repo', type=Path, required=True)
    p.add_argument('--source', required=True)
    p.add_argument('--receipt', type=Path, required=True)
    p.add_argument('--raw-receipt', type=Path)
    p.add_argument('--bank', type=Path, required=True)
    p.add_argument('--catalog', type=Path)
    p.add_argument('--tracks', type=int, choices=[126, 127], required=True)
    p.add_argument('--report', type=Path, required=True)
    a = p.parse_args()
    a.repo = a.repo.resolve()
    require(re.fullmatch(r'[0-9a-f]{40}', a.source), 'full source commit required')
    a.report.parent.mkdir(parents=True, exist_ok=True)
    for name in ('test/dc_build_ui_verify.py', 'test/native_people_verify.py', 'test/ps1_stack_headroom.py', 'tools/verify_packaged_music.py', 'tools/packs.py', 'tools/preserve_soundtrack.py'):
        require((a.repo / name).read_bytes() == git_blob(a, name), 'local verifier differs from published source: ' + name)
    receipt, original = receipt_check(a, a.receipt)
    handlers = {'dc-build': dc_build, 'people': people, 'dc-release': dc_release, 'ps1-release': ps1_release}
    extra = handlers[a.mode](a, receipt, original)
    receipt_check(a, a.receipt)
    report = dict(result='PASS', mode=a.mode, source_commit=a.source,
                  source_tree=subprocess.check_output(['git', '-C', str(a.repo), 'rev-parse', f'{a.source}^{{tree}}'], text=True).strip(),
                  workflow_run_id=receipt['workflow_run_id'], artifact_id=receipt['artifact_id'], artifact_name=receipt['artifact_name'],
                  archive_sha256=receipt['archive_sha256'], archive_members=len(receipt['members']), song_count=a.tracks,
                  original_evidence_unchanged=True, **extra)
    a.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({k: report[k] for k in ('result', 'mode', 'artifact_id', 'artifact_name', 'song_count')}, indent=2))


if __name__ == '__main__':
    main()
