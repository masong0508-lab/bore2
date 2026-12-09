#!/usr/bin/env python3
"""Record archived API 30 render evidence with its published artifact metadata."""
import argparse
import json
from pathlib import Path
import zipfile

from audit import file_sha, require, same
from watch import state


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('kind', choices=('normal', 'candidate'))
    parser.add_argument('artifact_id', type=int)
    parser.add_argument('commit')
    parser.add_argument('archive', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    current = state()
    item = current['statuses'][args.kind]
    uploaded = [a for a in item['artifacts'] if a['id'] == args.artifact_id]
    require(len(uploaded) == 1, f"expected one indexed artifact with ID {args.artifact_id}")
    artifact = uploaded[0]
    same(args.commit, artifact['workflow_run']['head_sha'], 'render artifact source')
    same(False, artifact['expired'], 'render artifact expiration')
    digest = file_sha(args.archive)
    size = args.archive.stat().st_size
    same(artifact['digest'], 'sha256:' + digest, 'render archive SHA-256')
    same(artifact['size_in_bytes'], size, 'render archive size')
    with zipfile.ZipFile(args.archive) as archive:
        same(None, archive.testzip(), 'render archive ZIP integrity')
        entries = len(archive.infolist())
    output = {
        'observed_at': current['observed_at'],
        'artifact': artifact,
        'render_job': item['job'],
        'download': {
            'archive': str(args.archive.resolve()), 'directory': str(args.archive.with_suffix('').resolve()),
            'sha256': digest, 'bytes': size, 'entries': entries, 'verified': True,
            'method': 'GitHub Actions artifact ZIP',
        },
    }
    args.output.write_text(json.dumps(output, indent=2) + '\n')
    print(json.dumps(output['download'], indent=2))


if __name__ == '__main__':
    main()
