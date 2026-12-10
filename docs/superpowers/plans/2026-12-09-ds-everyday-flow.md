# Everyday DS Flow Implementation Plan

> **For agentic workers:** Execute the bounded tasks in isolated worktrees with production-path RED/GREEN evidence. The coordinator integrates shared-file hunks, owns workflow edits and native release integration, and obtains a fresh combined review before publication.

**Goal:** Complete everyday DS browsing/service controls, add safe household self-care, and prevent canceled console input from mutating gameplay.

**Architecture:** Extend the existing C handlers and data tables; share each screen's selection/action dispatch between touch and pad. Care uses the existing active-tick cadence and action/path rules. Shared-console fixes change input precedence without changing action semantics.

**Tech Stack:** C, Python host harnesses, libnds/LLVM, PSn00bSDK, KallistiOS, melonDS, PS1/Flycast native replay, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-09-ds-everyday-flow-design.md`

## Global constraints

- Base main `ba3531d42eb804a4b9abf8ee8f320f6182c3c9ee`; publish verified source by fast-forward to main.
- Keep the 96-minute default and independent pace settings, active-tick save phase, old save layouts, item/trait IDs and all content.
- Standard 126-track and separate 127-track candidate artifacts.
- All new choices are available through visible touch controls and named pad navigation; no hidden test hit targets.
- No new broad subsystem or source reorganization. Root owns CI/workflows and final integration of `main.c` changes.

## Review focus

- A selecting/closing frame must not also buy, craft, travel, paint, move the camera or execute an action (Tasks 1, 2, 4).
- Failed farm/service requests preserve all affected state and keep their reason visible, including repeated messages in one static buffer (Tasks 2, 3).
- Autonomy respects control, age, storey, occupied objects, pending movement, pause and saved tick phase, and can get past nearer sealed objects (Task 3).
- Pagination/empty lists/last-page rows cannot dispatch nonexistent entries; all items/recipes/farm rows remain reachable (Tasks 1, 2).
- Carry/room cancellation and vehicle-site revalidation preserve their existing special rules; ordinary positive actions still work (Tasks 2, 4).

## Task 1: Furnish browser and placement ownership — coordinator

**Files:** `ports/dsi/source/main.c`; optional `ports/dsi/source/ds_catalog.h`; new `ports/dsi/test/ds_catalog_test.py`; adapt editor harness in `ds_play_flow_test.py`; native purchase route where necessary.

**Interfaces:** Keep `tabs_init`, `tab_id`, `tab_n`, `cat`, `pick`, `place_here`, `set_mode`. Add explicit catalog selection/category state and shared selection helper. This task owns `draw_ui`, catalog touch/release, and the actual BUY/BUILD main-loop branch; Task 3 owns simulation called from that branch.

- [x] Reproduce missing pad selection, effective-price rejection and rotation/camera double dispatch from production handlers; preserve baseline logs.
- [x] Implement five-row items/category pages, readable prices/previews, explicit pad/touch selection, consistent Back hierarchy and clear funds/category context.
- [x] Consume catalog selection input before placement/camera processing; use effective affordability and keep R's placement action exclusive.
- [x] Verify every saleable item/category, long names/prices with shipped fonts, pages/empty cells, discounted exact funds, insufficient funds, invalid placements, release/held input, cancellation and upper-floor persistence.
- [x] Run current transition/editor/layout gates, commit the task, and record the real new coordinates for native routes.

## Task 2: Physical services, Contacts and existing activity access — flow worker

**Files:** DS `main.c` service draw/touch/keys, Contacts, object activity offer and reached-service fragment; optional focused service helper; new `ports/dsi/test/ds_services_test.py`; `ds_modal_input_test.py` adapters if required; native service replay/checker.

**Interfaces:** Retain `travel_ui`, `craft_ui`, `farm_ui`, `farm_tab`, physical service dispatch, `hs_open_site(int)`, and persistent Contacts layout. New service selection/page state belongs to this task. It owns the service pad branch in `live_controls` and HUD invalidation fields. Preserve Task 3's other `arrive` logic; coordinator integrates that shared function.

- [x] Add production-handler regressions for pad no-ops, hidden feedback, Contacts predicate disagreement, and road-only DS activity filtering; run against baseline.
- [x] Complete named rows/focus/paging for five Travel choices, six craft recipes and every Farm tab/row, sharing action dispatch between inputs.
- [x] Show current costs/materials and reasons/results; failed choices remain selected and do not mutate state. Include repeated-message invalidation.
- [x] Unify Contacts availability and preserve selection after refusal without inventing offscreen schedules.
- [x] Pass the validated nonzero road/water/air site after reaching its actual anchor, preserving age/location restrictions and target lists.
- [x] Verify all refusal/success/last-page/held-close cases in the spec; add an actual input native route for Travel/Craft/Farm/Contacts and water/air access using explicit fixtures where required.
- [x] Commit and report native inputs, proof scope and any integration adapters. Do not edit workflows independently.

## Task 3: Housemate care and action integrity — simulation worker

**Files:** DS `main.c` idle/action/farm paths; focused care helper if useful; new `ports/dsi/test/ds_household_care_test.py` and action/farm harness; `ds_pacing_test.py` adapters if needed; native household-care route/checker.

**Interfaces:** Keep `sims_step(int)`, `start_act`, `act_stand`, `arrive`, and existing trait completion hooks. Use the current staggered128-active-tick decision and persisted active tick. At most two interaction approach attempts per resident decision, each retaining existing furniture-edge path checks; no new saved or transient rotating cursor. Do not change Task 2's reached physical-service policy.

- [x] Preserve existing RED probes for canceled Sleep completion, blocked Plant/Harvest/Eat side effects and idle hungry residents; make maintained assertions against the real functions.
- [x] Add ordinary-furniture self-care below45 for non-controlled non-babies, lowest need first and hunger/energy/bladder tie priority. Filter age/storey/claim/special objects, respect pending orders, and derive a rotating fallback from the active decision tick.
- [x] Correct interrupted social target duration/gain/completion setup and ensure canceled work cannot be credited later.
- [x] Reject invalid or unreachable physical farm use before mutation, keeping accepted-action timing/economy and truthful result text.
- [x] Verify all five needs, priorities, multiple residents, blocked nearer/farther alternatives, no usable object, claimed/removed objects, age/storey/manual control, pause, 1×/2×/3× batching and save-phase replay. Check all farm action families' rejection state plus positive controls.
- [x] Record the worst-case search bound and execute a native fixture where a housemate reaches/uses a real need object through ordinary simulation. Keep the controlled member unchanged and save/reload the resulting state.
- [x] Commit and report exact baseline/final behavior and integration needs; do not edit workflows independently.

## Task 4: PS1/Dreamcast cancel precedence — console worker

**Files:** `src/main.c` Build/action-menu handlers; new actual-handler host harness under `test/`; extend `test/dc_build_ui_smoke.sh`/checker or existing shared native input harness.

**Interfaces:** Preserve current shared pad mapping, carry return, room first-cancel, storey, tool and action APIs. This task owns only shared console input ordering and its evidence, not general `end_action` rewards or Help navigation.

- [x] Reproduce action+Back/Start mutation, held action on unowned ground, Door/Roof exits and pie confirm+cancel using production functions; compile for shared PS1 and translated Dreamcast input.
- [x] Resolve Build cancellation before movement, world/cash changes and early returns, retaining two-stage Circle carry/room behavior and Start finish.
- [x] Resolve the action menu's existing cancel keys before confirm dispatch.
- [x] Verify world/cash/carry/room state across all conflict cases and positive controls for placement, held painting, rotation, rooms, storeys, normal action selection and citizen submenus.
- [x] Extend maintained native Build input evidence with held-action+exit and before/after mutation checks; retain source/ELF/ROM identities and ordinary pad routes.
- [x] Commit and report; no workflow edits or broader action-reward changes.

## Task 5: Integration, native proof and delivery — coordinator

**Files:** affected workflow host/native steps, `docs/DS_PLAY_GUIDE.md`, concise release record and `docs/ds-everyday-flow/2026-12-09/` evidence.

- [x] Integrate reviewed task commits; resolve shared DS handler hunks against the spec. Run affected host gates and normal/candidate DS builds.
- [x] Run the new native browser/services/care and console cancellation paths, inspect screenshots, retain relevant existing DS/historical-save and console gameplay gates. Reuse toolchains and exact historical writers.
- [x] Obtain a fresh independent combined review; fix material findings with reproduced regressions before publishing source.
- [x] Publish source to main, collect affected normal workflows plus complete candidate results, audit exact artifact/source/bank/ROM identities, and prepare the revised DS ROMs plus affected console packages.
- [x] Preserve concise tests/review/release evidence, push the documentation, save final downloads and report changes, settings, proof and limits.

## Execution ledger and integration boundaries

Working records: `.bore2-generated/ds-next-flow/`. Task branches are preserved. Root owns the catalog main-loop arm and workflows; Task2 owns service input/HUD and only the reached-service fragment; Task3 owns simulation, farming and social interruption. Root resolves any textual overlap in `arrive`, keeping both semantics. Task4 uses the separate shared console source. A fresh reviewer sees the complete diff after integration.
