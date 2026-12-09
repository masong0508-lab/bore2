# BORE2 Android 0.39 — separate 127-track candidate audit

**Verdict: PASS.** Full-content candidate [run 48206587369](https://github.com/masong0508-lab/bore2/actions/runs/48206587369), attempt 1, completed successfully at `2026-12-09T02:05:13Z`. All nine jobs are terminal successes, with no failed steps. The downloaded Android package, installed API 30 evidence, both source manifests, all five venue cases, legacy continuity, compatibility evidence and selected console evidence agree. This verdict applies to the separate 127-track candidate; the controller owns the normal 126-track release verdict.

## Exact identity

| Item | Verified value |
| --- | --- |
| Repository | `masong0508-lab/bore2` |
| Source commit | `d80865c0cd60a5d8be1cfadd24d31031a4b53137` |
| Source tree | `1247cb4cdfe84c7554964cb5498700acd112838a` |
| Workflow | `BORE 2 full-content soundtrack integration candidate` |
| Run / attempt | `48206587369` / `1` |
| APK SHA-256 | `5833929d905b170928b19863b9bc87141b43d7d4c072f64be1f55d108995427f` |
| APK bytes | `22,258,769` |
| Binary manifest | `com.bore2.game`; code `39`; name `0.39-venue-continuity`; min SDK `24`; target SDK `35` |
| Android/DS bank SHA-256 | `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b` |
| Console bank SHA-256 | `6c2473dcb7f260db37e252c836f451725f2049a0bce9890851fd5eb25ba77569` |

The final run, all nine individual job records, reusable Android workflow reference, APK source sidecar, venue fixture, continuity fixture, and both installed-APK result records identify the exact source above. I independently compared all **101 venue source hashes** and **100 continuity source hashes** with the Git blobs at that commit; there were no mismatches. Both fixtures record `tested_sources_modified=false`.

The actual APK bytes match `apk.sha256`. Its binary manifest was decoded independently. Its single packaged `assets/dsmusic.bin` entry matches the separate bank artifact byte for byte and matches both `soundtrack.json.sha256` and `port-candidate.json.ds_sha256`. The manifest reports 127 tracks, 74 archive tracks, BDM2 format and `validated recovery`. The bank manifest reports 126 legacy slots, 28 refreshed existing tracks and imported slot 126, with protected calendar/DJ content. The completed native-banks log records preservation success.

The actual delivered native libraries were inspected again: `arm64-v8a`, `armeabi-v7a` and `x86_64` are present, with uncompressed, 16 KiB-aligned ZIP data and compliant ELF LOAD/RELRO layout. These results agree with the package's `native-alignment.json`. Bootstrap also completed its zipalign and all-127-score audibility gates.

## Terminal jobs

| Job | Job ID | Conclusion |
| --- | --- | --- |
| native-banks | `147971909212` | success |
| dreamcast-disc | `147972765163` | success |
| ps1-disc | `147972765245` | success |
| ps1-runtime | `147972765246` | success |
| ds-disc | `147972765260` | success |
| android / bootstrap | `147972765774` | success |
| android / API 35 / 16384-byte pages | `147974238157` | success |
| android / render-qa | `147974238226` | success |
| android / API 24 / 4096-byte pages | `147974238239` | success |

Each job's `head_sha` matches the release source. Completed logs were fetched only after the respective job became terminal. The API 30 job ran from `01:43:48Z` to `02:05:12Z`; the final workflow rollup is also `completed/success`.

## Installed API 30 venue evidence

`render/venue-results.json` has `passed=true`, `native_runtime_executed=true`, `fixture_validated=true`, SDK 30 and no error. Its installed and packaged SHA-256 values equal the downloaded APK hash. The completed log records the venue PASS at `01:49:52Z`. All five cases are present, all 15 referenced screenshots exist and were visually reviewed, and no `venue-failure.*` artifact is present.

| Case | Observed and independently checked result |
| --- | --- |
| Paid hotel activity | The real stairs reach floor 1/cell 171 at minute 732; the activity station is cell 125. The ready menu visibly states `$14, 45 min` and that free venue guests may join. Closing it preserves the complete typed save. Completion at minute 777 leaves funds/energy/fun/social/food `86/71/53/34/75`, Cooking XP 85 and sessions 1. Wes's exact record becomes `28377585,43,2,1,777,5`, retaining topic 5. The completion capture shows Wes joining and relationship +3. Cold launch preserves the entire completion save and upstairs position. |
| Lunch-boundary refusal | The separate run starts upstairs at minute 735 and completes at minute 780. It pays the same costs and receives the same activity resources, while the complete contact record remains `28377585,40,1,2,730,5`. The generated endpoint schedules place Wes and Bea in COMMUTE. The captured final UI shows 13:00 and the paid activity state. |
| Floor-local access | Ground-floor Meet locals reaches cell 322 at minute 732 and visibly lists `Wes Brook · Active · relationship 40`. Upstairs, arrival at cell 312/floor 1/minute 734 changes only the expected floor/cell/clock fields and shows no guest list. The upstairs screenshot also captured the empty-local message. |
| Cafe Seat | Minute 486 → 546 at player cell 209 preserves funds 100 and all fields except expected time/needs: energy/food/fun/social `92/47/35/19`. Raw marked log intervals confirm `27394544:267` and `27460081:249` stay in place; newcomers are `27394542:214` and `27394543:248`. |
| Overflow cafe | At `(505,434)`, Seat preserves `28377593:285` and Milo West `28443128:284`, admitting `28246521:250` and `28312056:232`. The fixture has eleven eligible floor IDs with Milo ninth. The actual People here list contains exactly the first eight names after the driver checks the bottom of the list. A separate coordinate tap at `(241,272)` targets Milo at cell 284. The player reaches adjacent cell 266 without crossing a wall, at minute 546. The screenshot and recorded UI show `Milo West · Active` with normal conversation topics. Completion reaches minute 576 and exact contact `28443128,5,0,1,546,-1`; the captured reply shows relationship `5/100`. |

The eight actual overflow menu entries are Finn Vale, Nova Frost, Finn Sage, Milo Marsh, Milo Stone, Arlo Dale, Arlo Rowan and Pearl Woods, with their fixture traits and relationship 0. Milo West is absent from that capped list but remains painted and available to a direct, adjacent interaction.

I parsed both raw cafe logs between their exact start/before-Seat/complete markers and checked the recorded app PID. Each interval contains exactly one roster snapshot. IDs and occupied cells are unique; incumbent positions remain exact. Independent reachability checks against fixture walkability/walls confirm that the final rosters preserve room, station and resident access. The raw records match the JSON roster entries.

Primary venue evidence is under `render/`: `venue-results.json`, `venue-fixture.json`, `continuity-venue-cafe-logcat.txt`, `continuity-venue-cafe-overflow-logcat.txt`, and the fifteen `venue-*.png` captures.

## Existing continuity and remaining API 30 gates

`render/continuity-results.json` is also a real installed-runtime pass, with the same source and APK hashes. Its completed log PASS is at `01:48:09Z`. I independently parsed the raw marked pause/queue logs and matched every recorded event:

- The resident follows `172 → 173 → 174 → 175`, pauses at 259 ms on cell 173, and resumes at the same elapsed time/cell after 3,700 ms wall time. Exactly one arrival occurs 701 ms after resume, completing the original 960 ms active travel.
- WALK queues at 93 ms, then TALK replaces it at 693 ms on the painted cell 174. Exactly one arrival occurs at 960 ms; only TALK dispatches to resident `27329001`.
- The shared meal changes funds 317 → 312, pantry 1 → 0, food 35 → 80, fun 70 → 75, social 70 → 86, Cooking/Social XP +12/+8, and Ben's relationship 60 → 68 while retaining topic 5. Time advances 480 → 510. Resources and the complete contact memory survive reload; the later deliberate conversation walk and save checkpoint explain the recorded `roomCell`/`weekend` differences.
- All five readiness records have unchanged cancellation saves: cooldown, daily-limit and sleeping calls are disabled; ready phone and local conversation are enabled.

The same terminal API 30 sequence also passes document-picker backup/export/restore and cold relaunch; workplace/activity waits and calendar variants; portrait/orbit/landscape rendering; life, furnishing, stairs, service and career flows; music; household AI; planning; and shader/link/EGL/surface fallback. The retained backup result has `status=pass`; household AI and planning record native passes; all four GL-mode result records have every recovery flag true. No required command in the chained sequence was skipped after a failure.

The actual music result reports 127 tracks, 74 archive entries, public last ID 126, progressing AudioTrack output, background pause, resumed/rotated/restored playback and unchanged life save.

## Compatibility

Both downloaded compatibility archives match their published hashes. In each, `compat-device.json` equals the device record embedded in `compat-results.json`.

| Runtime | Result | Measured pages | Bank | Rendering/audio evidence |
| --- | --- | --- | --- | --- |
| API 24, x86_64 | PASS / complete | 4,096 bytes via `AT_PAGESZ` from auxv | 127 / 74 archive | Nonblank world capture; orbit changed fraction 0.7095; background pause and resumed audio progress |
| API 35, x86_64 | PASS / complete | 16,384 bytes via `getconf PAGE_SIZE` | 127 / 74 archive | Nonblank world capture; orbit changed fraction 0.7093; background pause and resumed audio progress |

Both world screenshots were visually inspected. API 24 uses legacy audio focus; API 35 uses AudioFocusRequest and reports `runtime_16kb_pages=true`. These compatibility runs obtain the APK from the same candidate bootstrap artifact. Explicit installed/package hash equality is recorded in the API 30 venue and continuity evidence; planning records the same installed APK hash.

## Non-Android candidate checks and their limits

Completed PS1 full/base disc logs and the Dreamcast disc log verify the console bank hash listed above. Both the ordinary DS ROM and its outing replay ROM verify the selected Android/DS bank hash. The large disc ZIPs were not downloaded because no packaging discrepancy required independent extraction; their identities and digests are retained below.

The downloaded DS outing evidence passes all five exact north/south/Wednesday/Tuesday/Thursday queue, entry, one-time payment, duration and final-fun expectations. Its result identifies melonDS and seed 1234. The completed DS job also passes buy/save/load and job-flow checks.

The downloaded PS1 stock-runtime result is PASS with `issues=[]`, using DuckStation/OpenBIOS, 2 MiB and default timing. It records 1,175 live frames, 5,465 live vblanks and four world-window crossings. It also explicitly records **12.89 mean emulated FPS**, **one packet-overflow frame**, **19 denied packet allocations**, peak packet bytes 53,504, no local switch candidates and 168 identical adjacent captures. Its memory report leaves 18,564 bytes for SDK heap and CPU stack. Those values are retained as observations; this is neither a 30 FPS result nor evidence of zero allocation denial. The harness does not gate FPS at 30, and short temporal samples cannot prove absence of flicker.

## Artifact identities

All ten artifact metadata records belong to run 48206587369 and the exact source SHA. Seven useful archives were downloaded and their actual byte count and SHA-256 were verified. The remaining three are the disc packages covered by completed packaging logs.

| Artifact | ID | Archive SHA-256 | Local archive verification |
| --- | --- | --- | --- |
| BORE2-Android-candidate | `16239011902` | `f9faa59d2a571391d534c8bc465b7d33df1d952b2556305cfa399cd01b587d56` | verified; `apk/` |
| BORE2-android-render-evidence | `16240056271` | `d1cd814fb8661563118b3a208c51f3913615ac6f12b45fab1a72d02ea3284252` | verified; `render/` |
| BORE2-android-api24-page4096-evidence | `16239068808` | `deea97662da7b2fbd476474115b5a9fb840c48fcae232980fe73c36a16f22a90` | verified; `api24/` |
| BORE2-android-api35-page16384-evidence | `16239272072` | `6d0be4a202474758dbf461f11344bb60649b319d8182b5834ca910772717443b` | verified; `api35/` |
| full-content-127-bank-candidate | `16238518142` | `b29b3e1e84cfa29c13211275ce7593c1041caab2d0de2356ed85da37ad7dbf9d` | verified; `bank/` |
| recovery-ps1-stock-runtime-evidence | `16238986496` | `c0355b550078be13dbb02a4b0fc1d9e8877e4bc4e37cdbfcad59ccafa94c80d7` | verified; `ps1-runtime/` |
| bore2_ds_full_bank_outing_native | `16238436955` | `aa0ae92abc78c2d9123fbcae117bf5ca7b6b158f38177977d6d6d59b646aa394` | verified; `ds-outing/` |
| BORE2-DS-full-content-unverified-candidate | `16238666789` | `a67268ac2a5d9c2c1804965581c0d1f70b68a828d03c7fc40147c00f50db5737` | metadata + completed job packaging log |
| BORE2-PS1-full-content-unverified-candidate | `16238363813` | `59359a4709dddc7d6bbfcb6842af5a3dae0438426460738857766bb94d083758` | metadata + completed job packaging log |
| BORE2-Dreamcast-full-content-candidate | `16237903269` | `1f294b14245a63c6a416b625d7cbcb111272dbf24dc88adc15dee1db8e044dbe` | metadata + completed job packaging log |

## Original artifact locations

The evidence root is `/workspace/scratch/4b6401816633/android39-builds/d80865c/candidate-127/`. It contains separate verified ZIPs and extracted folders, all nine completed job logs, final `ci-run.json`, `ci-jobs.json`, `ci-artifacts.json`, `package-verification.json`, `compatibility-verification.json`, `non-android-verification.json`, and the comprehensive `artifact-verification.json`.

Compact machine-readable provenance and terminal evidence are in `/tmp/bore39-candidate-audit.json` and the identical `candidate-audit.json` at the evidence root. This report is `/tmp/bore39-candidate-audit.md`, with an identical copy at the evidence root. The read-only artifact checker and binary-manifest helper are in `/tmp/bore39-candidate-verify.py`.

No source, tests, tracked documentation, branch state or published artifacts were changed during this audit. No workflows were dispatched or retried. No new game test suites were run locally; local execution inspected downloaded evidence and package bytes.

Android runtime results are from x86_64 emulators. ARM ABIs were statically inspected; physical-phone execution, frame rate, thermals and battery use remain unmeasured. Source hashes and sidecars establish the checked CI source/artifact chain, not independent reproducible-build attestation. Candidate artifacts remain separate from the normal release even where artifact names are identical.

## Preserved repository evidence

The copied venue/continuity results, source manifests, raw traces and venue screenshots are in `native-127/`. Package metadata is in `candidate-package/`; measured compatibility results are in `candidate-api24/` and `candidate-api35/`. The completed job logs are preserved byte-for-byte in `ci-logs/*.log.gz`, indexed with their original hashes by `ci-log-archives.json`. Paths in the original audit above identify the downloaded CI artifact layout.
