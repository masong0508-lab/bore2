# BORE 2 continuation

- Start new integration work from a freshly fetched `origin/main`. Compare existing work branches and merge or forward-port their verified changes where needed.
- Push verified changes to `main` as a fast-forward. Open a new pull request only when the user requests one.
- Use the normal PS1, Dreamcast, DS/DSi, and Android build workflows for their default 126-track bank. The full-content candidate workflow verifies the 127-track bank against the same source and retains its separate artifacts.
- Keep the explicitly withdrawn audio-only candidate, prebuilt toolchain branches, and unfinished work available on their existing branches. The previous integration decisions are in [the soundtrack recovery record](docs/SOUNDTRACK_REGRESSION_RECOVERY_2026-11-28.md#main-integration).
