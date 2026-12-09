# Independent whole-branch review — console clarity

Date: 2026-12-09
Reviewer: `console_clarity_review`
Branch: `continue/console-clarity-20261209`

## Verdict

**APPROVE the reviewed implementation and CI integration for publication to the native verification stage. No blocking code-correctness, spec-compliance, or workflow-contract defect was found. This is not release certification.** The normal and candidate native jobs, exact-source/binary identity checks, stock PS1 memory gates, and inspection of the affected screenshots still must complete successfully before these console builds are delivered as verified.

This review does not request another user approval. The existing authorization to publish verified changes to `main` remains the coordinator's authority.

## Exact reviewed revision

The review and focused executions were against uncommitted work on base/HEAD:

`72d67e5657ebb1ac2438ed45625e8bf24f958481`

The final reviewed snapshot is recorded in `whole-branch-review-snapshot.json`, beside this report:

| Identity | SHA-256 |
| --- | --- |
| `git diff --binary HEAD` | `a83e9f5d51072e898b9690159e9623d63c7e590e8e12c00153a4776ad93065b9` |
| Canonical sorted JSON mapping all 26 reviewed paths to their content SHA-256 | `ea2313fd118ad45de495b6816c050c60cfbeaceb53b7ed36c34719175aeb2b5c` |

The second identity includes the new tests and documentation that a normal tracked diff omits. It covers the four changed workflows, `.gitignore`, the design/plan, the console-clarity note, DS README/history, the four changed shared production files, DS production main, and all new People/population/DS tests. Generated `world_coherence_results.json`, later evidence curation, and this review's own files are outside that content digest. The source/test files were stable through the focused executions; the final snapshot includes the public note's correction to 500 DS checks.

## Findings by severity

| Severity | Location | Finding / disposition |
| --- | --- | --- |
| Blocking / high | Reviewed production and test/workflow scope | None identified. |
| Medium | Reviewed production and test/workflow scope | None identified. |
| Low, resolved during review | `docs/CONSOLE_CLARITY_2026-12-09.md:25` | The narrative initially retained 486 checks after the DS suite expanded to 500. The coordinator corrected the count; the final reviewed snapshot says 500. |

Native execution remains an explicit acceptance requirement, rather than a discovered code defect. The distinction matters: a verifier's self-test, successful host extraction, shell parsing, or successful compilation cannot establish that a native replay reached its intended screens or that its captures are readable.

## Production correctness and spec checks

### Shared PS1 / Dreamcast People directory

Reviewed `src/main.c:1767` onward, the `ST_DIR` dispatch arm at `src/main.c:6275`, and `src/pop.c:249` / `src/pop.h:43`.

- `dir_open()` snapshots the bounded, nonempty household prefix, clamps an old selection, resets the detail/member state, and collects all five totals once. The normal directory and phone paths do not call the live simulation dispatcher while those modal screens are active, so the cached prefix/totals remain valid until reopening.
- Start is handled before detail/list logic and always exits to gameplay. Circle/B backs out of detail first and otherwise respects `sub_back`. Empty populations are handled without dereferencing `pop_fam`; the render path separately guards empty/invalid detail state.
- L1/R1 moves 13 rows, matching `DIR_ROWS`; L2/R2 retains 150-household movement. The member selector is bounded to the six rows actually drawn.
- The exit-frame dispatcher renders the destination rather than another stale directory card. The focused harness executes the actual production switch arm for phone, pause, and life destinations.
- Household type, count, settlement, member name/age, job/activity, address, and footer occupy measured separate regions. Actual shipped-font glyph geometry is tested in all three font looks and both console mappings. Native glyph correctness remains a separate runtime check.
- Taxi affordability, exact trait-adjusted payment, destination household and door arrival use their existing production paths. The revised hint preserves the actual computed fare.
- `pop_counts_where()` skips the same `PF_GONE` records as `pop_count_where()` and uses the same `pop_where()` result. The scheduler returns the five contiguous `AT_*` enum values, so the aggregate indexing follows its existing contract. No save/population field or schedule rule changed.

### DS / DSi input ownership

Reviewed `ports/dsi/source/main.c:3691`, `:5338`, `:5456`, and the call/diagnostic hooks at `:6124` onward.

- The modal predicate includes Menu, every popup including Contacts, Jobs, Songs, Travel, Crafting, Farm, minigames and options. Rendering uses the same predicate to suppress the camera toolbar/prompt.
- Back/Start precede touch. The dispatcher remembers modal ownership at entry, and returns after modal touches/transitions and minigame dispatch. Closing or opening a modal therefore cannot fall through to user camera mutation in that pass.
- Existing modal touch handlers remain reachable with `cam_on` set, and the visible Menu touch control has an explicit route while the camera tool is selected. Contacts no longer resets the camera preference.
- Suspended drag state is cleared on modal entry/exit; a held stylus cannot resume an old drag. New deliberate live drags and pad camera actions retain their paths.
- Trait-page member switching, skateboard input and its existing Select follow toggle, Songs controls, Contacts navigation/calling, and minigame ownership remain reachable. Menu pad navigation while riding now correctly goes to the Menu.
- The main caller retains the returned consumed-button mask. Diagnostic camera mutations are covered by ownership guards; simulation cadence and natural yaw/follow smoothing remain outside the extracted input dispatcher. Independent title/options/create/map/buy/build branches were not refactored.

### Planned-pack copy and DS documentation

Reviewed `src/pack_ui.c:158` onward, `ports/dsi/README.md`, and `docs/DS_PORT_EARLY_HISTORY.md`.

- The planned page presents a gameplay preview, unavailable status and return guidance. The 25-card table, reservation fields, installed-pack instructions, status calculation and rewards are unchanged.
- The DS entry point describes the maintained restore/build/test workflow and separates normal 126-track output from the 127-track candidate. It does not imply enhanced DSi or physical-console certification.
- A byte-for-byte suffix comparison confirmed the history document preserves the complete prior README after its historical preface.

## Native harness and workflow review

### People fixture / replay

Reviewed `test/native_people_fixture.h`, `test/native_people_smoke.sh`, and `test/native_people_verify.py`.

- All new shared-game fixture state and renderer row counters are guarded by `NATIVE_PEOPLE_SMOKE`; normal release builds do not enable them.
- The fixture chooses an interior generated six-member household and performs one initial entry. Subsequent navigation is driven through native pad input. The trace checks the expected button masks, list/detail transitions, six/13 emitted rows, 13/150 household movement, return to phone, and Start exits at both levels. It also checks simulation time remains fixed while the directory/phone owns the screen.
- Dreamcast page, large-jump and phone inputs match the existing physical trigger-chord mapping. PS1 replay disables expanded RAM; the verifier requires a 2 MiB RAM dump and `ram8 == 0`.
- `test/native_people_smoke.sh:43` invokes the unchanged PS1 heap/stack checker with its default **16,384-byte** floor. The normal release and candidate release workflows retain their existing independent memory checks.
- Source/route hashes, selected catalog count, exact selected bank bytes, packaged disc bank bytes and image hashes are recorded. Normal and explicit override builds are distinguished as 126 versus 127 tracks. The PS1 script explicitly clears a previous CMake override when called for baseline content.
- Screenshot checks combine native dimensions/color content with row-band pixel evidence. Those are useful automatic rejection checks, but are not a substitute for examining the captured list/detail screens. The exact native route/timing has not yet been executed in this workspace.

### DS replay

Reviewed `ports/dsi/test/ds_modal_input_smoke.sh` and `ds_modal_input_check.py`.

- The script consumes the existing matching release ROM and ELF rather than enabling a game fixture. It clears POKE and records the supplied runner identity; if required exact-frame/RAM diagnostics are absent it rebuilds the repository runner against the restored core.
- The selected BDM2 bank must exactly match the embedded release ROM bank. The manifest identifies the ROM, ELF, source, selected track count/bank, route, runner and symbol addresses.
- The route fixes the free camera before modal comparisons to avoid confusing natural follow with user-input movement. It exercises each camera key separately in Menu, Menu-to-Job touch, B/Start close with held touch, subsequent fresh drags, restored zoom, and the visible Menu touch action while Cam remains enabled.
- Exact-frame telemetry must agree with decoded full RAM snapshots. All expected screenshots must exist and be nonblank. Runtime music initialization must report the selected 126/127 count, and simulation time must advance during Menu. These acceptance predicates were inspected, but no actual native DS execution is claimed here.

### Workflow output contracts and bank separation

Reviewed `.github/workflows/build.yml`, `build-dreamcast.yml`, `build-ds.yml`, and `toukebox-integration.yml`.

- Normal PS1 and Dreamcast jobs invoke the People script with their own output roots; normal DS invokes the existing release-ROM replay. Candidate jobs invoke the same scripts with the corresponding selected bank environment and separately named output roots/artifacts.
- People artifact paths match the scripts' manifests, result file, routes, symbols, RAM dumps, captures and logs. PS1 additionally retains `memory.txt`; DS uploads the complete `modal-input/` evidence directory.
- The candidate bank artifact is produced once and downloaded within the same workflow run. The console source checkouts use the workflow source revision. No existing required gate, memory threshold, or 126/127 selection contract was removed.
- All four modified YAML files parse successfully. Native runner/toolchain acquisition, first-run timing and actual image output are still only validated by executing those jobs.

## Verification performed by this reviewer

| Check | Observed result |
| --- | --- |
| `bash test/people_directory_test.sh` | PASS for PS1 and Dreamcast: selection clamp; 13/150 navigation; Circle/B and Start; empty input/render; production exit-frame routing; one-pass opening totals; taxi fare/destination; 3,480 rendered screens, 3,003 list rows and 10,164 member rows per mapping. |
| `bash test/pop_counts_where_test.sh` | PASS: all five totals exactly match for 1,848 generated/time/day/gone cases; 13,898,500 old schedule entries versus 2,779,700 aggregate entries; empty totals reset. |
| `python3 ports/dsi/test/ds_modal_input_test.py --dstest` | PASS: 500 production-dispatcher checks, zero failures. The coordinator separately reran the final release variant successfully. |
| `python3 test/native_people_verify.py --self-test` | PASS: synthetic expected trace accepted; seven faulty input/state/row/time traces rejected. **No native replay performed.** |
| `python3 ports/dsi/test/ds_modal_input_check.py self-test` | PASS: synthetic expected states accepted; ten faulty/missing-telemetry cases rejected. **No native replay performed.** |
| `bash -n` on both new native shell runners | PASS. |
| YAML parse of four changed workflows | PASS. |
| `git diff --check` | PASS. |
| DS historical README preservation | Exact old README retained after the archive preface. |

Also inspected the coordinator's `portable-gate.log`, which records `PORTABLE CONSOLE GATE PASS` across 66 applicable checks. That log is supplied integration evidence, not a claim that this reviewer reran all 66 checks. The final DS and People focused executions cover the relevant late test-suite refinements.

## Required remaining release evidence

1. Successful exact-source normal PS1, Dreamcast and DS workflows and the separate 127-track candidate workflow, including the new native gates.
2. Successful stock PS1 memory checks on the actual release and fixture ELFs, with at least 16,384 bytes free.
3. Inspection of native People list/detail/six-member captures and native DS Menu/Job/restored-camera captures. Investigate actual failures before changing timing or acceptance thresholds.
4. Match the delivered release file hashes to the verified workflow artifacts. Keep the instrumented People replay images separate from playable release builds and preserve candidate labeling.

No physical-console performance, enhanced DSi, general FPS, or full-interface audit conclusion follows from this review.
