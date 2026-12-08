# Post-arrival resident selection re-review

**ADDRESSED.** Reviewed `e2374037025c0fbf99a007522faebff168aa7d3f..9ea610564c64d007b251047f9b411ce9355e4df8`, ending at tree `80cc8bacc542ad8b31271b170ff7cba6b50cec90`.

The last drawn roster and its cells now determine which resident receives a tap. Logical arrival and the start of a subsequent step preserve the painted positions until another draw. Room, population, decoration and detach transitions invalidate the count before cached indices can be reused. The paint path updates the existing array on the UI thread. Hit selection passes the resident identity into the existing deferred or immediate routing path.

The new production-view regression reproduces the reported boundary. It draws at 799 ms, waits for the actual arrival callback at 960 ms, then taps the drawn center before repaint. The implementer's before/after report records a floor walk alone on the base and a walk followed by exactly one conversation with resident 27329001 on this fix. Its full host continuity run also passed the earlier inter-frame and roster-replacement cases. I verified the committed diff and a clean `git diff --check` for this two-file range.

**New fix breakage:** None identified. No further behavior was set aside in this scoped review. Java 17 API compilation and installed Android evidence remain pending CI. The checkout contained an untracked `ports/android/test/__pycache__/` directory outside the reviewed tree.
