# API 30 continuity trace parser repair

Normal Android run 48115059628, job 147651944834, failed at the ordered-event assertion on checkout 2b264a1. The trace contains nine leading spaces before each decimal epoch timestamp. The prior parser anchored the first digit to column zero and returned an empty event list. The app had already produced the pause segment, including the actual Clean, dialog, frozen elapsed/cell, resume and arrival evidence. The queue and social cases did not execute in that run.

The driver's single regex change accepts zero or more horizontal spaces or tabs at the start of a timestamped line. Existing marker boundaries, resident identity, event ordering, timing, provenance and save assertions remain in use. The new unittest replays the byte-identical 740-byte API 30 trace, checks an unpadded copy and ensures stale lines on either side of the exact marker span, a different resident with the same numeric prefix, and malformed non-timestamp prefixes cannot add events.

## Verification

- Before editing the driver, `PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/test_emulator_ai_continuity.py -v` failed two of three tests. The captured trace returned `[]` against four expected records. The unpadded control passed.
- After the change, the same command reported all three tests passed. `cmp ../android38-ci-evidence/first-render/continuity-pause-logcat.txt ports/android/test/fixtures/api30-continuity-pause-logcat.txt` returned 0. SHA-256 of both raw traces is `461e79ab5027da5e9135a689c693275adb66d3c790943d04c5e094372dbe0b95`.
- Direct replay of the original artifact using the actual parser and timing checks gave 150 ms from start to pause, 3,628 ms suspended, and 813 ms active after resume for the nominal 810 ms remainder. This is analysis of the earlier run's observed pause segment only.
- `PYTHONPYCACHEPREFIX=/tmp/bore38-pycache python3 -m py_compile ports/android/test/{emulator_ai_continuity,test_emulator_ai_continuity}.py` and `git diff --check` passed.
- `PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/emulator_ai_continuity.py --fixture-only --output /tmp/bore38-ci-parser-host` passed, selecting Ben Moss and host replay [191, 173, 174, 175]. Results mark native_runtime_executed false and contain no native pass flag.

Driver SHA-256 is `21f8d4bebecf024a7af6b1fdcb3b68cb24ef35ba2385a2a421b4f5fa98d9d144`. Unit SHA-256 is `cdb0b9975dd69a682342d599dde37d17818d57839b15b9cf2c4fbdc04a5e2cea`. Fresh installed-APK execution against the corrected source remains pending.
