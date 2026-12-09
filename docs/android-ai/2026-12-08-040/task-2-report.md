# Task 2 report — grounded contact plans, dialogue and meetup access

**Status** DONE. Base `85de1e90c221b0ae7d18ff2674a798e59374e05f`. Commit `30e07bee67942c230b41f4b3f3a2ebd24a7b101b` on `improve/android40-resident-ai`.

## Behavior and interfaces

- `ResidentAgendaText.current(ResidentSchedule.Entry entry,String place)`, `next(ResidentAgenda.Point point,int today,String place)`, `followUp(ResidentAgenda.Point point,int today,String place)`, and `call(ResidentAgenda.Point point,int today)` format the agenda. Unknown current and next routines and call opportunities have explicit unavailable copy. An unknown follow-up produces an empty string so the existing phase-specific honest fallback applies.
- The new `ResidentDialogue(int trait,int favorite,int affinity,int phase,String place,int last,boolean phone,String homePlan,String nextPlan)` overload preserves both old constructors. For `close(6,1)` a nonblank current HOME intention precedes the forecast, and the existing fallback follows it. After successful conversation commitment and the existing 30-minute time advance, `MainActivity.residentDialogue(r,phone)` rebuilds the agenda before the closing day-plan line.
- `MainActivity.residentAgenda(r)` captures the current day, weekday and terrain around the effective roommate residence when applicable. `showContactActions(r)` appends current and next routine, then a possible next phone start for non-roommates via `contacts.conversationBudget(r.key,day,m,true).minute()`. Phone enablement still comes from current conversation readiness. Viewing and dismissing contact details only queries game state. `arrangeMeetup(r)` supplies the adapter directly as `MeetupPlan.Schedule`; lot, travel and in-person budget callbacks retain their behavior.
- `LocalResidents.readyAppointment(MeetupPlan plan,ResidentSchedule.Entry person,int place,int day,int minute)` requires the exact contact, venue, day, inclusive arrival window and `MeetupPlan.available`. `LocalResidents.select(List<ResidentSchedule.Entry> present,int place,MeetupPlan plan,int day,int minute,BuildingPlan building,int currentFloor)` applies it before assigning floors or ordering. The selected roster's `venueRole(ResidentSchedule.Entry person,boolean hasActivity)` uses that same priority for the Meet role. A WORK contact in a saved ready window has their normal work floor and role.
- `LocalResidents.meetupAccess(MeetupPlan plan,ResidentSchedule.Entry person,int place,int day,int minute,int lot,boolean indoors,boolean atStation,boolean adjacent)` returns `MeetupAccess.ENTER`, `APPROACH`, `READY`, or `UNAVAILABLE`. `MainActivity.talkFromContacts(r,phone,appointment)` routes an eligible outdoor appointment through `requestVenueService(VenueRules.MEET)` and returns before topic selection. Station arrival opens the existing People here menu with the available appointment contact first. `openConversation`, topic selection and `finishDialogue` revalidate the captured appointment, local access, contact budget and energy. The completion decision is tied to the appointment validated before the contact mutation. If the plan expires, changes, or the resident becomes unavailable, the appointment conversation stops before using the budget. Existing ordinary outdoor conversations, supported indoor adjacency and open-air meetup venues retain their paths.
- Updated code/name to `40` / `0.40-resident-agendas`, Android README and the workflow's Java gate. Conversation gains, clock and need costs, skills, caps, save/backup formats, scheduler rules, soundtracks and person limits were preserved.

## Native driver UI copy

`MainActivity.agendaPlace(entry,day)` calls `NativeWorld.describe(x,y,(weekday+day-lifeDay)%7)` for WORK/LUNCH/LEISURE and takes the first segment before an exact literal ` | ` or newline via Java `.split(" \\| |\\n",2)[0]`. The raw bridge output typically starts with `NAME | SETTLEMENT / DISTRICT`. The UI preserves the name's spelling and case. HOME, SLEEP and COMMUTE never request a place label. Unit tests use title-case sample names for the pure formatter. The existing generated-terrain probe for seed 1234, generation 9 confirms uppercase `THE SLEEPY INN` at (498,432), `THE DIPPER DINER` at (499,433) and `PERK UP` at (505,434).

| UI | Exact text or expected generated case |
| --- | --- |
| Contact list and action | `Your contacts`, `Phone call` or `Local conversation`, `Call now` or `Talk here`, `Arrange a meetup`, `Back` |
| Wes working before noon | `They're at work right now.` and `Current routine: At work at THE DIPPER DINER.` |
| Earliest possible phone start wording | `Next phone opportunity: Today, 12:12. Calls require being home with enough energy.` |
| Wes next location before the hotel arrival | `Next routine: Today, 12:12 — Lunch at THE SLEEPY INN.` |
| Current commute | `Current routine: On the way somewhere.` |
| Post-call Wes 13:10 | `Today at 13:12, I'll be at work at THE DIPPER DINER.` |
| Same-place Milo noon | `Current routine: Having lunch at PERK UP.` and `Next routine: Today, 13:00 — Work at PERK UP.` |
| Missing data | `Current routine unavailable.`, `Next routine unavailable.`, `Next phone opportunity unavailable. Calls require being home with enough energy.` |
| Ready exterior appointment instruction | `Use the Meet locals station inside for this meetup.` |
| Ready interior appointment instruction away from the station/contact | `Approach your contact or use the Meet locals station for this meetup.` |
| Stale/missing contact or station | `This meetup contact is unavailable here right now.` or `This venue has no accessible station yet` |
| Station arrival and successful charge | `People here`, choose priority contact, select the topic and follow-up, then see `Meetup completed!` in the closing dialog |

The fixture's initial Wes history controls the phone date and time, so a later cooldown or full daily budget must be reflected in the forecast. Agenda strings may use `Tomorrow` in the same date position.

## RED

- `task-2-red-api.log` shows targeted Java compilation against base failing for the absent `ResidentAgendaText` and the new compatible dialogue constructor. Tests assert independently chosen time/phase strings, blank handling, privacy, intention priority, and legacy behavior.
- `task-2-red-selection.log` shows a runtime failure against base, `a ready saved plan cannot move a working contact off the work floor`. The pure fixture first passed the existing menu, adjacency, and ready free guest checks.
- `task-2-red-routing.log` shows focused compilation rejecting the missing canonical appointment predicate, station access and role interfaces before implementation.

## GREEN

- `task-2-green-focused.log` covers `ResidentAgendaTextTest`, `ResidentDialogueTest`, `LocalResidentsTest`, `HomeRoutineViewTest`, and `VenueAttendanceTest`.
- `task-2-activity-calls.py` is a narrow host evidence script in this report's directory. It compiles the actual production Activity method bodies for exterior dispatch, appointment readiness, role submission and conversation commit with seams for Android navigation, dialog and persistence. It uses real `LocalResidents`, `MeetupPlan`, `BuildingPlan`, `ContactReadiness` and `MobileContacts`. It checks the MEET service ID, missing station behavior, rejection of an outdoor commit and newly busy contact, role and priority on both floors, ordinary outside access, and exactly one successful station conversation and completion. The assertions passed in `task-2-green-caller.log`. It does not emulate views or JNI.
- `task-2-green-host.log` records all 44 Java mains from the updated workflow gate with the existing native scene boundary fixture. Frozen schedule differential remains 4,048,040 checks, digest `4c64968b07f2866d`, with crowd checksum `94d26858ac9d5209`.
- `task-2-green-production-view.log` records `python3 -B ports/android/test/run_indoor_continuity.py` on the generated room, covering identity-bound hits, stable roster, exact pause/resume, safe landing and deferred actions.

## Files and self-review

The commit contains `MainActivity.java`, `ResidentDialogue.java`, `LocalResidents.java`, the new `ResidentAgendaText.java`, `ResidentAgendaTextTest.java`, `ResidentDialogueTest.java`, `LocalResidentsTest.java`, Android `app/build.gradle` and `README.md`, and `.github/workflows/build-android.yml`. Reviewed the diff and ran `git diff --cached --check`. Working tree is clean.

No correctness concerns found in self-review. Source/target 17 checks here used the available OpenJDK 21 compiler module, which warned about the missing system module path. Temurin 17 and installed-APK evidence are subsequent gates. This commit and evidence remain local.

## Review fix round 1

Base `30e07bee67942c230b41f4b3f3a2ebd24a7b101b`. Fix commit `db1486f62d5ae9ee3ed8a539db8f26b820754338`.

The two cafe roster reads in `ports/android/test/VenueFixture.java` now pass a null appointment, fixture day 0 and their actual snapshot minutes 486 and 546. The before and after snapshots continue on ground floor 0. A repository search confirmed that all Java callers use the seven-argument selector. The fix changes only the fixture's two calls. `git diff --cached --check` passed.

RED command from the repository root:

```bash
O=$(mktemp -d /tmp/bore-android40-task2-fix1-red.XXXXXX)
java -XX:-UsePerfData -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d "$O" ports/android/test/VenueFixture.java
```

Compilation exited 1 with errors for the old selector at lines 123 and 124. The full diagnostic is in `task-2-fix1-red.log`.

GREEN commands from the repository root:

```bash
O=$(mktemp -d /tmp/bore-android40-task2-fix1-venue.XXXXXX)
python3 -B ports/android/test/emulator_ai_venue.py --fixture-only --output "$O"
python3 -B -m unittest discover -s ports/android/test -p test_emulator_ai_venue.py -v
```

The fixture compiled and validated successfully, writing `venue-fixture.json` and `venue-results.json` under `/tmp/bore-android40-task2-fix1-venue.iCPbnq`. All 16 parser tests passed. Full output is in `task-2-fix1-fixture.log` and `task-2-fix1-parser.log`. The same local JDK 21 source/target 17 warning appeared during fixture generation. Installed-APK verification remains a later gate.
