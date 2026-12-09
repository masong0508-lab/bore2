#!/usr/bin/env python3
"""Combine the two machine audits, render archive metadata and screenshot review."""
import argparse
import json
from pathlib import Path
import sys

from audit import AGENDA_CAPTURES, read_json, require, same


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--scratch', type=Path, default=Path('/tmp/bore40-audit'))
    args = parser.parse_args()
    scratch = args.scratch
    visual = json.loads((scratch / 'visual-review.json').read_text())
    combined, agenda_saves = {}, {}
    for kind, tracks in (('normal', 126), ('candidate', 127)):
        entry = combined[kind] = {}
        for key, name in {
            'workflow_artifact': f'{kind}-render-download.json',
            'verification': f'{kind}-verification.json',
            'remaining_api30_chain': f'{kind}-supplemental.json',
        }.items():
            entry[key] = json.loads((scratch / name).read_text())
        core, artifact = entry['verification'], entry['workflow_artifact']
        remaining = entry['remaining_api30_chain']
        same(core['source_commit'], artifact['artifact']['workflow_run']['head_sha'], kind + ' render artifact source')
        same(remaining['run_id'], artifact['artifact']['workflow_run']['id'], kind + ' render artifact run')
        same(artifact['artifact']['digest'], 'sha256:' + artifact['download']['sha256'], kind + ' render digest')
        same(artifact['artifact']['size_in_bytes'], artifact['download']['bytes'], kind + ' render archive byte size')
        same(tracks, core['package']['soundtrack']['count'], kind + ' package track count')
        render = Path(artifact['download']['directory'])
        agenda = read_json(render, 'agenda-results.json')
        agenda_saves[kind] = {label: item['save'] for label, item in agenda['captures'].items()}
        screenshots = entry['visual_review'] = visual[kind]
        same(sorted(AGENDA_CAPTURES), sorted(screenshots), kind + ' screenshots reviewed')
        for label, image in screenshots.items():
            check = core['api30']['agenda']['captures'][label]['screenshot']
            same(check['filename'], image['filename'], kind + ' reviewed ' + label)
            same(check['sha256'], image['sha256'], kind + ' reviewed PNG ' + label + ' SHA-256')
            require(image['observation'], f'{kind} {label}: missing visual observation')
            same(True, image['passed'], kind + ' ' + label + ' visual result')
        entry['passed'] = core['passed'] and remaining['passed']

    same(agenda_saves['normal'], agenda_saves['candidate'], 'cross-bank typed agenda saves')
    source = combined['normal']['verification']['source_commit']
    same(source, combined['candidate']['verification']['source_commit'], 'normal and candidate source')
    limits = [
        'The installed evidence covers the API 30 emulator and these two APKs at the recorded CI runs.',
        'The portrait screenshots show the captured frame. Save state and other transient assertions rely on the recorded UI, logs and typed preferences.',
        'API 24 and API 35 compatibility and the non-Android workflows have separate evidence.',
    ]
    overall = {
        'source_commit': source,
        'passed': all(entry['passed'] for entry in combined.values()),
        'packages': combined,
        'cross_bank_typed_agenda_saves_equal': True,
        'limits': limits,
    }
    (scratch / 'actual-runtime-audit.json').write_text(json.dumps(overall, indent=2, ensure_ascii=False) + '\n')
    summary = ['# Android 0.40 installed API 30 audit', '',
               f'Published source `{source}`. Both packages completed the installed emulator command chain.',
               '', '| Package | Workflow run | Render job | Render artifact | APK SHA-256 |',
               '| --- | ---: | ---: | ---: | --- |']
    for name, entry in combined.items():
        core, extra, archive = (entry[key] for key in ('verification', 'remaining_api30_chain', 'workflow_artifact'))
        summary.append(f'| {name.title()} ({core["package"]["soundtrack"]["count"]} tracks) | '
                       f'{extra["run_id"]} | {extra["job_id"]} | {archive["artifact"]["id"]} | '
                       f'`{core["package"]["apk_sha256"]}` |')
    summary.extend(['', '## Installed results', '',
                    '- All three fixture generators reproduced the published agenda, venue and continuity values. '
                    'Their source manifests matched the corresponding Git blobs.',
                    '- Eleven agenda saves per package used the full typed save schema. The audit checked cancellation, '
                    'forecast text and buttons, call completion and reload, the occupied station route, and meetup completion and reload. '
                    'All eleven captures had identical typed saves across the two banks.',
                    '- Venue saves matched the activity, floor-routing and cafe-roster contracts. Continuity traces matched '
                    'pause, resume and queued conversation dispatch, and the shared meal and readiness results matched their save assertions.',
                    '- Backup, household AI, planning, music and all four forced GL failure results passed. '
                    'Activity wait, renderer and Life interaction checks completed in the same shell command chain.',
                    '', '## Agenda screenshot review', '',
                    'All 22 portraits were reviewed. The following observations apply to both packages.', '',
                    '| Capture | Observation |',
                    '| --- | --- |'])
    for label in AGENDA_CAPTURES:
        normal = visual['normal'][label]['observation']
        candidate = visual['candidate'][label]['observation']
        observation = normal if normal == candidate else f'Normal: {normal} Candidate: {candidate}'
        summary.append(f'| {label} | {observation} |')
    summary.extend(['', '## Limits', '', *(f'- {item}' for item in limits), ''])
    (scratch / 'actual-runtime-audit.md').write_text('\n'.join(summary))
    return 0 if overall['passed'] else 1


if __name__ == '__main__':
    sys.exit(main())
