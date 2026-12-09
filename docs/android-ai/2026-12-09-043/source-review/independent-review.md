# Independent Android 0.43 source review

**Verdict: ready to publish the reviewed source for CI.** No Critical,
Important or Minor findings. Declined-to-judge list: `[]`.

Reviewer: independent `android43_code_review` agent, with a fresh scoped
brief and read-only access. Review base:
`1c6e6dafad4a313c6d0dbaf3acd53f7510be4bf3`. Reviewed local application,
test and workflow checkpoint: `8acd60a199b4d17c979cda89b22de9318aff843a`.
The subsequent `f0bae7a04a63f5bd4bc49585b31ff022b6892eea` adds only the
host-source manifest; the reviewer confirmed no Android/workflow input changed.
The manifest was independently hash-checked by the coordinator against all 224
committed input files. Release-auditor implementation and installed execution
were outside the source-readiness verdict.

## Production findings

The snapshot row bound exactly retains homes whose Manhattan distance to the
requested square is at most `REACH`. Destination selection and every commute
waypoint enforce that same reach limit. Ordering, clipping, coverage, exclusions,
entry filtering and downstream actor sorting are retained. Relocated roommates
still use the separate lookup at their effective residence. The 25/97 operation
bounds refer to the fully residential interior fixtures; edge and exclusion cases
are checked separately.

The player pause captures segment elapsed time once, removes callbacks, freezes
the drawn position and reconstructs the start time on resume. Repeated or
overlapping availability notifications cannot charge suspended time. The
reviewer traced actual MainActivity modal, background, floor, furniture, stair,
exit, save and conversation paths. Backgrounding and room replacement preserve
cancellation; resident handoff retains its independent timing. Hidden empty
routes defer once, visible empty routes remain immediate, and stale callbacks
cannot advance a hidden route. Segment duration remains 145 ms with the existing
frame quantization. Save schema and activity accounting are unchanged.

## Evidence findings

The installed driver verifies the emulator and exact package/source identity
before resetting its fixture. It obtains both touch coordinates from one idle
UI snapshot, opens Music during a live walk, requires the actual modal and pause
trace, compares complete saves twice while paused, and requires matching resume,
valid arrival, remaining active duration and one activity's saved result. Its
timing assumptions still require the actual emulator run; a slow run must fail
instead of certifying a route that already completed.

The reviewer independently ran:

| Check | Result |
|---|---|
| Production player-view runner | PASS: 151 checks plus the original resident continuity suite |
| Player trace/save parser tests | PASS: 7 tests |
| Production snapshot operation runner | PASS: 888 checks, including 25/97 bounds |
| Diff whitespace check from the base | PASS |
| Android/workflow inputs after manifest commit | Unchanged |

Reviewed `InteriorView.java` SHA-256:
`4823449384ecb26754f34b2da4a6f21ed0221027a070ea7b96c650ea401c1d79`.
Reviewed `ResidentSchedule.java` SHA-256:
`77524b874d9b1142deeff6c9cb4c3070b47847919a3c356fd6e061f762dbe42a`.

The reviewer inspected `full-host.log` and its passing 24-step/zero-exit markers;
the interrupted earlier run was not counted. This report approves source
publication, not release delivery. The exact normal/full-content APKs, installed
player and household behavior, compatibility evidence and release audit must
pass separately.
