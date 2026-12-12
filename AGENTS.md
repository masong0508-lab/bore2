# BORE 2 continuation

- Start new integration work from a freshly fetched `origin/main`. Compare existing work branches and merge or forward-port their verified changes where needed.
- Push verified changes to `main` as a fast-forward. Open a new pull request only when the user requests one.
- Use the normal PS1, Dreamcast, DS/DSi, and Android build workflows for their default 126-track bank. The full-content candidate workflow verifies the 127-track bank against the same source and retains its separate artifacts.
- Keep the explicitly withdrawn audio-only candidate, prebuilt toolchain branches, and unfinished work available on their existing branches. The previous integration decisions are in [the soundtrack recovery record](docs/SOUNDTRACK_REGRESSION_RECOVERY_2026-11-28.md#main-integration).

## Concurrent-chat integration and release safety

- Treat `main` and `legacy-transfer-integration` as independently moving lines of work. Fetch both before editing or building; compare the exact commit IDs and their merge base. Preserve other chats' source changes, not just their build numbers.
- Never force-push, reset another branch, replace an entire repository snapshot, or promote a build merely because it finished most recently. Before integration, compare changed files on both sides. Merge disjoint changes byte-for-byte; resolve overlapping changes explicitly, preserving both behaviors and tests.
- Keep immutable recovery refs for both tips before a significant integration. After merging, verify both previous tips are ancestors of the integrated commit and inspect the resulting file delta. Immediately before any promotion, fetch current main again and require an ordinary fast-forward from its exact current tip. If it moved, reconcile and re-run affected gates, rather than overwriting.
- The legacy transfer line contains unpromoted character-card, household restoration, and versioned save work. Do not discard it when updating main. New ordinary native worlds use v57 peer-meeting history; the transfer candidate adds v58/v59 archives and can read earlier candidate v57/v58 tails. Do not casually reuse these version numbers or weaken the stock PS1 16 KiB heap/stack gate.
- Cite exact commit SHA and Actions run/artifact ID for delivered builds; distinguish main, native transfer candidate, ordinary soundtrack, and full-content variants. Build artifacts from simultaneous runs are not interchangeable. An in-progress or cancelled build is not verification. Keep verified older downloads available until all replacement gates pass.

### Concurrent integration checkpoint, December 11, 2026

Main `2132ddd653c3f2eaaac2b4960e709d1f4a1db724` and transfer tip `8d6a43ae57f86525e228c62ff9449452ebf1283c` were reconciled by retaining both lines as Git ancestors. Recovery refs: `checkpoint/concurrent-main-079fb8c` and `checkpoint/legacy-transfer-bbaaf3d`. Main renderer work through `2132ddd653c3f2eaaac2b4960e709d1f4a1db724` is incorporated in the transfer candidate; the five rendering/test files from the first merge and three from the follow-up were taken exactly from main. Transfer source and tests remain separate from the production main build until verification. See [the transfer notes](docs/LEGACY_TRANSFER.md) for the candidate's current limitations. This is an ancestry and source-delta checkpoint, not a claim that every later concurrent change or all native builds have passed.
