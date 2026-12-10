# Combined DS native verification

Source: `42c34df1f92e36e508f61f64900d2e80b0523927`. Tree: `77bbc162bd3e765c84e886ebc0f47324ec88e23e`.

**PASS: all 19 steps**, with source bytes, tree and both banks unchanged. All 316 pinned source/workflow files and every gate manifest were rechecked after execution. No test or source edit was required during this run.

| Release-ROM gate | Normal 126 tracks | Candidate 127 tracks |
|---|---:|---:|
| Purchase, save/reload and paid work | PASS | PASS |
| Existing full play-flow | 65 passed | 65 passed |
| Modal ownership | 70 passed | 70 passed |
| Furnish catalog | 34 passed | 34 passed |
| Physical services | 250 passed | 250 passed |
| Household care/save/cold Continue | 46 passed | 46 passed |

The unchanged Needs Off assertion passed in both builds. The care replay reached existing ordinary kitchen furniture, recovered hunger from 20 to 55, preserved the controlled resident, paused during Household, and exactly restored saved member data on cold Continue. Ten representative final screenshots were visually inspected; their hashes and observations are in `visual-inspection.json`.

Historical writer d78 loaded with matching trait checksum 1141753146 and world generation 3. Historical writer d82 loaded with the same checksum and world generation 7. The maintained island/stairs replay passed all 16 interactions. These compatibility gates use separate instrumented ROMs; the six release replays above use ordinary ROM input without game test hooks.

## Exact release artifacts

### Normal — 126 tracks

- ROM: `fdc9cbc0e9669c238c5e6908c87e5ccba3a23964de33ae8aa8218f11ecb7678c` (22550016 bytes)
- ELF: `c7581e18ddfced6e93ab369f97b85c143977b24b8d88cf585bdb41878e17d42b` (1466064 bytes)
- Bank: `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2`

### Candidate — 127 tracks

- ROM: `68f56edfc12d348e5a2f7dedc6fc86f601e0903eda0b18cb2c691067b86f8d39` (22945280 bytes)
- ELF: `c7581e18ddfced6e93ab369f97b85c143977b24b8d88cf585bdb41878e17d42b` (1466064 bytes)
- Bank: `9c130429a3edb8e41e4102c614e5f44933a038bde468ce273ed8cf91d49d480b`

Both release ELFs are byte-identical. The ROMs differ by their independently verified embedded soundtrack banks.

## Evidence

`suite.json` preserves every step result and the complete source snapshot before/after. `receipts/` has individual command/build receipts; `logs/` retains raw outputs. Each release subdirectory retains its ROM/ELF and the maintained gate manifests, exact observed states, saves and screenshots. `normal-regression/` contains the current historical reader and island/stairs builds. `final-audit.json` rechecks the delivered local bytes and manifest/source identities.

Scope is local emulation and an 8 KiB EEPROM save. This does not claim physical-hardware or 64 KiB flash certification. No failures occurred in this combined run.


## Publication identity

The coordinator published the reviewed source as `793b412f879082cecc29408dbf0e7f7c14a34ac6`. The native run remains pinned to `42c34df1f92e36e508f61f64900d2e80b0523927`; its manifests and receipts are not relabeled. Both local Git commit objects resolve to tree `77bbc162bd3e765c84e886ebc0f47324ec88e23e`, verified in `same-tree-publication.json`. The changed commit identity does not change the checked source bytes.
