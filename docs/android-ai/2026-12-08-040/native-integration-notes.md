# Native integration notes from controller reconnaissance

These supplement Task 3 with existing reusable mechanics, not new requirements.

- ports/android/test/emulator_ai_venue.py provides verify_package, source_manifest, assert_save (type-sensitive full-map equality), room_control, and canonical-save readiness via unseeded avatarName.
- Its source_manifest includes the full app tree and shared C header dependencies. New fixture/Python helper dependencies still need explicit inclusion. Existing emulator_ai.py has an explicit Java list to extend.
- Existing portrait room controls are below the cutaway but above the lower outdoor ScrollView; do not hit duplicated outdoor text accidentally.
- requestVenueService(MEET) enters a supported venue and sends the player toward the station; on landing it invokes showLocals. The ordinary menu is a valid route to the selected ready contact (prioritized first). Inspect Task 2 report for exact UI label/routing.
- At rented block (497,432), atHome is true even outdoors: existing phone policy requires the home block, not an interior station. A seeded exterior call is legitimate.
- Canonical seed should keep weekend consistent with day (false for Wed, true for Sat) to avoid an onPause-only view field difference. For complete cold reload comparison capture the canonical first save, not raw seeded fields.
- Wes source contact: 28377585,40,1,2,730,5. A phone day-plan discussion with reaction 1 gives +4 relationship and +4 charisma, preserves Books (5), consumes 2 energy and advances 30 minutes. At 12:40→13:10 there is no crossed FUN(120m)/SOCIAL(180m) decay boundary, so from fun35/social20 ends fun36/social32. Food and funds unchanged. Household hourly dirt changes only each180m, so 13:00 leaves home dirt unchanged with no roommate. Keep fixture literal checks separate from execution of reward helpers.
- A local Say hello with positive reaction is +5, 2 energy, 30 minutes. Compute cafe passive fun/social decay against exact16:45→17:15 boundaries rather than sharing phone expectations.
- Full source-checkout identity must be recorded after committing actual driver; fixture-only dirty-tree output remains evidence only for host generation, never native pass.
