# Final Android 0.38 code review

Reviewed base `cf91a642d2cc8bc5047affd9aad85143ef747e00` through `e2374037025c0fbf99a007522faebff168aa7d3f`, tree `20377ac55203898aa3808a059dbf9f20e585a249`, against the resident-continuity design, implementation plan and task ledger. The checkout remained clean at the reviewed HEAD.

### Strengths

- Foreground, focus and view/window visibility govern whether resident time advances. Crowds governs the start of new steps. The arrival callback owns pending-input dispatch, the route is resolved against current occupancy, and room or roster replacement clears obsolete targets. MainActivity supplies the activity signals and uses the view's busy state for external action guards.
- The shared contact-budget decision preserves the existing affinity threshold, spending limits, minute boundaries and meetup adapter. Local presence retains the distinction between an available worker and a phone contact at work. The dialogue rechecks state before spending energy. The dedicated meal path retains the prior Cooking gain and only a successful interest conversation updates memory. The existing parser still accepts five-field contacts and all valid older six-field topic values.
- The Android workflow retains the existing suites, registers both new gates, and pairs the API 30 emulator with its downloaded APK and source sidecar. Host Java, generated geometry, exact schedule comparisons and the production view exercised with Android stubs are recorded as host results. The APK, device timestamps, Android compatibility and release workflows still need exact-head CI evidence.

### Issues

#### Critical

None.

#### Important

None.

#### Minor

1. At `ports/android/app/src/main/java/com/bore2/game/InteriorView.java:125`, arrival clears the last painted cell before the next draw. The hit test at line 475 consults that cell only during an active step. On the generated three-edge crossing, a focused host probe painted the resident at 799 ms, let the 960 ms arrival callback run with no intervening draw, and sent ACTION_UP at the original painted center before repaint. The listener received only `arrived -1 174`. The user sees a walk to that floor tile when they tapped the resident. This requires a delayed frame covering the final tile boundary and input after logical arrival. Preserve the painted resident identity and cell until the next draw, clear them on room/population invalidation, and add this post-arrival case beside the existing 479/481 ms test.
2. In `ports/android/test/run_indoor_continuity.py:19`, the local compiler fallback checks Java 17 grammar and classfile targets on the stripped JDK 21 runtime. The module-path warning and the resulting API-verification limit are already disclosed. The configured JDK 17 CI check is the appropriate resolution.

### Recommendations

Record exact source and APK hashes, Actions run IDs and the observed device results before reporting a verified release. Retain the generated motion trace if the native timing or input window fails. The sole extra test in this review was the targeted post-arrival hit probe above. The earlier host gate results were taken from the supplied logs. The reviewed range passes `git diff --check`.

### Declined to judge

- Hotel activity-floor attendance and reseating residents after venue roster changes require separate attendance and placement decisions documented in the design.
- Cold process recreation uses ordinary saved room restoration. Persisting transient animation across process death would change the agreed save contract.
- Existing player route behavior during temporary focus loss is separate from the resident movement contract. Background cancellation of player input is within scope and was reviewed.
- Physical-device FPS, power use and on-device input latency require device measurements. The installed APK’s UI outcome and native timing are pending the release matrix.

### Assessment

**Ready for the authorized main fast-forward.** The combined change meets the planned behavior and retains the previous save and reward rules. The post-arrival delayed-frame hit is a localized, reproducible follow-up. Native release verification remains outstanding.
