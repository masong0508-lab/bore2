#!/usr/bin/env python3
"""Prepare/verify the standard-ROM DS modal replay, including its source and bank.

Run self-test to exercise the verifier's rejection paths with synthetic states.
That checks the verifier only; a native PASS requires the emulator evidence.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

ROOT = Path(__file__).resolve().parents[3]
FIELDS = (
    "mode", "menu_open", "menu_sel", "menu_tab", "popup", "jobui", "juke", "travel_ui",
    "craft_ui", "farm_ui", "mg_ui", "opt_on", "on_board", "cam_on", "cam_pan",
    "cam_free", "cam_drag", "cam_lx", "cam_ly", "live_yaw", "yaw_t",
    "live_pitch", "live_dist", "camx", "camz", "minutes", "vbl_n", "mus_n", "mus_ok",
    "o_pause", "live_pacing",
)
CAMERA = ("live_yaw", "yaw_t", "live_pitch", "live_dist", "camx", "camz", "cam_on", "cam_pan", "cam_free")
OTHER_MODALS = ("popup", "jobui", "juke", "travel_ui", "craft_ui", "farm_ui", "mg_ui", "opt_on")
MENU_FRAMES = {530: (0, 0), 570: (0, 1), 630: (0, 0), 690: (1, 0),
               750: (0, 0), 810: (1, 0), 870: (0, 0), 930: (0, 0),
               990: (0, 0), 1050: (0, 0)}
SHOTS = (450, *MENU_FRAMES, 1110, 1200, 1290, 1350, 1410, 1500, 1590)
RAM_FRAMES = (450, 530, 1050, 1110, 1200, 1290, 1410, 1500, 1590)
ROUTE = ";".join((
    "100-103:1:-1,-1", "120-123:1:-1,-1", "140-143:8:-1,-1", "160-163:1:-1,-1",
    "200-203:1:-1,-1",  # Create a Bore, review, buy a home
    "360-365:0:77,178", "400-405:4:-1,-1",  # Cam, then freeze follow with Select
    "480-485:8:-1,-1",  # open Menu while the camera tool is active
    "540-545:80:-1,-1", "600-605:40:-1,-1", "660-665:10:-1,-1", "720-725:20:-1,-1",
    "780-785:100:-1,-1", "840-845:200:-1,-1", "900-905:4:-1,-1",
    "960-965:400:-1,-1", "1020-1025:800:-1,-1",  # all modal camera keys separately
    "1060-1065:0:158,26",  # Activities tab
    "1080-1139:0:128,50",  # Career row; keep the stylus down across its boundary
    "1140-1159:2:128,50", "1160-1179:0:131,49",  # Back closes with held touch; no stale drag
    "1230-1249:0:100,80", "1250-1269:0:120,90",  # a fresh live drag must work
    "1320-1325:400:-1,-1",  # live X zoom must work
    "1380-1439:0:128,180",  # visible Menu touch works while Cam remains active; keep held
    "1440-1459:8:128,180", "1460-1479:0:120,90",  # Start close ignores held drag
    "1530-1549:0:100,80", "1550-1569:0:120,90",  # another fresh drag works
))


def write_json(path, value):
    path.write_text(json.dumps(value, indent=2) + "\n")


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args], text=True).strip()


def symbols(path):
    result = {}
    for line in path.read_text().splitlines():
        parts = line.split()
        if len(parts) == 3 and re.fullmatch(r"[0-9a-fA-F]+", parts[0]):
            result[parts[2]] = int(parts[0], 16)
    for name in FIELDS:
        if name not in result or not 0x02000000 <= result[name] <= 0x023FFFFC:
            raise ValueError(f"Missing or out-of-RAM production symbol: {name}")
    return result


def prepare(build, bank_dir, runner):
    evidence = build / "modal-input"
    evidence.mkdir(exist_ok=True)
    for pattern in ("ram_*.bin", "modal*.ppm", "modal*.png", "results.json", "states.json"):
        for old in evidence.glob(pattern):
            old.unlink()
    sym = symbols(evidence / "symbols.txt")
    bank = (bank_dir / "dsmusic.bin").resolve()
    music = bank.read_bytes()
    magic, count, stride, start = struct.unpack_from("<4sIII", music)
    if (magic, stride, start) != (b"BDM2", 96, 16) or count not in (127, 128):
        raise ValueError("Selected bank must have the standard 127/128-track BDM2 header")
    rom = (build / "bore.nds").read_bytes()
    embedded = []
    for marker in re.finditer(rb"BMDA(.{8})BDM\.", rom, re.S):
        offset, size = struct.unpack("<II", marker[1])
        if offset > 0 and offset + size <= len(rom) and rom[offset:offset + size] == music:
            embedded.append({"marker_offset": marker.start(), "bank_offset": offset, "bank_bytes": size})
    if len(embedded) != 1:
        raise ValueError("The existing ROM does not contain exactly the selected soundtrack bank")
    paths = ("ports/dsi/source/main.c", "ports/dsi/test/ds_modal_input_test.py",
             "ports/dsi/test/ds_modal_input_smoke.sh", "ports/dsi/test/ds_modal_input_check.py", "tools/dsemu/run.cpp")
    manifest = {
        "method": "standard release ROM; native button/stylus script; no POKE or game test hook",
        "commit": git("rev-parse", "HEAD"), "tracked_worktree_status": git("status", "--porcelain", "--untracked-files=no"),
        "source_sha256": {path: digest(ROOT / path) for path in paths},
        "rom_sha256": digest(build / "bore.nds"), "elf_sha256": digest(build / "bore.elf"),
        "bank_path": str(bank), "bank_tracks": count, "bank_sha256": digest(bank), "embedded_music": embedded[0],
        "runner_sha256": digest(runner), "frames": 1620, "input_route": ROUTE,
        "input_key_format": "hex pressed mask: A=1 B=2 Select=4 Start=8 Right=10 Left=20 Up=40 Down=80 R=100 L=200 X=400 Y=800",
        "screenshots": list(SHOTS), "ram_frames": list(RAM_FRAMES), "fields": list(FIELDS),
        "symbol_addresses": {name: f"{sym[name]:08x}" for name in FIELDS},
    }
    write_json(evidence / "manifest.json", manifest)
    (evidence / "route.txt").write_text(ROUTE + "\n")
    (evidence / "shots.txt").write_text(",".join(map(str, SHOTS)) + "\n")
    (evidence / "ram-frames.txt").write_text(",".join(map(str, RAM_FRAMES)) + "\n")
    (evidence / "dbgmem.txt").write_text(",".join(f"{sym[name]:08x}" for name in FIELDS) + "\n")
    print(f"DS modal replay prepared: commit {manifest['commit']}, {count} tracks, existing ROM {manifest['rom_sha256']}")


def read_states(path):
    states = {}
    for line in path.read_text(errors="replace").splitlines():
        match = re.fullmatch(r"f(\d+):\s+((?:-?\d+\s*)+)", line)
        if match:
            values = [int(value) for value in match[2].split()]
            if len(values) == len(FIELDS):
                states[int(match[1])] = dict(zip(FIELDS, values))
    return states


def evaluate(states, count):
    checks = []

    def check(label, ok, detail=None):
        checks.append({"check": label, "passed": bool(ok), **({"detail": detail} if detail is not None else {})})

    missing = [frame for frame in SHOTS if frame not in states]
    check("exact screenshot telemetry is present", not missing, missing)
    if missing:
        return checks
    base = states[450]
    check("entered Live with selected camera tool and fixed free camera", base["mode"] == 1 and base["cam_on"] == 1 and base["cam_free"] == 1)
    check("selected soundtrack is initialized in the running ROM", all(states[f]["mus_ok"] == 1 and states[f]["mus_n"] == count for f in SHOTS))
    for frame, (tab, selection) in MENU_FRAMES.items():
        state = states[frame]
        check(f"Menu owns frame {frame}", state["mode"] == 1 and state["menu_open"] == 1 and state["menu_sel"] == selection and state["menu_tab"] == tab and not any(state[name] for name in OTHER_MODALS))
        check(f"camera values/preferences unchanged at Menu frame {frame}", all(state[name] == base[name] for name in CAMERA))
        check(f"drag suspended at Menu frame {frame}", state["cam_drag"] == 0)
    job = states[1110]
    check("camera-enabled Menu tap opens Job", job["jobui"] == 1 and job["menu_open"] == 0 and job["mode"] == 1)
    check("Job keeps camera values and preferences", all(job[name] == base[name] for name in CAMERA) and job["cam_drag"] == 0)
    closed = states[1200]
    check("Back closes Job without resuming held touch", closed["mode"] == 1 and not closed["menu_open"] and not any(closed[name] for name in OTHER_MODALS) and closed["cam_drag"] == 0 and all(closed[name] == base[name] for name in CAMERA))
    dragged = states[1290]
    check("fresh drag restores live orbit and tilt", dragged["live_yaw"] > closed["live_yaw"] and dragged["yaw_t"] == dragged["live_yaw"] and dragged["live_pitch"] > closed["live_pitch"] and dragged["live_dist"] == closed["live_dist"])
    zoomed = states[1350]
    check("live X zoom is restored", 3500 < zoomed["live_dist"] < dragged["live_dist"] and zoomed["live_yaw"] == dragged["live_yaw"] and zoomed["live_pitch"] == dragged["live_pitch"])
    touched = states[1410]
    check("visible Menu touch works with camera tool selected", touched["menu_open"] == 1 and touched["cam_on"] == 1 and touched["cam_drag"] == 0 and all(touched[name] == zoomed[name] for name in CAMERA))
    start_closed = states[1500]
    check("Start closes Menu without resuming held touch", not start_closed["menu_open"] and not any(start_closed[name] for name in OTHER_MODALS) and start_closed["cam_drag"] == 0 and all(start_closed[name] == zoomed[name] for name in CAMERA))
    final = states[1590]
    check("fresh drag still works after Start close", final["live_yaw"] > start_closed["live_yaw"] and final["yaw_t"] == final["live_yaw"] and final["live_pitch"] > start_closed["live_pitch"] and final["live_dist"] == start_closed["live_dist"])
    check("camera preference and live mode survive the full replay", all(states[f]["mode"] == 1 and states[f]["cam_on"] == 1 and states[f]["cam_free"] == 1 and not states[f]["on_board"] for f in SHOTS))
    check("menus pause the clock and active simulation by default",
          all(states[f]["o_pause"] == 1 and states[f]["minutes"] == states[530]["minutes"]
              and states[f]["live_pacing"] == states[530]["live_pacing"] for f in MENU_FRAMES))
    return checks


def png_from_ppm(path):
    data = path.read_bytes()
    header = b"P6\n256 384\n255\n"
    if not data.startswith(header) or len(data) != len(header) + 256 * 384 * 3:
        raise ValueError(f"Invalid native screenshot {path.name}")
    pixels = data[len(header):]
    # Flat menus legitimately use a small palette. Count complete RGB colors,
    # rather than channel values (a blue UI may reuse the same few intensities).
    lower = pixels[-256 * 192 * 3:]
    if len({lower[i:i + 3] for i in range(0, len(lower), 3)}) < 3:
        raise ValueError(f"Blank native lower-screen capture {path.name}")

    def chunk(kind, payload):
        return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload))

    scanlines = b"".join(b"\0" + pixels[y * 768:(y + 1) * 768] for y in range(384))
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 256, 384, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(scanlines, 9)) + chunk(b"IEND", b"")
    path.with_suffix(".png").write_bytes(png)
    return {"ppm": path.name, "png": path.with_suffix(".png").name, "sha256": digest(path)}


def verify(build):
    evidence = build / "modal-input"
    manifest = json.loads((evidence / "manifest.json").read_text())
    states = read_states(evidence / "emulate.log")
    checks = evaluate(states, manifest["bank_tracks"])
    screenshots = []
    for frame in SHOTS:
        try:
            screenshots.append(png_from_ppm(evidence / f"modal_{frame}.ppm"))
            checks.append({"check": f"native screenshot {frame}", "passed": True})
        except (OSError, ValueError) as error:
            checks.append({"check": f"native screenshot {frame}", "passed": False, "detail": str(error)})
    for frame in RAM_FRAMES:
        try:
            raw = (evidence / f"ram_{frame}.bin").read_bytes()
            if len(raw) != 4 * 1024 * 1024:
                raise ValueError("RAM dump must contain the complete 4 MiB main RAM")
            decoded = {name: struct.unpack_from("<i", raw, int(manifest["symbol_addresses"][name], 16) - 0x02000000)[0] for name in FIELDS}
            if decoded != states.get(frame):
                raise ValueError("RAM state differs from exact-frame DBGMEM state")
            checks.append({"check": f"symbol-decoded RAM agrees at {frame}", "passed": True})
        except (OSError, ValueError, struct.error) as error:
            checks.append({"check": f"symbol-decoded RAM agrees at {frame}", "passed": False, "detail": str(error)})
    write_json(evidence / "states.json", {str(frame): states[frame] for frame in SHOTS if frame in states})
    passed = all(check["passed"] for check in checks)
    report = {"passed": passed, "method": manifest["method"], "commit": manifest["commit"],
              "rom_sha256": manifest["rom_sha256"], "bank_tracks": manifest["bank_tracks"],
              "bank_sha256": manifest["bank_sha256"], "checks": checks, "screenshots": screenshots}
    write_json(evidence / "results.json", report)
    for check in checks:
        if not check["passed"]:
            print("FAIL:", check["check"], check.get("detail", ""))
    print(f"DS MODAL NATIVE {'PASS' if passed else 'FAIL'}: {len(checks)} checks; {manifest['bank_tracks']} tracks; state, RAM and screenshots in {evidence}")
    return 0 if passed else 1


def self_test():
    base = dict.fromkeys(FIELDS, 0)
    base.update(mode=1, cam_on=1, cam_free=1, live_yaw=4096, yaw_t=4096,
                live_pitch=4300, live_dist=12000, minutes=700, mus_n=126, mus_ok=1, o_pause=1, live_pacing=480)
    states = {frame: dict(base) for frame in SHOTS}
    for frame, (tab, selection) in MENU_FRAMES.items():
        states[frame].update(menu_open=1, menu_sel=selection, menu_tab=tab)
    states[1110]["jobui"] = 1
    for frame in (1290, 1350, 1410, 1500, 1590):
        states[frame].update(live_yaw=5296, yaw_t=5296, live_pitch=4600, cam_drag=3 if frame in (1290, 1350, 1590) else 0)
    for frame in (1350, 1410, 1500, 1590):
        states[frame]["live_dist"] = 11760
    states[1410]["menu_open"] = 1
    states[1590].update(live_yaw=6496, yaw_t=6496, live_pitch=4900)
    if not all(check["passed"] for check in evaluate(states, 126)):
        raise AssertionError("valid synthetic replay was rejected")
    mutations = ((750, "live_yaw", 4216), (1110, "jobui", 0), (1200, "cam_drag", 3),
                 (1290, "live_yaw", 4096), (1350, "live_dist", 12000),
                 (1410, "menu_open", 0), (1500, "live_pitch", 4900), (1050, "live_pacing", states[530]["live_pacing"] + 1),
                 (930, "mus_n", 127))
    for frame, field, value in mutations:
        broken = copy.deepcopy(states)
        broken[frame][field] = value
        if all(check["passed"] for check in evaluate(broken, 126)):
            raise AssertionError(f"failed to reject {frame} {field}")
    del states[530]
    if all(check["passed"] for check in evaluate(states, 126)):
        raise AssertionError("missing exact-frame telemetry was accepted")
    print("DS modal verifier self-test PASS: valid synthetic state and 10 rejection cases (not a native run)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("prepare", "verify", "self-test"))
    parser.add_argument("build", type=Path, nargs="?")
    parser.add_argument("bank", type=Path, nargs="?")
    parser.add_argument("runner", type=Path, nargs="?")
    args = parser.parse_args()
    if args.action == "self-test":
        self_test()
        return 0
    if args.build is None:
        parser.error("build directory is required")
    if args.action == "prepare":
        if args.bank is None or args.runner is None:
            parser.error("prepare also requires the selected bank directory and runner")
        prepare(args.build.resolve(), args.bank, args.runner)
        return 0
    return verify(args.build.resolve())


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, struct.error, subprocess.CalledProcessError) as error:
        raise SystemExit(f"DS modal replay error: {error}")
