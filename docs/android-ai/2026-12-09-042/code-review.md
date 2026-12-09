# Independent Android 0.42 code review

Reviewed the application/test working tree against
`9786fba94363f83f208318045e0ed64de75c496e` by a fresh-context reviewer.

**Verdict:** ready to merge from the code-review perspective after the full host
gate passes. Critical: none. Important: none. Minor: none. Declined to judge: none.
The full host gate subsequently completed with exit code zero; its raw log is
`host-gate.log`. APK and emulator gates still require the published source.

The reviewer independently ran the extracted-Activity regression against the
current implementation (61 checks passed) and the baseline (the intended native
load assertion failed: expected two, observed seven). Both used native fixture
SHA-256 `c77607533c90370496089b6f6d061808d769bc1534cedeae831e3c281c8cd7f0`.

The review traced every caller margin, existing coverage and center clamping,
promotion/eviction order, failed-window behavior, and seed/generation/native-reset
invalidation. The scene worker returns through `runOnUiThread` before requesting
street residents; scene-ready callbacks use the main handler. The renderer only
receives actor arrays. The resident grid's lazy plans retain their existing
identity, residence, seed, and weekday handling.

At most two radius-ten grids are retained: 882 terrain cells and 882 lazy plan
slots in total. Each plan's reachable cells, two settled decisions and commute
storage remain bounded. No JVM heap-byte, phone FPS or battery estimate is made.

The new regression runs in both the normal and full-content reusable Android
workflow after Java 17 setup. SDK levels, dependencies, save schemas, content,
schedule rules and household effects are unchanged.

No corrective code changes or deferred findings were required.
