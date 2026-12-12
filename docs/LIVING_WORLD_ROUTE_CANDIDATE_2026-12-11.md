# Native living-world route graph candidate

Base: 6e5f2ca7e809fe5784b4e08637985a6c47bd2a72. Candidate only; do not promote over concurrent main/transfer work without native gates.

- A bounded directed search visits up to 64 junction/heading states, using at most 128 bytes for its two queue/first-move arrays. It returns the first legal turn on a shortest in-window path, including detours around disconnected streets.
- A lazy 16-byte edge cache and three integer keys validate full physical road segments against the loaded floor, and invalidate on world tile stamp, window change, or traffic clear. Existing junction rights, collisions, speeds and car struct stay unchanged.
- If the destination is outside the current window, or no complete path exists, the old greedy/exploratory policy remains. This is not a persistent offscreen vehicle system, arrival parking, or saved trip ledger.
- Portable C route test: 131,072 directed decisions compared against an independent shortest-path relaxation, passed locally with address and undefined-behavior sanitizers. Existing real traffic host fixture adds a detour, tile edit, and severed lane case. Integrated native compilation, memory gates and frame-rate measurements remain pending. No new save fields or renderer changes. DS/DSi and Android traffic are not changed by this native candidate.
