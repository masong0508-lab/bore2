# Inconclusive resident-test input setup, full-content attempt 1

Run 48411930696, attempt 1, render job 148693112927 stopped in the existing
`emulator_ai_continuity.py` queue-input calibration. The trace and full saved
result are preserved here byte-for-byte from the failed artifact; `index.json`
records original archive and member identities. This evidence is a failed test
setup, not a passing gameplay result.

The expected full-content APK and application commit were installed. The prior
resident pause/resume case completed: 391 ms of active progress before pause and
575 ms from resume to arrival, against 569 ms remaining. In the queue case, the
first calibration WALK tap was sent 1 ms after observing the transit start. The
app recorded it at 161 ms of transit progress, but the host command returned and
observed that event at 573 ms. The calculated send time for the intended TALK tap
was 520 ms. The driver therefore rejected the setup 53 ms after the planned
dispatch, before sending TALK. The required second action was never exercised.

The failed driver's source hash is identical in 0.42 and 0.43. The command chain
stopped before the new player-continuity driver, so this attempt provides no new
player-pause result. The coordinator independently checked the saved JSON, raw
events and screenshot before requesting one rerun of this failed job against
the same source and APK. No product or test assertion changed.

The replacement render job is 148696938883 in run attempt 2. All successful
first-attempt package and compatibility artifacts remain identified separately.
The final release audit must require the actual successful attempt and still
validate every gameplay gate; this preserved failure is not substituted for one.
