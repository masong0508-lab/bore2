# Android 0.42 evidence

The application source is `93a995ec09734a0ef6c5ad434112b86d96bc32c6`, tree `a87880ed8cd4e5189cc994bb07b07ec2371665fd`. **Release audit passed on December 9, 2026.** See the [release report](../../ANDROID_AI_2026-12-09_042.md).

## Preserved source and regression evidence

The original host logs, `host-source-manifest.json` and `code-review.md` remain unchanged. The baseline resident-map test failed with seven native map requests where two were expected. The corrected test passed 61 checks using actual Activity methods and C-generated world windows. The independent reviewer found no Critical, Important or Minor issue. The incomplete-checkout host log records the initial missing-asset setup failure; `host-gate.log` records the subsequent complete successful gate.

`audit-release.py` pins the public application commit, creates a temporary detached worktree, regenerates the installed fixtures and checks the host inputs against Git blobs. It includes all three new cache-regression inputs: `ResidentGridActivityTest.java.in`, `resident_grid_fixture.c` and `run_resident_grid_activity.py`. The reusable parsing/assertion helpers are imported from the preserved 0.40 audit; the 0.40 and 0.41 records are not rewritten.

## Release files

- `ci-records.json` identifies the three source workflows, every job/step, and the original artifacts.
- `ci-logs/` retains the eight Android bootstrap and emulator logs, compressed with gzip. The index records the hashes and sizes of the stored decoded logs and gzip files.
- `release-audit.json` records exact ZIP/APK identities, package and soundtrack checks, public signing certificates, source equivalence, regenerated fixtures, complete saves and runtime compatibility results.
- `release-audit.log` is the successful command output, including the local JDK 21 source/target warnings and final passing result. The corresponding builds used Temurin 17.0.21 in CI.
- `artifact-downloads.tsv` maps the eight `normal`/`full` artifact labels to original GitHub artifact IDs.
- `runtime/` preserves the common household fixture, both installed household result files, representative panel screenshots and text, plus a hash index. All 21 saved capture states per package are retained; complete screenshot sets are in the source artifacts.
- `audio-trace/full-api35/` retains the real delayed-focus trace and result, with an explicitly derived process-scoped background snapshot and original-file provenance. `test_audit_audio.py` and `audit-audio-regression.log` cover that trace and eight invalid mutations.

The source checkpoint's pending-runtime statements are historical. Only the later native CI results establish installed APK execution. No local emulator or adb is used or claimed by the offline audit.

## Reproduce

Requirements: Git with the pinned source commit available, a C compiler, a Java compiler/runtime supporting Java 17, Python 3, Pillow and cryptography. Full JDK 17 avoids the source/target warning emitted by the available local JDK 21. GitHub CLI is used only for the example downloads below.

From the repository root, download the original ZIP bytes and extract each artifact into its named directory:

```bash
mkdir -p /tmp/bore42-artifacts
while read -r label artifact_id; do
  gh api "repos/masong0508-lab/bore2/actions/artifacts/${artifact_id}/zip" > "/tmp/bore42-artifacts/${label}.zip"
  unzip -q "/tmp/bore42-artifacts/${label}.zip" -d "/tmp/bore42-artifacts/${label}"
done < docs/android-ai/2026-12-09-042/artifact-downloads.tsv
python3 docs/android-ai/2026-12-09-042/audit-release.py /tmp/bore42-artifacts \
  --scratch /tmp/bore42-audit --output /tmp/bore42-release-audit.json
python3 -B docs/android-ai/2026-12-09-042/test_audit_audio.py
```

The successful final line is:

```text
PASS: 15 CI jobs; both APKs; 42 care captures; four compatibility runs.
```

The auditor requires the complete expected set of 15 successful jobs. Both bootstraps must contain the exact 61-check cache regression pass and generated fixture hash. It checks the eight original artifact digests, every extracted member, both APK source/hash sidecars and binary manifests, both soundtrack payloads, native alignment, fixture source hashes and regeneration, complete typed saves, required capture files, and the API 24/35 render/audio evidence. It rejects fixture-only care evidence and checks that all captured care saves still equal their 0.41 counterparts. Certificate continuity is reported explicitly.

The public-certificate reader identifies the signer; it does not perform standalone cryptographic APK signature verification. Successful installations in CI provide separate evidence that Android accepted the exact APKs. A new certificate means the prior life should be exported before uninstalling an older build.

### Delayed audio focus in this recorded run

The full-content API 35 emulator initially denied resume, top-resumed and window-focus requests. The existing recovery then made three foreground attempts; the third gained focus, and only then did the score load and playback begin. The later foreground return gained focus directly from resume. This is the bounded recovery introduced before 0.42, not a new game-code change.

The inherited offline auditor assumed that both grants must come directly from `resume`, so its first inspection rejected this valid trace. The corrected auditor requires two foreground sessions, one actual grant in each, recognized grant sources, at most three recovery attempts per session, one score load after the startup grant, exact recorded playback progress, a matching process-scoped background snapshot and at least 3.5 seconds without audio progression. The retained-trace regression passes nine cases and rejects missing grants, audio before a grant, an unknown source, a fourth retry, a second score load, changed progress and a short quiet window. No CI gate, retry budget or application behavior was changed to obtain a pass.

Original artifacts are recorded to expire on March 9, 2027. Keep the original ZIPs if the complete package audit must be rerun after expiry. No APK or wholesale artifact archive is duplicated in this source evidence directory.

## Measurement scope

Seven-to-two is a native-map request count from the reproducible populated split-wait workload, not a handset speed or battery result. The installed emulator suites separately verify gameplay, persistence, rendering and audio against the exact release packages. Physical ARM devices, sustained play and phone frame pacing remain outside this evidence.

The coordinating reviewer visually inspected the normal API 35 `compat-world.png` and full-content API 35 `compat-orbit.png`: the neighborhood, resident actors and distinct camera viewpoint were visible, with no issue observed in those two captures. That limited image inspection supplements the independently recomputed orbit changes; it is not a full manual playthrough or frame-rate measurement.

The Household and Home care panels were also inspected in both API 30 gameplay artifacts. At the lunch checkpoint they showed Dale Dale / Neat, Lunch at Block 494, 424, relationship 60, net rent $8/day, cleanliness 67, energy 92, food 50, zero chores and one meal. All four panel captures fit their 320 × 640 screens with readable text and visible controls. Full saved-state assertions establish the fields hidden by the dialogs.
