# Android 0.43 verification evidence

**Status: complete release audit passed for both APKs.**
The application is pinned to commit
`79b1d05024033401e5df18a3e7fd9b5cd0723aae`, tree
`bf03a71f4a13204aa66dd19f3cf910571eb01a95`.

The [release report](../../ANDROID_AI_2026-12-09_043.md) explains the behavior,
measurements and release limitations. [Release pins](release-pins.json) identify
the exact application and three CI runs. The
[final audit](release-audit.json) reports `passed: true`; its
[raw log](audit-release.log) ends with all 15 jobs and installed checks passing.

## Source and review records

- [Source review](source-review/independent-review.md): query-bound proof,
  lifecycle integration, focused regressions and source-only readiness verdict.
- [Auditor review](release-review.md): retained prior gates, new player evidence
  validation and exact reviewed helper hashes.
- [Host source manifest](host-source-manifest.json): 224 inputs, including all
  new tests and View stubs, present in the application commit.
- [Completed host log](source-review/full-host.log): 24 portable steps and exit
  zero. The separately retained interrupted log is not a passing full run.
- [Investigation and reproduction](source-review/README.md): original failures,
  snapshot parity and explicitly host-only performance measurements.
- [Portable host gate](source-review/host-gate.sh),
  [extractor](source-review/generate_host_gate.py) and
  [extraction manifest](source-review/host-gate-manifest.json): exact local host
  command adaptation from the Android workflow.

The source gate can be replayed from a checkout with the pinned workflow and its
tracked fixture assets:

```sh
bash docs/android-ai/2026-12-09-043/source-review/host-gate.sh /absolute/path/to/bore2
```

The gate rejects a workflow-hash mismatch. Direct host commands preserve
workflow order and isolated step shells. Local stripped-JDK compilation targets
Java 17; Android SDK/NDK assembly and installed execution remain CI steps.

## Native evidence inputs

The [CI records](ci-records.json) contain the three workflow identities, complete
job metadata and artifact metadata. [Artifact downloads](artifact-downloads.tsv)
and [job-log index](ci-logs/index.json) identify original archive and log bytes.
Signed download URLs are not retained in these public evidence records.

Keep each original ZIP alongside its complete extracted directory:

| Local archive/directory stem | Workflow artifact |
|---|---|
| `normal-apk`, `full-apk` | `BORE2-Android-candidate` |
| `normal-render`, `full-render` | `BORE2-android-render-evidence` |
| `normal-api24`, `full-api24` | `BORE2-android-api24-page4096-evidence` |
| `normal-api35`, `full-api35` | `BORE2-android-api35-page16384-evidence` |

The normal artifacts come from run 48411930776; full-content artifacts come from
run 48411930696. Run 48411930838 supplies the two default build/coherence jobs.
Every source identity must match the pinned application. The native audit
requires all 15 jobs, both installed APKs, all original care captures, ten full
player saves and four measured compatibility runs.

## Reproduce the offline release audit

Use Python 3 with Pillow, a C compiler, Java compilation support and a Git
checkout containing the pinned application commit. Run without Python
optimization, preserving assertions. The auditor creates a temporary detached
checkout to regenerate fixtures and load production validators from that exact
source. The prior 0.40/0.42 helpers and baseline evidence remain tracked in this
repository.

```sh
python3 -B -m unittest discover \
  -s docs/android-ai/2026-12-09-043 -p 'test_audit_*.py' -v
python3 -B docs/android-ai/2026-12-09-043/audit-release.py \
  /absolute/path/to/android43-artifacts \
  --scratch /tmp/bore43-release-audit \
  --output /tmp/bore43-release-audit.json \
  --pins docs/android-ai/2026-12-09-043/release-pins.json
```

The 32 focused auditor tests include synthetic validator controls and a retained
real audio trace. Their success is distinct from installed-game evidence. The
full audit compares all extracted bytes to their original archives, package and
signer identities, committed input hashes, regenerated fixtures, complete typed
saves, trace order/timing, screenshots/UI trees and compatibility observations.

Successful-runtime preservation occurs only after the complete audit succeeds. The
preservation helper rechecks render-archive digests and selected member bytes
before retaining the native results, traces and representative captures. Full
original archives remain necessary to reproduce checks of every captured image.
The [failed first full-content attempt](failed-full-render-attempt-1/README.md)
is retained separately. Its input calibration missed the second-tap dispatch
window before sending that tap. The replacement gameplay job uses the same
source and APK. Pins explicitly require normal/default attempt 1 and full-content
attempt 2, and artifact selection uses eight exact IDs to distinguish any
repeated names across attempts. The [runtime index](runtime/index.json) records
28 retained files and their exact original-artifact provenance. Both APK hashes
and installation guidance are in the release report.
