# Android 0.38 post-arrival hit verification

Base commit `e2374037025c0fbf99a007522faebff168aa7d3f`. The generated seed-1234 test paints resident 27329001 at 799 ms in cell 174, waits for the 960 ms arrival at cell 175 without drawing, then taps the recorded screen center.

| Check | Result |
| --- | --- |
| New test against the base view, `python3 ports/android/test/run_indoor_continuity.py` | Exit 1. The assertion reported `post-arrival tap lost the painted resident: [arrived -1 174]`. |
| Same command after the view fix | Exit 0. The listener received `[arrived -1 174, talk 27329001]`. The suite printed `Indoor continuity PASS: actual view pause, resume, visible hits, deferred routes, goals and invalidation on generated doorway 173`. |
| `git diff --check` | Exit 0, no output. |

The view records each drawn center's cell in an array indexed by the current roster. Each draw refreshes at most four entries with no allocation. Logical arrival preserves the last frame. Room or population invalidation clears the valid count before a replacement can reuse a roster index. The host suite also passed the existing 479/481 ms hit, first moving frame and replacement-roster cases.

Both test runs emitted `warning: [options] system modules path not set in conjunction with -source 17` twice. The local JDK 21 runtime lacks `ct.sym`, so its fallback checks Java 17 syntax and classfile targets. Java 17 API compatibility and native Android behavior remain for CI's JDK 17 and device jobs.
