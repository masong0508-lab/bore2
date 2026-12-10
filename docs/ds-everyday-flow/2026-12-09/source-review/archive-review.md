# Independent archived DS evidence audit review

**Verdict: approved for the stated archived identity/receipt scope. No unresolved findings.**

Reviewed helper: `.bore2-generated/ds-next-flow/audit_ds_evidence.py`.

Corrected helper SHA-256: `65aea08f59fa3735b3667cbda408921336ccea994736ecb729a85e43be62d80e`.

Reviewer: `/root/everyday_flow_review`. No tracked source or existing native evidence was edited. Private test directories contained symlinks to the original files; each changed test file was unlinked before writing its replacement.

## Findings and verified corrections

1. The original helper trusted symbol addresses/sizes from the manifest without comparing them with the selected ELF. Changing `symbols.funds.size` from 4 to 1 still produced a passing audit. The corrected helper independently reads the actual ELF symbol table, requires the complete expected symbol inventory and compares addresses and sizes before decoding any snapshots. The household active/minute tick aliases match the native `live_pacing` layout used by the maintained decoder.
2. The original helper accepted nine refusal records even if one required case was replaced with a duplicate. The correction requires the exact nine distinct case names. It also requires literal JSON boolean true for both the overall refusal result and each rejected flag; string values cannot pass by truthiness.

The reviewer reran five negative cases against the corrected helper. All returned exit code 1 and a structured `passed: false` report:

- Wrong native symbol size.
- A duplicated refusal case replacing a required case.
- A string `false` in the overall refusal-pass field.
- A string `false` in one rejected field.
- A mismatched result ROM hash, retained as a negative control.

Original failures are preserved in `archive-audit-probe-red.json` and the original helper copy `archive-audit-reviewed-before.py`. Corrected negative results are in `archive-audit-probe-verified.json`; the maintained reviewer probe is `audit_probe.py`.

## Positive checks on frozen normal artifacts

The corrected auditor accepts all three completed normal evidence bundles under `local-native/42c34df1f92e/normal`, using their actual ROM, ELF and selected 126-track bank. The expected source commit is `42c34df1f92e36e508f61f64900d2e80b0523927`.

| Bundle | Recorded native-gate checks | Screenshots audited | RAM captures decoded | Fixtures reconstructed |
|---|---:|---:|---:|---:|
| catalog | 34 | 22 | 2 | 0 |
| services | 250 | 63 | 63 | 7 |
| household | 46 | 14 | 11 | 1 |

These are read-only checks of archived identities, receipts and data; the emulator was not run. Full reports are in `archive-audit-positive-verified.json`.

## Trust and reporting scope

The script checks exact source inventories against the requested git commit, ROM/ELF/bank hashes and embedded bank bytes, actual ELF symbol metadata, fixed input/capture recipes, recorded state against decoded RAM and telemetry, PNG/PPM pixel equality and receipts, disclosed save-fixture reconstruction, and the required refusal receipts. Local decoding modules are compared with committed bytes before import. The reviewed decoder calls do not rewrite native evidence.

The `native_checks` output is the retained native gate's recorded count. It must not be described as a fresh emulator run or as all gameplay assertions being independently executed again by this helper. The helper performs its own receipt/data checks and re-evaluates archived household state. CI run origin, workflow head and artifact association remain part of the outer release audit.
