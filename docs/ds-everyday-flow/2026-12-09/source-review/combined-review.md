# Independent review: DS everyday flow and console cancellation

**Verdict: source review approved. No unresolved blocking findings.**

Reviewer: `/root/everyday_flow_review`, independent of implementation. No product source was edited by this reviewer.

Base: `ba3531d42eb804a4b9abf8ee8f320f6182c3c9ee`.

Final reviewed commit: `42c34df1f92e36e508f61f64900d2e80b0523927` on `continue/ds-everyday-flow-20261209`. Root explicitly confirmed this frozen source was ready for final review. The tracked tree was clean when final checks and the source manifest were recorded. `review-inputs.json` pins the commit, tree and SHA-256 of all 29 changed files.

Read `AGENTS.md`, the committed design and implementation plan. Reviewed the complete combined diff, including catalog, services, household care, console cancellation, test fixtures, native verifiers, guide, final plan clarification and all four CI workflows.

## Findings resolved during review

### P2: mixed stylus/pad placement could reuse a cleared selection

The actual editor handlers allowed an A-button Puppy purchase during a held plan gesture to set `pick = -1` while retaining `drag == 2`. Releasing the stylus called `place_here()` again and indexed `ITEMS[-1]`. A reviewer-owned probe reproduced the global-buffer-overflow with AddressSanitizer and UndefinedBehaviorSanitizer. This was an adjacent input lifecycle defect, not misrepresented as a newly introduced catalog regression.

The correction in `c73b27a87869bc714ebba07a4911cf18e7d15164` clears the placement gesture on confirmation, validates the item index before lookup, requires Buy/selection ownership on release, and suppresses camera input after returning to the catalog. The maintained regression also covers affordability refusal and ordinary mixed-input placement without duplicate purchase.

Independent evidence: `catalog_mixed_input_probe.py`, `catalog_mixed_input_probe.log` (RED), and `catalog_mixed_input_fixed.log` (GREEN: 446 catalog and 669 font/layout checks, no sanitizer finding). The final maintained suite passes 452 catalog and 669 font/layout checks with sanitizers.

### Native evidence: manifest edits could weaken screenshot requirements

During review of the unfinished service verifier, required screenshots came only from retained manifest lists. An edited empty list could therefore weaken a verify-only run. The completed verifier derives every route and required capture from maintained recipes, independently reads the probe camera for the physical object tap, compares the complete manifest run set, and requires the corresponding actual files. It also checks the complete source/symbol set and reconstructs the disclosed save-fixture edits.

The worker's completed source-specific native evidence records 250 passing checks and nine explicit refusal cases: omitted capture lists, missing screenshots/RAM, erased named rows, source/ROM mismatch, altered fixture bytes/declarations, and a missing route. I independently reviewed the final guard code and retained refusal results. The worker run occurred immediately before its commit and is explicitly identified by base commit plus actual source hashes; its separate attestation matches all 253 captured source inputs to committed `7560a0a`. It is not substituted for the final combined-source replay.

### Integration fixtures: missing catalog and site boundary declarations

Focused combined checks at `aa626471` exposed two compile failures in the maintained host fixtures: `SITE_NONE` was missing from the household fixture, and `buy_categories`/`catalog_clamp` were missing from the modal fixture. Final commit `42c34df` adds the narrow declarations/boundaries without replacing the tested product decisions. The actual catalog behavior remains in its own production-handler suite, and service behavior remains in its actual-service suite.

RED evidence is retained as `combined-care-red.log` and `combined-modal-red.log`. Independent final care, action, and modal checks all pass.

### P3 usability observation: unaffordable fares were hidden

The service screenshot `travel-poor_780.png` showed a household with $34 and an Island rejection without the required $35 fare. Final source now includes the exact ticket price in the refusal. Per-destination buffers preserve the selected reason while drawing another unaffordable destination. Two maintained checks verify the $35 refusal and that rendering the $20 destination cannot overwrite it. Final service tests pass 71 checks with sanitizers. This observation is resolved.

## Independent final checks

All commands below passed against final commit `42c34df1f92e36e508f61f64900d2e80b0523927`.

| Command / suite | Result | Retained log |
|---|---:|---|
| `python3 ports/dsi/test/ds_catalog_test.py --sanitize` | 452 catalog + 669 actual-font/layout checks | `combined-catalog.log` |
| `ds_household_care_test.py` with ASan/UBSan | 80 checks; measured maximum two approaches / eight BFS calls | `combined-care.log` |
| `ds_action_integrity_test.py` with ASan/UBSan | 80 checks | `combined-action.log` |
| `ds_services_test.py` with ASan/UBSan | 71 checks | `combined-services.log` |
| `python3 ports/dsi/test/ds_modal_input_test.py` | 613 checks | `combined-modal.log` |
| `python3 ports/dsi/test/ds_play_flow_test.py` | 43 transitions + 42 actual editor-frame + 139 layout checks | `combined-play-flow.log` |
| `python3 ports/dsi/test/ds_pacing_test.py` | 156 checks | `combined-pacing.log` |
| `bash test/console_cancel_test.sh` | 364 PS1 + 365 translated physical Dreamcast-pad checks | `combined-console.log` |
| `git diff --check BASE` and tracked-tree check | Passed; clean tracked tree | `review-inputs.json` records the source identity |

For the care, action and services sanitizer runs: `ASAN_OPTIONS=detect_leaks=0 CC='cc -fsanitize=address,undefined'`. LeakSanitizer alone was disabled because this host's ptrace environment prevents thread enumeration. AddressSanitizer and UndefinedBehaviorSanitizer remained enabled and reported no finding.

## Combined behavior reviewed

**Catalog:** effective display/purchase prices, all categories and item pages, full-width rows, touch-release ownership, no charge on placement refusal, upper-storey rules, camera/rotation separation, B/Start transitions, cold-reload complete object bytes, and mandatory capture assertions. Item identities and save layouts are unchanged.

**Services and Contacts:** shared pad/touch dispatch, cancellation ownership, five-row pages, visible refusal and selection preservation, unchanged successful fare/recipe/farm transactions, one Contacts eligibility predicate for rendering and execution, and revalidated road/water/air sites without adding a public police target. The guide accurately describes service access and the meaning of Needs speed Off.

**Household:** controlled/manual/reserved ownership, age/storey eligibility, special-action exclusions, staggered cadence, bounded real approaches, fallback with ordinary wandering, interruption-safe social hooks, physical farm preflight before transaction mutation, accepted economy semantics, and unchanged save fields. Documentation now correctly calls the bound two interaction approaches, each using existing furniture-edge path checks; it does not claim only two BFS calls.

**Console:** early Circle/Start ownership in Build; carried-item return and room-corner cancellation; early Circle/Start/Triangle action-menu cancellation; preservation of Triangle's existing tool semantics; and actual Dreamcast pad translation. Native cancellation evidence requires held-input preconditions and compares before/after funds and complete relevant world state.

**CI and native proof:** normal and separate candidate DS workflows run catalog, services and household host/native gates with the selected bank. All three relevant console workflows run the shared cancellation host tests. Candidate Dreamcast native replay passes `BORE_TOUKEBOX_PS1`. Normal/candidate artifact lists retain RAM, routes, screenshots, source/symbol metadata, ELF, GDI/tracks and bank/content receipts. Runner capability checks rebuild from retained emulator inputs when RAMDUMP/DBGMEMSHOTS support is absent. The source-specific native verifiers check identities and required evidence instead of accepting a bare pass flag.

I independently inspected the retained ordinary meal, cold-loaded Household, Travel refusal, Farm Build and Contacts screenshots. They show readable rows and distinct controls without overlapping panels.

## Release evidence boundary

This is approval of the frozen combined source and its reviewed verification path. Root's full host suite and exact-commit normal/candidate native release runs were still proceeding when this review concluded. Final ROM/disc delivery remains subject to those established release gates. This review does not claim independent physical hardware testing, larger save-flash coverage, or an independently executed local Flycast replay.
