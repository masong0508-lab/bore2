# Task 2 — physical DS services and activity access

**Completed source:** `7560a0a`, branch `work/ds-services-20261209`, isolated worktree `bore2/.worktrees/ds-services`. The worktree is clean. No workflows, shared console code, generator rules, save formats, IDs or soundtrack content were changed.

## Result

Travel, campfire Craft and the Farm ledger now use full-width named rows, explicit focus and common action handlers for touch and pad. Up/Down selects; A chooses once; Left/Right pages; B/Start closes. Farm also uses L/R for its three named tabs. Travel keeps all five destinations, Craft all six recipes, and Farm every Build, Market and Contracts row, including the seventh Collect entry. The visible Back button is separate from the final list row.

Service rows show actual prices, household funds or materials and the relevant prerequisites. A rejected choice remains selected and paints its reason. Successful Craft and Farm results remain visible. The HUD hashes the contents of reused message buffers, preventing repeated messages at the same address from leaving the old text onscreen.

Contacts now shares one availability predicate between rendering and execution. Caller age, relationship, daily call/time rules and known loaded-citizen work/school/sleep are enforced together. Refusals preserve the selected person and page; a successful call retains the existing +18 Social benefit and serialized daily flag. Offscreen contact schedules are not invented.

Physical service policy is preserved. Travel is reached through its existing objects. Vehicle activities offer and revalidate the shared nonzero road/water/air site after the approach, then open the existing site-specific target list. The native water and air routes reach both boats and all three aircraft; the public-site lists do not gain the separate police target.

## Changed files

- `ports/dsi/source/main.c`: service state, rows/feedback, shared pad/touch dispatch, Contacts, HUD invalidation, object activity offer and the reached-service fragment.
- `ports/dsi/test/ds_services_test.py`: actual-handler host regressions, with narrow hardware/world boundaries and actual recipe/ledger/site tables.
- `ports/dsi/test/ds_modal_input_test.py`: current Contacts coordinates and service-handler boundary adapter; existing ownership assertions retained.
- `ports/dsi/test/ds_services_check.py`: release-ROM fixture/replay/verifier and refusal tests.
- `ports/dsi/test/ds_services_smoke.sh`: maintained native invocation and the same pinned-runner rebuild fallback as the existing play-flow smoke.

## Verification

| Gate | Observed result | Evidence |
|---|---|---|
| Initial service RED | 59 checks, 33 behavioral failures on baseline | `host-red.log` |
| Final service RED | 69 checks, 41 failures on actual baseline `917f5a7` | `host-red-final.log` |
| Final service GREEN | 69 checks, 0 failures | `host-green-final.log` |
| Existing modal ownership, normal | 613 checks, 0 failures | `modal-green-final.log` |
| Existing modal ownership, DSTEST | 613 checks, 0 failures | `modal-dstest-green-final.log` |
| Existing play-flow/editor/layout | 43 transitions, 42 actual editor checks and 139 layout checks, all passing | `play-flow-final.log` |
| Persistent Contacts C test | Identity, lookup, capacity, protection and daily calls passed | execution output; unchanged policy test |
| Shared world-access C test | Venue anchors, fares and site-bound target selection passed | execution output; unchanged policy test |
| Normal release build | Exit 0 | `build-final.log` |
| Final release-ROM service replay | 250 checks, 63 screenshots, 15 routes, 11,400 frames; selected 126-track bank loaded | `native-final.log`; native `results.json` |
| Evidence verifier refusal tests | All 9 incomplete or corrupted proofs rejected | native `verifier-refusal.json` |

The nine verifier failures cover missing screenshots, a manifest with its screenshot list emptied, an erased named row, missing full RAM, changed ROM identity, an omitted source hash, a changed fixture save, a mismatched concrete fixture field and a missing required route. Required inputs/capture frames come from maintained recipes, not the retained manifest. Full RAM is decoded with actual ELF symbols and checked against exact-frame telemetry. Every declared fixture is reconstructed from its complete raw edits and checked against the actual CRC-valid save. Named-row text checks supplement the nonblank-image check. PPM, PNG and pixel hashes are retained.

Screenshots were visually inspected for the Travel money refusal, Craft success/refusal and second page, Farm second page, Contacts refusal, and the boat/aircraft lists. The final Craft page includes a readable `A: choose` footer and a separate Back button.

## Native inputs and provenance

Invocation used:

```sh
source /workspace/scratch/afa59f52f896/ds-toolchain-local/env.sh
DSRUN=/tmp/dsrun-current bash ports/dsi/test/ds_services_smoke.sh \
  /workspace/scratch/afa59f52f896/ds-next-services \
  --bank /workspace/scratch/afa59f52f896/bore2/.worktrees/ds-services/.bore2-generated/handheld/dsmusic.bin
```

Evidence directory: `/workspace/scratch/afa59f52f896/ds-next-services/services`.

The gate also supports the separate candidate by passing its actual bank file with `--bank`. The build-step `BORE_TOUKEBOX_DS` variable is not assumed to persist to a later workflow step. Root owns candidate and combined-source execution.

| Input | Identity |
|---|---|
| ROM SHA-256 | `4ffa2164ee3392f9ab546bd9f05ca9009c9387772ccf4f26072f3c65bd8c1461` |
| ELF SHA-256 | `f7e5c05855f85da551cf61c7c7e4f95b10fde276de2f7c5e8a2ff1d727ae195b` |
| 126-track bank SHA-256 | `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2` |
| Runner SHA-256 | `8824a700ead3795a6a7dcb0bb05338cb89614d0fa8174039df46028e8bc3a92f` |

The native run happened immediately before the task commit. Its manifest honestly retains checkout base `917f5a7` and dirty status, plus 253 actual source hashes. `source-commit-match.json` independently hashes `git show 7560a0a:PATH` for every captured source input and proves all 253 match the committed source exactly; the original manifest identity was not rewritten. Fresh combined native/CI proof remains the coordinator's release gate.

Bootstrap uses the ordinary New life, enter-home and Save controls. Subsequent fixtures edit that normal 8 KiB EEPROM save: a clear ground-floor plot, a real service object, disclosed positions/resources/age/time and preserved household identities. All gameplay after setup uses actual controls, with no emulated RAM writes or game hooks. The initial world is seed 1234. Its generated map has an air site but no coastal park; the water fixture explicitly uses actual generator seed 2, with its real beach park at `(337,235)`. The air fixture uses seed 1234 at `(923,76)`. Neither classification is spoofed. The saved input, origin, field values and complete raw edit ranges remain in each `*-fixture.json`.

The paid Travel route starts with exactly $35, reaches the island with $0 and the same three named members, explicitly saves, and cold-continues the paid destination. Craft spends the exact spear/raft materials and rejects repeat/empty-row actions. Farm settles prior income before buying the barn, refuses a repeat purchase, reaches Collect, sells first/last-page produce and fills a contract once. Contacts preserves an unavailable selection and grants the valid call once. Site routes approach their flag, open the validated target list, cycle all targets and leave without a charge.

## Integration notes and limits

- Keep Task3's final household-social `arrive` hunk and farm preflight. This task changes only the `WORLD_DS_PENDING` service fragment and the `FC_LEDGER` panel initializer in those shared areas.
- Task3's whole-`arrive` host extraction needs only a narrow `SERVICE_TRAVEL` / `service_open(int)` boundary; root has already added that adapter in `b152dab`.
- The native gate writes under `BUILD/services` and requires ordinary 8 KiB EEPROM, RAMDUMP and DBGMEMSHOTS. It verifies emulator state and screens, not physical cartridge behavior or a whole-game frame-rate claim.
- The release build retains the known linker alignment warning; no new compile failure was observed.
- The fallback from archived `/tmp/dsrun` was exercised. Its source rebuild reaches the expected compile, but this host's GCC14 cannot link the archived GCC13 LTO core in `/tmp/mb`. This is the existing documented local toolchain mismatch, recorded in `native-fallback-build.log`; the native proof uses `/tmp/dsrun-current` and rebuilt pinned libraries. The fallback itself matches the maintained play-flow pattern. CI/compatible hosts may set `CXX` appropriately.
- No source was pushed. Final combined host/native/candidate execution, independent integrated review and publication belong to root.
