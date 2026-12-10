# Task 3: DS household care and action integrity

Implemented against `917f5a7` in an isolated worktree. Application source SHA-256: `50d5505050125298c652032ad72fcf806e4bfd01e6b035b6b693d508b11d13cb`. The recorded native run pins every application source file; its base commit plus actual file hashes identify the pre-commit build. The combined integration will rerun this maintained gate for both selected banks.

## Result

- Fully idle, non-controlled, non-baby residents may address food, energy, bladder, hygiene or fun below 45 at the existing staggered 128-active-tick decision. Lowest need wins; ties prefer hunger, energy, bladder, hygiene, then fun. Age masks, storeys, queued/occupied furniture and manual movement are respected. Paid, farm, travel, island-resource, arcade/Gotchi override and social actions are excluded.
- Two cheap scans rank ordinary candidates and rotate a fallback using the saved active tick. At most two real `start_act`/`act_stand` attempts run per decision. The 400-object sealed-room case measured two approaches and eight actual BFS calls; each approach can test several furniture edges. No new save field, heap allocation or per-resident cursor was added.
- A social recipient gets the new duration, target and talk hook, and its old destination is stopped. Interrupted sleep/read work no longer receives a completion reward. Normal completed sleep remains covered.
- Farm requests validate actor, equipment type, age, storey and physical approach before funds, crops, stock, flags, skill, needs, events or RNG mutate. Accepted costs, yields and timed actions retain their previous behavior. Ledger/order information stays available without physical work.

## Maintained verification

| Gate | Baseline | Changed source |
|---|---:|---:|
| `ds_household_care_test.py` |32 failed / 80|80 passed|
| `ds_action_integrity_test.py` |52 failed / 80|80 passed|
| Existing pacing | — |156 passed|
| Existing play/editor/layout | — |43+42+139 passed|
| Existing modal dispatcher | — |613 passed|
| Existing outing approach | — |passed|
| `ds_household_smoke.sh` | — |46 native checks passed|

Host tests compile production catalog, collision, route, action, social-arrival and farm functions. Hardware/world-neighbor/notification boundaries are explicit in `ds_sim_fixture.py`; actual needs, movement, transaction and completion decisions are not mocked. The pacing fixture still has only the controlled actor; its unreachable household-care boundary aborts if called.

The native release-ROM run uses a fresh actual game save, then a disclosed CRC-valid fixture: existing household members receive distinct clear positions, idle actions, known needs and clock settings. The generated home and all its furniture remain byte-identical. Real pad/stylus inputs then show a hungry housemate walking to an existing Counter, cooking and recovering hunger 20→43 mid-action→55 on completion. The controlled resident's position and needs stay unchanged. Household inspection pauses the game. Save/title and cold Continue preserve every member's position/floor, needs, identity, life, trait events and completed-wish bits at an immediate paused checkpoint.

Native evidence: `/workspace/scratch/afa59f52f896/ds-next-care/household/`. Host logs and the initial native fixture-checkpoint failure are retained under `/workspace/scratch/afa59f52f896/bore2/.bore2-generated/ds-next-flow/task3/`. That first checker incorrectly expected a fridge while the game correctly chose a nearer ordinary Counter; its raw evidence remains in `native-first-checkpoint`. The maintained fixture now derives its approach from all existing ordinary kitchen items. No product fix or dropped gameplay assertion was needed.

- ROM SHA-256: `98b5ae3641ae065e4f493af826ab5ebcf4b6d040a7f939b1fab50e252e0ad4ea`
- ELF SHA-256: `2893c25d03bab7e6a2e3068540515616df3a7349f7b459909aa77f2311489f59`
- Bank: 126 tracks, SHA-256 `c19f4ffe57a795b001648dbc42fd2143cffdc9bd34ef4c60d3c42a38bf0dafb2`
- Runner SHA-256: `8824a700ead3795a6a7dcb0bb05338cb89614d0fa8174039df46028e8bc3a92f`
- Useful inspected screenshots: `care_350.png` (walking), `care_450.png` (meal in progress), `care_900.png` (Household), `resume_320.png` (cold-loaded Household).

Commands: `python3 ports/dsi/test/ds_household_care_test.py`; `python3 ports/dsi/test/ds_action_integrity_test.py`; `bash ports/dsi/test/ds_household_smoke.sh OUT [BANKDIR]`. For the 127-track build pass its selected bank explicitly.

## Limits

Native proof uses the normal 8 KiB EEPROM runner and a disclosed household setup, not physical hardware or 64 KiB flash. All five needs are covered through actual host action progression; the native example is one ordinary meal. The care search is same-storey and bounded; cross-storey planning, automatic spending/social actions, and changes to accepted farm transaction timing are outside scope. The native timings establish active simulation and pause behavior in this replay, not a whole-game FPS guarantee.
