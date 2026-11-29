# Portable Life and Connected Activities Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans. Execute the tasks and record evidence in the plan ledger.

**Goal:** Add portable Android life saves and usable activity opening waits,
and fix native outing access and trait-adjusted taxi payments.

**Architecture:** Pure Java handles the bounded backup format; an Android
controller owns picker IO and confirmation, with MainActivity lifecycle hooks.
Calendar windows flow from the existing native table into the current activity
UI. Native fixes stay in their existing pathfinding and fare paths.

**Tech Stack:** Existing Java 17/Android API24+, C/C99, Python emulator scripts,
GitHub Actions; no new runtime dependencies.

**Spec:** `docs/superpowers/specs/2026-11-29-portable-life-design.md`

## Global Constraints

- Base main `3e722d8f92f5c043c557e6015b541f863e37cf7e`; verified fast-forward only.
- Default bank126; separate full-content127, preserved IDs and staged imports.
- Existing world generations and game-save fields retained; PS1 floor8192.
- Backup file cap32768 bytes; idle player only; restore requires confirmation.
- No signing-key/secret/permission changes; music preferences excluded from life backup.
- File ownership below is exclusive until each task hands its files back.

## Review Focus

- Outgoing Activity pause must not overwrite a successful restored world.
- Failed writes can change preference memory; rollback must preserve missing and unrelated keys.
- Canceled, malformed, unsupported or oversized backups must not mutate life.
- An activity wait must revalidate station/day/identity and must not award activity rewards.
- DS non-outing sidewalk access and already-free console travel routes must retain their behavior.

## Task 1: Typed Android life backup codec

**Owner:** Android backup implementer.
**Files:** create `ports/android/app/src/main/java/com/bore2/game/LifeBackup.java`
and `ports/android/test/LifeBackupTest.java` only.
**Interfaces:** `static byte[] encode(Map<String,?> values) throws IOException`,
`static Map<String,Object> decode(byte[] bytes) throws IOException`,
`static byte[] readBounded(InputStream input) throws IOException`,
`static String[] keys()`; decoded maps are immutable copies. Validation uses
the existing AvatarStyle/LifeRules/Career contracts and current canonical fields.

- [x] Write failing round-trip and independently constructed malformed-file tests.
- [x] Implement typed fixed-order version1 encoding, UTF-8, CRC and bounded reads.
- [x] Test populated life/household/decor/appearance records, both world generations,
  max valid strings, missing/wrong type/range, invalid packed coordinates,
  interior contradictions, truncation, version/CRC/trailing data and immutability.
- [x] Run LifeBackupTest and the existing pure Java mobile suite. Record commands.

## Task 2: Activity opening hours and exact waits

**Owner:** Android gameplay implementer; MainActivity remains exclusively owned
by this task until handoff to Task 4.
**Files:** `world_bridge.c/.h`, relevant JNI field sizing if needed,
`MainActivity.java`, pure Java wait-rule helper/test if useful,
`world_bridge_test.c`, new `ports/android/test/emulator_activity_wait.py`.
**Interfaces:** Append opening/closing minute fields to the current activity
array; do not reorder existing fields. Reuse current Wait costs and commit.

- [x] Add a failing bridge/window regression against the actual shared outings.
- [x] Append real start/end hours, display them and implement guarded opening wait.
- [x] Test zero/current/closed/1/60/61-minute boundaries and stale confirmation.
- [x] Add real UI scenario: seed1234 gen9 cafe(501,414), Monday07:45 Baking
  workshop opens08:00. Cancel, then wait15, retain room/station and counters,
  then deliberately join and verify the existing $18 fee and45-minute action.
- [x] Run bridge and mobile host tests, report edited methods and hand MainActivity back.

## Task 3: Native venue access and exact taxi payment

**Owner:** Native implementer.
**Files:** DS `source/main.c`, action-spot tests and new outing smoke; shared
`src/main.c`, `src/story.c` and a small fare helper/test as needed. Root owns workflows.
**Interfaces:** Current controls/save structures remain; only outing approach
selection gains an inside-plot restriction. Fare calculation/payment is shared
by all five existing paid entry points and their price labels.

- [x] Turn both reproduced failures into targeted tests and capture red results.
- [x] Constrain only WORLD_OUT_0/1 standing cells; retain other sidewalk targets.
- [x] Apply trait-adjusted affordability/payment consistently. Test actual
  Quiet Bus Hero $18/$18, Warm Bus Hero $23/$20 denied and $23/$23 accepted,
  God Ticket $0/$0, and normal fare; no mutation on denied trips.
- [x] Add native DS sidewalk-to-venue replay for north/south cafe flags and
  native console taxi input replay or extend a suitable current harness.
- [x] Run relevant host tests and report exact CI commands needed by root.

## Task 4: Android picker, restore lifecycle and integration

**Owner:** Coordinator, after Task2 hands back MainActivity.
**Files:** new `LifeBackupFiles.java`, MainActivity hooks, new
`ports/android/test/emulator_backup.py`; `.github/workflows/build-android.yml`,
other affected workflows, Android build version/README and preservation docs.
**Interfaces:** LifeBackupFiles(Activity, SharedPreferences, Host), where Host
has `boolean idle()`, `void checkpoint()`, `void suppressWorldSaves(boolean)`
and `void reloadLife()`; `show()`, `boolean result(int,int,Intent)`, `close()`.
Checkpoint stores the complete current canonical world snapshot. MainActivity
routes picker results, guards both saveLife and onPause world writes, and closes
the helper on destruction. Activity source mutation starts only after Task2.

- [x] Add actual emulator backup/cancel/restore/cold-reload/malformed scenarios
  with real SAF paths and stored-state assertions. The transaction helper was
  tested before implementation; the complete picker replay was added during
  integration, after the controller, and remains a required device gate.
- [x] Implement user-selected create/open, bounded async stream IO, saved-life
  preview, confirmation, single world-editor commit and failure rollback.
- [x] Ensure idle/moving/indoor guard is explicit and stale callbacks are retired.
- [x] Integrate Life saves button and lifecycle guard; no private save key changes.
- [x] Bump Android to versionCode23 / `0.23-portable-life`; wire host and device
  tests into normal and reusable full-content builds; add native gates.
- [x] Run affected host suites, inspect diffs and request a fresh whole-change review.
  The review found one impossible-venue validation gap; regression tests and
  an independent recheck verified the correction before publication.
- [ ] Resolve material findings, fast-forward verified source to main, then verify
  all exact-commit workflows and inspect native/Android evidence.
- [ ] Package current binaries, all12PS1patches, preserved imports and evidence;
  verify ZIP/member hashes, save the APK and all-port bundle, and report limits.
