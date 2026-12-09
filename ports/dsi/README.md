# BORE 2 for Nintendo DS and DSi

The current port builds a normal Nintendo DS `.nds` ROM with cartridge code `BR2D`. It includes the life simulation, generated neighborhoods, building and furnishing, resident interactions, activities, minigames and the normal 126-track soundtrack. The checked-in build and native regression workflow uses melonDS in DS mode; enhanced DSi behavior and physical hardware require separate validation.

## Play

Open the [DS/DSi build workflow](https://github.com/masong0508-lab/bore2/actions/workflows/build-ds.yml), choose a successful run for the source you want, and download **bore2_dsi_rom**. Extract the `.nds` file and open it in a DS emulator or a compatible cartridge loader. A workflow must finish successfully before its build is described as verified.

In Live mode, tap the world to walk or choose an interaction. Open **Menu** with Start or its touch button for building, jobs, saving and other activities. The **Cam** panel offers touch camera controls; L/R turn the view, X/Y zoom, and Select switches follow/free camera. Menu controls belong to the open panel.

Use **Menu → Save** before leaving a life. Keep the emulator or cartridge save alongside the ROM when replacing a build. The port detects supported 8 KiB and 64 KiB save chips; available space affects how many edited lots fit. The Safe save-space setting keeps two copies for recovery. See the current save tests below for the behavior covered in CI.

## Build from the repository

Run commands from the repository root. The maintained build path restores the repository's pinned DS toolchain and uses Clang/LLVM 18; it does not require the early D0 devkitPro/DSi-only setup.

```bash
tools/dsbuild/restore.sh
OUT="$PWD/out-ds" tools/dsbuild/mkp.sh
```

This produces `out-ds/bore.nds` and its corresponding `bore.elf`. Install the host dependencies listed in [build-ds.yml](../../.github/workflows/build-ds.yml) before restoring the toolchain. The [DS toolchain guide](../../tools/dsbuild/README.md) describes the compiler, ARM7, sound-bank packaging and emulator runner.

The normal build retains 126 tracks. The guarded 127-track full-content candidate uses `BORE_TOUKEBOX_DS` and the [separate candidate workflow](../../.github/workflows/toukebox-integration.yml); keep those artifacts separately labeled.

## Verify changes

The native smoke tests use the matching ROM and ELF together:

```bash
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_flow.sh "$PWD/out-ds"
DSRUN=/tmp/dsrun bash ports/dsi/test/ds_modal_input_smoke.sh "$PWD/out-ds"
```

The first exercises purchase/save/load and jobs through the real screens. The second checks menu input ownership while the camera tool is enabled. The full [DS workflow](../../.github/workflows/build-ds.yml) also covers historical saves, safe deletion, islands and stairs, generated homes, skating, roof/cutaway rendering, activities, and soundtrack packaging. An emulator result is not a measurement of physical-console frame rate.

## Development references

- [Current cross-port roadmap](../../docs/ROADMAP.md) and [DS/DSi roadmap](../../docs/DSI_ROADMAP.md).
- [Native visual atlas](../../docs/DS_VISUAL_ATLAS.md) and [skate geometry](../../docs/DS_SKATE_GEOMETRY.md).
- [D0–D43 development archive](../../docs/DS_PORT_EARLY_HISTORY.md): the original notes, including their historical limitations and measurements.
