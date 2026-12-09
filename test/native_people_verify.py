#!/usr/bin/env python3
"""Prepare and verify real console People replays; self-test never claims one ran."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import re
import shlex
import struct
import subprocess
import sys

LIFE, DIRECTORY, PHONE = 3, 14, 20
KEYS = [0, 0x4000, 0x10, 0x40, 0x2000, 0x800, 0x400,
        0x200, 0x100, 0x2000, 0x4000, 0x4000, 8, 1, 0x4000, 8]
FIELDS = ("frame", "pressed", "before", "state", "household", "detail",
          "member", "drawn_rows", "minute", "day")
SHOTS = [(-1, "initial_list", 13), (0, "detail_first", 6),
         (1, "detail_sixth", 6), (3, "detail_back_to_list", 13),
         (4, "one_page_forward", 13), (6, "large_jump_forward", 13),
         (8, "list_back_to_phone", 0), (10, "detail_reopened", 6),
         (11, "detail_start_to_life", 0), (13, "list_reopened", 13),
         (14, "list_start_to_life", 0)]


def require(value, reason):
    if not value:
        raise ValueError(reason)


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def sources(root):
    paths = set(root.glob("src/*")) | set(root.glob("ports/dreamcast/*.c")) | set(root.glob("ports/dreamcast/*.h"))
    paths |= set(root.glob("ports/dreamcast/psx/*.h")) | set(root.glob("assets/*.h")) | set(root.glob("assets/*.inc"))
    paths |= {root / p for p in ("CMakeLists.txt", "ports/dreamcast/Makefile", "assets/FONTS.BIN",
                                "test/native_people_fixture.h", "test/native_people_smoke.sh", "test/native_people_verify.py")}
    return {str(p.relative_to(root)): digest(p) for p in sorted(paths) if p.is_file()}


def prepare(port, out, root):
    first, step = (3000 if port == "ps1" else 1000), 140
    buttons = ["b", "up", "down", "a", "r", "l", "r2", "l2", "a", "b", "b", "start", "select", "b", "start"]
    if port == "dreamcast":
        buttons[4:8] = ["r2", "l2", "l2 r2 down", "l2 r2 up"]
        buttons[12] = "l2 r2 start"
    events = []
    for index, group in enumerate(buttons):
        events.extend((first + step * index, key) for key in group.split())
    captures = []
    for index, label, rows in SHOTS:
        frame = first - 60 if index < 0 else first + step * index + 70
        events.append((frame, "shot"))
        captures.append(dict(frame=frame, label=label, rows=rows))
    (out / "route.txt").write_text("# Real RetroPad input; DC page/jump/phone use physical trigger chords.\n" +
                                   "".join(f"{frame} {key}\n" for frame, key in sorted(events)))
    (out / "route.json").write_text(json.dumps(dict(port=port, frames=first + 14 * step + 170,
                                                   screenshots=captures), indent=2) + "\n")
    identity = dict(commit=subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip(),
                    source_sha256=sources(root),
                    tracked_changes=subprocess.check_output(["git", "diff", "--name-only", "HEAD"], cwd=root, text=True).splitlines())
    (out / "source-start.json").write_text(json.dumps(identity, indent=2) + "\n")


def identity(port, out, root):
    before = json.loads((out / "source-start.json").read_text())
    require(before["source_sha256"] == sources(root), "source changed during native build")
    require(before["commit"] == subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip(),
            "source commit changed during native build")
    rom = out / "rom"
    bank = rom / "content" / "SONGS.BIN"
    catalog = rom / "content" / "songs.inc"
    match = re.search(r"^#define NSONGS (\d+)$", catalog.read_text(), re.M)
    require(match is not None, "selected catalog has no song count")
    count = int(match[1])
    override = os.environ.get("BORE_TOUKEBOX_PS1", "")
    require(count == (127 if override else 126), f"unexpected selected soundtrack count {count}")
    if override:
        require(digest(Path(override) / "SONGS.BIN") == digest(bank), "selected override bank was not used")
        require(digest(Path(override) / "songs.inc") == digest(catalog), "selected override catalog was not used")
    sys.path.insert(0, str(root / "tools"))
    if port == "ps1":
        from packs import iso_files
        raw = (rom / "bore2.bin").read_bytes()
        location, size = iso_files(raw)["SONGS.BIN"]
        packaged = b"".join(raw[i * 2352 + 24:i * 2352 + 2072]
                            for i in range(location, location + (size + 2047) // 2048))[:size]
        require(packaged == bank.read_bytes(), "PS1 replay disc soundtrack differs from selected bank")
        images = [rom / "bore2.bin", rom / "bore2.cue", rom / "bore2.elf"]
    else:
        from verify_packaged_music import verify_dc
        gdi = rom / "bore2_dc.gdi"
        verify_dc(bank.read_bytes(), gdi)
        images = [gdi, rom / "bore2_dc.elf"]
        images += [rom / shlex.split(line)[4] for line in gdi.read_text().splitlines()[1:]]
    report = dict(before, port=port, song_count=count, selected_override=override or None,
                  compile_flags=["AUTO_CITY=1", "NATIVE_PEOPLE_SMOKE=1"],
                  soundtrack_sha256=digest(bank), catalog_sha256=digest(catalog),
                  packaged_soundtrack_verified=True, route_sha256=digest(out / "route.txt"),
                  image_sha256={str(p.relative_to(out)): digest(p) for p in images})
    (out / "source-bank.json").write_text(json.dumps(report, indent=2) + "\n")


def expected_states(pick):
    # before, after, selection, detail, member, actual rows drawn in that frame
    return [(DIRECTORY, DIRECTORY, pick, -1, 0, 13),
            (DIRECTORY, DIRECTORY, pick, pick, 0, 6),
            (DIRECTORY, DIRECTORY, pick, pick, 5, 6),
            (DIRECTORY, DIRECTORY, pick, pick, 0, 6),
            (DIRECTORY, DIRECTORY, pick, -1, 0, 13),
            (DIRECTORY, DIRECTORY, pick + 13, -1, 0, 13),
            (DIRECTORY, DIRECTORY, pick, -1, 0, 13),
            (DIRECTORY, DIRECTORY, pick + 150, -1, 0, 13),
            (DIRECTORY, DIRECTORY, pick, -1, 0, 13),
            (DIRECTORY, PHONE, pick, -1, 0, 0),
            (PHONE, DIRECTORY, pick, -1, 0, 0),
            (DIRECTORY, DIRECTORY, pick, pick, 0, 6),
            (DIRECTORY, LIFE, pick, -1, 0, 0),
            (LIFE, PHONE, pick, -1, 0, 0),
            (PHONE, DIRECTORY, pick, -1, 0, 0),
            (DIRECTORY, LIFE, pick, -1, 0, 0)]


def verify_trace(entry, rows):
    pick, households, minute, day = entry
    require(150 <= pick < households - 150, f"fixture did not select an interior six-member family: {entry}")
    require(len(rows) == len(KEYS), f"expected {len(KEYS)} input/state samples, got {len(rows)}")
    for index, (row, keys, expected) in enumerate(zip(rows, KEYS, expected_states(pick))):
        require((row[1] & 0xffff) == keys, f"event {index}: wrong or missing controller input {row[1] & 0xffff:#x} != {keys:#x}")
        require(tuple(row[2:8]) == expected, f"event {index}: native state/rows {tuple(row[2:8])} != {expected}")
        require(index == 0 or row[0] > rows[index - 1][0], f"event {index}: trace time did not advance")
        if index <= 12:
            require(tuple(row[8:10]) == (minute, day), f"event {index}: modal directory/phone advanced simulation time")
    require(tuple(rows[14][8:10]) == tuple(rows[15][8:10]), "reopened directory advanced simulation time")
    return [dict(zip(FIELDS, row)) for row in rows]


def screenshots(port, out):
    from PIL import Image
    wanted = json.loads((out / "route.json").read_text())["screenshots"]
    paths = sorted((out / "shots").rglob("frame_*.png")) if port == "ps1" else sorted(out.glob("people_*.ppm"))
    require(len(paths) == len(wanted) + (port == "dreamcast"), f"expected {len(wanted)} scripted images plus DC final frame, got {len(paths)}")
    result = []
    for index, path in enumerate(paths):
        label = wanted[index] if index < len(wanted) else dict(label="final_frame", rows=0)
        with Image.open(path) as image:
            im = image.convert("RGB")
            width, height = im.size
            colors = len(set(im.getdata()))
            require((width, height) == (320, 240) if port == "ps1" else width >= 320 and height >= 240,
                    f"non-native image dimensions: {path.name}: {im.size}")
            require(colors >= 40, f"blank or incomplete native image: {path.name}")
            screen = im.resize((320, 240), Image.Resampling.NEAREST)
            bands = []
            if label["rows"]:
                y0, stride, x0 = (45, 28, 36) if label["rows"] == 6 else (58, 12, 16)
                for row in range(label["rows"]):
                    lines = (0, 12) if label["rows"] == 6 else (0,)
                    for delta in lines:
                        y = y0 + row * stride + delta
                        ink = sum(r < 150 and g < 170 and b < 215 for r, g, b in screen.crop((x0, y, 300, y + 8)).getdata())
                        require(ink >= 8, f"{label['label']} missing native text in row {row + 1}, line {delta}: {ink} pixels")
                        bands.append(ink)
            result.append(dict(label=label["label"], image=str(path.relative_to(out)), width=width,
                               height=height, distinct_colors=colors, text_band_pixels=bands, sha256=digest(path)))
    return result


def verify(port, out):
    ram_path = out / ("ram.bin" if port == "ps1" else "people_ram.bin")
    ram = ram_path.read_bytes()
    require(len(ram) == (2 if port == "ps1" else 16) * 1024 * 1024, "native RAM size mismatch")
    symbols = {}
    for line in (out / "symbols.txt").read_text().splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[2] in "bBdDrR":
            symbols.setdefault(parts[3].lstrip("_"), []).append((int(parts[0], 16) & 0xffffff, int(parts[1], 16)))

    def read(name, count=1, code="i"):
        entries = symbols.get(name, [])
        require(len(entries) == 1, f"missing or ambiguous native symbol {name}")
        offset, size = entries[0]
        require(size == struct.calcsize(code) * count and offset + size <= len(ram), f"native symbol bounds mismatch: {name}")
        return struct.unpack_from(f"<{count}{code}", ram, offset)

    require(read("native_people_ready") == (1,), "test entry never found its generated six-member household")
    count, = read("native_people_trace_n")
    require(0 <= count <= 24, "invalid native trace length")
    values = read("native_people_trace", 24 * 10, "h")
    rows = [values[i * 10:i * 10 + 10] for i in range(count)]
    trace = verify_trace(read("native_people_entry", 4), rows)
    require(read("state") == (LIFE,), "final native screen is not live gameplay")
    require(read("font_look") == (1,), "native replay did not use the readable font look")
    if port == "ps1":
        require(read("ram8") == (0,), "PS1 replay unexpectedly enabled expanded RAM")
    identity_report = json.loads((out / "source-bank.json").read_text())
    require(identity_report["port"] == port and identity_report["packaged_soundtrack_verified"], "missing packaged source/bank identity")
    require(identity_report["route_sha256"] == digest(out / "route.txt"), "controller replay changed after build")
    pictures = screenshots(port, out)
    report = dict(result="PASS", port=port, source_commit=identity_report["commit"],
                  song_count=identity_report["song_count"], soundtrack_sha256=identity_report["soundtrack_sha256"],
                  source_bank_manifest="source-bank.json", entry=list(read("native_people_entry", 4)),
                  trace=trace, screenshots=pictures, ram_bytes=len(ram), ram_sha256=digest(ram_path),
                  note="Real native emulator pad replay, RAM state and rendered rows; host tests check exact glyph bounds in all three looks. Not physical-console or FPS certification.")
    (out / "people_results.json").write_text(json.dumps(report, indent=2) + "\n")
    print(f"{port} PEOPLE PASS: native list/detail, six members, 13/150-row navigation, Back to phone and both Start exits; {len(pictures)} screenshots")


def self_test():
    entry = (160, 874, 720, 0)
    valid = [[200 + i * 20, keys, *state, 720, 0]
             for i, (keys, state) in enumerate(zip(KEYS, expected_states(entry[0])))]
    verify_trace(entry, valid)
    rejected = 0
    for row, field, value in ((12, 3, DIRECTORY), (9, 3, LIFE), (5, 4, 175),
                              (1, 7, 5), (9, 7, 13), (4, 8, 721), (6, 1, 0)):
        broken = [list(values) for values in valid]
        broken[row][field] = value
        try:
            verify_trace(entry, broken)
        except ValueError:
            rejected += 1
        else:
            raise AssertionError(f"verifier accepted broken event {row}, field {field}")
    print(f"Native People verifier self-test PASS: expected trace accepted, {rejected} incorrect input/state/row/time traces rejected; native replay not run")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("command", nargs="?", choices=("prepare", "identity", "verify"))
    parser.add_argument("port", nargs="?", choices=("ps1", "dreamcast"))
    parser.add_argument("out", nargs="?", type=Path)
    args = parser.parse_args()
    if args.self_test:
        self_test(); return
    require(args.command and args.port and args.out, "command, port and output directory required")
    root = Path(__file__).resolve().parent.parent
    if args.command == "prepare": prepare(args.port, args.out, root)
    elif args.command == "identity": identity(args.port, args.out, root)
    else: verify(args.port, args.out)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, AssertionError, KeyError) as error:
        raise SystemExit(f"PEOPLE FAIL: {error}") from error
