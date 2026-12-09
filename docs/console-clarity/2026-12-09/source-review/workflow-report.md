# Console clarity workflow integration

Scope: workflow wiring only for plan task 3. No product, test, documentation, git-ref, publication, dispatch, or toolchain changes were performed by this agent.

## Changed workflow steps

| Workflow/job | Added host gates | Added native gate / artifact |
|---|---|---|
| `build.yml` / `world-coherence` | `bash test/people_directory_test.sh`; `bash test/pop_counts_where_test.sh` | None in host job |
| `build.yml` / new `people-native` | Depends on `world-coherence` | `bash test/native_people_smoke.sh ps1 "$PWD/out-ps1-people"`; `bore2_ps1_people_native` |
| `build-dreamcast.yml` / `disc` | Same two People/population commands | `bash test/native_people_smoke.sh dreamcast "$PWD/out-dc-people"`; `bore2_dc_people_native` |
| `build-ds.yml` / `rom` | `python3 ports/dsi/test/ds_modal_input_test.py` | `DSRUN=/tmp/dsrun bash ports/dsi/test/ds_modal_input_smoke.sh "$PWD/out"`; `bore2_ds_modal_input_native` |
| `toukebox-integration.yml` / `native-banks` | All three focused host commands | Existing ancestry and bank checks retained |
| Candidate / `ps1-runtime` | Via `native-banks` | People command with `BORE_TOUKEBOX_PS1` selected; `bore2_ps1_full_bank_people_native` |
| Candidate / `ds-disc` | Via `native-banks` | Modal command on the already built `out` ROM with `BORE_TOUKEBOX_DS`; `bore2_ds_full_bank_modal_input_native` |
| Candidate / `dreamcast-disc` | Via `native-banks` | People command with `BORE_TOUKEBOX_PS1`; `bore2_dc_full_bank_people_native` |

The new normal PS1 native job uses Ubuntu 24.04 and `tools/perf/restore.sh`, matching the existing native PS1 jobs. It avoids altering the Ubuntu 22.04 disc job or replacing its pinned SDK installation.

Native gates are blocking steps. Their evidence upload steps use `if: always()` so incomplete failure evidence is retained; an upload does not imply the native verification passed. Existing normal/candidate artifact labels are unchanged.

## Contracts agreed with implementation owners

People host commands are `bash test/people_directory_test.sh` and `bash test/pop_counts_where_test.sh`.

`bash test/native_people_smoke.sh ps1 OUT` and `dreamcast OUT` honor the existing `BORE_TOUKEBOX_PS1` bank directory. Outputs agreed with the People implementer: `people_results.json`, `source-bank.json`, `route.txt`, `symbols.txt`, `build.log`, optional `config.log`, `emulate.log`; PS1 also `memory.txt` and `shots/*.png`; Dreamcast also `people_*.ppm` and `people_ram.bin`. Upload patterns additionally cover nested PS1 screenshot paths and direct `people_*.png` files. The script owns the actual source/bank manifest and stock 16,384-byte memory check. Its final output schema must be checked against this contract before publication.

`bash ports/dsi/test/ds_modal_input_smoke.sh OUT [BANK]` consumes `OUT/bore.nds` and `OUT/bore.elf`, with no rebuild or test hook. It writes only `OUT/modal-input/`, supports `DSRUN`, and defaults BANK to `BORE_TOUKEBOX_DS` or `.bore2-generated/handheld`. BANK is a directory, not a track count. The implementation owner agreed to record source identity, selected bank/header, ROM/ELF hashes, input route, symbols, raw state/logs and screenshots. Both workflows upload that evidence directory only. Normal/candidate runs happen after the existing `ds_flow.sh` on the same release ROM.

## Dependencies, capacity and selection

- New normal PS1 job: 35-minute job limit and 20-minute native step; needs `world-coherence`.
- Candidate PS1 runtime keeps its bank dependency and existing stream replay; job limit increases from 40 to 60 minutes for the additional 20-minute native step.
- DS native step has an 8-minute limit. Existing DS job limits and dependencies are unchanged.
- Dreamcast native steps have 15-minute limits. Candidate Dreamcast job limit increases from 35 to 50 minutes. Its existing dependency installation gains Pillow/EGL/Mesa for native screenshot execution, matching the normal native environment.
- No runner disk cleanup, release image pruning, stock RAM change, save change, or headroom-gate change is introduced. Evidence uploads deliberately omit native build directories and disc images. DS uploads only the dedicated evidence subdirectory.
- Normal bank remains implicit126. Candidate jobs explicitly use the existing generated127 bank directories; bank generation and packaged-music verification steps are preserved.

## Trigger behavior

`build.yml` runs on pushes and manual dispatch. DS push paths already include `ports/dsi/**`; Dreamcast push paths already include `src/**`, and now also include the new People/population/native-test filename families so test-only repairs rerun the gate. Candidate pushes to `main` already include `src/**`, `ports/**`, and `test/**`, covering every selected product/test change. No manual dispatch inputs or candidate branch policy changed.

## Validation executed

`git diff --check` exited 0.

Python/PyYAML `BaseLoader` parsed all four workflows, preserving `on` as a mapping key. A structural check compared every existing job step against `HEAD` in order, accepting only the explicitly added candidate Dreamcast package names. It confirmed no existing step was removed/reordered/changed, no new `continue-on-error` bypass, all job executors, all upload artifact names, and all selected paths under the candidate main push rules. Every workflow `run` block was passed to `bash -n` without execution.

Raw output (exit 0):

```text
PASS build.yml: valid YAML, all existing steps preserved, all shell blocks parse; jobs world-coherence, disc, people-native
PASS build-ds.yml: valid YAML, all existing steps preserved, all shell blocks parse; jobs rom
PASS build-dreamcast.yml: valid YAML, all existing steps preserved, all shell blocks parse; jobs disc
PASS toukebox-integration.yml: valid YAML, all existing steps preserved, all shell blocks parse; jobs native-banks, ps1-disc, ds-disc, ps1-runtime, android, dreamcast-disc
PASS candidate main push paths cover all selected production/test changes; dispatch inputs unchanged
PASS all four workflow files checked; no pre-existing gate removed or weakened
```

The corresponding new host and native scripts are being implemented in parallel. Their executable behavior and final output paths are not claimed verified by YAML/shell parsing. Native builds require CI or restored cross-toolchains, absent in this container at reconnaissance time.

## Final native contract follow-up

Both native drivers and verifiers are now present and have been read. DS paths match the initial contract; all evidence sits under `out/modal-input/` and PNG encoding uses stdlib zlib. The People driver's actual PS1 RAM filename is `ram.bin`, so normal/candidate PS1 uploads now explicitly retain it. All four People uploads also retain `source-start.json` and `route.json`. Existing optional `people_ram.bin`/direct-PNG patterns are harmless in PS1 artifacts. No executable step changed in this adjustment.

Revalidation after the adjustment: all four YAML files parsed; every shell block passed `bash -n`; `git diff --check` passed. The offline artifact helper also passed Python compilation. Native replay success remains pending CI, not inferred from this static validation. The inspected schemas and exact required jobs/artifacts are recorded in `release-collection-plan.md` beside this report.
