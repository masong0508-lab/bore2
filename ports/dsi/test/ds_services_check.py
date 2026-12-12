#!/usr/bin/env python3
"""Release-ROM physical service acceptance, with disclosed EEPROM fixtures.

Bootstrap is an ordinary New life / enter home / Save sequence. Fixtures edit
that save, never RAM. Every subsequent action uses the real title, object list,
controller or stylus. Water/air locations come from the actual world generator.
"""
import argparse
import contextlib
import copy
import difflib
import gzip
import hashlib
import io
import json
import math
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from ds_modal_input_check import digest, git, png_from_ppm, write_json
from ds_play_flow_check import LOT_START, block, decode_save, key, tap, write_save

ROOT = Path(__file__).resolve().parents[3]
INTS = ("mode", "zone", "funds", "nsim", "ctl", "cur_sim", "lot_bx", "lot_by", "nobj",
        "minutes", "st_days", "travel_ui", "craft_ui", "farm_ui", "farm_tab", "travel_sel",
        "craft_sel", "fl_sel", "popup", "popup_n", "popup_i", "action_sel", "contact_sel",
        "menu_open", "menu_tab", "mg_ui", "hs_site", "hsel", "hs_heat", "isl_wood", "isl_stone",
        "isl_leaves", "isl_food", "isl_spear", "o_need", "o_pause", "camx", "camz", "cam_y",
        "cam_deff", "live_yaw", "live_pitch", "msg_t", "mus_n", "mus_ok")
SHORTS = ("fm_egg", "fm_milk", "fm_built", "fm_last")
BYTES = ("fm_cdone",)
ARRAYS = ("sims", "sname", "slv", "crt", "life", "objs", "nb", "fm_stock", "fsk", "popup_code")
LOG_FIELDS = ("mode", "zone", "funds", "nsim", "ctl", "popup", "travel_ui", "craft_ui",
              "farm_ui", "farm_tab", "contact_sel", "mg_ui", "hs_site", "hsel")
CASES = ("travel-poor", "travel-paid", "craft", "farm", "contacts", "water", "air", "resume")
BOOT_ROUTE = [key(100, 1), key(120, 1), key(140, 8), key(160, 1), key(200, 1), key(400, 8), tap(440, 218, 26), tap(480, 128, 50)]
BOOT_SHOTS = [350, 560]
RESUME_ROUTE, RESUME_SHOTS = [key(100, 1), key(105, 8)], [350]


def symbols(elf, evidence=None):
    text = subprocess.check_output([os.environ.get("LLVM_NM", "llvm-nm"), "--defined-only",
                                    "--print-size", str(elf)], text=True)
    if evidence:
        (evidence / "symbols.txt").write_text(text)
    out = {}
    for line in text.splitlines():
        p = line.split()
        if len(p) == 4 and re.fullmatch(r"[0-9a-fA-F]+", p[0]):
            out[p[3]] = {"address": int(p[0], 16), "size": int(p[1], 16)}
    required = (*INTS, *SHORTS, *BYTES, *ARRAYS, "msg")
    for n in required:
        if n not in out or not 0x02000000 <= out[n]["address"] < 0x02400000:
            raise ValueError(f"Missing native production symbol {n}")
    for n, size in {"sims": 912, "sname": 120, "slv": 6, "crt": 384,
                    "life": 120, "nb": 72, "fm_stock": 8, "fsk": 12}.items():
        if out[n]["size"] != size:
            raise ValueError(f"Update independent {n} decoder for changed native layout")
    return {n: out[n] for n in required}


def source_paths():
    paths = git("ls-files", "ports/dsi/source", "src", "tools/dsbuild", "tools/dsemu/run.cpp",
                "tools/neighborhood_music.py", "tools/preserve_soundtrack.py").splitlines()
    paths += ["ports/dsi/test/" + p for p in ("ds_services_smoke.sh", "ds_services_check.py",
              "ds_services_test.py", "ds_play_flow_check.py", "ds_modal_input_check.py")]
    return sorted(set(paths))


def prepare(build, bank, runner):
    e = build / "services"
    e.mkdir(exist_ok=True)
    for pattern in ("*.bin", "*.bin.gz", "*.ppm", "*.png", "*.sav", "*.json"):
        for old in e.glob(pattern):
            old.unlink()
    music, rom = bank.read_bytes(), (build / "bore.nds").read_bytes()
    magic, count, stride, start = struct.unpack_from("<4sIII", music)
    if (magic, stride, start) != (b"BDM2", 96, 16) or count not in (127, 128):
        raise ValueError("Pass the actual 127/128-track BDM2 bank with --bank")
    embedded = []
    for m in re.finditer(rb"BMDA(.{8})BDM\.", rom, re.S):
        offset, size = struct.unpack("<II", m[1])
        if offset and offset + size <= len(rom) and rom[offset:offset + size] == music:
            embedded.append({"offset": offset, "bytes": size})
    if len(embedded) != 1:
        raise ValueError("ROM must embed exactly the selected complete bank")
    if not all(token in runner.read_bytes() for token in (b"RAMDUMP", b"DBGMEMSHOTS")):
        raise ValueError("Build tools/dsemu/run.cpp with RAMDUMP/DBGMEMSHOTS support")
    m = {"method": "release ROM; ordinary 8 KiB EEPROM fixtures and visible input; no POKE or game hooks",
         "scope": "emulator input/state/screens; physical cartridges and larger save flash are outside this gate",
         "commit": git("rev-parse", "HEAD"),
         "tracked_worktree_status": git("status", "--porcelain", "--untracked-files=no"),
         "source_sha256": {p: digest(ROOT / p) for p in source_paths()},
         "rom_sha256": digest(build / "bore.nds"), "elf_sha256": digest(build / "bore.elf"),
         "bank_path": str(bank), "bank_sha256": digest(bank), "bank_tracks": count,
         "embedded_music": embedded[0], "runner_path": str(runner), "runner_sha256": digest(runner),
         "symbols": symbols(build / "bore.elf", e), "cases": list(CASES), "runs": {}}
    shutil.copyfile(build / "bore.elf", e / "bore.elf")
    write_json(e / "manifest.json", m)
    return e, m


def ram(path, m):
    data = path.read_bytes() if path.exists() else gzip.decompress(path.with_suffix(".bin.gz").read_bytes())
    if len(data) != 4 * 1024 * 1024:
        raise ValueError(f"Missing complete 4 MiB RAM evidence: {path.name}")
    sym = m["symbols"]
    def number(n, fmt):
        return struct.unpack_from(fmt, data, sym[n]["address"] - 0x02000000)[0]
    def blob(n):
        off = sym[n]["address"] - 0x02000000
        return data[off:off + sym[n]["size"]]
    state = {n: number(n, "<i") for n in INTS}
    state.update((n, number(n, "<H")) for n in SHORTS)
    state.update((n, number(n, "<B")) for n in BYTES)
    if not 1 <= state["nsim"] <= 6 or not 0 <= state["ctl"] < state["nsim"]:
        raise ValueError("Invalid live household in native snapshot")
    sims, names = blob("sims"), blob("sname")
    state["members"] = [{"name": names[i * 20:(i + 1) * 20].split(b"\0", 1)[0].decode(),
                         "position": list(struct.unpack_from("<6i", sims, i * 152)),
                         "needs": list(struct.unpack_from("<6i", sims, i * 152 + 24)),
                         "action": list(struct.unpack_from("<5i", sims, i * 152 + 72)),
                         "age": struct.unpack_from("<i", sims, i * 152 + 100)[0]}
                        for i in range(state["nsim"])]
    state["stock"] = list(struct.unpack("<4H", blob("fm_stock"))) + [state["fm_egg"], state["fm_milk"]]
    state["farming_skill"] = list(struct.unpack("<6H", blob("fsk")))
    state["contacts"] = [list(struct.unpack_from("<HBBB", blob("crt"), i * 6)) for i in range(64)]
    state["objects"] = [list(blob("objs")[i * 5:(i + 1) * 5]) for i in range(state["nobj"])]
    state["popup_codes"] = list(struct.unpack("<8i", blob("popup_code")))[:state["popup_n"]]
    state["site_block"] = list(struct.unpack_from("<4BI", blob("nb"), 32))
    ptr = number("msg", "<I") - 0x02000000
    state["message"] = data[ptr:ptr + 160].split(b"\0", 1)[0].decode(errors="replace") if 0 <= ptr < len(data) else ""
    return state


def run_spec(route, shots, fixture=None):
    return {"frames": max(shots) + 30, "input_route": route,
            "screenshots": shots, "ram_frames": shots,
            "input_save": fixture.name if fixture else None,
            "input_save_sha256": digest(fixture) if fixture else None}


def replay(build, e, m, runner, name, route, shots, fixture=None):
    save = e / f"{name}.sav"
    if fixture:
        shutil.copyfile(fixture, save)
    elif save.exists():
        save.unlink()
    run = run_spec(route, shots, fixture)
    m["runs"][name] = run
    write_json(e / "manifest.json", m)
    env = dict(os.environ)
    for k in ("POKE", "DBGPC", "RTCNOW"):
        env.pop(k, None)
    env.update(BORE_SAV=str(save), RAMDUMP=",".join(map(str, shots)), RAMPFX=str(e / f"{name}-ram"),
               DBGMEMSHOTS="1", DBGMEM=",".join(f"{m['symbols'][n]['address']:x}" for n in LOG_FIELDS))
    print(f"DS services: {name}, {run['frames']} frames", flush=True)
    with (e / f"{name}.log").open("w") as log:
        subprocess.run([str(runner), str(build / "bore.nds"), str(run["frames"]), str(e / f"{name}.ppm"),
                        ";".join(route), ",".join(map(str, shots))], env=env, stdout=log, stderr=subprocess.STDOUT,
                       check=True, timeout=180)
    states = {f: ram(e / f"{name}-ram_{f}.bin", m) for f in shots}
    write_json(e / f"{name}-states.json", states)
    return states


def world_sites(e, seed):
    # Derive actual legal destinations with the production generator. No lot
    # override, synthetic site classification or emulated memory write is used.
    source = r'''#include "bigmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#undef sprintf
#undef snprintf
int bsprintf(char *o,const char *f,...){va_list a;va_start(a,f);int n=vsprintf(o,f,a);va_end(a);return n;}
int bsnprintf(char *o,unsigned z,const char *f,...){va_list a;va_start(a,f);int n=vsnprintf(o,z,f,a);va_end(a);return n;}
void boot(const char*s){(void)s;} void loading(const char*s,int n){(void)s;(void)n;}
int ram8,dbg_miss[4];void*xalloc(size_t n){return calloc(1,n);}void world_gh_reset(void){}
int main(int argc,char**argv){if(argc!=2)return 2;bm_ovr_clear();bm_dials_default();bm_gen=BM_GEN_CURRENT;bm_new((u32)strtoul(argv[1],0,10));
int water=0,air=0;for(int y=0;y<BM_N&&!(water&&air);y++)for(int x=0;x<BM_N&&!(water&&air);x++){BInfo b;bm_block(x,y,&b);
if(!water&&b.lot==LOT_PARK&&b.terrain==BT_BEACH&&!(b.road&BR_MEGA)){printf("water %d %d %d %d %d\n",x,y,b.lot,b.terrain,b.set);water=1;}
if(!air&&b.lot==LOT_SPACE){printf("air %d %d %d %d %d\n",x,y,b.lot,b.terrain,b.set);air=1;}}
return !(water&&air);}
'''
    c, exe = e / "site-locations.c", e / "site-locations"
    c.write_text(source)
    subprocess.run([os.environ.get("CC", "cc"), "-O2", "-std=gnu11", "-I" + str(ROOT / "ports/host/shim"),
                    "-I" + str(ROOT / "src"), str(c), str(ROOT / "src/bigmap.c"), "-o", str(exe)], check=True)
    result = {}
    logs = []
    # Some generated worlds contain no coastal town. Try a small, explicit set
    # of additional real seeds, retaining the bootstrap seed wherever possible.
    for candidate in dict.fromkeys((seed, *range(1, 17))):
        proc = subprocess.run([str(exe), str(candidate)], capture_output=True, text=True)
        if proc.returncode not in (0, 1):
            raise ValueError("Production world-location helper failed")
        logs.append(f"seed {candidate}\n{proc.stdout}")
        for line in proc.stdout.splitlines():
            name, x, y, lot, terrain, town = line.split()
            if name not in result:
                result[name] = dict(zip(("x", "y", "lot", "terrain", "town"), map(int, (x, y, lot, terrain, town))))
                result[name]["seed"] = candidate
        if set(result) == {"water", "air"}: break
    (e / "site-locations.log").write_text("\n".join(logs))
    if set(result) != {"water", "air"}:
        raise ValueError("Generator did not provide both real physical service locations")
    return result


def fixture(e, m, name, sites):
    original = decode_save(e / "bootstrap.sav")
    prefix = bytearray(original["raw"][:LOT_START])
    core = original["core"]
    coords = [core["lot_bx"], core["lot_by"]]
    money, day, zone, item = 2000, 0, 0, 204
    if name == "travel-poor": money = 34
    if name == "travel-paid": money = 35
    if name == "craft": zone, item, coords = 2, 77, [2017, 2001]
    if name == "farm": item, day = 164, 3
    if name in sites:
        item, coords = 201, [sites[name]["x"], sites[name]["y"]]
        struct.pack_into("<I", prefix, 0, sites[name]["seed"])
    struct.pack_into("<i", prefix, 4, 600)
    struct.pack_into("<i", prefix, 8, money)
    struct.pack_into("<2i", prefix, 16, 0, 0)
    struct.pack_into("<2i", prefix, 28, *coords)
    struct.pack_into("<2i", prefix, 76, 1, day)
    prefix[36 + 28] = 0  # Autosave off: explicit save is tested independently.
    for i in range(core["nsim"]):
        x, y = ((6, 8), (1, 1), (11, 1), (1, 11), (11, 11), (3, 8))[i]
        off = 212 + i * 152
        struct.pack_into("<6i", prefix, off, x * 16, y * 16, x * 16, y * 16, x * 16, y * 16)
        struct.pack_into("<6i", prefix, off + 24, 90, 90, 90, 40, 90, 90)
        struct.pack_into("<2i", prefix, off + 72, -1, 0)
        struct.pack_into("<i", prefix, off + 100, 30 if i == 0 else 25)
    prefix[1124:1508] = bytes(384)
    if name == "contacts":
        struct.pack_into("<HBBB", prefix, 1124, 64, 2, 0, 0)
        struct.pack_into("<HBBB", prefix, 1130, 1, 4, 0, 0)  # school until 14:00
        struct.pack_into("<HBBB", prefix, 1136, 2, 4, 0, 0)  # free adult
    options = bytearray(block(original, 0x584f))
    options[0], options[2], options[16], options[17] = 0, 2, 1, 1  # needs off, long messages, current pacing, pause
    lives = bytearray(block(original, 0x4c46))
    struct.pack_into("<H", lives, 18, 1)  # first paycheck unlocks island; existing job/level retained
    farm = bytearray(60)
    farm[26] = day
    if name == "farm":
        struct.pack_into("<10H", farm, 28, 20, 20, 20, 20, 20, 20, 0, 0, 2, 1)
    changes = {0x584f: bytes(options), 0x4c46: bytes(lives), 0x4c53: bytes(6),
               0x4e5a: struct.pack("<8h", zone, 20, 10, 20, 0, 0, 0, 0), 0x4d46: bytes(farm)}
    # A clear, ordinary ground-floor lot and one correctly identified service
    # object. Ownership/home blocks are preserved; the destination is not owned.
    obj = [6, 6, item // 4, item % 4, 0]
    raw = prefix + struct.pack("<6hH", *coords, 6, 6, 6, 12, 1) + bytes(533) + bytes(obj)
    for b in original["blocks"]:
        payload = changes.get(b["tag"], b["data"])
        raw += struct.pack("<HH", b["tag"], b["length"]) + payload
    path = e / f"{name}-input.sav"
    write_save(path, bytes(raw), original["seq"] + 1)
    if decode_save(path)["raw"] != raw:
        raise ValueError("Fixture failed independent journal decode")
    edits = [{"old_start": a, "old_end": b, "new_start": c, "new_end": d,
              "old_hex": original["raw"][a:b].hex(), "new_hex": raw[c:d].hex()}
             for tag, a, b, c, d in difflib.SequenceMatcher(None, original["raw"], raw, autojunk=False).get_opcodes()
             if tag != "equal"]
    write_json(e / f"{name}-fixture.json", {"origin": "bootstrap.sav", "origin_sha256": digest(e / "bootstrap.sav"),
               "fixture_sha256": digest(path), "rom_sha256": m["rom_sha256"], "source_sha256": m["source_sha256"],
               "seed": sites[name]["seed"] if name in sites else core["seed"], "household_count": core["nsim"], "controlled": 0,
               "minutes": 600, "funds": money, "day": day, "zone": zone, "lot": coords, "service_object": obj,
               "positions": [[6, 8], [1, 1], [11, 1]][:core["nsim"]], "needs": [90, 90, 90, 40, 90, 90],
               "caller_age": 30, "paychecks": 1, "island_materials": [20, 10, 20],
               "farm_save_hex": farm.hex(), "contacts": [[64, 2, 0, 0], [1, 4, 0, 0], [2, 4, 0, 0]] if name == "contacts" else [],
               "changed_options": {"Autosave": 0, "Needs speed": 0, "Message time": 2,
                                   "Pacing version": 1, "Pause in menus": 1},
               "geometry": "one clear ground floor; no walls; object at6,6; normal saved object identifier",
               "generated_site": sites.get(name), "raw_edits": edits})
    return path


def object_tap(state):
    # Project the real object's foot using the observed production camera.
    # This produces a normal stylus hit, not a UI or game-memory shortcut.
    yaw, pitch = state["live_yaw"] * 2 * math.pi / 32768, state["live_pitch"] * 2 * math.pi / 32768
    x, z, y = -state["camx"], -state["camz"], 40 - state["cam_y"]
    xa, za = x * math.cos(yaw) + z * math.sin(yaw), -x * math.sin(yaw) + z * math.cos(yaw)
    yb, zb = y * math.cos(pitch) - za * math.sin(pitch), y * math.sin(pitch) + za * math.cos(pitch) - state["cam_deff"]
    sx = round(128 + xa / -zb / (.3640 * 1.3333) * 128)
    sy = round(96 - yb / -zb / .3640 * 96)
    if not (8 <= sx < 248 and 35 <= sy < 160):
        raise ValueError(f"Service object is outside the playable viewport: {sx},{sy}")
    return sx, sy


def routes(name, xy):
    route = [key(100, 1), tap(400, *xy)]
    if name.startswith("travel"):
        route += [key(480, 1), key(660, 128), key(700, 128), key(740, 1)]
        if name == "travel-poor":
            return route + [key(820, 2)], [350, 440, 620, 780, 860]
        return route + [key(900, 8), tap(940, 218, 26), tap(980, 128, 50)], [350, 440, 620, 820, 1040]
    if name == "craft":
        return route + [key(480, 1), key(660, 128), key(700, 128), key(740, 128), key(780, 1),
                        key(860, 1), key(940, 16), tap(1020, 128, 50), tap(1100, 128, 98), key(1180, 8)], \
               [350, 440, 620, 820, 900, 980, 1060, 1140, 1220]
    if name == "farm":
        return route + [key(f, 128) for f in (480, 520, 560, 600)] + [key(640, 1), key(740, 1), key(820, 1),
            key(900, 16), key(980, 128), key(1020, 1), key(1100, 256), key(1180, 1), key(1260, 16),
            key(1300, 1), key(1380, 256), key(1460, 1), key(1540, 1), key(1620, 2)], \
            [350, 440, 700, 780, 860, 940, 1060, 1140, 1220, 1340, 1420, 1500, 1580, 1660]
    if name == "contacts":
        return [key(100, 1), key(400, 8), tap(440, 158, 26), tap(480, 128, 74), key(560, 1),
                key(640, 128), key(680, 1), key(760, 128), key(800, 1), key(880, 8),
                tap(920, 158, 26), tap(960, 128, 74), key(1040, 128), key(1080, 128),
                key(1120, 1), key(1200, 2)], [350, 520, 600, 720, 840, 1000, 1160, 1240]
    return route + [key(480, 128), key(520, 128), key(560, 1), key(760, 128), key(840, 128),
                    key(920, 128), key(1000, 2)], [350, 440, 720, 800, 880, 960, 1040]


def evidence_recipes(e, m):
    expected = {"bootstrap": run_spec(BOOT_ROUTE, BOOT_SHOTS),
                "resume": run_spec(RESUME_ROUTE, RESUME_SHOTS, e / "travel-paid.sav")}
    for name in CASES[:-1]:
        fixture_path = e / f"{name}-input.sav"
        xy = (128, 96)
        if name != "contacts":
            probe = name + "-probe"
            xy = object_tap(ram(e / f"{probe}-ram_350.bin", m))
            expected[probe] = run_spec([key(100, 1)], [350], fixture_path)
            expected[probe]["derived_object_touch"] = list(xy)
        route, shots = routes(name, xy)
        expected[name] = run_spec(route, shots, fixture_path)
    return expected


def fixture_proof(e, m, name):
    proof = json.loads((e / f"{name}-fixture.json").read_text())
    path = e / f"{name}-input.sav"
    original, saved = decode_save(e / "bootstrap.sav"), decode_save(path)
    if proof["origin_sha256"] != digest(e / "bootstrap.sav") or proof["fixture_sha256"] != digest(path):
        raise ValueError(f"{name}: fixture save identity mismatch")
    if proof["rom_sha256"] != m["rom_sha256"] or proof["source_sha256"] != m["source_sha256"]:
        raise ValueError(f"{name}: fixture source identity mismatch")
    result, prior = bytearray(), 0
    for edit in proof["raw_edits"]:
        start, end = edit["old_start"], edit["old_end"]
        if not prior <= start <= end <= len(original["raw"]) or original["raw"][start:end].hex() != edit["old_hex"]:
            raise ValueError(f"{name}: invalid declared fixture edit")
        result += original["raw"][prior:start]
        replacement = bytes.fromhex(edit["new_hex"])
        if edit["new_start"] != len(result) or edit["new_end"] != len(result) + len(replacement):
            raise ValueError(f"{name}: fixture edit offsets disagree")
        result += replacement
        prior = end
    result += original["raw"][prior:]
    if result != saved["raw"]:
        raise ValueError(f"{name}: raw edits do not reconstruct the actual EEPROM fixture")
    core = saved["core"]
    if any(core[k] != proof[v] for k, v in (("seed", "seed"), ("nsim", "household_count"),
            ("ctl", "controlled"), ("minutes", "minutes"), ("funds", "funds"), ("days", "day"))):
        raise ValueError(f"{name}: concrete fixture fields disagree with save")
    if saved["lots"][0]["coords"] != proof["lot"] or saved["lots"][0]["objects"] != [proof["service_object"]]:
        raise ValueError(f"{name}: fixture service geometry mismatch")
    if struct.unpack_from("<h", block(saved, 0x4e5a))[0] != proof["zone"] or block(saved, 0x4d46).hex() != proof["farm_save_hex"]:
        raise ValueError(f"{name}: fixture resource fields disagree")


def named_rows(path, count):
    pixels = path.read_bytes()[len(b"P6\n256 384\n255\n"):]
    if len(pixels) != 256 * 384 * 3:
        return []
    # Both bright active text and the dimmed unavailable labels exceed160 in
    # every channel. Row fills and the focus stripe do not. This detects an
    # overwritten/blank named row without mistaking its colored box for text.
    return [sum(all(c >= 160 for c in pixels[(y * 256 + x) * 3:(y * 256 + x) * 3 + 3])
                for y in range(192 + 40 + row * 24, 192 + 50 + row * 24)
                for x in range(16, 240)) for row in range(count)]


def verify(build, e, m):
    checks, images, all_states = [], [], {}
    def check(label, value, detail=None):
        checks.append({"check": label, "passed": bool(value), **({"detail": detail} if detail else {})})
    if m["source_sha256"] != {p: digest(ROOT / p) for p in source_paths()} or m["commit"] != git("rev-parse", "HEAD"):
        raise ValueError("Exact source/commit identity mismatch")
    if digest(build / "bore.nds") != m["rom_sha256"] or digest(build / "bore.elf") != m["elf_sha256"] or digest(e / "bore.elf") != m["elf_sha256"]:
        raise ValueError("ROM/ELF identity mismatch")
    if digest(Path(m["bank_path"])) != m["bank_sha256"] or digest(Path(m["runner_path"])) != m["runner_sha256"]:
        raise ValueError("Soundtrack bank/runner identity mismatch")
    bank, rom = Path(m["bank_path"]).read_bytes(), (build / "bore.nds").read_bytes()
    if struct.unpack_from("<4sIII", bank) != (b"BDM2", m["bank_tracks"], 96, 16) or m["bank_tracks"] not in (127, 128):
        raise ValueError("Soundtrack track-count metadata mismatch")
    offset, size = m["embedded_music"]["offset"], m["embedded_music"]["bytes"]
    if size != len(bank) or offset <= 0 or rom[offset:offset + size] != bank:
        raise ValueError("Recorded embedded bank does not match ROM bytes")
    if symbols(build / "bore.elf") != m["symbols"]:
        raise ValueError("Manifest symbols do not match actual ELF")
    expected = evidence_recipes(e, m)
    if m["cases"] != list(CASES) or m["runs"] != expected:
        raise ValueError("Required native routes, inputs or captures differ from maintained recipes")
    check("exact source, artifacts, symbols and mandatory input/capture recipes match", True)
    for name in CASES[:-1]:
        fixture_proof(e, m, name)
        check(name + ": declared fixture edits reconstruct the actual save", True)
    for name, run in expected.items():
        states = {}
        log = {}
        for line in (e / f"{name}.log").read_text(errors="replace").splitlines():
            hit = re.fullmatch(r"f(\d+):\s+((?:-?\d+\s*)+)", line)
            if hit:
                values = list(map(int, hit[2].split()))
                if len(values) == len(LOG_FIELDS): log[int(hit[1])] = dict(zip(LOG_FIELDS, values))
        for f in run["ram_frames"]:
            states[f] = s = ram(e / f"{name}-ram_{f}.bin", m)
            check(f"{name}/{f}: logged state matches full RAM", log.get(f) == {n: s[n] for n in LOG_FIELDS})
            check(f"{name}/{f}: selected soundtrack remains loaded", s["mus_ok"] == 1 and s["mus_n"] == m["bank_tracks"])
        for f in run["screenshots"]:
            path = e / f"{name}_{f}.ppm"
            images.append({"run": name, "frame": f, **png_from_ppm(path),
                           "png_sha256": digest(path.with_suffix(".png")),
                           "pixel_sha256": hashlib.sha256(path.read_bytes()[len(b"P6\n256 384\n255\n"):]).hexdigest()})
            check(f"{name}/{f}: required screenshot is nonblank", True)
        all_states[name] = states
    for name, frame, count in (("travel-poor", 780, 5), ("craft", 620, 5), ("craft", 980, 1),
            ("farm", 700, 5), ("farm", 1060, 2), ("farm", 1140, 5), ("farm", 1340, 1),
            ("farm", 1420, 3), ("contacts", 600, 3)):
        rows = named_rows(e / f"{name}_{frame}.ppm", count)
        check(f"{name}/{frame}: every visible named row contains text", len(rows) == count and min(rows) >= 10, rows)
    def s(name, frame): return all_states[name][frame]
    for name in CASES[:-1]:
        check(name + ": fixture loaded the intended live household", s(name, 350)["mode"] == 1 and s(name, 350)["nsim"] == 3 and s(name, 350)["ctl"] == 0)
    for name in ("travel-poor", "travel-paid", "craft", "farm", "water", "air"):
        check(name + ": actual object list is reachable", s(name, 440)["popup"] == 1 and s(name, 440)["popup_i"] == 0)
    for name in ("travel-poor", "travel-paid"):
        check(name + ": reached physical service opens Travel", s(name, 440)["popup_codes"] == [99] and s(name, 620)["travel_ui"] == 1)
    p = s("travel-poor", 780)
    check("unaffordable trip retains selection, funds, fare and visible reason", p["travel_ui"] == 1 and p["travel_sel"] == 2 and p["funds"] == 34 and p["zone"] == 0 and p["msg_t"] > 0 and "money" in p["message"] and "$35" in p["message"])
    check("Travel B returns to Live", not s("travel-poor", 860)["travel_ui"] and s("travel-poor", 860)["mode"] == 1)
    p = s("travel-paid", 820)
    check("exact $35 fare travels once with same household", p["funds"] == 0 and p["zone"] == 2 and not p["travel_ui"] and p["nsim"] == 3 and [x["name"] for x in p["members"]] == [x["name"] for x in s("travel-paid", 350)["members"]])
    paid = decode_save(e / "travel-paid.sav")
    check("explicit Save stores paid destination and household", paid["core"]["funds"] == 0 and paid["core"]["nsim"] == 3 and struct.unpack_from("<h", block(paid, 0x4e5a))[0] == 2)
    check("cold Continue restores fare and destination", s("resume", 350)["funds"] == 0 and s("resume", 350)["zone"] == 2 and s("resume", 350)["nsim"] == 3)
    p = s("craft", 820)
    check("pad crafts spear with exact recipe cost", p["craft_ui"] == 1 and p["craft_sel"] == 3 and (p["isl_wood"], p["isl_stone"], p["isl_leaves"], p["isl_spear"]) == (18, 9, 20, 1) and p["msg_t"] > 0 and "Made: Spear" in p["message"])
    p = s("craft", 900)
    check("repeat spear refuses visibly without another cost", p["craft_sel"] == 3 and p["isl_wood"] == 18 and p["isl_stone"] == 9 and "already" in p["message"])
    check("last Craft page is reachable by pad", s("craft", 980)["craft_sel"] == 5)
    p = s("craft", 1060)
    check("full-width last-page touch creates raft once", (p["isl_wood"], p["isl_stone"], p["isl_leaves"]) == (8, 9, 14) and p["nobj"] == s("craft", 350)["nobj"] + 1 and "Raft" in p["message"])
    check("empty last-page row has no recipe or resource effect", all(s("craft", 1140)[n] == p[n] for n in ("isl_wood", "isl_stone", "isl_leaves", "nobj", "craft_sel")))
    check("Craft Start closes without opening hub", not s("craft", 1220)["craft_ui"] and not s("craft", 1220)["menu_open"])
    p = s("farm", 780)
    check("pad opens Farm ledger and builds Barn with settled income", s("farm", 700)["farm_ui"] == 1 and p["fm_built"] == 3 and p["fm_last"] == 3 and p["funds"] == 720)
    check("owned Barn refuses without duplicate charge", s("farm", 860)["funds"] == 720 and "already" in s("farm", 860)["message"].lower())
    check("Farm last page and Collect remain reachable", s("farm", 940)["fl_sel"] == 5 and s("farm", 1060)["fl_sel"] == 6 and s("farm", 1060)["funds"] == 720)
    check("R opens Market; pad sells first produce", s("farm", 1140)["farm_tab"] == 1 and s("farm", 1220)["stock"][0] == 0 and s("farm", 1220)["funds"] > 720)
    check("Market last page sells all milk", s("farm", 1340)["fl_sel"] == 5 and s("farm", 1340)["stock"][5] == 0 and s("farm", 1340)["funds"] > s("farm", 1220)["funds"])
    check("Contracts can be fulfilled with pad", s("farm", 1420)["farm_tab"] == 2 and s("farm", 1500)["fm_cdone"] == 1 and s("farm", 1500)["stock"][1] == 17 and s("farm", 1500)["funds"] > s("farm", 1340)["funds"])
    check("completed contract does not pay again", s("farm", 1580)["funds"] == s("farm", 1500)["funds"] and s("farm", 1580)["stock"] == s("farm", 1500)["stock"])
    check("Farm B returns to Live", not s("farm", 1660)["farm_ui"])
    p = s("contacts", 600)
    check("unavailable contact stays selected with explanation", p["popup"] == 6 and p["contact_sel"] == 0 and "friends" in p["message"] and p["members"][0]["needs"][3] == 40)
    p = s("contacts", 720)
    check("offscreen student gives the next free time without spending a call",
          p["popup"] == 6 and p["contact_sel"] == 1 and "At school - call at 14:00" in p["message"]
          and p["contacts"][1][1:3] == [4, 0] and p["members"][0]["needs"][3] == 40)
    p = s("contacts", 840)
    check("eligible pad call gives its exact social benefit once", p["popup"] == 0 and p["contacts"][2][1:3] == [5, 129] and p["members"][0]["needs"][3] == 58)
    p = s("contacts", 1160)
    check("repeat call retains friend and rejects double reward", p["popup"] == 6 and p["contact_sel"] == 2 and p["contacts"][2][1:3] == [5, 129] and p["members"][0]["needs"][3] == 58 and "Already called" in p["message"])
    check("Contacts B returns to Live", s("contacts", 1240)["popup"] == 0)
    for name, site, lot, terrain, targets in (("water", 2, 16, 1, [5, 6, 5, 6]), ("air", 3, 33, None, [7, 8, 9, 7])):
        p = s(name, 720)
        check(name + ": real generated site and physical activity revalidation", p["site_block"][1] == lot and (terrain is None or p["site_block"][0] == terrain) and s(name, 440)["popup_codes"] == [97, 98, 88] and p["mg_ui"] == 3 and p["hs_site"] == site)
        check(name + ": every public target cycles without police target", [s(name, f)["hsel"] for f in (720, 800, 880, 960)] == targets)
        check(name + ": cancel returns without a charge or activity", s(name, 1040)["mg_ui"] == 0 and s(name, 1040)["funds"] == 2000)
    write_json(e / "states.json", all_states)
    passed = all(c["passed"] for c in checks)
    write_json(e / "results.json", {"passed": passed, "commit": m["commit"], "rom_sha256": m["rom_sha256"],
               "bank_tracks": m["bank_tracks"], "bank_sha256": m["bank_sha256"], "checks": checks, "screenshots": images})
    for c in checks:
        if not c["passed"]: print("FAIL:", c["check"], c.get("detail", ""))
    print(f"DS SERVICES NATIVE {'PASS' if passed else 'FAIL'}: {len(checks)} checks; {m['bank_tracks']} tracks; {e}")
    return passed


def refusal_tests(build, e, m):
    tests = ("missing screenshot", "omitted screenshot list", "erased named row", "missing RAM", "changed ROM identity",
             "missing source identity", "changed fixture", "changed fixture declaration", "missing route")
    results = []
    for case in tests:
        with tempfile.TemporaryDirectory(prefix="ds-services-refusal-") as tmp:
            target = Path(tmp)
            # Symlink original evidence read-only; unlink before writing a
            # corrupted replacement. Reports/images are written in this temp dir.
            for f in e.iterdir():
                if f.is_file() and f.suffix not in (".png",) and f.name not in ("results.json", "states.json"):
                    (target / f.name).symlink_to(f.resolve())
            broken = copy.deepcopy(m)
            if case in ("missing screenshot", "omitted screenshot list"):
                (target / "travel-poor_780.ppm").unlink()
                if case == "omitted screenshot list": broken["runs"]["travel-poor"]["screenshots"] = []
            elif case == "erased named row":
                f = target / "travel-poor_780.ppm"
                data, header = bytearray(f.read_bytes()), len(b"P6\n256 384\n255\n")
                for y in range(192 + 38 + 2 * 24, 192 + 38 + 3 * 24):
                    start = header + (y * 256 + 8) * 3
                    data[start:start + 240 * 3] = bytes((40, 88, 192)) * 240
                f.unlink(); f.write_bytes(data)
            elif case == "missing RAM":
                for f in target.glob("travel-poor-ram_780.bin*"): f.unlink()
            elif case == "changed ROM identity": broken["rom_sha256"] = "0" * 64
            elif case == "missing source identity": broken["source_sha256"].pop("ports/dsi/source/main.c")
            elif case == "changed fixture":
                f = target / "craft-input.sav"
                data = bytearray(f.read_bytes()); data[100] ^= 1
                f.unlink(); f.write_bytes(data)
            elif case == "changed fixture declaration":
                f = target / "farm-fixture.json"
                data = json.loads(f.read_text()); data["funds"] += 1
                f.unlink(); write_json(f, data)
            else: broken["runs"].pop("contacts")
            try:
                with contextlib.redirect_stdout(io.StringIO()):
                    accepted = verify(build, target, broken)
                detail = "verifier returned failure" if not accepted else "incorrectly accepted"
            except (OSError, ValueError, KeyError, struct.error) as error:
                accepted, detail = False, str(error)
            results.append({"mutation": case, "rejected": not accepted, "detail": detail})
    write_json(e / "verifier-refusal.json", {"passed": all(r["rejected"] for r in results), "tests": results})
    if not all(r["rejected"] for r in results):
        raise ValueError("Native evidence verifier accepted incomplete or mismatched proof")
    print(f"DS SERVICES EVIDENCE: {len(results)} corrupted/incomplete proofs rejected")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("--bank", type=Path, default=ROOT / ".bore2-generated/handheld/dsmusic.bin")
    p.add_argument("--runner", type=Path, default=Path(os.environ.get("DSRUN", "/tmp/dsrun")))
    p.add_argument("--verify-only", action="store_true")
    a = p.parse_args()
    build, bank, runner = a.build.resolve(), a.bank.resolve(), a.runner.resolve()
    e = build / "services"
    if a.verify_only:
        return 0 if verify(build, e, json.loads((e / "manifest.json").read_text())) else 1
    e, m = prepare(build, bank, runner)
    replay(build, e, m, runner, "bootstrap", BOOT_ROUTE, BOOT_SHOTS)
    sites = world_sites(e, decode_save(e / "bootstrap.sav")["core"]["seed"])
    for name in CASES[:-1]:
        saved = fixture(e, m, name, sites)
        xy = (128, 96)
        if name != "contacts":
            probe = replay(build, e, m, runner, name + "-probe", [key(100, 1)], [350], saved)
            xy = object_tap(probe[350])
            m["runs"][name + "-probe"]["derived_object_touch"] = list(xy)
        route, shots = routes(name, xy)
        replay(build, e, m, runner, name, route, shots, saved)
    replay(build, e, m, runner, "resume", RESUME_ROUTE, RESUME_SHOTS, e / "travel-paid.sav")
    passed = verify(build, e, m)
    if passed:
        refusal_tests(build, e, m)
    for f in e.glob("*-ram_*.bin"):
        with gzip.GzipFile(filename=str(f) + ".gz", mode="wb", mtime=0) as out:
            out.write(f.read_bytes())
        f.unlink()
    return 0 if passed else 1


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, struct.error, subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
        import sys
        if len(sys.argv) > 1:
            e = Path(sys.argv[1]) / "services"
            if e.is_dir(): write_json(e / "results.json", {"passed": False, "error": str(error)})
        print("DS SERVICES NATIVE FAIL:", error, file=sys.stderr)
        raise SystemExit(1)
