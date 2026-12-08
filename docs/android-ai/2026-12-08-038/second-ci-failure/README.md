# Android 0.38 second CI attempt

Source `ccf949bd756c37023e1e7bc9fea3e2bf641b2fba` fixed padded epoch parsing. Normal [run 48120371692](https://github.com/masong0508-lab/bore2/actions/runs/48120371692) passed bootstrap, API 24 / 4 KiB and API 35 / 16 KiB. The gameplay job failed its queue case; this remains a failed native run. [Job and artifact record](normal-android-attempt-1.json) · [Actual results](continuity-results.json)

The downloaded and installed 126-track APK hashes agree at `326174d0c111ea7a6cc536ac9d008509ae9e06c1ed9dd00350e72baa44c5fd90`. The render artifact is `16194997202`, archive SHA-256 `90fefb0daa464870c4d417c275a651bd8c15d06a0f1978047e1867863d625638`.

The pause case passed: path 172 → 173 → 174 → 175, pause at 458 ms on cell 173, 4,120 ms suspended, the same elapsed time and cell on resume, one arrival 502 ms later and then goal 176. [Pause trace](continuity-pause-logcat.txt)

The queue case aimed at cell 174 using 458 ms from the pause case as input latency. That interval includes dialog creation and loss of window focus. It does not measure a cutaway tap. Subtracting 458 from the intended 640 ms target made the test send the tap 182 ms after observing the next transit. The real tap reached the view at 297 ms, when the resident was still painted on cell 173. The view correctly queued a floor WALK to cell 174 and dispatched it once after arrival. The recorded coordinates and floor target agree; this evidence does not show a broken resident hit test. The requested TALK and subsequent social cases did not execute. [Queue trace](continuity-queue-logcat.txt) · [Traceback](queue-traceback.log)

The independently reviewed correction was published as source `b819c882473cc41013aa77761b32aea0df610285`. It first queues a floor WALK, measures that actual touch delivery and then requires TALK to replace the pending action before the single arrival. The six focused tests passed. [Fix report](../ci-queue-fix-report.md) · [Review](../ci-queue-review.md) No successful native result is inferred from this failure or from host regression tests.
