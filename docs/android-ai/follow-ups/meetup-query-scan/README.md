# Follow-up: skip unavailable meetup search intervals

**Exploratory evidence; the candidate is unimplemented in production.** This follow-up is independent of the 0.43 release gates.

`MeetupPlan.find` samples candidate starts every 15 minutes even while `ResidentAgenda` certifies that the resident remains at home, working, sleeping or commuting. `candidate.diff` advances those unavailable candidates to the first 15-minute search point at or after the certified interval. It retains ordinary stepping for point-only schedules or malformed bounds. Free-window duration checks, route caching and conversation eligibility are unchanged.

The original scratch probe completed **5,382 cases with exact saved-offer, ordered lot/route/budget callback-trace and contact-ledger parity**. Schedule reads fell from **308,702 to 166,286 (46.1%)**. The preserved raw output is `meetup-scan-probe.log`.

The probe uses actual resident schedules over 15 native-generated windows, seven weekdays, four starting times and four travel/budget policies. Travel costs are an explicit test policy of six minutes per Manhattan block, or route rejection; they do not execute native routing or reproduce the production travel-speed rule. These are schedule-query counts, with no handset performance or native-route saving claim.

One generated case is seed 1234, resident 27656683, Monday at 07:30. Both implementations offer day 40 at 17:30, place 27722218; reads fall from 45 to 19. With today's conversation budget exhausted, the identical next-day offer takes 109 versus 50 reads. Both cases retain two route callbacks.

## Before implementing

Add an operation-bound regression for the outer search and cover:

- Certified boundaries at minutes **599, 600 and 601**, preserving 15-minute candidate alignment.
- Malformed, non-forward and out-of-day interval hints.
- The day-end bound at 1440 and the final legal meetup start.
- Generic point-only fallback, null entries and minute-sized availability gaps.

Retain existing meetup/agenda tests and exact external callback ordering. This probe is supporting investigation evidence, not the implementation regression or a release certification.

## Preserved inputs

`provenance.json` retains local commit `d92ac3d8aba3317c6ef6af338d0c77583bdfb93a` as historical measurement provenance. Replay uses published application commit `79b1d05024033401e5df18a3e7fd9b5cd0723aae`; the old local commit is not required. Independent comparisons verified byte equality for all eight Java dependencies, every exported native-fixture input and the tracked fixture archive. Applying the candidate diff to the public source reproduces the original candidate hashes. The public inputs compile successfully; this correction did not rerun the probe. Full production classes are reconstructed from Git.

## Replay in temporary files

Requirements: the published Git commit, Python 3, `patch`, gzip, tar and a Java compiler/runtime supporting Java 17. Run from the repository root. These commands reconstruct both implementations in temporary files and leave production source unchanged. They rerun the query-count probe, not an elapsed-time benchmark.

```sh
MEETUP_BASE=79b1d05024033401e5df18a3e7fd9b5cd0723aae
MEETUP_REPLAY=$(mktemp -d)
MEETUP_FOLLOWUP="$PWD/docs/android-ai/follow-ups/meetup-query-scan"
MEETUP_JAVA=ports/android/app/src/main/java
MEETUP_PACKAGE="$MEETUP_JAVA/com/bore2/game"
MEETUP_SOURCE="$MEETUP_PACKAGE/MeetupPlan.java"

git archive "$MEETUP_BASE" \
  "$MEETUP_PACKAGE/Household.java" "$MEETUP_PACKAGE/LifeRules.java" \
  "$MEETUP_PACKAGE/MeetupPlan.java" "$MEETUP_PACKAGE/MobileContacts.java" \
  "$MEETUP_PACKAGE/NeighborhoodMotion.java" "$MEETUP_PACKAGE/ResidentAgenda.java" \
  "$MEETUP_PACKAGE/ResidentDialogue.java" "$MEETUP_PACKAGE/ResidentSchedule.java" \
  | tar -x -C "$MEETUP_REPLAY"
mkdir -p "$MEETUP_REPLAY/candidate/$MEETUP_JAVA/com/bore2/game"
git show "${MEETUP_BASE}:$MEETUP_SOURCE" > "$MEETUP_REPLAY/candidate/$MEETUP_SOURCE"
patch -d "$MEETUP_REPLAY/candidate" -p1 < "$MEETUP_FOLLOWUP/candidate.diff"
python3 - "$MEETUP_REPLAY/candidate/$MEETUP_SOURCE" "$MEETUP_REPLAY/MeetupPlanCandidate.java" <<'PY'
from pathlib import Path
import sys
Path(sys.argv[2]).write_text(Path(sys.argv[1]).read_text().replace("MeetupPlan", "MeetupPlanCandidate"))
PY
git show "${MEETUP_BASE}:docs/android-ai/2026-12-09-043/source-review/scratch/native-windows.txt.gz" \
  | gzip -dc > "$MEETUP_REPLAY/native-windows.txt"
java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 \
  -sourcepath "$MEETUP_REPLAY/$MEETUP_JAVA" -d "$MEETUP_REPLAY/classes" \
  "$MEETUP_REPLAY/MeetupPlanCandidate.java" "$MEETUP_FOLLOWUP/MeetupScanProbe.java"
java -Xmx512m -cp "$MEETUP_REPLAY/classes" com.bore2.game.MeetupScanProbe \
  "$MEETUP_REPLAY/native-windows.txt"
```

A full JDK 17 installation can substitute `javac --release 17` for the compiler-module invocation.

## Regenerate the native fixture

The archived bytes came from the existing native fixture generator. To reproduce them from the same pinned source, continue with the temporary directory above; a C compiler is also required:

```sh
git archive "$MEETUP_BASE" src ports/host/shim ports/android/app/src/main/cpp \
  ports/android/test/resident_grid_fixture.c | tar -x -C "$MEETUP_REPLAY"
(
  cd "$MEETUP_REPLAY"
  cc -std=gnu11 -O2 -Iports/host/shim -Isrc -Iports/android/app/src/main/cpp \
    ports/android/test/resident_grid_fixture.c ports/android/app/src/main/cpp/world_bridge.c \
    src/bigmap.c -o native-window-generator
  ./native-window-generator > native-windows.generated.txt
  cmp native-windows.txt native-windows.generated.txt
)
```

The decoded fixture is 62,961 bytes with SHA-256 `c77607533c90370496089b6f6d061808d769bc1534cedeae831e3c281c8cd7f0`. Provenance retains its compressed identity as well.
