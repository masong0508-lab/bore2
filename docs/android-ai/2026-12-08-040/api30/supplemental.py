#!/usr/bin/env python3
"""Check the remaining API 30 result steps against the render job and extracted evidence."""
import argparse
import json
from pathlib import Path
import re
import sys

from audit import file_sha, git, read_json, require, same, sha
from watch import state


RESULTS = ('continuity', 'venue', 'agenda', 'backup', 'music', 'ai', 'planning', 'gl-failure')
PASS_FLAGS = ('passed', 'fixture_validated', 'native_runtime_executed')
GL_FLAGS = ('same_process', 'map_touch', 'travel', 'rotation', 'save_reload', 'fresh_gl_retry')
STEPS = {
    'activity_wait': ('activity-calendar-weekend.png', 'career-wait-preview.png', 'career-shift-preview.png',
                      'activity-tuesday-preview.png', 'activity-wait-preview.png', 'activity-wait-open.png'),
    'visual': tuple(f'{view}.{extension}'
                    for view in ('portrait', 'portrait-orbit', 'landscape', 'portrait-return')
                    for extension in ('png', 'xml')),
    'life': ('life-customized-character.png', 'life-decorated-home.png', 'life-home.png',
             'life-exterior-return.png', 'life-outdoor-walk.png', 'life-venue-meal.png', 'life-upstairs.png',
             'life-upgraded-home.png', 'life-career.png', 'life-wait-options.png', 'life-wait-midnight.png'),
}


def verified_fixture(directory, suite, source, commit):
    f = read_json(directory, f'{suite}-fixture.json')
    same(commit, f['source_commit'], suite + ' fixture commit')
    same(False, f['tested_sources_modified'], suite + ' dirty source flag')
    manifest = f['source_sha256']
    require(type(manifest) is dict and manifest, f'{suite}: empty fixture source hash manifest')
    for path, digest in manifest.items():
        require(path and not path.startswith('/') and all(part not in ('', '.', '..') for part in path.split('/')),
                f'{suite}: invalid source path {path!r}')
        same(sha(git(source, 'cat-file', 'blob', f'{commit}:{path}')), digest, f'{suite} source SHA-256 {path}')
    return f, len(manifest)


def check_backup(result):
    same('pass', result['status'], 'backup status')
    for key in ('cancel_export_picker', 'cancel_restore_picker', 'cancel_restore_preview',
                'reject_corrupt', 'replace_life'):
        same(True, result[key], f'backup {key}')
    for key in ('unrelated_preserved', 'music_preserved'):
        same(True, result['cold_relaunch'][key], f'backup {key}')
    export = result['export']
    require(type(export['bytes']) is int and export['bytes'] > 0 and re.fullmatch(r'[0-9a-f]{64}', export['sha256']),
            'backup export bytes or hash is missing')
    return {key: result[key] for key in ('status', 'export', 'cold_relaunch')}


def check_music(result, tracks):
    same(tracks, result['bank_count'], 'music catalog count')
    same(74, result['archive_count'], 'music archive range')
    same(126 if tracks == 127 else 51, result['public_last_id'], 'music public range')
    same(True, result['background_paused'], 'music background pause')
    same(True, result['life_save_unchanged'], 'music life state')
    for key in ('first', 'archive_first', 'archive_last', 'public_last', 'resumed', 'rotated', 'restored'):
        row = result[key]
        require(type(row) is list and len(row) == 4 and all(type(v) is int for v in row) and min(row[:3]) > 0
                and row[3] >= 0, f'music {key}: invalid AudioTrack progress row {row}')
    require(15 <= result['volume'] <= 50, 'music volume persistence check failed')
    return result


def check_ai(directory, result, source, commit):
    for key in PASS_FLAGS:
        same(True, result[key], 'household AI ' + key)
    fixture, count = verified_fixture(directory, 'ai', source, commit)
    same(fixture, result['fixture'], 'embedded household fixture')
    cases = ('neat-clean', 'urgent-meal', 'urgent-rest', 'working-away', 'cold_reload')
    for name in cases:
        same(True, result[name]['passed'], f'household AI {name}')
    return {'cases': list(cases), 'source_hashes_verified': count, 'generated_native_sha256': fixture['native_candidates_sha256']}


def check_planning(directory, result, source, commit, digest):
    for key in PASS_FLAGS:
        same(True, result[key], 'planning ' + key)
    same('30', result['android_sdk'], 'planning Android SDK')
    same(digest, result['installed_apk_sha256'], 'planning installed APK SHA-256')
    f, count = verified_fixture(directory, 'planning', source, commit)
    same(f['native_candidates_sha256'], read_json(directory, 'continuity-fixture.json')['native_candidates_sha256'],
         'planning and continuity generated fixtures')
    return {'installed_apk_sha256': digest, 'source_hashes_verified': count,
            'navigation_path': result['navigation']['path'], 'meetup_control': result['meetup']['control']}


def check_gl(directory, result):
    same(['shader', 'link', 'egl', 'surface'], [item['mode'] for item in result], 'GL forced-failure modes')
    for item in result:
        for key in GL_FLAGS:
            same(True, item[key], f'GL {item["mode"]} {key}')
    same({'mode': 'all', 'phase': 'complete'}, read_json(directory, 'gl-progress.json'), 'GL command completion')
    return result


def main():
    sys.dont_write_bytecode = True
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('package', choices=('normal', 'candidate'))
    p.add_argument('repo', type=Path)
    p.add_argument('render', type=Path)
    p.add_argument('commit')
    p.add_argument('apk_sha256')
    p.add_argument('output', type=Path)
    args = p.parse_args()
    current = state()
    job = current['statuses'][args.package]['job']
    chain = next(step for step in job['steps'] if step['name'] == 'Capture native portrait, orbit and landscape rendering')
    names = {p.name for p in args.render.iterdir() if p.is_file() and p.stat().st_size}
    expected_json = {name + '-results.json' for name in RESULTS}
    diagnostics = sorted({name for name in names if re.search(r'(?:-failure[.\-]|^timeout[.\-])', name)}
                         - {'gl-failure-results.json'})
    report = {'observed_at': current['observed_at'], 'job_id': job['id'], 'run_id': job['run_id'],
              'job_status': job['status'], 'job_conclusion': job['conclusion'], 'command_chain': chain,
              'harness_failure_files': diagnostics, 'runner_anr_dialog_captured': 'launcher-anr.xml' in names,
              'missing_result_files': sorted(expected_json - names), 'steps': {}}
    checks = {
        'backup': check_backup,
        'music': lambda data: check_music(data, 126 if args.package == 'normal' else 127),
        'ai': lambda data: check_ai(args.render, data, args.repo, args.commit),
        'planning': lambda data: check_planning(args.render, data, args.repo, args.commit, args.apk_sha256),
        'gl-failure': lambda data: check_gl(args.render, data),
    }
    for suite in RESULTS:
        filename = suite + '-results.json'
        result = report['steps'][suite] = {'filename': filename, 'status': 'missing'}
        if filename not in names:
            continue
        result['sha256'] = file_sha(args.render / filename)
        try:
            data = read_json(args.render, filename)
            if isinstance(data, dict):
                require('error' not in data, f'{suite}: {data.get("error")}')
            if suite in checks:
                result['details'] = checks[suite](data)
            else:
                for key in PASS_FLAGS:
                    same(True, data[key], suite + ' ' + key)
            result['status'] = 'pass'
        except Exception as error:
            result.update(status='fail', error=str(error))

    for suite, assets in STEPS.items():
        missing = sorted(set(assets) - names)
        report['steps'][suite] = {
            'status': 'confirmed by command chain' if not missing and chain['conclusion'] == 'success'
            else 'incomplete',
            'evidence_files': list(assets),
            'missing_files': missing,
        }
    report['passed'] = (
        job['status'] == 'completed' and job['conclusion'] == 'success' and job['head_sha'] == args.commit
        and chain['status'] == 'completed' and chain['conclusion'] == 'success'
        and not diagnostics and all(step['status'] in ('pass', 'confirmed by command chain')
                                    for step in report['steps'].values())
    )
    args.output.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': report['passed'], 'job_conclusion': report['job_conclusion'],
                      'failure_files': diagnostics, 'missing_result_files': report['missing_result_files'],
                      'results': {name: step['status'] for name, step in report['steps'].items()},
                      'errors': {name: step.get('error', step.get('missing_files'))
                                 for name, step in report['steps'].items()
                                 if step['status'] in ('fail', 'incomplete')}}, indent=2))
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    sys.exit(main())
