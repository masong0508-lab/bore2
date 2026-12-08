> Fix worker report before root integration. The guard harness is now retained as `check-fixture-guards.py` in this directory; run `PYTHONDONTWRITEBYTECODE=1 python3 docs/android-ai/2026-12-08/check-fixture-guards.py` from the repository root. Its root path is derived from its location.

# Android resident planning — final review fixes

Applied one consolidated fix wave on integrated local HEAD `7dbbc99`, based
on the planning spec and the existing feature/native fixture reports.
No commits or pushes were made.

## Changed files

- `ports/android/test/emulator_ai_planning.py`
- `ports/android/test/emulator_ai.py`
- `ports/android/app/src/main/java/com/bore2/game/MainActivity.java`
- This report.

## Fixes

Both Python fixtures reject `sys.flags.optimize` at module startup with an
explicit `RuntimeError`, before argument handling, fixture compilation,
output creation, or imports of the emulator utilities. The message is:

```
AI fixtures require assertions; run Python without -O/-OO and unset PYTHONOPTIMIZE
```

Both emulator gates now use an unconditional `if` and `RuntimeError` instead
of an assertion. Only `ro.kernel.qemu` equal to `1` after stripping whitespace
permits rotation, APK access, or fixture seeding. The household predecessor
now sets `native_runtime_executed` inside `run_native`, after the guard and
rotation, matching the planning fixture's placement. A nonemulator refusal
therefore also skips its failure screenshot/logcat calls. All existing
behavioral assertions, fixture values, and UI expectations are unchanged.

The main life-status summary now calls `meetupConversationMinute(meetup)`
when rendering an active plan. It retains the resident, Today/Tomorrow, and
booked start time. It appends `Chat at HH:MM` for a later ready minute or
`Chat unavailable this window` when the current contact budget leaves no
eligible arrival. This uses the same read-only readiness helper as the
existing plan detail. No plan, contact, costs, rewards, or other state changes
were added.

## Focused refusal verification

Command, exit 0:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 /tmp/bore-planning-final-checks/check_fixture_guards.py
```

The temporary harness stubs emulator imports and all device operations. It
also rejects any subprocess work during startup checks. For planning startup
it supplies an already-imported constants provider, so the predecessor's
guard cannot hide a missing guard in the planning script. No real device was
attached or called.

The 16 optimized startup cases cover both scripts, each with host-only and
native CLI arguments, under `python -O`, `python -OO`, `PYTHONOPTIMIZE=1`, and
`PYTHONOPTIMIZE=2`. Every case raised the exact startup error before any
fixture/device helper import, subprocess/device work, or evidence directory
creation. Each emitted the corresponding result with:

```json
{"fixture_or_device_events": [], "evidence_created": false, "refused": true}
```

Four direct native calls cover each script with the emulated property
response `b'0\n'` and `b''`. Two additional calls exercise each script's
complete `main` failure/reporting path with a stubbed host fixture. The only
device event in every case was the stubbed read-only query:

```
adb('shell', 'getprop', 'ro.kernel.qemu')
```

No rotation, app clearing, preference writes, APK access, or diagnostic calls
occurred. Direct-call results retained `native_runtime_executed=false`; main
results also recorded `passed=false`. Exact closing output:

```
emulator_ai.py direct native response=b'0\n' PASS one read-only qemu query; no mutation; native_runtime_executed=false
emulator_ai.py direct native response=b'' PASS one read-only qemu query; no mutation; native_runtime_executed=false
emulator_ai.py main nonemulator PASS one read-only qemu query; no mutation/diagnostics; passed=false; native_runtime_executed=false
emulator_ai_planning.py direct native response=b'0\n' PASS one read-only qemu query; no mutation; native_runtime_executed=false
emulator_ai_planning.py direct native response=b'' PASS one read-only qemu query; no mutation; native_runtime_executed=false
emulator_ai_planning.py main nonemulator PASS one read-only qemu query; no mutation/diagnostics; passed=false; native_runtime_executed=false
Fixture guard matrix PASS: 16 optimized startup refusals; 4 direct nonemulator refusals; 2 main nonemulator refusals; no real device calls
```

## Normal host fixtures

Both ordinary, unoptimized CLI commands exited 0:

```sh
PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/emulator_ai_planning.py --fixture-only --output /tmp/bore-planning-final-checks/planning-host
PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/emulator_ai.py --fixture-only --output /tmp/bore-planning-final-checks/household-host > /tmp/bore-planning-final-checks/household-host.log
```

Exact planning command output:

```
warning: [options] system modules path not set in conjunction with -source 17
1 warning
Host planning fixture validated: Ben Moss [191, 173, 174, 175] 1,1234,27197933,27197932,5,615 1,1234,27197933,27197932,6,615
```

The predecessor's full successful output, including the selected fixture and
source hashes, is in `/tmp/bore-planning-final-checks/household-host.log`.
Parsing the two generated result files and fixture files produced:

```
planning-host {'fixture_validated': True, 'native_runtime_executed': False}
name: Ben Moss native_candidates_sha256: c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f
host_path: [191, 173, 174, 175] today_control: 1,1234,27197933,27197932,5,615 tomorrow_control: 1,1234,27197933,27197932,6,615
household-host {'fixture_validated': True, 'native_runtime_executed': False}
name: Ben Moss native_candidates_sha256: c1db4235a6a11a4ad2934659923564a77d14260cf9f22cb6ecf5914a2c86be8f
```

The household identity, native candidate hash, doorway path, and today and
tomorrow control plans match the retained feature evidence. The local Java
compiler still uses the existing source/target 17 fallback; exact Java 17 and
Android API compatibility remain CI checks.

`git diff --check` exited 0 with no output. Source review confirmed the
summary's single readiness query and unchanged fixture expectations.

## Verification limits

An optional temporary extracted-summary probe was attempted just before root
requested that it be skipped. Its source extraction matched an earlier
similar condition and produced an invalid standalone wrapper; compilation
failed with unresolved Android/Activity context. It did not change production
files, and supplies no application compile or runtime evidence. It was
abandoned without a retry as requested. The existing readiness tests and
upcoming real Android compilation/UI checks cover the integration instead.

No installed APK or emulator runtime pass is claimed here. The final scoped
review and exact-tree Android CI/API30/API24/API35 evidence remain root's
next steps. No residual issue in the requested fix scope is known.
