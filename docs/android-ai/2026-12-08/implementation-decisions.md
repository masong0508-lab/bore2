# Implementation decisions and limits

These decisions were made during the resident-planning pass, in order.

| Decision | Reason and consequence |
|---|---|
| Continue the authorized Android pass and publish verified changes to main. | The user's continuation request and repository instructions already establish the integration policy. Publication changes main, so it uses an expected-parent fast-forward and exact reviewed-tree comparison. |
| Use the freshly restored task-specific clone and named branch as the isolated checkout. | The clone started clean from current main and was separate from other active checkouts. If isolation were mistaken, another task's files could be affected; edits and commits were confined to this clone. |
| Implement movement and contact planning concurrently with exclusive file ownership. | The two tasks touch separate production files; the integrator owns shared UI/workflow files and all publication. Integration mistakes remain possible, so task reviews, whole-branch review and combined host/native checks cover the assembled result. |
| Retain ordinary movement first and its exact frozen trace; add a separate bounded fallback. | Existing safe-step behavior stays observable. New doorway movement is tested against independent geometry and reachability invariants. The four-edge bound can leave longer or obstructed passages waiting. |
| Keep atomic logical movement and interpolate the returned waypoint path. | The destination is validated before visual movement. Cancellation settles to that endpoint before another actor moves. An interrupted animation can visibly settle forward; this pass does not implement simultaneous yielding. |
| Use local Java 21 with Java 17 source/target for host checks, then require actual Java 17 CI. | The local runtime lacks javac and ct.sym, so local compilation alone cannot prove Java 17 API compatibility. The published build's Temurin 17 compilation and host suites passed. |
| Use the actual 30-minute Clean action at 08:00–08:30 for the native fixture. | Production code charges 30 minutes and 6 energy. This interval crosses no hourly care boundary. Assuming a different duration would invalidate the state expectations; the installed APK confirmed the real costs. |
| Make the existing venue-only meetup wait use current conversation readiness. | A cooldown can end after the booked arrival window begins. Waiting targets that eligible minute, retains the 60-minute maximum and rechecks at confirmation. Its ordinary time/resource costs still apply. |
| Allow a clear entry as an intermediate transit waypoint, never as a goal or stopping cell. | Real generated internal doors commonly contain the reserved entry. Excluding it from every transient path leaves the observed stall unresolved. The actor may visually pass through the opening; the player and stairs are excluded, and committed occupancy preserves every player route. |
| Finish through the established main workflow using the reviewed source and actual native gates. | The expected-parent update rejects a concurrent branch change and does not force-push. Publication precedes CI, so a failed native gate would require correction before completion. All four normal Android jobs and all nine separate 127-track candidate jobs passed on the published source. |

No physical-phone frame pacing or battery claim follows from the host benchmark or emulator evidence. The report keeps the forced settled-query benchmark, host path and observed installed-APK path distinct.
