# BORE 2 console clarity — 2026-12-09

## Status

Implementation is based on verified main `72d67e5657ebb1ac2438ed45625e8bf24f958481`, following Android 0.43. The focused production-source host checks and the full 66-command portable console gate pass. The [independent source review](console-clarity/2026-12-09/source-review/whole-branch-review.md) found no blocking, high or medium finding. Native console builds, runtime replays and delivery verification are pending; this document does not yet certify a release.

This pass improves the existing PS1, Dreamcast and DS/DSi ports. It preserves gameplay content, save formats, world generation and music selection. Android application code is unchanged.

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

## Release requirements and limits

Normal PS1, Dreamcast and DS workflows retain the 126-track bank. The existing full-content workflow separately builds and checks the 127-track candidate from the same source. Both selections must pass the new native UI gates; all pre-existing required gates remain enabled. Stock PS1 native builds must retain the 16,384-byte minimum heap/stack headroom.

Native replay results, exact workflow/artifact identities, release hashes and playable downloads will be recorded here after verification. Physical console testing, enhanced DSi testing, a full UI tour and general FPS claims remain outside these scoped checks. The broader QA-011 interface audit is not closed by this pass.
