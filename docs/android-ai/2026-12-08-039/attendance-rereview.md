### Spec compliance

**ADDRESSED.** Commit `0658218dbe34546b160380b26a6d700493b3245b` adds four independent start fixtures for WORK, SLEEP, HOME and LEISURE at another venue. Each uses the same otherwise eligible contact at the hotel at completion and asserts a null reward and an exact match of the saved contact record, including Books memory. The test main invokes the new check. Its shared helper passes the admitted start list to the production award. See `ports/android/test/VenueAttendanceTest.java:14`, line 74 and line 165.

### Fix quality

**Approved.** The fix adds one focused test and keeps the direct admission assertions in place. No new breakage found in the fix. The retained focused log records a pass at `/tmp/bore39-task1/review-1.log:3` and the previously reported local Java module-path warning at line 1. Native Android and APK provenance remain pending Task 3.
