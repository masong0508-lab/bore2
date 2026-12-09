# Android 0.43: resident queries and interrupted player walks

## Intent

Continue the verified Android 0.42 work with two independently demonstrated improvements: avoid resident schedule evaluations that cannot contribute to the requested area, and prevent player furniture actions from completing behind an unrelated dialog.

The starting main is `1c6e6dafad4a313c6d0dbaf3acd53f7510be4bf3`; its application source is `93a995ec09734a0ef6c5ad434112b86d96bc32c6`. The user's standing instruction and AGENTS.md authorize verified fast-forward publication to main. Normal and full-content soundtrack artifacts remain separate.

## Resident query contract

`ResidentSchedule.Grid.snapshot` must produce exactly the existing ordered `(home, location, phase)` entries, including relocated roommates and excluded original residents. `streetActors` must retain every identity, coordinate, ordering and slot rule. Invalid inputs and terrain-coverage requirements remain unchanged.

Destination selection and every commute waypoint remain within Manhattan distance three of the effective residence. A residence can contribute only if its Manhattan distance to the requested square is at most three. Tighten each scan row accordingly, retaining y-major/x-major order and clipping to the 1024-by-1024 world. Keep the separate relocated-roommate evaluation.

For an interior, fully residential fixture, radius-zero queries should evaluate 25 ordinary residents instead of 49; radius-two street queries should evaluate 97 instead of 121. Tests must measure actual schedule calls through temporary source instrumentation, without production test hooks. Frozen-baseline comparisons must retain full ordered outputs, including radius 0–4, all schedule phases, obstacles, edges, exclusions and relocation.

## Player route availability contract

An active interior player route must stop scheduling animation callbacks and retain its committed cell and rendered position when window focus, view visibility or window visibility is lost. Suspended time must not advance a segment or trigger a furniture action, conversation, exit or stair action.

When all availability conditions return, continue the original route from its captured segment elapsed time. Repeated/overlapping notifications must leave at most one player callback. Preserve the existing 145 ms segment duration and animation-frame scheduling; completion may occur on the first frame after the active duration expires. An obsolete callback while unavailable must be harmless.

Requests issued before a dialog finishes dismissing must remain valid. This includes a zero-length route at a usable station: defer its action until availability returns. Backgrounding through `setActive(false)`, explicit cancellation, room replacement, close and detach retain their existing cancellation behavior. Player suspension must not disturb resident movement continuity or enable overlapping movement.

Native proof must use an emulator, the exact installed APK and the real Music dialog. Preserve complete saved state while the dialog is open, then verify one expected hobby action after dismissal. Any debug movement trace is limited to the existing debuggable-build tracing mechanism and records observed route state.

The debug trace is `player EVENT action=A cell=C segment=I steps=N elapsed=E`, where EVENT is start, paused, resumed or arrived. Pause/resume preserve the same segment and elapsed time. Arrival is logged after the final committed step with segment N and elapsed 0, before clearing the action.

## Release and limits

Version code 43, version name `0.43-resident-focus`. No new dependencies, save fields, simulation balance, content IDs or soundtrack changes. Existing stairs policy remains: the investigation did not reproduce a generated-building defect.

Run the current portable Android gate and a fresh independent branch review. Publish the reviewed application with a host input manifest, run the existing three source workflows plus the new player native regression, and audit both exact APKs, all native saves and compatibility evidence. Existing 0.42 evidence remains unchanged. Host CPU/allocation samples describe that JVM workload only; handset FPS and battery claims require separate measurements.
