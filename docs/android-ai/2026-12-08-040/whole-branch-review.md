# Android resident agendas 0.40 whole-branch review

Reviewed `e50b63dc5eb7abd5b909b7fd1f351edd8a7cf879..a4daf132104a7227cc235c283c3ee68b7622ccc7` against the resident-agenda design and implementation plan. The review covered all 26 files in the supplied patch, the task and fix reports, and the production code around roster selection, contact access, saving, and station entry. Two focused probes used temporary files outside the checkout. The recorded suites were not repeated.

## Strengths

- The production calendar derives interval ends from the scheduler's existing boundaries. Arbitrary schedule implementations retain one-minute verification through the inclusive final meetup minute. The host evidence records 241,920 interval-minute comparisons and preserves the frozen 4,048,040-check schedule digest. The measurement compares identical serialized offers across 6,920 searches.
- Contact forecasts intersect the phone-specific budget with actual settled intervals. Dialogue recomputes the closing answer after the real time advance and gives a current household intention precedence. Generated fixtures independently pin the Wednesday commute and Monday same-block phase changes.
- A confirmed free appointment shares one eligibility predicate across floor selection, crowd priority and commercial role. The installed-APK driver separately checks menu priority, station arrival, absence of a premature charge, one completion and full-save cold reload. The host fixture accurately reports that installed runtime execution is pending.

## Issues

### Critical

None.

### Important

1. **A stale saved appointment prevents an ordinary conversation with a worker.** In `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1101`, initial appointment capture checks identity, block and time only. A fresh tap on the person or their People here row goes through this capture at line 1123. Contacts uses it at line 1170. A worker can therefore be on the correct floor, reachable and fully eligible for a normal chat, yet the appointment-specific check at line 1118 rejects them. Contacts can simultaneously say “Ready to talk.” and “This meetup contact is unavailable here right now.” with Talk here disabled. A focused probe using the actual Activity methods and a loaded same-venue plan reported ordinary readiness READY, zero opens with the stale plan and one open after clearing only the plan. Use the canonical available-appointment predicate when deciding the nature of a *new* conversation. Keep strict revalidation for a previously valid captured appointment that becomes unavailable before commit. Add controls for the stale-at-entry worker and the valid-at-entry appointment that later loses eligibility. The former should retain ordinary interaction rules without completing the stale plan.

2. **The agenda directs players to a resident removed from the world by their lease.** In `ports/android/app/src/main/java/com/bore2/game/MainActivity.java:1051`, every non-roommate contact receives a schedule at their original address. The player can meet a resident and later rent that resident's block. Leasing keeps the contact at line 673, while `ResidentSchedule.java:178` excludes that original identity from every live roster for the duration of the lease. In the generated seed-1234 world, Wes Brook's own block is a rentable residential lot. At 11:57 on Wednesday the new agenda still says he will lunch at the Sleepy Inn at 12:12. The 12:12 hotel snapshot contains Wes with the usual rental and omits him when his block is leased. The same hypothetical schedule supplies the new day-plan reply and phone forecast. Withhold current/next itinerary and schedule-based forecasts for this displaced identity while preserving the established call-button policy. Keep the real roommate's relocated schedule. Cover a known contact before and after leasing their block, and the roommate control.

### Minor

- `ports/android/test/test_emulator_ai_agenda.py:68` exercises provenance rejection and host-only acceptance. Its native summary case has no complete captures and never calls the successful native validation path. Add one populated positive input and a copy missing one required capture. The real installed driver remains the source of release evidence.
- `ports/android/README.md:15` describes 0.39 installed-APK verification as pending. The linked `docs/ANDROID_AI_2026-12-08_039.md:3` records completion of all 15 CI jobs and both artifact audits. Update the previous-release paragraph to past tense.

## Declined to judge

- Installed execution, exact Temurin 17 compilation, API 24/35 page-size compatibility, release APK hashes, and the 126/127-track packaged contents belong to the upcoming published-source runs. The host logs disclose the JDK 21 source/target warning, the pre-existing audio deprecation and the intentional duplicate-ZIP rejection diagnostic.
- Physical ARM timing, frame rate and battery effects require device measurements. The existing benchmark measures the host planner only.
- Destination variety and household lunch-hour sampling are separate simulation changes expressly deferred by the design.
- A valid phone call starting just before midnight cannot be constructed from this scheduler because every scheduled resident is sleeping then. The host suite checks Sunday/Monday mapping and date-bounded forecasts directly.

## Assessment

**Ready to merge with fixes.** Repair the two player-visible mismatches before publishing the source. The interval optimization and station route for a genuinely ready contact are consistent with the existing scheduler and interaction rules.
