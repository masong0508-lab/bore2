# Host roster allocation comparison

Measured against local source commit `10efe9be472968f93d90181a399c88d7a9e7ab74`, using the installed OpenJDK 21 runtime. The same synthetic room receives 6,000 updates alternating permutations and one-person membership changes. Both paths retain four occupants. One calls the existing initial-placement factory on every update; the other calls the new same-room reconciliation method. This measures the crowd model only, excluding Android View, rendering, avatar creation, audio and device scheduling.

| Path | Thread-allocated bytes | Current-thread CPU time | Wall time |
| --- | ---: | ---: | ---: |
| Rebuild model each update | 53,577,240 | 136.673 ms | 136.926 ms |
| Reconcile same model | 1,040,584 | 8.581 ms | 8.571 ms |

Allocated bytes fell by **98.06% in this host workload**. Timing is one warmed run and is illustrative, not a physical-phone FPS or battery claim. The paths intentionally have different placement checksums because reconciliation preserves incumbent admission and cells; correctness is established separately by the roster/view tests and unchanged initial-placement movement trace.

The reproducible probe is [BoreRosterBenchmark.java](BoreRosterBenchmark.java), with [raw JSON](roster-benchmark.jsonl). From the repository root:

```sh
mkdir -p /tmp/bore-roster-benchmark
javac --release 17 -Xlint:all -sourcepath ports/android/app/src/main/java -d /tmp/bore-roster-benchmark docs/android-ai/2026-12-08-039/BoreRosterBenchmark.java
java -cp /tmp/bore-roster-benchmark com.bore2.game.BoreRosterBenchmark
```

Locally the compiler executable is absent, so compilation used `java -m jdk.compiler/com.sun.tools.javac.Main -source 17 -target 17` and emitted the known module-path warning. The performance comparison uses existing production APIs and adds no code or benchmark timer to the APK.
