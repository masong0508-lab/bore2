# Task 1 — Shared People directory

## Result

Implemented and host-verified against real `main.c`, `pop.c`, `bigmap.c`, `ui.c`, `font.c`, naming, persona, traits, and formatter code. The production-source regression fails against base `72d67e5657ebb1ac2438ed45625e8bf24f958481` and passes against the changes in both PS1 and Dreamcast mappings. Native fixture, driver, source/bank identity checks, replay verification and screenshot checks are implemented and syntax-checked. Native builds/replays are **not run locally** because toolchains/emulators are absent; they remain CI gates. No physical-console or FPS improvement is claimed.

## Changed files

| File | Change |
| --- | --- |
| `src/main.c` | Open-time household snapshot; selection clamp; Back/Start consistency; 13-row pages; empty/invalid guards; measured, fitted text columns; first-name member rows; measured address footer; trait-priced taxi footer; correct exit-frame rendering. Narrow native hooks are excluded without `NATIVE_PEOPLE_SMOKE`. |
| `src/pop.c` | One-pass `pop_counts_where`, preserving the single-total API and `PF_GONE` semantics. |
| `src/pop.h` | New API declaration. |
| `test/people_directory_test.c` | Production-main input/drawing/dispatch/taxi and shipped-font regression. |
| `test/people_directory_test.sh` | Compile both mappings; extract/execute the exact production `ST_DIR` switch arm with unrelated destination renderers replaced by counters. |
| `test/people_population_support.h` | Host boundaries for real generation and compiler instrumentation of real `pop_where` entries. |
| `test/pop_counts_where_test.c` | Compare all five totals with the prior API over generated populations, times/days, departed/dead members, and empty population. |
| `test/pop_counts_where_test.sh` | Population regression runner. |
| `test/native_people_fixture.h` | One entry into an existing generated six-member household, followed by input/state/row tracing; no subsequent navigation injection. |
| `test/native_people_smoke.sh` | Both native console builds/replays, existing bank selection, stock PS1 RAM and 16 KiB guard. |
| `test/native_people_verify.py` | Replay generation, source/bank/image manifest, packaged-bank checks, RAM trace and rendered-row verification, rejection self-tests. |

Full diff including new tests: `.superpowers/sdd/2026-12-09-console-clarity/task-1.diff`.

## Decisions

`dir_open()` snapshots the bounded nonempty family prefix and calls `pop_counts_where()` once. The directory is modal; update/draw reuse this snapshot. No population/save data is changed. The old `pop_count_where()` implementation remains unchanged.

Circle/B returns detail to list, then list to `sub_back`. Start closes either level, including an empty population. Selection is clamped on opening. Detail/member accesses have bounds/zero guards. L1/R1 uses `DIR_ROWS = 13`; L2/R2 retains 150-household jumps. The production `ST_DIR` switch arm renders the resulting Phone, Pause or Life screen immediately after exit.

List type/count boxes have a real gap. Detail rows show first names, with surname retained in the heading. Age/sign and job/activity widths are measured, separated and fitted. Long jobs drop their workplace suffix first, then any remaining overflow is ellipsized. The list address uses actual space remaining beside controller hints. The taxi footer retains the computed fare and adds Start Close; actual payment and selected-home arrival remain unchanged and are tested through the real traits/payment code.

Glyph tests record real sprites from tracked `assets/FONTS.BIN`, not substituted metrics or an assumption that `ui_text_box` truncates. The coordinator restored the sparse-checkout font file verbatim: 49,152 bytes, SHA256 `9e29a8e4caa07fe862bfbe745c299f7176262298dd050c5dd89a963eaf32ea0e`.

## Commands, results and raw logs

Logs are under `.superpowers/sdd/2026-12-09-console-clarity/logs/`.

| Command/check | Result | Log |
| --- | --- | --- |
| Harness compiled with original `git show 72d67e5:src/main.c` and `git show 72d67e5:src/pop.c`, real UI/font/naming/world sources | Expected RED in both ports: stale selection, 15-row page, wrong list Back destination, Start stuck in detail, zero-household unsafe access, stale render, repeated schedules, glyph overflow. Taxi already passes. | `people-directory-red-final.log` |
| `bash test/people_directory_test.sh` | PASS in both mappings; all ten cases including explicit detail Start. | `people-directory-green-final.log` |
| `bash test/pop_counts_where_test.sh` before implementation | Expected RED: new production API missing. | `pop-counts-red.log` |
| `bash test/pop_counts_where_test.sh` after implementation | PASS, exact totals in 1,848 cases plus empty reset. | `pop-counts-green.log` |
| `bash test/build_ui_hints_test.sh` | PASS in both mappings. | `build-ui-hints-green.log` |
| `bash -n` on all three shell scripts; `python3 -m py_compile test/native_people_verify.py`; `python3 test/native_people_verify.py --self-test`; `cc -fsyntax-only src/main.c` with native hooks in both mappings | PASS. Verifier accepts expected trace and rejects seven changed input/state/row/time traces. | `native-driver-checks.log` |
| `bash test/native_people_smoke.sh ps1 .superpowers/sdd/2026-12-09-console-clarity/native-ps1-local` | Exit 2: missing DuckStation regtest or PS1 SDK; not run. | `native-ps1-local.log` |
| `bash test/native_people_smoke.sh dreamcast .superpowers/sdd/2026-12-09-console-clarity/native-dc-local` | Exit 2: missing Flycast runner or core; not run. | `native-dc-local.log` |
| `git diff --check -- src/main.c src/pop.c src/pop.h` | PASS, no output. | — |

`people-directory-red.log` predates restored fonts and is not glyph evidence; `people-directory-red-fonts.log` and the final baseline RED log supersede it. The final baseline run explicitly shows original detail Start failing on both mappings and real `AT WORK: STAR HARBOUR SPACE CENTRE` glyphs extending to x=350.

### Measured host coverage

Each mapping renders **3,480 screens**, checking **3,003 list rows** and **10,164 member rows**, across all three font looks. Additional checks select the widest surname from every u16 surname seed, scan 65,536 first-name seeds per look, exercise six rows at twelve times on all seven days, use the widest sampled production job label and a maximum-length renamed settlement, and test normal/discounted/surcharged/free/max-effect taxi fares. Recorded glyphs remain inside the safe card; same-line runs do not overlap. Dreamcast confirm/back keys are compared with real A/B glyphs.

Population coverage is three seeds, FEW/PACKED populations, SMALL/HUGE household sizes, seven weekdays, eleven clock boundaries and both original and departed/dead-member states. The unchanged single-total API performs **13,898,500** schedule evaluations; the new API performs **2,779,700** for exactly matching totals. This is five versus one schedule evaluations per live person, not an FPS measurement. List update/draw frames perform zero schedule evaluations after opening.

### Native CI contract

Commands are `bash test/native_people_smoke.sh PORT OUT`, with `PORT` equal to `ps1` or `dreamcast`. The existing `BORE_TOUKEBOX_PS1` selects the normal 126-track bank or separate 127-track candidate. Baseline explicitly clears CMake's override so a reused cache cannot retain a candidate.

Outputs: `people_results.json`, `route.txt`, `route.json`, `source-start.json`, `source-bank.json`, `symbols.txt`, `build.log`, `emulate.log`. PS1 adds `config.log`, `memory.txt`, `ram.bin`, `shots/**/frame_*.png`. Dreamcast adds `people_ram.bin`, `people_*.ppm`. There are eleven scripted shots plus the Dreamcast final frame.

The manifest records HEAD, tracked changes, shared/port/header source hashes, fixture/driver/verifier/font hashes, compile hooks, song count, selected bank/catalog hashes, route hash and native ELF/disc hashes. It verifies actual packaged bank bytes and refuses source changes during the build. Fixture artifacts are bound to release source/content; they are not described as identical release executables.

The fixture chooses an existing six-member household away from list edges, fixes the initial clock and readable font, then real controller mappings drive detail entry, sixth-member wrap, return to list, 13/150-household navigation, return to Phone, detail reopening, Start from detail, Phone reopening, list reopening and Start from list. Sixteen samples must match inputs, states and actual emitted row counts; modal time must remain fixed. Screenshots must show thirteen list rows or both lines of all six member rows at their expected captures. The trace is 480 bytes plus 28 bytes of test-only state, excluded from retail.

## Remaining gates and concerns

- Native linking, the stock PS1 2 MiB budget and minimum 16,384-byte headroom, replay timing, screenshots and native packaged-bank checks remain CI gates. Syntax/self-tests do not certify them.
- The small fixture still adds code and 508 bytes of state to its test build. Its exact ELF must pass the guard without bypasses; a failure needs a real memory correction.
- Native pixel-band checks establish rendered text rows. Exact column/glyph bounds are asserted by the production-font host test; retained native captures should also be visually reviewed.
- The counted scan reduction is established independently of console timing. No physical performance claim is made.

No commit, push, branch change or edits to DS/workflows/project docs were made by this worker. The coordinator owns review and integration.
