# Everyday DS play and console input safety

## Intent and authority

Continue the user's requested DS interface/flow renovation, decluttering, slower adjustable time and ordinary-play stability, with useful fixes for the console ports. This pass starts from freshly fetched main `ba3531d42eb804a4b9abf8ee8f320f6182c3c9ee`. The preceding release's 96-minute day, independent need speed, menu pause and saved active-tick phase remain the timing foundation.

The user has authorized continued implementation and verified fast-forward publication to main. Routine design and execution choices below are coordinator decisions under that authorization; they do not require another permission round. The existing C engines, fonts, item tables, SDKs and native replay tools are retained.

## Evidence and chosen approach

Current source and production-function probes identify these concrete problems:

- Furnish cannot select a catalog item by pad. Its touch purchase gate uses the undiscounted item price while its displayed price and actual purchase use `shop_pr`. R rotates both the selected furniture and the camera.
- Travel, Craft and Farm lack pad selection/confirmation after the pad-capable object-action list. Travel/Craft suppress result messages while retaining the modal. Contacts drawing and execution disagree about availability.
- DS only offers/opens road vehicle activities despite existing shared water/air site rules and working DS boat/aircraft activities.
- Idle housemates only wander. A social interruption retains the target's old completion hook and duration. Failed farm approach checks can occur after spending or changing resources, crops and skills.
- Shared PS1/Dreamcast Build and action-menu handlers process confirmation before cancellation, allowing actions or costs on an exit frame or preventing exit.

A visual-only refresh would leave broken interaction chains. Importing the entire PS1 simulation or rewriting every DS overlay would introduce broad memory/save risks. The selected approach completes the existing interaction paths, adds small household care decisions using current path/action rules, and fixes the demonstrated mutation ordering. It preserves physical service access and the complete existing content tables.

## 1. Furnish browser and placement

Replace the six cramped catalog cards with five full-width item rows, displaying a small item preview, readable name and effective price. Show the selected category and household funds clearly. A category picker exposes all ten named groups in five-row pages; L/R can change categories directly while browsing. Up/Down selects, Left/Right pages, A chooses, and touch uses the same choice logic. Every saleable item remains reachable in the existing price order.

Opening Furnish shows the item list in the remembered category. B from placement returns to the list; B from that list returns to Live. B from the category picker returns to the list. Start leaves Furnish. Selecting an item only enters placement; its selection touch/A cannot also purchase it. Browsing owns its input frame and does not move the editor camera.

Use the same effective price for display, affordability and purchase. Preserve failed-placement no-charge behavior and upper-storey validation. R rotates furniture once while placing and does not also rotate the camera. Existing touch placement, editor exits, camera controls outside catalog ownership and item/save identities remain available. No item generator/data change is needed.

## 2. Physical services and activity access

Travel has five full-width choices. Craft exposes all six recipes through pages. Farm has its three named tabs and pages covering every row, including Collect. All provide visible pad focus, Up/Down, A, B/Start and touch through one dispatcher per panel. Reserve nonoverlapping space for funds/materials, selected-choice information and action results. A rejected action stays on the same selection and visibly explains why.

Travel remains accessible through its physical hotel, square and transport services. Enforce current unlocks, heat, ownership, fares and current-destination rules. Craft preserves recipes, resource costs and placement rules. Farm preserves existing ledger/trading rules. No new remote service shortcut is introduced.

Use one Contacts availability helper for both rendering and execution, including caller age, daily/time/relationship limits and known loaded-citizen work/school/sleep. Keep the contact and page selected on a refusal, with a visible reason. Do not invent schedules for offscreen contacts whose ages are not stored.

Offer and execute DS vehicle activities using the nonzero site returned by the shared physical-anchor policy. Revalidate after the approach, then pass road/water/air into the existing activity. This restores the two boat and three aircraft targets. Residential/invalid anchors stay unavailable; do not add the separate police target to a public site.

## 3. Household care and action integrity

At the existing per-resident staggered 128-active-tick idle decision, non-controlled, non-baby housemates may address food, energy, bladder, hygiene or fun below 45. Prefer the lowest need, with hunger, energy, then bladder as tie priorities. Never interrupt active work, pending actions, waypoints or manual movement. The controlled resident retains manual control.

Consider ordinary age-allowed furniture on the same storey. Exclude claimed objects, paid/special services, farms, island resource actions, arcade/Gotchi overrides, travel, stairs and other activities with side effects beyond an ordinary need action. Reuse `start_act` and its real approach validation. Cheaply scan at most the existing 400 objects and make no more than two interaction approach attempts per decision: best candidate and a rotating fallback. Each approach retains the existing furniture-edge path checks; this is not a limit of two breadth-first searches. Derive fallback progression from the saved active tick, avoiding unsaved decision cursors or a new save block. Closer sealed objects must not permanently starve reachable alternatives. Existing wandering may run when no care action starts.

Social interruption must initialize the target's duration, gain and completion bookkeeping for the new social action. Canceled sleep/read work must not later earn its completion reward. Preserve valid social effects and ordinary completed-action rewards.

Before a physical farming action changes money, produce, crops, flags, skill, needs, events or RNG, reject invalid actors/objects or an unreachable approach. Retain the accepted action's current timing and economy; this is rejected-use safety, not a redesign of all farm completion semantics. Read-only information remains safe. No failure may be replaced by a false success message.

## 4. Shared PS1/Dreamcast cancel ownership

Build resolves Circle/Start before movement, tool changes, purchases, painting, doors, roofs, room placement or held-input early returns. Circle first returns a carried object or cancels an active room corner; a later Circle exits. Start returns any carried object, clears room state and finishes. Preserve Triangle's tool-specific operations and normal held painting.

The action menu resolves its existing Circle/Start/Triangle cancellation before Cross dispatch. A simultaneous confirm/cancel performs no action. Normal selection and citizen submenus remain intact. Dreamcast's existing physical-to-shared-pad mapping is tested rather than replaced.

## Compatibility, performance and proof

- No Sim/SavCore layout, save magic, item IDs, trait IDs or soundtrack contents change. Normal 126-track artifacts and the separate 127-track candidate remain distinct.
- Preserve all maintained source-pinned gates. If behavior intentionally changes a fixture, update its declared setup and assertions without dropping unrelated checks.
- Tests execute production functions/dispatch with narrow hardware boundaries. Capture RED evidence for confirmed defects, then GREEN; do not build tests that merely restate a new helper.
- Native release-ROM input proves the visible browser/service paths and household care. Disclose any fixture preparation, use real pad/stylus after setup, retain source/ROM/ELF/bank identities, and inspect screenshots.
- Shared console cancellation gets actual-handler host regressions and extended existing native Build evidence with before/after cash/world state.
- Measure the bounded care search and inspect normal-play timing; do not claim a whole-game FPS target or physical hardware certification.
- Independent combined review precedes source publication. Collect affected normal workflows and the complete candidate workflow, verify delivered bytes, and preserve concise evidence in git.

## Deferred boundaries

Full cross-storey autonomous planning, autonomous spending/social decisions, the shared console engine's broader interrupted-action reward policy, new save schemas, physical-console measurements and wholesale renderer changes are outside this bounded continuation.
