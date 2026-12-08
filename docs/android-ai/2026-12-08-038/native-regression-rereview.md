### Finding Verdicts

- **Unverified native APK attribution — ADDRESSED.** Native CLI mode requires `--apk` at `ports/android/test/emulator_ai_continuity.py:385`. Lines 174–182 compare APK digests and the packaged, checkout and fixture commits, reject a dirty tested tree and record `verified_packaged_commit` before the first device mutation. Lines 403–406 use the verified commit for the pass line and gate device diagnostics on verification. Fixture-only returns without invoking native verification.
- **Incomplete APK input coverage — ADDRESSED.** `ports/android/test/emulator_ai_continuity.py:36` covers the app's source sets, configuration, build workflow and soundtrack inputs. Lines 45–59 hash tracked and unignored inputs and discover shared native headers from the compiled units. Both the paths and the manifest feed the dirty comparison at line 65. This includes the two omitted native units, JNI and scene mesh, as well as CMake and the shared headers. The reported fixture manifest contains 98 input hashes.
- **Unbounded active timing and unscoped hobby goal — ADDRESSED.** `ports/android/test/emulator_ai_continuity.py:152` bounds active segments to −10/+250 milliseconds against expected device time. Lines 309–312 apply it to the two pause segments and the queue's actual start to arrival. Line 270 searches for the hobby goal after the matched arrival.

### New Breakage in the Fix Diff

None identified. The reported host checks cover provenance failures, the timing limits and marker-scoped arrival lookup. The recorded fixture result has `native_runtime_executed=false` and no pass field. No checks were rerun. Native API 30 remains pending.

### Out-of-Scope Observations

None.

### Verdict

**Fix round: All findings addressed, no new Critical or Important breakage.**
