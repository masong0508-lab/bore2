#!/usr/bin/env python3
"""Native DS play acceptance: release ROM, visible controls, persisted saves.

The pristine route has no fixture changes. A separate, fully recorded fixture
extends its actual save with a six-member household and a valid stair landing.
There are no game test hooks, emulated RAM writes or hidden legacy hit targets.
"""
import argparse
import tempfile
import copy
import csv
import difflib
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import zlib

from ds_modal_input_check import digest, git, png_from_ppm, write_json

ROOT = Path(__file__).resolve().parents[3]
FIELDS = ("mode", "seed", "funds", "nsim", "ctl", "cur_sim", "cur_set", "lot_bx", "lot_by",
          "home_bx", "home_by", "nown", "nobj", "minutes", "menu_open", "menu_tab", "menu_sel",
          "popup", "info_pg", "opt_on", "o_tab", "o_day", "o_need", "o_pause", "o_pacing",
          "o_spd", "speed", "o_rt", "title_new_kind", "sav_have", "mus_n", "mus_ok",
          "active_ticks", "minute_ticks")
BUFFERS = ("sname", "sims", "slv", "life", "csx", "dtr", "psd", "fid", "fpar", "fpt",
           "own", "flr", "hwl", "vwl", "uflr", "uhwl", "uvwl", "objs")
CORE = ("seed", "minutes", "funds", "nsim", "ctl", "cur_sim", "cur_set", "lot_bx", "lot_by")
SIM_BYTES, CORE_BYTES, LOT_START = 152, 92, 1508
MAGIC = 0x53325242


def key(frame, value):
    return f"{frame}-{frame + 3}:{value:x}:-1,-1"


def tap(frame, x, y):
    return f"{frame}-{frame + 3}:0:{x},{y}"


RUNS = {
    "play": {
        "frames": 4320,
        "route": [key(100, 1), key(120, 1), key(140, 8), key(160, 1), key(200, 1), key(1300, 8), key(1380, 0x10), key(1420, 1),
                  key(1500, 0x80), key(1540, 1), key(1600, 8), key(1640, 0x20), tap(1680, 128, 122),
                  key(1780, 8), key(1860, 8), tap(1900, 38, 26), tap(1940, 128, 122), key(2020, 2),
                  key(2100, 8), tap(2140, 218, 26), tap(2180, 128, 74), tap(2220, 24, 108),
                  tap(2300, 236, 15), tap(2340, 236, 41), tap(2420, 152, 41),
                  tap(2460, 152, 67), tap(2500, 152, 67), key(2580, 2),
                  key(3880, 8), tap(3920, 218, 26), tap(3960, 128, 98), key(4040, 2),
                  key(4080, 8), tap(4120, 218, 26), tap(4160, 128, 122)],
        "shots": [80, 145, 180, 300, 1260, 1340, 1400, 1460, 1580, 1740, 1780, 1781, 1782, 1820,
                  1980, 2020, 2021, 2022, 2060,
                  2260, 2380, 2540, 2640, 3840, 4000, 4300],
        "ram": [300, 1260, 1340, 1580, 1740, 1780, 1781, 1782, 1980, 2020, 2021, 2022,
                2540, 2640, 3840, 4300],
        "map_returns": [[1740, [1780, 1781, 1782], "Start"], [1980, [2020, 2021, 2022], "B"]],
    },
    "resume": {
        "frames": 600,
        "route": [tap(100, 128, 65), key(180, 2), tap(220, 128, 40), key(225, 8),
                  tap(360, 218, 26), tap(400, 128, 74), tap(440, 24, 108)],
        "shots": [80, 150, 200, 280, 500, 580],
        "ram": [150, 280, 500, 580],
        "paused_continue_frame": 280,
    },
    "family": {
        "frames": 1540,
        "route": [key(100, 1), key(105, 8), tap(280, 98, 26), tap(320, 128, 50),
                  key(400, 0x80), key(440, 1), key(520, 8), tap(560, 98, 26), tap(600, 128, 50),
                  key(640, 0x40), key(680, 1), key(760, 8), tap(800, 38, 26), tap(840, 128, 122),
                  key(940, 8), key(1040, 8), tap(1080, 38, 26), tap(1120, 128, 122), key(1220, 2),
                  key(1320, 8), tap(1360, 218, 26), tap(1400, 128, 122)],
        "shots": [80, 200, 360, 480, 720, 900, 940, 941, 942, 1000, 1180, 1220, 1221, 1222, 1280, 1520],
        "ram": [200, 360, 480, 720, 900, 940, 941, 942, 1180, 1220, 1221, 1222, 1520],
        "map_returns": [[900, [940, 941, 942], "Start"], [1180, [1220, 1221, 1222], "B"]],
    },
    "travel": {
        "frames": 1300,
        "route": [key(100, 1), key(105, 8), tap(260, 38, 26), tap(300, 128, 122),
                  key(380, 0x10), key(420, 1), key(540, 8), tap(580, 38, 26), tap(620, 128, 122),
                  key(700, 0x20), key(740, 1), key(860, 8), tap(900, 98, 26), tap(940, 128, 50),
                  key(1040, 2), key(1080, 8), tap(1120, 218, 26), tap(1160, 128, 122)],
        "shots": [180, 340, 500, 660, 820, 1000, 1280],
        "ram": [180, 340, 500, 660, 820, 1000, 1280],
        "paused_continue_frame": 180,
    },
}


def symbol_table(path):
    symbols = {}
    for line in path.read_text().splitlines():
        p = line.split()
        if len(p) == 4 and re.fullmatch(r"[a-fA-F0-9]+", p[0]):
            symbols[p[3]] = {"address": int(p[0], 16), "size": int(p[1], 16)}
    for name, offset in (("active_ticks", 0), ("minute_ticks", 4)):
        symbols[name] = {"address": symbols["live_pacing"]["address"] + offset, "size": 4}
    for name in (*FIELDS, *BUFFERS):
        if name not in symbols or not 0x02000000 <= symbols[name]["address"] < 0x02400000:
            raise ValueError(f"Missing production RAM symbol {name}")
    expected = {"sims": 912, "sname": 120, "slv": 6, "life": 120, "csx": 48}
    if any(symbols[name]["size"] != size for name, size in expected.items()):
        raise ValueError("Production save structure sizes changed; update this independent decoder")
    return {name: symbols[name] for name in (*FIELDS, *BUFFERS)}


def trait_layout(evidence):
    source = evidence / "trait-layout.c"
    source.write_text('#define TR_HOST\n#include "traits.h"\n#include <stdio.h>\n'
                      'int main(void){printf("%zu %zu %zu %zu %zu\\n",sizeof(TrState),'
                      'offsetof(TrState,wish),offsetof(TrState,f),offsetof(TrState,ev),offsetof(TrState,wd));}\n')
    exe = evidence / "trait-layout"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c99", "-I", str(ROOT / "src"),
                    str(source), "-o", str(exe)], check=True)
    values = map(int, subprocess.check_output([str(exe)], text=True).split())
    return dict(zip(("size", "wish", "flags", "events", "wishes_done"), values))


def prepare(build, bank_dir, runner):
    e = build / "play-flow"
    e.mkdir(exist_ok=True)
    for pattern in ("*-ram_*.bin", "*-ram_*.bin.gz", "*.ppm", "*.png", "results.json", "states.json"):
        for p in e.glob(pattern):
            p.unlink()
    symbols = symbol_table(e / "symbols.txt")
    layout = trait_layout(e)
    if layout["size"] * 6 != symbols["dtr"]["size"]:
        raise ValueError("Host and native trait layouts disagree")
    bank = (bank_dir / "dsmusic.bin").resolve()
    music = bank.read_bytes()
    magic, count, stride, start = struct.unpack_from("<4sIII", music)
    if (magic, stride, start) != (b"BDM2", 96, 16) or count not in (127, 128):
        raise ValueError("Expected the selected standard or candidate soundtrack bank")
    rom = (build / "bore.nds").read_bytes()
    embedded = []
    for m in re.finditer(rb"BMDA(.{8})BDM\.", rom, re.S):
        offset, size = struct.unpack("<II", m[1])
        if offset and offset + size <= len(rom) and rom[offset:offset + size] == music:
            embedded.append({"offset": offset, "bytes": size})
    if len(embedded) != 1:
        raise ValueError("ROM does not contain exactly the selected complete soundtrack bank")
    paths = git("ls-files", "ports/dsi/source", "src", "tools/dsbuild", "tools/dsemu/run.cpp",
                "tools/neighborhood_music.py", "tools/preserve_soundtrack.py").splitlines()
    paths += ["ports/dsi/test/ds_play_flow_smoke.sh", "ports/dsi/test/ds_play_flow_check.py",
              "ports/dsi/test/ds_modal_input_check.py"]
    manifest = {"method": "release ROM, actual controller/stylus input, no POKE or game test hooks",
                "save_scope": "8 KiB EEPROM; physical cartridges and 64 KiB flash are outside this replay",
                "commit": git("rev-parse", "HEAD"), "source_sha256": {p: digest(ROOT / p) for p in sorted(set(paths))},
                "rom_sha256": digest(build / "bore.nds"), "elf_sha256": digest(build / "bore.elf"),
                "bank_path": str(bank), "bank_sha256": digest(bank), "bank_tracks": count,
                "embedded_music": embedded[0], "runner_sha256": digest(runner),
                "symbols": symbols, "trait_layout": layout, "runs": RUNS}
    write_json(e / "manifest.json", manifest)
    shutil.copyfile(build / "bore.elf", e / "bore.elf")
    for name, run in RUNS.items():
        for suffix, value in (("frames", str(run["frames"])), ("route", ";".join(run["route"])),
                              ("shots", ",".join(map(str, run["shots"]))), ("ram", ",".join(map(str, run["ram"])))):
            (e / f"{name}-{suffix}.txt").write_text(value + "\n")
    (e / "dbgmem.txt").write_text(",".join(f"{symbols[n]['address']:08x}" for n in FIELDS) + "\n")
    print(f"DS play replay prepared: {count} tracks; exact ROM {manifest['rom_sha256']}")


def unrle(data, length):
    out, i = bytearray(), 0
    while i < len(data):
        b = data[i]
        i += 1
        if b:
            out.append(b)
        else:
            if i == len(data) or not data[i]:
                raise ValueError("Invalid save zero run")
            out.extend(bytes(data[i]))
            i += 1
        if len(out) > length:
            raise ValueError("Save raw length overflow")
    if len(out) != length:
        raise ValueError("Save raw length mismatch")
    return bytes(out)


def rle(data):
    out, i = bytearray(), 0
    while i < len(data):
        if data[i]:
            out.append(data[i])
            i += 1
        else:
            end = i + 1
            while end < len(data) and end - i < 255 and not data[end]:
                end += 1
            out.extend((0, end - i))
            i = end
    return bytes(out)


def decode_save(path):
    data, valid = path.read_bytes(), []
    if len(data) != 8192:
        raise ValueError("Native runner save must contain exactly 8192 bytes")
    for offset in (0, 4096):
        magic, seq, crc, clen, rawlen = struct.unpack_from("<5I", data, offset)
        if magic != MAGIC or not 0 < clen <= len(data) - offset - 20 or not 1508 <= rawlen <= 65536:
            continue
        compressed = data[offset + 20:offset + 20 + clen]
        if zlib.crc32(compressed) != crc:
            continue
        try:
            valid.append((seq, offset, unrle(compressed, rawlen)))
        except ValueError:
            pass
    if not valid:
        raise ValueError("No CRC-valid EEPROM journal entry")
    seq, slot, raw = max(valid)
    core = dict(zip(CORE, struct.unpack_from("<9i", raw)))
    core.update(zip(("nlots", "days", "born", "died"), struct.unpack_from("<4i", raw, 76)))
    if not 1 <= core["nsim"] <= 6 or not 0 <= core["ctl"] < core["nsim"] or not 0 <= core["nlots"] <= 48:
        raise ValueError("Invalid saved household bounds")
    lots, off = [], LOT_START
    for _ in range(core["nlots"]):
        begin = off
        bx, by, pcx, pcy, dcx, dcy, flags = struct.unpack_from("<6hH", raw, off)
        off += 14
        count = flags & 0x7ff
        if count > 400 or off + 533 + count * 5 > len(raw):
            raise ValueError("Invalid saved lot bounds")
        ground = raw[off:off + 533]
        off += 533
        objects = [list(raw[off + i * 5:off + i * 5 + 5]) for i in range(count)]
        off += count * 5
        upper = []
        if flags & 0x800:
            nu = raw[off]
            off += 1
            if nu > 3 or off + nu * 533 > len(raw):
                raise ValueError("Invalid saved upper floor bounds")
            upper = [raw[off + u * 533:off + (u + 1) * 533] for u in range(nu)]
            off += nu * 533
        lots.append({"coords": [bx, by], "cursor": [pcx, pcy], "door": [dcx, dcy],
                     "roof": (flags >> 12) & 3, "up": (flags >> 14) & 3, "ground": ground,
                     "objects": objects, "upper": upper, "raw": raw[begin:off]})
    blocks = []
    while off < len(raw):
        if off + 4 > len(raw):
            raise ValueError("Truncated save extension header")
        tag, length = struct.unpack_from("<HH", raw, off)
        if tag == 0x4550:  # PE: version byte, count byte, four 9-byte pairs
            if length != 0x0401 or off + 40 != len(raw):
                raise ValueError("Invalid peer history extension")
            size = 36
            seen = set()
            for a, b, packed in struct.iter_unpack("<IIB", raw[off+4:off+40]):
                if not packed >> 6:
                    if a or b or packed:
                        raise ValueError("Invalid empty peer record")
                elif a >= b or (a,b) in seen:
                    raise ValueError("Invalid or duplicate peer identity")
                else:
                    seen.add((a,b))
        else:
            size = length * 4 if tag == 0x504f else length
        if off + 4 + size > len(raw):
            raise ValueError("Truncated save extension")
        blocks.append({"tag": tag, "length": length, "data": raw[off + 4:off + 4 + size]})
        off += 4 + size
    return {"seq": seq, "slot": slot, "raw": raw, "core": core, "lots": lots, "blocks": blocks}


def block(save, tag):
    matches = [b for b in save["blocks"] if b["tag"] == tag]
    if len(matches) != 1:
        raise ValueError(f"Expected exactly one save extension {tag:04x}")
    return matches[0]["data"]


def write_save(path, raw, sequence):
    compressed = rle(raw)
    if len(compressed) > 4076:
        raise ValueError("Disclosed fixture must fit a normal safe-size journal entry")
    header = struct.pack("<5I", MAGIC, sequence, zlib.crc32(compressed), len(compressed), len(raw))
    path.write_bytes((header + compressed).ljust(8192, b"\xff"))


def item_footprints():
    text = (ROOT / "ports/dsi/source/ds_items.h").read_text()
    result = []
    for line in text.split("static const Item ITEMS[NITEM] = {", 1)[1].split("};", 1)[0].splitlines():
        if not line.lstrip().startswith('{ "'):
            continue
        fields = next(csv.reader([re.sub(r"C15\([^)]*\)", "0", line.split("}", 1)[0].split("{", 1)[1])], skipinitialspace=True))
        result.append(tuple(int(fields[i]) for i in (4, 6, 7)))
    if len(result) != int(re.search(r"#define NITEM (\d+)", text)[1]):
        raise ValueError("Could not independently decode production object footprints")
    return result, int(re.search(r"#define ID_STAIRS (\d+)", text)[1])


def fixture(build):
    e = build / "play-flow"
    save = decode_save(e / "play.sav")
    original = save["raw"]
    prefix = bytearray(original[:LOT_START])
    struct.pack_into("<3i", prefix, 12, 6, 4, 4)
    names = ("Kai Vale", "Mara Vale", "Baby Vale")
    ages = (17, 35, 1)
    for i in range(3, 6):
        prefix[92 + i * 20:92 + (i + 1) * 20] = names[i - 3].encode().ljust(20, b"\0")
        sim = bytearray(original[212:364])
        struct.pack_into("<i", sim, 25 * 4, ages[i - 3])
        sim[112:118] = bytes((i % 6, i + 2, i % 6, (i + 1) % 6, 0, i % 6))
        prefix[212 + i * 152:212 + (i + 1) * 152] = sim
    current = next(l for l in save["lots"] if l["coords"] == [save["core"]["lot_bx"], save["core"]["lot_by"]])
    footprints, stair_id = item_footprints()
    occupied = set()
    for x, y, c, i, rot in current["objects"]:
        kind, w, h = footprints[c * 4 + i]
        if rot & 1:
            w, h = h, w
        if not rot >> 2 and kind != 1:
            occupied.update((xx, yy) for yy in range(y, y + h) for xx in range(x, x + w))
    ground = current["ground"]
    # Both lower cells are clear and connected; first-floor landing has a real
    # floor, and the well directly over the stair remains empty as production requires.
    candidates = [(x, y) for y in range(3, 10) for x in range(2, 11)
                  if (x, y) not in occupied and (x, y + 1) not in occupied
                  and ground[169 + (y + 1) * 13 + x] in (0, 5)]
    if not candidates:
        raise ValueError("No clear stair approach in the actual saved home")
    sx, sy = min(candidates, key=lambda p: (not bool(ground[p[1] * 13 + p[0]]), p[1], p[0]))
    upper = bytearray(current["upper"][0] if current["upper"] else bytes(533))
    cells = [(x, y) for y in range(sy - 2, sy + 1) for x in range(sx - 1, sx + 2) if (x, y) != (sx, sy)]
    for x, y in cells:
        upper[y * 13 + x] = 2
    upper[sy * 13 + sx] = 0
    current["objects"].append([sx, sy, stair_id // 4, stair_id % 4, 0])
    current["upper"] = [bytes(upper)] + current["upper"][1:]
    current["up"] = max(1, current["up"])
    available = [(x, y) for y in range(1, 12) for x in range(1, 12)
                 if (x, y) not in occupied and (x, y) != (sx, sy)]
    for i in range(6):
        x, y = (sx, sy - 1) if i == 4 else available[i]
        struct.pack_into("<6i", prefix, 212 + i * 152, x * 16, y * 16, x * 16, y * 16, x * 16, y * 16)
        struct.pack_into("<2i", prefix, 212 + i * 152 + 72, -1, 0)
    changes = {0x4c53: bytes((0, 0, 0, 0, 1, 0))}
    family = bytearray(24)
    family[:6] = bytes(range(1, 7))
    family[16:18] = bytes((4, 5))
    family[21], family[22] = 5, 4
    changes[0x5946] = bytes(family)
    lives = bytearray(block(save, 0x4c46))
    looks = bytearray(block(save, 0x5843))
    traits = bytearray(block(save, 0x5254))
    seeds = bytearray(block(save, 0x5350))
    for i in range(3, 6):
        lives[i * 20:(i + 1) * 20] = lives[:20]
        struct.pack_into("<HH", lives, i * 20 + 16, 100 + i, 7 + i)
        looks[i * 8:(i + 1) * 8] = looks[:8]
        looks[i * 8 + 1] = i & 1
        traits[1 + i * 24:1 + (i + 1) * 24] = traits[1:25]
        traits[1 + i * 24 + 20] &= ~0x88  # explicit assigned traits, no pending automatic reassignment
        struct.pack_into("<I", seeds, i * 4, 0x13579b01 + i * 2)
    changes.update({0x4c46: bytes(lives), 0x5843: bytes(looks), 0x5254: bytes(traits), 0x5350: bytes(seeds)})
    raw = prefix
    for lot in save["lots"]:
        flags = len(lot["objects"]) | lot["roof"] << 12 | lot["up"] << 14 | (0x800 if lot["upper"] else 0)
        raw.extend(struct.pack("<6hH", *lot["coords"], *lot["cursor"], *lot["door"], flags))
        raw.extend(lot["ground"])
        raw.extend(bytes(v for obj in lot["objects"] for v in obj))
        if lot["upper"]:
            raw.append(len(lot["upper"]))
            raw.extend(b"".join(lot["upper"]))
    for b in save["blocks"]:
        payload = changes.get(b["tag"], b["data"])
        raw.extend(struct.pack("<HH", b["tag"], b["length"]))
        raw.extend(payload)
    raw = bytes(raw)
    write_save(e / "fixture-input.sav", raw, save["seq"] + 1)
    if decode_save(e / "fixture-input.sav")["raw"] != raw:
        raise AssertionError("Fixture encoder/independent decoder roundtrip failed")
    (e / "fixture-original-raw.bin").write_bytes(original)
    (e / "fixture-input-raw.bin").write_bytes(raw)
    edits = [{"old_start": a, "old_end": b, "new_start": c, "new_end": d,
              "old_hex": original[a:b].hex(), "new_hex": raw[c:d].hex()}
             for tag, a, b, c, d in difflib.SequenceMatcher(None, original, raw, autojunk=False).get_opcodes() if tag != "equal"]
    manifest = json.loads((e / "manifest.json").read_text())
    write_json(e / "fixture.json", {"purpose": "secondary save initialization, separate from pristine new-life route",
               "origin_save_sha256": digest(e / "play.sav"), "fixture_save_sha256": digest(e / "fixture-input.sav"),
               "rom_sha256": manifest["rom_sha256"], "source_sha256": manifest["source_sha256"],
               "changed_fields": ["nsim=6, ctl=cur_sim=4", "three named additional members; baby age1", "six distinct valid positions",
                                  "stable family IDs/parents/partners", "additional member life/appearance/traits/personality seeds",
                                  "controlled member on actual first-floor landing", "clear ground stair and valid first-floor cells"],
               "stairs": {"cell": [sx, sy], "lower_approach": [sx, sy + 1], "upper_landing": [sx, sy - 1], "rotation": 0},
               "added_floor_cells": cells, "raw_edits": edits})
    print(f"DS play fixture derived from actual save; {len(edits)} recorded raw edits; six members, baby, valid upper landing")


def log_states(path):
    states = {}
    for line in path.read_text(errors="replace").splitlines():
        m = re.fullmatch(r"f(\d+):\s+((?:-?\d+\s*)+)", line)
        if m:
            values = list(map(int, m[2].split()))
            if len(values) == len(FIELDS):
                states[int(m[1])] = dict(zip(FIELDS, values))
    return states


def ram_state(path, manifest):
    data = path.read_bytes() if path.exists() else gzip.decompress(path.with_suffix(path.suffix + ".gz").read_bytes())
    if len(data) != 4 * 1024 * 1024:
        raise ValueError("Expected complete 4 MiB native RAM")
    symbols = manifest["symbols"]
    state = {n: struct.unpack_from("<i", data, symbols[n]["address"] - 0x02000000)[0] for n in FIELDS}
    arrays = {n: data[symbols[n]["address"] - 0x02000000:symbols[n]["address"] - 0x02000000 + symbols[n]["size"]] for n in BUFFERS}
    nsim, ts = state["nsim"], manifest["trait_layout"]
    if not 1 <= nsim <= 6:
        raise ValueError("Native household count outside production bounds")
    members = []
    for i in range(nsim):
        sim = arrays["sims"][i * 152:(i + 1) * 152]
        tr = arrays["dtr"][i * ts["size"]:(i + 1) * ts["size"]]
        members.append({"name": arrays["sname"][i * 20:(i + 1) * 20].split(b"\0", 1)[0].decode(),
                        "position": list(struct.unpack_from("<6i", sim)), "needs": list(struct.unpack_from("<6i", sim, 24)),
                        "age": struct.unpack_from("<i", sim, 100)[0], "appearance": sim[112:].hex(),
                        "life": arrays["life"][i * 20:(i + 1) * 20].hex(),
                        "creator": arrays["csx"][i * 8:(i + 1) * 8].hex(),
                        "traits": list(struct.unpack_from("<10H", tr)), "wish": tr[ts["wish"]],
                        "trait_events": tr[ts["events"]:ts["wishes_done"]].hex(),
                        "wishes_done": tr[ts["wishes_done"]:ts["wishes_done"] + 8].hex(),
                        "personality": struct.unpack_from("<I", arrays["psd"], i * 4)[0],
                        "family": [arrays["fid"][i], *arrays["fpar"][i * 2:i * 2 + 2], arrays["fpt"][i]],
                        "floor": arrays["slv"][i]})
    state["members"] = members
    state["owned"] = [list(struct.unpack_from("<2h", arrays["own"], i * 4)) for i in range(state["nown"])]
    state["lot_buffers"] = {n: hashlib.sha256(arrays[n][:state["nobj"] * 5] if n == "objs" else arrays[n]).hexdigest()
                            for n in ("flr", "hwl", "vwl", "uflr", "uhwl", "uvwl", "objs")}
    return state


def identities(state, needs=True, life=True):
    keys = ["name", "age", "appearance", "creator", "traits", "wish", "personality", "family"]
    if needs:
        keys.append("needs")
    if life:
        keys.append("life")
    return [{k: member[k] for k in keys} for member in state["members"]]


def persisted_members(state):
    members = identities(state)
    for i, member in enumerate(members):
        member.update({k: state["members"][i][k] for k in ("trait_events", "wishes_done")})
    return members


def member_poses(state):
    return [member["position"][:2] + [member["floor"]] for member in state["members"]]


def save_poses(save):
    floors = block(save, 0x4c53)
    return [list(struct.unpack_from("<2i", save["raw"], 212 + i * 152)) + [floors[i]] for i in range(save["core"]["nsim"])]


def save_identity(save, event_count):
    raw, n = save["raw"], save["core"]["nsim"]
    life, looks, traits, seeds, family = (block(save, t) for t in (0x4c46, 0x5843, 0x5254, 0x5350, 0x5946))
    events = 1 + 6 * 24 + event_count + 8 + 10 + 2 + 4 + 16 + 2
    if events >= len(traits) or traits[events] != 2 or len(traits) != events + 1 + 6 * (event_count + 8):
        raise ValueError("Current save lacks the complete per-member trait progress extension")
    events += 1
    members = []
    for i in range(n):
        sim = raw[212 + i * 152:212 + (i + 1) * 152]
        tr = traits[1 + i * 24:1 + (i + 1) * 24]
        members.append({"name": raw[92 + i * 20:92 + (i + 1) * 20].split(b"\0", 1)[0].decode(),
                        "age": struct.unpack_from("<i", sim, 100)[0], "appearance": sim[112:].hex(),
                        "needs": list(struct.unpack_from("<6i", sim, 24)), "life": life[i * 20:(i + 1) * 20].hex(),
                        "creator": looks[i * 8:(i + 1) * 8].hex(), "traits": list(struct.unpack_from("<10H", tr)),
                        "wish": tr[21], "personality": struct.unpack_from("<I", seeds, i * 4)[0],
                        "family": [family[i], family[6 + i * 2], family[7 + i * 2], family[18 + i]],
                        "trait_events": traits[events + i * (event_count + 8):events + i * (event_count + 8) + event_count].hex(),
                        "wishes_done": traits[events + i * (event_count + 8) + event_count:events + (i + 1) * (event_count + 8)].hex()})
    return members


def text_rows(path, y, step, rows, x=12, width=145):
    data = path.read_bytes()[len(b"P6\n256 384\n255\n"):]
    if len(data) != 256 * 384 * 3:
        return False
    for row in range(rows):
        count = 0
        for yy in range(192 + y + step * row, 192 + y + step * row + 21):
            for xx in range(x, x + width):
                p = (yy * 256 + xx) * 3
                count += all(c >= 180 for c in data[p:p + 3])
        if count < 10:
            return False
    return True


def evaluate(states, ram, saves, count):
    checks = []
    def check(label, ok, detail=None):
        checks.append({"check": label, "passed": bool(ok), **({"detail": detail} if detail is not None else {})})
    missing = [(run, f) for run, spec in RUNS.items() for f in spec["shots"] if f not in states.get(run, {})]
    missing_ram = [(run, f) for run, spec in RUNS.items() for f in spec["ram"] if f not in ram.get(run, {})]
    check("all exact-frame telemetry and RAM exist", not missing and not missing_ram, {"telemetry": missing, "ram": missing_ram})
    if missing or missing_ram:
        return checks
    disagreements = [(name, frame) for name, spec in RUNS.items() for frame in spec["ram"]
                     if any(ram[name][frame][field] != states[name][frame][field] for field in FIELDS)]
    check("every native RAM snapshot agrees with exact-frame telemetry", not disagreements, disagreements)
    p, r, f, t = (states[n] for n in ("play", "resume", "family", "travel"))
    pr, rr, fr, tr = (ram[n] for n in ("play", "resume", "family", "travel"))
    check("selected soundtrack is active in every captured native state",
          all(states[name][frame]["mus_n"] == count and states[name][frame]["mus_ok"] == 1
              for name, spec in RUNS.items() for frame in spec["shots"]))
    check("New life opens the creator, lists homes and enters Live after purchase", p[80]["mode"] == 5 and p[145]["mode"] == 4 and p[180]["mode"] == 0 and p[300]["mode"] == 1 and 0 < p[300]["funds"] < p[180]["funds"])
    check("new-life defaults are 144 minutes/day, normal needs and menu pause",
          all(p[300][n] == v for n, v in {"o_day": 4, "o_need": 2, "o_pause": 1, "o_pacing": 1, "speed": 1, "o_spd": 0}.items()))
    elapsed = p[1260]["active_ticks"] - p[300]["active_ticks"]
    clock_ticks = (p[1260]["minutes"] - p[300]["minutes"]) * 360 + p[1260]["minute_ticks"] - p[300]["minute_ticks"]
    check("default game minute takes 360 active ticks", elapsed == clock_ticks and 930 <= elapsed <= 970, {"elapsed_ticks": elapsed, "accounted_clock_ticks": clock_ticks})
    check("Home/People/Household are named modal routes",
          p[1340]["menu_open"] == 1 and p[1340]["menu_tab"] == 0 and p[1400]["menu_tab"] == 1 and p[1460]["popup"] == 7)
    check("switching menu tabs and opening Household keeps simulation paused",
          all(p[q]["active_ticks"] == p[1340]["active_ticks"] and p[q]["minutes"] == p[1340]["minutes"] for q in (1400, 1460)))
    check("Household pad selection controls the second member", p[1580]["ctl"] == p[1580]["cur_sim"] == 1 and p[1580]["popup"] == 0)
    for run in ("play", "family"):
        for before, window, label in RUNS[run]["map_returns"]:
            first = next((frame for frame in window if states[run][frame]["mode"] == 1), None)
            check(f"{run} Map {label} has a first Live transition in its declared window", first is not None, {"window": window, "selected_frame": first})
            if first is None:
                continue
            a, b = ram[run][before], ram[run][first]
            check(f"{run} Map {label} returns before any simulation advance", a["mode"] == 0 and
                  all(a[k] == b[k] for k in ("active_ticks", "minute_ticks", "minutes")), {"before_frame": before, "return_frame": first})
            check(f"{run} Map {label} preserves every member position, floor and persisted progress",
                  persisted_members(a) == persisted_members(b) and member_poses(a) == member_poses(b) and
                  all(a[k] == b[k] for k in ("seed", "funds", "nsim", "ctl", "cur_sim", "lot_bx", "lot_by", "home_bx", "home_by", "owned", "lot_buffers")))
    check("Time settings opens from Game and uses retained defaults", p[2260]["opt_on"] == 1 and p[2260]["o_tab"] == 4 and p[2260]["o_day"] == 4)
    check("Time speed change updates the HUD speed", p[2380]["o_spd"] == 1 and p[2380]["speed"] == 2)
    check("day/needs controls are independent and retain menu pause", all(p[2540][n] == v for n, v in {"o_day": 5, "o_need": 0, "o_spd": 0, "speed": 1, "o_pause": 1}.items()))
    check("Settings always pauses the active clock", p[2260]["active_ticks"] == p[2380]["active_ticks"] == p[2540]["active_ticks"])
    elapsed = p[3840]["active_ticks"] - p[2640]["active_ticks"]
    clock_ticks = (p[3840]["minutes"] - p[2640]["minutes"]) * 480 + p[3840]["minute_ticks"] - p[2640]["minute_ticks"]
    check("192-minute day has 480 active ticks per game minute", elapsed == clock_ticks and 1170 <= elapsed <= 1210)
    check("Needs Off leaves all six need values unchanged while live time advances",
          elapsed > 1100 and [m["needs"] for m in pr[2640]["members"]] == [m["needs"] for m in pr[3840]["members"]])
    check("Game Help opens and Save and title returns to title", p[4000]["popup"] == 8 and p[4300]["mode"] == 5 and p[4300]["sav_have"] >= 0)
    check("New life with a save asks first and B keeps the title", r[150]["title_new_kind"] == 1 and r[150]["mode"] == 5 and r[200]["title_new_kind"] == 0 and r[200]["mode"] == 5)
    check("Continue resumes saved lot/control directly in Live", r[280]["mode"] == 1 and all(r[280][k] == saves["play"]["core"][k] for k in ("seed", "funds", "nsim", "ctl", "cur_sim", "cur_set", "lot_bx", "lot_by")))
    event_count = len(rr[280]["members"][0]["trait_events"]) // 2
    check("cold Continue retains every saved member value and exact position/floor",
          persisted_members(rr[280]) == save_identity(saves["play"], event_count) and member_poses(rr[280]) == save_poses(saves["play"]))
    check("cold Continue retains custom pacing preferences", all(r[500][k] == p[2540][k] for k in ("o_day", "o_need", "o_pause", "o_pacing", "o_spd", "speed")))
    for name, state, saved in (("pristine", r[280], saves["play"]), ("six-member", t[180], saves["family"])):
        version, remainder, ticks = struct.unpack("<HHI", block(saved, 0x4350))
        delta = state["active_ticks"] - ticks
        progress = (state["minutes"] - saved["core"]["minutes"]) * 480 + state["minute_ticks"] - remainder
        check(f"{name} cold load pauses before any simulation advance and restores both timing phases",
              version == 2 and ticks > 1000 and state["menu_open"] == 1 and delta == progress == 0 and
              state["minutes"] == saved["core"]["minutes"] and state["minute_ticks"] == remainder,
              {"saved_ticks": ticks, "saved_remainder": remainder, "resumed_delta": delta, "accounted_delta": progress})
    check("settings inspection after cold load remains paused", r[500]["active_ticks"] == r[580]["active_ticks"] and identities(rr[500]) == identities(rr[580]))
    check("six-member fixture loads with nonzero control upstairs", f[200]["mode"] == 1 and f[200]["nsim"] == 6 and f[200]["ctl"] == 4 and fr[200]["members"][4]["floor"] == 1)
    check("Household reaches all six rows", f[360]["popup"] == 7 and len(fr[360]["members"]) == 6)
    check("baby selection inspects without taking control", f[480]["ctl"] == 4 and f[480]["cur_sim"] == 5 and fr[480]["members"][5]["age"] == 1 and f[480]["popup"] == 0)
    check("pad returns control/inspection to the upstairs adult", f[720]["ctl"] == f[720]["cur_sim"] == 4 and fr[720]["members"][4]["floor"] == 1)
    check("six-member save/title succeeds", f[1520]["mode"] == 5 and saves["family"]["core"]["nsim"] == 6 and saves["family"]["core"]["ctl"] == 4)
    check("cold Continue restores all six exact positions/floors and all persisted household values",
          t[180]["mode"] == 1 and tr[180]["members"][4]["floor"] == 1 and
          persisted_members(tr[180]) == save_identity(saves["family"], event_count) and member_poses(tr[180]) == save_poses(saves["family"]))
    check("Map travel reaches another actual lot", t[340]["mode"] == 0 and t[500]["mode"] == 1 and
          (t[500]["lot_bx"], t[500]["lot_by"]) != (t[180]["lot_bx"], t[180]["lot_by"]))
    check("travel keeps six members, identities, needs, traits and control", identities(tr[180], life=False) == identities(tr[500], life=False) and
          all(t[180][k] == t[500][k] for k in ("seed", "funds", "nsim", "ctl", "cur_sim", "home_bx", "home_by")) and tr[180]["owned"] == tr[500]["owned"])
    check("travel returns home and restores the stored floor/furniture structure", t[820]["mode"] == 1 and
          all(t[820][k] == t[180][k] for k in ("lot_bx", "lot_by", "seed", "funds", "nsim", "ctl")) and tr[820]["lot_buffers"] == tr[180]["lot_buffers"])
    check("Household still displays all members after return", t[1000]["popup"] == 7 and identities(tr[820]) == identities(tr[1000]))
    check("travel result writes a valid save and returns to title", t[1280]["mode"] == 5 and saves["travel"]["core"]["nsim"] == 6 and saves["travel"]["core"]["ctl"] == 4)
    return checks


def verify(build):
    e = build / "play-flow"
    manifest = json.loads((e / "manifest.json").read_text())
    states, ram, saves, captures, errors = {}, {}, {}, [], []
    for name, spec in RUNS.items():
        states[name] = log_states(e / f"{name}.log")
        ram[name] = {}
        for frame in spec["ram"]:
            try:
                state = ram_state(e / f"{name}-ram_{frame}.bin", manifest)
                if {n: state[n] for n in FIELDS} != states[name].get(frame):
                    raise ValueError("RAM disagrees with exact-frame telemetry")
                ram[name][frame] = state
            except (OSError, ValueError, struct.error) as exc:
                errors.append({"check": f"{name} RAM {frame}", "passed": False, "detail": str(exc)})
        for frame in spec["shots"]:
            try:
                captures.append(png_from_ppm(e / f"{name}_{frame}.ppm"))
            except (OSError, ValueError) as exc:
                errors.append({"check": f"{name} screenshot {frame}", "passed": False, "detail": str(exc)})
        saves[name] = decode_save(e / f"{name}.sav")
    checks = evaluate(states, ram, saves, manifest["bank_tracks"]) + errors
    unchanged = digest(build / "bore.nds") == manifest["rom_sha256"] and digest(build / "bore.elf") == manifest["elf_sha256"]
    unchanged = unchanged and digest(e / "bore.elf") == manifest["elf_sha256"]
    unchanged = unchanged and all(digest(ROOT / p) == sha for p, sha in manifest["source_sha256"].items())
    unchanged = unchanged and digest(Path(manifest["bank_path"])) == manifest["bank_sha256"]
    checks.append({"check": "ROM, ELF, source and selected bank match the pinned replay inputs", "passed": unchanged})
    checks.append({"check": "canceling New life and inspecting Continue never rewrites the save", "passed": (e / "resume.sav").read_bytes() == (e / "play.sav").read_bytes()})
    for filename, y, step, rows, x, width in (("play_80.ppm", 28, 25, 3, 12, 145),
                                            ("play_1340.ppm", 38, 24, 4, 12, 145),
                                            ("family_360.ppm", 20, 24, 6, 38, 175),
                                            ("travel_1000.ppm", 20, 24, 6, 38, 175)):
        checks.append({"check": f"all named rows render text in {filename}", "passed": text_rows(e / filename, y, step, rows, x, width)})
    fixture_info = json.loads((e / "fixture.json").read_text())
    checks.append({"check": "fixture origin and exact initialized save are preserved", "passed":
                   fixture_info["origin_save_sha256"] == digest(e / "play.sav") and
                   fixture_info["fixture_save_sha256"] == digest(e / "fixture-input.sav") and
                   fixture_info["rom_sha256"] == manifest["rom_sha256"]})
    write_json(e / "states.json", {"telemetry": states, "ram": ram})
    if all(c["passed"] for c in checks):
        mutations = [("play", 1260, "minute_ticks", states["play"][1260]["minute_ticks"] + 1), ("play", 1780, "seed", 1),
                     ("play", 1580, "ctl", 0), ("play", 2540, "o_need", 2),
                     ("resume", 150, "title_new_kind", 0), ("resume", 280, "active_ticks", 0),
                     ("family", 480, "ctl", 5), ("travel", 500, "nsim", 3)]
        for run, frame, field, value in mutations:
            broken = copy.deepcopy(states)
            broken[run][frame][field] = value
            checks.append({"check": f"verifier rejects corrupted {run} {frame} {field}", "passed":
                           not all(c["passed"] for c in evaluate(broken, ram, saves, manifest["bank_tracks"]))})
        broken_ram = copy.deepcopy(ram)
        broken_ram["travel"][180]["members"][4]["floor"] = 0
        checks.append({"check": "verifier rejects lost upstairs state", "passed":
                       not all(c["passed"] for c in evaluate(states, broken_ram, saves, manifest["bank_tracks"]))})
        for field, value in (("position", [0, 0, 0, 0, 0, 0]), ("trait_events", "ff" * (len(ram["resume"][280]["members"][0]["trait_events"]) // 2)), ("wishes_done", "ff" * 8)):
            broken_ram = copy.deepcopy(ram)
            broken_ram["resume"][280]["members"][0][field] = value
            checks.append({"check": f"verifier rejects lost cold-load {field}", "passed":
                           not all(c["passed"] for c in evaluate(states, broken_ram, saves, manifest["bank_tracks"]))})
    passed = all(c["passed"] for c in checks)
    write_json(e / "results.json", {"passed": passed, "method": manifest["method"], "commit": manifest["commit"],
               "rom_sha256": manifest["rom_sha256"], "elf_sha256": manifest["elf_sha256"],
               "bank_tracks": manifest["bank_tracks"], "bank_sha256": manifest["bank_sha256"],
               "save_scope": manifest["save_scope"], "checks": checks, "screenshots": captures,
               "save_sha256": {n: digest(e / f"{n}.sav") for n in RUNS}})
    for c in checks:
        if not c["passed"]:
            print("FAIL:", c["check"], c.get("detail", ""))
    print(f"DS PLAY FLOW NATIVE {'PASS' if passed else 'FAIL'}: {len(checks)} checks; {manifest['bank_tracks']} tracks; evidence {e}")
    if passed:
        compressed = []
        for path in sorted(e.glob("*-ram_*.bin")):
            data = path.read_bytes()
            dest = path.with_suffix(path.suffix + ".gz")
            dest.write_bytes(gzip.compress(data, compresslevel=6, mtime=0))
            if gzip.decompress(dest.read_bytes()) != data:
                raise ValueError("RAM archival compression changed evidence")
            compressed.append({"file": dest.name, "raw_sha256": hashlib.sha256(data).hexdigest(), "compressed_sha256": digest(dest)})
            path.unlink()
        if compressed:
            write_json(e / "ram-archive.json", compressed)
    return 0 if passed else 1


def self_test():
    for data in (b"\0", bytes(600), bytes(range(256)) * 3, b"abc\0\0def" * 200):
        assert unrle(rle(data), len(data)) == data
    for bad, size in ((b"\0", 1), (b"\0\0", 0), (b"\0\x05", 4), (b"abc", 4)):
        try:
            unrle(bad, size)
        except ValueError:
            pass
        else:
            raise AssertionError("Malformed save run accepted")
    # A minimal valid household core, with the new trailing PE block.
    prefix = bytearray(LOT_START)
    struct.pack_into("<9i", prefix, 0, 1234, 600, 1000, 1, 0, 0, 0, 0, 0)
    peer = b"PE\x01\x04" + struct.pack("<IIB", 12, 34, 128 | 9) + bytes(27)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / "peer.sav"
        write_save(path, bytes(prefix) + peer, 1)
        assert block(decode_save(path), 0x4550) == peer[4:]
        for bad in (peer[:-1], peer[:2]+b"\x02"+peer[3:], peer+bytes(4),
                    peer[:13]+peer[4:13]+peer[22:], peer[:4]+struct.pack("<IIB",34,12,64)+peer[13:]):
            write_save(path, bytes(prefix) + bad, 2)
            try:
                decode_save(path)
            except ValueError:
                pass
            else:
                raise AssertionError("Malformed peer save extension accepted")
    assert not all(c["passed"] for c in evaluate({}, {}, {}, 126))
    assert len(item_footprints()[0]) >= 200
    print("DS play-flow verifier self-test PASS: codec roundtrips, malformed runs, missing evidence and production catalog (not a native run)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("prepare", "fixture", "verify", "self-test"))
    parser.add_argument("build", type=Path, nargs="?")
    parser.add_argument("bank", type=Path, nargs="?")
    parser.add_argument("runner", type=Path, nargs="?")
    args = parser.parse_args()
    if args.action == "self-test":
        self_test()
        return 0
    if args.build is None:
        parser.error("build directory is required")
    build = args.build.resolve()
    if args.action == "prepare":
        if args.bank is None or args.runner is None:
            parser.error("prepare needs bank and runner")
        prepare(build, args.bank.resolve(), args.runner.resolve())
    elif args.action == "fixture":
        fixture(build)
    else:
        return verify(build)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, struct.error, subprocess.CalledProcessError) as exc:
        print(f"DS play-flow evidence error: {exc}", file=sys.stderr)
        raise SystemExit(2)
