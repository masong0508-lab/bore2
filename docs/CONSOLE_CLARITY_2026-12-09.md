# BORE 2 console clarity — 2026-12-09

## Status

Source is published on main as [`079e77fbd060fd6cafd61f5c647f0455190dd775`](https://github.com/masong0508-lab/bore2/commit/079e77fbd060fd6cafd61f5c647f0455190dd775), tree `b1fa03854023f05784e248503916db9a28669e9f`, following Android 0.43. The full 66-command portable console gate and the final focused host checks pass. The [independent source review](console-clarity/2026-12-09/source-review/whole-branch-review.md) found no blocking, high or medium finding.

All six new native UI replays pass, and the [independent native evidence audit](console-clarity/2026-12-09/native-audit/NATIVE_RELEASE_AUDIT.md) reproduces their results. Both console archives are verified and delivered. All seven required workflows and all 17 jobs passed on their first attempt, with no failures or retries. The normal 126-track bank and separate 127-track candidate remain separately packaged.

This pass improves the existing PS1, Dreamcast and DS/DSi ports. It preserves gameplay content, save formats, world generation and music selection. Android application code is unchanged.

## Verified console packages

Both packages contain the PS1 full installed-pack CHD, the DS ROM, and a Dreamcast GDI with all three referenced tracks, plus concise play/save instructions and a file/job manifest. Every playable file matches its collected artifact hash. The staged DS embedded banks and Dreamcast packaged banks were checked. Both archives passed ZIP CRC and member-hash verification before delivery.

| Variant | Delivered archive | Size |
| --- | --- | ---: |
| Standard, 126 tracks | `BORE2-Console-Ports-2026-12-09-079e77f.zip` | 58,480,562 bytes |
| Separate 127-track candidate | `BORE2-Console-Ports-127-Track-Candidate-2026-12-09-079e77f.zip` | 59,442,258 bytes |

- Standard archive SHA-256: `9f2c7e3bdd8974a1f1dad1148832144358c623fe95d37b715a17f960ea91510d`. [Package record](console-clarity/2026-12-09/packages/standard-126-package.json) · [File/job manifest](console-clarity/2026-12-09/packages/standard-126-manifest.json) · [Play/save instructions](console-clarity/2026-12-09/packages/standard-126-README.txt).
- Candidate archive SHA-256: `cb4611c166a1f8c69cd98e17d815c8684f9728883739d7cf7a5e68acff5dcb0e`. [Package record](console-clarity/2026-12-09/packages/candidate-127-package.json) · [File/job manifest](console-clarity/2026-12-09/packages/candidate-127-manifest.json) · [Play/save instructions](console-clarity/2026-12-09/packages/candidate-127-README.txt).

The 127-track edition retains its candidate label. These console/native/source checks do not close every broader historical soundtrack or listening acceptance item. Both editions retain the existing gameplay content and save formats.

## Completed CI

All runs below used application source `079e77fbd060fd6cafd61f5c647f0455190dd775`, attempt 1, and completed successfully. The later release-record commits change documentation and evidence only.

| Workflow | Run | Successful jobs |
| --- | --- | ---: |
| PS1 build and People UI | [48429930463](https://github.com/masong0508-lab/bore2/actions/runs/48429930463) | 3 |
| DS / DSi | [48429930665](https://github.com/masong0508-lab/bore2/actions/runs/48429930665) | 1 |
| Dreamcast | [48429930532](https://github.com/masong0508-lab/bore2/actions/runs/48429930532) | 1 |
| PS1 camera/visual QA | [48429930551](https://github.com/masong0508-lab/bore2/actions/runs/48429930551) | 1 |
| PS1 continuous traversal | [48429930614](https://github.com/masong0508-lab/bore2/actions/runs/48429930614) | 1 |
| PS1 historical memory cards | [48429930528](https://github.com/masong0508-lab/bore2/actions/runs/48429930528) | 1 |
| Full-content candidate, including existing Android integration | [48429930678](https://github.com/masong0508-lab/bore2/actions/runs/48429930678) | 9 |

The collection checks 20 artifact ZIPs against their API byte counts and SHA-256 digests, safely extracts them, and binds each artifact ID/name/digest to its actual producing-job upload log. All 17 complete job logs are preserved in compressed form. [Final collection](console-clarity/2026-12-09/final-collection.json) · [Upload provenance](console-clarity/2026-12-09/upload-proofs.json) · [Job-log index](console-clarity/2026-12-09/ci-logs/index.json) · [Release audit](console-clarity/2026-12-09/release-audit.json).

## PS1 and Dreamcast: People

The directory now separates household type, member count and settlement into distinct columns. Member details show first names beneath the family heading, with bounded age/sign and job/activity columns. Long generated strings stay inside their allocated space instead of drawing over a neighboring field or past the screen. The address footer reserves room for its real controller hints, and the taxi footer keeps its actual trait-adjusted price.

Controls are consistent with the other menus: Circle/B returns from a household to the list, then to the calling screen; Start closes either level to gameplay. Paging moves 13 rows, matching the visible list. The existing 150-household shoulder-button jumps remain. Opening a smaller world clamps remembered selection, and an empty directory avoids reading a nonexistent household.

The original location summary separately scanned the population for each of five categories. `pop_counts_where()` now computes all five totals in one pass over the same residents, excluding the same `PF_GONE` entries. The modal also captures the bounded household count once on opening. Neither the clock nor population advances while this directory is open, so repeated updates and draws can reuse that count safely; reopening refreshes it.

The production-population regression compares all five results across 1,848 generated population, clock/day and gone-resident cases. It records 13,898,500 schedule evaluations for the prior five calls and 2,779,700 for the combined call: **five to one per included resident**. This is an operation-count improvement, not a claim of an 80% faster whole screen or a console FPS result.

## DS/DSi: a menu owns its controls

The Live dispatcher now routes modal pad/touch input before live-camera controls. Menu, interaction popups, Contacts, Jobs, Songs, Travel, Crafting, Farm and minigames cannot accidentally orbit, tilt, zoom or toggle the camera. The opening/closing frame retains the same ownership, so a held direction or touch does not act on the world when a modal disappears.

With the camera tool enabled, Menu can be opened through Start or its visible touch button. The camera toolbar and drag prompt are hidden while a modal owns the screen. The camera-tool preference survives the modal, while stale drag state is cleared; a fresh drag works after closing it. Contacts no longer needs to forcibly turn the camera tool off.

Normal live camera controls, trait-page household selection, skateboard controls, minigame input, and the separate title/options/create/map/buy/build paths retain their roles. Natural camera following/easing and simulation continue. The focused host test runs the production dispatcher and touch/menu functions; its current 500 checks pass, with behavioral failures preserved from the previous inline dispatcher.

## Smaller presentation changes

Planned expansion pages now say **Planned** and **Not playable yet**, explain that the preview's activities are unavailable in this build, and point back to available content. Internal overlay filenames, reserved save-byte counts and item codes are no longer displayed there. All 25 card definitions, their reservation metadata, installed-pack instructions, goals and rewards remain unchanged. Both replacement paragraphs fit the existing three-line budget under all three shipped font looks.

The [DS/DSi guide](../ports/dsi/README.md) now starts with current play, build and test instructions. Its contradictory D0 "not yet built" and DSi-only setup statements are preserved with the complete original 201-line text in a clearly labeled [development archive](DS_PORT_EARLY_HISTORY.md).

## Reproduce the focused checks

Run from the repository root, with tracked `assets/FONTS.BIN` present:

```sh
bash test/people_directory_test.sh
bash test/pop_counts_where_test.sh
bash test/build_ui_hints_test.sh
python3 ports/dsi/test/ds_modal_input_test.py
```

The People harness uses the real `main.c`, population logic, UI implementation and shipped fonts. It checks navigation, empty and resized populations, render-after-exit routing, taxi behavior, and actual emitted glyph bounds in both console mappings. It covers 3,480 rendered screens per mapping, including 3,003 list rows and 10,164 member rows across the three font looks and generated surname widths.

Native checks use the existing console toolchains/runners:

```sh
bash test/native_people_smoke.sh ps1 "$PWD/out-ps1-people"
bash test/native_people_smoke.sh dreamcast "$PWD/out-dc-people"
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_modal_input_smoke.sh "$PWD/out-ds"
```

The People replay builds a test-instrumented game and drives real controller navigation. The DS replay uses the built release ROM with its matching ELF and real button/touch input. Their manifests identify source, selected bank and binary bytes; runtime state and affected-screen captures are separate from successful compilation.

## Native results

| Platform | Normal 126-track build | Separate 127-track candidate | Evidence scope |
| --- | --- | --- | --- |
| PS1 | PASS | PASS | Real controller replay; 16 input/state samples and 11 captures per bank; stock 2 MiB RAM. |
| Dreamcast | PASS | PASS | Real controller replay including trigger chords; 16 samples and 12 captures per bank. |
| DS / DSi | PASS | PASS | Existing release ROM; 69 acceptance checks, 18 captures and eight RAM snapshots per bank. |

The independent audit rechecked 200 native artifact members, 82 captures and 20 RAM dumps totaling 100 MiB. All six regenerated result reports are byte-identical to their archived originals; every recorded source digest matches the published Git blobs. Both delivered DS ROMs match their native-tested ROM hashes exactly. [Native audit](console-clarity/2026-12-09/native-audit/NATIVE_RELEASE_AUDIT.json) · [Artifact and member identities](console-clarity/2026-12-09/native-index.json).

The coordinator visually inspected 17 original captures spanning all six platform/bank sets. The two examples below show the revised household detail and the DS Menu while the camera tool is enabled. Dreamcast source PPM captures are preserved here as lossless PNG copies, with exact RGB equality checked and both file hashes recorded. [Visual review](console-clarity/2026-12-09/visual-review.json).

![Dreamcast six-member household detail with separated fields and controller hints](console-clarity/2026-12-09/native/normal/dreamcast/people_01210.png)

![DS Menu owns input and hides the camera toolbar](console-clarity/2026-12-09/native/normal/ds/modal_530.png)

The normal PS1 production ELF retains **20,708 bytes** for SDK heap and CPU stack. The candidate production build records **20,596 bytes**. The test-instrumented People builds retain **17,028** and **16,932 bytes**, respectively. All exceed the unchanged **16,384-byte** floor; these are static headroom measurements, not runtime stack watermarks. [Normal production audit](console-clarity/2026-12-09/normal-ps1-audit.json) · [Candidate production audit](console-clarity/2026-12-09/candidate-ps1-audit.json) · [Fixture audit](console-clarity/2026-12-09/native-audit/NATIVE_RELEASE_AUDIT.md).

## Release requirements and limits

Normal PS1, Dreamcast and DS workflows retain the 126-track bank. The existing full-content workflow separately builds and checks the 127-track candidate from the same source. Both selections must pass the new native UI gates; all pre-existing required gates remain enabled. Stock PS1 native builds must retain the 16,384-byte minimum heap/stack headroom.

Native replay results, source/artifact identities, full workflow completion and both verified archives are recorded above. Physical console testing, enhanced DSi testing, a full UI tour and general FPS claims remain outside these scoped checks. The broader QA-011 interface audit is not closed by this pass.
