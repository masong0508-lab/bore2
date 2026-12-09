# 0.40 final consolidated fix wave

Read `whole-branch-review.md` beside this brief first: all four findings are the exact requirements. This is the single final fix wave, based on a4daf132104a7227cc235c283c3ee68b7622ccc7.

## Required behavior

1. Initially capture an appointment only through the canonical LocalResidents.readyAppointment predicate. A same-time/place stale WORK plan must not block an otherwise ready ordinary talk, must not confer MEET role/floor/priority, and an ordinary conversation must not complete it. Once a valid appointment has been captured, retain strict revalidation at every existing dialog and commit gate, including plan replacement/unavailability. Test both controls.
2. Withhold the new public agenda/next plan/phone forecast for the non-roommate contact whose original residence is currently leased by the player; the live world excludes that identity. Preserve the established call-button readiness policy: do not accidentally convert a previously WORK/SLEEP/COMMUTE-blocked contact into unknown-schedule/allowed. Keep the actual roommate schedule relocated to the rented residence. Test the generated before/after lease case and roommate control. Separate forecast eligibility from existing schedule/readiness lookup cleanly; no save/schema/balance policy changes.
3. Add the populated positive native summary test and missing-required-capture negative as requested by final review.
4. Correct the README previous 0.39 verification paragraph to completed, matching its linked evidence.

## Context / constraints

Repo: /workspace/scratch/4b6401816633/bore2, branch improve/android40-resident-ai. Existing untracked docs/android-ai/2026-12-08-040/ are root-prepared evidence; do not stage or overwrite them. Single writer; no agent spawning. No unrelated redesign, save format/cost/music changes, or branch/remote mutations.

Design: docs/superpowers/specs/2026-12-08-android-resident-agenda-design.md. Task 2/3 reports and task-2-activity-calls.py are in this workspace. Use task reports for conventions; the full plan need not be read. Local compiler is stripped JDK21: java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17; known warning must remain disclosed. Exact JDK17/runtime proof comes later in CI.

## Verification / output

Show focused regression failures before changes, then passing amended tests. Cover actual Activity integration using the existing extracted production-method test seam or a justified equivalent; persist regression source/commands in the report/evidence. Run only affected helper/Activity/parser/fixture checks unless a concrete dependency requires more. Confirm an unchanged normal resident still yields the generated 12:12 lunch/13:12 work forecast and unchanged native fixture contracts.

Write full report to final-fix-report.md beside this brief: findings, exact changes, regression commands and captured output, tests/limits, commits, changed files and concerns. Commit only intended files. Return a short status, commit SHA, one-line tests and concerns. Do not publish. Do not run a review yourself; root will dispatch the one scoped re-review.
