#!/usr/bin/env python3
"""Exercise Career and Jukebox through player input on a release DS image.

A new life starts with blank EEPROM. Every checkpoint has matching screens and
a complete RAM snapshot. Check music commands against the actual selected
bank and ARM7 acknowledgement in addition to the visible selection.
"""
import argparse
from functools import lru_cache
import gzip
import tempfile
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from ds_modal_input_check import digest, git, png_from_ppm, write_json
from ds_play_flow_check import key, tap, text_rows

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))
from verify_packaged_music import verify_ds

# Start and Activities, choose a career, try both ways of keeping it, work
# once, check a refused second shift, then deliberately confirm resignation.
A, B, SELECT, START, DOWN, R, L, X = 1, 2, 4, 8, 128, 256, 512, 1024
ROUTE = [
    key(100, A), key(120, A), key(140, START), key(160, A), key(200, A), key(400, START), tap(440, 158, 26), tap(480, 128, 50),
    key(540, DOWN), tap(600, 100, 32), key(680, START), tap(720, 128, 50),
    tap(800, 100, 144), key(860, A), tap(940, 100, 144), key(1000, B),
    tap(1080, 100, 120), key(1160, START), tap(1200, 128, 50), key(1280, A),
    tap(1360, 100, 144), key(1440, DOWN), key(1520, A),
    # Play a classic, page without changing playback, switch to the archive,
    # play its first song, and return to automatic area music.
    key(1600, START), tap(1640, 128, 122), key(1720, DOWN), key(1800, A),
    key(2000, R), key(2080, L), key(2160, SELECT), key(2240, A), key(2480, X),
    key(2740, B),
    # Reopen, tap Classics and wrap to the final page. Winner V9 occupies the final
    # row of each edition. Only the candidate has a fourth item here.
    key(2820, START), tap(2860, 128, 122), tap(2920, 210, 12), tap(3000, 28, 180),
    tap(3080, 100, 74), tap(3320, 100, 98), tap(3560,100,122), tap(3790,100,146), tap(3870, 210, 180),
]
SHOTS = [300, 520, 570, 640, 760, 830, 900, 970, 1040, 1120, 1240, 1320,
         1400, 1480, 1560, 1680, 1760, 1960, 2040, 2120, 2200, 2440, 2700, 2780,
         3040, 3280, 3520, 3760, 3830, 3920]
FRAMES = 3960
FIELDS = ("mode", "menu_open", "funds", "minutes", "ctl", "nsim", "jobui", "juke",
          "action_sel", "juke_archive", "area_context", "o_song", "mus_ok", "mus_n",
          "mus_cur", "mus_armed", "msg", "msg_t", "live_yaw", "live_dist", "o_pause")
SIZES = {"life": 120, "live_pacing": 8, "mus_ctl": 64, "mus_buf": 0x4A000}
RAM = 0x02000000


def read_symbols(elf, out):
    raw = subprocess.check_output([os.getenv("LLVM_NM", "llvm-nm"), "--defined-only",
                                   "--print-size", str(elf)], text=True)
    (out / "symbols.txt").write_text(raw)
    symbols = {}
    for line in raw.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[3] in (*FIELDS, *SIZES):
            addr, size, name = int(parts[0], 16), int(parts[1], 16), parts[3]
            if not RAM <= addr <= RAM + 0x400000 - size:
                raise ValueError(f"{name} outside emulated RAM")
            if size not in ((SIZES[name],) if name in SIZES else (1, 2, 4)):
                raise ValueError(f"Unexpected layout for {name}")
            symbols[name] = {"address": addr, "size": size}
    missing = set((*FIELDS, *SIZES)) - symbols.keys()
    if missing:
        raise ValueError(f"Missing production symbols {sorted(missing)}")
    return symbols


@lru_cache(maxsize=1)
def mix_settings():
    """Read the calibration data without invoking the ARM9 loader or mixer."""
    source = r"""
#include <stdio.h>
#include "score_mix.h"
int main(void) {
    for (int id=0; id<128; ++id) {
        printf("%u %u", (unsigned)score_mix_rows[id].ds, (unsigned)score_mix_rows[id].width);
        for (int inst=0; inst<32; ++inst) printf(" %d",score_mix_trim(id,128,inst));
        puts("");
    }
    return 0;
}
"""
    with tempfile.TemporaryDirectory() as work:
        exe = Path(work) / "score-settings"
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "src"), "-x", "c", "-", "-o", str(exe)],
                       input=source, text=True, check=True)
        return [list(map(int, line.split())) for line in
                subprocess.check_output([str(exe)], text=True).splitlines()]


def expected_mix(block, size, track, count):
    """Walk a complete score independently of the game's sliced cartridge reads.

    Only the two note fields change. Compare the entire block, including all
    samples, deltas, note numbers, event flags, loops and padding, against RAM.
    """
    volume, width, *trim = mix_settings()[127 if track == count - 1 else track]
    at = 0
    while at < size:
        while at < size and block[at] == 255:
            at += 1
        if at + 2 > size:
            break
        event = block[at + 1]
        at += 2
        if event == 255 and at == size:
            return
        if event == 254 or 128 <= event < 138:
            continue
        if (event & ~64) >= 10 or at + 5 > size:
            break
        inst, _, _, v, pan = block[at:at + 5]
        scaled = (v * volume * trim[inst] + 8192) // 16384
        if scaled > 102:
            scaled = 102 + ((scaled - 102) * 3 + 4) // 8
        distance = (abs(pan - 64) * width + 64) // 128
        block[at + 3] = max(int(v > 0), min(127, scaled))
        block[at + 4] = max(0, min(127, 64 + (distance if pan >= 64 else -distance)))
        at += 5
    raise ValueError(f"Invalid score in track {track}")


def read_ram(data, symbols, bank):
    if len(data) != 0x400000:
        raise ValueError("Expected complete 4 MiB DS memory")
    def blob(name):
        start = symbols[name]["address"] - RAM
        return data[start:start + symbols[name]["size"]]

    s = {n: int.from_bytes(blob(n), "little", signed=n == "mus_cur") for n in FIELDS}
    if not 0 <= s["ctl"] < s["nsim"] <= 6:
        raise ValueError("Invalid controlled resident")
    offset = s["ctl"] * 20
    life = blob("life")[offset:offset + 20]
    s.update(job=life[0], worked=life[5], shifts=struct.unpack_from("<H", life, 18)[0],
             career=life[:6].hex(), pacing=blob("live_pacing").hex())
    if s["msg_t"] and RAM <= s["msg"] < RAM + len(data):
        at = s["msg"] - RAM
        s["message"] = data[at:at + 96].split(b"\0", 1)[0].decode("ascii", "replace")
    ctl = struct.unpack("<16I", blob("mus_ctl"))
    s.update(generation=ctl[0], running=ctl[1], ticks=ctl[9], ack=ctl[11])
    if 0 <= s["mus_cur"] < struct.unpack_from("<I", bank, 4)[0]:
        start, length = struct.unpack_from("<II", bank, 16 + 96 * s["mus_cur"])
        expected = bytearray(bank[start:start + length])
        size = struct.unpack_from("<I", bank, 16 + 96 * s["mus_cur"] + 24)[0]
        expected_mix(expected, size, s["mus_cur"], struct.unpack_from("<I", bank, 4)[0])
        if bank[16 + 96 * s["mus_cur"] + 31] == 96:
            # The two resident lead slots rotate as ARM7 plays. Both should
            # be filled at these checkpoints, well outside a refill window.
            phase = ctl[9] - ctl[8] * 390534
            page = phase * 100 // 409106
            s["lead_page"] = page
            for index in (page, (page + 1) % 96):
                offset = length - 81920 + 40960 * (index % 2)
                source = start + length - 81920 + 40960 * index
                expected[offset:offset + 40960] = bank[source:source + 40960]
        s["selected_bytes_loaded"] = (0 < length <= SIZES["mus_buf"] and
                                      ctl[2] == symbols["mus_buf"]["address"] and
                                      blob("mus_buf")[:length] == expected)
    return s


def evaluate(states, count, out):
    checks = []
    def check(label, ok):
        checks.append({"name": label, "passed": bool(ok)})

    s = states
    balance = s[300]["funds"]
    check("New life enters Live with starting cash and no job",
          0 < balance < 6500 and not s[300]["job"] and not s[300]["shifts"])
    check("Both activities retain live mode and the selected bank",
          all(v["mode"] == 1 and not v["menu_open"] and v["mus_ok"] == 1
              and v["mus_n"] == count for v in s.values()))
    check("Career displays six job rows", s[520]["jobui"] == 1 and
          text_rows(out / "play_520.ppm", 21, 24, 6))
    check("Down highlights the second job without accepting",
          s[570]["action_sel"] == 1 and not s[570]["job"])
    check("Touch hires first job and returns to Live without charging",
          s[640]["job"] == 1 and not s[640]["jobui"] and s[640]["funds"] == balance)
    check("Career opens shift controls", s[760]["jobui"] == 1 and s[760]["action_sel"] == 0)
    check("Quit opens confirmation focused on Keep",
          all(s[f]["jobui"] == 2 and s[f]["job"] == 1 and s[f]["action_sel"] == 0
              for f in (830, 970, 1400)))
    check("A on Keep and B on confirmation return to shift controls",
          all(s[f]["jobui"] == 1 and s[f]["action_sel"] == 0 and
              s[f]["career"] == s[760]["career"] and s[f]["funds"] == balance for f in (900, 1040)))
    check("Reading Career pauses ordinary simulation",
          all(s[f]["pacing"] == s[760]["pacing"] for f in (830, 900, 970, 1040)))
    check("First work shift pays $80 and records exactly one shift",
          s[1120]["job"] == 1 and not s[1120]["jobui"] and s[1120]["funds"] == balance + 80 and
          s[1120]["worked"] == 1 and s[1120]["shifts"] == 1)
    check("Shift advances six hours plus at most one normal clock minute",
          s[1120]["minutes"] - s[1040]["minutes"] in (360, 361))
    check("Refused shift keeps Career and displays the reason",
          s[1320]["jobui"] == 1 and s[1320]["msg_t"] > 0 and
          s[1320].get("message") == "Shift complete for today.")
    check("Refusal preserves wages, clock, shift count and promotion state",
          all(s[1320][field] == s[1240][field]
              for field in ("funds", "minutes", "shifts", "career", "pacing")))
    check("Choosing Quit still requires explicit confirmation",
          s[1480]["jobui"] == 2 and s[1480]["job"] == 1 and s[1480]["action_sel"] == 1)
    check("Confirming Quit leaves earned wages and history unchanged",
          not s[1560]["jobui"] and not s[1560]["job"] and
          all(s[f]["funds"] == balance + 80 and s[f]["shifts"] == 1 for f in SHOTS if f >= 1560))
    music = [s[f] for f in SHOTS if 1680 <= f <= 2700]
    check("Jukebox shows the classic library, starting at the first row",
          all(v["juke"] and not v["jobui"] for v in music) and not s[1680]["juke_archive"]
          and s[1680]["action_sel"] == 0)
    check("Classic, next page and archive each draw five song rows",
          all(text_rows(out / f"play_{f}.ppm", 39, 24, 5, x=42, width=174)
              for f in (1680, 2040, 2200)))
    check("Down only moves the selection", s[1760]["action_sel"] == 1 and not s[1760]["o_song"])
    last = count
    for frame, song in ((1960, 2), (2440, 53), (3280, 52), (3520, 127), (3760, last)):
        v = s[frame]
        check(f"Song {song} has the exact mixed bank payload at frame {frame}",
              v["o_song"] == song and v["mus_cur"] == song - 1 and v.get("selected_bytes_loaded"))
        check(f"ARM7 acknowledges and runs song {song} at frame {frame}",
              v["mus_cur"] == song - 1 and v["mus_armed"] == v["running"] == 1 and
              v["ack"] == v["generation"] > 0 and v["ticks"] > 0)
    check("Shoulders change five-song pages while playback continues",
          s[2040]["action_sel"] // 5 == 1 and s[2120]["action_sel"] // 5 == 0 and
          s[2040]["o_song"] == s[2120]["o_song"] == 2 and
          s[2120]["generation"] == s[1960]["generation"] and s[2120]["ticks"] > s[1960]["ticks"])
    check("Select opens archive at row one without forcing playback",
          s[2200]["juke_archive"] == 1 and not s[2200]["action_sel"] and s[2200]["o_song"] == 2)
    check("X restores automatic area music", not s[2700]["o_song"] and s[2700]["area_context"] == 1)
    check("Jukebox controls leave camera and household simulation alone",
          all(v["o_pause"] == 1 and all(v[n] == music[0][n] for n in ("live_yaw", "live_dist", "pacing"))
              for v in music))
    check("B returns to Live", not s[2780]["juke"] and not s[2780]["jobui"])
    check("Touch wraps to the last page of Classics",
          s[3040]["juke"] and not s[3040]["juke_archive"] and s[3040]["action_sel"] == 50 and
          text_rows(out / "play_3040.ppm", 39, 24, 3, x=42, width=174) and
          text_rows(out / "play_3040.ppm", 111, 24, 1, x=42, width=174) == (count == 128))
    check("Third and fourth rows select the available imports only",
          s[3280]["action_sel"] == 51 and s[3520]["action_sel"] == 52 and
          s[3760]["action_sel"] == count-75 and
          (s[3760]["generation"] != s[3520]["generation"]) == (count == 128))
    check("Blank fifth row preserves Winner V9", s[3830]["o_song"]==count and
          s[3830]["generation"]==s[3760]["generation"])
    check("Back returns to Live and keeps the selected track",
          not s[3920]["juke"] and not s[3920]["jobui"] and s[3920]["o_song"] == last)
    return checks


def run(build, bank, runner):
    out = build / "activities"
    out.mkdir(exist_ok=True)
    for pattern in ("play*.ppm", "play*.png", "play.sav", "ram_*.bin*", "results.json", "states.json"):
        for path in out.glob(pattern):
            path.unlink()
    if b"RAMDUMP" not in runner.read_bytes():
        runner = out / "dsrun"
        with (out / "build-runner.log").open("w") as log:
            subprocess.run([os.getenv("CXX", "g++"), "-std=c++17", "-O2", "-DARCHITECTURE_x86_64=1",
                            "-DGDBSTUB_ENABLED", "-I/tmp/melonDS/src", "-I/tmp/melonDS/src/teakra/include",
                            str(ROOT / "tools/dsemu/run.cpp"), "/tmp/mb/src/libcore.a",
                            "/tmp/mb/src/teakra/src/libteakra.a", "-lpthread", "-o", str(runner)],
                           check=True, stdout=log, stderr=subprocess.STDOUT)
    rom, elf = build / "bore.nds", build / "bore.elf"
    music = bank.read_bytes()
    magic, count, stride, start = struct.unpack_from("<4sIII", music)
    if (magic, stride, start) != (b"BDM2", 96, 16) or count not in (127, 128):
        raise ValueError("Expected a complete standard or candidate DS soundtrack")
    verify_ds(music, rom.read_bytes())
    symbols = read_symbols(elf, out)
    shutil.copyfile(elf, out / "bore.elf")
    sources = git("ls-files", "ports/dsi/source", "src", "tools/dsbuild", "tools/dsemu/run.cpp",
                  "tools/neighborhood_music.py", "tools/preserve_soundtrack.py", "tools/verify_packaged_music.py").splitlines()
    sources += ["ports/dsi/test/" + n for n in ("ds_modal_input_check.py", "ds_play_flow_check.py",
                                               "ds_activities_smoke.py")]
    write_json(out / "manifest.json", {
        "method": "Unmodified release ROM, fresh 8 KiB EEPROM, ordinary controls and observed RAM",
        "commit": git("rev-parse", "HEAD"),
        "tracked_worktree_status": git("status", "--porcelain", "--untracked-files=no"),
        "source_sha256": {name: digest(ROOT / name) for name in sorted(set(sources))},
        "runner_sha256": digest(runner), "rom_sha256": digest(rom), "elf_sha256": digest(elf),
        "bank_sha256": digest(bank), "bank_tracks": count, "symbols": symbols,
        "route": ROUTE, "frames": FRAMES, "shots": SHOTS, "ram_snapshots": SHOTS})
    frames = ",".join(map(str, SHOTS))
    env = dict(os.environ, BORE_SAV=str(out / "play.sav"), RAMDUMP=frames, RAMPFX=str(out / "ram"))
    for name in ("POKE", "DBGPC", "DBGMEM", "RTCNOW", "REALTOUCH"):
        env.pop(name, None)
    with (out / "emulate.log").open("w") as log:
        subprocess.run([str(runner), str(rom), str(FRAMES), str(out / "play.ppm"), ";".join(ROUTE), frames],
                       stdout=log, stderr=subprocess.STDOUT, env=env, timeout=240, check=True)
    if (out / "play.sav").stat().st_size != 8192:
        raise ValueError("Expected 8 KiB EEPROM")
    states, captures = {}, []
    for frame in SHOTS:
        path = out / f"ram_{frame}.bin"
        data = path.read_bytes()
        states[frame] = read_ram(data, symbols, music)
        image = out / f"play_{frame}.ppm"
        png_from_ppm(image)
        packed = path.with_suffix(".bin.gz")
        packed.write_bytes(gzip.compress(data, compresslevel=5, mtime=0))
        if gzip.decompress(packed.read_bytes()) != data:
            raise ValueError("Snapshot changed during compression")
        path.unlink()
        captures.append({"frame": frame, "ram_sha256": hashlib.sha256(data).hexdigest(),
                         "gzip_sha256": digest(packed), "png_sha256": digest(image.with_suffix(".png")),
                         "ppm_sha256": digest(image)})
    write_json(out / "states.json", states)
    checks = evaluate(states, count, out)
    passed = sum(c["passed"] for c in checks)
    write_json(out / "results.json", {"passed": passed == len(checks), "checks": checks,
                                      "manifest_sha256": digest(out / "manifest.json"),
                                      "states_sha256": digest(out / "states.json"), "captures": captures})
    for c in checks:
        print("PASS" if c["passed"] else "FAIL", c["name"])
    print(f"DS activities ({count} tracks): {passed}/{len(checks)}")
    return 0 if passed == len(checks) else 1


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--bank", type=Path,
                        default=Path(os.getenv("BORE_TOUKEBOX_DS", ROOT / ".bore2-generated/handheld")) / "dsmusic.bin")
    parser.add_argument("--runner", type=Path, default=Path(os.getenv("DSRUN", "/tmp/dsrun")))
    args = parser.parse_args()
    raise SystemExit(run(args.build.resolve(), args.bank.resolve(), args.runner.resolve()))
