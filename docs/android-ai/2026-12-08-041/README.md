# Android 0.41 evidence

**Release audit passed on December 9, 2026.** The application commit is `9786fba94363f83f208318045e0ed64de75c496e`, tree `ab2e35b49d67ac892d922706b886437e9b3edf99`. The [release report](../../ANDROID_AI_2026-12-09_041.md) records installed behavior, package identities, scope and upgrade precautions.

The preserved `source-review/` directory is the original implementation checkpoint. Its whole-branch review approved source `71d56a18040855074ef1104e16bcfcd8ce43c455` with no Critical or Important findings. Its fixture-only results correctly retain `native_runtime_executed=false`; those historical files have not been relabeled. The later CI records and native results below close the outstanding release checks for the published application commit.

## Release evidence

- `ci-records.json`: retrieved workflow, job and artifact identities for all three successful runs; 15 jobs total.
- `ci-logs/`: the eight Android bootstrap and emulator job logs, gzip-compressed. `index.json` records stored-log hashes and sizes.
- `release-audit.json`: exact package and ZIP hashes, binary manifest, soundtrack, public signer identities, source verification, complete-save counts, capture hashes and compatibility results.
- `runtime/care-fixture.json`: the common 13-state fixture with its 110-file source manifest, copied byte for byte from both matching CI artifacts.
- `runtime/normal/` and `runtime/full/`: original installed care results, plus the household and home-care panel captures and text. `runtime/index.json` hashes these selected files. All 21 complete capture saves per package are retained in the results; the complete screenshot set remains in the identified CI artifacts.
- `audit-release.py`: reproducible offline auditor. It reuses the preserved 0.40 parsing and validation helpers, creates a detached worktree at the exact 0.41 application commit, and imports production assertions from that worktree. An unrelated newer working tree cannot silently become the audited source.

No APKs or full artifact archives are duplicated in this source evidence directory.

## Reproduce the audit

Requirements: Git with the pinned application commit available, a C compiler, a Java compiler/runtime supporting Java 17, Python 3, Pillow and cryptography. A full JDK 17 avoids the local JDK 21 source/target warning. No Android SDK, adb or local emulator is used by this auditor. Actual installation and native execution are evidenced by the successful CI jobs and their original results.

Download the original ZIPs and extract each into the named directory. Authenticated GitHub CLI example, from the repository root:

```bash
mkdir -p /tmp/bore41-artifacts
while read -r label artifact_id; do
  gh api "repos/masong0508-lab/bore2/actions/artifacts/${artifact_id}/zip" > "/tmp/bore41-artifacts/${label}.zip"
  unzip -q "/tmp/bore41-artifacts/${label}.zip" -d "/tmp/bore41-artifacts/${label}"
done <<'ARTIFACTS'
normal-apk 16253059560
normal-render 16254943698
normal-api24 16254093136
normal-api35 16253278774
full-apk 16254497583
full-render 16255048203
full-api24 16254602643
full-api35 16254567832
ARTIFACTS
python3 docs/android-ai/2026-12-08-041/audit-release.py /tmp/bore41-artifacts \
  --scratch /tmp/bore41-audit --output /tmp/bore41-release-audit.json
```

Expected final line:

```text
PASS: 15 CI jobs; both APKs; 42 care captures; four compatibility runs.
```

The recorded GitHub artifacts expire on March 9, 2027. Retain the original ZIPs to reproduce the entire package audit after expiry. The hashes, selected installed evidence and compressed CI logs remain in this directory.

The audit verifies ZIP digests and every extracted member; APK SHA-256 and source sidecars; actual binary manifest and bank payload; static native alignment; all 114 distinct files in the four fixture manifests; regenerated expected states; care, agenda, venue and continuity assertions; required UI capture files; and API 24/35 process-scoped render/audio evidence. It rejects fixture-only care results, missing screenshots, mismatched installed APKs and mismatched source. It also reports signer continuity explicitly. Extracting a public certificate is not a substitute for a standalone cryptographic signature verifier; the successful Android installations are separate evidence that the platforms accepted these APKs.

## Review scope

The Wait previews, household and home-care panels, reload screens and principal lunch checkpoints were visually inspected for both packages at 320 × 640. Text and controls in the relevant dialogs were readable within the screen. Every care PNG was checked for valid structure and CRCs. Hidden state is established by complete typed saves, not inferred from screenshots. These fixture captures do not measure 3D frame rate or physical-device rendering.

Both CI bootstrap jobs used Temurin 17.0.21 and passed the actual-Activity, care transition, schedule, priority and existing gameplay gates. Their logs reproduce the 3,388 versus 161,296 schedule-query workload. This is a deterministic query-count comparison under the new event semantics, not a CPU, battery or FPS benchmark.
