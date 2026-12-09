### Task 3: Native household arrival, save/reload and release proof

**Files:**
- Create `ports/android/test/CareFixture.java`, `ports/android/test/emulator_ai_care.py`, `ports/android/test/test_emulator_ai_care.py`.
- Reuse `ports/android/test/ai_fixture.c`; change it only if an actual required field is missing, not to fabricate a scenario.
- Update explicit source lists in `emulator_ai.py` and `emulator_ai_planning.py` where needed for HomeCareSchedule. Full-tree source manifests in venue/continuity/agenda already include production classes; preserve their current coverage and tests.
- Modify `.github/workflows/build-android.yml` to run the new host fixture/parser checks and actual native care runner after the existing native agenda checks, preserving all prior checks and evidence uploads.

**Interfaces:**
- Runner accepts `--fixture-only --output DIR` and `--apk PATH`; default output is the existing render evidence directory. It requires nonoptimized Python, correct source sidecar, clean full source manifest, qemu/API and installed/packaged APK hash before writes, using existing proven helpers.
- CareFixture consumes the existing real C candidates, validates the Dale household through Household/BuildingPlan/Grid and exposes complete typed expected saves/clock metadata. Fixture-only result keeps native_runtime_executed=false.
- Emit `care-fixture.json`, `care-results.json`, care-prefixed screenshots and UI text, all typed save snapshots, source hashes, capture identities and failure evidence. Required capture names are chosen once in the runner and enforced by its summary verifier; populated positive and missing-capture negative tests are mandatory.

- [ ] **Step 1: Write failing verifier controls.** Reject corrupt household/member/phase/arrival time, altered care/player/full-save fields, mismatched source or APK hash, missing required capture and a fixture-only native pass. Include a valid fully populated native-summary acceptance control. Run red before implementing the validator.
- [ ] **Step 2: Generate exact native fixtures.** Seed1234/gen9, home27787755 (491,424), entry282, member27656683 Dale Dale/Neat. Validate lunch at(494,424), key27787758, `[756,780)`, commute through home at738, home arrival1272 and true hourly priorities. Retain legacy Ben controls in the existing driver. Pin the historical 719→780 failure with expected `33,84,50,0,1,2` and literal independent oracle expectations rather than deriving every assertion from the implementation being tested.
- [ ] **Step 3: Exercise the actual Wait UI and cold reload.** Start Wednesday726 outside the genuine lease, care `33,92,10,0,0,0`, player needs100/100/70/70, funds317, stock5. Compare one60-minute Wait with15+15+30. At741 care unchanged; at756 `33,92,50,0,1,2`; at786 `33,84,42,0,1,2`, player99/98/70/70. Cold reload at756, open the real home/Household/Home care, verify lunch block, one meal and Had a meal, dismiss and exit. Normalize identical legitimate navigation in both branches and compare every typed key. Reading/cancel/reload must not replay the meal even though food50 is still hungry.
- [ ] **Step 4: Exercise negative and home-arrival controls.** A satisfied but dirty Dale receives no meal or chore while commuting through the rental or at lunch. For the actual21:12 HOME arrival, a Wednesday20:57 seed `30,100,10,0,0,0` plus Wait15 ends `33,92,42,0,1,2`. A healthy Neat control starting `6,100,100,0,0,0` ends `9,92,92,0,0,0`; arrival cleaning is not added. Pin all player-field exclusions. Preserve existing hourly urgent-meal/rest and positive-cleaning checks; home rest priority is also pinned by Task1, and no off-hour rest is added.
- [ ] **Step 5: Wire CI, run local gates and commit.** Run parser tests, actual generated fixture-only, Activity/portable tests, existing venue/continuity/agenda fixture/parser gates and complete current portable bootstrap once. Record native_runtime_executed=false locally and all precise CI inputs. Source lists must include HomeCareSchedule and every helper used by the new runner. Native APK execution is the controller's published-source CI gate.

## Controller release steps

- [ ] One whole-branch review, with a single consolidated fix wave and scoped re-review if findings require it.
- [ ] Pin a reproducible event-aware interval versus minute-oracle workload and report exact outputs/query counts, with timing/allocation scope if measured.
- [ ] Preserve review/host evidence and fast-forward reviewed source to main under AGENTS.md. Verify exact application-source normal Android/PS1 and separate candidate jobs.
- [ ] Audit both actual APKs, installed care/legacy gameplay results, full source/manifest/bank identity and API24/35 page-size/runtime evidence. Review new screenshots.
- [ ] Publish completed report/evidence without changing application inputs, verify the resulting main tree, preserve this plan's ledger/rulings before cleanup, and deliver the normal version41 APK with upgrade/export instructions and material limits.
