# Android 0.40 meetup search measurement

Both modes ran `MeetupPlan.find` from commit `ff67ccceb963684005da2ac6c92ddd8a86fbf272`. The point-only lambda used `Grid.locatedAt` and the default one-minute stability rule. The interval mode used the committed `ResidentAgenda`.

| Per 6,920-search batch | Point-only lambda | ResidentAgenda | Change |
| --- | ---: | ---: | ---: |
| `Schedule.at` calls | 700,885 | 327,769 | −53.23% |
| Median current-thread CPU | 27.554 ms | 20.503 ms | −25.59% |
| Median current-thread allocation | 14,516,792 bytes | 14,719,840 bytes | +1.40% |

Every case returned the same serialized offer or null in both modes. The comparison checked each ordered callback and its arguments for all 115,496 lot, 8,420 travel, and 30,592 readiness calls per mode. There were 4,472 offers and 2,448 nulls. In a separate Saturday 13:00 search from the generated grid, both modes returned `1,1234,28443128,28443129,5,780`. The point-only lambda made 61 schedule reads and the agenda made one. The default lambda also rejected single-minute gaps at the first minute, first inner minute, middle and inclusive final minute of an otherwise valid synthetic offer.

The historical fixture matrix uses 173 resident/window pairs across three generated 21×21 windows for seed 1234, generation 9. It covers five days of the week, including Saturday and Sunday, and eight start times. Each two-day search uses the same deterministic travel and readiness policies in both modes. The native fixture was generated from the pinned C sources. Its SHA-256 is `a10f3959e7f5b63ff30cc37a31a123a6a91a2fcd3c57fe461847e0d842cc018a`.

Each batch starts with three independently created grids with empty decision caches. Each mode then processes the same cases in the same order and shares its three grids within that batch. The harness compares full serialized offers and callback traces and counts schedule reads in an untimed pass. The timed batches call the lambda and adapter directly, include lazy cache population and the stub callbacks, and consume the returned plan fields to verify the observed offers. Grid construction, serialization, and callback tracing run outside the timed batches.

The medians use nine alternating sample pairs after 12 alternating warmup pairs on x86-64 Linux with OpenJDK 21.0.13.1, Java source and target 17, and a fixed 256 MiB heap. They describe host Java model work with stub travel and readiness. Android UI, rendering, JNI routing, and handset frame performance are outside the measurement.

The public-source rerun completed successfully. Its compiler diagnostic is retained in [the complete execution log](execution.log): this host uses JDK 21 targeting Java 17, so the known system-module warning is present. Exact JDK 17 validation is a separate CI gate. This workload shows a small allocation increase, not a memory saving.

## Reproduce

Run the script from the directory containing this report and `MeetupBenchmark.java`. Point it at a BORE 2 checkout with the pinned Git object available.

```bash
bash ./run-meetup-benchmark.sh /path/to/bore2 /tmp/bore40-meetup-benchmark
```

The script extracts the committed inputs with `git show`, builds the fixture and Java harness in a temporary directory, and writes the generated fixture, SHA-256 manifest, raw samples, and toolchain log to the output directory.

- [Benchmark source](MeetupBenchmark.java) and [reproduction script](run-meetup-benchmark.sh)
- [Raw samples and exact checks](samples.json) and [run log](run.txt)
- [Pinned source manifest](source-manifest.txt) and [generated native input](native.txt)
