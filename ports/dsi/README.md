# BORE 2 for Nintendo DS and DSi

The current port builds a normal Nintendo DS `.nds` ROM with cartridge code `BR2D`. It includes the life simulation, generated neighborhoods, building and furnishing, resident interactions, activities, minigames and the normal 126-track soundtrack. The checked-in build and native regression workflow uses melonDS in DS mode; enhanced DSi behavior and physical hardware require separate validation.

## Play

Use **Create a Bore → Basics → Add dog** to create a companion for free. For an existing life, visit **Home → Adoption Center**. The [play guide](../../docs/DS_PLAY_GUIDE.md#bring-a-dog-home) covers the editor, adoption, care and save compatibility. To play **You’re a Winner V9**, open **Activities → Jukebox** and go to the last page of Classics.

Open the [DS/DSi build workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build-ds.yml), choose a successful run for the source you want, and download **bore2_dsi_rom**. Extract the `.nds` file and open it in a DS emulator or a compatible cartridge loader. A workflow must finish successfully before its build is described as verified.

In Live mode, tap the world to walk or choose an interaction. Open **Menu** with Start or its named touch button. Home, People, Activities and Game organize the full-width action rows. Use Up/Down and A, change sections with Left/Right or L/R, and go back with B. The **Cam** panel offers touch camera controls; L/R turn the live view, X/Y zoom, and Select switches follow/free camera. Menu controls belong to the open panel.

Use **Menu → Game → Save** before leaving a life. Continue resumes the saved lot directly. **Save and title** retains the session if saving fails. Keep the emulator or cartridge save alongside the ROM when replacing a build. The port detects supported 8 KiB and 64 KiB save chips; available space affects how many edited lots fit. The Safe save-space setting keeps two copies for recovery. See the current save tests below for the behavior covered in CI.

**Settings → Time** puts day duration, simulation speed, need decay and menu pausing together. The new default is about four real seconds per game minute at 1×, with gentler passive needs and menu pausing enabled. See the [DS play guide](../../docs/DS_PLAY_GUIDE.md) for controls, migration behavior, real-time mode and save instructions.

## Build from the repository

Run commands from the repository root. The maintained build path restores the repository's pinned DS toolchain and uses Clang/LLVM 18; it does not require the early D0 devkitPro/DSi-only setup.

```bash
tools/dsbuild/restore.sh
OUT="$PWD/out-ds" tools/dsbuild/mkp.sh
```

This produces `out-ds/bore.nds` and its corresponding `bore.elf`. Install the host dependencies listed in [build-ds.yml](../../.github/workflows/build-ds.yml) before restoring the toolchain. The [DS toolchain guide](../../tools/dsbuild/README.md) describes the compiler, ARM7, sound-bank packaging and emulator runner.

The normal build has 127 tracks. The guarded 128-track full-content candidate uses `BORE_TOUKEBOX_DS` and the [separate candidate workflow](../../.github/workflows/toukebox-integration.yml); keep those artifacts separately labeled.

## Verify changes

The native smoke tests use the matching ROM and ELF together:

```bash
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_flow.sh "$PWD/out-ds"
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_modal_input_smoke.sh "$PWD/out-ds"
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_play_flow_smoke.sh "$PWD/out-ds"
```

These exercise purchase/save/load and jobs, menu input ownership with the camera tool enabled, and the new navigation, time settings and cold Continue. Host regression entry points are `python3 ports/dsi/test/ds_play_flow_test.py` and `python3 ports/dsi/test/ds_pacing_test.py`. The full [DS workflow](../../.github/workflows/build-ds.yml) also covers historical saves, safe deletion, islands and stairs, generated homes, skating, roof/cutaway rendering, activities, and soundtrack packaging. An emulator result is not a measurement of physical-console frame rate.

## Development references

- [Current cross-port roadmap](../../docs/ROADMAP.md) and [DS/DSi roadmap](../../docs/DSI_ROADMAP.md).
- [Native visual atlas](../../docs/DS_VISUAL_ATLAS.md) and [skate geometry](../../docs/DS_SKATE_GEOMETRY.md).
- [D0–D43 development archive](../../docs/DS_PORT_EARLY_HISTORY.md): the original notes, including their historical limitations and measurements.
