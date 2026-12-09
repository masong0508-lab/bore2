# Console clarity source review

These records support the console clarity pass based on main `72d67e5657ebb1ac2438ed45625e8bf24f958481`. Source reports distinguish local host verification from native execution, which must come from the selected-source CI runs.

## Host evidence

- `portable-gate.json` maps 66 deduplicated commands to the normal console workflows. `portable-gate.sh` and `portable-gate.log` retain the full successful local run.
- The initial attempt stopped because a sparse checkout omitted tracked release tooling. Its incomplete log is retained as `portable-gate-missing-release.log`; the missing files were restored from the same HEAD before the complete run.
- Task 1 retains behavioral RED against the base production source, actual shipped-font overflow, final GREEN for both console mappings, and the population parity/count result.
- Task 2 retains behavioral RED against the base inline dispatcher, a separate direct-Menu-touch RED, and final release/DSTEST GREEN with 500 checks each.
- Root independently repeated the final People and DS release suites after the worker edits were frozen. Their complete outputs are `root-people-final.log` and `root-ds-final.log`.
- The 66-command run preceded the final added assertions in the focused test harnesses; the final focused reruns cover those additions. Native fixture/linking and runtime acceptance are separate CI gates.
- `pack-copy-metrics.c` is a temporary production-font measurement harness, with its output retained. Existing pack status/reward tests are in the full portable gate.

The task reports retain their original working-log paths. The selected logs are preserved in this directory under their basenames. Native missing-tool logs record an honest NOT RUN locally; verifier synthetic checks are not emulator results.

## Review and release

The workflow report records the unchanged pre-existing gates and added normal/candidate native gates. The collection plan specifies exact-source job/artifact verification, release-image comparisons, and the difference between release-ROM DS evidence and instrumented PS1/Dreamcast evidence. Native results and delivery identities are recorded separately after CI.
