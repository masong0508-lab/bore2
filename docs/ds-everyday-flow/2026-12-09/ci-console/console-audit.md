# Console source and release audit

## Verdict

**PASS for the owned PS1 and Dreamcast checks and all four playable console variants.** All ten owned console jobs passed on their first attempt, with no failed steps or retries. The five normal console workflows are complete. The three candidate console jobs are complete; the coordinator separately gates the remaining DS/Android integration work before delivery.

Published source: `793b412f879082cecc29408dbf0e7f7c14a34ac6`
Git tree: `77bbc162bd3e765c84e886ebc0f47324ec88e23e`

The handoff is `package-inputs.json`: five audited PS1/Dreamcast playable files for each edition, with absolute collected paths, desired package paths, exact source artifact/run/member identities, byte counts and SHA-256 values. The coordinator adds the matching DS ROM. The separate normal 126-track and candidate 127-track identities are preserved.

## Completed CI

| Workflow or candidate slice | Run | Owned jobs | Result |
| --- | ---: | ---: | --- |
| Normal build and PS1 People | 48469612044 | 3 | PASS |
| Normal Dreamcast | 48469612000 | 1 | PASS |
| PS1 camera, title, film and moving house | 48469612093 | 1 | PASS |
| PS1 stream/memory and taxi | 48469612048 | 1 | PASS |
| PS1 historical memory cards | 48469612203 | 1 | PASS |
| Candidate PS1 disc/runtime and Dreamcast | 48469613946 | 3 | PASS |

Complete API job/step records and relevant job logs are retained under `api/` and `logs/`. Every selected job records the published source SHA and every required step completed successfully. The normal Dreamcast job also confirms that its build leaves the PS1 loadable image unchanged. The existing PS1 v40, v41 and v53 historical cards load the expected household, home, finances and career values.

## Native evidence revalidation

| Evidence | Normal artifact | Candidate artifact | Captures per edition |
| --- | ---: | ---: | ---: |
| PS1 People | 16364404785 | 16365699102 | 11 |
| Dreamcast People | 16365532957 | 16366241476 | 12 |
| Dreamcast Build/cancellation | 16366820051 | 16366675214 | 15 |

All six evidence sets were revalidated from the downloaded archives against the published source. This covers **76 captures and 16 complete RAM snapshots containing 228 MiB of native RAM**. Sixteen representative original captures were visually inspected; their paths, hashes and observations are retained in `visual-review.json`.

Each People artifact's 213 source fingerprints match published Git blobs. Its original route regenerates exactly, and the published verifier reproduces its result byte for byte. All sixteen trace events per replay retain the six-member detail, 13-row pages, 150-row jumps, Back to phone, both Start exits and paused directory time. Dense lists, selected sixth members, controller hints and intentionally ellipsized long location text remain readable in the inspected captures.

The two new Dreamcast Build artifacts retain their instrumented ELF, complete GDI/track set, selected bank/catalog, source manifest, symbols, routes, screenshots and all six 16 MiB RAM dumps. The published verifier reproduces both reports. Before cancellation, the native buttons show A held across consecutive samples on unowned city ground. Held A plus B and held A plus Start both leave Build for Live. Cash remains $15,000, world stamp remains 155, and complete ground-tile, floor and wall hashes plus roof settings remain unchanged. The existing trigger-chord/storey/tool controls also pass.

For the candidate DC verifier rerun, only its absolute CI bank path is rebound in a temporary evidence copy to the exact collected local bank. The path and resulting source-manifest receipt are normalized for report comparison. Source files, gameplay values, routes, raw RAM, captures and bank bytes are not altered. Original downloaded evidence is rehashed afterward.

The actual-handler CI regression separately passes **364 PS1 checks and 365 Dreamcast physical-button checks**, covering owned-lot mutations, held painting, carried-item return/refund, room cancellation, upper storeys, action-menu conflicts and positive controls. The native added cancellation route specifically covers the held-action exit defect on unowned ground.

## Playable image and music integrity

Normal PS1 artifacts `16365117748` and `16364793259` retain the full/base CHDs, twelve pack patches and raw disc/ELF. The full CHD logical hash matches the audited raw disc, whose embedded bank is exactly the selected 126-track bank. Candidate PS1 artifact `16364519554` retains both CHDs, all twelve patches and the production memory report. Its successful exact-source CI step checks the selected 127-track bank in both raw discs and their CHD logical-hash headers.

Dreamcast playable artifacts `16366490592` and `16366645443` contain the complete GDI and all three referenced tracks. Their descriptor paths, track geometry and packaged soundtrack bytes pass the published verifier. The release ELF/image identities are kept separate from the instrumented native evidence.

| PS1 image | Free SDK heap/CPU stack bytes | Required |
| --- | ---: | ---: |
| Normal production | 20,788 | 16,384 |
| Candidate production | 20,692 | 16,384 |
| Normal People fixture | 17,124 | 16,384 |
| Candidate People fixture | 17,028 | 16,384 |

The normal production ELF and both People fixture symbol tables were independently checked. Candidate production memory is checked against the exported report and successful exact-source build log.

Thirteen console artifact archives passed exact API size/SHA-256, source/run and safe-member extraction checks. The coordinator's candidate-bank artifact `16364159731` was reused and independently revalidated, avoiding a duplicate download. The normal console bank was independently extracted from the new normal raw PS1 disc.

## Limits and handoff

People native images are test-instrumented; their binaries are not exported in those evidence artifacts, so their recorded image hashes are CI records rather than offline binary rehashes. Candidate PS1 does not export its raw disc or production ELF; its exact-source CI verification is stated explicitly. No physical-console, physical memory-card or whole-game FPS certification is implied.

Machine-readable results are in `console-audit.json` and the ten files under `audits/`. `package-inputs.json` contains only audited playable inputs.
