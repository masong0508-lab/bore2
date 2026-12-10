#!/usr/bin/env python3
"""Verify the maintained native Build route, including cancel-frame integrity.

All gameplay values come from the emulator's complete RAM and retained ELF
symbol table. No game-state injection or telemetry substitutes those values.
"""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import struct
import subprocess
import sys

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SOURCE_FILES = (
    "src/main.c", "src/world.c", "src/items.c",
    "ports/dreamcast/dc_pad_map.h", "ports/dreamcast/Makefile",
    "test/dc_build_ui_smoke.sh", "test/dc_build_ui_verify.py", "tools/dcrun.c",
    "tools/verify_packaged_music.py", "tools/preserve_soundtrack.py",
)
MODES = ("baseline", "actions", "exit", "cancel_before", "cancel_circle", "cancel_start")


def fail(message):
    raise SystemExit(f"DC BUILD FAIL: {message}")


def receipt(path):
    data = path.read_bytes()
    return {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}


def source_identity():
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    diff = subprocess.check_output(["git", "diff", "--binary", "HEAD"], cwd=ROOT)
    return {
        "commit": head,
        "tracked_diff_sha256": hashlib.sha256(diff).hexdigest(),
        "tracked_clean": not diff,
        "selected_override": os.environ.get("BORE_TOUKEBOX_PS1") or None,
        "compile_flags": ["AUTO_CITY=1", "CIT_STAND=1", "DC_BUILD_UX_SMOKE=1"],
        "files": {name: receipt(ROOT / name) for name in SOURCE_FILES},
    }


def prepare(out):
    out.mkdir(parents=True, exist_ok=True)
    (out / "source-start.json").write_text(json.dumps(source_identity(), indent=2) + "\n")


def verify(out):
    source = json.loads((out / "source-start.json").read_text())
    if source != source_identity():
        fail("source changed during the native build/replays")
    bank_path = out / "rom/content/SONGS.BIN"
    catalog_path = out / "rom/content/songs.inc"
    bank = bank_path.read_bytes()
    catalog = catalog_path.read_text()
    match = re.search(r"^#define NSONGS (\d+)\s*$", catalog, re.M)
    if not match:
        fail("selected catalog has no song count")
    count = int(match[1])
    override = source["selected_override"]
    if count != (127 if override else 126):
        fail(f"unexpected selected soundtrack count {count}")
    if override:
        for name in ("SONGS.BIN", "songs.inc"):
            if receipt(Path(override) / name) != receipt(out / "rom/content" / name):
                fail(f"selected override {name} was not used")
    sys.path.insert(0, str(ROOT / "tools"))
    from preserve_soundtrack import console_records
    from verify_packaged_music import verify_dc
    console_records(bank, catalog, count)
    verify_dc(bank, out / "rom/bore2_dc.gdi")
    bank_identity = dict(song_count=count, selected_override=override,
                         soundtrack=receipt(bank_path), catalog=receipt(catalog_path),
                         packaged_soundtrack_verified=True)
    symbols = {}
    for line in (out / "symbols.txt").read_text().splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[2] in "bBdDrR":
            symbols.setdefault(parts[3], []).append((int(parts[0], 16) & 0xFFFFFF, int(parts[1], 16)))

    def symbol(name, size):
        matches = symbols.get("_" + name, []) + symbols.get(name, [])
        if len(matches) != 1 or matches[0][1] != size or matches[0][0] > 16 * 1024 * 1024 - size:
            fail(f"no unique {size}-byte RAM symbol {name}: {matches}")
        return matches[0][0]

    def read_state(mode):
        path = out / f"build_{mode}_ram.bin"
        if not path.is_file() or path.stat().st_size != 16 * 1024 * 1024:
            fail(f"missing complete 16MiB RAM: {mode}")
        mem = path.read_bytes()
        scalar_names = (
            "state", "build_lvl", "build_peek", "build_tool", "build_fl",
            "cash", "world_zone", "home_city", "nprops", "world_stamp",
            "world_roof_style", "world_roof_col", "world_roof_pitch",
        )
        result = {name: struct.unpack_from("<i", mem, symbol(name, 4))[0] for name in scalar_names}
        result["buttons"] = struct.unpack_from("<H", mem, symbol("btn", 2))[0]
        result["previous_buttons"] = struct.unpack_from("<H", mem, symbol("btn_prev", 2))[0]
        result["world"] = {}
        for name, size in (("lifeMap", 80 * 81), ("floorMap", 80 * 80), ("wallMap", 80 * 80)):
            offset = symbol(name, size)
            result["world"][name] = hashlib.sha256(mem[offset:offset + size]).hexdigest()
        return result

    def shots(mode, count):
        pictures = sorted(out.glob(f"build_{mode}_*.ppm"))
        if len(pictures) != count:
            fail(f"missing {mode} native images: {len(pictures)} != {count}")
        result = []
        for path in pictures:
            with Image.open(path) as image:
                rgb = image.convert("RGB")
                width, height = rgb.size
                colors = len(set(rgb.getdata()))
                if width < 320 or height < 240 or colors < 90:
                    fail(f"blank/native screenshot: {path.name} {width}x{height}, {colors} colors")
                result.append(dict(name=path.name, width=width, height=height, colors=colors))
        return result

    states = {mode: read_state(mode) for mode in MODES}
    baseline, actions, leave = (states[mode] for mode in MODES[:3])
    base_expected = dict(state=5, build_lvl=0, build_peek=0, build_tool=0, build_fl=1)
    action_expected = dict(state=5, build_lvl=1, build_peek=1, build_tool=1, build_fl=2)
    if any(baseline[name] != value for name, value in base_expected.items()):
        fail(f"test-only entry did not reach initial Build Mode: {baseline}")
    if any(actions[name] != value for name, value in action_expected.items()):
        fail(f"trigger chords did not change storey, roof, tool and room floor: {actions}")
    if leave["state"] != 3:
        fail(f"B did not exit Build Mode: {leave}")

    before = states["cancel_before"]
    # AUTO_CITY's ordinary entry is unowned ground. Holding A there used to
    # return before the B/Start exit check. Verify that precondition in RAM.
    cancel_expected = dict(state=5, build_tool=0, build_lvl=0, world_zone=3, home_city=0, nprops=0)
    if any(before[name] != value for name, value in cancel_expected.items()):
        fail(f"held-action cancellation fixture is not unowned city Build: {before}")
    if before["buttons"] & 0x4000 or before["previous_buttons"] & 0x4000:
        fail("before snapshot did not observe A held across two gameplay input samples")
    preserved = ("cash", "world", "world_stamp", "world_roof_style", "world_roof_col", "world_roof_pitch")
    for mode in ("cancel_circle", "cancel_start"):
        after = states[mode]
        if after["state"] != 3 or after["build_lvl"] != 0:
            fail(f"{mode}: held A swallowed the exit: {after}")
        for name in preserved:
            if after[name] != before[name]:
                fail(f"{mode}: exit changed {name}: {before[name]} -> {after[name]}")

    pictures = {mode: shots(mode, 3 if mode in MODES[:3] else 2) for mode in MODES}
    retained = [out / "source-start.json", out / "symbols.txt", out / "rom/bore2_dc.elf",
                out / "rom/bore2_dc.gdi", out / "rom/content/selection.sha256",
                out / "rom/content/SONGS.BIN", out / "rom/content/songs.inc"]
    gdi = (out / "rom/bore2_dc.gdi").read_text().splitlines()
    if not gdi or int(gdi[0]) != len(gdi) - 1:
        fail("malformed retained GDI")
    for line in gdi[1:]:
        fields = shlex.split(line)
        if len(fields) != 6:
            fail("malformed GDI track")
        track = out / "rom" / fields[4]
        if track.resolve().parent != (out / "rom").resolve():
            fail("GDI track outside retained ROM directory")
        retained.append(track)
    for mode in MODES:
        retained.extend((out / f"build_{mode}_ram.bin", out / f"{mode}.route", out / f"{mode}.log"))
        retained.extend(out.glob(f"build_{mode}_*.ppm"))
    files = {str(path.relative_to(out)): receipt(path) for path in retained}
    report = dict(
        result="PASS", emulator="Flycast HLE", source=source, bank=bank_identity,
        baseline=baseline, after_chords=actions, after_exit=leave,
        cancellation={mode: states[mode] for mode in MODES[3:]},
        screenshots=pictures, files=files,
        note="Native rendering and physical-button replay after the existing AUTO_CITY/Build entry fixture, "
             "with CIT_STAND=1 disabling its scripted eastward stroll. "
             "Cancellation checks held A on unowned city ground against full ground-tile/floor/wall, cash and roof state. "
             "Owned-lot edits, carried items, room cancellation and upper-storey mutations are covered by the actual-handler host gate. "
             "Not physical hardware or FPS certification.",
    )
    (out / "build_ux_results.json").write_text(json.dumps(report, indent=2) + "\n")
    print("DC BUILD MODE PASS: trigger chords, B exit, held-A + B/Start exits, unchanged cash/world, source and artifact receipts")


def main():
    if len(sys.argv) != 3 or sys.argv[1] not in ("prepare", "verify"):
        raise SystemExit("usage: dc_build_ui_verify.py prepare|verify OUT")
    out = Path(sys.argv[2]).resolve()
    (prepare if sys.argv[1] == "prepare" else verify)(out)


if __name__ == "__main__":
    main()
