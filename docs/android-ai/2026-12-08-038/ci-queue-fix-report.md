# API 30 queued-talk input calibration

Normal Android CI run 48120371692, job 147670959346, used source `ccf949bd756c37023e1e7bc9fea3e2bf641b2fba` and verified the installed APK SHA-256 `326174d0c111ea7a6cc536ac9d008509ae9e06c1ed9dd00350e72baa44c5fd90`. Its full pause case passed; queue failed before TALK or the social cases.

## What the installed app observed

The pause case took 458 ms from movement start to Home care window focus loss, including the work of opening the dialog. In the next case the driver treated that value as a floor-touch delivery delay. For the real path 172 → 173 → 174 → 175, it aimed for the 640 ms waypoint by sending a tap roughly 182 ms after observing the start. The device handled that floor tap at 297 ms. It explicitly reported painted cell 173, WALK target 174, and one subsequent WALK dispatch. The intended pixel (178,72) did map to 174. The earlier driver aimed about 343 ms too early. The host and device time values were relative intervals, not interchanged timestamps.

## Correction

The test now taps the player's current tile (170, mapped to pixel 107,72 in the captured layout) immediately after the live transit start. During the validated step, the normal requestAction method queues this WALK. Its recorded device elapsed minus actual host send offset measures real touch-plus-observation timing for the same transit. The test then uses the last interior waypoint, waits for the center of an expected painted interval and taps the resident through the same normal input path. For cell 174 this interval is 560–800 ms: the nearest cell changes at 480 ms, with one 80 ms drawing callback budget before the selected interval. The interval center is 680 ms. The historical 182/297 sample would yield a 115 ms input offset and a planned host send at 565 ms. This is a counterfactual calculation; this revised driver has not run on an installed APK yet.

The test requires the ordered events start, queued WALK to the player tile, queued TALK to the painted resident, exactly one arrival, and exactly one TALK dispatch. The temporary WALK must be replaced before it can dispatch. The original total active-time, named conversation, cancellation, save and provenance assertions remain. JSON now includes the first and second tap pixels, send and return offsets, first queued receipt and host observation, expected window and actual action/target evidence. A missing event, wrong result or missed calibration budget fails the case. The driver makes one attempt and does not change game speed or behavior.

## Verification

- The new planner regression initially failed to import before implementation. The two files now pass Python compilation. `PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/test_emulator_ai_continuity.py -v` passed all six tests. Three cover the previous padded trace and scope. Three cover actual 458/182/297 timing data, input offset/window selection on two- and three-edge paths, differing start cells, and explicit late/inconsistent calibration failures.
- A direct replay of the second-render results, trace and generated fixture independently verified the coordinate (178,72), the queued WALK target 174, painted cell 173 and the calculated same-path offset and target window.
- `PYTHONDONTWRITEBYTECODE=1 python3 ports/android/test/emulator_ai_continuity.py --fixture-only --output /tmp/bore38-queue-calibration-host` selected the same generated Ben Moss household and doorway and recorded `native_runtime_executed=false`. `git diff --check` passed.
- The independent reviewer approved the patch and noted that if the middle of the expected interval has passed when the first tap receipt arrives, the driver deliberately fails the timing budget. This conservative choice avoids relying on a tap at the end of the expected visible interval.

Driver SHA-256 is `080b1b96afb08ecf5d35e6aa7b1f69451adbbe40d43588cb1479ec296dc72ae1`. Unit SHA-256 is `26f722ad17dc79c4c60935149a76d5258d4e7ed0ed376a88161585eb5a1f48bb`. No app, workflow or external repository change was made by this worker.

Two-file working diff SHA-256 against ccf949bd756c37023e1e7bc9fea3e2bf641b2fba is `7389ac048652a492c6ec0956515ef0d85a28c4dc0b86746291149eaf398afe9b`.
