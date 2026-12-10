# BORE 2 — Everyday DS play and console stability

Application source: `793b412f879082cecc29408dbf0e7f7c14a34ac6`. This is the identical tree reviewed and tested locally as `42c34df1f92e36e508f61f64900d2e80b0523927`. The date uses America/Chicago.

## What changed

### Furnish is a readable browser

The DS furniture catalog now uses five full-width rows with an item preview, full name, footprint, usable ages and actual current price. Household funds stay visible. The category heading opens all ten named categories; Up/Down selects, Left/Right changes pages, and L/R changes categories.

Choosing an item enters placement without buying it. A or Place then purchases it only if the position is valid. B returns to the same item and page before returning to Live; Start returns directly to Live. R rotates furniture once without also rotating the camera.

The actual discounted price is used for both display and affordability. A mixed stylus/button purchase could leave a pending release referring to a cleared selection; the stale gesture is now canceled, and invalid item selections are rejected before access.

### Services and Contacts work through touch and buttons

Travel, Craft and Farm use full-width named rows, visible selection and the same action path for pad or touch. All five Travel choices, six crafting recipes and every Farm row remain reachable. Farm uses L/R for its tabs and Left/Right for pages.

Travel keeps the fare visible when funds are insufficient. Failed travel, crafting, Farm ledger transactions and calls keep their reason visible and retain the chosen row. Drawing another unavailable destination does not overwrite the selected travel explanation. Repeated results in a reused message buffer refresh correctly.

Contacts displays and executes the same availability rules. A refused call retains the person and page. Existing work, school, sleep, friendship, caller-age and calling-hour rules remain. Physical boat and aircraft activities now receive the validated water or air site when the resident arrives, restoring the existing two boat and three aircraft choices.

### Housemates can look after basic needs

Idle housemates can seek ordinary reachable furniture for food, rest, bathroom needs, hygiene or fun on their current floor. The lowest need receives priority. Their pending movement/actions, age limits, occupied furniture and blocked approaches are respected. The resident under your control stays manual.

This routine does not automatically spend money, travel, farm or start social interactions. It uses the existing active-tick cadence with at most two interaction approach attempts per decision; each approach retains the ordinary furniture-edge path checks. The stress case measured eight breadth-first searches across two attempts. No new save block, heap allocation or per-resident rotating cursor was added.

Interrupted social actions reset their duration, gain and completion state, preventing an earlier Sleep or Read action from later completing as a conversation. Physical farm use validates the resident, equipment, floor and reachable approach before changing money, supplies, skills or random state.

### PS1 and Dreamcast cancellation is safer

Build and action-menu cancellation now runs before competing confirmation, movement or held-action mutations. Start exits cleanly; Back retains the existing carry-return and room-corner cancellation sequence. Existing placement, painting, rotation, room tools, storeys and Dreamcast trigger chords remain covered by positive controls.

## Slower time and independent settings

Open **Menu → Game → Settings → Time** on DS.

| Setting | Behavior |
| --- | --- |
| Day length | Approximately 6, 12, 24, 48, 96 or 192 real minutes per game day at 1×. The default is 96 minutes. |
| Game speed | 1×, 2× or 3×. Fast-forward affects simulation, activities and the game clock. |
| Needs speed | Off, Slow, Normal or Fast. Neutral need loss is approximately one point per 40, 20 or 10 real seconds at 1×; social need falls at half that rate. |
| Pause in menus | On by default. Pauses normal household simulation while reading Live menus/dialogs or furnishing/building. |
| Real time | Uses the DS clock and its existing slower passive need loss instead of the selected game-day duration. |

At the 96-minute default, one game minute takes about four real seconds at 1×. Walking and ordinary interaction duration remain responsive. Needs Off stops passive loss; actions and housemate care can still restore needs. Traits and deliberate activities retain their own effects. A work shift still advances its six game hours at once in game-clock mode.

Older saves using the former default day duration move to 96 minutes once. Identifiable custom day-duration choices are retained. The save layouts remain unchanged.

## Updating without losing a life

Use the in-game Save command before replacing the ROM or disc. Keep the existing DS `.sav`, PS1 memory card or Dreamcast VMU. If the emulator associates a save with the ROM filename, retain that basename or attach the old save through its normal save configuration. Choose Continue. Emulator save states are separate from the in-game saves covered by compatibility checks.

The normal edition retains all gameplay content and its 126-track soundtrack. The separate candidate uses the same game with the 127-track soundtrack selection.

## Verification

The complete 41-step DS host suite and fresh combined source review passed. Actual-handler checks include 452 catalog cases, 669 shipped-font/layout checks, 71 service cases, 80 household-care cases, 80 action-integrity cases, 613 modal cases, 156 pacing cases and 364/365 PS1/Dreamcast cancellation cases. AddressSanitizer and UndefinedBehaviorSanitizer found no issue in the independently rerun affected suites.

All 19 local build/replay steps passed on the frozen reviewed tree. Each soundtrack edition passed the purchase/job/save flow, 65 play-flow checks, 70 modal checks, 34 catalog checks, 250 service checks and 46 household checks. The historical D78/D82 saves retained their trait checksum and original world-generation versions, and all 16 island/stairs interactions passed.

The native catalog uses a fresh save and ordinary visible input. Service and household routes use disclosed EEPROM fixtures, then ordinary controls and simulation. The care replay followed an existing kitchen object and recovered an idle housemate's hunger from 20 to 55 while preserving the controlled resident. Screenshots and full RAM/save evidence are retained.

All seven published-source workflows and all 17 jobs passed on their first attempt. Both complete packages and standalone ROMs passed independent output review. Final artifact identities, complete receipts and verification scope are recorded in the [release evidence](ds-everyday-flow/2026-12-09/release/README.md). These checks use emulators and 8 KiB DS EEPROM. They do not establish physical-console performance, enhanced DSi mode, larger flash-save compatibility or a whole-game frame-rate guarantee.
