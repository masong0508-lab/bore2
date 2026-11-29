# Portable life saves and connected activities

Base: freshly fetched GitHub `main`, `3e722d8f92f5c043c557e6015b541f863e37cf7e`.
The user requests continued improvement across all ports, with Android catching
up, preservation of previous additions, and verified direct pushes to main.
The scope below is the coordinator's implementation choice under that request.

## Android life backups

The 0.22 development APK and previously delivered 0.21 APK have different
debug signing certificates. Existing builds cannot export a life inside the
app. Add **Life saves**, offering **Export life** and **Restore life** through
Android's user-selected document picker. Files chosen outside app-private
storage remain available after uninstall. No new storage permission, signing
key, secret, account, dependency or cloud service is required.

Use a single world-save snapshot. It contains current world, location, time,
needs, finances, career, home, relationships, household, appearance and saved
view preferences. Music preferences remain separate and are not in this life
backup. A versioned `.bore2save` binary file contains the current schema's 48
integers, five booleans and seven strings, strict UTF-8 and a CRC32 checksum.
The total file is bounded to 32768 bytes. Reject unsupported versions, bad
types, bounds, packed coordinates, mutually inconsistent indoor flags,
truncation, invalid UTF-8, checksum mismatch and trailing data before any
restore. Existing domain loaders retain their world-bound record checks.

Approaches considered: a two-preference-file backup complicates durable
failure handling; raw preferences XML exposes Android persistence details
and weak typing. A typed, bounded world-only snapshot is the selected scope.
It covers life progress with one preferences commit. This does not recover
the old APK's signing key or add export to already installed older versions.

Keep the new action available only when the player is idle. Export creates a
new document and does not mutate gameplay. Reading/writing provider streams
is off the UI thread. Restoring first previews the saved character, clock,
funds and home, then requires an explicit replacement confirmation. Cancel,
invalid files and read failures do not replace the active life. Commit known
world keys together; preserve unrelated existing keys. Capture prior values
and restore them if commit reports failure. Guard outgoing Activity world
writes before committing and recreating so old onPause/saveLife cannot
overwrite the restored state. Retire stale worker callbacks on destruction.

## Android activity openings

Expose the current shared calendar's opening and closing minutes through the
Android bridge, without changing the calendar itself. Show those hours in the
existing Local activities list. For an activity opening later today within
60 minutes, offer an exact neutral wait at its real activity station or valid
outdoor venue. Reuse the existing four-need and rent preview and the existing
clock/household update once. Re-check world, venue, day, activity identity and
station before confirming. Cancel preserves state. At opening, show the
activity list; joining remains a deliberate action with its original fee,
duration and rewards. A wait never grants activity progress.

The alternative of leaving the venue to use the global Wait control preserves
the current dead end. Automatically starting the activity would combine a
time skip with a separate paid/rewarded action. The chosen approach reuses
the existing venue loop and keeps those decisions separate.

## DS outing access

The current DS action planner accepts a sidewalk destination beside a
community flag, but outing eligibility requires the Sim inside the venue's
0..12 plot. For WORLD_OUT_0/1 only, constrain the planned standing destination
to that plot. Preserve generic sidewalk access for other objects and trips,
saved flag positions and the existing pathfinder. Reproduce both north and
south edges using actual production planning functions.

## PS1 and Dreamcast taxi fares

The five paid taxi entry points check a fixed $20 before subtracting
`tr_scale(E_FARE,20)`. Actual shipped traits reproduce denied $18 rides,
accepted $23 rides with only $20, and denied free rides at $0. Use the same
calculated fare for affordability, debit and displayed price. Charge only
once on an accepted paid trip; preserve routes that already travel without
this charge. Keep hints meaningful for home/desert story routes. Add no
persistent allocation or save fields.

## Preservation and acceptance

- No soundtrack or catalog replacement: default 126, separate full-content
  127, original IDs 0–125 and Duck & Cover 126, all staged imports retained.
- Preserve world generations and existing gameplay save keys; backup schema
  is a separate portable file format, not a game-save format migration.
- Preserve all existing build/runtime gates and PS1 static floor 8192 bytes.
- Require host reproductions and exact-commit APK/native runtime evidence.
- Android device checks use the actual document picker, cancel, malformed
  rejection, confirmed replacement and a cold relaunch after restore.
- All-port releases must come from the verified new main commit, with hashes
  and limitations. Emulator checks do not claim physical-hardware performance.

References: [Android document storage](https://developer.android.com/training/data-storage/shared/documents-files)
and [preferences editor](https://developer.android.com/reference/android/content/SharedPreferences.Editor).
