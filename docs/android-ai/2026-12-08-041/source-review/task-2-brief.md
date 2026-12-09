### Task 2: Integrate actual action timing and protect short-action cost

**Files:**
- Modify `ports/android/app/src/main/java/com/bore2/game/MainActivity.java` only around care advancement and necessary explanatory copy.
- Modify `ports/android/app/build.gradle` and `ports/android/README.md` for version 41 and the new behavior/limits.
- Create `ports/android/test/run_homecare_activity.py` with a sibling Java template if needed, following the existing production-method/View harness patterns.
- Modify `.github/workflows/build-android.yml` to run the narrow actual-Activity gate.

**Interfaces:**
- Consume HomeCare.wantsMeal, HomeCareSchedule constructor and mayArrive from Task 1 verbatim.
- Invoke care when a leased home crosses an hour, or when there is a roommate, possible appetite and a possible off-hour arrival. Load `residentGridAt(homeX,homeY,6)` only after that gate. Keep the no-member path for household dirt without a native grid.
- Preserve the rest of `advanceTime`: action clock, passive player decay, weekday/lifeDay and rent. Do not replace it with a copied test implementation.

- [ ] **Step 1: Add a failing harness using the actual extracted advanceTime body.** With the real Dale grid from `ai_fixture.c`, hungry 12:21→12:36 must award one meal; old Activity fails even with Task 1 core. Count native-grid requests through the seam. Assert no grid request for a healthy sub-hour action, a one-minute non-event, no lease or no roommate, while an hourly no-roommate call still accrues dirt. Verify player fields and clock/rent separately.
- [ ] **Step 2: Integrate the event-capable adapter and cheap gate.** Preserve member identity/effective residence and existing order. The gate must not miss hunger created by an hourly debit in a longer action. A real arrival may qualify while both action endpoints lie in the same hour. Do not introduce a cache or timer to compensate for unconditional grid requests.
- [ ] **Step 3: Verify real caller boundaries and describe the behavior.** Cover starting exactly at arrival, zero/negative elapsed, ordinary hourly calls and the weekday/week boundary. Keep actual generated values and no player-resource effects. Bump version/name exactly and explain meals at arrivals, continuing hourly rest/cleaning, and old saves staying compatible in README; native verification remains pending.
- [ ] **Step 4: Run relevant gates and commit.** Run actual Activity harness, Task 1 care/adapter tests, existing household/routine tests and the production View continuity gate once. Record red/green evidence and exact UI strings for the native implementer. Do not edit native fixture/driver tests in this task.

