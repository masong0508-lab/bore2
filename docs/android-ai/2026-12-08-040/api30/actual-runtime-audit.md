# Android 0.40 installed API 30 audit

Published source `ff67ccceb963684005da2ac6c92ddd8a86fbf272`. Both packages completed the installed emulator command chain.

| Package | Workflow run | Render job | Render artifact | APK SHA-256 |
| --- | ---: | ---: | ---: | --- |
| Normal (126 tracks) | 48224574654 | 148034278887 | 16248461707 | `8ece8f5c9f25d9ec79df6a5682e685f916b4ae5c7fdf11b03b7eff995f502771` |
| Candidate (127 tracks) | 48224574671 | 148035114448 | 16249885490 | `ec2cc391c43ce182ab7d7d18436e4c3800567b47d93ec9b05aa07e5b527fd7cb` |

## Installed results

- All three fixture generators reproduced the published agenda, venue and continuity values. Their source manifests matched the corresponding Git blobs.
- Eleven agenda saves per package used the full typed save schema. The audit checked cancellation, forecast text and buttons, call completion and reload, the occupied station route, and meetup completion and reload. All eleven captures had identical typed saves across the two banks.
- Venue saves matched the activity, floor-routing and cafe-roster contracts. Continuity traces matched pause, resume and queued conversation dispatch, and the shared meal and readiness results matched their save assertions.
- Backup, household AI, planning, music and all four forced GL failure results passed. Activity wait, renderer and Life interaction checks completed in the same shell command chain.

## Agenda screenshot review

All 22 portraits were reviewed. The following observations apply to both packages.

| Capture | Observation |
| --- | --- |
| working | Wes is at work at The Dipper Diner. The 12:12 lunch and phone opportunity fit, and Call now is greyed out. |
| busy-cancelled | The dialog has closed and the San Boreas map is visible at 497,432 with the outdoor controls. |
| lunch | The Sleepy Inn lunch, 13:12 work return and 12:12 phone opportunity are readable. Call now is enabled. |
| lunch-cancelled | The call dialog has closed and the same outdoor map and coordinates are visible. |
| before-call | Wes is ready at lunch. The phone opportunity reads 12:40 and the 13:12 work forecast remains visible. |
| call-complete | Wes names The Dipper Diner at 13:12 and the result shows 44/100. |
| call-reloaded | Wes still shows 44/100. The commute and 13:12 diner forecast are visible, and Call now is greyed out. |
| appointment | Cleo shows 40/100 and Ready to talk at Perk Up. The Meet locals instruction and Talk here button are visible. |
| station | Perk Up's interior is visible behind People here, with Cleo Woods first at relationship 40. |
| meetup-complete | Cleo's reply shows 45/100 and Meetup completed inside the cafe. |
| meetup-reloaded | The Perk Up cutaway returns on Floor 1/1, with 17:15, Energy 78 and Charisma 5 visible. |

## Limits

- The installed evidence covers the API 30 emulator and these two APKs at the recorded CI runs.
- The portrait screenshots show the captured frame. Save state and other transient assertions rely on the recorded UI, logs and typed preferences.
- API 24 and API 35 compatibility and the non-Android workflows have separate evidence.
