# All-port recovery and Android catch-up implementation plan

> **For agentic workers:** Use task-scoped implementation with independent review. Track completed checks here and in commit history.

**Goal:** Deliver verifiable full-content builds for all four ports, adding Android sequenced music and correcting confirmed port defects.

**Architecture:** Keep the complete recovery ancestry and original track IDs. Android consumes the existing BDM2 bank through a pure Java parser/player and a lifecycle-aware AudioTrack adapter. Dreamcast consumes the guarded PS1-format candidate bank.

**Tech stack:** C, Java 17, Android API24+, Python3, GitHub Actions, PSn00bSDK, DS tools, KallistiOS.

**Spec:** `docs/superpowers/specs/2026-11-28-all-ports-android-catchup-design.md`

## Global constraints

- Preserve saves, world size and graphics quality; retain PS1 minimum static headroom 8192 bytes.
- Start from d6d0a6c; preserve soundtrack IDs0–125 and Duck & Cover ID126.
- Normal library has53 tracks with the127 bank; archive contains IDs52–125 (74 tracks).
- No prerecorded whole-track music substitution or unrelated game redesign.
- `main` stays unchanged; candidates remain explicit until platform gates pass.

## Review focus

- Corrupt/truncated banks must reject boundedly without crashing gameplay.
- Audio focus/background/rotation must not leak workers or keep music playing.
- Rapid song changes must not play an old queued bank or write after device release.
- Reused build folders must change both bank and catalog when candidate configuration changes.
- GL setup failure must leave map controls usable and save state intact.

## Tasks

### 1. Android bank parser and sample sequencer

Files: `SequencedMusic.java`, pure-JDK music tests under `ports/android/test`.
Interface: `readCatalog(InputStream)`, `readSong(InputStream,Catalog,int)`, `newPlayer(Song,int)`, `Player.render(short[],int,int)`, diagnostics for frames/loops.

- [ ] Write and run failing synthetic bank/timing/malformed-input tests.
- [ ] Parse bounded BDM2, decode instruments at song load, mix ten voices without per-render allocation.
- [ ] Verify timing, loops, chunk-size equivalence, mute, all127 real tracks and existing mobile tests.

### 2. Android Toukebox, lifecycle and package

Files: `MusicLibrary.java`, `SoundtrackPlayer.java`, `MainActivity.java`, Android build configuration, package preparation/verifier, emulator music tests.

- [ ] Test stable normal/archive mapping and next/previous wrap against126/127 banks.
- [ ] Add Toukebox with accessible selection, previous/next, pause, archive and volume controls; preserve separate preferences.
- [ ] Generate126 baseline by default; accept127 only after existing preservation guards. Verify actual APK bank bytes.
- [ ] Exercise native AudioTrack progress, UI changes, volume, background/relaunch and rotation in emulator.

### 3. Android renderer failure recovery

Files: `WorldView3D.java`, a failure-state helper and tests, MainActivity callback wiring, emulator fallback test.

- [ ] Reproduce unavailable renderer state with controlled debug-only setup failure.
- [ ] Catch failures on the view's GL thread, report once on UI thread, stop drawing/picking and fall back to map.
- [ ] Prove map navigation and persisted life remain usable after failure.

### 4. Dreamcast candidate integration and controller

Files: Dreamcast Makefile, input helper and tests, Dreamcast workflow.

- [ ] Reproduce discarded analog values; fix packet ID and axes with neutral/extreme/button tests.
- [ ] Add guarded candidate bank/catalog selection and verify default→candidate→default in reused output.
- [ ] Restore native toolchain, compile candidate, verify disc bank/catalog, run available native smoke.

### 5. All-port CI and independent review

Files: soundtrack integration workflow, Android workflow, package verifier, recovery report.

- [ ] Build all four ports from the same candidate bank job and preserve source commit/bank identity.
- [ ] Retain existing PS1 memory/runtime and DS save/load gates; record coverage limits.
- [ ] Review combined changes independently, fix important findings and rerun affected gates.
- [ ] Push reviewable branch/PR, inspect exact-head CI and deliver successful build artifacts with honest limitations.
