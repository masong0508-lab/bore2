# Android 0.40 installed runtime evidence

The [combined audit](actual-runtime-audit.md) and [machine record](actual-runtime-audit.json) cover the normal and separate candidate APKs at application commit `ff67ccceb963684005da2ac6c92ddd8a86fbf272`. All 22 new agenda screenshots were reviewed; [visual-review.json](visual-review.json) records their hashes and observations. The normal and candidate directories provide the new screenshots, UI text, fixtures, results and selected traces directly. The two original archives retain **all 189 files per package**, byte for byte.

| Archive | Artifact ID | Bytes | SHA-256 |
| --- | ---: | ---: | --- |
| [normal-render.zip](normal-render.zip) | 16248461707 | 4,335,376 | `37d16080a743916083132de4b8038abe28ccf4d09d165d8b40b7d53d3771d2ec` |
| [candidate-render.zip](candidate-render.zip) | 16249885490 | 4,331,568 | `f595bd87e13229e1e21d70899a4698047413ba89a88f942419a2f97382354cd1` |

## Repeat the offline audit

Use Python 3, C and Java tools, and a BORE 2 checkout containing the full application Git object. Obtain the corresponding APK package from its CI artifact; preserve `BORE2-Android.apk` and all adjacent sidecars. Extract one complete render ZIP into an empty directory. The helper checks the actual binary manifest, bank bytes, alignment, installed/package hashes, typed saves, UI text, source manifests and traces. It regenerates all three fixtures in a temporary checkout of the supplied application commit.

From this directory, run:

```bash
python3 -B audit.py ff67ccceb963684005da2ac6c92ddd8a86fbf272 \
  /path/to/normal-apk-package /path/to/extracted-normal-render \
  --repo /path/to/bore2 \
  --manifest-reader ./read-apk-manifest.py \
  --json-out /tmp/bore40-normal-verification.json \
  --report-out /tmp/bore40-normal-verification.md
```

Use the candidate package and render archive plus `--tracks 127` for the separate full-content candidate. The default requires 126 tracks. The helper exits unsuccessfully and records the failing stage if a required check fails. It does not accept fixture-only evidence as an installed-runtime pass.

## Provenance and scope

The original per-package verification, artifact-download and supplemental command-chain records are retained here. Their absolute paths describe the historical audit workspace; the portable paths above are for reproduction. `record-download.py`, `supplemental.py`, `watch.py` and `compile-runtime-audit.py` preserve the release audit orchestration. The source `audit.py` and `read-apk-manifest.py` are sufficient for the offline check above; the other scripts consume the recorded CI metadata and screenshot review.

The APK archive identities and terminal jobs are independently recorded in [the CI evidence](../ci/ci-report.md). [Platform evidence](../platform-audit.md) separately covers API 24/35 and the console jobs. This folder establishes the recorded API 30 x86-64 emulator behavior for the two exact APKs; it does not establish physical handset performance.
