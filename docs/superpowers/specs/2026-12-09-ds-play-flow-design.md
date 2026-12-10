# DS playable flow and gentler time

## Intent and source

The user requests more of BORE 2's existing interfaces and everyday flow on DS, removal of the primitive selection grid, fixes that make normal play reliable, and a slower clock with adjustable decay. Work starts at main `434d318f26441d770b0e27d91eb500ad812df0c6`, after the console clarity release. The implementation choices below are the assistant's choices under the user's continuing authorization to improve, verify, and fast-forward main.

## Findings

The Live menu is a four-column chip grid; Life cycles through four otherwise hidden pages. Title has two identical New sim cards and cryptic controls. Start on Map regenerates the world and clears ownership/edited lots. Entering another lot calls `lot_reset()`, replacing most of the household. Continue sends city saves back through Map. Save-and-title ignores write failure. Build's pad-A floor action bypasses the normal storey rules.

Default timing is one game minute per 30 simulation ticks, about half a real second. Normal need decay runs every 140 ticks, independently of day length. Most Live menus continue simulation. HUD speed and the saved speed option disagree, while simulation cadence uses global rendering frames.

## Approach

Retaining the chip grid with better labels would not address the requested flow. Copying the console phone grid or replacing the DS renderer would add scope without solving the play blockers. Use named, full-width action lists adapted to 256x192, keep the existing world, creator, activities, and settings, and repair state transitions at their source. Reuse existing fonts, portraits, dirty-band rendering, and physical-lot services.

### Live navigation and title

Four Live tabs: Home, People, Activities, Game. Home contains Resume, Furnish, Build, Neighborhood. People contains Household, Needs, Life goals, Traits, Lifetime wish. Activities contains Career, Contacts, Games, Jukebox. Game contains Save, Settings, How to play, Save and title. Use at most five full-width rows, a selected-action explanation, visible Back, and pad/touch parity. Up/Down selects; Left/Right or L/R changes tab; A activates; B/Start returns. Render Menu as a word on the world control.

Household lists all six possible members with portraits/names and current selection. Babies can be inspected but cannot become controlled. Direct status-page actions set `info_pg` explicitly. A small How to play screen explains walking, interacting, camera, household, time, and saving using actual controls. Essential object/social actions gain a visible selection and A/B handling; existing action availability/costs and services remain authoritative. No hidden legacy coordinate compatibility targets.

Title uses a named vertical list: Continue when a save exists, New life, Create a Bore, Settings, How to play. Preserve deliberate saved-game deletion with its existing distinct-press confirmation, visibly separated from starting play. An existing save must not be overwritten merely by selecting a new life; any replacement question must clearly state the consequence. Failed Continue keeps the existing save and reports the problem.

### Safe transitions

Map B/Start returns to the active lot without changing seed, ownership, edits, funds, clock, or household; first-run Map returns to setup/title without regenerating the world. Visiting a city lot uses the preserving travel path, not `lot_reset()`. Continue resumes a valid saved lot directly, preserving active member, positions and storeys. Save and title requires successful saving; failure or missing storage leaves the live session intact with a message. Furnish/Build B cancels a pending action first and then returns; Start returns safely. Pad A in Build uses the same validated action as touch, including upper floors. Maintain a consistent return screen and consume opening/closing input.

### Time and decay

Keep the serialized Day length option in place and append two choices to its value list: 6, 12, 24, 48, 96, 192 real minutes per game day at 1x. New default is index 4, approximately 96 minutes: 240 simulation ticks per game minute. Preserve the first four historical numeric meanings. Replace four-choice bit masking with range validation.

Keep Needs speed's serialized index and choices, with truthful wording Off / Slow / Normal / Fast. Non-RTC neutral need intervals are 0 / 2400 / 1200 / 600 active simulation ticks (off / 40 / 20 / 10 real seconds at 1x); social remains half-rate. Traits, movement, action durations, deliberate action costs, and the minimum passive-need floor retain their existing semantics. Off prevents passive loss and does not refill needs.

Move the need setting to the Time settings page alongside day duration and 1x/2x/3x simulation speed. Add Pause in menus, default On, covering the modal opening/open/closing frame. Require Live after input before advancing Live simulation. Real time remains an explicit DS-clock override and its help explains that it catches up on resume. Show that listed durations assume 1x. HUD fast-forward and the saved Game speed setting must stay synchronized; unrelated graphics/audio refreshes cannot reset the choice.

Use a monotonic simulation tick independent of rendering and menu frames; keep clock fractional state explicit. Reset phase on a genuinely new life. Save/load should preserve bounded pacing phase via an optional validated extension if practical within the existing journal; an old save without it starts with a clean phase. Any implementation limitation here must be recorded and tested, not hidden.

Append a hidden Pacing version option (current 1). Old saves missing it migrate only the former default day index 1 to 4; custom legacy 0/2/3 choices and explicit speed/RTC choices remain. Current saves migrate once only. Preserve existing field order, Sim/SavCore layout, save magic, and historical extension handling; invalid or absent new settings use safe defaults.

## Constraints and verification

- Normal 126-track ROM and separate 127-track candidate; gameplay content and bank contents unchanged.
- DS hardware constraints and existing save capacities remain; no new SDK or runtime dependency.
- Product changes stay in DS code. Shared gameplay and Android code remain unchanged unless a demonstrated dependency requires a documented decision.
- Tests exercise production transitions and timing, with a behavioral failure on baseline before the fix.
- Existing native routes must be updated to visible new controls, not bypassed or weakened. Keep historical save, sound, stairs, activities and rendering gates.
- Native evidence must include real new-game/Continue, map return/travel preservation, input ownership, time settings, pause, save/reload, and screenshots of changed screens on the built ROM.
- Build both banks from the same reviewed source, verify packaged ROM hashes, and deliver a playable normal ROM plus separately labeled candidate.
- Complete independent review and exact-source CI before final verified-release claims. Emulator evidence is not physical-console or enhanced-DSi certification.
