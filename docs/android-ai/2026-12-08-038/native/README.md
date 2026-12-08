# Normal 126-track installed-APK evidence

All cases here ran on the normal APK from source `b819c882473cc41013aa77761b32aea0df610285`. The installed and packaged SHA-256 values equal the downloaded APK's `24b4094e71077d9b15f0946621d8cd724d30283a6e4cf713bfb701b11bcdfaa2`. The controller independently compared all 98 hashes in the fixture to that source commit. [Actual results](continuity-results.json) · [Fixture and source hashes](continuity-fixture.json) · [Complete normal render log](../ci-normal-render.log)

| Case | Observed result |
| --- | --- |
| Dialog pause | Ben Moss followed 172 → 173 → 174 → 175 and paused at 677 ms on cell 174. He resumed at the same elapsed time and cell after 4,554 ms. One arrival followed 283 ms later, then the hobby goal at 176. |
| Replace queued action | WALK to player cell 170 queued at 119 ms. TALK to the painted resident on 174 replaced it at 696 ms. One arrival occurred 961 ms after the start; only TALK dispatched. |
| Shared meal | Affinity 60 → 68, player food 35 → 80, fun 70 → 75, social 70 → 86, cooking/social skills +12/+8, cash $317 → $312, pantry 1 → 0. Game time advanced 08:00 → 08:30. |
| Remembered interest | Topic 5 (Books) survived the meal and a cold process reload. The actual conversation displayed “I remember talking about books with you.” |
| Contact readiness | Cooldown, daily limit and sleeping disabled the call; an eligible phone call and a local conversation were enabled. All five cancellations preserved the saved state. |

[Pause trace](continuity-pause-logcat.txt) · [Queue trace](continuity-queue-logcat.txt) · [Reloaded memory text](continuity-reloaded-memory-conversation.txt)

![Books memory after a shared meal and cold reload](continuity-reloaded-memory-conversation.png)

![Unavailable call with its cooldown reason and meetup action](continuity-cooldown.png)

The legacy backup, activity, life, renderer, music, household AI, planning and renderer-fallback gates also completed successfully in the same API 30 job. API 24 / 4 KiB and API 35 / 16 KiB ran in separate jobs. These are emulator results; they do not measure physical-phone FPS or battery use.
