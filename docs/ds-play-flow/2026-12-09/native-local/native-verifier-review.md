# Independent DS native verifier and workflow review

Reviewed on 2026-12-10 against final checker commit `83788c3ef58d3690a287aed60647e2e49081d6f4`, the Task 3 brief, and the approved design. Application source is unchanged from the separately approved `a1f57ef` game source. The workflow/documentation integration is `d4bd5b7`.

## Verdict

**Native checker and workflow quality: APPROVE.** Both reported verifier defects are closed. No open Critical or Important finding remains in the reviewed checker or workflow changes. The actual normal-bank evidence passes the strengthened checks, including exact zero-tick cold Continue and first-frame Map returns.

**Normal 126-track play-flow acceptance: PASS, independently reviewed.** The completed replay records 65 passing checks, 54 screenshot captures, and 40 full-RAM archives. I reviewed the checker source, actual result details, selected screenshots and state snapshots, and independently checked the source/build/evidence hashes. I did not rerun the replay or already-passed test suites.

**Whole-release verdict: pending remaining acceptance.** This verdict permits the coordinator to finish the candidate replay and remaining local historical-save, purchase/save/load/job, deletion, and modal gates. It does not claim those remaining runs, exact-source CI, final downloadable packages, physical cartridges, or enhanced DSi mode have passed.

## Findings and resolutions

| Finding | Resolution and exact reference |
| --- | --- |
| The original seed-mutation guard altered telemetry while `evaluate` read the relevant seed from RAM; a valid run would fail the guard because the synthetic inconsistency was not rejected there. | Closed. `ds_play_flow_check.py:501` now checks every declared RAM snapshot against its exact-frame telemetry inside `evaluate`, the same entry point used by the corruption guards. The final actual run passes the seed corruption guard and the other telemetry mutations at `ds_play_flow_check.py:615`. |
| Original Continue comparisons omitted saved member positions/floors and persisted trait events/completed-wish fields; Map preservation checked only the controlled member's pose. | Closed. `persisted_members` at `ds_play_flow_check.py:439` includes the progress fields; `member_poses` at line 446 compares every member's x/y/storey. `save_poses` at line 450 and the independent trait-extension decoder at line 455 derive expected values from the actual journal. The decoder's offsets and version/length validation were checked against production `ds_trgame.h:151`. |
| Later Live checkpoints allowed autonomous movement between loading/returning and observation, making full-position comparisons either misleading or falsely failing. | Closed. Cold Continue queues an ordinary Start input during loading and requires Menu open plus exact saved active ticks, minute fraction, and game minutes (`ds_play_flow_check.py:548`). Map return chooses the first Live frame in a declared three-frame window and requires the same timing phase as the paused Map snapshot (`ds_play_flow_check.py:520`); it never substitutes a later frame after a failed comparison. |

### Open findings

- **Critical:** none.
- **Important:** none in the reviewed changes.
- **Minor:** no blocking or corrective code finding. The evidence-scope qualifications below must remain in the release record.

## Why the checker establishes the claimed behavior

The pristine route starts from an absent save and uses visible title, menu, row, tab, and pad controls. It checks the new default day/need/pause values, a 240-tick minute, menu pause, household switching, safe Map returns, independent day/need/speed settings, 480-tick minutes at the longer day setting, Needs Off, Help, Save and title, replacement confirmation cancellation, and direct cold Continue.

The separate six-member fixture is disclosed as an initialization step, derives from that pristine run's real save, and records its byte edits and input/output hashes. It includes a baby, nonzero controlled member, valid stair/upper landing, distinct member positions, identity and family values. Subsequent assertions follow normal buttons and touches. No hidden legacy-grid touch targets, RAM writes, or game test hooks are used by this release-ROM replay. The shell clears POKE/DBGPC/RTCNOW and propagates emulator and verifier failure (`ds_play_flow_smoke.sh:5`, `ds_play_flow_smoke.sh:37`).

The cold-load comparison deliberately compares x/y and storey, rather than every transient target coordinate: production `sav_apply` intentionally cancels actions and resets tx/ty/wx/wy to x/y. Travel checks deliberately allow arrival relocation and ordinary progress while verifying household identity/control, owned lots, and return-home floor/furniture structure. These are reasonable player-state expectations rather than blanket byte equality across different gameplay situations.

The checker requires exact-frame telemetry, full 4 MiB RAM, CRC-valid decoded saves, and all declared screenshots. It checks the selected complete bank is embedded in the ROM, retains the exact ELF, and verifies that ROM, ELF, source files and selected bank still match the inputs recorded before replay (`ds_play_flow_check.py:598`). The mutation guards exercise timing, world identity, control, settings, new-life confirmation, household size, upper storey, saved position, trait events, and completed-wish bytes. Compressed RAM is verified by round-trip equality before raw dumps are removed (`ds_play_flow_check.py:644`).

## Completed normal replay evidence

Evidence directory: `/workspace/scratch/afa59f52f896/ds-release-normal/play-flow`.

| Identity | Value |
| --- | --- |
| Replay source | `83788c3ef58d3690a287aed60647e2e49081d6f4` |
| ROM bytes | `22544384` |
| ROM SHA-256 | `054a2f2a4e2c1df39abe5a513f106729e13472cb08a81b2acd73c57372332544` |
| ELF SHA-256 | `498a5f7d4d64425e2870206053c139184d0c5655d40058945c981280ec963d53` |
| Track count | `126` |
| Selected-bank SHA-256 | `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2` |
| Runner SHA-256 recorded by replay | `8824a700ead3795a6a7dcb0bb05338cb89614d0fa8174039df46028e8bc3a92f` |

The independent evidence audit found the actual ROM, build ELF, retained ELF and selected bank hashes equal to the manifest; all 251 source-file hashes equal to the current frozen source; every one of the 40 compressed RAM archives equal to both its compressed and decompressed hash receipt; and all 54 PPM captures equal to their receipts.

Actual cold Continue at `resume:280` has Menu open, active ticks `2651`, minute remainder `377`, game minutes `707`, and saved control/inspection member `1`. The six-member cold Continue at `travel:180` has Menu open, active ticks `3007`, remainder `253`, minutes `708`, and control/inspection member `4` on storey `1`. Both timing comparisons report zero resumed ticks and exact persisted member comparisons pass. The Map-return checks select frames `1780`, `2020`, `940`, and `1220`, each before a simulation advance.

I visually inspected the final native Home, Time, six-row Household, baby inspection, new-life confirmation, and How to play captures. Their named rows, options, confirmation message and bottom controls are present and readable at native size. The Time preview and row values agree: Needs Off, Pause in menus On, and Real time Off. No screenshot defect was found in those views.

## Maintained routes and workflows

The existing native-script changes retain their prior assertions. Most change only the new-life entry to visible A. The historical writer keeps its original title coordinates and the new reader uses direct Continue (`ds_oldsave.sh:19`). Purchase/save/load and Career routes now use named rows. Safe deletion retains both confirmation taps and adds a bytewise no-change assertion after the first tap plus visible-title-row checks.

The modal checker retains camera ownership, held-touch close, fresh-drag and zoom assertions. Its timing expectation changes from advancing behind the menu to the requested default pause. The screenshot sanity check now counts complete colors, allowing legitimate flat menu palettes; selected real captures were visually reviewed rather than treating that coarse check as a readability proof.

The standard workflow adds the three new host regressions (`build-ds.yml:17`) and the native play-flow gate (`build-ds.yml:162`) before naming/uploading the ROM (`build-ds.yml:303`). The candidate workflow adds the same host regressions and runs the native replay with its explicitly selected 127-track bank (`toukebox-integration.yml:162`). Evidence uploads use `if: always()`; this does not bypass a failed test step. No existing gate was removed by the workflow diff.

The supplied `/workspace/scratch/afa59f52f896/ds-native-gates/results.json` records all ten maintained instrumented gates passing: island, homes, town audit, skating, skate controls, character cache, visual atlas, roof/stairs, cutaway, and outings. Its build source is `d4bd5b7`; only the checker changes between that commit and `83788c3`. I inspected this aggregate result and source relationship, without claiming independent execution of those ten gates.

## Scope qualifications and remaining acceptance

- The fresh-life fixture's completed-wish bitsets are zero. The checker compares their actual bytes and rejects altered values; it does not establish restoration of nonzero completed-wish bits for every member. The maintained historical-save gate separately exercises nonzero player wish bits. Captured trait events include nonzero progress, but not every member starts with nonzero counters.
- The equality projection covers the named identity, need/life, family, trait/event/wish, and pose fields. It is not a claim that every serialized byte or every transient action field remains identical across loading or travel.
- This replay uses the runner's 8 KiB EEPROM configuration. Physical EEPROM behavior, 64 KiB flash, physical-console performance, and enhanced DSi mode are outside its evidence.
- Source/build hashes and trusted build logs establish identity together. A hash manifest alone does not prove the compiler's provenance; final exact-source CI and package-byte checks remain required release evidence.
- The candidate replay and remaining local historical-save, purchase/save/load/job, deletion, and modal results were still pending when this review was written. Exact-source successful CI and final separate normal/candidate package identities must be attached before whole-release completion is reported.

