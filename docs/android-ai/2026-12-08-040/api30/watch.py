#!/usr/bin/env python3
"""Wait briefly for render-qa changes in the shared local CI evidence index."""
import argparse
import json
from pathlib import Path
import time

ROOT = Path('/tmp/bore40-ci')
RUNS = {48224574654: 'normal', 48224574671: 'candidate'}
NAME = 'BORE2-android-render-evidence'

def load(name):
    return json.loads((ROOT / name).read_text())

def state():
    artifacts = load('ci-artifact-index.json')
    ci = load('ci-current.json')
    statuses = {
        RUNS[run['id']]: {
            'run_status': run['status'],
            'run_conclusion': run['conclusion'],
            'job': next((job for job in run['jobs'] if job['name'].split(' / ')[-1] == 'render-qa'), None),
            'artifacts': [artifact for artifact in artifacts['artifacts']
                          if artifact['workflow_run']['id'] == run['id'] and artifact['name'] == NAME],
        }
        for run in ci['runs'] if run['id'] in RUNS
    }
    return {'observed_at': ci['observed_at'], 'statuses': statuses}

def compact(item):
    return {
        'observed_at': item['observed_at'],
        'packages': {
            name: {'run_status': pack['run_status'], 'run_conclusion': pack['run_conclusion'],
                   'job_status': pack['job']['status'] if pack['job'] else None,
                   'job_conclusion': pack['job']['conclusion'] if pack['job'] else None,
                   'artifacts': [{key: value for key, value in artifact.items()
                                  if key in {'id', 'digest', 'name', 'workflow_run', 'expired', 'size_in_bytes'}}
                                 for artifact in pack['artifacts']]}
            for name, pack in item['statuses'].items()
        }
    }

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--wait', type=int, default=0, choices=range(51), metavar='[0–50]')
    args = parser.parse_args()
    initial = item = compact(state())
    end = time.monotonic() + args.wait
    while item['packages'] == initial['packages'] and time.monotonic() < end:
        if all(data['artifacts'] for data in item['packages'].values()):
            break
        time.sleep(min(4, max(0, end - time.monotonic())))
        try:
            item = compact(state())
        except (FileNotFoundError, json.JSONDecodeError):
            continue
    print(json.dumps(item, indent=2))

if __name__ == '__main__':
    main()
